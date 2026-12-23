#ifndef DL_RELOAD_H
#define DL_RELOAD_H

#include "module.h"

#define DL_RELOAD_SERVICE (0x524c4f44)
#define DL_RELOAD_COMBO (0x2f80) /* L2 + R2 + L1 + R1 + Left + Circle */
#define DL_PROGRESS_COLOR (0x80d0d0d0)

typedef int (*moduleReloadGuard_t)(void);

/* EE offsets. Register during init only after providing safe deactivation.
 * A null guard opts in without an additional busy check. */
typedef struct moduleReload {
	/* 0x00 */ void (*allow)(moduleReloadGuard_t guard);
	/* 0x04 */ int (*request)(int submit);
} moduleReload_t;

static inline const moduleReload_t* moduleReloadFind(const moduleApi_t* api)
{
	return api->findService ? api->findService(DL_RELOAD_SERVICE, 1) : 0;
}
#endif
