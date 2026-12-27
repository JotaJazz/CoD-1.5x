#include "client.h"
#include "render.h"
#include "../libs/detours/detours.h"

SCR_DrawString_t SCR_DrawString = (SCR_DrawString_t)0x4E3F00; // apply_hooks_uo sets the UO ones
RE_SetColor_t RE_SetColor = (RE_SetColor_t)0x4EA700;

static bool R_PatchNativeMode();
static void R_DefaultNativeMode();

void R_Init(void) {
	if (R_PatchNativeMode()) // before the engine reads the vidmode table
		R_DefaultNativeMode();

	// Without r_displayRefresh, Windows picks any rate for the fullscreen mode (often 60 Hz). Use the player's
	// r_refreshRate, or the desktop rate in the native modes; the engine falls back to default if it fails.
	static int refreshSetByUs;
	int mode = Cvar_VariableIntegerValue("r_mode");
	DEVMODEA desktop = { 0 };
	desktop.dmSize = sizeof(desktop);
	EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &desktop);
	cvar_t* refresh = Cvar_FindVar("r_displayRefresh"); // latched: a value just set by the player is still pending
	int current = refresh ? atoi(refresh->latchedString ? refresh->latchedString : refresh->string) : 0;
	int rate = PickRefreshRate(Cvar_VariableIntegerValue("r_fullscreen") != 0, mode == 10 || mode == 11,
		Cvar_VariableIntegerValue("r_refreshRate"), current, refreshSetByUs, desktop.dmDisplayFrequency);
	if (rate != current)
		Cvar_Set("r_displayRefresh", va("%d", rate));
	if (rate != current || !rate)
		refreshSetByUs = rate;

	void(*oR_Init)() = (void(*)())ADDR4(0x4BF480, 0x4A8CE0, 0x4C4DE0, 0x4AD9C0);
	oR_Init();

	if (Cvar_VariableIntegerValue("r_borderless")) {
		int width, height;
		GetDesktopResolution(&width, &height);
		SetWindowLongA(*gameWindow, GWL_EXSTYLE, 0);
		SetWindowLongA(*gameWindow, GWL_STYLE, WS_VISIBLE | WS_POPUP);
		MoveWindow(*gameWindow, 0, 0, width, height, 0);
	}

	IN_InitRawInput(*gameWindow);
}

// The stock vidmode table has no 16:9 modes. Modes 10 (2048x1536, last entry of the video menu)
// and 11 (856x480) become the desktop resolution, and the menu label of mode 10 is renamed to match.
static char nativeModeLabel[32];
static char nativeModeName[2][48];

static const char* __cdecl Localize_Override(const char* key) {
	if (*key == '@') key++;
	return nativeModeLabel[0] && !_stricmp(key, "MENU_20481536") ? nativeModeLabel : NULL;
}

static DWORD orig_SEH_StringEd_GetString;
// engine string lookup: key in edx, one stack arg, returns translation (or NULL) in eax; ecx is scratch
static __declspec(naked) void SEH_StringEd_GetString_Stub() {
	__asm {
		push edx
		push edx
		call Localize_Override
		add esp, 4
		pop edx
		test eax, eax
		jz original
		ret
	original:
		jmp orig_SEH_StringEd_GetString
	}
}

static bool R_PatchNativeMode() {
	struct vidmode_t { const char* description; int width, height; float pixelAspect; };
	vidmode_t* modes = (vidmode_t*)ADDR4(0x5B21C0, 0x564A28, 0x5CE838, 0x57B4A8);

	int width, height;
	if (!GetDesktopResolution(&width, &height))
		return false;

	for (int i = 0; i < 2; i++) {
		int mode = 10 + i;
		_snprintf(nativeModeName[i], sizeof(nativeModeName[i]) - 1, "Mode %d: %dx%d (native)", mode, width, height);
		modes[mode].description = nativeModeName[i];
		modes[mode].width = width;
		modes[mode].height = height;
	}
	_snprintf(nativeModeLabel, sizeof(nativeModeLabel) - 1, "%dx%d", width, height);

	if (!orig_SEH_StringEd_GetString)
		orig_SEH_StringEd_GetString = (DWORD)DetourFunction((PBYTE)ADDR4(0x4B1590, 0x4A1300, 0x472A70, 0x4A5F60), (PBYTE)SEH_StringEd_GetString_Stub);
	return true;
}

// Use the monitor's native resolution (mode 10) by default: a fresh install has no r_mode yet, and an
// older install that never left the stock 640x480/800x600 is moved once. cl_xnativemode marks it done, so
// a resolution the player picks afterwards sticks. Runs before the engine registers (latches) r_mode.
static void R_DefaultNativeMode() {
	if (Cvar_Get("cl_xnativemode", "0", CVAR_ARCHIVE)->integer)
		return;
	int mode = Cvar_VariableIntegerValue("r_mode"); // 0 when r_mode is not set yet (fresh install)
	if (mode == 0 || mode == 3 || mode == 4)
		Cvar_Set("r_mode", "10");
	Cvar_Set("cl_xnativemode", "1");
}

// r_gamma: the engine sets the gamma ramp of the monitor when the renderer starts, but in borderless (and in SP)
// something outside the game (seen on Windows 11) resets it a second later. Set it again when that happens,
// and give the desktop its own back while another window is in front: the ramp is for the whole monitor.
#define deviceSupportsGamma (*(int*)ADDR4(0x199BC6C, 0x153476C, 0x489A04C, 0x47BE0AC)) // 0 with r_ignorehwgamma
#define gammaTable ((BYTE*)ADDR4(0x145AA10, 0x11D0B58, 0x3887AC8, 0x26B43E0))          // what the engine wants, 256 entries for all the channels
#define desktopRamp ((WORD*)ADDR4(0x145FB78, 0x13F96E0, 0x389F6E0, 0x27000D8))         // [3][256], saved by the engine at startup

// Windows refuses a ramp with any entry above identity + 0x8000. The engine clamps it like this only when
// GetVersionEx says 5.x (Windows 2000/XP), so on newer Windows a bright r_gamma failed and did nothing.
static WORD R_RampEntry(int i) {
	int v = gammaTable[i] * 257, max = i < 127 ? (128 + i) << 8 : i == 127 ? 0xFE00 : 0xFFFF;
	return (WORD)min(v, max);
}

void R_GammaFrame() {
	static DWORD next;
	static bool away;   // another window is in front, the desktop has its ramp
	static int retries; // don't fight forever with a program that keeps its own ramp
	static BYTE last[256];
	bool changed = memcmp(last, gammaTable, sizeof(last)) != 0; // r_gamma changed: apply now, not in a second
	DWORD now = GetTickCount();
	bool front = GetForegroundWindow() == *gameWindow;
	if (!deviceSupportsGamma || (!changed && (int)(now - next) < 0 && front != away))
		return;
	next = now + 1000;
	if (changed) {
		memcpy(last, gammaTable, sizeof(last));
		retries = 0;
	}
	if (gammaTable[64] == 64 && gammaTable[128] == 128 && gammaTable[192] == 192)
		return; // r_gamma 1

	HDC dc = GetDC(NULL);
	if (!front) {
		if (!away)
			SetDeviceGammaRamp(dc, desktopRamp);
		away = true;
		retries = 0;
	}
	else {
		WORD ramp[3][256];
		bool lost = changed || away || GetDeviceGammaRamp(dc, ramp) && abs(ramp[0][64] - R_RampEntry(64)) > 512;
		away = false;
		if (lost && retries < 10) {
			retries++;
			for (int i = 0; i < 256; i++)
				ramp[0][i] = ramp[1][i] = ramp[2][i] = R_RampEntry(i);
			SetDeviceGammaRamp(dc, ramp);
		}
	}
	ReleaseDC(NULL, dc);
}
