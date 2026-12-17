/* Starts at 0x002F9FF8 (was vendor_002F9FF8.c). */
/* Level 15 (Quartu): dispatch_moby_follow_camera_update in a file of its own, built with -fno-force-mem
 * (config/file_cflags.txt). GCC 2.95 takes options per translation unit,
 * and the functions of the file it came from do not build with this one
 * (docs/build/build-fidelity.md, "Flags"). */
#include "common.h"
#include "include_asm.h"
#include "asm_functions/level_15.h"
#include "structs/hero.h"
#include "structs/camera.h"

extern Hero g_hero;
extern char *moby_slot_entry_table MACRO_ADDR;
extern char *quartu_camera_moby;

/* The check of the camera that looks at a target. It never becomes current (-1): it turns the follow camera instead,
   while that is the current one and the hero is in a vehicle of kind 2. */
int dispatch_moby_follow_camera_update(char *moby) {
    CameraDef *entry = (CameraDef *)moby_slot_entry_table + ((Camera *)moby)->def_index;
    char *other = quartu_camera_moby;
    LookCameraInfo *sub = (LookCameraInfo *)entry->info;
    if (((Camera *)other)->id == CAMERA_ID_BEHIND_HERO && sub->frames >= 0 &&
        g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
        update_moby_follow_camera(moby);
    }
    return -1;
}
