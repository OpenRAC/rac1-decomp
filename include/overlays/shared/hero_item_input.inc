/* What the button of the item in hand does: an attack with the Wrench, a swing, a shot, a throw. Each item has its
   own list of modes it works in. Returns 1 when the hero got a new state from it. At the end, whatever the item: R1
   pressed twice starts the hover of the Thruster-Pack. The body of process_hero_equipped_item_input, for every
   level: see hero_features.h. */
#if HERO_HAS_HOVERBOARD
    float muzzle[4];
#endif
    int out0, out1, out2;
    int start;
    int mask;

    if (g_hero.item_use_locked != 0 &&
#if HERO_HAS_HOVERBOARD
        g_hero.items[0].item_id != ITEM_DEVASTATOR_36 &&
#endif
        (g_hero.items[0].item_id != ITEM_WRENCH || g_hero.magnet_mode != 1)) {
        return 0;
    }
    if (g_hero.vehicle_mode != HERO_AS_RATCHET) {
        return 0;
    }
    if (g_hero.items[0].moby == 0) {
        return 0;
    }
    if (g_hero.items[0].state != HERO_ITEM_READY) {
        return 0;
    }
    start = g_hero.state_timer;
    mask = g_hero.items[0].button_mask;
    switch (g_hero.items[0].item_id) {
        case ITEM_WRENCH:
            if (g_hero.state.control_mode < 2U ||
                (g_hero.state.control_mode == HERO_MODE_JUMP && g_hero.frames_since_landing != 0)) {
                Moby *m;

                if (g_hero.on_slip_ground != 0) {
                    break;
                }
                if (!pad_pressed_within(mask, scale_ticks(7), &out0)) {
                    break;
                }
                m = g_hero.items[0].moby;
                if (m == 0) {
                    break;
                }
                if (!is_wrench_moby((char *)m)) {
                    break;
                }
                if (m->state != 0) {
                    break;
                }
                if ((g_controller_state.held & (PAD_R2 | PAD_R1)) ||
                    ((g_hero.state.current == HERO_STATE_LOOK ||
                      g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) &&
                     g_hero.state_timer > scale_ticks(20))) {
                    if ((g_hero.state.current == HERO_STATE_LOOK ||
                         g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) &&
                        g_hero.state_timer > scale_ticks(20)) {
                        launch_hero_wrench();
                        break;
                    }
                    HeroEnterMoveState(HERO_STATE_WRENCH_THROW, 1);
                    break;
                }
                if (g_hero.magnet_mode == 1) {
                    HeroEnterMoveState(HERO_STATE_MAGNET_ATTACK, 1);
                } else {
                    HeroEnterMoveState(HERO_STATE_WRENCH_COMBO, 1);
                }
                break;
            }
            if (g_hero.state.current == HERO_STATE_JUMP || g_hero.state.current == HERO_STATE_RUN_JUMP ||
                g_hero.state.current == HERO_STATE_PACK_GLIDE || g_hero.state.current == HERO_STATE_FALL ||
                (g_hero.state.current == HERO_STATE_DOUBLE_JUMP && g_hero.anim_frame > 32.0f) ||
                (g_hero.state.current == HERO_STATE_HIGH_JUMP && g_hero.high_jump_dir != STICK_BACK &&
                 g_hero.anim_frame > 18.0f) ||
                (g_hero.state.current == HERO_STATE_HIGH_JUMP && g_hero.high_jump_dir == STICK_BACK &&
                 g_hero.anim_frame > 20.0f) ||
                g_hero.state.current == HERO_STATE_GRAPPLE_SWING_FALL || g_hero.state.current == HERO_STATE_WALL_JUMP) {
                if (g_hero.state_timer > scale_ticks(10)) {
                    int buffer = scale_ticks(10);

                    if (g_hero.state.current == HERO_STATE_HIGH_JUMP ||
                        g_hero.state.current == HERO_STATE_DOUBLE_JUMP) {
                        buffer = scale_ticks(18);
                    }
                    if (!pad_pressed_within(mask, buffer, 0)) {
                        break;
                    }
                    if ((g_hero.past_jump_apex == 0 && g_hero.ground_distance > 0.1f) ||
                        (g_hero.past_jump_apex != 0 && g_hero.ground_distance > 0.57f) ||
                        (g_hero.state.current == HERO_STATE_PACK_GLIDE && g_hero.ground_distance > 0.57f)) {
#if HERO_HAS_ZIPLINE
                        if (g_hero.grab_rail_found != 0) {
                            break;
                        }
#endif
                        HeroEnterMoveState(HERO_STATE_WRENCH_SLAM, 1);
                        break;
                    }
                    if (g_hero.on_slip_ground != 0) {
                        break;
                    }
                    HeroEnterMoveState(HERO_STATE_WRENCH_COMBO, 1);
                    break;
                }
            }
            if (g_hero.state.control_mode == HERO_MODE_ATTACK) {
                HeroAttack *attack = &attack_records[g_hero.attack_record];
                int buffer;

                if (g_hero.state.current == HERO_STATE_WRENCH_THROW) {
                    if (g_hero.state_timer > scale_ticks(30)) {
                        if (g_hero.anim_changing != 0) {
                            break;
                        }
                        if (g_hero.anim_frame >= (float)attack->next_frame &&
                            (g_controller_state.held & (PAD_R2 | PAD_R1)) &&
                            pad_pressed_within(mask, scale_ticks(15), 0)) {
                            HeroEnterMoveState(HERO_STATE_WRENCH_THROW, 1);
                            break;
                        }
                    }
                }
                if (g_hero.anim_changing != 0) {
                    break;
                }
                if (!(g_hero.anim_frame >= (float)attack->next_frame)) {
                    break;
                }
                buffer = (truncate_float_to_s32(g_hero.anim_frame) - attack->buffer_frame) * 2;
                if (buffer <= 0) {
                    buffer = 1;
                }
                if (buffer > scale_ticks(15)) {
                    buffer = scale_ticks(15);
                }
                if (g_hero.on_slip_ground != 0) {
                    break;
                }
                if (!pad_pressed_within(mask, buffer, 0)) {
                    break;
                }
                if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                    HeroEnterMoveState(HERO_STATE_WRENCH_THROW, 1);
                    break;
                }
                if (g_hero.magnet_mode == 1) {
                    HeroEnterMoveState(HERO_STATE_MAGNET_ATTACK, 1);
                } else {
                    HeroEnterMoveState(HERO_STATE_WRENCH_COMBO, 1);
                }
            }
            break;
#if HERO_HAS_SWINGSHOT
        case ITEM_SWINGSHOT: {
            int buffer;

            select_hero_grapple_swing_target();
            select_hero_grapple_target();
            buffer = scale_ticks(5);
            if (g_hero.air_frames.s != 0) {
                buffer = scale_ticks(8);
            }
            if (g_hero.state.control_mode < 2U || g_hero.state.control_mode == HERO_MODE_JUMP ||
                g_hero.state.control_mode == HERO_MODE_FALL || g_hero.state.control_mode == HERO_MODE_GRIND ||
                g_hero.state.control_mode == HERO_MODE_GLIDE || g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) {
                if (pad_pressed_within(mask, buffer, 0) ||
                    ((g_controller_state.held & mask) && g_hero.items[0].ready_frames > scale_ticks(15))) {
                    if (g_hero.swing_target_in_sight != 0) {
                        if (g_hero.grapple_target_in_sight != 0) {
                            if (g_hero.swing_target_dist < g_hero.grapple_target_dist) {
                                g_hero.grapple_target_in_sight = 0;
                            } else {
                                g_hero.swing_target_in_sight = 0;
                            }
                        }
                        if (g_hero.swing_target_in_sight != 0 && g_hero.grapple_lockout_timer == 0 &&
                            g_hero.state.current != HERO_STATE_GRAPPLE_SWING) {
                            HeroEnterMoveState(HERO_STATE_GRAPPLE_SWING, 1);
                            break;
                        }
                    }
                    if (g_hero.grapple_target_in_sight != 0 && g_hero.grapple_lockout_timer == 0) {
                        HeroEnterMoveState(HERO_STATE_GRAPPLE_SHOOT, 1);
                    }
                }
            }
        } break;
#endif
        case ITEM_HOLOGUISE:
            if (g_hero.vehicle_mode != HERO_AS_RATCHET) {
                break;
            }
            if (!Hero_CanUseGadget()) {
                break;
            }
            if (!pad_pressed_within(mask, scale_ticks(7), 0)) {
                break;
            }
            if (chosen_items != ITEM_HOLOGUISE) {
                break;
            }
            if (g_hero.items[0].moby->oclass != MOBY_CLASS_HOLOGUISE) {
                break;
            }
            if (g_hero.vehicle_toggle_timer != 0) {
                break;
            }
            play_hero_sound(24, 0);
            g_hero.vehicle_toggle_timer = 18;
            g_hero.scale_sequence_step = 1;
            break;
        case ITEM_PDA:
            if (g_hero.state.control_mode < 3U || g_hero.state.control_mode == HERO_MODE_JUMP ||
                g_hero.state.control_mode == HERO_MODE_GLIDE) {
                if (pad_pressed_within(mask, scale_ticks(8), 0)) {
                    open_vendor_menu(0);
                }
            }
            break;
        case ITEM_BLASTER:
            if (g_hero.state.control_mode < 2U || g_hero.state.control_mode == HERO_MODE_CROUCH ||
                g_hero.state.control_mode == HERO_MODE_FALL || g_hero.state.control_mode == HERO_MODE_JUMP ||
                g_hero.state.control_mode == HERO_MODE_GLIDE || g_hero.state.control_mode == HERO_MODE_GRIND ||
                g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) {
                BlasterItemVars *pv;

                if (g_hero.items[0].moby == 0) {
                    break;
                }
                pv = (BlasterItemVars *)g_hero.items[0].moby->pvars;
                if (((g_controller_state.held & mask) && g_hero.items[0].ready_frames > scale_ticks(5)) ||
                    (g_controller_state.pressed & mask)) {
                    if (get_ammo(-1)) {
                        if (g_hero.item_anim_active == 0) {
                            start_equipped_item_animation();
                        }
                        break;
                    }
                }
                if (g_controller_state.held & mask) {
                    if (!get_ammo(-1)) {
                        if (!voice_is_playing(g_hero.items[0].moby, pv->empty_voice)) {
                            pv->empty_voice = Moby_PlaySound(0, 0, (int)g_hero.items[0].moby);
                        }
                    }
                }
            }
            break;
        case ITEM_BOMB_GLOVE:
        case ITEM_MINE_GLOVE:
        case ITEM_GLOVE_OF_DOOM:
        case ITEM_DRONE_DEVICE:
        case ITEM_DECOY_GLOVE:
            if ((g_hero.state.control_mode == HERO_MODE_IDLE && g_hero.state.current != HERO_STATE_LOOK_WITH_WEAPON) ||
                g_hero.state.control_mode == HERO_MODE_RUN || g_hero.state.control_mode == HERO_MODE_CROUCH ||
                g_hero.state.control_mode == HERO_MODE_GLIDE || g_hero.state.control_mode == HERO_MODE_GRIND ||
                (g_hero.state.control_mode == HERO_MODE_JUMP && g_hero.jump_allows_items != 0) ||
                (g_hero.state.current == HERO_STATE_GLOVE_THROW && g_hero.anim_frame > 25.0f)) {
                int buffer;
                int ready;

                if (g_hero.item_anim_active != 0) {
                    break;
                }
                buffer = scale_ticks(7);
                ready = g_hero.items[0].ready_frames;
                if (pad_pressed_within(mask, buffer <= ready ? buffer : ready, &out1) ||
                    ((g_controller_state.held & PAD_CIRCLE) && ready > scale_ticks(8) && ready < scale_ticks(17))) {
                    if (get_ammo(-1)) {
                        if (g_hero.state.control_mode == HERO_MODE_CROUCH ||
                            g_hero.state.control_mode == HERO_MODE_IDLE || g_hero.state.current == HERO_STATE_STOP ||
                            (g_hero.state.control_mode == HERO_MODE_RUN && g_hero.stick_magnitude < 0.7f)) {
                            HeroEnterMoveState(HERO_STATE_GLOVE_THROW, 1);
                        } else {
                            start_equipped_item_animation();
                        }
                        break;
                    }
                    if (g_hero.items[0].moby != 0) {
                        Moby_PlaySound(0, 0, (int)g_hero.items[0].moby);
                    }
                }
            }
            break;
        case ITEM_WALLOPER:
            if (g_hero.state.control_mode < 2U ||
                (g_hero.state.control_mode == HERO_MODE_JUMP && g_hero.frames_since_landing != 0)) {
                if (g_hero.state.current != HERO_STATE_LOOK) {
                    int buffer = scale_ticks(10);
                    int ready = g_hero.items[0].ready_frames;

                    if (pad_pressed_within(mask, buffer <= ready ? buffer : ready, &out2)) {
                        if (g_hero.items[0].moby != 0) {
                            HeroEnterMoveState(HERO_STATE_WALLOPER_ATTACK, 1);
                            if (g_hero.items[0].moby != 0) {
                                Moby_PlaySound(0, 0, (int)g_hero.items[0].moby);
                            }
                        }
                    }
                }
            }
            break;
        case ITEM_MORPH_O_RAY:
            if (g_hero.items[0].moby != 0) {
                if (g_controller_state.pressed & mask) {
                    start_equipped_item_animation();
                }
            }
            break;
#if HERO_HAS_HOVERBOARD
        case ITEM_DEVASTATOR_36: {
            Moby *launcher;
            Moby *best;
            MoveUsage *stats;

            if (g_hero.race_ammo != 0) {
                if (help_records_131_count[0] == 0 && usage_stats_entry27_count[0] == 0) {
                    if (++g_hero.help_hint_frames > (int)((float)scale_ticks(20) * 60.0f)) {
                        help_request(HELP_FIRE_ROCKET, HELP_RECORD_FIRE_ROCKET);
                    }
                }
            }
            launcher = (Moby *)g_hero.items[0].moby;
            if (launcher == 0) {
                break;
            }
            if (fast_dec_byte_timer(&g_hero.shot_cooldown) == 2 && g_hero.race_ammo != 0) {
                g_hero.race_ammo--;
            }
            if (g_hero.race_ammo == 0) {
                break;
            }
            if (g_hero.shot_cooldown != 0) {
                break;
            }
            if (!pad_pressed_within(mask, scale_ticks(7), 0)) {
                break;
            }
            /* Aims at the racer who is nearest, with a penalty for being off to the side, or up or down. A racer more
               than 45 degrees off does not count. */
            best = 0;
            if (g_hero.hoverboard_moby != 0) {
                HoverboardVars *pv = (HoverboardVars *)g_hero.hoverboard_moby->pvars;
                float best_score = 9999999.0f;
                int i;

                i = 0;
                while (i < 5) {
                    int id = pv->racers[i];
                    Moby *racer;
                    float side_angle, up_angle, distance, score;

                    if (id == -1) {
                        i++;
                        continue;
                    }
                    racer = &moby_pool[id];
                    side_angle =
                        FastDiffRots(g_hero.motion.rot.f[2], fast_atan2(racer->pos.x - g_hero.motion.pos.f[0],
                                                                        racer->pos.y - g_hero.motion.pos.f[1]));
                    if (!(side_angle > DEG(45))) {
                        up_angle = FastDiffRots(fast_atan2(vec_distance_xy(g_hero.motion.pos.f, &racer->pos),
                                                           racer->pos.z - g_hero.motion.pos.f[2]),
                                                0.0f);
                        if (!(up_angle > DEG(45))) {
                            distance = vec_distance_xy(&racer->pos, g_hero.motion.pos.f);
                            score = distance;
                            score += distance * side_angle * 2.0f;
                            score += distance * up_angle * 2.0f;
                            if (best == 0 || score < best_score) {
                                best = racer;
                                best_score = score;
                            }
                        }
                    }
                    i++;
                }
            }
            stats = (MoveUsage *)usage_stats;
            launcher->command = scale_ticks(7);
            g_hero.shot_cooldown = scale_ticks(50);
            COUNT_USE(stats[USAGE_RACE_ROCKET])
            Moby_PlaySound(0, 0, (int)launcher);
            moby_point_position(launcher, 0, muzzle);
            create_rocket_1475_moby(launcher, muzzle, best, g_hero.motion.rot.f[2], g_hero.motion.rot.f[1]);
        } break;
#endif
    }
    if (g_hero.state_timer == start) {
        if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK && g_hero.state.current != HERO_STATE_THRUSTER_HOVER &&
            (g_hero.magnet_mode == 0 || item_available[ITEM_MAGNEBOOTS] == 0) && g_hero.pack_disabled == 0) {
            fast_dec_timer(&hero_hover_start_tap_timer);
            if (hero_hover_start_tap_timer != 0) {
                if (g_hero.state.control_mode < 2U || g_hero.state.control_mode == HERO_MODE_CROUCH ||
                    ((g_hero.state.control_mode == HERO_MODE_FALL || g_hero.state.control_mode == HERO_MODE_JUMP) &&
                     g_hero.grounded_frames != 0)) {
                    if ((g_controller_state.held & PAD_R1) && (g_controller_state.pressed & PAD_R1)) {
                        HeroEnterMoveState(HERO_STATE_THRUSTER_HOVER, 1);
                    }
                }
            }
            if ((g_controller_state.pressed & PAD_R1) && g_hero.state.current != HERO_STATE_THRUSTER_HOVER) {
                hero_hover_start_tap_timer = scale_ticks(30);
            }
        } else if (g_hero.state.current != HERO_STATE_WRENCH_COMBO &&
                   g_hero.state.current != HERO_STATE_THRUSTER_HOVER &&
                   g_hero.state.current != HERO_STATE_WRENCH_THROW && g_hero.state.current != HERO_STATE_HURT) {
            g_hero.hover_active = 0;
        }
    }
    return g_hero.state_timer < start;
