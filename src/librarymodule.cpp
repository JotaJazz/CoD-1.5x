#include "client.h"
#pragma comment(lib, "libs/detours/detours.lib")
#include "../libs/detours/detours.h"

// Our cgame/ui patches use fixed addresses of the official 1.5 DLLs (pakb.pk3). Servers can ship
// other builds, so identify the loaded image by its PE header before touching it.
static bool IsOfficialModule(DWORD base, DWORD timeDateStamp, DWORD sizeOfImage) {
	PIMAGE_DOS_HEADER dos = (PIMAGE_DOS_HEADER)base;
	PIMAGE_NT_HEADERS nt = (PIMAGE_NT_HEADERS)(base + dos->e_lfanew);
	return nt->FileHeader.TimeDateStamp == timeDateStamp && nt->OptionalHeader.SizeOfImage == sizeOfImage;
}

// The engine extracts cgame/ui/game DLLs from the highest-priority pk3, which can be one a server
// made us download, and loading a DLL runs its code. Only the official 1.5 DLLs (pakb.pk3) are allowed
// unless cl_allowCustomDlls is set. Hash before loading: a PE header check after loading is too late.
static bool IsAllowedGameDll(const char* path) {
	static const char* official[] = {
		"ba648846f7542bfd4defb82023aae43b4fdebcae5c51f46adedd38e39a5ebaf0", // cgame_mp_x86.dll
		"59e7ae5891a7e08b9a0c715813369dfc50ea33f9b2550a5ca3fc459cdf563c71", // ui_mp_x86.dll
		"b86c24695080007fdb5b595760a2d298bfa17ea0c6fe3e05874c0f19562544f7", // game_mp_x86.dll
		"f0cc74e5cdd5b0d8cc35e5715bf3b9b28f0f2054c1b2ac4e840a94e628efbd8b", // game_mp_x86.dll of 2004-12-23, installed by Steam in Main
		// United Offensive 1.51 (pakuo07.pk3)
		"06bbb23ad398949bc081235b5d533486e18e0a598418f7301d64138b781d7e1b", // uo_cgame_mp_x86.dll
		"75638ba8a57261a0a6261ca64aba74db5c3724b1b96fd297603b99066e4caa07", // uo_ui_mp_x86.dll
		"584a0cc0a9f7c3c2d336baa0fb76622227ca2375ed7f4cbcbf119f628def199e", // uo_game_mp_x86.dll
		"9ad513d1a6c0b19711a1c1c2051560c723f92b2ba583bdc3604ffc1ccc9fbfd3", // uo_game_mp_x86.dll of 2005-01-10, installed by Steam in uo
	};

	if (Cvar_VariableIntegerValue("cl_allowCustomDlls") || GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES)
		return true; // a missing file just fails to load

	char hash[65];
	if (Sys_FileSha256(path, hash)) {
		for (int i = 0; i < sizeof(official) / sizeof(official[0]); i++)
			if (!strcmp(hash, official[i]))
				return true;
	}

	Com_Printf("^1Blocked %s: not an official Call of Duty 1.5 DLL (it may come from a downloaded pk3).\n"
		"^1Set cl_allowCustomDlls 1 only if you trust the server that sent it.\n", path);
	return false;
}

HMODULE(WINAPI *orig_LoadLibraryA)(LPCSTR lpFileName);
HMODULE WINAPI hLoadLibraryA(LPSTR lpFileName) {
	if (lpFileName && strstr(lpFileName, "_mp_x86.dll") && !IsAllowedGameDll(lpFileName)) {
		SetLastError(ERROR_ACCESS_DENIED);
		return NULL;
	}

	HMODULE hModule = orig_LoadLibraryA(lpFileName);
	if (!hModule)
		return hModule;

	DWORD pBase = (DWORD)hModule;

	if (strstr(lpFileName, "ui_mp") || strstr(lpFileName, "userinterface")) { /* clients updated by server */
		ui_mp = 0; // as cgame_mp below
		ui_updateMenuName = NULL;
		if (cod_uo) { // the menus are fixed from the exe (hud.cpp, cl_menu.cpp)
			if (IsOfficialModule(pBase, 1102394023, 0x241000)) {
				Main_UnprotectModule(hModule);
				UI_InitUO(pBase);
			}
			return hModule;
		}
		if (!IsOfficialModule(pBase, 1100126696, 0x226000)) {
			Com_Printf("^3%s is not the official 1.5 build, 1.5x ui patches skipped\n", lpFileName);
			return hModule;
		}
		Main_UnprotectModule(hModule);
		UI_Init(pBase);
	}
	else if (strstr(lpFileName, "cgame_mp")) {
		cgame_mp = 0; // CGAME_OFF users check this: never read offsets of an unknown build
		if (cod_uo ? !IsOfficialModule(pBase, 1102394037, 0x603000) : !IsOfficialModule(pBase, 1100643646, 0x570000)) {
			PIMAGE_NT_HEADERS nt = (PIMAGE_NT_HEADERS)(pBase + ((PIMAGE_DOS_HEADER)pBase)->e_lfanew);
			Com_Printf("^3%s is not the official build (%u, 0x%X), 1.5x cgame patches skipped\n", lpFileName,
				nt->FileHeader.TimeDateStamp, nt->OptionalHeader.SizeOfImage);
			return hModule;
		}
		Main_UnprotectModule(hModule);
		CG_Init(pBase);
	}

	return hModule;
}

void patch_opcode_loadlibrary(void) {
	orig_LoadLibraryA = (struct HINSTANCE__ *(__stdcall*)(const char*)) \
	DetourFunction((LPBYTE)LoadLibraryA, (LPBYTE)hLoadLibraryA);
}
