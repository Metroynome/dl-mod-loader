#ifndef DL_SURVIVAL_H
#define DL_SURVIVAL_H

#define SURVIVAL_MAP_SERVICE (0x53555256)
#define SURVIVAL_API_VERSION (3)
#define SURVIVAL_MODE (6)

typedef struct survivalMapApi {
	/* 0x00 */ int (*accept)(const u32* header, int size);
	/* 0x04 */ void (*load)(int fd, u32 version, u32 base);
	/* 0x08 */ int (*selectRules)(int enabled);
	/* 0x0c */ const int* selected;
} survivalMapApi_t;

#endif
