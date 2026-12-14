#include <windows.h>
#include <string.h>
#include <stdio.h>
#include "util.h"

// Steam's Call of Duty (appid 2620) has two launch options and "steam -applaunch 2620 <args>" always runs
// the first, CoDSP.exe. Its DRM refuses a CoDMP.exe started from outside Steam ("Failed to find Steam."),
// but accepts one started by the CoDSP.exe Steam launched, as long as that CoDSP.exe stays alive. So a
// server browser joins with "steam -applaunch 2620 +connect host:port" and we hand it over here.
// United Offensive (2640) is the same with CoDUOSP.exe and CoDUOMP.exe.

// The CoDMP command line for a CoDSP one with +connect: `"mpExe" <same arguments>`; false without +connect.
bool SP_MultiplayerCommandLine(const char* cmdline, const char* mpExe, char* out, int size) {
	if (!cmdline || !mpExe || !out || size <= 0)
		return false;
	const char* args = cmdline;
	if (*args == '"') { // the exe, quoted or not, as Windows splits it
		const char* end = strchr(args + 1, '"');
		args = end ? end + 1 : args + strlen(args);
	} else {
		while (*args && *args != ' ' && *args != '\t')
			args++;
	}
	bool connect = false;
	for (const char* p = args; (p = strchr(p, '+')) != NULL; p++) {
		if ((p == args || p[-1] == ' ' || p[-1] == '\t') && !_strnicmp(p, "+connect", 8)
			&& (p[8] == ' ' || p[8] == '\t')) {
			connect = true;
			break;
		}
	}
	if (!connect)
		return false;
	int n = _snprintf(out, size, "\"%s\"%s", mpExe, args);
	if (n < 0 || n >= size) { // truncated: better singleplayer than a wrong address
		out[0] = 0;
		return false;
	}
	return true;
}

// In CoDSP.exe/CoDUOSP.exe: with +connect, runs mpName (CoDMP.exe/CoDUOMP.exe) from the same folder with the same arguments, waits for it and
// ends this process with its exit code; never returns then. Without +connect or mpName, returns false.
// Runs from DllMain, before the game opens a window: waiting there is fine, the child is another process.
bool SP_LaunchMultiplayer(const char* mpName) {
	char mp[MAX_PATH], cmd[2048];
	DWORD len = GetModuleFileNameA(NULL, mp, sizeof(mp));
	if (!len || len >= sizeof(mp))
		return false;
	char* slash = strrchr(mp, '\\');
	if (!slash || (size_t)(slash - mp) + 2 + strlen(mpName) > sizeof(mp))
		return false;
	strcpy(slash + 1, mpName);
	if (GetFileAttributesA(mp) == INVALID_FILE_ATTRIBUTES)
		return false;
	if (!SP_MultiplayerCommandLine(GetCommandLineA(), mp, cmd, sizeof(cmd)))
		return false;

	char dir[MAX_PATH];
	strcpy(dir, mp);
	dir[slash - mp] = 0;
	STARTUPINFOA si = { sizeof(si) };
	PROCESS_INFORMATION pi;
	if (!CreateProcessA(mp, cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi))
		return false;
	CloseHandle(pi.hThread);
	// CoDMP dies with us (Steam's DRM): stay, without a window, until it quits.
	WaitForSingleObject(pi.hProcess, INFINITE);
	DWORD code = 0;
	GetExitCodeProcess(pi.hProcess, &code);
	TerminateProcess(GetCurrentProcess(), code);
	return true;
}
