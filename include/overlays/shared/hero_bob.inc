/* Bobs the hero up and down: while they freeze in ice water, and on the hoverboard, where the board goes along with
   them, 0.21 off along their own up. The body of apply_hero_vertical_oscillation, for every level: see
   hero_features.h. */
    Vec4 offset;
    float attach_matrix[16] __attribute__((aligned(16)));

#if HERO_HAS_ICE_WATER
    if (g_hero.state.current == HERO_STATE_FREEZE_IN_WATER) {
        bob_moby_v((char *)g_hero.moby, &g_hero.bob_phase, &g_hero.bob_offset, 0.3f,
                                           g_frame_time * DEG(400));
    }
#endif
    if (g_hero.state.current == HERO_STATE_HOVERBOARD && g_hero.hoverboard_airborne == 0) {
        bob_moby_v((char *)g_hero.moby, &g_hero.bob_phase, &g_hero.bob_offset, 1.1f,
                                           g_frame_time * DEG(300));
        if (g_hero.hoverboard_moby) {
            Moby *moby = g_hero.moby;

            qcopy(&g_hero.hoverboard_moby->pos, &moby->pos);
            offset.q = 0;
            offset.f[2] = 0.21f;
            transform_vector_by_basis(&offset, &offset, &moby->rot_row0);
            euler_to_matrix(attach_matrix, hero_bob_attach_euler);
            transform_vector(&offset, &offset, attach_matrix);
            FastVecAdd(&g_hero.hoverboard_moby->pos, &g_hero.hoverboard_moby->pos, &offset);
        }
    }
