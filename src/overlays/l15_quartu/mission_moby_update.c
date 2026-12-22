/* Quartu (level 15): the light on the actors of the two scenes at the end of the secure area. */
#include "common.h"
#include "include_asm.h"
#include "asm_functions/shared_levels.h"
#include "enums/level.h"
#include "structs/cutscene.h"

extern int g_current_level_index MACRO_ADDR;
extern CutsceneState quartu_cutscene_state; /* the scene that plays */

#define SECURE_AREA_FIRST_SCENE 3 /* the other one is 4 */

/* Lights each actor of scenes 3 and 4 as the place where it stands says. */
void update_level15_cutscene_mobys(void) {
    int i;
    if (g_current_level_index == LEVEL_QUARTU &&
        (unsigned)(quartu_cutscene_state.scene - SECURE_AREA_FIRST_SCENE) < 2) {
        for (i = 0; i < quartu_cutscene_state.moby_count; i++) {
            apply_env_zone_lighting(quartu_cutscene_state.mobys[i]);
        }
    }
}
