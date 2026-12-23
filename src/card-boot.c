/* Retail card loader. Use the disc's own boot ELF and decompressor. */
#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <iopcontrol.h>

#include "platform.h"

#define WORD(a) (*(volatile u32*)(a))

extern void campaignEntry(void);
extern void cardBootHandoff(void);
extern u32 cardResidentEnd(void);
extern u8 _loader_start[], cardRestore[], cardRestoreEnd[];

/* ParsePatch is resident in every overlay. Japan and Korea share
 * its layout but supply different disc serials at startup. */
static const char* cardDiscPath(void)
{
	if (WORD(0x00157890) == 0x8ce7dd70)
		return (const char*)0x00171830;
	if (WORD(0x00157890) == 0x8ce7ddf8)
		return (const char*)0x001718b0;
	return (const char*)0x001717b0;
}

u32 cardRegion(void)
{
	static u32 region;
	if (!region) {
		if (WORD(0x00157890) == 0x8ce7dd70)
			region = 1;
		else if (WORD(0x00157890) == 0x8ce7ddf8)
			region = 2;
		else
			region = cardDiscPath()[10] == 'K' ? 4 : 3;
	}
	return region;
}

const char* cardRegionName(void)
{
	switch (cardRegion()) {
		case 1: return "ntscu";
		case 2: return "pal";
		case 3: return "ntscj";
		default: return "ntsck";
	}
}

static u32 regional(u32 us, u32 pal, u32 asia)
{
	u32 region = cardRegion();
	return region == 1 ? us : region == 2 ? pal : asia;
}

u32 cardPatchPointer(void)
{
	return WORD(regional(0x0021dd70, 0x0021ddf8, 0x00238578));
}

u32 cardMenuId(void)
{
	/* The PAL multiplayer frontend shares the US active menu ID. */
	return WORD(regional(0x003434b8, 0x003434b8, 0x0035dcb8));
}

u32 cardConnection(void)
{
	return WORD(regional(0x001af91c, 0x001af99c, 0x001ca11c));
}

static u32 menuExitSite(void)
{
	return regional(0x005c84c0, 0x005c9760, 0x005e3138);
}

static u32 menuExitTarget(void)
{
	return regional(0x005cb638, 0x005cc8f8, 0x005e62b0);
}

void cardBootCampaign(void)
{
	if (WORD(0x001399e0) != 0x27bdffc0 || WORD(0x001399e4) != 0xffb10010 ||
	    WORD(0x001399e8) != 0xffb00000 || WORD(0x001399ec) != 0x3c110100)
		return;
	u32 entry = (u32)campaignEntry;
	if ((u32)_loader_start < 0x00100000) {
		/* The disc decompressor has finished. Its old input stays intact
		 * through the first sync, before the movie reuses this workspace. */
		u32 end = cardResidentEnd();
		if (end > 0x00100000 || end <= (u32)_loader_start)
			return;
		for (u32 i = 0; i < (u32)(cardRestoreEnd - cardRestore); ++i)
			((u8*)0x00808000)[i] = cardRestore[i];
		for (u32 i = 0; i < end - (u32)_loader_start; i += 4)
			WORD(0x00810000 + i) = WORD((u32)_loader_start + i);
		WORD(0x00807ff0) = (u32)_loader_start;
		WORD(0x00807ff4) = end;
		WORD(0x00807ff8) = 0x08000000 | (entry >> 2);
		entry = 0x00808000;
	}
	WORD(0x001399e0) = 0x08000000 | (entry >> 2);
	WORD(0x001399e4) = 0;
	FlushCache(0);
	FlushCache(2);
}

static void cardReturnToBoot(const char* path, int argc, char** argv)
{
	t_ExecData elf;
	char disc[22];
	for (int i = 0; i < 21; ++i)
		disc[i] = path[i];
	disc[21] = 0;
	SifInitRpc(0);
	if (!SifIopReset("", 0))
		_LoadExecPS2(path, argc, argv);
	int retries = 10000000;
	while (!SifIopSync()) {
		if (!--retries)
			_LoadExecPS2(path, argc, argv);
	}
	SifExitRpc();
	SifInitRpc(0);
	int result = SifLoadElf(disc, &elf);
	SifLoadFileExit();
	SifExitRpc();
	if (result < 0) {
		_LoadExecPS2(path, argc, argv);
		return;
	}
	if (elf.epc == 0x00800008 && WORD(0x00800134) == 0x00400008 && !WORD(0x00800138)) {
		WORD(0x00800134) = 0x08000000 | ((u32)cardBootHandoff >> 2);
	} else if (elf.epc == 0x00157488 && cardRegion() >= 3) {
		/* The Asian retail ELF loads the core directly. */
		cardBootCampaign();
	}
	FlushCache(0);
	FlushCache(2);
	_ExecPS2((void*)elf.epc, (void*)elf.gp, argc, argv);
	_LoadExecPS2(path, argc, argv);
}

static void cardCampaignExit(const char* path, int argc, char** argv)
{
	int i = 0;
	while (path && i < 21 && path[i] == cardDiscPath()[i])
		++i;
	if (i != 21 || (path[i] && (path[i] != ' ' || path[i + 1]))) {
		_LoadExecPS2(path, argc, argv);
		return;
	}
	cardReturnToBoot(path, argc, argv);
}

static void cardPrepareDiscReturn(int campaign)
{
	if (WORD(0x0012da18) != 0x080499f8 || WORD(0x0012da1c) != 0x27bd0030)
		return;
	u32 target = (u32)(campaign ? cardCampaignExit : cardReturnToBoot);
	WORD(0x0012da18) = 0x08000000 | (target >> 2);
	FlushCache(0);
	FlushCache(2);
}

static void cardMenuExit(const char* path, int argc, char** argv)
{
	if (path == cardDiscPath() && argc == 2)
		cardPrepareDiscReturn(0);
	((void (*)(const char*, int, char**))menuExitTarget())(path, argc, argv);
}

void cardPrepareBoot(int campaign)
{
	/* Campaign quit bypasses the multiplayer menu exit callback. */
	if (campaign) {
		cardPrepareDiscReturn(1);
		return;
	}
	if (WORD(menuExitSite()) != (0x0c000000 | (menuExitTarget() >> 2)))
		return;
	WORD(menuExitSite()) = 0x0c000000 | ((u32)cardMenuExit >> 2);
	FlushCache(0);
	FlushCache(2);
}

void cardReleaseBoot(void)
{
	if (WORD(menuExitSite()) == (0x0c000000 | ((u32)cardMenuExit >> 2)))
		WORD(menuExitSite()) = (0x0c000000 | (menuExitTarget() >> 2));
	if (WORD(0x0012da18) == (0x08000000 | ((u32)cardReturnToBoot >> 2)) ||
	    WORD(0x0012da18) == (0x08000000 | ((u32)cardCampaignExit >> 2)))
		WORD(0x0012da18) = 0x080499f8;
	if (WORD(0x001399e0) == (0x08000000 | ((u32)campaignEntry >> 2)) && !WORD(0x001399e4)) {
		WORD(0x001399e0) = 0x27bdffc0;
		WORD(0x001399e4) = 0xffb10010;
	}
}
