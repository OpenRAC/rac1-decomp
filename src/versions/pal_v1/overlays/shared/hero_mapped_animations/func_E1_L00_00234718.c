/* Only in PAL v1.00, with the code of src/overlays/shared/hero_mapped_animations.c.
   The first half of HeroAttachManipulators: the size of the hero of a cutscene. PAL v1.00 has no glow here. */
void func_E1_L00_00234718(char *obj) {
    float f20 = hero_scale;
    HeroManipulator *s0;
    if (cinematic_mode == 6) {
        if (1.33f < f20)
            f20 = 1.33f;
    }
    s0 = (HeroManipulator *)hero_scale_manipulator;
    if (s0->attached == 0) {
        AttachManipulator(obj, 24, s0);
        s0->scale3.f[0] = f20;
        s0->scale3.f[1] = f20;
        s0->scale3.f[2] = f20;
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
    func_L00_002352D0(obj);
}
