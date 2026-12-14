#include "client.h"

// Console history (up/down arrow) survives restarts: Main\console_history.txt (uo\ in United Offensive), saved on quit.
// The engine keeps 32 field_t entries (0x11c bytes, text at +0x1c) and copies one into the console
// field on recall, so each loaded entry is built the way the engine resets the field after Enter.
#define CON_HISTORY ((BYTE*)ADDR(0x14896E0, 0, 0x4E1A840))
#define CON_HISTORY_SIZE 32
#define CON_FIELD_SIZE 0x11C
#define CON_NEXT_HISTORY (*(int*)ADDR(0x148884C, 0, 0x4E199B0))
#define CON_HISTORY_LINE (*(int*)ADDR(0x1488844, 0, 0x4E199A8))

static void Con_HistoryPath(char* path, int size) {
	GetModuleFileNameA(NULL, path, size);
	char* slash = strrchr(path, '\\');
	_snprintf(slash ? slash + 1 : path, size - (slash ? (int)(slash + 1 - path) : 0) - 1, cod_uo ? "uo\\console_history.txt" : "Main\\console_history.txt");
	path[size - 1] = 0;
}

void Con_SaveHistory() {
	char path[MAX_PATH];
	Con_HistoryPath(path, sizeof(path));
	FILE* f = fopen(path, "w");
	if (!f)
		return;
	int first = max(0, CON_NEXT_HISTORY - CON_HISTORY_SIZE);
	for (int i = first; i < CON_NEXT_HISTORY; i++) {
		const char* line = (const char*)CON_HISTORY + (i % CON_HISTORY_SIZE) * CON_FIELD_SIZE + 0x1C;
		if (Con_IsSavedHistoryLine(line))
			fprintf(f, "%.255s\n", line);
	}
	fclose(f);
}

void Con_LoadHistory() {
	char path[MAX_PATH], line[512];
	Con_HistoryPath(path, sizeof(path));
	FILE* f = fopen(path, "r");
	if (!f)
		return;
	int count = 0;
	while (count < CON_HISTORY_SIZE && fgets(line, sizeof(line), f)) {
		line[strcspn(line, "\r\n")] = 0;
		if (!*line)
			continue;
		BYTE* field = CON_HISTORY + count * CON_FIELD_SIZE;
		memset(field, 0, CON_FIELD_SIZE);
		strncpy((char*)field + 0x1C, line, 255);
		((int*)field)[0] = strlen((char*)field + 0x1C); // cursor at the end
		((int*)field)[2] = 0x100;                       // as after Enter (CL_KeyDownEvent, 0x40DF01)
		((int*)field)[3] = *(int*)ADDR(0x5BCD38, 0, 0x5C3D58);
		((int*)field)[4] = *(int*)ADDR(0x5BCD3C, 0, 0x5C3D5C);
		((int*)field)[5] = *(int*)ADDR(0x5BCD40, 0, 0x5C3D60);
		((int*)field)[6] = 1;
		count++;
	}
	fclose(f);
	CON_NEXT_HISTORY = CON_HISTORY_LINE = count;
}

// Tab in the console: the engine lists the commands and cvars that start with the text. Here cvars are
// listed with their value, and when nothing starts with the text, what contains it is listed.
#define CON_FIELD_TEXT ((const char*)ADDR(0x148887C, 0, 0x4E199DC))
#define completionMatches (*(int*)ADDR(0x8BBD28, 0, 0x8CE0C8))
#define completionString (*(const char**)ADDR(0x8BC138, 0, 0x8CE4D8)) // what is being completed, without the slash
#define completionPrefix ((const char*)ADDR(0x8BBD38, 0, 0x8CE0D8))   // common start of all the matches
#define cvar_vars (*(cvar_t**)ADDR(0x1912AE4, 0, 0x4927E98))
struct cmd_t { cmd_t* next; const char* name; };
#define cmd_functions (*(cmd_t**)ADDR(0x8D2618, 0, 0x964DB8))

static void Con_PrintCvar(const cvar_t* var) {
	if (Con_IsSecretCvar(var->name))
		Com_Printf("    %s\n", var->name);
	else if (!strcmp(var->string, var->resetString))
		Com_Printf("    %s ^7\"%.80s^7\"\n", var->name, var->string);
	else
		Com_Printf("    %s ^7\"%.80s^7\" (default \"%.80s^7\")\n", var->name, var->string, var->resetString);
}

void __cdecl Con_PrintCvarMatch(const char* name) {
	cvar_t* var = _strnicmp(name, completionPrefix, strlen(completionPrefix)) ? NULL : Cvar_FindVar(name);
	if (var)
		Con_PrintCvar(var);
}

void Con_CompleteCommand() {
	completionMatches = -1; // the engine only counts when it completes a command or cvar name
	((void(*)())ADDR(0x40D9B0, 0, 0x40E0B0))();
	if (completionMatches != 0 || strlen(completionString) < 2)
		return;

	bool found = false;
	for (cmd_t* cmd = cmd_functions; cmd; cmd = cmd->next) {
		if (!Com_ContainsNoCase(cmd->name, completionString))
			continue;
		if (!found) Com_Printf("]%s\n", CON_FIELD_TEXT);
		found = true;
		Com_Printf("    %s\n", cmd->name);
	}
	for (cvar_t* var = cvar_vars; var; var = var->next) {
		if (!Com_ContainsNoCase(var->name, completionString))
			continue;
		if (!found) Com_Printf("]%s\n", CON_FIELD_TEXT);
		found = true;
		Con_PrintCvar(var);
	}
}
