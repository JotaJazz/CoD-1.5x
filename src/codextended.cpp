#include "client.h"
#include <WinSock2.h>
#include <Shlwapi.h>
#pragma comment(lib, "shlwapi.lib")

// Message boxes must not run under the loader lock (DllMain): a thread waits for it to be released.
static DWORD WINAPI UnsupportedVersionBox(LPVOID) {
	MessageBoxA(NULL, "CoD 1.5x needs Call of Duty multiplayer 1.5. The game will run without the 1.5x features.", __TITLE, MB_OK | MB_ICONINFORMATION);
	return 0;
}

bool cod_sp, cod_uo, cod_uosp;

void codextended() {
	srand(time(NULL));

	// All hooks use fixed CoDMP 1.5 addresses, some also have CoDSP 1.3 and CoDUOMP 1.51 ones. As mss32.dll
	// we are also loaded by the other United Offensive exes: there we stay a plain Miles proxy.
	if (find_cod_sp_version()) {
		if (SP_LaunchMultiplayer("CoDMP.exe")) // Steam's CoDSP.exe asked to join a server: CoDMP.exe takes over
			return;
		cod_sp = true;
		apply_hooks_sp();
		return;
	}
	if (find_cod_uosp_version()) {
		if (SP_LaunchMultiplayer("CoDUOMP.exe")) // same for United Offensive
			return;
		cod_uosp = true;
		apply_hooks_uosp();
		return;
	}
	if (find_cod_uo_version()) {
		cod_uo = true;
		apply_hooks_uo();
		return;
	}
	if (!find_cod_version()) {
		char exe[MAX_PATH];
		GetModuleFileNameA(NULL, exe, sizeof(exe));
		if (StrStrIA(exe, "codmp")) { // looks like CoD MP but not 1.5: say why nothing changed
			HANDLE thread = CreateThread(NULL, 0, UnsupportedVersionBox, NULL, 0, NULL);
			if (thread) CloseHandle(thread);
		}
		return;
	}

	apply_hooks();
}
