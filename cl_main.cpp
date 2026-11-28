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

static void CL_UpdateFrame() {
	// update check result (update.cpp): show it in the version text of the menus, once
	static bool updateAnnounced;
	int latest = Update_LatestBuild();
	if (!updateAnnounced && latest > BUILDNUMBER) {
		updateAnnounced = true;
		Com_Printf("^3CoD 1.5x %d is available: type ^7/update^3 to install it, or get it from https://github.com/JotaJazz/CoD-1.5x/releases\n", latest);
		Cvar_Set("shortversion", va("1.5x (%d) - %d available, /update", BUILDNUMBER, latest));
	}

	const char* updateMessage;
	switch (Update_Status(&updateMessage)) {
	case UPDATE_DONE:
		Com_Printf("^2%s\n", updateMessage);
		Cvar_Set("shortversion", va("1.5x (%d) - restart to update", BUILDNUMBER));
		break;
	case UPDATE_FAILED:
		Com_Printf("^1Update failed: %s\n", updateMessage);
		break;
	}
}

void CL_Frame(int msec) {
	if (!cl_running->integer) return;

	CL_DiscordFrame();
	CL_FOVLimit();
	CL_UpdateFrame();
}

UINT_PTR pcl_frame = (UINT_PTR)0x412710;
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

void Cmd_Update() {
	if (Update_Install())
		Com_Printf("Downloading CoD 1.5x %d...\n", Update_LatestBuild());
	else if (Update_LatestBuild() > BUILDNUMBER)
		Com_Printf("The update is already running or installed, or this release can't be installed from the game: get it from https://github.com/JotaJazz/CoD-1.5x/releases\n");
	else if (Update_LatestBuild())
		Com_Printf("CoD 1.5x %d is the latest version.\n", BUILDNUMBER);
	else
		Com_Printf("No update information yet (cl_updatecheck 1 checks GitHub at startup).\n");
}

void Cmd_Borderless() {
	if (Cmd_Argc() > 1) {
		Cvar_Set("r_borderless", Cmd_Argv(1));

		if (Cvar_VariableIntegerValue("r_borderless")) {
			Cvar_Set("r_fullscreen", "0");
			Cvar_Set("r_mode", "11"); // native desktop resolution, see R_PatchNativeMode
			Cvar_Set("com_introplayed", "1");
		}

		void(*Cbuf_ExecuteText)(const char*) = (void(*)(const char*))0x42AAB0;
		Cbuf_ExecuteText("vid_restart");
	}
	else {
		Com_Printf("\"r_borderless\" is:\"%d\" default: \"0\"\n", Cvar_VariableIntegerValue("r_borderless"));
	}
}

void CL_Init(void) {
	void(*oCL_Init)() = (void(*)())0x413380;
	oCL_Init();

	cl_running = Cvar_Get("cl_running", "0", CVAR_ROM);
	Cvar_Get("cg_fov", "80", CVAR_ARCHIVE);
	Cvar_Get("cl_allowCustomDlls", "0", CVAR_ARCHIVE); // see librarymodule.cpp
	Cvar_Get("r_borderless", "0", CVAR_ARCHIVE); // read by R_Init on the next start
	Cvar_Get("cl_masterServer2", "master.cod.pm", CVAR_ARCHIVE); // see CL_RequestServers
	cg_widescreenhud = Cvar_Get("cg_widescreenhud", "1", CVAR_ARCHIVE); // see hud.cpp
	ui_widescreen = Cvar_Get("ui_widescreen", "1", CVAR_ARCHIVE);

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
	Cmd_AddCommand("update", Cmd_Update);

	static bool initOnce; // CL_Init runs again on some restarts
	if (!initOnce) {
		initOnce = true;
		Con_LoadHistory();
		Update_Cleanup();
		__call(0x415175, (int)CL_RequestServers); // NET_OutOfBandPrint in CL_GlobalServers_f
	}

	static bool updateStarted; // not initOnce: cl_updatecheck can be turned on before a later CL_Init
	if (!updateStarted && Cvar_Get("cl_updatecheck", "1", CVAR_ARCHIVE)->integer) {
		updateStarted = true;
		Update_Start();
	}
}
