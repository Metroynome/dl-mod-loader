#include "include/game.h"
#include <libdl/game.h>
#include <libdl/hud.h>
#include <libdl/radar.h>
#include <libdl/graphics.h>
#include <libdl/stdio.h>
#include <libdl/team.h>
#include <libdl/time.h>
#include <libdl/ui.h>

void markRadar(Moby* mob, int type, int team)
{
	if (type < 0 || type > 17)
		return;
	int id = radarGetBlipIndex(mob);
	if (id >= 0 && id < RADAR_BLIPS_ARRAY_SIZE) {
		RadarBlip* blip = radarGetBlips() + id;
		blip->X = mob->Position[0];
		blip->Y = mob->Position[1];
		blip->Life = 31;
		blip->Team = team;
		blip->Type = type;
	}
}

/* The map updates vendor, mystery box, upgrade and drop blips itself. */
void updateStationRadar(void)
{
	static int refresh;
	if (refresh > 0) {
		--refresh;
		return;
	}
	refresh = 14;
	Moby* end = mobyListGetEnd();
	for (Moby* m = mobyListGetStart(); m && m < end; ++m) {
		if (mobyIsDestroyed(m) || !m->DrawDist || (m->ModeBits & MOBY_MODE_BIT_DISABLED))
			continue;
		if (map.mountainPass) {
			switch (m->OClass) {
				case 0x263a: markRadar(m, 4, TEAM_GREEN); break;
				case 0x01f7:
					if (!state.bank && m->PVar && (u32)m->PUpdate == 0x01b91a30)
						state.bank = m;
					markRadar(m, 5, TEAM_YELLOW);
					break;
				case 0x2635: markRadar(m, 4, TEAM_YELLOW); break;
				case MOBY_ID_TELEPORT_PAD:
					if (m->State == 1)
						markRadar(m, 5, TEAM_AQUA);
					break;
			}
		}
		switch (m->OClass) {
			case 0x2124: markRadar(m, 14, TEAM_YELLOW); break;
			case 0x2643: markRadar(m, 5, TEAM_PURPLE); break;
			case 0x1af2: /* Health box with a hidden orb. */
			case 0x1af3: markRadar(m, 4, TEAM_GREEN); break;
		}
	}
}

static void hudText(float x, float y, float scale, u32 color, const char* text)
{
	gfxScreenSpaceText(x + 1, y + 1, scale, scale, 0x60000000, text, -1, 1);
	gfxScreenSpaceText(x, y, scale, scale, color, text, -1, 1);
}

/* Horizon item definitions. Types 0 and 1 are
 * passive and auto-consumed items, respectively. */
static void drawInventory(survivalPlayer_t* stats, float bottom)
{
	if (!map.items || map.itemCount > 64 || map.itemStride < 0x6c)
		return;
	int ids[16], n = 0;
	for (int i = 0; i < map.itemCount && n < 16; ++i) {
		if (stats->itemCounts[i] > 0 && (EE_WORD(map.items + 0x68 + i * map.itemStride) <= 1))
			ids[n++] = i;
	}
	for (int i = 0; i < n; ++i) {
		int id = ids[i];
		float size = 16;
		float x = SCREEN_WIDTH * .5f - n * 10 + i * 20 + 2;
		float y = bottom - size - 12;
		gfxSetupGifPaging(0);
		u64 tex = gfxGetFrameTex(EE_WORD(map.items + 0x60 + id * map.itemStride));
		if (!tex) {
			gfxDoGifPaging();
			continue;
		}
		gfxDrawSprite(x + 1, y + 1, size, size, 0, 0, gfxGetTexWidth(tex), gfxGetTexHeight(tex),
		              0x40000000, tex);
		gfxDrawSprite(x, y, size, size, 0, 0, gfxGetTexWidth(tex), gfxGetTexHeight(tex),
		              EE_WORD(map.items + 0x64 + id * map.itemStride), tex);
		gfxDoGifPaging();
		if (stats->itemCounts[id] == 1)
			continue;
		char count[12];
		sprintf(count, "%d", stats->itemCounts[id]);
		hudText(x + size * .5f, y + size, .6f, 0x8000ffff, count);
	}
}

/* Only redirect the local HUD read. Leave campaign currency untouched. */
/* Select the solo HUD before the level builds its canvas. */
void prepareSurvivalHud(void)
{
	if (playerGetNumLocals() == 1 && EE_WORD(0x0054ffc0) == 0x0c15036c && EE_WORD(0x00550054) == 0x26450030) {
		EE_WORD(0x0054ffc0) = 0x0000102d;
		EE_WORD(0x00550054) = 0x26450000;
		loader->flushCache(0);
		loader->flushCache(2);
	}
}

static void setSurvivalHud(int enabled)
{
	static int installed;
	static u32 oldRed, oldAqua;
	static int oldCounter, oldScore;
	u32 ptr = (u32)&state.players[0].bolts;
	u32 hi = 0x3c030000 | ((ptr + 0x8000) >> 16);
	u32 lo = 0x8c650000 | (ptr & 0xffff);
	if (enabled == installed)
		return;
	if (enabled) {
		if (EE_WORD(0x00557c00) != 0x3c030017 || EE_WORD(0x00557c04) != 0x8c651b40)
			return;
		PlayerHUDFlags* flags = hudGetPlayerFlags(0);
		if (!flags || !flags->Flags.Raw)
			return;
		oldRed = EE_WORD(0x00391978);
		oldAqua = EE_WORD(0x0039197c);
		EE_WORD(0x00391978) = 0x802020e0;
		EE_WORD(0x0039197c) = 0x80e0e040;
		oldCounter = flags->Flags.BoltCounter;
		oldScore = flags->Flags.NormalScoreboard;
		prepareSurvivalHud();
		EE_WORD(0x00557c00) = hi;
		EE_WORD(0x00557c04) = lo;
	} else {
		installed = 0;
		if (EE_WORD(0x00391978) == 0x802020e0)
			EE_WORD(0x00391978) = oldRed;
		if (EE_WORD(0x0039197c) == 0x80e0e040)
			EE_WORD(0x0039197c) = oldAqua;
		if (EE_WORD(0x00557c00) != hi || EE_WORD(0x00557c04) != lo)
			return;
		if (EE_WORD(0x0054ffc0) == 0x0000102d && EE_WORD(0x00550054) == 0x26450000) {
			EE_WORD(0x0054ffc0) = 0x0c15036c;
			EE_WORD(0x00550054) = 0x26450030;
		}
		EE_WORD(0x00557c00) = 0x3c030017;
		EE_WORD(0x00557c04) = 0x8c651b40;
		if (isInGame()) {
			PlayerHUDFlags* flags = hudGetPlayerFlags(0);
			if (flags) {
				flags->Flags.BoltCounter = oldCounter;
				flags->Flags.NormalScoreboard = oldScore;
			}
		}
	}
	installed = enabled;
	loader->flushCache(0);
	loader->flushCache(2);
}

/* Horizon places the spendable balance directly below the bolt counter. */
static void drawDreadTokens(void)
{
	const float x = 457, y = 54;
	char amount[16];
	sprintf(amount, "%d", state.players[0].tokens);
	gfxScreenSpaceText(x + 2, y + 10, 1, 1, 0x40000000, amount, -1, 2);
	gfxScreenSpaceText(x, y + 8, 1, 1, 0x80c0c0c0, amount, -1, 2);

	gfxSetupGifPaging(0);
	u64 tex = gfxGetFrameTex(32);
	if (tex) {
		gfxDrawSprite(x + 7, y + 2, 32, 32, 0, 0, 32, 32, 0x40000000, tex);
		gfxDrawSprite(x + 5, y, 32, 32, 0, 0, 32, 32, 0x80c0c0c0, tex);
		gfxDrawSprite(x + 9, y + 4, 24, 24, 0, 0, 32, 32, 0x80000040, tex);
	}
	gfxDoGifPaging();
}

/* The native name draw loop keeps the target player index in s7. */
static void healthbarsHook(int x, int y, u32 color, char* name, int length)
{
	int id;
	asm volatile("move %0, $s7" : "=r"(id));
	gfxScreenSpaceText(x, y, 1, 1, color, name, length, 1);
	if ((u32)id >= GAME_MAX_PLAYERS)
		return;
	Player* target = playerGetFromIndex(id);
	if (!target || target->Health <= 0 || target->MaxHealth <= 0)
		return;
	float hp = target->Health / target->MaxHealth;
	float left = x / (float)SCREEN_WIDTH - .035f;
	float top = y / (float)SCREEN_HEIGHT;
	gfxScreenSpaceBox(left, top, .07f, .01f, 0x80000000);
	gfxScreenSpaceBox(left, top, .07f * (hp > 1 ? 1 : hp), .01f, color);
}

void installHealthBars(void)
{
	if (EE_WORD(0x005d608c) == 0x0c136b24 && EE_WORD(0x005d60c4) == 0x0c136b24) {
		u32 call = 0x0c000000 | ((u32)healthbarsHook >> 2);
		EE_WORD(0x005d608c) = EE_WORD(0x005d60c4) = call;
	}
}

static void updatePlayerHud(Player* player, int split)
{
	int local = player->LocalPlayerIndex;
	survivalPlayer_t* stats = &state.players[player->PlayerId];
	if (stats->weaponsMenu)
		return;
	float bottom = split ? (local + 1) * SCREEN_HEIGHT * .5f : SCREEN_HEIGHT;
	drawInventory(stats, bottom);
	if (split) {
		char wallet[48];
		snprintf(wallet, sizeof(wallet), "%d Bolts   %d Tokens", stats->bolts, stats->tokens);
		hudText(SCREEN_WIDTH - 100, bottom - 33, .65f, 0x8029e5e6, wallet);
	}
	u32 xpTarget = map.xpForToken(player, stats->totalTokens);
	PlayerHUDFlags* flags = hudGetPlayerFlags(local);
	if (flags && flags->Flags.Raw) {
		flags->Flags.BoltCounter = !split;
		flags->Flags.NormalScoreboard = 0;
	}
	static char health[GAME_MAX_LOCALS][32];
	static int reported;
	void* canvas = hudGetCanvas(local);
	if (!canvas || !player || !xpTarget)
		return;
	struct HUDWidgetRectangleObject* bar = (struct HUDWidgetRectangleObject*)hudCanvasGetObject(canvas, 0xf000010a);
	struct HUDWidgetTextObject* label = (struct HUDWidgetTextObject*)hudCanvasGetObject(canvas, 0xf000010e);
	int found = 1 + !!bar + 2 * !!label;
	if (found != reported) {
		reported = found;
		loader->print("survival: xp=%08x health=%08x\n", (u32)bar, (u32)label);
	}
	if (label) {
		sprintf(health[local], "%d/%d", (int)player->Health, (int)player->MaxHealth);
		label->ExternalStringMemory = health[local];
	}
	float width = .2275f * stats->xp / xpTarget;
	if (width > .2275f)
		width = .2275f;
	if (split && (!bar || !label)) {
		snprintf(health[local], sizeof(health[local]), "%d/%d HP  %d/%d XP",
			(int)player->Health, (int)player->MaxHealth, stats->xp, xpTarget);
		hudText(102, bottom - 33, .65f, 0x80ffffff, health[local]);
	}
	if (bar) {
		bar->iFrame.ScaleX = width;
		bar->iFrame.PositionX = .406f + width * .5f;
		bar->iFrame.PositionY = .0546875f;
		bar->iFrame.Color = bar->Color2 = hudGetTeamColor(player->Team, 2);
		bar->Color1 = bar->Color3 = hudGetTeamColor(player->Team, 0);
	} else if (!split) {
		gfxScreenSpaceBox(.404f, .066f, .2315f, .016f, 0x80606060);
		gfxScreenSpaceBox(.406f, .069f, .2275f, .010f, 0x80000000);
		if (width > 0)
			gfxScreenSpaceBox(.406f, .069f, width, .010f, 0x8029e5e6);
	}
}

#define SNACK_COUNT (8)
#define SNACK_MESSAGE (0x2400)

static char snackText[SNACK_COUNT][64];
static int snackTicks[SNACK_COUNT];
static int snackHead, snackCount;
static int snackOwner[SNACK_COUNT];

static void popSnack(void)
{
	snackHead = (snackHead + 1) % SNACK_COUNT;
	--snackCount;
}

/* Horizon queues timed rewards and only shows hover text when idle. */
void pushSnack(const char* text, int ticks, int localPlayer)
{
	if (!text || localPlayer >= GAME_MAX_LOCALS || (ticks <= 0 && snackCount))
		return;
	if (snackCount == SNACK_COUNT)
		popSnack();
	int slot = (snackHead + snackCount) % SNACK_COUNT;
	snackOwner[slot] = localPlayer < 0 ? 0 : localPlayer;
	char* out = snackText[slot];
	int i = 0;
	/* The lower popup interprets the message as a format string. */
	while (*text && i < 63) {
		if (*text == '%') {
			if (i == 62)
				break;
			out[i++] = '%';
		}
		out[i++] = *text++;
	}
	out[i] = 0;
	snackTicks[slot] = ticks > 0 ? ticks : 1;
	++snackCount;
}

static void drawSnack(void)
{
	if (!snackCount)
		return;
	char* message = uiMsgString(SNACK_MESSAGE);
	if (message) {
		const char* text = snackText[snackHead];
		while ((*message++ = *text++))
			;
		uiShowLowerPopup(snackOwner[snackHead], SNACK_MESSAGE);
	}
	if (--snackTicks[snackHead] <= 0)
		popSnack();
}

void drawSurvivalHud(int enabled)
{
	if (!enabled) {
		snackCount = 0;
		setSurvivalHud(0);
		return;
	}
	if (testWaves)
		setSurvivalHud(1);
	int split = state.activePlayerCount > 1;
	if (gameIsAnyStartMenuOpen() || (!split && state.players[0].weaponsMenu)) {
		snackCount = 0;
		return;
	}
	if (debugBrightness)
		gfxScreenSpaceBox(0, 0, 1, 1, (debugBrightness << 24) | 0x00ffffff);
	if (testWaves && state.roundStart && !split)
		drawDreadTokens();
	if (updateStores()) {
		snackCount = 0;
		return;
	}
	drawSnack();
	if (!testWaves || !state.roundStart)
		return;
	bubbleTick();
	for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
		Player* player = playerGetFromSlot(i);
		if (player && player->PlayerMoby && player->IsLocal && (u32)player->PlayerId < GAME_MAX_PLAYERS &&
		    (u32)player->LocalPlayerIndex < GAME_MAX_LOCALS)
			updatePlayerHud(player, split);
	}
	char label[40];
	int seconds = (gameGetTime() - startTime) / TIME_SECOND;
	sprintf(label, "%02d:%02d", seconds / 60, seconds % 60);
	if (split) {
		int round = state.round + (state.roundEnd ? 0 : 1);
		snprintf(label, sizeof(label), "Round %d    Enemies %d    %02d:%02d",
			round, remaining, seconds / 60, seconds % 60);
		hudText(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, .7f, 0x8029e5e6, label);
	} else {
		hudText(38, 210, .9f, 0x80e0e0e0, label);
		hudText(38, 240, .7f, 0x80e0e0e0, "Enemies");
		sprintf(label, "%d", remaining);
		hudText(38, 252, 1, 0x8029e5e6, label);
		hudText(38, 280, .7f, 0x80e0e0e0, "Round");
		sprintf(label, "%d", state.round + (state.roundEnd ? 0 : 1));
		hudText(38, 292, 1, 0x8029e5e6, label);
	}
	if (state.roundEnd) {
		int ms = state.roundEnd - gameGetTime();
		if (state.roundEnd < 0)
			sprintf(label, "Round %d complete", state.round);
		else
			sprintf(label, "Next round in %d", ms > 0 ? (ms + TIME_SECOND - 1) / TIME_SECOND : 0);
		hudText(SCREEN_WIDTH / 2, SCREEN_HEIGHT - 84, .8f, 0x8029e5e6, "D-pad Up to start next round");
		hudText(SCREEN_WIDTH / 2, SCREEN_HEIGHT - 65, .9f, 0x80ffffff, label);
	}

}

/* Local Play uses menu 24 and five text cells per row. Online menu 18
 * shares the active ID but separates the player buttons from the stats. */
static void setEndGameScoreboard(UiMenu_t* menu)
{
	if (!menu || menu->Id != UI_MENU_ID_END_GAME_DETAILS_2 || menu->ChildCount != 62)
		return;
	for (int i = 7; i < 62; ++i) {
		UiElement_t* child = menu->Children[i];
		if (!child || child->Type != UI_ELEMENT_TEXT || child->Parent != &menu->Element)
			return;
	}
	UiTextElement_t* header = (UiTextElement_t*)menu->Children[7];
	int* playerIds = (int*)((u8*)menu + 0x468);
	int round = 0;
	for (int i = 0; i < GAME_MAX_PLAYERS; ++i) {
		int id = playerIds[i];
		int row = 12 + i * 5;
		UiTextElement_t* name = (UiTextElement_t*)menu->Children[row];
		if ((u32)id >= GAME_MAX_PLAYERS || !name->Text[0])
			continue;
		survivalPlayer_t* stats = &state.players[id];
		if (!stats->bestRound)
			continue;
		if (stats->bestRound > round)
			round = stats->bestRound;
		sprintf(((UiTextElement_t*)menu->Children[row + 1])->Text, "%d", stats->kills);
		/* Keep the native death column, including deaths from hazards. */
		sprintf(((UiTextElement_t*)menu->Children[row + 3])->Text, "%u", (u32)stats->totalBolts);
		sprintf(((UiTextElement_t*)menu->Children[row + 4])->Text, "%d", stats->revives);
	}
	if (round) {
		sprintf(header->Text, "ROUND %d", round);
		sprintf(((UiTextElement_t*)menu->Children[10])->Text, "BOLTS");
		sprintf(((UiTextElement_t*)menu->Children[11])->Text, "REVIVES");
	}
}

void updateSurvivalResults(int activeMap)
{
	static int pending;
	if (isInGame()) {
		if (activeMap && testWaves && state.roundStart)
			pending = 1;
		else if (!gameHasEnded())
			pending = 0;
		return;
	}
	if (!pending || !isInMenus())
		return;
	if (uiGetActive() == 0x15c) {
		UiMenu_t* menu = uiGetActivePointer();
		if (menu && menu == uiGetPointer(UI_MENU_ID_END_GAME_DETAILS_2))
			setEndGameScoreboard(menu);
	} else if (uiGetActivePointer() && (uiGetActive() == UI_ID_MULTIPLAYER_MENU ||
	           uiGetActivePointer() == uiGetPointer(UI_MENU_ID_LOCAL_PLAY_STAGING))) {
		pending = 0;
	}
}
