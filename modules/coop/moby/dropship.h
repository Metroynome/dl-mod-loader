#ifndef DL_COOP_DROPSHIP_H
#define DL_COOP_DROPSHIP_H

#include "objects.h"

int dropshipIsClass(u16 oClass);
int dropshipReady(u32 moby);
void dropshipUpdate(const moduleApi_t* loader, const onlineApi_t* online, int enabled);
void dropshipReset(void);

#endif
