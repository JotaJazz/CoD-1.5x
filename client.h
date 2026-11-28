#pragma once

#include "shared.h"

#define cls_realtime ((int*)0x15B8BC0) // 0x155F3E0)
#define cls_state ((int*)0x15B8AA0)
#define clc_stringData ((PCHAR)0x148FCBC)
#define clc_stringOffsets ((PINT)0x148DCBC)
#define clc_demoplaying ((PINT)0x18BA6CC)
#define cls_numglobalservers ((int*)0x15BD5E8)
#define cls_pingUpdateSource ((int*)0x1894A74)

#define cs0 (clc_stringData + clc_stringOffsets[0])
#define cs1 (clc_stringData + clc_stringOffsets[1])
#define gameWindow ((HWND*)0x1999D68)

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

// codextended.cpp, hook.cpp, win_authority.cpp, librarymodule.cpp, win_main.cpp
void codextended();
void apply_hooks();
void Main_UnprotectModule(HMODULE hModule);
bool find_cod_version();
void patch_opcode_loadlibrary();
void Sys_Unload();

// cl_main.cpp, cl_net.cpp (the stubs are naked: only for __call)
void CL_Init();
void CL_FrameStub();
void CL_BeginDownloadStub();
void CL_TokenizeServerCommandStub();
void __cdecl CL_RequestServers(int sock, netadr_t adr, const char* query);

// cl_console.cpp
void Con_LoadHistory();
void Con_SaveHistory();

// cgame.cpp, ui.cpp: called with the base of the official DLL once it is loaded
void CG_Init(DWORD base);
void UI_Init(DWORD base);

// hud.cpp
extern cvar_t* cg_widescreenhud;
extern cvar_t* ui_widescreen;
void HUD_Init();
void HUD_InitCgame(DWORD base);

// render.cpp
void R_Init();

// in_win.cpp
void IN_InitRawInput(HWND hWnd);
void IN_MouseMove();

// discord.cpp
void CL_DiscordInitialize();
void CL_DiscordFrame();
void CL_DiscordShutdown();
