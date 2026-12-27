// Unit tests for the pure parts of the DLL. Build from a VS x86 prompt in this folder:
//   cl /EHsc /D_CRT_SECURE_NO_WARNINGS unit_test.cpp ..\src\sha256.cpp ..\src\fov.cpp ..\src\names.cpp ..\src\update.cpp ..\src\download.cpp ..\src\sp_launch.cpp && unit_test.exe
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <assert.h>
#include "../src/util.h"

static float VerticalFov(float fovX, float aspect) { // stock cgame formula: fov_y from fov_x
	return atanf(tanf(fovX * 3.14159265f / 360.0f) / aspect) * 360.0f / 3.14159265f;
}

// Update_WaitForOldGame waits for the process in COD15X_RESTART_PID (a copy of this test, "child")
static void TestRestartWait() {
	char exe[MAX_PATH], args[] = "unit_test child", pid[16];
	GetModuleFileNameA(NULL, exe, sizeof(exe));
	STARTUPINFOA si = { sizeof(si) };
	PROCESS_INFORMATION pi;
	assert(CreateProcessA(exe, args, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi));
	sprintf(pid, "%lu", pi.dwProcessId);
	SetEnvironmentVariableA("COD15X_RESTART_PID", pid);
	Update_WaitForOldGame();
	assert(WaitForSingleObject(pi.hProcess, 0) == WAIT_OBJECT_0);
	assert(!GetEnvironmentVariableA("COD15X_RESTART_PID", pid, sizeof(pid))); // not passed on to later processes

	DWORD start = GetTickCount();
	Update_WaitForOldGame(); // normal start: no wait
	SetEnvironmentVariableA("COD15X_RESTART_PID", "garbage");
	Update_WaitForOldGame();
	assert(GetTickCount() - start < 1000);
}

static int WaitDownload(int* received, const char** error) {
	int status;
	while ((status = Download_Status(received, error)) == DOWNLOAD_RUNNING)
		Sleep(20);
	return status;
}

// Refused addresses and a server that isn't there; with arguments (url, size) a real download to www_test.pk3
static void TestDownload() {
	int received = 0;
	const char* error = "";
	assert(Download_Status(&received, &error) == DOWNLOAD_IDLE);
	assert(!Download_Start("ftp://127.0.0.1/a.pk3", "www_test.pk3", 0));
	assert(!Download_Start("file:///c:/a.pk3", "www_test.pk3", 0) && !Download_Start("", "www_test.pk3", 0) && !Download_Start(NULL, "x", 0));
	assert(Download_Start("http://127.0.0.1:1/a.pk3", "www_test.pk3", 0));
	assert(WaitDownload(&received, &error) == DOWNLOAD_FAILED && !received && *error);
	assert(Download_Status(&received, &error) == DOWNLOAD_IDLE); // reported once
	assert(Download_Start("http://127.0.0.1:1/a.pk3", "www_test.pk3", 0));
	Download_Cancel();
	assert(Download_Status(&received, &error) == DOWNLOAD_IDLE);
	assert(GetFileAttributesA("www_test.pk3") == INVALID_FILE_ATTRIBUTES);
}

int main(int argc, char** argv) {
	if (argc == 4) { // unit_test download <url> <size>: manual
		int received = 0;
		const char* error = "";
		if (!Download_Start(argv[2], "www_test.pk3", atoi(argv[3]))) { printf("refused\n"); return 1; }
		int status = WaitDownload(&received, &error);
		printf("%s %d bytes %s\n", status == DOWNLOAD_DONE ? "done" : "failed", received, status == DOWNLOAD_DONE ? "" : error);
		return status != DOWNLOAD_DONE;
	}
	if (argc > 1) {
		Sleep(1000);
		return 0;
	}
	TestRestartWait();
	DeleteFileA("www_test.pk3");
	TestDownload();
	assert(!Update_CanInstall()); // no update information yet

	char h[65];
	FILE* f = fopen("abc.txt", "wb"); fputs("abc", f); fclose(f);
	f = fopen("empty.txt", "wb"); fclose(f);
	assert(Sys_FileSha256("abc.txt", h) && !strcmp(h, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
	assert(Sys_FileSha256("empty.txt", h) && !strcmp(h, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
	assert(!Sys_FileSha256("missing.txt", h));

	assert(HorPlusFov(80, 4.0f / 3.0f) == 80 && HorPlusFov(80, 5.0f / 4.0f) == 80);
	assert(fabsf(HorPlusFov(80, 16.0f / 9.0f) - 96.42f) < 0.01f);
	for (float fov = 55; fov <= 160; fov += 5) // 16:9 keeps the 4:3 vertical view
		assert(fabsf(VerticalFov(HorPlusFov(fov, 16.0f / 9.0f), 16.0f / 9.0f) - VerticalFov(fov, 4.0f / 3.0f)) < 0.01f);

	assert(HudScale(1024, 768) == 1 && HudScale(1280, 1024) == 1 && HudScale(1440, 1080) == 1);
	assert(fabsf(HudScale(1920, 1080) - 0.75f) < 1e-6f && fabsf(HudScale(2560, 1080) - 0.5625f) < 1e-6f);
	// ui_mp/hud.menu: compass, stance left; weapon name, ammo, health right; cursor hints, full width center
	assert(HudAnchor(-25, 160) == -1 && HudAnchor(100, 40) == -1);
	assert(HudAnchor(242.5f, 320) == 1 && HudAnchor(570, 55) == 1 && HudAnchor(501, 130) == 1);
	assert(HudAnchor(300, 40) == 0 && HudAnchor(0, 640) == 0);

	char host[64];
	strcpy(host, "  !^1My ^7Server"); assert(!strcmp(Com_CleanHostname(host, sizeof(host), false), "My Server"));
	strcpy(host, "^1^2   ");          assert(!strcmp(Com_CleanHostname(host, sizeof(host), false), "Unnamed Server"));
	strcpy(host, "^1^2");             assert(!strcmp(Com_CleanHostname(host, sizeof(host), true), "Unnamed Server"));
	strcpy(host, "^1Red");            assert(!strcmp(Com_CleanHostname(host, sizeof(host), true), "^1Red"));

	char map[64];
	strcpy(map, "mp_carentan");  assert(!strcmp(Com_CleanMapname(map), "Carentan"));
	strcpy(map, "XP_my_map");    assert(!strcmp(Com_CleanMapname(map), "My Map"));
	strcpy(map, "dm_mp_test");   assert(!strcmp(Com_CleanMapname(map), "Dm Mp Test"));

	char gt[16];
	strcpy(gt, "sd");    assert(!strcmp(Com_GametypeName(gt, false), "Search & Destroy"));
	strcpy(gt, "^1ctf"); assert(!strcmp(Com_GametypeName(gt, false), "ctf"));
	assert(!strcmp(Com_GametypeName((char*)"", false), "Unknown Gametype"));

	assert(ParseLatestBuild("{\"url\":\"x\",\"tag_name\":\"v2045\",\"name\":\"CoD 1.5x 2045\"}") == 2045);
	assert(ParseLatestBuild("{\"tag_name\" : \"2046\"}") == 2046);
	assert(ParseLatestBuild("{\"message\":\"Not Found\"}") == 0);
	assert(ParseLatestBuild("{\"tag_name\":\"beta\"}") == 0);
	assert(ParseLatestBuild(NULL) == 0);

	assert(Com_IsSafeDownloadName("main/mp_dust3.pk3") && Com_IsSafeDownloadName("mymod/ZZZ_Sounds.PK3"));
	assert(!Com_IsSafeDownloadName("main/../../evil.pk3") && !Com_IsSafeDownloadName("../main.pk3"));
	assert(!Com_IsSafeDownloadName("main/evil.dll") && !Com_IsSafeDownloadName("main/evil.pk3.exe"));
	assert(!Com_IsSafeDownloadName("C:/Windows/evil.pk3") && !Com_IsSafeDownloadName("main\\evil.pk3"));
	assert(!Com_IsSafeDownloadName("/main/evil.pk3") && !Com_IsSafeDownloadName("main/sub/evil.pk3"));
	assert(!Com_IsSafeDownloadName("evil.pk3") && !Com_IsSafeDownloadName("main/.pk3") && !Com_IsSafeDownloadName(""));
	assert(!Com_IsSafeDownloadName(NULL));

	char sha[65];
	const char* notes = "{\"body\":\"Built by GitHub Actions. **SHA-256** `cod15x.dll`: `AB12cd34ab12cd34ab12cd34ab12cd34ab12cd34ab12cd34ab12cd34ab12cd34`\"}";
	assert(ParseReleaseSha256(notes, sha) && !strcmp(sha, "ab12cd34ab12cd34ab12cd34ab12cd34ab12cd34ab12cd34ab12cd34ab12cd34"));
	assert(!ParseReleaseSha256("{\"body\":\"SHA-256 `abc`\"}", sha) && !ParseReleaseSha256("{\"body\":\"no hash\"}", sha));
	assert(!ParseReleaseSha256("SHA-256 ab12cd34ab12cd34ab12cd34ab12cd34ab12cd34ab12cd34ab12cd34ab12cd34ab", sha)); // 66 hex
	assert(!ParseReleaseSha256(NULL, sha));

	char mpcmd[128];
	const char* mpexe = "I:\\Steam\\Call of Duty\\CoDMP.exe";
	assert(SP_MultiplayerCommandLine("\"I:\\Steam\\Call of Duty\\CoDSP.exe\" +connect 1.2.3.4:28960 +password a b", mpexe, mpcmd, sizeof(mpcmd))
		&& !strcmp(mpcmd, "\"I:\\Steam\\Call of Duty\\CoDMP.exe\" +connect 1.2.3.4:28960 +password a b"));
	assert(SP_MultiplayerCommandLine("CoDSP.exe +set fs_game x +CONNECT\th:1", mpexe, mpcmd, sizeof(mpcmd))
		&& !strcmp(mpcmd, "\"I:\\Steam\\Call of Duty\\CoDMP.exe\" +set fs_game x +CONNECT\th:1"));
	assert(!SP_MultiplayerCommandLine("\"C:\\a +connect b\\CoDSP.exe\"", mpexe, mpcmd, sizeof(mpcmd))); // only in the exe path
	assert(!SP_MultiplayerCommandLine("CoDSP.exe +set connect 1 +connected x +connect", mpexe, mpcmd, sizeof(mpcmd)));
	assert(!SP_MultiplayerCommandLine("CoDSP.exe x+connect a", mpexe, mpcmd, sizeof(mpcmd)) && !SP_MultiplayerCommandLine("CoDSP.exe", mpexe, mpcmd, sizeof(mpcmd)));
	assert(!SP_MultiplayerCommandLine("CoDSP.exe +connect 1.2.3.4:28960", mpexe, mpcmd, 20) && !mpcmd[0]); // too long
	assert(!SP_MultiplayerCommandLine(NULL, mpexe, mpcmd, sizeof(mpcmd)));
	assert(!SP_LaunchMultiplayer("CoDMP.exe") && !SP_LaunchMultiplayer("CoDUOMP.exe")); // unit_test.exe has no +connect and no MP exe next to it

	char hostbuf[16];
	assert(Com_ParseHostPort("master.cod.pm", hostbuf, sizeof(hostbuf), 20510) == 20510 && !strcmp(hostbuf, "master.cod.pm"));
	assert(Com_ParseHostPort("1.2.3.4:28960", hostbuf, sizeof(hostbuf), 20510) == 28960 && !strcmp(hostbuf, "1.2.3.4"));
	assert(!Com_ParseHostPort("", hostbuf, sizeof(hostbuf), 20510) && !Com_ParseHostPort(":20510", hostbuf, sizeof(hostbuf), 20510));
	assert(!Com_ParseHostPort("host:0", hostbuf, sizeof(hostbuf), 20510) && !Com_ParseHostPort("host:99999", hostbuf, sizeof(hostbuf), 20510));
	assert(!Com_ParseHostPort("a.very.long.hostname.example", hostbuf, sizeof(hostbuf), 20510) && !Com_ParseHostPort(NULL, hostbuf, sizeof(hostbuf), 1));

	char chat[64];
	assert(!strcmp(Com_AddChatTime("h \"\x15Jota^7: hola\"", "[12:05]", chat, sizeof(chat)), "h \"\x15[12:05] Jota^7: hola\""));
	assert(!strcmp(Com_AddChatTime("i \"Team: go\"", "[01:00]", chat, sizeof(chat)), "i \"[01:00] Team: go\""));
	const char* other = "cs 1 \"x\"";
	assert(Com_AddChatTime(other, "[12:05]", chat, sizeof(chat)) == other);
	const char* hud = "hud \"x\""; // starts with h but is not chat
	assert(Com_AddChatTime(hud, "[12:05]", chat, sizeof(chat)) == hud);
	const char* tight = "h \"0123456789012345678901234567890123456789012345678901234\"";
	assert(Com_AddChatTime(tight, "[12:05]", chat, sizeof(chat)) == tight);
	assert(Com_AddChatTime(NULL, "[12:05]", chat, sizeof(chat)) == NULL);

	assert(Con_IsSavedHistoryLine("/connect 1.2.3.4") && Con_IsSavedHistoryLine("cg_fov 90"));
	assert(!Con_IsSavedHistoryLine("") && !Con_IsSavedHistoryLine("  /") && !Con_IsSavedHistoryLine(NULL));
	assert(!Con_IsSavedHistoryLine("/rcon login secret") && !Con_IsSavedHistoryLine("RCON status"));
	assert(!Con_IsSavedHistoryLine("/set rconPassword x") && !Con_IsSavedHistoryLine("password abc"));

	assert(Com_ContainsNoCase("cg_Fov", "FOV") && Com_ContainsNoCase("abc", "") && !Com_ContainsNoCase("ab", "abc") && !Com_ContainsNoCase("", "a"));
	assert(Con_IsSecretCvar("rconPassword") && Con_IsSecretCvar("g_password") && Con_IsSecretCvar("cl_cdkey") && !Con_IsSecretCvar("cg_fov"));

	int item, menu;
	const char* menuText = "{ menuDef { a \"}\" /* } */ } // }\n} // end }";
	assert(Menu_FindInsertPoints(menuText, &item, &menu) && item == 26 && menu == 33);
	assert(!Menu_FindInsertPoints("{ }", &item, &menu) && !Menu_FindInsertPoints("", &item, &menu));

	assert(PickRefreshRate(true, true, 0, 0, 0, 144) == 144);    // automatic: the desktop rate
	assert(PickRefreshRate(true, true, 0, 60, 144, 144) == 60);  // the player's r_displayRefresh wins over automatic
	assert(PickRefreshRate(true, false, 0, 144, 144, 144) == 0); // non-native mode: undo ours
	assert(PickRefreshRate(true, false, 75, 144, 144, 144) == 75 && PickRefreshRate(true, true, 0, 75, 75, 144) == 144);
	assert(PickRefreshRate(false, true, 75, 75, 75, 144) == 0 && PickRefreshRate(false, true, 75, 60, 0, 144) == 60); // windowed

	printf("ok\n");
	return 0;
}
