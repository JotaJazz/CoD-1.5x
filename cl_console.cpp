#include "client.h"

// Console history (up/down arrow) survives restarts: Main\console_history.txt, saved on quit.
// The engine keeps 32 field_t entries (0x11c bytes, text at +0x1c) and copies one into the console
// field on recall, so each loaded entry is built the way the engine resets the field after Enter.
#define CON_HISTORY ((BYTE*)0x14896E0)
#define CON_HISTORY_SIZE 32
#define CON_FIELD_SIZE 0x11C
#define CON_NEXT_HISTORY (*(int*)0x148884C)
#define CON_HISTORY_LINE (*(int*)0x1488844)

static void Con_HistoryPath(char* path, int size) {
	GetModuleFileNameA(NULL, path, size);
	char* slash = strrchr(path, '\\');
	_snprintf(slash ? slash + 1 : path, size - (slash ? (int)(slash + 1 - path) : 0) - 1, "Main\\console_history.txt");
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
		((int*)field)[3] = *(int*)0x5BCD38;
		((int*)field)[4] = *(int*)0x5BCD3C;
		((int*)field)[5] = *(int*)0x5BCD40;
		((int*)field)[6] = 1;
		count++;
	}
	fclose(f);
	CON_NEXT_HISTORY = CON_HISTORY_LINE = count;
}
