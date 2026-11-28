#include "client.h"
#include "version.h"

// Game side of the update check (update.cpp): tells the player, offers the update in the stock
// auto-update popup of the menus (auto_update.menu, left without a server) and restarts the game into it.

#define UPDATE_URL "https://github.com/JotaJazz/CoD-1.5x/releases"
#define CA_DISCONNECTED 0 // cls_state in the main menu
#define KEYCATCH_CONSOLE 1
#define KEYCATCH_UI 2
#define UIMENU_AUTOUPDATE 9 // opens "auconfirm", see UI_Init

static bool popupPending;       // a new version to offer, waiting for the main menu
static bool restartAfterUpdate; // asked for in the main menu: restart when it is installed

// Cvar_Set also takes "force" in eax, needed for the read-only cvars of the popup
static void Cvar_SetForce(const char* name, const char* value) {
	__asm {
		push value
		push name
		mov eax, 1
		mov ecx, 0x43BBB0
		call ecx
		add esp, 8
	}
}

static void UI_SetActiveMenu(int menu) {
	__asm {
		push menu
		push 7 // UI_SET_ACTIVE_MENU
		mov eax, dword ptr ds:[0x18E2B5C] // uivm
		mov ecx, 0x465770 // VM_Call
		call ecx
		add esp, 8
	}
}

static void CL_AnnounceUpdate(int build) {
	Com_Printf("^3CoD 1.5x %d is available: type ^7/update^3 to install it, or get it from " UPDATE_URL "\n", build);
	Cvar_Set("shortversion", va("update: %d", build)); // the menu has room for about 12 characters

	if (Update_CanInstall()) {
		Cvar_SetForce("cl_updateoldversion", "1.5x (" BUILD ")");
		Cvar_SetForce("cl_updateversion", va("1.5x (%d)", build));
		Cvar_SetForce("cl_updateavailable", "1"); // the AUTO-UPDATE button of the main menu
		popupPending = true;
	}
}

static bool CL_InstallUpdate() {
	if (!Update_Install())
		return false;
	restartAfterUpdate = *cls_state == CA_DISCONNECTED;
	Com_Printf("Downloading CoD 1.5x %d...\n", Update_LatestBuild());
	Cvar_SetForce("cl_updateversion", va("1.5x (%d) - downloading...", Update_LatestBuild()));
	return true;
}

// YES in the popup (menu command getautoupdate)
void __cdecl UI_GetAutoUpdate() {
	CL_InstallUpdate(); // false: already downloading
}

void CL_UpdateFrame() {
	static bool announced;
	int latest = Update_LatestBuild();
	if (!announced && latest > BUILDNUMBER) {
		announced = true;
		CL_AnnounceUpdate(latest);
	}

	bool inMenu = *cls_state == CA_DISCONNECTED;
	if (popupPending && inMenu && ui_mp && (*cls_keyCatchers & (KEYCATCH_UI | KEYCATCH_CONSOLE)) == KEYCATCH_UI) {
		popupPending = false;
		UI_SetActiveMenu(UIMENU_AUTOUPDATE);
	}

	const char* message;
	switch (Update_Status(&message)) {
	case UPDATE_DONE:
		Com_Printf("^2%s\n", message);
		Cvar_Set("shortversion", "restart game");
		Cvar_SetForce("cl_updateavailable", "0");
		popupPending = false;
		if (restartAfterUpdate && inMenu) { // not if the player joined a server meanwhile
			Update_RestartOnExit();
			Cmd_ExecuteString("quit");
		}
		break;
	case UPDATE_FAILED:
		Com_Printf("^1Update failed: %s\n", message);
		Cvar_SetForce("cl_updateversion", va("1.5x (%d)", latest));
		if (restartAfterUpdate && inMenu)
			Com_Error(ERR_DROP, "Update failed: %s", message); // the error window of the menus; does not return
		break;
	}
}

void Cmd_Update() {
	if (CL_InstallUpdate())
		return;
	if (Update_LatestBuild() > BUILDNUMBER)
		Com_Printf("The update is already running or installed, or this release can't be installed from the game: get it from " UPDATE_URL "\n");
	else if (Update_LatestBuild())
		Com_Printf("CoD 1.5x %d is the latest version.\n", BUILDNUMBER);
	else
		Com_Printf("No update information yet (cl_updatecheck 1 checks GitHub at startup).\n");
}
