#ifndef DL_COOP_CHEATS_H
#define DL_COOP_CHEATS_H

#include "module.h"
#include "modules/online/include/online.h"

int coopCheatsUnlimitedDistance(void);
void coopCheatsSetUnlimitedDistance(int enabled);
int coopCheatsInfiniteHealth(void);
void coopCheatsSetInfiniteHealth(int enabled);
void coopCheatsSetRemote(int distance, int health);
void coopCheatsUpdate(const moduleApi_t* loader, const onlineApi_t* online, int enabled);
void coopCheatsReset(void);

#endif
