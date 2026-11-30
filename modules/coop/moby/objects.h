#ifndef DL_COOP_OBJECTS_H
#define DL_COOP_OBJECTS_H

#include "module.h"
#include "modules/online/include/online.h"

/* Five 28-byte actors and a 16-byte header fit the existing 224-byte input message. */
#define COOP_OBJECT_BYTES (156)

int coopObjectsUpdate(const moduleApi_t* loader, const onlineApi_t* online, int enabled, int ready, int canSend);
int coopObjectsReady(void);
void coopObjectsReceive(const void* data, int bytes);
int coopObjectsWrite(void* data);
int coopObjectsBounds(u32* start, u32* end);
int coopObjectsOwns(u32 moby);
int coopObjectsEnemyClass(u16 oClass);
void coopObjectsWake(u32 moby);
void coopObjectsReset(void);

#endif
