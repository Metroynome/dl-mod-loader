#ifndef SURVIVAL_BUBBLE_H
#define SURVIVAL_BUBBLE_H

#include <libdl/math3d.h>

void bubblePush(VECTOR position, float radius, float damage, int isLocal, int team);
void bubbleTick(void);
void bubbleInit(void);

#endif
