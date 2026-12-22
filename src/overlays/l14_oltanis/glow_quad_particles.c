/* Level 14 (Oltanis): sparks in one of its scenes. Starts at 0x00246A90 (was initonce_00246A90.c). */
#include "common.h"
#include "include_asm.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "enums/level.h"
#include "game/render/draw.h"
#include "structs/cutscene.h"

#define SPARKS_FIRST_FRAME 28
#define SPARKS_FRAMES 6

extern int g_current_level_index MACRO_ADDR;
extern CutsceneState oltanis_cutscene_state;

/* Frames 28 to 33 of scene 0, which plays once when the hero comes to Oltanis: sparks and a glow at the second actor.
   update_cutscene_playback of this level calls it in each frame of a scene. */
void update_level14_cutscene_effects(void) {
    struct Moby *actor;
    if (g_current_level_index != LEVEL_OLTANIS || oltanis_cutscene_state.scene != 0) {
        return;
    }
    actor = oltanis_cutscene_state.mobys[1];
    if (actor != 0 && (unsigned)(oltanis_cutscene_state.frame - SPARKS_FIRST_FRAME) < SPARKS_FRAMES) {
        emit_moby_particle_pairs(actor);
        AddDrawCallback(glow_quads_draw, actor);
    }
}
