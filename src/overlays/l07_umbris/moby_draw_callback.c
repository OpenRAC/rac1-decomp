/* Level 07 (Umbris): how the ship is drawn in the last scene. See docs/game/umbris.md.
   Starts at 0x002664F0 (was initonce_002664F0.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/cutscene.h"
#include "structs/moby.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "game/render/draw.h"
#include "game/system/space.h"

#define SCENE_LAST 4 /* CutsceneState.scene: the ship leaves for Batalia */
#define ACTOR_SHIP 4 /* CutsceneState.mobys */

extern int g_current_level_index MACRO_ADDR;
extern CutsceneState umbris_cutscene_state;

/* Lets the ship of the hero mirror its surroundings in the last scene. The other levels have a function like this for
   the actors of their scenes (apply_level_specific_cutscene_moby_effects on Veldin). */
void register_level07_moby_draw_callback(void) {
    if (g_current_level_index == LEVEL_UMBRIS && umbris_cutscene_state.scene == SCENE_LAST &&
        umbris_cutscene_state.mobys[ACTOR_SHIP] != 0 &&
        umbris_cutscene_state.mobys[ACTOR_SHIP]->oclass == MOBY_CLASS_HERO_SHIP_RED) {
        AddDrawCallback(render_environment_mapped_object, umbris_cutscene_state.mobys[ACTOR_SHIP]);
    }
}
