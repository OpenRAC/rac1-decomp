/* The PAL v1.00 version. The shared one, in src/overlays/l02_aridia/hero_movement.c, says what it does. */
void process_hero_ground_material_effects(void) {
    struct Hero *g = &g_hero;
    int keep = g->ground_sound_class;
    int st = g->ground_type;
    FastMemZero16(&g->ground_type, 16);
    g->ground_sound_class = keep;
    g->ground_type = GROUND_NONE;
    g->wading = 0;
    g->magnet_mode = 0;
    if (st == GROUND_NONE)
        return;
    if (st == GROUND_MAGNET) {
        if (g->frames_off_ground.s == 0 || g->ground_distance < 0.3f) {
            g->on_magnet_ground = 1;
            if (g->vehicle_mode == 0) {
                Moby *p = *(char **)&g->items[1].moby;
                if (p != 0 && p->oclass == MOBY_CLASS_MAGNEBOOTS) {
                    g->magnet_mode = 1;
                }
            }
        }
    }
    if (st == GROUND_QUICKSAND) {
        struct Hero *q = &g_hero;
        q->on_quicksand = 1;
    }
    if (g_current_level_index == LEVEL_GEMLIK) {
        struct Hero *q = &g_hero;
        if (q->state.current != HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT) {
            if (coll_sphere(q->capsule_radius + 0.03f, &q->motion.body_center, 2, 0) != 0) {
                if (CollType() == GROUND_DEADLY) {
                    HeroL02_SetMoveState(HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT, 1);
                    return;
                }
            }
        }
    }
    if (st == GROUND_DEADLY) {
        struct Hero *q = &g_hero;
        q->on_deadly_ground = 1;
    }
    if (st == GROUND_MAGNET) {
        struct Hero *q = &g_hero;
        q->on_magnet_ground = 1;
    }
    if (st == GROUND_SINK) {
        struct Hero *q = &g_hero;
        q->on_sink_ground = 1;
    }
    if (st == GROUND_SLIPPERY) {
        struct Hero *q = &g_hero;
        q->on_slip_ground = 1;
    }
    if (st == GROUND_NO_LEDGE) {
        struct Hero *q = &g_hero;
        q->on_no_ledge_ground = 1;
    }
    if (st == GROUND_SLIPPERY_NO_LEDGE) {
        struct Hero *q = &g_hero;
        q->on_slip_ground = 1;
    }
    {
        struct Hero *q = &g_hero;
        if (q->on_sink_ground != 0 && q->state.current != HERO_STATE_SINK) {
            if (absolute_float(q->water_surface_z - (q->motion.pos.f[2] + 0.25f)) < 1.0f) {
                if (q->water_surface_z - q->motion.pos.f[2] > 0.0f) {
                    if (q->motion.displacement.f[2] < 0.0f) {
                        exit_hero_vehicle_mode_if_mode_three();
                        HeroL02_SetMoveState(HERO_STATE_SINK, 1);
                        return;
                    }
                }
            }
        }
    }
    {
        struct Hero *h = &g_hero;
        if (h->on_quicksand != 0 && h->state.current != HERO_STATE_WAIT_FOR_JUMP_OR_RESPAWN &&
            h->state.current != HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT) {
            if (absolute_float(h->sink_surface_z - (h->motion.pos.f[2] + 0.25f)) < 1.0f) {
                if (h->sink_surface_z - h->motion.pos.f[2] > 0.0f) {
                    if (h->state.current != HERO_STATE_JUMP_FROM_RESPAWN_WAIT || h->past_jump_apex != 0) {
                        if (h->motion.displacement.f[2] < 0.0f) {
                            exit_hero_vehicle_mode_if_mode_three();
                            if (h->health.hp == 0)
                                HeroL02_SetMoveState(HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT, 1);
                            else
                                HeroL02_SetMoveState(HERO_STATE_WAIT_FOR_JUMP_OR_RESPAWN, 1);
                            return;
                        }
                    }
                }
            }
        }
    }
    {
        struct Hero *h = &g_hero;
        if (h->on_deadly_ground != 0 && h->state.current != HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT) {
            if (absolute_float(h->sink_surface_z - (h->motion.pos.f[2] + 0.25f)) < 1.0f) {
                if (h->sink_surface_z - h->motion.pos.f[2] > 0.0f) {
                    if (h->motion.displacement.f[2] < 0.0f) {
                        exit_hero_vehicle_mode_if_mode_three();
                        HeroL02_SetMoveState(HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT, 1);
                    }
                }
            }
        }
    }
}
