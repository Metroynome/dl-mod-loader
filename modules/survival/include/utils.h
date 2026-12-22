#ifndef SURVIVAL_UTILS_H
#define SURVIVAL_UTILS_H

#include "module.h"

static inline void clearBytes(void* dest, int size)
{
	u8* p = dest;
	while (size--)
		*p++ = 0;
}

#endif
