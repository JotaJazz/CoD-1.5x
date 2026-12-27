#pragma once

// Code without game calls: plain C++ and Win32, linked by the tests (tests/) as well as the DLL.

// sha256.cpp
bool Sys_FileSha256(const char* path, char hex[65]);

// fov.cpp
float HorPlusFov(float fov, float aspect);
float HudScale(int width, int height);
int HudAnchor(float x, float w);
int PickRefreshRate(bool fullscreen, bool native, int chosen, int current, int setByUs, int desktop);

// names.cpp
char* Q_CleanStr(char* string, bool colors = false);
char* Com_CleanHostname(char* string, int size, bool colors);
char* Com_CleanMapname(char* mapname);
const char* Com_GametypeName(char* gt, bool colors = false);
bool Com_IsSafeDownloadName(const char* name);
int Com_ParseHostPort(const char* address, char* host, int hostSize, int defaultPort);
const char* Com_AddChatTime(const char* cmd, const char* time, char* out, int size);
bool Menu_FindInsertPoints(const char* text, int* item, int* menu);
bool Con_IsSavedHistoryLine(const char* line);
bool Com_ContainsNoCase(const char* text, const char* part);
bool Con_IsSecretCvar(const char* name);

// update.cpp
int ParseLatestBuild(const char* json);
bool ParseReleaseSha256(const char* json, char hex[65]);
void Update_Start();
int Update_LatestBuild();
bool Update_CanInstall();
bool Update_Install();
enum { UPDATE_IDLE, UPDATE_RUNNING, UPDATE_DONE, UPDATE_FAILED, UPDATE_REPORTED }; // REPORTED: done and already reported
int Update_Status(const char** message);
void Update_Cleanup();
void Update_RestartOnExit();
void Update_Relaunch();
void Update_WaitForOldGame();

// download.cpp
enum { DOWNLOAD_RUNNING, DOWNLOAD_DONE, DOWNLOAD_FAILED, DOWNLOAD_IDLE }; // the first three as the engine's dlStatus_t
bool Download_Start(const char* url, const char* target, int expected);
int Download_Status(int* received, const char** error);
void Download_Cancel();

// sp_launch.cpp
bool SP_MultiplayerCommandLine(const char* cmdline, const char* mpExe, char* out, int size);
bool SP_LaunchMultiplayer(const char* mpName);

// crash.cpp
void Crash_Init();
