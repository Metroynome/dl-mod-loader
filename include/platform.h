#ifndef LOADER_PLATFORM_H
#define LOADER_PLATFORM_H

#include "module.h"

#ifdef DL_CARD_BOOT
u32 cardRegion(void);
const char* cardRegionName(void);
u32 cardPatchPointer(void);
u32 cardMenuId(void);
u32 cardConnection(void);
#endif

/* A hook identifies an SDK layout, not necessarily a playable game mode. */
u32 platformMode(u32 layout);
u32 platformContext(u32 mode);
u32 platformMemorySize(void);
int platformReloadMenu(const moduleApi_t* api);
int platformReady(u32 mode);
void platformApi(moduleApi_t* api, u32 mode);
#endif
