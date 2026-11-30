#ifndef DL_COOP_CINEMATICS_H
#define DL_COOP_CINEMATICS_H

#include "module.h"
#include "modules/online/include/online.h"

void coopCinematicsUpdate(const moduleApi_t* loader, const onlineApi_t* online, int enabled);
void coopCinematicsReset(const moduleApi_t* loader);

#endif
