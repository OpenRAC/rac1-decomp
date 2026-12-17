/* The PAL v1.00 version. The shared one, in src/overlays/shared/hero_idle_and_animation.c, says what it does. */
void apply_hero_selected_flags_and_state_transitions(void) {
    char *g = (char *)VIA_BASE(g_hero);
    unsigned char keep = ((Hero *)g)->ground_sound_class;
    int s = ((Hero *)g)->ground_type;
    FastMemZero16(&((Hero *)g)->ground_type, 16);
    ((Hero *)g)->ground_sound_class = keep;
    ((Hero *)g)->ground_type = -1;
    ((Hero *)g)->wading = 0;
    ((Hero *)g)->magnet_mode = 0;
    if (s == -1)
        return;
    if (s == 2) {
        if (((Hero *)g)->frames_off_ground.s == 0 || ((Hero *)g)->ground_distance < 0.3f) {
            ((Hero *)g)->on_magnet_ground = 1;
            if (((Hero *)g)->vehicle_mode == 0) {
                Moby *p = ((Hero *)g)->items[1].moby;
                if (p != 0 && p->oclass == MOBY_CLASS_MAGNEBOOTS) {
                    ((Hero *)g)->magnet_mode = 1;
                }
            }
        }
    }
    if (s == 14) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        g->base_condition = 1;
        g->water_depth = 0.2f;
        g->water_surface_z = g->ground_z.f + 0.2f;
    }
    if (s == 0) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        float d = g->water_surface_z - g->ground_z.f;
        g->water_depth = d;
        if (d < 0.85f && 0.25f < d) {
            g->wading = 1;
        }
        g = (Hero *)VIA_BASE(g_hero);
        g->base_condition = 1;
    }
    if (s == 3) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        g->selector_3 = 1;
    }
    if (g_current_level_index_m == LEVEL_GEMLIK) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        if (g->state.current != HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT) {
            if (coll_sphere(g->capsule_radius + 0.03f, &g->motion.body_center, 2, 0)) {
                if (CollType() == 11) {
                    HeroEnterMoveState(HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT, 1);
                    return;
                }
            }
        }
    }
    if (s == 11) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        g->selector_11 = 1;
    }
    if (s == 2) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        g->on_magnet_ground = 1;
    }
    if (s == 4) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        g->selector_4 = 1;
    }
    if (s == 7) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        g->on_ice_ground = 1;
    }
    if (s == 13) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        g->selector_13 = 1;
    }
    if (s == 1) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        g->selector_1 = 1;
    }
    if (s == 8) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        g->on_slip_ground = 1;
    }
    if (s == 9) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        g->unk12EE = 1;
    }
    if (s == 12) {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        g->on_slip_ground = 1;
    }
    {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        if (g->selector_4 != 0 && g->grounded_frames != 0) {
            int v = g->state.control_mode;
            if (v != 16 && v != 20 && v != 7) {
                HeroEnterMoveState(HERO_STATE_VOICE_SLOT_CLEANUP_IDLE_EXIT, 1);
                return;
            }
        }
    }
    {
        char *g = (char *)VIA_BASE(g_hero);
        if (((Hero *)g)->selector_1 != 0) {
            if (((Hero *)g)->grounded_frames != 0 && ((Hero *)g)->vehicle_mode == HERO_AS_CLANK &&
                ((Hero *)g)->state.current != HERO_STATE_CLANK_SINK_DEATH) {
                HeroEnterMoveState(HERO_STATE_CLANK_SINK_DEATH, 1);
                return;
            }
            {
                Hero *g = (Hero *)VIA_BASE(g_hero);
                if (g->selector_1 != 0) {
                    if (g->grounded_frames != 0) {
                        if (!(g->state.current == HERO_STATE_SINK_JUMP && g->past_jump_apex == 0)) {
                            exit_hero_vehicle_mode_if_mode_three();
                            if (g->health.hp != 0) {
                                HeroEnterMoveState(HERO_STATE_SINK_JUMP, 1);
                                return;
                            }
                            HeroEnterMoveState(HERO_STATE_DEATH_DESCENT, 1);
                            return;
                        }
                    }
                }
            }
        }
    }
    {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        if (g->selector_13 != 0 && g->state.current != HERO_STATE_SINK) {
            if (absolute_float(g->water_surface_z - (g->motion.pos.f[2] + 0.25f)) < 1.0f &&
                g->water_surface_z - g->motion.pos.f[2] > 0.0f && g->motion.displacement.f[2] < 0.0f) {
                exit_hero_vehicle_mode_if_mode_three();
                HeroEnterMoveState(HERO_STATE_SINK, 1);
                return;
            }
        }
    }
    {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        if (g->selector_3 != 0 && g->state.current != HERO_STATE_WAIT_FOR_JUMP_OR_RESPAWN &&
            g->state.current != HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT) {
            if (absolute_float(g->sink_surface_z - (g->motion.pos.f[2] + 0.25f)) < 1.0f &&
                g->sink_surface_z - g->motion.pos.f[2] > 0.0f) {
                if ((g->state.current != HERO_STATE_JUMP_FROM_RESPAWN_WAIT || g->past_jump_apex != 0) &&
                    g->motion.displacement.f[2] < 0.0f) {
                    exit_hero_vehicle_mode_if_mode_three();
                    if (g->health.hp != 0) {
                        HeroEnterMoveState(HERO_STATE_WAIT_FOR_JUMP_OR_RESPAWN, 1);
                        return;
                    }
                    HeroEnterMoveState(HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT, 1);
                    return;
                }
            }
        }
    }
    {
        Hero *g = (Hero *)VIA_BASE(g_hero);
        if (g->selector_11 != 0 && g->state.current != HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT) {
            if (absolute_float(g->sink_surface_z - (g->motion.pos.f[2] + 0.25f)) < 1.0f &&
                g->sink_surface_z - g->motion.pos.f[2] > 0.0f && g->motion.displacement.f[2] < 0.0f) {
                exit_hero_vehicle_mode_if_mode_three();
                HeroEnterMoveState(HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT, 1);
                return;
            }
        }
    }
    return;
}
