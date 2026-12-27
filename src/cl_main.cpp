#include "client.h"
#include "version.h"

cvar_t* cl_running;

void CL_FOVLimit() {
	int fov = Cvar_VariableIntegerValue("cg_fov");
	int cheats = atoi(Info_ValueForKey(cs1, "sv_cheats"));

	char* sv_fov_min = Info_ValueForKey(cs1, "sv_fov_min");
	char* sv_fov_max = Info_ValueForKey(cs1, "sv_fov_max");
	int fovMin = strlen(sv_fov_min) ? atoi(sv_fov_min) : 80;
	int fovMax = strlen(sv_fov_max) ? atoi(sv_fov_max) : 95;

	if ((fov < fovMin || fov > fovMax) && cheats != 1) {
		Com_Printf("cg_fov \"%d\" is invalid. Allowed values: \"%d\" - \"%d\".\n", fov, fovMin, fovMax);
		Cvar_Set("cg_fov", "80");
	}
}

void CL_Frame(int msec) {
	if (!cl_running->integer) return;

	if (!cod_uo) // Discord is only started for 1.5, see WinMain
		CL_DiscordFrame();
	CL_FOVLimit();
	CL_UpdateFrame();
	CL_DownloadFrame();
}

UINT_PTR pcl_frame; // CL_Frame, set by apply_hooks*
void __declspec(naked) CL_FrameStub()
{
	__asm
	{
		push    eax
		call	pcl_frame
		call    CL_Frame
		add     esp, 4
		retn
	}
}

// United Offensive: CL_Frame(msec on the stack, a second value in eax)
void __declspec(naked) CL_FrameStubUO()
{
	__asm
	{
		push    dword ptr [esp + 4]
		call    pcl_frame
		call    CL_Frame
		add     esp, 4
		retn
	}
}

void R_SetBorderless() {
	Cvar_Set("r_borderless", "1");
	Cvar_Set("r_fullscreen", "0");
	Cvar_Set("r_mode", "11"); // native desktop resolution, see R_PatchNativeMode
	Cvar_Set("com_introplayed", "1");
}

void Cmd_Borderless() {
	if (Cmd_Argc() > 1) {
		Cvar_Set("r_borderless", Cmd_Argv(1));

		if (Cvar_VariableIntegerValue("r_borderless"))
			R_SetBorderless();

		Cmd_ExecuteString("vid_restart");
	}
	else {
		Com_Printf("\"r_borderless\" is:\"%d\" default: \"0\"\n", Cvar_VariableIntegerValue("r_borderless"));
	}
}

void CL_Init(void) {
	void(*oCL_Init)() = (void(*)())ADDR(0x413380, 0, 0x414500);
	oCL_Init();

	cl_running = Cvar_Get("cl_running", "0", CVAR_ROM);
	Cvar_Get("cg_fov", "80", CVAR_ARCHIVE);
	Cvar_Get("cl_allowCustomDlls", "0", CVAR_ARCHIVE); // see librarymodule.cpp
	Cvar_Get("r_borderless", "0", CVAR_ARCHIVE); // read by R_Init on the next start
	Cvar_Get("cl_masterServer2", "master.cod.pm", CVAR_ARCHIVE); // see CL_RequestServers
	cg_widescreenhud = Cvar_Get("cg_widescreenhud", "1", CVAR_ARCHIVE); // see hud.cpp
	ui_widescreen = Cvar_Get("ui_widescreen", "1", CVAR_ARCHIVE);
	Cvar_Get("r_refreshRate", "0", CVAR_ARCHIVE); // Hz in fullscreen, 0 = automatic; read by R_Init
	Cmd_AddCommand("update", Cmd_Update);
	Cmd_AddCommand("cod15x", Cmd_Menu);
	if (!cod_uo) { // United Offensive keeps its version, defaults and master server
		Cvar_Set("version", va("COD MP 1.5x build %d %s %s win-x86", BUILDNUMBER, __DATE__, __TIME__));
		Cvar_Set("shortversion", va("1.5x (%d)", BUILDNUMBER));
		// recommended settings are applied once; after that the player's config wins
		cvar_t* defaultsApplied = Cvar_Get("cl_xdefaults", "0", CVAR_ARCHIVE);
		if (!defaultsApplied->integer) {
			Cvar_Set("r_overbrightbits", "0");
			Cvar_Set("r_ignorehwgamma", "0");
			Cvar_Set("cl_languagewarnings", "0");
			Cvar_Set("cl_languagewarningsaserrors", "0");
			Cvar_Set("com_hunkmegs", "512");
			Cvar_Set("cl_xdefaults", "1");
		}

		Cmd_AddCommand("r_borderless", Cmd_Borderless);
		__call(0x415175, (int)CL_RequestServers); // NET_OutOfBandPrint in CL_GlobalServers_f
	}

	static bool initOnce; // CL_Init runs again on some restarts
	if (!initOnce) {
		initOnce = true;
		Con_LoadHistory();
		Update_Cleanup();
	}

	static bool updateStarted; // not initOnce: cl_updatecheck can be turned on before a later CL_Init
	if (!updateStarted && Cvar_Get("cl_updatecheck", "1", CVAR_ARCHIVE)->integer) {
		updateStarted = true;
		Update_Start();
	}
}
