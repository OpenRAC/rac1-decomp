/* Level 02 (Aridia): a fix for how one actor of its scenes is drawn. See docs/game/aridia.md.
   Starts at 0x00240A00 (was initonce_00240A00.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/cutscene.h"
#include "structs/moby.h"
#include "enums/moby_class.h"
#include "enums/level.h"

extern int g_current_level_index MACRO_ADDR;
extern CutsceneState aridia_cutscene_state;

/* Moby.flags, read by moby_proc, which draws the mobys: it does not work out from the distance and the place on the
   screen how the moby is drawn, and takes the same way always (assumed: the full model, without clipping). */
#define MOBY_DRAWN_ONE_WAY 0x800

/* Marks the Sonic Summoners among the actors of the scene that plays. The code for the scenes of level 00 does the same
   as a part of apply_level_specific_cutscene_moby_effects. */
void mark_aridia_scene_sonic_summoners(void) {
    int i;
    if (g_current_level_index == LEVEL_ARIDIA) {
        for (i = 0; i < aridia_cutscene_state.moby_count; i++) {
            Moby *moby = aridia_cutscene_state.mobys[i];
            if (moby->oclass == MOBY_CLASS_SONIC_SUMMONER) {
                moby->flags |= MOBY_DRAWN_ONE_WAY;
            }
        }
    }
}
