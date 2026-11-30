#ifndef DL_COOP_CONTROLLERS_H
#define DL_COOP_CONTROLLERS_H

#include "objects.h"

void coopControllersUpdate(const moduleApi_t* loader, const onlineApi_t* online, int enabled);
void coopControllersReset(void);

#endif
