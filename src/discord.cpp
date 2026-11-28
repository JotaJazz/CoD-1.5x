#include "client.h"
#pragma comment(lib, "libs/discord/discord-rpc.lib")
#include "../libs/discord/discord_rpc.h"
#include "../libs/discord/discord_register.h"

// Reference: https://github.com/callofduty4x/CoD4x_Client_pub

// The Discord application has no uploaded assets; Discord accepts an image URL instead of an asset key.
#define DISCORD_LOGO "https://raw.githubusercontent.com/JotaJazz/CoD-1.5x/main/assets/discord-logo.png"

static void Discord_Status(const char* state) {
	DiscordRichPresence discordPresence;
	memset(&discordPresence, 0, sizeof(discordPresence));
	discordPresence.state = state;
	discordPresence.largeImageKey = DISCORD_LOGO;

	Discord_UpdatePresence(&discordPresence);
}

static void Discord_StatusPlaying() {
	char hostname[64], mapname[64], gametype[64]; // own copies: cleaned in place
	Q_strncpyz(hostname, Info_ValueForKey(cs0, "sv_hostname"), sizeof(hostname));
	Q_strncpyz(mapname, Info_ValueForKey(cs0, "mapname"), sizeof(mapname));
	Q_strncpyz(gametype, Info_ValueForKey(cs0, "g_gametype"), sizeof(gametype));

	DiscordRichPresence discordPresence;
	memset(&discordPresence, 0, sizeof(discordPresence));
	discordPresence.state = Com_GametypeName(gametype, false);
	discordPresence.details = Com_CleanHostname(hostname, sizeof(hostname), false);
	discordPresence.largeImageKey = DISCORD_LOGO;
	discordPresence.largeImageText = Com_CleanMapname(mapname);

	int player_count = cgame_mp ? *(int*)CGAME_OFF(0x3020F7B0) : 0;
	if (player_count > 0 && player_count < 65) {
		discordPresence.partySize = player_count;
		discordPresence.partyMax = atoi(Info_ValueForKey(cs0, "sv_maxclients"));
	}

	Discord_UpdatePresence(&discordPresence);
}

void CL_DiscordInitialize() {
	DiscordEventHandlers handlers;
	memset(&handlers, 0, sizeof(handlers));
	Discord_Initialize("1393986752221282394", &handlers, 1, NULL);

	Discord_Status("Looking to play");
}

void CL_DiscordFrame() {
	static unsigned int nextUpdateTime;
	if (nextUpdateTime >= *cls_realtime)
		return;
	nextUpdateTime = *cls_realtime + 10 * 1000; // 10 seconds

	if (*clc_demoplaying)
		Discord_Status("Watching a demo");
	else if (*cls_state == 6) // CA_ACTIVE
		Discord_StatusPlaying();
	else
		Discord_Status("Looking to play");
}

void CL_DiscordShutdown() {
	Discord_Shutdown();
}
