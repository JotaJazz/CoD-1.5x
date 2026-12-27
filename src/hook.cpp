#include "client.h"
#include "version.h"
#include "render.h"

void CleanupExit() {
	Con_SaveHistory();

	void(*oCleanupExit)() = (void(*)())ADDR(0x40EF70, 0, 0x40F8E0);
	oCleanupExit();

	Sys_Unload();
	Update_Relaunch();
}

void Main_UnprotectModule(HMODULE hModule) {
	PIMAGE_DOS_HEADER header = (PIMAGE_DOS_HEADER)hModule;
	PIMAGE_NT_HEADERS ntHeader = (PIMAGE_NT_HEADERS)((DWORD)hModule + header->e_lfanew);

	// unprotect the entire PE image
	SIZE_T size = ntHeader->OptionalHeader.SizeOfImage;
	DWORD oldProtect;
	VirtualProtect((LPVOID)hModule, size, PAGE_EXECUTE_READWRITE, &oldProtect);
}

static bool unlock_client_structure() {
	__try {
		XUNLOCK((void*)cls_realtime, sizeof(int));
		XUNLOCK((void*)cls_state, sizeof(int));
		XUNLOCK((void*)clc_demoplaying, 4);
		XUNLOCK((void*)cls_numglobalservers, sizeof(int)); // idk if needed
		XUNLOCK((void*)cls_pingUpdateSource, sizeof(int));  // idk if needed
	}
	__except (1) {
		return false;
	}

	return true;
}

void apply_hooks() {
	// allow alt tab - set dwExStyle from WS_EX_TOPMOST to WS_EX_LEFT (default), which allows minimizing
	XUNLOCK((void*)0x4EEBD1, 1);
	memset((void*)0x4EEBD1, 0x00, 1);

	HMODULE hModule;
	if (SUCCEEDED(GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCSTR)apply_hooks, &hModule))) {
		Main_UnprotectModule(hModule);
	}

	patch_opcode_loadlibrary();

	PATCH_PUSH_STRING_PTR_VALUE(0x4EEC9D, "Call of Duty 1.5x Multiplayer");
	PATCH_PUSH_STRING_PTR_VALUE(0x439F14, "1.5x " BUILD);
	PATCH_PUSH_STRING_PTR_VALUE(0x4147C9, "1.5x"); //cl_updateoldversion
	PATCH_PUSH_STRING_PTR_VALUE(0x439A53, "1.5x");
	PATCH_PUSH_STRING_PTR_VALUE(0x439EEB, "1.5x");
	PATCH_PUSH_STRING_PTR_VALUE(0x4573FB, "1.5x");
	PATCH_PUSH_STRING_PTR_VALUE(0x439EC5, __DATE__);
	PATCH_PUSH_STRING_PTR_VALUE(0x439A49, __DATE__);
	PATCH_PUSH_STRING_PTR_VALUE(0x439EC0, __TIME__);
	PATCH_PUSH_INT_PTR_VALUE(0x439ECA, BUILDNUMBER); //buildnumber
	PATCH_PUSH_STRING_PTR_VALUE(0x4E085A, "") //Too many visible models fix

	__call(0x4684C5, (int)CleanupExit);

	__call(0x560F99, (int)WinMain);

	unlock_client_structure(); // make some client cls_ structure members writeable etc

	pcl_frame = 0x412710;
	__call(0x43A6EF, (int)CL_FrameStub);

	HUD_Init(); // widescreen HUD, see hud.cpp
	Menu_Init(); // CoD 1.5x page of the options, see cl_menu.cpp

	CL_InitNetHooks(); // safe download names, chat time

	__jmp(0x43CFB0, (int)DL_BeginDownload); // HTTP downloads, see cl_net.cpp
	__jmp(0x43D2D0, (int)DL_DownloadLoop);

	__call(0x439FCA, (int)CL_Init);
	__call(0x43A617, (int)CL_Init);

	__call(0x512042, (int)R_Init);

	__call(0x40DC96, (int)Con_CompleteCommand); // Tab in the console
	PATCH_PUSH_INT_PTR_VALUE(0x40DC16, (int)Con_PrintCvarMatch); // mov edi, callback

	// favorites: 128 can be added, but a servercache.dat with 128 was refused on load and all were lost
	XUNLOCK((void*)0x419065, 1);
	*(BYTE*)0x419065 = 0x77; // jae -> ja

	__nop(0x418943, 6); //remove flickering when loading into a map.

	__jmp(0x466E07, (int)IN_MouseMove); // IN_Frame tail call
}

// SCR_DrawScreen fills a screen wider than 4:3 with black (skipped in state 2). The fill is queued while
// cinematic frames are drawn at once, so it covered the video: skip it in state 3 (cinematic) too.
static __declspec(naked) void SCR_WideFill_Stub() {
	__asm {
		cmp eax, 2 // cls.state
		je skip
		cmp eax, 3
		je skip
		push 0x410424
		ret
	skip:
		push 0x410487
		ret
	}
}

// CoDSP.exe 1.3: black cinematics on wide screens, alt tab, native resolution and refresh rate, raw mouse input, DPI awareness.
// Addresses found by matching the CoDMP functions byte for byte (they are the same code).
void apply_hooks_sp() {
	Cvar_Get = (Cvar_Get_t)0x4319F0;
	Cvar_Set = (Cvar_Set_t)0x431CF0;
	Cvar_FindVar = (Cvar_FindVar_t)0x431920;

	XUNLOCK((void*)0x4FD8E1, 1); // alt tab, as in apply_hooks
	memset((void*)0x4FD8E1, 0x00, 1);

	__jmp(0x41041F, (int)SCR_WideFill_Stub);

	__call(0x51DEC8, (int)WinMain);
	__call(0x4F8AD2, (int)R_Init);
	__jmp(0x4508D7, (int)IN_MouseMove); // IN_Frame tail call
}

// CoDUOSP.exe 1.41 (United Offensive single player): what apply_hooks_sp does for CoDSP. Addresses found by
// matching the CoDUOMP instruction sequences.
void apply_hooks_uosp() {
	Cvar_Get = (Cvar_Get_t)0x4337F0;
	Cvar_Set = (Cvar_Set_t)0x433A60;
	Cvar_FindVar = (Cvar_FindVar_t)0x433700;

	XUNLOCK((void*)0x502F8D, 1); // alt tab, as in apply_hooks
	memset((void*)0x502F8D, 0x00, 1);

	__call(0x529F5B, (int)WinMain);
	__call(0x4FDC72, (int)R_Init);
	__jmp(0x452B99, (int)IN_MouseMove); // IN_Frame tail call
}

// CoDUOMP.exe 1.51 (United Offensive): native resolution and refresh rate, raw mouse input, DPI awareness,
// alt tab, brightness, Hor+ FOV, widescreen HUD and menus, official game DLLs only. Addresses found by matching the CoDMP instruction sequences (same engine, rebuilt).
void apply_hooks_uo() {
	Cvar_Get = (Cvar_Get_t)0x43D9E0;
	Cvar_Set = (Cvar_Set_t)0x43DC50;
	Cvar_FindVar = (Cvar_FindVar_t)0x43D8F0;
	Com_Printf = (Com_Printf_t)0x439CC0;
	Com_DPrintf = (Com_DPrintf_t)0x439D20;
	Com_Error = (Com_Error_t)0x43A020;
	Cmd_AddCommand = (Cmd_AddCommand_t)0x42C3B0;
	Cmd_ExecuteString = (Cmd_ExecuteString_t)0x42C590;
	SCR_DrawString = (SCR_DrawString_t)0x4E9790;
	RE_SetColor = (RE_SetColor_t)0x4F00F0;

	XUNLOCK((void*)0x4F45B0, 1); // alt tab, as in apply_hooks
	memset((void*)0x4F45B0, 0x00, 1);

	HMODULE hModule;
	if (SUCCEEDED(GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCSTR)apply_hooks_uo, &hModule)))
		Main_UnprotectModule(hModule);
	patch_opcode_loadlibrary(); // official cgame/ui/game DLLs only; cgame patches (cgame.cpp)

	__call(0x56FB98, (int)WinMain);
	__call(0x518062, (int)R_Init);
	__jmp(0x469EB9, (int)IN_MouseMove); // IN_Frame tail call
	__call(0x43C166, (int)CL_Init);
	__call(0x43C7C7, (int)CL_Init);
	HUD_Init(); // widescreen HUD and menus, see hud.cpp
	Menu_Init(); // CoD 1.5x page of the options, see cl_menu.cpp
	CL_InitNetHooks(); // safe download names, chat time
	pcl_frame = 0x413870;
	__call(0x43C8C3, (int)CL_FrameStubUO); // FOV limit, update check, HTTP downloads
	__jmp(0x43F040, (int)DL_BeginDownload); // HTTP downloads, see cl_net.cpp (2 arguments here)
	__jmp(0x43F350, (int)DL_DownloadLoop);

	__call(0x46B565, (int)CleanupExit); // saves the console history
	__call(0x40E3C4, (int)Con_CompleteCommand); // Tab in the console
	PATCH_PUSH_INT_PTR_VALUE(0x40E336, (int)Con_PrintCvarMatch); // mov edi, callback

	PATCH_PUSH_STRING_PTR_VALUE(0x4E60FA, ""); // too many visible models fix
	__nop(0x419DF0, 6); // no flickering when loading into a map
	XUNLOCK((void*)0x41A544, 1); // favorites: keep 128, as in apply_hooks
	*(BYTE*)0x41A544 = 0x77; // jae -> ja
}
