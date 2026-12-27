#include "client.h"

// What comes from and goes to the servers: downloads, the master server query, chat.

// CL_NextDownload -> CL_BeginDownload(localName in eax, remoteName on the stack): the local name comes
// from the server and decides where the file is written. Drop the connection instead of writing outside.
static void __cdecl CL_CheckDownloadName(const char* localName) {
	if (!Com_IsSafeDownloadName(localName))
		Com_Error(ERR_DROP, "Server tried to download a file with an unsafe name:\n%.100s", localName ? localName : "");
}

// CL_ParseDownload reads a block of up to 32767 bytes (a signed 16-bit length sent by the server) into a
// stack buffer the size of one network message. MSG_ReadData writes the whole declared length even when
// the packet is shorter, so a server claiming a block bigger than a message overflows the buffer and the
// return address. A real block never exceeds the message it arrived in, so drop the connection above that.
static DWORD msgReadData; // MSG_ReadData (eax = msg, edx = dest, ecx = length), set by CL_InitNetHooks

static void __cdecl CL_DownloadBlockTooBig(int size) {
	Com_Error(ERR_DROP, "Server sent an oversized download block (%d bytes)", size);
}

__declspec(naked) void CL_ReadDownloadBlockStub() {
	__asm {
		cmp ecx, MAX_MSGLEN
		ja toobig
		jmp msgReadData
	toobig:
		push ecx
		call CL_DownloadBlockTooBig // ERR_DROP, never returns
	}
}

static DWORD clBeginDownload, cmdTokenizeString; // set by CL_InitNetHooks

__declspec(naked) void CL_BeginDownloadStub() {
	__asm {
		push eax
		push eax
		call CL_CheckDownloadName
		add esp, 4
		pop eax
		jmp clBeginDownload
	}
}

// The server list only asks codmaster.activision.com. Send the same getservers query to a second
// master (cl_masterServer2, empty = off) so the list still fills if Activision's goes away; the engine
// merges both answers and skips servers it already has.
typedef void(__cdecl* NET_OutOfBandPrint_t)(int sock, netadr_t adr, const char* format, ...);
void __cdecl CL_RequestServers(int sock, netadr_t adr, const char* query) {
	NET_OutOfBandPrint_t NET_OutOfBandPrint = (NET_OutOfBandPrint_t)0x44C290;
	NET_OutOfBandPrint(sock, adr, query); // the engine passes the query as the format, keep that

	char host[256];
	int port = Com_ParseHostPort(Cvar_Get("cl_masterServer2", "master.cod.pm", CVAR_ARCHIVE)->string, host, sizeof(host), 20510);
	if (!port)
		return;
	hostent* h = gethostbyname(host); // blocks like the engine's own lookup of the Activision master
	if (!h || h->h_addrtype != AF_INET) {
		Com_Printf("Couldn't resolve cl_masterServer2 %s\n", host);
		return;
	}
	netadr_t master = { NA_IP };
	memcpy(master.ip, h->h_addr_list[0], 4);
	master.port = htons((u_short)port);
	Com_Printf("Requesting servers from %s...\n", host);
	NET_OutOfBandPrint(sock, master, query);
}

// Time of day in front of chat messages (cg_chattime), in the chat area and the console alike.
static const char* __cdecl CL_ChatTime(const char* cmd) {
	static char out[1100]; // a server command is at most 1024
	static cvar_t* cg_chattime;
	if (!cg_chattime)
		cg_chattime = Cvar_Get("cg_chattime", "1", CVAR_ARCHIVE);
	if (!cg_chattime->integer)
		return cmd;
	SYSTEMTIME now;
	GetLocalTime(&now);
	char time[16];
	_snprintf(time, sizeof(time), "^7[%02d:%02d]", now.wHour, now.wMinute);
	time[sizeof(time) - 1] = 0;
	return Com_AddChatTime(cmd, time, out, sizeof(out));
}

// CL_GetServerCommand: Cmd_TokenizeString(command in eax, one stack arg) before cgame reads it
__declspec(naked) void CL_TokenizeServerCommandStub() {
	__asm {
		push eax
		call CL_ChatTime
		add esp, 4
		jmp cmdTokenizeString
	}
}

void CL_InitNetHooks() {
	clBeginDownload = ADDR(0x410D50, 0, 0x411AC0);
	cmdTokenizeString = ADDR(0x42A700, 0, 0x42C240);
	msgReadData = ADDR(0x447CE0, 0, 0x449D90);
	__call(ADDR(0x410E76, 0, 0x411BE6), (int)CL_BeginDownloadStub); // only caller, in CL_NextDownload
	__call(ADDR(0x4016E4, 0, 0x4016F4), (int)CL_TokenizeServerCommandStub); // chat time, see CL_ChatTime
	__call(ADDR(0x417E7C, 0, 0x4192DE), (int)CL_ReadDownloadBlockStub); // the only MSG_ReadData call, in CL_ParseDownload
}

// HTTP server downloads (sv_wwwDownload): the engine's old HTTP library (libwww) has no HTTPS. These two
// replace its start and per-frame step. When they fail the engine falls back to the slow download from
// the game server by itself.
int __cdecl DL_BeginDownload(const char* localName, const char* url, int debug) {
	if (!Download_Start(url, localName, clc_downloadSize)) {
		Com_Printf("^3Can't download from %.200s: only http and https are supported\n", url ? url : "");
		return 0;
	}
	Com_Printf("Downloading %.200s\n", url);
	Cvar_SetForce("cl_downloadName", url);
	return 1;
}

int __cdecl DL_DownloadLoop() {
	int received = 0;
	const char* error = "";
	int status = Download_Status(&received, &error);
	if (status == DOWNLOAD_IDLE)
		return DOWNLOAD_DONE; // as the engine's
	Cvar_SetForce("cl_downloadCount", va("%d", received));
	if (status == DOWNLOAD_RUNNING)
		return status;

	Cvar_SetForce("ui_dl_running", "0");
	if (status == DOWNLOAD_FAILED)
		Com_Printf("^3HTTP download failed: %s\n", error);
	return status;
}

// the player left the server: the engine stops asking for the download
void CL_DownloadFrame() {
	if (*cls_state == CA_DISCONNECTED && !clc_wwwDisconnected)
		Download_Cancel();
}
