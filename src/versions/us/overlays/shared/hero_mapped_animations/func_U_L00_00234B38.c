#include "versions/us.h"
/* Only in the US and PAL v1.00 versions, with the code of src/overlays/shared/hero_mapped_animations.c.
   The first half of HeroAttachManipulators: the size of the hero of a cutscene. These versions have no glow here. */
void HeroAttachManipulators_v1(char *obj) {
    float f20 = hero_scale;
    Manip *s0;
    if (level_game_mode == GAME_MODE_SPACE) {
        if (1.33f < f20)
            f20 = 1.33f;
    }
    s0 = (Manip *)hero_scale_manipulator;
    if (s0->attached == 0) {
        AttachManipulator(obj, 24, s0);
        s0->scale.f[0] = f20;
        s0->scale.f[1] = f20;
        s0->scale.f[2] = f20;
    }
    if (g_current_level_index == LEVEL_ARIDIA || g_current_level_index == LEVEL_GASPAR ||
        g_current_level_index == LEVEL_POKITARU || g_current_level_index == LEVEL_GEMLIK) {
        int i;
        CutsceneState *qq;
        for (i = 0; qq = (CutsceneState *)cutscene_state, i < qq->moby_count; i++) {
            Moby *m = ((CutsceneState *)cutscene_state)->mobys[i];
            if (m != 0) {
                int h = m->oclass;
                if (h == MOBY_CLASS_SONIC_SUMMONER || h == MOBY_CLASS_PILOTS_HELMET || h == MOBY_CLASS_O2_MASK) {
                    m->scale = m->pclass->scale * f20;
                }
            }
        }
    }
    update_hero_slot4_and_slot5_mobys(obj);
}
