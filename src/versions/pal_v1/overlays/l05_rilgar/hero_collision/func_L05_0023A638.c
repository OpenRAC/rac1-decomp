/* The PAL v1.00 version. The shared one, in src/overlays/l05_rilgar/hero_collision.c, says what it does. */
void l05_apply_hero_selected_flags_and_state_transitions(void) {
    Hero *g = &g_hero;
    unsigned char keep = g->ground_sound_class;
    int s = g->ground_type;
    FastMemZero16(&g->ground_type, 16);
    g->ground_sound_class = keep;
    g->ground_type = GROUND_NONE;
    g->wading = 0;
    g->magnet_mode = 0;
    if (s == GROUND_NONE)
        return;
    if (s == GROUND_MAGNET) {
        if (g->frames_off_ground.s == 0 || g->ground_distance < 0.3f) {
            g->on_magnet_ground = 1;
            if (g->vehicle_mode == 0) {
                Moby *p = g->items[1].moby;
                if (p != 0 && p->oclass == MOBY_CLASS_MAGNEBOOTS) {
                    g->magnet_mode = 1;
                }
            }
        }
    }
    if (s == GROUND_SHALLOW_WATER) {
        Hero *g = &g_hero;
        g->base_condition = 1;
        g->water_depth = 0.2f;
        g->water_surface_z = g->ground_z.f + 0.2f;
    }
    if (s == GROUND_WATER) {
        Hero *g = &g_hero;
        float d = g->water_surface_z - g->ground_z.f;
        g->water_depth = d;
        if (d < 0.85f && 0.25f < d) {
            g->wading = 1;
        }
        g = &g_hero;
        g->base_condition = 1;
    }
    if (s == GROUND_QUICKSAND) {
        Hero *g = &g_hero;
        g->on_quicksand = 1;
    }
    if (g_current_level_index_m == LEVEL_GEMLIK) {
        Hero *g = &g_hero;
        if (g->state.current != HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT) {
            if (coll_sphere(g->capsule_radius + 0.03f, &g->motion.body_center, 2, 0)) {
                if (CollType() == GROUND_DEADLY) {
                    l05_HeroEnterMoveState(HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT, 1);
                    return;
                }
            }
        }
    }
    if (s == GROUND_DEADLY) {
        Hero *g = &g_hero;
        g->on_deadly_ground = 1;
    }
    if (s == 5) {
        Hero *g = &g_hero;
        g->selector_5 = 1;
    }
    if (s == 6) {
        Hero *g = &g_hero;
        g->selector_6 = 1;
    }
    if (s == GROUND_SLIDE) {
        Hero *g = &g_hero;
        g->on_slide_ground = 1;
    }
    if (s == GROUND_SINK) {
        Hero *g = &g_hero;
        g->on_sink_ground = 1;
    }
    if (s == GROUND_BURNING) {
        Hero *g = &g_hero;
        g->on_burning_ground = 1;
    }
    if (s == GROUND_SLIPPERY) {
        Hero *g = &g_hero;
        g->on_slip_ground = 1;
    }
    if (s == GROUND_NO_LEDGE) {
        Hero *g = &g_hero;
        g->on_no_ledge_ground = 1;
    }
    if (s == GROUND_SLIPPERY_NO_LEDGE) {
        Hero *g = &g_hero;
        g->on_slip_ground = 1;
    }
    {
        Hero *g = &g_hero;
        if (g->on_slide_ground != 0 && g->grounded_frames != 0) {
            int v = g->state.control_mode;
            if (v != 16 && v != HERO_MODE_DYING && v != HERO_MODE_HURT) {
                l05_HeroEnterMoveState(HERO_STATE_VOICE_SLOT_CLEANUP_IDLE_EXIT, 1);
                return;
            }
        }
    }
    {
        Hero *g = &g_hero;
        if (g->on_burning_ground != 0) {
            if (g->grounded_frames != 0) {
                if (!(g->state.current == HERO_STATE_SINK_JUMP && g->past_jump_apex == 0)) {
                    exit_hero_vehicle_mode_if_mode_three();
                    if (g->health.hp != 0) {
                        l05_HeroEnterMoveState(HERO_STATE_SINK_JUMP, 1);
                        return;
                    }
                    l05_HeroEnterMoveState(HERO_STATE_DEATH_DESCENT, 1);
                    return;
                }
            }
        }
    }
    {
        Hero *g = &g_hero;
        if (g->on_sink_ground != 0 && g->state.current != HERO_STATE_SINK) {
            if (absolute_float(g->water_surface_z - (g->motion.pos.f[2] + 0.25f)) < 1.0f &&
                g->water_surface_z - g->motion.pos.f[2] > 0.0f && g->motion.displacement.f[2] < 0.0f) {
                exit_hero_vehicle_mode_if_mode_three();
                l05_HeroEnterMoveState(HERO_STATE_SINK, 1);
                return;
            }
        }
    }
    {
        Hero *g = &g_hero;
        if (g->on_quicksand != 0 && g->state.current != HERO_STATE_WAIT_FOR_JUMP_OR_RESPAWN &&
            g->state.current != HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT) {
            if (absolute_float(g->sink_surface_z - (g->motion.pos.f[2] + 0.25f)) < 1.0f &&
                g->sink_surface_z - g->motion.pos.f[2] > 0.0f) {
                if ((g->state.current != HERO_STATE_JUMP_FROM_RESPAWN_WAIT || g->past_jump_apex != 0) &&
                    g->motion.displacement.f[2] < 0.0f) {
                    exit_hero_vehicle_mode_if_mode_three();
                    if (g->health.hp != 0) {
                        l05_HeroEnterMoveState(HERO_STATE_WAIT_FOR_JUMP_OR_RESPAWN, 1);
                        return;
                    }
                    l05_HeroEnterMoveState(HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT, 1);
                    return;
                }
            }
        }
    }
    {
        Hero *g = &g_hero;
        if (g->on_deadly_ground != 0 && g->state.current != HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT) {
            if (absolute_float(g->sink_surface_z - (g->motion.pos.f[2] + 0.25f)) < 1.0f &&
                g->sink_surface_z - g->motion.pos.f[2] > 0.0f && g->motion.displacement.f[2] < 0.0f) {
                exit_hero_vehicle_mode_if_mode_three();
                l05_HeroEnterMoveState(HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT, 1);
                return;
            }
        }
    }
    return;
}
