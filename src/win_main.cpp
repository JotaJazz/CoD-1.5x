#include "client.h"

typedef int(__stdcall* WinMain_t)(HINSTANCE, HINSTANCE, LPSTR, int);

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

	if (!cod_sp && !cod_uo && !cod_uosp) // the presence reads 1.5 server info
		CL_DiscordInitialize();

	WinMain_t main = (WinMain_t)ADDR4(0x4694B0, 0x452D60, 0x46C5C0, 0x455050);
	return main(hInstance, hPrevInstance, lpCmdLine, nCmdShow);
}
