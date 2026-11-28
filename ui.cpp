#include "client.h"

DWORD ui_mp;

#define UI_FILE_OFF(x) (ui_mp + (x - 0x40000000))

void UI_Init(DWORD base) {
	ui_mp = base;

	PATCH_PUSH_STRING_PTR_VALUE(UI_FILE_OFF(0X4000BD0B), "1.5x");
	PATCH_PUSH_STRING_PTR_VALUE(UI_FILE_OFF(0X4000ED65), "1.5x");

	// update popup (cl_update.cpp): UI_SET_ACTIVE_MENU 9 opens a menu that doesn't exist, "autoupdate"
	PATCH_PUSH_STRING_PTR_VALUE(UI_FILE_OFF(0x4000E250), "auconfirm"); // mov eax, "autoupdate"
	__jmp(UI_FILE_OFF(0x40011920), (int)UI_GetAutoUpdate); // menu command getautoupdate
}
