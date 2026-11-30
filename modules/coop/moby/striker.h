#ifndef DL_COOP_STRIKER_H
#define DL_COOP_STRIKER_H

#include "module.h"

int strikerIsLegs(u16 oClass);
int strikerIsTorso(u16 oClass);
int strikerSameClass(u16 first, u16 second);
u32 strikerGetTorso(u32 legs, u32 start, u32 end);
int strikerApplyClass(u32 moby, u16 oClass);

#endif
