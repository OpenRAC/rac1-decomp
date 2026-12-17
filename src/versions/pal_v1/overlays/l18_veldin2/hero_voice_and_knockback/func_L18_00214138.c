/* The PAL v1.00 version. The shared one, in src/overlays/l18_veldin2/hero_voice_and_knockback.c, says what it does. */
void HeroL18_UpdateStateFlags(void) {
    struct Hero *g = &g_hero;
    int c = g->ground_sound_class;
    int s = g->ground_type;
    int t;
    FastMemZero16(&g->ground_type, 16);
    g->ground_sound_class = c;
    g->ground_type = GROUND_NONE;
    g->wading = 0;
    g->magnet_mode = 0;
    if (s == GROUND_NONE)
        return;
    if (s == GROUND_MAGNET) {
        if (g->frames_off_ground.s == 0 || g->ground_distance < 0.3f) {
            g->on_magnet_ground = 1;
            if (g->vehicle_mode == 0) {
                struct Moby *m = (struct Moby *)(*(char **)&g->items[1].moby);
                if (m != 0 && m->oclass == MOBY_CLASS_MAGNEBOOTS) {
                    g->magnet_mode = 1;
                }
            }
        }
    }
    if (s == GROUND_SHALLOW_WATER) {
        struct Hero *p = &g_hero;
        p->base_condition = 1;
        p->water_depth = 0.2f;
        p->water_surface_z = p->ground_z.f + 0.2f;
    }
    if (s == GROUND_WATER) {
        struct Hero *p = &g_hero;
        float d = p->water_surface_z - p->ground_z.f;
        p->water_depth = d;
        if (d < 0.85f && 0.25f < d) {
            p->wading = 1;
        }
        p = &g_hero;
        p->base_condition = 1;
    }
    if (s == GROUND_QUICKSAND) {
        struct Hero *p = &g_hero;
        p->on_quicksand = 1;
    }
    if (g_current_level_index == LEVEL_GEMLIK) {
        struct Hero *p = &g_hero;
        if (p->state.current != HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT) {
            if (coll_sphere(p->capsule_radius + 0.03f, &p->motion.body_center, 2, 0) != 0) {
                if (CollType() == GROUND_DEADLY) {
                    l18_HeroEnterMoveState(HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT, 1);
                    return;
                }
            }
        }
    }
    if (s == GROUND_DEADLY) {
        struct Hero *p = &g_hero;
        p->on_deadly_ground = 1;
    }
    if (s == GROUND_MAGNET) {
        struct Hero *p = &g_hero;
        p->on_magnet_ground = 1;
    }
    if (s == GROUND_SLIDE) {
        struct Hero *p = &g_hero;
        p->on_slide_ground = 1;
    }
    if (s == GROUND_SLIPPERY) {
        struct Hero *p = &g_hero;
        p->on_slip_ground = 1;
    }
    if (s == GROUND_NO_LEDGE) {
        struct Hero *p = &g_hero;
        p->on_no_ledge_ground = 1;
    }
    if (s == GROUND_SLIPPERY_NO_LEDGE) {
        struct Hero *p = &g_hero;
        p->on_slip_ground = 1;
    }
    {
        struct Hero *p = &g_hero;
        if (p->on_slide_ground != 0 && p->grounded_frames != 0) {
            t = p->state.control_mode;
            if (t != 16 && t != 20 && t != 7) {
                l18_HeroEnterMoveState(HERO_STATE_VOICE_SLOT_CLEANUP_IDLE_EXIT, 1);
                return;
            }
        }
    }
    {
        struct Hero *p = &g_hero;
        if (p->on_quicksand != 0) {
            t = p->state.current;
            if (t != 104 && t != 123) {
                if (absolute_float(p->sink_surface_z - (p->motion.pos.f[2] + 0.25f)) < 1.0f) {
                    if (0.0f < p->sink_surface_z - p->motion.pos.f[2]) {
                        if (p->state.current != HERO_STATE_JUMP_FROM_RESPAWN_WAIT || p->past_jump_apex != 0) {
                            if (p->motion.displacement.f[2] < 0.0f) {
                                exit_hero_vehicle_mode_if_mode_three();
                                if (p->health.hp != 0) {
                                    l18_HeroEnterMoveState(HERO_STATE_WAIT_FOR_JUMP_OR_RESPAWN, 1);
                                } else {
                                    l18_HeroEnterMoveState(HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT, 1);
                                }
                                return;
                            }
                        }
                    }
                }
            }
        }
    }
    {
        struct Hero *p = &g_hero;
        if (p->on_deadly_ground != 0) {
            if (p->state.current != HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT) {
                if (absolute_float(p->sink_surface_z - (p->motion.pos.f[2] + 0.25f)) < 1.0f) {
                    if (0.0f < p->sink_surface_z - p->motion.pos.f[2]) {
                        if (p->motion.displacement.f[2] < 0.0f) {
                            exit_hero_vehicle_mode_if_mode_three();
                            l18_HeroEnterMoveState(HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT, 1);
                        }
                    }
                }
            }
        }
    }
}
