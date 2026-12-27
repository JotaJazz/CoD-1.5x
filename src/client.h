#pragma once

#include "shared.h"

#define MAX_MSGLEN 0x4000 // size of one network message; a download block can't exceed it, see cl_net.cpp

#define cls_realtime ((int*)ADDR(0x15B8BC0, 0, 0x4AD3E80))
#define cls_state ((int*)ADDR(0x15B8AA0, 0, 0x4AD3D60))
#define CA_DISCONNECTED 0 // cls_state in the main menu
#define cls_keyCatchers ((int*)ADDR(0x15B8AA4, 0, 0x4AD3D64))
#define clc_stringData ((PCHAR)ADDR(0x148FCBC, 0, 0x495E6F4))
#define clc_stringOffsets ((PINT)ADDR(0x148DCBC, 0, 0x495C6F4))
#define clc_wwwDisconnected (*(int*)ADDR(0x18954C0, 0, 0x4DC4404)) // HTTP download that goes on without the server
#define clc_downloadSize (*(int*)ADDR(0x18B9A78, 0, 0x4DE89B8))
#define clc_demoplaying ((PINT)ADDR(0x18BA6CC, 0, 0x4DE960C))
#define cls_numglobalservers ((int*)0x15BD5E8)
#define cls_pingUpdateSource ((int*)0x1894A74)

#define cs0 (clc_stringData + clc_stringOffsets[0])
#define cs1 (clc_stringData + clc_stringOffsets[1])
// CoDSP.exe 1.3 and United Offensive MP 1.51 (CoDUOMP.exe) get the hooks they have addresses for:
// same code, other addresses. 0 where a game has no such address yet.
extern bool cod_sp, cod_uo, cod_uosp;
#define ADDR(mp, sp, uo) ADDR4(mp, sp, uo, 0)
// also United Offensive SP 1.41 (CoDUOSP.exe), for the display and input hooks it shares with CoDSP
#define ADDR4(mp, sp, uo, uosp) (cod_sp ? (sp) : cod_uo ? (uo) : cod_uosp ? (uosp) : (mp))

#define gameWindow ((HWND*)ADDR4(0x1999D68, 0x15342C8, 0x489BB88, 0x47BE168))

// codextended.cpp, hook.cpp, win_authority.cpp, librarymodule.cpp, win_main.cpp
void codextended();
void apply_hooks();
void apply_hooks_sp();
void apply_hooks_uo();
void apply_hooks_uosp();
bool find_cod_sp_version();
bool find_cod_uo_version();
bool find_cod_uosp_version();
void Main_UnprotectModule(HMODULE hModule);
bool find_cod_version();
void patch_opcode_loadlibrary();
void Sys_Unload();

// cl_main.cpp, cl_net.cpp (the stubs are naked: only for __call)
void CL_Init();
void CL_FrameStub();
void CL_FrameStubUO();
extern UINT_PTR pcl_frame;
void CL_BeginDownloadStub();
void CL_TokenizeServerCommandStub();
void CL_ReadDownloadBlockStub();
void CL_InitNetHooks();
void __cdecl CL_RequestServers(int sock, netadr_t adr, const char* query);
int __cdecl DL_BeginDownload(const char* localName, const char* url, int debug);
int __cdecl DL_DownloadLoop();
void CL_DownloadFrame();

// cl_update.cpp
void CL_UpdateFrame();
void Cmd_Update();
void __cdecl UI_GetAutoUpdate();

// cl_menu.cpp
void R_SetBorderless(); // cl_main.cpp
void Menu_Init();
void Cmd_Menu();

// cl_console.cpp
void Con_LoadHistory();
void Con_SaveHistory();
void __cdecl Con_PrintCvarMatch(const char* name);
void Con_CompleteCommand();

// cgame.cpp, ui.cpp: called with the base of the official DLL once it is loaded
void CG_Init(DWORD base);
void UI_Init(DWORD base);
void UI_InitUO(DWORD base);
extern const char** ui_updateMenuName; // menu opened by UI_SET_ACTIVE_MENU 9, NULL with an unknown ui DLL
void UI_SetActiveMenu(int menu);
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
