#include "client.h"

static int(__stdcall *main)(HINSTANCE, HINSTANCE, LPSTR, int) = (int(__stdcall*)(HINSTANCE, HINSTANCE, LPSTR, int))0x4694B0;

extern "C" bool bClosing = false;

void Sys_Unload() {
	bClosing = true;
	static bool unloaded = false;

	if (unloaded)
		return;
	unloaded = true;

	CL_DiscordShutdown();
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
	Crash_Init();
	Update_WaitForOldGame();

	SetProcessDPIAware(); // otherwise Windows bitmap-scales the game window above 100% scaling

	CL_DiscordInitialize();

	return main(hInstance, hPrevInstance, lpCmdLine, nCmdShow);
}
