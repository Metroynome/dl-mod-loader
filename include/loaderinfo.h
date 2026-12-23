#ifndef DL_LOADER_INFO_H
#define DL_LOADER_INFO_H

#include "module.h"

#define DL_LOADER_INFO_SERVICE (0x444c494e)
#define DL_SETTINGS_SERVICE (0x444c5354)
#define DL_SETTINGS_COMBO (0x0009) /* Select + Start */

typedef struct loaderSettings {
	/* 0x00 */ int (*open)(void);
} loaderSettings_t;

#define DL_LIST_BYTES (2048)

/* Read-only runtime information. Offsets are for the 32-bit EE ABI. */
typedef struct loaderInfo {
	/* 0x00 */ const moduleTable_t* table;
	/* 0x04 */ const char* root;
	/* 0x08 */ const char* listPath;
	/* 0x0c */ u32 capacity;
	/* 0x10 */ u32 available;
	/* 0x14 */ u32 contexts;
	/* 0x18 */ int (*parse)(char* line, char** name, u32* modes);
	/* 0x1c */ int (*resolve)(const char* name, char* filename);
} loaderInfo_t;
#endif
