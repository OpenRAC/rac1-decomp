#ifndef CORE_STORAGE_WAD_H
#define CORE_STORAGE_WAD_H

/* Functions defined in src/core/storage/wad.c. */

#include "common.h"

extern int load_disc_table(void);
extern int load_level_archive_table(int);
extern int wad_GetSectors_FiiPv(int, int, void *);

#endif /* CORE_STORAGE_WAD_H */
