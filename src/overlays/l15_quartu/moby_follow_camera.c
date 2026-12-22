/* Quartu (level 15): the check of the look camera, which turns Giant Clank's view to a target. The camera itself is in
   scientist_and_hint_triggers.c.

   This function has a file of its own because it is built with -fno-force-mem (config/file_cflags.txt). GCC 2.95 takes
   options per file, and the others do not build with this one (docs/build/build-fidelity.md, "Flags"). */
#include "common.h"
#include "include_asm.h"
#include "asm_functions/level_15.h"
#include "structs/hero.h"
#include "structs/camera.h"

extern Hero g_hero;
extern char *quartu_camera_descriptors MACRO_ADDR;
extern Camera *quartu_current_camera; /* the current camera */

/* The check of the camera that looks at a target. It never becomes current (-1): it turns the follow camera instead,
   while that is the current one and the hero is Giant Clank. */
int check_look_camera(Camera *camera) {
    CameraDef *entry = (CameraDef *)quartu_camera_descriptors + camera->def_index;
    Camera *current = quartu_current_camera;
    LookCameraInfo *info = (LookCameraInfo *)entry->info;
    if (current->id == CAMERA_ID_BEHIND_HERO && info->frames >= 0 && g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
        update_moby_follow_camera(camera);
    }
    return -1;
}
