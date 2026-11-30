#ifndef DL_COOP_PROJECTILES_H
#define DL_COOP_PROJECTILES_H

#include "module.h"
#include "modules/online/include/online.h"

void coopProjectilesUpdate(const moduleApi_t* loader, const onlineApi_t* online, int enabled);
void coopProjectilesReset(const moduleApi_t* loader);

#endif
