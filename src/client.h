#pragma once

#include "shared.h"

#define cls_realtime ((int*)0x15B8BC0) // 0x155F3E0)
#define cls_state ((int*)0x15B8AA0)
#define CA_DISCONNECTED 0 // cls_state in the main menu
#define cls_keyCatchers ((int*)0x15B8AA4)
#define clc_stringData ((PCHAR)0x148FCBC)
#define clc_stringOffsets ((PINT)0x148DCBC)
#define clc_wwwDisconnected (*(int*)0x18954C0) // HTTP download that goes on without the server
#define clc_downloadSize (*(int*)0x18B9A78)
#define clc_demoplaying ((PINT)0x18BA6CC)
#define cls_numglobalservers ((int*)0x15BD5E8)
#define cls_pingUpdateSource ((int*)0x1894A74)

#define cs0 (clc_stringData + clc_stringOffsets[0])
#define cs1 (clc_stringData + clc_stringOffsets[1])
// CoDSP.exe 1.3 gets a few of the hooks (native resolution, raw mouse, DPI): same code, other addresses
extern bool cod_sp;
#define MPSP(mp, sp) (cod_sp ? (sp) : (mp))

#define gameWindow ((HWND*)MPSP(0x1999D68, 0x15342C8))

// codextended.cpp, hook.cpp, win_authority.cpp, librarymodule.cpp, win_main.cpp
void codextended();
void apply_hooks();
void apply_hooks_sp();
bool find_cod_sp_version();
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
int __cdecl DL_BeginDownload(const char* localName, const char* url, int debug);
int __cdecl DL_DownloadLoop();
void CL_DownloadFrame();

// cl_update.cpp
void CL_UpdateFrame();
void Cmd_Update();
void __cdecl UI_GetAutoUpdate();

// cl_console.cpp
void Con_LoadHistory();
void Con_SaveHistory();
void __cdecl Con_PrintCvarMatch(const char* name);
void Con_CompleteCommand();

// cgame.cpp, ui.cpp: called with the base of the official DLL once it is loaded
void CG_Init(DWORD base);
void UI_Init(DWORD base);
extern DWORD ui_mp; // base of the official ui DLL, 0 if another build is loaded

// hud.cpp
extern cvar_t* cg_widescreenhud;
extern cvar_t* ui_widescreen;
void HUD_Init();
void HUD_InitCgame(DWORD base);

// render.cpp
void R_Init();
void R_GammaFrame();

// in_win.cpp
void IN_InitRawInput(HWND hWnd);
void IN_MouseMove();

// discord.cpp
void CL_DiscordInitialize();
void CL_DiscordFrame();
void CL_DiscordShutdown();
