#include "client.h"
#include <algorithm>
#include <string>
#include <vector>

// The CoD 1.5x page of the options menu (cod15x/cod15x.menu). The game reads its .menu files through one
// script loader; when it opens ui_mp/options.menu we give it the same text plus our page and a button for it.
// Nothing is installed or changed on disk, and pure servers have no file to refuse.

static const char menuPage[] =
#include "cod15x/cod15x.menu"
;

static const char menuButton[] = R"MENU(
	itemDef
	{
		name resume
		text "CoD 1.5x"
		type 1
		style 0
		textstyle 3
		textscale .35
		rect 385 335 240 13
		textalign 0
		textalignx 0
		textaligny 12
		forecolor .9 .9 .9 1
		visible 1
		textfont 1
		mouseEnter { play "mouse_over"; }
		action { play "mouse_click"; close options_menu; open options_cod15x; }
	}
)MENU";

typedef int(__cdecl* FS_FOpenFileRead_t)(const char* name, int* file, int unique);
typedef int(__cdecl* FS_Read_t)(void* buffer, int len, int file);
#define FS_FOpenFileRead ((FS_FOpenFileRead_t)ADDR(0x42F4C0, 0, 0x430E90))
#define FS_Read ((FS_Read_t)ADDR(0x42C610, 0, 0x42E1C0))

static std::string menuText; // options.menu with our page, while the loader reads it

// The rates of the monitor at its native resolution, for a cvarFloatList
static std::string Menu_RefreshRates() {
	std::string list = "\"Auto\" 0";
	int width, height;
	if (!GetDesktopResolution(&width, &height))
		return list;

	std::vector<DWORD> rates;
	DEVMODEA dm = { 0 };
	dm.dmSize = sizeof(dm);
	for (int i = 0; EnumDisplaySettingsA(NULL, i, &dm); i++)
		if (dm.dmPelsWidth == width && dm.dmPelsHeight == height && dm.dmDisplayFrequency > 1)
			rates.push_back(dm.dmDisplayFrequency);
	std::sort(rates.rbegin(), rates.rend());
	rates.erase(std::unique(rates.begin(), rates.end()), rates.end());
	for (size_t i = 0; i < rates.size() && i < 30; i++) // the ui takes 32 values per item
		list += va(" \"%d Hz\" %d", rates[i], rates[i]);
	return list;
}

static int __cdecl Menu_OpenScript(const char* name, int* file, int unique) {
	menuText.clear();
	int len = FS_FOpenFileRead(name, file, unique);
	if (!*file || len <= 0 || _stricmp(name, "ui_mp/options.menu"))
		return len;

	menuText.resize(len);
	FS_Read(&menuText[0], len, *file);
	int item, menu;
	if (Menu_FindInsertPoints(menuText.c_str(), &item, &menu)) {
		menuText.insert(menu + 1, "\n"); // a last brace without a newline
		menuText.insert(menu, "\n#define COD15X_REFRESH_RATES " + Menu_RefreshRates() + "\n" + menuPage);
		menuText.insert(item, menuButton);
	}
	return menuText.size();
}

static int __cdecl Menu_ReadScript(void* buffer, int len, int file) {
	if (menuText.empty())
		return FS_Read(buffer, len, file);
	memcpy(buffer, menuText.data(), len); // len is what Menu_OpenScript returned
	menuText.clear();
	return len;
}

void Menu_Init() {
	__call(ADDR(0x44687B, 0, 0x4489B6), (int)Menu_OpenScript);
	__call(ADDR(0x446962, 0, 0x448A76), (int)Menu_ReadScript);
}

// The page edits copies of the video settings: they are latched, and only take effect together with Apply
static void Menu_LoadSettings() {
	// not registered until a map or the first use; the page would show them as off
	static const char* onByDefault[] = { "cg_widescreenfov", "cg_xui_fps", "cg_chattime", "m_rawinput", "cl_wwwDownload", "cl_updatecheck" };
	for (int i = 0; i < sizeof(onByDefault) / sizeof(onByDefault[0]); i++)
		Cvar_Get(onByDefault[i], "1", CVAR_ARCHIVE);

	int mode = Cvar_VariableIntegerValue("r_mode");
	bool borderless = Cvar_VariableIntegerValue("r_borderless") != 0;
	Cvar_Set("ui_x_mode", va("%d", mode == 11 ? 10 : mode)); // both are the native resolution
	Cvar_Set("ui_x_display", borderless ? "2" : Cvar_VariableIntegerValue("r_fullscreen") ? "1" : "0");
	Cvar_Set("ui_x_refresh", va("%d", Cvar_VariableIntegerValue("r_refreshRate")));
}

static void Menu_ApplySettings() {
	if (!Cvar_FindVar("ui_x_mode"))
		return; // typed in the console before opening the page
	int display = Cvar_VariableIntegerValue("ui_x_display");
	Cvar_Set("r_refreshRate", va("%d", Cvar_VariableIntegerValue("ui_x_refresh")));
	if (display == 2)
		R_SetBorderless();
	else {
		Cvar_Set("r_borderless", "0");
		Cvar_Set("r_fullscreen", display ? "1" : "0");
		Cvar_Set("r_mode", va("%d", Cvar_VariableIntegerValue("ui_x_mode")));
	}
	Cmd_ExecuteString("vid_restart");
}

// /cod15x opens the page; the page itself runs "cod15x load" and "cod15x apply"
void Cmd_Menu() {
	const char* action = Cmd_Argc() > 1 ? Cmd_Argv(1) : "";
	if (!strcmp(action, "load"))
		Menu_LoadSettings();
	else if (!strcmp(action, "apply"))
		Menu_ApplySettings();
	else if (!ui_updateMenuName)
		Com_Printf("The menu can't be opened with this ui DLL.\n");
	else {
		UI_SetActiveMenu(*cls_state == CA_DISCONNECTED ? 1 : 2); // main or in-game menu: gives the menus the input
		const char* updateMenu = *ui_updateMenuName;
		*ui_updateMenuName = "options_cod15x";
		UI_SetActiveMenu(9);
		*ui_updateMenuName = updateMenu;
	}
}
