#include "game.h"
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
static void drawInventory(void)
{
	if (!map.items || map.itemCount > 64 || map.itemStride < 0x6c)
		return;
	int ids[16], n = 0;
	for (int i = 0; i < map.itemCount && n < 16; ++i) {
		if (state.itemCounts[i] > 0 && EE_WORD(map.items + 0x68 + i * map.itemStride) <= 1)
			ids[n++] = i;
	}
	for (int i = 0; i < n; ++i) {
		int id = ids[i];
		float size = 16;
		float x = SCREEN_WIDTH * .5f - n * 10 + i * 20 + 2;
		float y = SCREEN_HEIGHT - size - 12;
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
		if (state.itemCounts[id] == 1)
			continue;
		char count[12];
		sprintf(count, "%d", state.itemCounts[id]);
		hudText(x + size * .5f, y + size, .6f, 0x8000ffff, count);
	}
}

/* Only redirect the local HUD read. Leave campaign currency untouched. */
static void setSurvivalHud(int enabled)
{
	static int installed;
	static u32 oldRed, oldAqua;
	static int oldCounter, oldScore;
	u32 ptr = (u32)&state.bolts;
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
		if (EE_WORD(0x0054ffc0) == 0x0c15036c && EE_WORD(0x00550054) == 0x26450030) {
			EE_WORD(0x0054ffc0) = 0x0000102d;
			EE_WORD(0x00550054) = 0x26450000;
		}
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
	sprintf(amount, "%d", state.tokens);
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

static void updatePlayerHud(void)
{
	PlayerHUDFlags* flags = hudGetPlayerFlags(0);
	if (flags && flags->Flags.Raw) {
		flags->Flags.BoltCounter = 1;
		flags->Flags.NormalScoreboard = 0;
	}
	static char health[32];
	static int reported;
	Player* player = playerGetFromSlot(0);
	void* canvas = hudGetCanvas(0);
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
		sprintf(health, "%d/%d", (int)player->Health, (int)player->MaxHealth);
		label->ExternalStringMemory = health;
	}
	float width = .2275f * state.xp / xpTarget;
	if (bar) {
		bar->iFrame.ScaleX = width;
		bar->iFrame.PositionX = .406f + width * .5f;
		bar->iFrame.PositionY = .0546875f;
		bar->iFrame.Color = bar->Color2 = hudGetTeamColor(player->Team, 2);
		bar->Color1 = bar->Color3 = hudGetTeamColor(player->Team, 0);
	} else {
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

static void popSnack(void)
{
	snackHead = (snackHead + 1) % SNACK_COUNT;
	--snackCount;
}

/* Horizon queues timed rewards and only shows hover text when idle. */
void pushSnack(const char* text, int ticks, int localPlayer)
{
	if (!text || localPlayer > 0 || (ticks <= 0 && snackCount))
		return;
	if (snackCount == SNACK_COUNT)
		popSnack();
	int slot = (snackHead + snackCount) % SNACK_COUNT;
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
		uiShowLowerPopup(0, SNACK_MESSAGE);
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
	if (gameIsAnyStartMenuOpen()) {
		snackCount = 0;
		return;
	}
	if (debugBrightness)
		gfxScreenSpaceBox(0, 0, 1, 1, (debugBrightness << 24) | 0x00ffffff);
	if (testWaves && state.round)
		drawDreadTokens();
	if (updateStores()) {
		snackCount = 0;
		return;
	}
	drawSnack();
	if (!testWaves || !state.round)
		return;
	updatePlayerHud();
	char label[40];
	int seconds = (gameGetTime() - startTime) / TIME_SECOND;
	sprintf(label, "%02d:%02d", seconds / 60, seconds % 60);
	hudText(38, 210, .9f, 0x80e0e0e0, label);
	hudText(38, 240, .7f, 0x80e0e0e0, "Enemies");
	sprintf(label, "%d", remaining);
	hudText(38, 252, 1, 0x8029e5e6, label);
	hudText(38, 280, .7f, 0x80e0e0e0, "Round");
	sprintf(label, "%d", state.round);
	hudText(38, 292, 1, 0x8029e5e6, label);
	if (state.roundEnd) {
		int ms = state.roundEnd - gameGetTime();
		if (state.roundEnd < 0)
			sprintf(label, "Round %d complete", state.round);
		else
			sprintf(label, "Next round in %d", ms > 0 ? (ms + TIME_SECOND - 1) / TIME_SECOND : 0);
		hudText(SCREEN_WIDTH / 2, SCREEN_HEIGHT - 84, .8f, 0x8029e5e6, "D-pad Up to start next round");
		hudText(SCREEN_WIDTH / 2, SCREEN_HEIGHT - 65, .9f, 0x80ffffff, label);
	}
	drawInventory();
}
