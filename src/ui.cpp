#include "client.h"

DWORD ui_mp;
const char** ui_updateMenuName;

#define UI_FILE_OFF(x) (ui_mp + (x - 0x40000000))

void UI_Init(DWORD base) {
	ui_mp = base;

	PATCH_PUSH_STRING_PTR_VALUE(UI_FILE_OFF(0X4000BD0B), "1.5x");
	PATCH_PUSH_STRING_PTR_VALUE(UI_FILE_OFF(0X4000ED65), "1.5x");

	// update popup (cl_update.cpp): UI_SET_ACTIVE_MENU 9 opens a menu that doesn't exist, "autoupdate"
	PATCH_PUSH_STRING_PTR_VALUE(UI_FILE_OFF(0x4000E250), "auconfirm"); // mov eax, "autoupdate"
	ui_updateMenuName = (const char**)UI_FILE_OFF(0x4000E251);
	__jmp(UI_FILE_OFF(0x40011920), (int)UI_GetAutoUpdate); // menu command getautoupdate
}

// uo_ui_mp_x86.dll 1.51: only used to open our menu page (Cmd_Menu)
void UI_InitUO(DWORD base) {
	ui_updateMenuName = (const char**)(base + 0x10203); // mov ebx, "autoupdate"
}

void UI_SetActiveMenu(int menu) {
	DWORD vm = *(DWORD*)ADDR(0x18E2B5C, 0, 0x4957F24); // uivm
	DWORD call = ADDR(0x465770, 0, 0x468890);          // VM_Call
	__asm {
		push menu
		push 7 // UI_SET_ACTIVE_MENU
		mov eax, vm
		mov ecx, call
		call ecx
		add esp, 8
	}
}
