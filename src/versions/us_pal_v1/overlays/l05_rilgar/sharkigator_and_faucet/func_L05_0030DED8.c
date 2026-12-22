/* The US and PAL v1.00 version. The shared one, in src/overlays/l05_rilgar/sharkigator_and_faucet.c,
   says what it does. */
void WaterSurfaceUpdate(Moby *moby) {
    WaterVars *vars = (WaterVars *)moby->pvars;

    switch (moby->state) {
        case WATER_STARTS:
            if (vars->tile == 0) {
                int i;
                int j;
                float heading;

                rilgar_flood_water_z = moby->pos.z;
                rilgar_flood_stage = 0;
                rilgar_flood_checkpoint_reached = 0;
                pool_init_tiles(l05_water_grids, WATER_TILES);
                pool_set_scale(1.0f);
                rilgar_pool_layout.tile_width = 16.0f;
                rilgar_pool_layout.tile_height = 16.0f;
                rilgar_pool_layout.first_x = -8.0f;
                rilgar_pool_layout.first_y = -8.0f;
                rilgar_pool_layout.step_x = 1.0f;
                rilgar_pool_layout.step_y = 1.0f;
                rilgar_pool_layout.unk_18 = 0.9f;
                rilgar_pool_layout.wave_rate = 0.1f;
                /* 45 degrees down. 1 / sqrt(3): meant to be of length 1, but it is less (assumed). */
                heading = fast_atan2(l05_water_light_heading_source.x, l05_water_light_heading_source.y);
                rilgar_pool_layout.light_x = FastCos(heading) * 0.57735002f;
                rilgar_pool_layout.light_y = FastSin(heading) * 0.57735002f;
                rilgar_pool_layout.light_z = -0.57735002f;
                rilgar_pool_layout.texture = 41;
                rilgar_pool_layout.second_texture = 42;
                rilgar_pool_layout.second_alpha = 28;
                rilgar_pool_layout.alpha = 64;
                rilgar_water_patches = l05_water_grids;
                rilgar_water_patch_position_table = rilgar_water_patch_positions;
                rilgar_water_patch_count = WATER_TILES;
                rilgar_zone_tint2_red[0] = 0;
                rilgar_zone_tint2_green[0] = 11;
                rilgar_zone_tint2_blue[0] = 62;
                rilgar_water_ripple_params_0 = 0;
                rilgar_water_ripple_params_1 = 20480.0f;
                rilgar_water_ripple_params_2 = 255.0f;
                rilgar_water_ripple_params_3 = 26.0f;
                for (i = 0; i < WATER_TILES; i++) {
                    pool_bind_tile(&l05_water_grids[i], rilgar_water_patch_positions[i]);
                    /* BUG: sets tile 0 each time, not tile i. Each tile's own moby sets it anyway, below. */
                    l05_water_grids[vars->tile].blocks = rilgar_water_tile_blocks[vars->tile];
                }
                for (j = 0; j < WATER_TILES; j++) {
                    record_grid_entry_neighbor_indices(j);
                }
            }
            moby->draw_dist = 0;
            moby->flags |= MOBY_HIDDEN;
            if (vars->floods != 0) {
                if (vars->button >= 0) {
                    moby->update_dist = 255; /* the one that leads must not stop */
                    if (rilgar_flood_slowdown_count >= 2) {
                        int k;
                        float slower = (float)(rilgar_flood_slowdown_count - 1) * 0.014285714f + 1.0f; /* 1 / 70 */
                        if (slower > 1.4f) {
                            slower = 1.4f;
                        }
                        for (k = 0; k <= LAST_FLOOD_STAGE; k++) {
                            rilgar_flood_stage_ticks[k] =
                                truncate_float_to_s32((float)rilgar_flood_stage_base_ticks[k] * slower);
                            rilgar_flood_stage_speeds[k] = rilgar_flood_stage_base_speeds[k] / slower;
                        }
                    }
                }
                if (MISSION_STATE(moby) == MISSION_DONE) {
                    moby->state = FLOOD_DONE;
                    moby->pos.z = FLOOD_TOP_Z;
                } else {
                    moby->state = FLOOD_WAITS;
                    vars->timer = scale_ticks(60);
                    if (moby->pos.z < vars->low_z) {
                        l05_water_grids[vars->tile].blocks = 0;
                    }
                }
            } else {
                if (vars->button < 0) {
                    float z = moby->pos.z;
                    vars->low_z = z;
                    vars->high_z = z + 4.5f;
                    if (vars->starts_high != 0) {
                        moby->state = WATER_HIGH;
                        moby->pos.z = vars->high_z;
                    } else {
                        moby->state = WATER_LOW;
                        moby->pos.z = vars->low_z;
                    }
                } else {
                    moby->state = WATER_LOW;
                    moby->pos.z = vars->low_z;
                }
            }
            if (vars->tile == 47) { /* why this one is without is not known */
                moby->collision = 0;
            }
            break;
        case WATER_LOW:
            if (moby->command & WATER_RISES) {
                vars->moves = 1;
                set_moby_list_state(moby->group, WATER_HIGH);
            } else if (vars->button >= 0) {
                if (MISSION_STATE(moby) == MISSION_DONE) {
                    moby->state = WATER_HIGH;
                    moby->pos.z = vars->high_z;
                }
            }
            if (vars->moves != 0) {
                ApproachWithVelocity(
                    &moby->pos.z, &vars->z_velocity, vars->low_z, rilgar_water_gate_accel * g_frame_time_sq,
                    rilgar_water_gate_accel * g_frame_time_sq, rilgar_water_gate_max_speed * g_frame_time);
                synchronize_group_water_heights(moby);
            }
            moby->command = WATER_IS_LOW;
            if (random_integer_below(200) == 0) {
                SPLASH_ON_TILE(-0.05f);
            }
            break;
        case WATER_HIGH:
            if (moby->command & WATER_SINKS) {
                vars->moves = 1;
                set_moby_list_state(moby->group, WATER_LOW);
            } else {
                moby->command = WATER_IS_HIGH;
            }
            if (vars->moves != 0) {
                ApproachWithVelocity(
                    &moby->pos.z, &vars->z_velocity, vars->high_z, rilgar_water_gate_accel * g_frame_time_sq,
                    rilgar_water_gate_accel * g_frame_time_sq, rilgar_water_gate_max_speed * g_frame_time);
                synchronize_group_water_heights(moby);
            }
            if (random_integer_below(200) == 0) {
                SPLASH_ON_TILE(-0.05f);
            }
            break;
        case FLOOD_WAITS:
            if (vec_distance_xy(&moby->pos, &((Hero *)VIA_BASE(g_hero))->motion.pos) < 16.0f) {
                Hero *hero = (Hero *)VIA_BASE(g_hero);
                if (hero->motion.pos.f[2] < moby->pos.z) {
                    if (hero->state.control_mode == HERO_MODE_SWIM) {
                        if (hero->water_surface_z < moby->pos.z) {
                            hero->water_surface_z = moby->pos.z;
                        }
                    }
                }
            }
            if (vars->button >= 0) {
                if (vec_distance_xy(&moby->pos, &((Hero *)VIA_BASE(g_hero))->motion.pos) < 10.0f) {
                    Hero *hero = (Hero *)VIA_BASE(g_hero);
                    if (hero->ground_moby != 0 && hero->air_frames.s == 0 &&
                        hero->ground_moby->oclass == MOBY_CLASS_FLOOR_BUTTON) {
                        vars->unk_1C = 0;
                        moby->state = FLOOD_RISES;
                        rilgar_flood_stage = 0;
                        vars->timer = scale_ticks(rilgar_flood_stage_ticks[0]);
                    }
                }
            }
            if (random_integer_below(50) == 0) {
                SPLASH_ON_TILE(-0.01f);
            }
            break;
        case FLOOD_DONE:
            if (vars->button >= 0) {
                Hero *hero = (Hero *)VIA_BASE(g_hero);
                if (hero->state.current == HERO_STATE_DROWN && hero->state_timer == 2 /* once */) {
                    rilgar_flood_slowdown_count++;
                }
            } else if (vars->high_z < moby->pos.z) {
                l05_water_grids[vars->tile].blocks = 0;
                DeleteMoby(moby); /* the water has gone over it */
                return;
            }
            break;
        case FLOOD_RISES:
            if (fast_dec_timer(&vars->timer) != 0) {
                if (rilgar_flood_stage < LAST_FLOOD_STAGE) {
                    rilgar_flood_stage++;
                    vars->timer = scale_ticks(rilgar_flood_stage_ticks[rilgar_flood_stage]);
                }
            }
            moby->pos.z += rilgar_flood_stage_speeds[rilgar_flood_stage] * g_frame_time;
            synchronize_group_water_heights(moby);
            rilgar_flood_water_z = moby->pos.z;
            {
                Vec4 checkpoint; /* a place on his way */

                checkpoint.q = 0;
                checkpoint.f[0] = 211.0f;
                checkpoint.f[1] = 338.0f;
                checkpoint.f[2] = 25.0f;
                if (fast_vec_dist(checkpoint.f, &((Hero *)VIA_BASE(g_hero))->motion.pos) < 6.0f) {
                    if (rilgar_flood_checkpoint_reached == 0) {
                        rilgar_flood_checkpoint_reached = 1;
                        /* The last stage is the fastest. If that is to help him or to press him is not known. */
                        if (moby->pos.z > rilgar_flood_skip_height) {
                            rilgar_flood_stage = LAST_FLOOD_STAGE;
                        }
                    }
                }
            }
            if (vars->button >= 0) {
                Hero *hero = (Hero *)VIA_BASE(g_hero);
                if (hero->state.current == HERO_STATE_DROWN && hero->state_timer == 2 /* once */) {
                    rilgar_flood_slowdown_count++;
                }
            }
            if (moby->pos.z >= FLOOD_TOP_Z) {
                set_moby_list_state(moby->group, FLOOD_DONE);
            }
            break;
    }
    if (vars->tile >= 0) {
        PoolTile *tile = &l05_water_grids[vars->tile];
        float is_drawn;

        tile->z = moby->pos.z;
        is_drawn = 0.0f;
        if (check_scaled_vector_bsphere(moby, 48.0f) != -1 &&
            (moby->state < FLOOD_WAITS || moby->state > FLOOD_DONE ||
             (moby->pos.z > vars->low_z && moby->pos.z < vars->high_z))) {
            is_drawn = 1.0f;
        }
        if (is_drawn == 0.0f) {
            l05_water_grids[vars->tile].blocks = 0;
        } else {
            l05_water_grids[vars->tile].blocks = rilgar_water_tile_blocks[vars->tile];
        }
        if (vars->tile == 0) {
            pool_flush(l05_water_grids, WATER_TILES);
            AddDrawCallback(DrawRipplePatches, moby);
        }
        if (vars->tile == rilgar_water_override_patch) {
            l05_water_grids[vars->tile].blocks = rilgar_water_override_value;
            rilgar_water_tile_blocks[vars->tile] = rilgar_water_override_value;
        }
    }
}
