#ifndef OVERLAYS_SHARED_LEVEL_GAMEPLAY_LOADING_H
#define OVERLAYS_SHARED_LEVEL_GAMEPLAY_LOADING_H

/* Functions defined in src/overlays/shared/level_gameplay_loading.c. */

#include "common.h"

extern void load_ship_scene(int, int);
extern int start_level_from_files(int, int);
extern void load_vendor_scene(s32);
extern void start_cutscene_chunk_read(int);

#endif /* OVERLAYS_SHARED_LEVEL_GAMEPLAY_LOADING_H */
