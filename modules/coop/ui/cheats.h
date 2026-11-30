#ifndef DL_COOP_UI_CHEATS_H
#define DL_COOP_UI_CHEATS_H

#include "module.h"

int coopCheatsMenuOpen(const moduleApi_t* loader, int player);
void coopCheatsMenuUpdate(const moduleApi_t* loader);
void coopCheatsMenuReset(const moduleApi_t* loader);

#endif
