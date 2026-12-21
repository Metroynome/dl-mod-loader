#ifndef DL_STORAGE_H
#define DL_STORAGE_H

/* Both the EE and mapscan IRX must use the same mounted filesystem. */
#ifdef DL_USB
#define DL_ROOT "mass:/dl"
#else
#define DL_ROOT "host0:dl"
#endif

#endif
