/* The body of the hero's movement function, for every level: how the hero moves this frame in the state they are in.
   Each level's file includes it with its own names for the level's data and functions, and hero_features.h switches its
   parts on and off. */

/* Where a level's build put the vectors of two states in vec[]: it depends on the states that the level has. */
#if HERO_HAS_HOVERBOARD
#define SWING_ROT 6
#define SWING_BASIS 2
#define SWING_INV_BASIS 7
#define SWING_PUSH 11
#else
#define SWING_ROT 2
#define SWING_BASIS 4
#define SWING_INV_BASIS 8
#define SWING_PUSH 3
#endif
#if HERO_HAS_SWINGSHOT
#define RISE_HIT 1
#define RISE_HIT_DIR 4
    FVec4 vec[14];
#else
#define RISE_HIT 3
#define RISE_HIT_DIR 1
    FVec4 vec[6];
#endif
    Moby *moby;
    int prev_step;
    int prev_anim;
    int high_up; /* hovers well above the ground; MAGNET_RUN sets it too, but does not read it */
    float *vel;
#if HERO_HAS_MAGNEBOOTS
    float wide_turn;
#endif

    moby = g_hero.moby;
    prev_step = g_hero.state.step;
    prev_anim = moby->next_seq;
#if HERO_HAS_MAGNEBOOTS
    wide_turn = DEG(40);
#endif
    switch (g_hero.state.current) {
        /* Standing still: slows to a stop, and turns on the spot when crouched, with the button of an item held, or in
           first person. */
        case HERO_STATE_IDLE:
        case HERO_STATE_LOOK:
        case HERO_STATE_STOP:
        case HERO_STATE_CROUCH:
        case HERO_STATE_ITEM_BUTTON_RELEASE_WAIT:
        case HERO_STATE_VISIBOMB:
        case HERO_STATE_LOOK_WITH_WEAPON:
        case HERO_STATE_STAND_STILL_31:
        case HERO_STATE_DYING:
        case HERO_STATE_MAGNET_ATTACK:
        case HERO_STATE_MAGNET_JUMP:
        case HERO_STATE_STAND_STILL:
        case HERO_STATE_ELECTRIC_DEATH: {
            float decel;

#if HERO_HAS_SWIM
            if (g_hero.wading != 0) {
                emit_hero_periodic_surface_effect(15, 30);
            }
#endif
#if HERO_HAS_ICE
            if (g_hero.on_ice_ground != 0) {
                build_scaled_hero_move_impulse(0.7f, g_frame_time * 0.0f);
            } else
#endif
            {
                build_scaled_hero_move_impulse(0.5f, g_frame_time * 2.0f);
            }
            stop_hero_motion_without_forward_support(3.7f, 0.0f);
            stick_target(1.0f, 0);
            if (g_hero.state.current == HERO_STATE_LOOK || g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) {
                if (g_hero.hide_hero != 0) {
                    *(u128 *)vec[0] = 0;
                    vec[0][0] = 1.0f;
                    transform_vector_by_basis(g_hero.motion.move_dir.f, vec[0], gCameraLvl.matrix);
                    g_hero.motion.move_yaw = gCameraLvl.rot.f[2];
                    turn_to(0, g_frame_scale_sq, g_frame_scale_sq * 0.0f, g_frame_time * DEG(10000));
                    if (look_stat_timer > 0) {
                        if (fast_dec_timer(&look_stat_timer)) {
                            COUNT_USE(usage_stats[USAGE_LOOK])
                            look_stat_timer = -1;
                            (look_stat_count)++;
                        }
                    }
                }
            }
            if (g_hero.state.current == HERO_STATE_STOP) {
                if (try_start_hero_item_idle_animation() != 0) {
                    break;
                }
            }
            if (g_hero.state.current == HERO_STATE_CROUCH ||
                g_hero.state.current == HERO_STATE_ITEM_BUTTON_RELEASE_WAIT) {
                if (g_hero.stick_magnitude > 0.2f || g_hero.moby->next_seq == HERO_ANIM_TURN ||
                    g_hero.moby->next_seq == HERO_ANIM_TURN + 1) {
                    if (g_hero.state.current == HERO_STATE_CROUCH) {
                        turn_to(0, g_frame_scale_sq * 0.002f, g_frame_scale_sq * 0.07f, g_frame_time * DEG(400));
                    } else if (g_hero.state.current == HERO_STATE_ITEM_BUTTON_RELEASE_WAIT) {
                        turn_hero_toward_move_direction_for_item();
                    }
                    if (absolute_float(g_hero.motion.yaw_rate) > g_frame_time * DEG(20)) {
                        int neg;
                        int anim;

                        neg = 1;
                        if (!(g_hero.motion.yaw_rate < 0.0f)) {
                            neg = 0;
                        }
                        anim = neg + HERO_ANIM_TURN;
                        if (g_hero.moby->next_seq != anim) {
                            set_hero_animation(anim, 0, scale_ticks(5));
                        }
                        g_hero.anim_speed = absolute_float(g_hero.motion.yaw_rate) / (g_frame_time * DEG(190));
                        if (g_hero.anim_speed < 0.55f) {
                            g_hero.anim_speed = 0.55f;
                        }
                        if (g_hero.anim_speed > 2.5f) {
                            g_hero.anim_speed = 2.5f;
                        }
                    } else if (g_hero.motion.yaw_rate == 0.0f) {
                        int anim;

                        anim = 13;
                        if (g_hero.state.current == HERO_STATE_ITEM_BUTTON_RELEASE_WAIT) {
                            anim = hero_idle_sequence(0);
                        }
                        if (g_hero.moby->next_seq != anim) {
                            set_hero_animation(anim, 0, scale_ticks(7));
                        }
                    }
                }
            }
            g_hero.target_speed = 0.0f;
            if (g_hero.state.current == HERO_STATE_STOP) {
                float t;

                t = g_hero.motion.move_slope + 1.0f;
                if (t > 1.0f) {
                    t = 1.0f;
                }
                decel = g_frame_time_sq * 12.0f * t;
                g_hero.stop_decel = decel;
                if (g_hero.moby->seq == g_hero.moby->next_seq && g_hero.moby->seq != HERO_ANIM_RUN_END) {
                    float frames;

                    frames = g_hero.motion.flat_speed / decel;
                    if (scale_ticks(5) < frames && g_hero.moby->next_frame < 5.5f) {
                        adjust_hero_animation_speed_for_target_frame(13.0f, frames, 0.5f, -1.0f);
                        if (g_hero.anim_speed > 1.1f) {
                            g_hero.anim_speed = 1.1f;
                        }
                    } else if (g_hero.moby->next_frame > 6.5f) {
                        g_hero.anim_speed = 1.0f;
                    }
                }
            } else {
                if (g_hero.state.current == HERO_STATE_CROUCH) {
#if HERO_HAS_ICE
                    if (g_hero.on_ice_ground != 0) {
                        decel = g_frame_time_sq * 1.7f;
                    } else
#endif
                    {
                        decel = g_frame_time_sq * 6.48f;
                    }
                } else {
                    decel = g_frame_time_sq * 12.6f;
                }
            }
            speed_step(0.0f, decel);
            clear_vector(g_hero.motion.velocity.f);
            reduce_and_apply_hero_planar_velocity_addend(decel);
            if (g_hero.on_magnet_ground != 0 && item_available[ITEM_MAGNEBOOTS] != 0) {
                if (g_hero.ground_distance > 0.2f) {
                    add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity.f,
                                            g_frame_time_sq * 24.0f);
                } else {
                    add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                                            g_frame_time_sq * 54.0f);
                    if (g_hero.ground_moby != 0) {
                        qcopy(g_hero.motion.pos.f, g_hero.ground_point.f);
                        g_hero.ground_distance = 0.0f;
                        g_hero.air_frames.s = 0;
                    }
                }
            } else {
                clip_hero_velocity_against_probed_surfaces(0);
                if (g_hero.air_frames.s != 0) {
                    add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                            g_frame_time_sq * 25.0f);
                    correct_hero_airborne_wall_velocity();
                } else {
                    add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                                            g_frame_time_sq * 54.0f);
                }
            }
#if HERO_HAS_BURNING_GROUND
            if (g_hero.color_fade_active != 0) {
                spawn_hero_radial_particle_burst();
            }
#endif
        } break;
#if HERO_HAS_ICE_WATER
        /* Freezing in ice water: an ice cube fades in around the hero and follows them. */
        case HERO_STATE_FREEZE_IN_WATER:
            if (g_hero.freeze_moby == 0) {
                Moby *m;

                m = (Moby *)CreateMoby(MOBY_CLASS_ICE_CUBE);
                g_hero.freeze_moby = m;
                if (g_hero.freeze_moby != 0) {
                    qcopy(&m->pos, g_hero.motion.pos.f);
                    qcopy(&m->rot, g_hero.motion.rot.f);
                    m->draw_dist = 64;
                    g_hero.freeze_moby->visible = 1;
                    g_hero.freeze_moby->update_dist = 0;
                    g_hero.freeze_moby->alpha = 0;
                    g_hero.freeze_moby->flags |= 0x800;
                    moby_build_matrix(g_hero.freeze_moby);
                    Moby_PlaySound(0, 0, g_hero.freeze_moby);
                }
            }
            if (g_hero.freeze_moby != 0) {
                g_hero.freeze_moby->alpha += truncate_float_to_s32(frame_scale * 5.0f);
                if (g_hero.freeze_moby->alpha > 128) {
                    g_hero.freeze_moby->alpha = 128;
                }
                {
                    Moby *dst = g_hero.freeze_moby;
                    Moby *src = g_hero.moby;

                    qcopy(&dst->pos, &src->pos);
                    qcopy(&dst->rot, &src->rot);
                    moby_build_matrix(dst);
                }
            }
            g_hero.motion.velocity.f[2] = 0.0f;
            {
                float len;

                len = vector_length_xy(g_hero.motion.velocity.f);
                clamp_vec_length_xy(frame_scale * -0.07999998f * len + len, g_hero.motion.velocity.f,
                                    g_hero.motion.velocity.f);
            }
            update_hero_water_height_and_bobbing();
            break;
#endif
#if HERO_HAS_SWIM
        /* Swimming under water. Square and Cross tilt the hero. */
        case HERO_STATE_SWIM:
        case HERO_STATE_SWIM_IDLE:
        case HERO_STATE_HYDRO_PACK_DASH: {
            float lim;
            float pitch;
            float pressure;
            float damping;
            float accel;
            float old;
            float pitch_change;
            float ang;
            float lean;

            if (g_hero.state.current == HERO_STATE_HYDRO_PACK_DASH) {
                start_hero_voice_slot(5, (int)g_hero.moby, 19);
            } else {
                if (g_hero.pack_swim_voice != -1) {
                    VoicePoolRow *e = (VoicePoolRow *)(voice_pool + g_hero.pack_swim_voice * 112);

                    if (e->owner == g_hero.moby) {
                        if (e->state != 0) {
                            Sound_StopSlot(g_hero.pack_swim_voice);
                        }
                    }
                }
                g_hero.pack_swim_voice = -1;
            }
            if (g_hero.splash_effect_timer != 0) {
                int n;

                FastDecTimer(&g_hero.splash_effect_timer);
                n = g_hero.splash_effect_timer >> 2;
                if (n > 8) {
                    n = 8;
                }
                emit_hero_randomized_motion_effects(n, BUBBLES_AT_BODY);
            }
            if (g_hero.state.current == HERO_STATE_SWIM && g_hero.anim_changing == 0) {
                if (g_hero.anim_frame > 0.0f && g_hero.anim_frame < 10.0f) {
                    emit_hero_randomized_motion_effects(4, BUBBLES_AT_HANDS);
                }
            }
            if (g_hero.state.current == HERO_STATE_SWIM_IDLE && g_hero.state.prev == HERO_STATE_HYDRO_PACK_DASH &&
                g_hero.state_timer < scale_ticks(15)) {
                emit_hero_randomized_motion_effects((scale_ticks(20) - g_hero.state_timer) / 3 + 1, BUBBLES_AT_HANDS);
            }
            if (g_hero.state.step == STEP_DIVES) {
                if (g_hero.state_timer == 1) {
                    emit_hero_surface_effect_burst(3, 16, 0);
                    if (level_pool_draw_tiles != 0) {
                        pool_splash(level_pool_draw_tiles, level_pool_draw_count, 0, g_hero.motion.pos.f[0],
                                    g_hero.motion.pos.f[1], 0.4f, -0.3f);
                    }
                    g_hero.splash_effect_timer = scale_ticks(70);
                }
                if (++g_hero.swim_enter_frames > scale_ticks(40)) {
                    g_hero.state.step = STEP_SWIMS;
                }
            }
            lim = g_frame_time * DEG(40);
            pitch = 0.0f;
            pressure = g_controller_state.analog[PAD_PRESSURE_CROSS] < g_controller_state.analog[PAD_PRESSURE_SQUARE]
                           ? g_controller_state.analog[PAD_PRESSURE_SQUARE]
                           : g_controller_state.analog[PAD_PRESSURE_CROSS];
            damping = g_frame_scale_sq * 0.2f;
            accel = g_frame_scale_sq * 0.015f;
            lim = lim + (g_frame_time * DEG(70) - lim) * pressure;
            if (((g_controller_state.held & PAD_SQUARE) && !(g_controller_state.held & PAD_CROSS)) ||
                g_hero.state.step == STEP_DIVES) {
                float t;

                t = g_controller_state.analog[PAD_PRESSURE_SQUARE] * 1.5f;
                if (t > 1.0f) {
                    t = 1.0f;
                }
                if (t < 0.2f) {
                    t = 0.2f;
                }
                if (g_controller_state.model != PAD_DUALSHOCK2) {
                    g_hero.swim_cross_hold_frames = 0;
                    g_hero.swim_square_hold_frames++;
                    t = g_hero.swim_square_hold_frames * 0.5f / scale_ticks(20) + 0.5f;
                    if (t > 1.0f) {
                        t = 1.0f;
                    }
                }
                if (g_hero.state.step == STEP_DIVES && t < 0.35f) {
                    t = 0.35f;
                }
                pitch = t * DEG(78);
            } else if (g_controller_state.held & PAD_CROSS) {
                float t;

                t = g_controller_state.analog[PAD_PRESSURE_CROSS] * 1.5f;
                if (t > 1.0f) {
                    t = 1.0f;
                }
                if (t < 0.2f) {
                    t = 0.2f;
                }
                if (g_controller_state.model != PAD_DUALSHOCK2) {
                    g_hero.swim_square_hold_frames = 0;
                    g_hero.swim_cross_hold_frames++;
                    t = g_hero.swim_cross_hold_frames * 0.5f / scale_ticks(20) + 0.5f;
                    if (t > 1.0f) {
                        t = 1.0f;
                    }
                }
                if (g_hero.underwater_air < 1500.0f) {
                    t = 1.0f;
                }
                pitch = t * -DEG(78);
            } else {
                g_hero.swim_cross_hold_frames = 0;
                g_hero.swim_square_hold_frames = 0;
            }
            if (g_controller_state.held & PAD_CROSS) {
                g_hero.jump_button_frames++;
                if (g_controller_state.analog[PAD_PRESSURE_CROSS] > 0.75f) {
                    /* BUG: no braces, so only the count depends on the if. */
                    if (++g_hero.swim_hard_press_frames > scale_ticks(90))
                        COUNT_USE(usage_stats[USAGE_SWIM_HARD_PRESS])
                } else {
                    g_hero.swim_hard_press_frames = 0;
                }
            } else {
                g_hero.jump_button_frames = 0;
                g_hero.swim_hard_press_frames = 0;
            }
            if (g_controller_state.pressed & PAD_CROSS) {
                if (level_frame_count - g_hero.last_cross_press_frame < scale_ticks(70)) {
                    g_hero.swim_cross_tap_count++;
                }
                g_hero.last_cross_press_frame = level_frame_count;
            }
            if (g_hero.jump_button_frames > scale_ticks(70)) {
                g_hero.swim_cross_tap_count = 0;
            }
            if (g_controller_state.held & PAD_SQUARE) {
                g_hero.swim_cross_tap_count = 0;
            }
            if (g_hero.state.current == HERO_STATE_SWIM_IDLE) {
                pitch = 0.0f;
            }
            old = g_hero.motion.rot.f[1];
            spring_angle(&g_hero.motion.rot.f[1], pitch, &g_hero.swim_pitch_vel, 0, accel, damping, lim);
            pitch_change = FastSubRots(g_hero.motion.rot.f[1], old);
            stick_target(1.0f, 0);
            turn_to(0, g_frame_scale_sq * 0.007f, g_frame_scale_sq * 0.08f, g_frame_time * DEG(300));
            g_hero.swim_yaw_rate = g_hero.motion.yaw_rate;
            fast_dec_timer(&g_hero.swim_enter_timer);
            if (g_hero.state.step == STEP_DIVES) {
                g_hero.target_speed = g_frame_time * 6.0f;
            } else if (g_hero.state.current == HERO_STATE_HYDRO_PACK_DASH) {
                if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                    g_hero.target_speed = g_frame_time * 7.0f;
                } else {
                    g_hero.target_speed = g_frame_time * 7.0f * 0.4f;
                }
            } else {
                g_hero.target_speed = g_frame_time * 3.0f;
            }
            {
                float s;

                s = g_hero.stick_magnitude;
                if ((g_controller_state.held & (PAD_CROSS | PAD_SQUARE)) || g_hero.state.step == STEP_DIVES) {
                    if (s < 1.0f) {
                        s = 1.0f;
                    }
                }
                if (g_hero.stick_magnitude > 0.15f) {
                    float m;

                    m = 0.35f;
                    if (g_hero.state.current == HERO_STATE_HYDRO_PACK_DASH) {
                        m = 0.4f;
                    }
                    if (s < m) {
                        s = m;
                    }
                }
                if (g_hero.state.current != HERO_STATE_HYDRO_PACK_DASH ||
                    !(g_controller_state.held & (PAD_R2 | PAD_R1))) {
                    g_hero.target_speed *= s;
                }
            }
            if (fast_dec_timer(&g_hero.puff_timer)) {
                moby_point_position(g_hero.moby, 4, vec[0]);
                *(u128 *)vec[2] = 0;
                vec[2][0] = 0.4f;
                transform_vector_by_basis(vec[2], vec[2], &g_hero.moby->rot_row0);
                FastVecAdd(vec[0], vec[0], vec[2]);
                qcopy(vec[1], g_hero.motion.displacement.f);
                vec_scale_to_length(vec[2], vec[2], g_frame_time * 1.5f);
                FastVecAdd(vec[1], vec[1], vec[2]);
                vec[1][2] += g_frame_time * 2.0f;
                spawn_bubble_particle(vec[0], vec[1], 25200.0f, -1.0f);
                if (random_integer_below(100) < 40.0f) {
                    g_hero.puff_timer = random_int_between(scale_ticks(4), scale_ticks(11));
                } else {
                    g_hero.puff_timer = random_int_between(scale_ticks(40), scale_ticks(90));
                }
            }
            if (g_hero.state.current == HERO_STATE_HYDRO_PACK_DASH) {
                if (FastDecTimer(&g_hero.pack_particle_timer)) {
                    Moby *m;

                    m = g_hero.items[3].moby;
                    if (m != 0 && m->oclass == MOBY_CLASS_HYDRO_PACK) {
                        int i;

                        for (i = 0; i < 4; i++) {
                            moby_point_position(m, i % 2, vec[0]);
                            *(u128 *)vec[2] = 0;
                            vec[2][0] = -0.15f;
                            transform_vector_by_basis(vec[2], vec[2], &g_hero.moby->rot_row0);
                            FastVecAdd(vec[0], vec[0], vec[2]);
                            vec[0][0] += random_float_between(0.0f, 0.03f);
                            vec[0][1] += random_float_between(0.0f, 0.03f);
                            vec[0][2] += random_float_between(0.0f, 0.03f);
                            qcopy(vec[1], g_hero.motion.displacement.f);
                            AddSphericalOffset(vec[1], vec[1], g_frame_time * -0.75f, g_hero.motion.rot.f[2],
                                               g_hero.motion.rot.f[1]);
                            g_hero.pack_particle_timer = truncate_float_to_s32(
                                (g_frame_time * 7.0f - g_hero.ground_speed) / (g_frame_time * 7.0f) * scale_ticks(5));
                            spawn_bubble_particle(vec[0], vec[1], random_float_between(6300.0f, 9450.0f), -1.0f);
                        }
                    }
                }
            }
            if (g_hero.state.current == HERO_STATE_HYDRO_PACK_DASH) {
                speed_step(g_frame_time_sq * 13.0f, g_frame_time_sq * 8.0f);
            } else {
                speed_step(g_frame_time_sq * 7.0f, g_frame_time_sq * 4.0f);
            }
            ang = FastAddRots(-g_hero.motion.rot.f[1], 0.0f);
            if (g_hero.state.current == HERO_STATE_HYDRO_PACK_DASH) {
                BuildSphericalOffset(g_hero.motion.velocity.f, g_hero.ground_speed, g_hero.motion.rot.f[2], ang);
            } else if (g_hero.state.current == HERO_STATE_SWIM) {
                float v;

                v = g_hero.ground_speed * sample_hero_animation_curve(hero_swim_speed_by_frame, 30) *
                    5.0f;
                if (g_hero.state.prev == HERO_STATE_HYDRO_PACK_DASH && g_hero.state_timer < scale_ticks(15)) {
                    if (v < g_frame_time * 4.5f) {
                        v = g_frame_time * 4.5f;
                    }
                }
                BuildSphericalOffset(g_hero.motion.velocity.f, v, g_hero.motion.rot.f[2], ang);
            } else if (g_hero.state.current == HERO_STATE_SWIM_IDLE) {
                float len;

                len = FastVecLength(g_hero.motion.momentum.f);
                if (g_hero.state.prev == HERO_STATE_HYDRO_PACK_DASH) {
                    ApproachValue(&len, 0.0f, g_frame_time_sq * 8.0f);
                } else {
                    ApproachValue(&len, 0.0f, g_frame_time_sq * 4.0f);
                }
                vec_scale_to_length(g_hero.motion.momentum.f, g_hero.motion.momentum.f, len);
                qcopy(g_hero.motion.velocity.f, g_hero.motion.momentum.f);
            }
            clip_hero_velocity_against_probed_surfaces(0);
            lean = g_hero.swim_yaw_rate * FastCos(ang) * -7.0f;
            spring_angle(&g_hero.motion.rot.f[0], lean, &g_hero.swim_lean_vel, 0, 0.007f, 0.17f,
                         g_frame_time * DEG(70));
            set_hero_neck_ease(0.009f, 0.22f);
            set_hero_head_base_ease(0.04f, 0.2f);
            set_hero_head_ease(0.02f, 0.2f);
            hero_joint_eases[HERO_JOINT_NECK].rot_target.f[1] = pitch_change * 47.0f;
            hero_joint_eases[HERO_JOINT_NECK].rot_target.f[2] = lean * 1.5f;
            hero_joint_eases[HERO_JOINT_NECK].rot_target.f[0] = lean * 1.4f;
            if (hero_joint_eases[HERO_JOINT_NECK].rot_target.f[1] > DEG(50)) {
                hero_joint_eases[HERO_JOINT_NECK].rot_target.f[1] = DEG(50);
            } else if (hero_joint_eases[HERO_JOINT_NECK].rot_target.f[1] < -DEG(50)) {
                hero_joint_eases[HERO_JOINT_NECK].rot_target.f[1] = -DEG(50);
            }
            {
                float ry;
                float lz;

                ry = pitch_change * 40.0f;
                lz = lean * 1.1f;
                hero_joint_eases[HERO_JOINT_FOOT_1].accel = 0.03f;
                hero_joint_eases[HERO_JOINT_FOOT_1].max_speed = 0.22f;
                hero_joint_eases[HERO_JOINT_FOOT_1].rot_target.f[1] = ry;
                hero_joint_eases[HERO_JOINT_FOOT_1].rot_target.f[2] = lz;
                hero_joint_eases[HERO_JOINT_FOOT_2].accel = 0.03f;
                hero_joint_eases[HERO_JOINT_FOOT_2].max_speed = 0.22f;
                hero_joint_eases[HERO_JOINT_FOOT_2].rot_target.f[1] = ry;
                hero_joint_eases[HERO_JOINT_FOOT_2].rot_target.f[2] = lz;
            }
        } break;
        /* Hurt in the water: the push dies out. */
        case HERO_STATE_SWIM_HURT: {
            int n;

            n = 10 - g_hero.state_timer / 3;
            if (n > 8) {
                n = 8;
            }
            emit_hero_randomized_motion_effects(n, BUBBLES_AT_BODY);
            g_hero.motion.velocity.f[2] = 0.0f;
            {
                float len;

                len = vector_length_xy(g_hero.motion.velocity.f);
                clamp_vec_length_xy(frame_scale * -0.07999998f * len + len, g_hero.motion.velocity.f,
                                    g_hero.motion.velocity.f);
            }
            clip_hero_velocity_against_probed_surfaces(0);
        } break;
        case HERO_STATE_WATER_SURFACE_HURT:
            emit_hero_periodic_surface_effect(15, 30);
            g_hero.motion.velocity.f[2] = 0.0f;
            {
                float len;

                len = vector_length_xy(g_hero.motion.velocity.f);
                clamp_vec_length_xy(frame_scale * -0.07999998f * len + len, g_hero.motion.velocity.f,
                                    g_hero.motion.velocity.f);
            }
            clip_hero_velocity_against_probed_surfaces(0);
            update_hero_water_height_and_bobbing();
            break;
        /* Dead in the water: sinks slowly and lets out bubbles. */
        case HERO_STATE_DROWN:
        case HERO_STATE_DYING_UNDERWATER: {
            float len;

            len = FastVecLength(g_hero.motion.momentum.f);
            ApproachValue(&len, 0.0f, g_frame_time_sq * 4.0f);
            vec_scale_to_length(g_hero.motion.momentum.f, g_hero.motion.momentum.f, len);
            qcopy(g_hero.motion.velocity.f, g_hero.motion.momentum.f);
            if (fast_dec_timer(&g_hero.puff_timer) == 2) {
                moby_point_position(g_hero.moby, 4, vec[0]);
                *(u128 *)vec[2] = 0;
                vec[2][0] = 0.4f;
                transform_vector_by_basis(vec[2], vec[2], &g_hero.moby->rot_row0);
                FastVecAdd(vec[0], vec[0], vec[2]);
                qcopy(vec[1], g_hero.motion.displacement.f);
                vec_scale_to_length(vec[2], vec[2], g_frame_time * 1.5f);
                FastVecAdd(vec[1], vec[1], vec[2]);
                vec[1][2] += g_frame_time * 2.0f;
                spawn_bubble_particle(vec[0], vec[1], 25200.0f, -1.0f);
                if (g_hero.state_timer < scale_ticks(40)) {
                    g_hero.puff_timer = random_int_between(scale_ticks(2), scale_ticks(5)) + g_hero.state_timer / 5;
                } else if (g_hero.state_timer > scale_ticks(70)) {
                    g_hero.puff_timer = random_int_between(scale_ticks(10), scale_ticks(20));
                }
            }
            if (g_hero.water_spring_vel > 0.0f) {
                g_hero.water_spring_vel = 0.0f;
            }
            ApproachValue(&g_hero.water_spring_vel, -(g_frame_time * 1.5f), g_frame_time_sq * 1.5f);
            g_hero.motion.velocity.f[2] = g_hero.water_spring_vel;
        } break;
        /* Swimming at the surface. */
        case HERO_STATE_WATER_SURFACE_MOVE:
        case HERO_STATE_WATER_SURFACE_ENTRY:
            if (g_hero.state.current == HERO_STATE_WATER_SURFACE_ENTRY) {
                emit_hero_periodic_surface_effect(15, 30);
            }
            if (g_hero.motion.flat_speed > g_frame_time * 1.5f) {
                emit_hero_periodic_surface_particles(4, 12);
            }
            if (g_hero.state.current == HERO_STATE_WATER_SURFACE_MOVE && g_hero.motion.flat_speed > g_frame_time) {
                emit_hero_swim_bow_wave(0, 1);
            }
            if (g_hero.splash_effect_timer != 0) {
                int n;

                g_hero.splash_effect_timer--;
                n = g_hero.splash_effect_timer >> 3;
                if (n > 6) {
                    n = 6;
                }
                emit_hero_randomized_motion_effects(n, BUBBLES_AT_BODY);
            }
            g_hero.anim_speed = 0.6f;
            stick_target(g_frame_time * 3.0f, 0);
            if (g_controller_state.no_direction == 0) {
                if (g_hero.target_speed < g_frame_time * 3.0f * 0.5f) {
                    g_hero.target_speed = g_frame_time * 3.0f * 0.5f;
                }
            }
            turn_to(0, g_frame_scale_sq * 0.007f, g_frame_scale_sq * 0.08f, g_frame_time * DEG(300));
            fast_dec_timer(&g_hero.surface_still_timer);
            if (g_hero.state.current == HERO_STATE_WATER_SURFACE_MOVE) {
                float v;

                if (g_controller_state.no_direction != 0 && g_hero.surface_still_timer != 0) {
                    g_hero.target_speed = g_frame_time * 3.0f;
                }
                if (absolute_float(g_hero.motion.yaw_error) > DEG(45)) {
                    g_hero.target_speed = 0.0f;
                }
                speed_step(g_frame_time_sq * 4.0f, g_frame_time_sq * 5.0f);
                v = g_hero.ground_speed * sample_hero_animation_curve(hero_swim_speed_by_frame, 30) *
                    5.5f;
                g_hero.motion.velocity.f[0] = FastCos(g_hero.motion.rot.f[2]) * v;
                g_hero.motion.velocity.f[1] = FastSin(g_hero.motion.rot.f[2]) * v;
                g_hero.motion.velocity.f[2] = 0.0f;
            } else {
                g_hero.ground_speed = 0.0f;
                clear_vector(g_hero.motion.velocity.f);
            }
            if (g_hero.state.current == HERO_STATE_WATER_SURFACE_MOVE && g_hero.anim_changing == 0 &&
                g_hero.anim_frame > 0.0f && g_hero.anim_frame < 10.0f) {
                emit_hero_randomized_motion_effects(4, BUBBLES_AT_HANDS);
            }
            reduce_and_apply_hero_planar_velocity_addend(g_frame_time_sq * 4.2f);
            clip_hero_velocity_against_probed_surfaces(0);
            update_hero_water_height_and_bobbing();
            break;
#endif
#if HERO_HAS_OLD_HOVERBOARD
        /* The other way to ride a hoverboard, up steep ramps and back. Nothing starts it. */
        case HERO_STATE_OLD_HOVERBOARD: {
            int steep;
            int tilted;
            float d;

            vec_scale_to_length(vec[0], g_hero.motion.displacement.f, 1.0f);
            steep = 0;
            d = FastVecDot(g_hero.gravity_dir.f, vec[0]);
            tilted = 0;
            if (d < -0.8f) {
                steep = 1;
            }
            if (d < -0.5f) {
                tilted = 1;
            }
            d = FastVecDot(g_hero.ground_normal.f, g_hero.board_forward.f);
            vec_scale_to_length(vec[1], g_hero.ground_normal.f, d);
            FastVecSub(g_hero.board_forward.f, g_hero.board_forward.f, vec[1]);
            vec_scale_to_length(g_hero.board_forward.f, g_hero.board_forward.f, 1.0f);
            if (g_hero.air_frames.s == 0) {
                if (g_hero.vert_ramp_launch != 0) {
                    g_hero.landing_turn_delay = scale_ticks(15);
                    qcopy(g_hero.landing_displacement.f, g_hero.motion.displacement.f);
                }
                g_hero.vert_ramp_launch = 0;
            }
            if (g_hero.air_frames.s == 0) {
                qcopy(g_hero.board_ground_pos.f, g_hero.motion.pos.f);
                g_hero.target_speed = g_hero.hoverboard_speed + g_hero.boost_speed;
                speed_step(g_frame_time_sq * 10.0f, g_frame_time_sq * 10.0f);
                compose_and_limit_hero_velocity();
            } else if (g_hero.vert_ramp_launch == 0) {
                set_planar_vel(99999.0f);
            } else {
                float lim;

                qcopy(g_hero.motion.velocity.f, g_hero.motion.displacement.f);
                FastVecSub(vec[1], g_hero.board_ground_pos.f, g_hero.motion.pos.f);
                gravity_flatten(vec[1], vec[1]);
                lim = g_frame_time * 0.4f;
                if (FastVecLength(vec[1]) > lim) {
                    vec_scale_to_length(vec[1], vec[1], lim);
                    FastVecAdd(g_hero.motion.pos.f, g_hero.motion.pos.f, vec[1]);
                }
            }
            if (g_hero.air_frames.s != 0 && g_hero.prev_air_frames == 0) {
                if (FastVecDot(g_hero.gravity_dir.f, g_hero.motion.displacement.f) < 0.0f) {
                    if (steep || (tilted && g_hero.steep_jump != 0)) {
                        float k;

                        g_hero.vert_ramp_launch = 1;
                        qcopy(g_hero.motion.velocity.f, g_hero.gravity_dir.f);
                        FastVecScale(g_hero.motion.velocity.f, g_hero.motion.velocity.f, -g_hero.hoverboard_speed);
                        k = g_frame_time * 1.5f;
                        if (g_hero.steep_jump != 0) {
                            k += g_frame_time * 3.0f;
                        }
                        vec_scale_to_length(vec[1], g_hero.gravity_dir.f, -k);
                        FastVecAdd(g_hero.motion.velocity.f, g_hero.motion.velocity.f, vec[1]);
                        qcopy(g_hero.motion.displacement.f, g_hero.motion.velocity.f);
                    }
                    g_hero.steep_jump = 0;
                    g_hero.board_vertical_speed = -FastVecDot(g_hero.gravity_dir.f, g_hero.motion.displacement.f);
                }
            }
            g_hero.prev_air_frames = g_hero.air_frames.s;
            if (g_hero.air_frames.s == 0) {
                set_hero_base_ease(0.008f, 0.1f);
                hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = g_hero.motion.yaw_rate * -12.0f;
                if (hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] > DEG(32)) {
                    hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = DEG(32);
                } else if (hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] < -DEG(32)) {
                    hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = -DEG(32);
                }
            }
            if (g_hero.air_frames.s != 0) {
                if (g_hero.vert_ramp_launch == 0) {
                    set_hero_base_ease(0.015f, 0.08f);
                    transform_vector(vec[1], g_hero.motion.displacement.f, g_hero.inv_rot_matrix);
                    hero_joint_eases[HERO_JOINT_BASE].rot_target.f[1] =
                        -fast_atan2(vector_length_xy(vec[1]), vec[1][2]);
                    if (hero_joint_eases[HERO_JOINT_BASE].rot_target.f[1] > DEG(35)) {
                        hero_joint_eases[HERO_JOINT_BASE].rot_target.f[1] = DEG(35);
                    }
                    if (hero_joint_eases[HERO_JOINT_BASE].rot_target.f[1] < -DEG(35)) {
                        hero_joint_eases[HERO_JOINT_BASE].rot_target.f[1] = -DEG(35);
                    }
                }
            }
            if (g_hero.air_frames.s == 0) {
                qcopy(g_hero.board_ground_normal.f, g_hero.ground_normal.f);
                if (g_hero.air_frames.s == 0) {
                    if (pad_pressed_within(PAD_CROSS, scale_ticks(9), 0)) {
                        if (steep || tilted) {
                            g_hero.steep_jump = 1;
                        } else {
                            float up;

                            up = -FastVecDot(g_hero.gravity_dir.f, g_hero.motion.displacement.f);
                            g_hero.board_vertical_speed = g_frame_time * 5.0f;
                            if (up > 0.0f) {
                                g_hero.board_vertical_speed = g_hero.board_vertical_speed + up;
                            }
                            gravity_flatten(g_hero.motion.velocity.f, g_hero.motion.velocity.f);
                            add_hero_up_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                                               g_hero.board_vertical_speed);
                            g_hero.air_frames.s = 1;
                        }
                    }
                }
            }
            smooth_hoverboard_stick(vec[1], g_hero.old_board_stick.f, g_frame_scale_sq * 0.1f);
            if (g_hero.vert_ramp_launch != 0) {
                apply_hero_rotation_offset(0.0f, 0.0f, vec[1][0] * (g_frame_time * DEG(360)));
            } else if (FastDecTimer(&g_hero.landing_turn_delay) == 0) {
                qcopy(g_hero.motion.move_dir.f, g_hero.landing_displacement.f);
                turn_to_v(g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.3f, g_frame_time * DEG(400), 0);
            } else if (g_hero.stick_magnitude > 0.2f) {
                float rate;

                rate = g_frame_time * DEG(80) * g_hero.stick_magnitude;
                g_hero.motion.move_yaw = fast_atan2(-vec[1][1], -vec[1][0]);
                stick_target(1.0f, 0);
                turn_to_v(g_frame_scale_sq * 0.004f, g_frame_scale_sq * 0.2f, rate, 0);
            } else {
                g_hero.motion.yaw_rate = 0.0f;
            }
            if (g_hero.air_frames.s == 0) {
                float max;
                float dot;
                float step;

                max = g_frame_time * 20.0f;
                dot = -FastVecDot(g_hero.motion.displacement.f, g_hero.gravity_dir.f);
                if (absolute_float(dot) > g_frame_time * 0.5f) {
                    if (dot < 0.0f) {
                        g_hero.hoverboard_speed += dot * 0.0005f;
                    }
                    if (g_hero.hoverboard_speed > g_frame_time * 27.0f) {
                        g_hero.hoverboard_speed = g_frame_time * 27.0f;
                    }
                    if (g_hero.hoverboard_speed < g_frame_time * 11.0f) {
                        g_hero.hoverboard_speed = g_frame_time * 11.0f;
                    }
                }
                step = max - g_hero.hoverboard_speed;
                if (step > g_frame_time_sq * 9.0f) {
                    step = g_frame_time_sq * 9.0f;
                }
                if (step < g_frame_time_sq * -0.7f) {
                    step = g_frame_time_sq * -0.7f;
                }
                g_hero.hoverboard_speed = g_hero.hoverboard_speed + step;
            } else if (g_hero.air_frames.s > scale_ticks(8) && g_hero.vert_ramp_launch != 0) {
                float gap;

                gap = g_hero.motion.full_speed - g_hero.hoverboard_speed;
                if (gap > 0.0f) {
                    g_hero.hoverboard_speed = g_hero.hoverboard_speed + gap;
                }
            }
            if (g_hero.air_frames.s != 0) {
                gravity_flatten(g_hero.motion.velocity.f, g_hero.motion.velocity.f);
                g_hero.board_vertical_speed = g_hero.board_vertical_speed - g_hero.board_gravity;
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                                        -g_hero.board_vertical_speed);
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 20.0f);
            }
        } break;
#endif
#if HERO_HAS_HOVERBOARD
        /* The hoverboard race: boost, steering, leaning, tricks in the air, and crates and Amoeboids hit on the
           way. */
        case HERO_STATE_HOVERBOARD:
        case HERO_STATE_HOVERBOARD_JUMP: {
            int trail;
            int keep;
            int n;
            float lean;

            if (g_hero.motion.pos.f[0] < 5.0f || g_hero.motion.pos.f[1] < 5.0f) {
                compute_hero_hoverboard_respawn_transform(vec[0], vec[1]);
                g_hero.board_air_yaw = vec[1][2];
                place_hero(vec[0], vec[1], HERO_STATE_HOVERBOARD, 1);
            }
            if (g_hero.hoverboard_airborne != 0) {
                if (g_hero.frames_off_ground.s == 0 && g_hero.board_jump_frames == 0) {
                    g_hero.hoverboard_airborne = 0;
                }
            } else if (g_hero.board_last_ground_z.f - g_hero.ground_z.f > 0.3f) {
                g_hero.hoverboard_airborne = 1;
            }
            trail = 0;
            g_hero.board_last_ground_z.f = g_hero.ground_z.f;
            if (g_hero.board_boost_active != 0 && g_hero.boost_speed != g_frame_time * 11.0f) {
                trail = 1;
            }
            if (trail) {
                if (g_hero.trail.active == 0) {
                    start_moby_trail((int)g_hero.moby, g_hero.trail.pos[0].f);
                    add_moby_trail_copy(g_hero.trail.pos[0].f, 40, 1);
                    add_moby_trail_copy(g_hero.trail.pos[0].f, 20, 2);
                    add_moby_trail_copy(g_hero.trail.pos[0].f, 10, 3);
                }
            }
            keep = 0;
            if (g_hero.board_boost_active == 0 || g_hero.boost_speed == g_frame_time * 11.0f) {
                keep = 1;
            }
            update_moby_trail(g_hero.trail.pos[0].f, keep);
            if (((Moby *)g_hero.hoverboard_moby) != 0) {
                if (g_hero.board_boost_active != 0) {
                    start_hero_voice_slot(7, (int)((Moby *)g_hero.hoverboard_moby), 2);
                } else {
                    if (g_hero.board_boost_voice != -1) {
                        VoicePoolRow *e = (VoicePoolRow *)(voice_pool + g_hero.board_boost_voice * 112);

                        if (e->owner == ((Moby *)g_hero.hoverboard_moby)) {
                            if (e->state != 0) {
                                Sound_StopSlot(g_hero.board_boost_voice);
                            }
                        }
                    }
                    g_hero.board_boost_voice = -1;
                }
                if (g_hero.hoverboard_airborne == 0) {
                    start_hero_voice_slot(6, (int)((Moby *)g_hero.hoverboard_moby), 0);
                } else {
                    if (g_hero.voice_slot6 != -1) {
                        VoicePoolRow *e = (VoicePoolRow *)(voice_pool + g_hero.voice_slot6 * 112);

                        if (e->owner == ((Moby *)g_hero.hoverboard_moby)) {
                            if (e->state != 0) {
                                Sound_StopSlot(g_hero.voice_slot6);
                            }
                        }
                    }
                    g_hero.voice_slot6 = -1;
                }
            }
            g_hero.trick_input =
                g_hero.board_jump_frames != 0 && (g_controller_state.held & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1)) != 0;
            if ((((g_controller_state.held & PAD_SQUARE) || g_hero.boost_min_frames != 0) &&
                 g_hero.boost_frames != 0) ||
                g_hero.boost_pad_timer != 0) {
                FastDecTimer(&g_hero.boost_min_frames);
                if (g_hero.board_boost_active == 0) {
                    g_hero.boost_min_frames = scale_ticks(20);
                }
                g_hero.board_boost_active = 1;
                Spring(&g_hero.board_fov, DEG(70), &g_hero.board_fov_rate, g_frame_scale_sq * 0.01f,
                       g_frame_scale_sq * 0.3f, g_frame_time * DEG(40));
                ApproachValue(&g_hero.boost_speed, g_frame_time * 11.0f, g_frame_time_sq * 20.0f);
                if (g_hero.boost_pad_timer != 0) {
                    fast_dec_timer(&g_hero.boost_pad_timer);
                } else {
                    fast_dec_timer(&g_hero.boost_frames);
                }
                if (((Moby *)g_hero.hoverboard_moby) != 0) {
                    ((Moby *)g_hero.hoverboard_moby)->command = HOVERBOARD_BOOSTS;
                }
            } else {
                g_hero.board_boost_active = 0;
                Spring(&g_hero.board_fov, DEG(70), &g_hero.board_fov_rate, g_frame_scale_sq * 0.007f,
                       g_frame_scale_sq * 0.3f, g_frame_time * DEG(30));
                ApproachValue(&g_hero.boost_speed, 0.0f, g_frame_time_sq * 10.0f);
            }
            if (g_hero.air_frames.s == 0) {
                if (g_hero.ground_distance < 1.0f) {
                    vec_scale_to_length(g_hero.ground_move_dir.f, g_hero.motion.displacement.f, 1.0f);
                    qcopy(g_hero.tilt_up_dir.f, g_hero.ground_normal.f);
                    vec_scale_to_length(g_hero.tilt_up_dir.f, g_hero.tilt_up_dir.f, 1.0f);
                }
                compute_hero_reference_tilt_rotation(g_hero.tilt_up_dir.f, vec[3], g_frame_time_sq * DEG(3000),
                                                     g_frame_time_sq * 0.0034906585f, 0.0f, 0);
            } else if (g_hero.trick_input == 0) {
                clear_vector(g_hero.tilt_up_dir.f);
                g_hero.tilt_up_dir.f[2] = 1.0f;
                compute_hero_reference_tilt_rotation(g_hero.tilt_up_dir.f, vec[3], g_frame_time_sq * DEG(2500),
                                                     g_frame_scale_sq * 0.2f, 0.0f, 0);
            }
            if (g_hero.wall_hit != 0) {
                ApproachValue(&g_hero.hoverboard_speed, 0.0f, g_frame_time_sq * 5.0f);
            } else {
                ApproachValue(&g_hero.hoverboard_speed, g_frame_time * 15.0f, g_frame_time_sq * 17.0f);
            }
            g_hero.target_speed = g_hero.hoverboard_speed + g_hero.boost_speed;
            speed_step(g_frame_time_sq * 36.0f, g_frame_time_sq * 36.0f);
            if (g_hero.air_frames.s != 0) {
                set_planar_vel(g_hero.board_air_yaw);
                if (g_hero.trick_input == 0 && absolute_float(g_hero.motion.rot.f[1]) < DEG(40) &&
                    absolute_float(g_hero.motion.rot.f[0]) < DEG(40)) {
                    spring_angle(&g_hero.motion.rot.f[2], g_hero.board_air_yaw, &g_hero.air_yaw_spring_vel, 0,
                                 g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.3f, g_frame_time * DEG(400));
                }
            } else {
                g_hero.board_air_yaw = g_hero.motion.rot.f[2];
                g_hero.air_yaw_spring_vel = 0.0f;
                set_planar_vel(99999.0f);
            }
            if (g_hero.frames_off_ground.s == 0 || g_hero.trick_input == 0) {
                smooth_hoverboard_stick(vec[0], g_hero.smoothed_steer_stick.f, g_frame_scale_sq * 0.17f);
                g_hero.motion.move_yaw = FastAddRots(gCameraLvl.rot.f[2], fast_atan2(-vec[0][1], vec[0][0]));
                if (g_hero.stick_magnitude > 0.2f) {
                    float accel;
                    float damping;
                    float rate;
                    float old;

                    accel = g_frame_scale_sq * 0.005f;
                    damping = g_frame_scale_sq * 0.3f;
                    rate = g_frame_time * DEG(170) * g_hero.stick_magnitude;
                    if (g_hero.frames_off_ground.s != 0) {
                        accel = g_frame_scale_sq * 0.0037f;
                        rate = g_frame_time * DEG(100) * g_hero.stick_magnitude;
                    }
                    old = g_hero.motion.yaw_rate;
                    turn_to_v(accel, damping, rate, 0);
                    if (g_hero.air_frames.s != 0) {
                        spring_angle(&g_hero.board_air_yaw, g_hero.motion.move_yaw, &old, 0, accel, damping, rate);
                    }
                }
            } else {
                g_hero.air_yaw_spring_vel = 0.0f;
                g_hero.motion.yaw_rate = 0.0f;
                clear_vector(g_hero.smoothed_steer_stick.f);
            }
            lean = g_hero.motion.yaw_rate;
            if (g_hero.stick_magnitude < 0.2f) {
                lean = 0.0f;
            }
            set_hero_head_ease(0.02f, 0.2f);
            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = lean * 37.0f;
            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] = lean * -22.0f;
            if (lean > 0.0f) {
                hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[0] = lean * -22.0f;
            }
            set_hero_base_ease(0.008f, 0.1f);
            hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] += lean * -11.0f;
            if (hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] > DEG(38)) {
                hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = DEG(38);
            } else if (hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] < -DEG(38)) {
                hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = -DEG(38);
            }
            set_hero_neck_ease(0.012f, 0.22f);
            hero_joint_eases[HERO_JOINT_NECK].rot_target.f[1] = lean * 25.0f;
            hero_joint_eases[HERO_JOINT_NECK].rot_target.f[0] = lean * -10.0f;
            if (g_hero.air_frames.s != 0 && g_hero.trick_input != 0) {
                float x;
                float y;

                g_hero.motion.yaw_rate = 0.0f;
                qcopy(vec[0], hoverboard_trick_pivots[g_hero.air_pose_index]);
                smooth_hoverboard_stick(vec[1], g_hero.smoothed_spin_stick.f, g_frame_scale_sq * 0.2f);
                x = -vec[1][0] * (g_frame_time * 12.217304f);
                y = -vec[1][1] * (g_frame_time * 12.217304f);
                g_hero.trick_rot[0] += x;
                g_hero.trick_rot[1] += y;
                rotate_hero_about_local_pivot(vec[0], x, y, 0.0f);
            }
            update_hero_hoverboard_race_progress();
            if (g_hero.wall_hit != 0) {
                g_hero.motion.velocity.f[2] = g_hero.motion.resolved_velocity_z.f[2] - g_hero.board_gravity;
            } else {
                g_hero.motion.velocity.f[2] = g_hero.motion.displacement.f[2] - g_hero.board_gravity;
            }
            if (g_hero.air_frames.s == 0) {
                if (g_hero.motion.displacement.f[2] < 0.0f) {
                    if (g_hero.motion.velocity.f[2] < g_hero.motion.displacement.f[2]) {
                        g_hero.motion.velocity.f[2] = g_hero.motion.displacement.f[2];
                    }
                } else {
                    if (g_hero.motion.velocity.f[2] < -g_hero.board_gravity * 1.5f) {
                        g_hero.motion.velocity.f[2] = -g_hero.board_gravity * 1.5f;
                    }
                }
            }
            if (g_hero.board_jump_frames == 0 && g_hero.air_frames.s < scale_ticks(5) &&
                g_hero.ground_distance < 0.5f) {
                g_hero.motion.velocity.f[2] -= g_frame_time_sq * 20.0f;
            }
            if (g_hero.motion.pos.f[2] < g_hero.ground_z.f) {
                g_hero.motion.pos.f[2] = g_hero.ground_z.f;
            }
            FastVecScale(vec[0], g_hero.motion.displacement.f, 3.0f);
            FastVecAdd(vec[0], vec[0], g_hero.motion.body_center.f);
            n = coll_sphere_mobys(vec[0], 0.7f, 0, g_hero.moby, 0);
            if (n != 0) {
                int i;

                FastVecScale(vec[1], g_hero.motion.displacement.f, 7.0f);
                for (i = 0; i < n; i++) {
                    if (is_crate_moby((int)coll_sphere_moby_hits[i]) ||
                        coll_sphere_moby_hits[i]->oclass == MOBY_CLASS_AMOEBOID) {
                        PostHitMessage(coll_sphere_moby_hits[i], (int)g_hero.moby, HIT_FROM_MOBY, g_hero.motion.pos.f,
                                       vec[1],
                                       1.0f);
                    }
                }
            }
        } break;
        /* Off the board: a fall, a splash, or a wall. */
        case HERO_STATE_HOVERBOARD_CRASH: {
            float len;
            float g;
            int frames;
            int target_frame;

            if (((Moby *)g_hero.hoverboard_moby) != 0) {
                ((Moby *)g_hero.hoverboard_moby)->command = HOVERBOARD_CRASHED;
            }
            len = vector_length_xy(g_hero.motion.velocity.f);
            ApproachValue(&len, 0.0f, g_frame_time_sq * 15.0f);
            vec_set_length_xy(g_hero.motion.velocity.f, g_hero.motion.velocity.f, len);
            g = g_frame_time_sq * 27.0f;
            add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f, g);
            frames = truncate_float_to_s32(predict_hero_trajectory_intercept_time(60.0f, g, -1.0f));
            target_frame = 16;
            if (frames != 0 && (float)target_frame - g_hero.anim_frame > 1.0f) {
                adjust_hero_animation_speed_for_target_frame(target_frame, frames, 0.5f, -1.0f);
                if (g_hero.anim_speed > 1.2f) {
                    g_hero.anim_speed = 1.2f;
                }
                if (g_hero.anim_speed < 0.33f) {
                    g_hero.anim_speed = 0.33f;
                }
                if (g_hero.ground_distance < 0.5f) {
                    if (g_hero.anim_speed < 1.0f) {
                        g_hero.anim_speed = 1.0f;
                    }
                }
            } else {
                g_hero.anim_speed = 1.0f;
            }
            /* KEPT: DEG(350) is one bit more than 6.108652f. */
            step_angle_goal_first(&g_hero.motion.rot.f[1], 0.0f, 0, g_frame_time * 6.108652f);
            step_angle_goal_first(&g_hero.motion.rot.f[0], 0.0f, 0, g_frame_time * 6.108652f);
        } break;
        case HERO_STATE_HOVERBOARD_SPLASH:
            if (((Moby *)g_hero.hoverboard_moby) != 0) {
                ((Moby *)g_hero.hoverboard_moby)->command = HOVERBOARD_CRASHED;
            }
            clear_vector(g_hero.motion.velocity.f);
            reduce_and_apply_hero_planar_velocity_addend(g_frame_time_sq * 4.5f);
            update_hero_water_height_and_bobbing();
            step_angle_goal_first(&g_hero.motion.rot.f[1], 0.0f, 0, g_frame_time * 6.108652f);
            step_angle_goal_first(&g_hero.motion.rot.f[0], 0.0f, 0, g_frame_time * 6.108652f);
            break;
        case HERO_STATE_HOVERBOARD_WALL_HIT:
            clear_vector(g_hero.motion.velocity.f);
            step_angle_goal_first(&g_hero.motion.rot.f[1], 0.0f, 0, g_frame_time * 6.108652f);
            step_angle_goal_first(&g_hero.motion.rot.f[0], 0.0f, 0, g_frame_time * 6.108652f);
            step_angle_goal_first(&g_hero.motion.rot.f[2], g_hero.wall_hit_yaw, 0, g_frame_time * DEG(500));
            break;
#endif
#if HERO_HAS_HYDRODISPLACER
        /* Pulled into place at a Hydrodisplacer faucet. */
        case HERO_STATE_HYDRODISPLACER_START:
        case HERO_STATE_HYDRODISPLACER_USE:
        case HERO_STATE_HYDRODISPLACER_END:
            if (g_hero.ground_moby != 0 && g_hero.ground_moby->oclass == MOBY_CLASS_HYDRODISPLACER_FAUCET) {
                float d;
                float lim;

                clear_vector(vec[0]);
                FastVecAdd(vec[0], vec[0], &g_hero.ground_moby->pos);
                FastVecSub(g_hero.motion.velocity.f, vec[0], g_hero.motion.pos.f);
                ClampVectorLength(g_hero.motion.velocity.f, g_frame_time * 2.0f);
                d = FastSubRots(g_hero.ground_moby->rot.z, g_hero.motion.rot.f[2]);
                lim = g_frame_time * DEG(540);
                if (d > lim) {
                    d = lim;
                } else {
                    lim = -lim;
                    if (d < lim) {
                        d = lim;
                    }
                }
                g_hero.motion.rot.f[2] = FastAddRots(g_hero.motion.rot.f[2], d);
            }
            break;
#endif
        /* Stands still until the item's button is let go. */
        case HERO_STATE_WAIT_FOR_ITEM_RELEASE_THEN_IDLE: {
            int anim;
            int frames;

            anim = -1;
            frames = 0;
            if (g_hero.on_ice_ground != 0) {
                build_scaled_hero_move_impulse(0.7f, g_frame_time * 0.0f);
            } else {
                build_scaled_hero_move_impulse(0.5f, g_frame_time * 2.0f);
            }
            stop_hero_motion_without_forward_support(3.7f, 0.0f);
            stick_target(1.0f, 0);
            speed_step(g_frame_time_sq * 12.6f, g_frame_time_sq * 12.6f);
            clear_vector(g_hero.motion.velocity.f);
            reduce_and_apply_hero_planar_velocity_addend(g_frame_time_sq * 12.6f);
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.displacement.f,
                                        g_frame_time_sq * 25.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
            if (anim != -1 && g_hero.moby->seq != HERO_ANIM_ITEM_RELEASE) {
                set_hero_animation(anim, 0, frames);
            } else if ((g_hero.moby->anim_flags & MOBY_ANIM_LOOPED) && g_hero.moby->seq == HERO_ANIM_ITEM_RELEASE) {
                set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(5));
            }
        } break;
#if HERO_HAS_SWINGSHOT
        /* The Swingshot: turns to the target. */
        case HERO_STATE_GRAPPLE_SHOOT:
        case HERO_STATE_ITEM_BUTTON_HOLD_ANIMATION_WAIT:
            stop_hero_motion_without_forward_support(3.7f, 0.0f);
            g_hero.target_speed = 0.0f;
            speed_step(g_frame_time_sq * 12.6f, g_frame_time_sq * 12.6f);
            clear_vector(g_hero.motion.velocity.f);
            reduce_and_apply_hero_planar_velocity_addend(g_frame_time_sq * 12.6f);
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity.f,
                                        g_frame_time_sq * 24.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
            if (g_hero.grapple_target != 0) {
                g_hero.motion.move_yaw =
                    fast_atan2(g_hero.grapple_target->pos.x - moby->pos.x, g_hero.grapple_target->pos.y - moby->pos.y);
                turn_to(0, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.15f, g_frame_time * DEG(360));
            }
            break;
        /* The Swingshot pulls the hero to the target. */
        case HERO_STATE_GRAPPLE_PULL: {
            float t0;
            float t1;

            qcopy(vec[0], &g_hero.grapple_target->pos);
            g_hero.grapple_distance = fast_vec_dist(g_hero.motion.pos.f, vec[0]);
            g_hero.target_arrival_frames = scale_ticks(60);
            if (g_hero.grapple_pull_speed > 0.0f) {
                g_hero.target_arrival_frames = g_hero.grapple_distance / g_hero.motion.full_speed;
            }
            if (g_hero.state.step == STEP_PULL_SPEEDS_UP) {
                ApproachValue(&g_hero.grapple_pull_speed, g_frame_time * 27.0f, g_frame_time_sq * 80.0f);
                g_hero.motion.move_yaw =
                    fast_atan2(g_hero.grapple_target->pos.x - moby->pos.x, g_hero.grapple_target->pos.y - moby->pos.y);
                turn_to(0, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.15f, g_frame_time * DEG(420));
            } else if (g_hero.state.step == STEP_PULL_BRAKES) {
                ApproachValue(&g_hero.grapple_pull_speed, 0.0f, g_frame_time_sq * 42.0f);
            }
            if (solve_quadratic_equation(&t0, &t1, -(g_frame_time_sq * 42.0f) * 0.5f, g_hero.grapple_pull_speed,
                                         -(g_hero.grapple_distance - 1.9f)) > 0 &&
                t0 > 0.0f) {
                g_hero.target_arrival_frames = t0;
                g_hero.state.step = STEP_PULL_BRAKES;
            }
            if (g_hero.target_arrival_frames < scale_ticks(20)) {
                g_hero.grapple_pull_ending = 1;
            }
            if (g_hero.grapple_pull_ending != 0) {
                step_angle_toward_target(&g_hero.motion.rot.f[1], 0, 0.0f, g_frame_time * DEG(220));
            } else {
                float pitch;

                pitch = FastAddRots(
                    -fast_atan2(vec_distance_xy(g_hero.motion.pos.f, vec[0]), vec[0][2] - g_hero.motion.pos.f[2]),
                    DEG(90));
                step_angle_toward_target(&g_hero.motion.rot.f[1], 0, pitch, g_frame_time * DEG(370));
            }
            vec[2][0] = FastCos(FastAddRots(g_hero.motion.rot.f[2], -DEG(90))) * -0.57f;
            vec[2][1] = FastSin(FastAddRots(g_hero.motion.rot.f[2], -DEG(90))) * -0.57f;
            vec[2][2] = 0.0f;
            FastVecAdd(vec[2], vec[2], g_hero.motion.pos.f);
            FastVecSub(vec[1], &g_hero.grapple_target->pos, vec[2]);
            vec_scale_to_length(g_hero.motion.velocity.f, vec[1], g_hero.grapple_pull_speed);
            if (g_hero.target_arrival_frames < scale_ticks(30)) {
                float d;

                d = scale_ticks(30) - g_hero.target_arrival_frames;
                g_hero.motion.velocity.f[2] -= g_frame_time_sq * 29.0f * d;
            }
        } break;
        /* Hangs on the Swingshot, always as far from the target as the line is long. */
        case HERO_STATE_GRAPPLE_HANG: {
            ApproachValue(&g_hero.tether_radius, g_hero.grapple_target_radius, g_frame_time * 10.0f);
            qcopy(g_hero.motion.velocity.f, g_hero.motion.displacement.f);
            FastVecScale(g_hero.motion.velocity.f, g_hero.motion.velocity.f, 0.9f);
            g_hero.motion.velocity.f[2] -= g_frame_time_sq * 15.0f;
            qcopy(vec[0], &g_hero.grapple_target->pos);
            g_hero.grapple_distance = fast_vec_dist(g_hero.motion.pos.f, vec[0]);
            FastVecAdd(vec[1], g_hero.motion.pos.f, g_hero.motion.velocity.f);
            FastVecSub(vec[3], vec[1], vec[0]);
            vec_scale_to_length(vec[3], vec[3], g_hero.tether_radius);
            FastVecAdd(vec[2], vec[0], vec[3]);
            FastVecSub(g_hero.motion.velocity.f, vec[2], g_hero.motion.pos.f);
        } break;
        /* Swings from the target: the stick pushes, and the line springs back to its own length. */
        case HERO_STATE_GRAPPLE_SWING: {
            float oldz;
            int below;

            if ((g_hero.anim_flags & MOBY_ANIM_LOOPED) && moby->next_seq == HERO_ANIM_SWING) {
                set_hero_animation(HERO_ANIM_SWING_ON, 10, scale_ticks(12));
                g_hero.anim_speed = 0.3f;
            }
            oldz = g_hero.motion.velocity.f[2];
            if (g_hero.swing_target_moby != 0 && g_hero.swing_target_moby->pvars != 0 &&
                ((SwingTargetVars *)g_hero.swing_target_moby->pvars)->fixed_direction != 0) {
                float goal;

                goal = g_hero.swing_target_moby->rot.z;
                /* BUG: the angle is in radians, so it is never over 90 and this never runs. */
                if (FastDiffRots(goal, g_hero.motion.rot.f[2]) > 90.0f) {
                    goal = FastAddRots(goal, DEG(180));
                }
                spring_angle(&g_hero.swing_yaw, goal, &g_hero.swing_yaw_vel, 0, g_frame_scale_sq * 0.02f,
                             g_frame_scale_sq * 0.3f, 0.0f);
            }
            g_hero.motion.move_yaw = g_hero.swing_yaw;
            turn_to(0, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.3f, g_frame_time * DEG(270));
            FastVecSub(vec[0], &g_hero.swing_target_moby->pos, g_hero.motion.pos.f);
            vec_scale_to_length(vec[0], vec[0], 1.0f);
            if (vec[0][2] < 0.23f) {
                vec[0][2] = 0.23f;
            }
            clear_vector(vec[SWING_ROT]);
            vec[SWING_ROT][2] = g_hero.motion.rot.f[2];
            below = 1;
            euler_to_matrix(vec[SWING_BASIS], vec[SWING_ROT]);
            matrix_from_basis_rows(vec[SWING_INV_BASIS], vec[SWING_BASIS]);
            transform_vector(vec[0], vec[0], vec[SWING_INV_BASIS]);
            vec[1][0] = -fast_atan2(square_root(vec[0][0] * vec[0][0] + vec[0][2] * vec[0][2]), vec[0][1]);
            vec[1][1] = fast_atan2(vec[0][2], vec[0][0]);
            spring_angle(&g_hero.motion.rot.f[1], vec[1][1], &g_hero.motion.rot_spring_vel.f[1], 0,
                         g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(550));
            spring_angle(&g_hero.motion.rot.f[0], vec[1][0], &g_hero.motion.rot_spring_vel.f[0], 0,
                         g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(550));
            if (!(g_hero.motion.pos.f[2] < g_hero.swing_target_moby->pos.z)) {
                below = 0;
            }
            if (g_hero.swing_hooked != 0) {
                if (below && g_hero.state_timer > scale_ticks(40) && g_hero.stick_magnitude > 0.25f) {
                    float s;

                    stick_target(1.0f, 0);
                    s = g_frame_time * 0.21f * g_hero.stick_magnitude;
                    if (s > g_frame_time * 5.0f) {
                        s = g_frame_time * 5.0f;
                    }
                    vec[SWING_PUSH][0] = FastCos(g_hero.motion.move_yaw) * s;
                    vec[SWING_PUSH][1] = FastSin(g_hero.motion.move_yaw) * s;
                    vec[SWING_PUSH][2] = 0.0f;
                    FastVecAdd(g_hero.motion.velocity.f, g_hero.motion.velocity.f, vec[SWING_PUSH]);
                }
            }
            if (g_hero.swing_hooked != 0) {
                float k;

                if (vec_distance_xy(g_hero.motion.pos.f, &g_hero.swing_target_moby->pos) <
                        g_hero.swing_rest_length * 1.57f ||
                    g_hero.ground_distance > 1.5f) {
                    add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.displacement.f,
                                            g_frame_time_sq * 40.0f);
                    if (g_hero.swing_entry_push != 0 && gravity_z(g_hero.motion.velocity.f) > 0.0f) {
                        FastVecSub(vec[SWING_PUSH], g_hero.motion.pos.f, &g_hero.swing_target_moby->pos);
                        add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                                                g_frame_time_sq * 57.0f);
                    }
                }
                k = FastVecLength(g_hero.motion.velocity.f) * (g_frame_time * 0.015f);
                FastVecScale(vec[SWING_PUSH], g_hero.motion.velocity.f, -1.0f);
                vec_scale_to_length(vec[SWING_PUSH], vec[SWING_PUSH], k);
                FastVecAdd(g_hero.motion.velocity.f, g_hero.motion.velocity.f, vec[SWING_PUSH]);
            }
            if (g_hero.swing_target_moby != 0) {
                SwingTargetVars *p;

                p = (SwingTargetVars *)g_hero.swing_target_moby->pvars;
                if (p != 0) {
                    float len;
                    float cur;
                    float lim;

                    cur = FastVecLength(g_hero.motion.velocity.f);
                    lim = p->max_speed;
                    len = cur;
                    if (lim < cur) {
                        ApproachValue(&len, lim, g_frame_time_sq * 15.0f);
                        vec_scale_to_length(g_hero.motion.velocity.f, g_hero.motion.velocity.f, len);
                    }
                }
            }
            {
                float a;

                a = FastAddRots(g_hero.motion.rot.f[2], -DEG(90));
                vec[13][0] = FastCos(a) * 0.15f;
                vec[13][1] = FastSin(a) * 0.15f;
                vec[13][2] = 0.0f;
                FastVecAdd(vec[13], vec[13], g_hero.motion.pos.f);
                FastVecAdd(vec[SWING_PUSH], vec[13], g_hero.motion.velocity.f);
                FastVecSub(vec[12], vec[SWING_PUSH], &g_hero.swing_target_moby->pos);
                vec_scale_to_length(vec[12], vec[12], g_hero.swing_length);
                FastVecAdd(vec[SWING_PUSH], &g_hero.swing_target_moby->pos, vec[12]);
                FastVecSub(g_hero.motion.velocity.f, vec[SWING_PUSH], vec[13]);
            }
            {
                float d;

                d = g_hero.swing_length;
                Spring(&g_hero.swing_length, g_hero.swing_rest_length, &g_hero.swing_length_vel,
                       g_hero.swing_rope_spring_k, g_hero.swing_rope_damping, g_hero.swing_rope_max_speed);
                d = g_hero.swing_length - d;
                if (g_hero.swing_length < FastVecLength(vec[12])) {
                    vec_scale_to_length(vec[12], vec[12], d);
                    FastVecAdd(g_hero.motion.pos.f, g_hero.motion.pos.f, vec[12]);
                }
            }
            if (g_hero.swing_entry_push != 0 && below) {
                float lim;
                float len;

                lim = g_frame_time * 14.0f;
                len = vector_length_xy(g_hero.motion.velocity.f);
                if (len < lim) {
                    Spring(&len, lim, &g_hero.swing_push_speed, g_frame_scale_sq * 0.047f, g_frame_scale_sq * 0.3f,
                           0.0f);
                    vec[SWING_PUSH][0] = FastCos(g_hero.swing_yaw) * g_hero.swing_push_speed;
                    vec[SWING_PUSH][1] = FastSin(g_hero.swing_yaw) * g_hero.swing_push_speed;
                    vec[SWING_PUSH][2] = 0.0f;
                    FastVecAdd(g_hero.motion.velocity.f, g_hero.motion.velocity.f, vec[SWING_PUSH]);
                }
            }
            if (g_hero.swing_hooked != 0 && g_hero.air_frames.s != 0 &&
                ((oldz < 0.0f && g_hero.motion.velocity.f[2] > 0.0f) || g_hero.swing_anim_dir != 0)) {
                float frames;
                int up;

                g_hero.swing_entry_push = 0;
                frames = square_root(g_hero.swing_rest_length / g_hero.swing_gravity) * DEG(180);
                if (g_hero.swing_anim_dir != 0) {
                    up = g_hero.swing_anim_dir == 1;
                } else {
                    *(u128 *)vec[SWING_PUSH] = *(u128 *)g_hero.motion.displacement.f;
                    up = forward_component(vec[SWING_PUSH]) > 0.0f;
                }
                if (up) {
                    if (moby->next_seq != HERO_ANIM_SWING_ON) {
                        set_hero_animation(HERO_ANIM_SWING_ON, 6, scale_ticks(17));
                        g_hero.swing_anim_dir = 1;
                    } else if (g_hero.moby->seq == g_hero.moby->next_seq) {
                        adjust_hero_animation_speed_for_target_frame(42.0f, frames, 0.5f, -1.0f);
                        g_hero.swing_anim_dir = 0;
                    }
                } else {
                    if (moby->next_seq != HERO_ANIM_SWING_ON) {
                        set_hero_animation(HERO_ANIM_SWING_ON, 21, scale_ticks(9));
                        g_hero.swing_anim_dir = 2;
                    } else if (g_hero.moby->seq == g_hero.moby->next_seq) {
                        adjust_hero_animation_speed_for_target_frame(12.0f, frames, 0.5f, -1.0f);
                        g_hero.swing_anim_dir = 0;
                    }
                }
            }
        } break;
#endif
        /* Speeds up, rises on, and drops, hits what is below, and shakes the camera on landing. */
        case HERO_STATE_THRUSTER_SLAM: {
            int t0;
            int t1;
            float goal;
            float step;

            g_hero.target_speed = 0.0f;
            speed_step(g_frame_time_sq * 30.0f, g_frame_time_sq * 30.0f);
            set_gravity_relative_vector_length_xy(g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                                                  g_hero.ground_speed);
            t0 = scale_ticks(12);
            goal = g_frame_time * 5.7f;
            step = g_frame_time_sq * 70.0f;
            t1 = scale_ticks(33);
            if (g_hero.state_timer < t0) {
                float z;

                z = gravity_z(g_hero.motion.velocity.f);
                ApproachValue(&z, goal, step);
                gravity_set_z(g_hero.motion.velocity.f, g_hero.motion.velocity.f, z);
            } else if (g_hero.state_timer > t1) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_hero.slam_gravity);
                if (gravity_z(g_hero.motion.velocity.f) < 0.0f) {
                    g_hero.slam_past_apex = 1.0f;
                }
            }
            if (g_hero.slam_past_apex != 0.0f) {
                if (g_hero.air_frames.s != 0) {
                    qcopy(vec[0], g_hero.motion.pos.f);
                    vec[0][2] -= 0.5f;
                    vec[RISE_HIT_DIR][0] = FastCos(g_hero.motion.rot.f[2]);
                    vec[RISE_HIT_DIR][1] = FastSin(g_hero.motion.rot.f[2]);
                    vec[RISE_HIT_DIR][2] = 0.0f;
                    make_hit_descriptor(vec[RISE_HIT], g_hero.moby, HIT_FROM_MOBY | HIT_BREAKS_METAL, 1.0f,
                                        vec[RISE_HIT_DIR]);
                    coll_sphere_mobys(vec[0], 0.8f, COLL_BOTH_SIDES, g_hero.moby, vec[RISE_HIT]);
                }
            }
            if (g_hero.slam_past_apex != 0.0f) {
                if (g_hero.air_frames.s == 0) {
                    if (g_hero.slam_land_frames == 0) {
                        gCameraLvl.shake[0].amplitude = 0.2f;
                        gCameraLvl.shake[0].frames = scale_ticks(40);
                    }
                    g_hero.slam_land_frames++;
                }
            }
        } break;
        /* Wrench attacks: a slam, a throw of the wrench from a crouch, and the combo of three. */
        case HERO_STATE_WRENCH_SLAM: {
            int t0;
            int t1;
            float v;
            float acc;

            if (g_hero.anim_changing != 0 || g_hero.anim_frame < attack_records[g_hero.attack_record].end_frame) {
                g_hero.items[0].timer = 2;
            }
            g_hero.target_speed = 0.0f;
#if HERO_HAS_ICE
            if (g_hero.on_ice_ground != 0) {
                if (g_hero.melee_target != 0) {
                    float d;

                    d = vec_distance_xy(g_hero.motion.pos.f, &g_hero.melee_target->pos);
                    if (d > 2.0f && d < 5.0f) {
                        g_hero.target_speed = g_frame_time * 4.5f;
                    }
                    speed_step(g_frame_time_sq * 4.0f, g_frame_time_sq * 4.0f);
                    g_hero.motion.velocity.f[0] = FastCos(g_hero.motion.rot.f[2]) * g_hero.ground_speed;
                    g_hero.motion.velocity.f[1] = FastSin(g_hero.motion.rot.f[2]) * g_hero.ground_speed;
                } else {
                    speed_step(g_frame_time_sq * 2.0f, g_frame_time_sq * 2.0f);
                    set_gravity_relative_vector_length_xy(g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                                                          g_hero.ground_speed);
                }
            } else
#endif
            {
                if (g_hero.melee_target != 0) {
                    float d;

                    d = vec_distance_xy(g_hero.motion.pos.f, &g_hero.melee_target->pos);
                    if (d > 2.0f && d < 5.0f) {
                        g_hero.target_speed = g_frame_time * 4.5f;
                    }
                    speed_step(g_frame_time_sq * 25.0f, g_frame_time_sq * 25.0f);
                    g_hero.motion.velocity.f[0] = FastCos(g_hero.motion.rot.f[2]) * g_hero.ground_speed;
                    g_hero.motion.velocity.f[1] = FastSin(g_hero.motion.rot.f[2]) * g_hero.ground_speed;
                } else {
                    speed_step(g_frame_time_sq * 15.0f, g_frame_time_sq * 15.0f);
                    set_gravity_relative_vector_length_xy(g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                                                          g_hero.ground_speed);
                }
            }
            if (g_hero.heading_locked != 0 || g_hero.melee_target != 0) {
                g_hero.motion.move_yaw = g_hero.attack_target_yaw;
                turn_to(0, g_frame_scale_sq * 0.05f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(860));
            } else if (g_hero.anim_frame < 25.0f) {
                update_hero_target_heading(8.0f, DEG(60), DEG(60));
            }
            t0 = scale_ticks(9);
            v = g_frame_time * 7.7f;
            if (g_hero.ground_distance > 2.25f) {
                v *= 0.5f;
            } else if (g_hero.ground_distance > 1.8f) {
                v *= 0.7f;
            }
            acc = g_frame_time_sq * 150.0f;
            t1 = scale_ticks(14);
            if (g_hero.anim_changing == 0 && g_hero.anim_frame > 23.5f && g_hero.motion.displacement.f[2] < 0.0f &&
                g_hero.air_frames.s != 0) {
                qcopy(vec[0], g_hero.motion.pos.f);
                offset_hero_position_against_gravity(vec[0], vec[0], -0.5f);
                vec[4][0] = FastCos(g_hero.motion.rot.f[2]) * 2.0f;
                vec[4][1] = FastSin(g_hero.motion.rot.f[2]) * 2.0f;
                vec[4][2] = 0.0f;
                make_hit_descriptor(vec[1], g_hero.moby, HIT_FROM_MOBY, 2.0f, vec[4]);
                ((HitInfo *)vec[1])->push.f[3] = HIT_PUSH_MARK;
                ((HitInfo *)vec[1])->strength = 1;
                ((HitInfo *)vec[1])->source_class = MOBY_CLASS_WRENCH;
                ((HitInfo *)vec[1])->kind = HIT_KIND_WRENCH;
                coll_sphere_mobys(vec[0], 0.4f, COLL_BOTH_SIDES, g_hero.moby, vec[1]);
            }
            test_hero_animation_frame_window(27.0f);
            if (g_hero.state_timer < t0) {
                float z;

                z = gravity_z(g_hero.motion.velocity.f);
                ApproachValue(&z, v, acc);
                gravity_set_z(g_hero.motion.velocity.f, g_hero.motion.velocity.f, z);
            } else if (g_hero.state_timer > t1) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 130.0f);
                if (gravity_z(g_hero.motion.velocity.f) < 0.0f) {
                    g_hero.slam_descending = 1.0f;
                }
                if (gravity_z(g_hero.motion.velocity.f) < g_frame_time * -37.0f) {
                    gravity_set_z(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time * -37.0f);
                }
            }
        } break;
        case HERO_STATE_WRENCH_THROW: {
            int skip;

            g_hero.target_speed = 0.0f;
            if (g_hero.anim_changing != 0 || g_hero.anim_frame < attack_records[g_hero.attack_record].end_frame) {
                g_hero.items[0].timer = 2;
            }
            skip = 0;
            if (g_hero.state.prev == HERO_STATE_LOOK && scale_ticks(20) < g_hero.state.prev_timer) {
                skip = 1;
            }
            if (!skip) {
                if (g_hero.heading_locked != 0 || g_hero.melee_target != 0) {
                    int near;

                    near = 1;
                    if (g_hero.magnet_mode == 0) {
                        float d;
                        float e;

                        d = FastSubRots(g_hero.attack_target_yaw, g_hero.motion.rot.f[2]);
                        e = compute_directed_angle_delta(1, g_hero.attack_target_yaw, g_hero.motion.rot.f[2]);
                        if (e > DEG(250)) {
                            near = 0;
                        }
                        if (d > 0.0f) {
                            g_hero.anim_speed = 1.0f / (e + 1.0f);
                        }
                    } else {
                        near = 0;
                    }
                    g_hero.motion.move_yaw = g_hero.attack_target_yaw;
                    if (near) {
                        turn_to(1, g_frame_scale_sq * 0.05f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(860));
                    } else {
                        turn_to(0, g_frame_scale_sq * 0.05f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(860));
                    }
                } else {
                    int ok;

                    ok = 1;
                    if (g_hero.anim_changing == 0 && g_hero.anim_frame > 6.0f) {
                        ok = 0;
                    }
                    if (ok) {
                        if (g_hero.gravity_mode == HERO_GRAVITY_WORLD_DOWN) {
                            update_hero_target_heading(14.0f, DEG(30), DEG(45));
                        }
                    }
                }
            }
            if (g_hero.anim_changing == 0 && test_hero_animation_frame_window(33.0f)) {
#if HERO_HAS_ICE
                if (g_hero.on_ice_ground != 0 && g_hero.motion.full_speed < g_frame_time * 2.0f) {
                    g_hero.motion.velocity.f[0] += FastCos(g_hero.motion.rot.f[2]) * (g_frame_time * 1.3f);
                    g_hero.motion.velocity.f[1] += FastSin(g_hero.motion.rot.f[2]) * (g_frame_time * 1.3f);
                    qcopy(g_hero.motion.resolved_velocity_xy.f, g_hero.motion.velocity.f);
                }
#endif
                launch_hero_wrench();
            }
#if HERO_HAS_ICE
            if (g_hero.on_ice_ground != 0) {
                if (test_hero_animation_frame_window(84.0f)) {
                    float a;
                    float s;

                    a = FastAddRots(g_hero.motion.rot.f[2], DEG(180));
                    s = g_frame_time * 2.5f;
                    if (pad_held & (PAD_R2 | PAD_R1)) {
                        s = g_frame_time * 3.0f;
                    }
                    g_hero.motion.velocity.f[0] += FastCos(a) * s;
                    g_hero.motion.velocity.f[1] += FastSin(a) * s;
                    qcopy(g_hero.motion.resolved_velocity_xy.f, g_hero.motion.velocity.f);
                }
                update_hero_planar_movement_velocity();
            } else
#endif
            {
                speed_step(g_frame_time_sq * 37.0f, g_frame_time_sq * 28.0f);
                set_planar_vel(99999.0f);
                if (g_hero.air_frames.s != 0) {
                    add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                            g_frame_time_sq * 25.0f);
                } else {
                    add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                                            g_frame_time_sq * 54.0f);
                }
            }
        } break;
        case HERO_STATE_WRENCH_COMBO:
#if HERO_HAS_ICE
            if (g_hero.on_ice_ground != 0) {
                update_hero_planar_movement_velocity();
            } else
#endif
            {
                HeroAttack *r;

                if (g_hero.anim_changing != 0 ||
                    g_hero.anim_frame < attack_records[g_hero.attack_record].hit_end_frame) {
                    g_hero.items[0].timer = 2;
                }
                g_hero.target_speed = 0.0f;
                r = &attack_records[g_hero.attack_record];
                if (g_hero.melee_target != 0 && g_hero.state_timer < scale_ticks(4)) {
                    float d;
                    float off;
                    float range;
                    float cap;
                    float e;

                    d = vec_distance_xy(&g_hero.melee_target->pos, g_hero.motion.pos.f) - 0.5f;
                    if (d < 0.0f) {
                        d = 0.0f;
                    }
                    if (r->swing == 0) {
                        off = 0.75f;
                        range = 0.8f;
                        cap = 4.0f;
                    } else if (r->swing == 1) {
                        off = 0.6f;
                        range = 1.7f;
                        cap = 4.0f;
                    } else {
                        off = 1.3f;
                        range = 1.7f;
                        cap = 1.9f;
                    }
                    e = d - off;
                    if (absolute_float(e) < range + 3.0f) {
                        float q;

                        q = e / 0.9f;
                        if (q > cap) {
                            q = cap;
                        }
                        if (q > 1.0f) {
                            g_hero.speed_scale = q;
                        }
                    }
                }
                switch (r->swing) {
                    case 0:
                        if (g_hero.anim_frame < 18.0f) {
                            g_hero.target_speed = g_frame_time * 4.4f * g_hero.speed_scale;
                        }
                        break;
                    case 1:
                        if (g_hero.anim_changing != 0 || g_hero.anim_frame < 9.0f) {
                            if (g_hero.anim_frame > 8.0f) {
                                g_hero.target_speed = g_frame_time * 3.0f * g_hero.speed_scale;
                            } else if (g_hero.anim_frame > 7.0f) {
                                g_hero.target_speed = g_frame_time * 4.5f * g_hero.speed_scale;
                            } else {
                                g_hero.target_speed = g_frame_time * 5.7f * g_hero.speed_scale;
                            }
                        }
                        break;
                    case 2:
                        if (g_hero.anim_changing != 0 || g_hero.anim_frame < 12.0f) {
                            g_hero.target_speed = g_frame_time * 3.7f * g_hero.speed_scale;
                        }
                        break;
                }
                ApproachValue(&g_hero.anim_speed, 1.0f, 0.2f);
                if (g_hero.heading_locked != 0 || g_hero.melee_target != 0) {
                    if (r->swing == 1 && FastSubRots(g_hero.attack_target_yaw, g_hero.motion.rot.f[2]) > 0.0f) {
                        g_hero.anim_speed =
                            1.0f / (FastDiffRots(g_hero.attack_target_yaw, g_hero.motion.rot.f[2]) + 1.0f);
                    }
                    g_hero.motion.move_yaw = g_hero.attack_target_yaw;
                    turn_to(0, g_frame_scale_sq * 0.05f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(860));
                } else {
                    int ok;

                    ok = 1;
                    if (r->swing == 1 && g_hero.anim_changing == 0 && g_hero.anim_frame > 7.0f) {
                        ok = 0;
                    }
                    if (ok) {
                        update_hero_target_heading(5.0f, DEG(45), DEG(45));
                    }
                }
                speed_step(g_frame_time_sq * 37.0f, g_frame_time_sq * 28.0f);
                if (g_hero.heading_locked != 0) {
                    set_planar_vel(g_hero.attack_target_yaw);
                } else {
                    set_planar_vel(99999.0f);
                }
                if (g_hero.air_frames.s != 0) {
                    add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                            g_frame_time_sq * 25.0f);
                } else {
                    add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                                            g_frame_time_sq * 54.0f);
                }
                stop_hero_motion_without_forward_support(3.7f, 0.0f);
            }
            break;
        /* Bounces back after an attack or off a wall. */
        case HERO_STATE_ATTACK_BOUNCE:
        case HERO_STATE_WALL_BONK:
            ApproachValue(&g_hero.ground_speed, 0.0f, g_frame_time_sq * 24.0f);
            g_hero.motion.velocity.f[0] = FastCos(g_hero.pushback_yaw) * g_hero.ground_speed;
            g_hero.motion.velocity.f[1] = FastSin(g_hero.pushback_yaw) * g_hero.ground_speed;
            if (g_hero.ground_distance > 0.0f) {
                g_hero.motion.velocity.f[2] = g_hero.motion.resolved_velocity.f[2] - g_frame_time_sq * 25.0f;
            } else {
                g_hero.motion.velocity.f[2] = 0.0f;
            }
            g_hero.motion.move_yaw = FastAddRots(g_hero.pushback_yaw, DEG(180));
            turn_to(0, g_frame_scale_sq * 0.05f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(860));
            break;
        /* A lunge with the item in hand, which hits three spheres in front of the hero. */
        case HERO_STATE_WALLOPER_ATTACK: {
            int t0;
            int t1;
            int fade;

            if (g_hero.heading_locked != 0 || g_hero.melee_target != 0) {
                g_hero.motion.move_yaw = g_hero.attack_target_yaw;
                turn_to(0, g_frame_scale_sq * 0.05f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(860));
            } else if (g_hero.state_timer < scale_ticks(4)) {
                update_hero_target_heading(11.0f, DEG(50), -1.0f);
            }
            t0 = scale_ticks(10);
            g_hero.target_speed = 0.0f;
            t1 = t0 + scale_ticks(8);
            if (g_hero.state_timer > t0 && g_hero.state_timer < t1) {
                g_hero.target_speed = g_frame_time * 18.0f;
            }
            if (g_hero.state_timer == scale_ticks(8)) {
                start_moby_trail((int)g_hero.moby, g_hero.trail.pos[0].f);
                add_moby_trail_copy(g_hero.trail.pos[0].f, 48, 2);
                add_moby_trail_copy(g_hero.trail.pos[0].f, 23, 4);
                add_moby_trail_copy(g_hero.trail.pos[0].f, 12, 6);
            }
            fade = 5;
            if (!(g_hero.state_timer > t1)) {
                fade = 0;
            }
            update_moby_trail(g_hero.trail.pos[0].f, fade);
#if HERO_HAS_ICE
            if (g_hero.on_ice_ground != 0) {
                if (g_hero.state_timer > t0 && g_hero.state_timer < t0 + scale_ticks(7) &&
                    g_hero.motion.forward_speed < g_frame_time * 8.5f) {
                    g_hero.motion.velocity.f[0] += FastCos(g_hero.motion.rot.f[2]) * (g_frame_time * 1.2f);
                    g_hero.motion.velocity.f[1] += FastSin(g_hero.motion.rot.f[2]) * (g_frame_time * 1.2f);
                    qcopy(g_hero.motion.resolved_velocity_xy.f, g_hero.motion.velocity.f);
                }
                update_hero_planar_movement_velocity();
            } else
#endif
            {
                if (g_hero.state_timer > t0) {
                    speed_step(g_frame_time_sq * 190.0f, g_frame_time_sq * 90.0f);
                }
                if (g_hero.heading_locked != 0) {
                    set_planar_vel(g_hero.attack_target_yaw);
                } else {
                    set_planar_vel(99999.0f);
                }
            }
            if (g_hero.state.current == HERO_STATE_WALLOPER_ATTACK && g_hero.state_timer > t0) {
                if (g_hero.state_timer < t1 + scale_ticks(4)) {
                    Moby *w;

                    w = g_hero.items[0].moby;
                    if (w != 0) {
                        float yaw;

                        vec[3][0] = FastCos(g_hero.motion.rot.f[2]) * 2.0f;
                        vec[3][1] = FastSin(g_hero.motion.rot.f[2]) * 2.0f;
                        vec[3][2] = 1.3f;
                        make_hit_descriptor(vec[0], g_hero.moby, HIT_FROM_MOBY | HIT_BREAKS_METAL, 3.0f, vec[3]);
                        ((HitInfo *)vec[0])->strength = 3;
                        ((HitInfo *)vec[0])->push.f[3] = HIT_PUSH_MARK;
                        ((HitInfo *)vec[0])->kind = HIT_KIND_WRENCH;
                        yaw = g_hero.motion.rot.f[2];
                        ((HitInfo *)vec[0])->source_class = w->oclass;
                        vec[4][0] = FastCos(yaw) * 0.8f;
                        vec[4][1] = FastSin(yaw) * 0.8f;
                        vec[4][2] = 0.55f;
                        FastVecAdd(vec[4], vec[4], g_hero.motion.pos.f);
                        emit_wrench_hit_sparks((int)w, coll_sphere_mobys(vec[4], 0.8f, 0, w, vec[0]));
                        yaw = FastAddRots(g_hero.motion.rot.f[2], -DEG(50));
                        vec[4][0] = FastCos(yaw) * 0.8f;
                        vec[4][1] = FastSin(yaw) * 0.8f;
                        vec[4][2] = 0.55f;
                        FastVecAdd(vec[4], vec[4], g_hero.motion.pos.f);
                        emit_wrench_hit_sparks((int)w, coll_sphere_mobys(vec[4], 0.8f, 0, g_hero.moby, vec[0]));
                        yaw = FastAddRots(g_hero.motion.rot.f[2], DEG(50));
                        vec[4][0] = FastCos(yaw) * 0.8f;
                        vec[4][1] = FastSin(yaw) * 0.8f;
                        vec[4][2] = 0.55f;
                        FastVecAdd(vec[4], vec[4], g_hero.motion.pos.f);
                        emit_wrench_hit_sparks((int)w, coll_sphere_mobys(vec[4], 0.8f, 0, w, vec[0]));
                    }
                }
            }
            if (g_hero.state_timer > scale_ticks(10)) {
                stop_hero_motion_without_forward_support(3.7f, 0.0f);
            }
            clip_hero_velocity_against_probed_surfaces(1);
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity.f,
                                        g_frame_time_sq * 24.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
        } break;
        /* Throws an item. */
        case HERO_STATE_GLOVE_THROW:
            g_hero.target_speed = 0.0f;
            if (g_hero.heading_locked != 0) {
                g_hero.motion.move_yaw = g_hero.attack_target_yaw;
                turn_to(0, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(860));
            } else {
                update_hero_target_heading(11.0f, DEG(50), -1.0f);
            }
            speed_step(g_frame_time_sq * 30.0f, g_frame_time_sq * 35.0f);
            set_planar_vel(99999.0f);
            if (g_hero.air_frames.s != 0) {
                g_hero.motion.velocity.f[2] = g_hero.motion.displacement.f[2] - g_frame_time_sq * 25.0f;
                correct_hero_airborne_wall_velocity();
            } else {
                g_hero.motion.velocity.f[2] -= g_frame_time_sq * 54.0f;
            }
            break;
#if HERO_HAS_MAGNEBOOTS
        /* Runs on a magnetic path: slower when turning away. */
        case HERO_STATE_MAGNET_RUN: {
            float a;
            float turn_scale;
            float lim;

            update_hero_target_speed_from_stick();
            transform_vector(vec[0], g_hero.motion.move_dir.f, g_hero.inv_rot_matrix);
            a = absolute_float(fast_atan2(vec[0][0], vec[0][1]));
            if (a > wide_turn) {
                high_up = 1;
                lim = DEG(70);
            } else {
                high_up = 0;
                lim = DEG(70);
            }
            if (a > lim) {
                g_hero.target_speed = 0.0f;
            } else {
                float k;

                k = (lim - a) * 2.0f;
                a = 1.0f;
                if (k > a) {
                    k = a;
                }
                g_hero.target_speed *= k;
            }
            turn_scale = g_hero.stick_magnitude + 0.35f;
            turn_to(0, g_frame_scale_sq * 0.025f * turn_scale, g_frame_scale_sq * 0.3f,
                    g_frame_time * DEG(300) * turn_scale);
            speed_step(g_frame_time_sq * 7.5f, g_frame_time_sq * 8.5f);
            set_planar_vel(99999.0f);
            if (g_hero.ground_moby != 0) {
                qcopy(g_hero.motion.pos.f, g_hero.ground_point.f);
                g_hero.ground_distance = 0.0f;
                g_hero.air_frames.s = 0;
            }
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity.f,
                                        g_frame_time_sq * 24.0f);
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
        } break;
#endif
        /* Runs, or wades in shallow water. */
        case HERO_STATE_RUN:
        case HERO_STATE_WADE: {
#if HERO_HAS_SWIM
            int quiet;
#endif
            float accel_scale;
            float up;
            float down;

#if HERO_HAS_SWIM
            quiet = 0;
            if (g_hero.in_water != 0 && g_hero.water_depth < 0.25f) {
                quiet = 1;
            }
            if (g_hero.wading != 0 || quiet) {
                if (g_hero.motion.flat_speed > g_frame_time) {
                    emit_hero_swim_bow_wave(0, 2);
                }
                if (g_hero.motion.flat_speed > g_frame_time * 0.5f) {
                    emit_hero_periodic_surface_particles(2, 4);
                }
                emit_hero_randomized_motion_effects(5, BUBBLES_AT_FEET);
            }
#endif
            if (g_hero.motion.flat_speed < g_frame_time * 0.3f && g_hero.stick_magnitude > 0.85f) {
                g_hero.run_turning = 1;
            }
            if (absolute_float(g_hero.motion.yaw_error) < DEG(3) || g_hero.item_anim_active != 0 ||
                g_hero.state.step == STEP_RUNNING) {
                g_hero.run_turning = 0;
            }
            if (g_hero.run_quick_turn != 0) {
                if (absolute_float(g_hero.motion.yaw_error) < DEG(4) || g_hero.item_anim_active != 0) {
                    g_hero.run_quick_turn = 0;
                }
            }
            update_hero_target_speed_from_stick();
            if (g_hero.impulse_speed > 0.0f) {
                build_scaled_hero_move_impulse(0.7f, 0.0f);
                *(u128 *)vec[0] = *(u128 *)g_hero.move_impulse.f;
                g_hero.target_speed = g_hero.target_speed + forward_component(vec[0]);
                if (g_hero.target_speed < g_frame_time * 0.7f) {
                    g_hero.target_speed = g_frame_time * 0.7f;
                }
                clear_vector(g_hero.move_impulse.f);
            }
            accel_scale = 1.0f;
            if (g_hero.state.step == STEP_RUNNING && g_hero.run_quick_turn == 0) {
                turn_to(0, g_frame_scale_sq * 0.008f, g_frame_scale_sq * 0.15f, g_frame_time * DEG(570));
            } else {
                float stick;
                float yaw_error;

                stick = g_hero.stick_magnitude;
                yaw_error = g_hero.motion.yaw_error;
                if (g_hero.item_anim_active != 0) {
                    accel_scale = 1.0f - yaw_error * 0.55f;
                    if (accel_scale < 0.0f) {
                        accel_scale = 0.0f;
                    }
                } else if (stick < 0.8f) {
                    if (yaw_error > DEG(30)) {
                        accel_scale = 0.0f;
                    }
                }
                if (stick > hero_speed_steps[0].next_speed) {
                    turn_hero_toward_move_direction_with_stick_scale();
                } else {
                    float turn_scale;

                    turn_scale = g_hero.stick_magnitude + 0.35f;
                    turn_to(0, g_frame_scale_sq * 0.005f * turn_scale, g_frame_scale_sq * 0.1f,
                            g_frame_time * DEG(270) * turn_scale);
                }
            }
            adjust_hero_pose_targets_from_motion();
            update_hero_lean_and_sway_parameters();
            up = g_frame_time_sq * 7.5f * accel_scale;
            down = g_frame_time_sq * 8.5f;
            if (g_hero.run_quick_turn != 0) {
                float s;

                s = DEG(150) - g_hero.motion.yaw_error;
                if (s > 1.0f) {
                    s = 1.0f;
                }
                if (s < 0.2f) {
                    s = 0.2f;
                }
                g_hero.target_speed *= s;
                down = g_frame_time_sq * 17.0f;
            }
            speed_step(up, down);
            if (g_hero.run_turning != 0 && g_hero.magnet_mode == 0) {
                set_planar_vel(g_hero.motion.move_yaw);
            } else {
                set_planar_vel(99999.0f);
            }
            clip_hero_velocity_against_probed_surfaces(1);
            if (g_hero.carried_timer != 0) {
                stop_hero_motion_without_forward_support(5.0f, 0.2f);
            }
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                        g_frame_time_sq * 25.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
        } break;
#if HERO_HAS_ICE
        /* Slides on ice, and leans into the turn. */
        case HERO_STATE_ICE_RUN:
            update_hero_planar_movement_velocity();
            set_hero_base_ease(0.04f, 0.2f);
            set_hero_neck_ease(0.04f, 0.2f);
            set_hero_head_base_ease(0.04f, 0.2f);
            set_hero_head_ease(0.02f, 0.2f);
            if (moby->next_seq == HERO_ANIM_ICE_RUN) {
                float a;

                a = g_hero.motion.yaw_error;
                if (a > 1.4f) {
                    a = 1.4f;
                } else if (a < -1.4f) {
                    a = -1.4f;
                }
                hero_joint_eases[HERO_JOINT_BASE].rot_target.f[0] = a * -0.14f;
                hero_joint_eases[HERO_JOINT_NECK].rot_target.f[2] = a * 0.3f;
                hero_joint_eases[HERO_JOINT_HEAD_BASE].rot_target.f[0] = a * -0.22f;
                hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = a * 0.4f;
                hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] = absolute_float(a) * -0.09f;
                hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[0] = absolute_float(a) * 0.08f;
            } else if (moby->next_seq == HERO_ANIM_ICE_STOP) {
                float b;
                float s;
                float x;
                float y;

                b = FastAddRots(
                    FastSubRots(fast_atan2(g_hero.motion.displacement.f[0], g_hero.motion.displacement.f[1]),
                                g_hero.motion.rot.f[2]),
                    DEG(180));
                s = g_hero.motion.flat_speed / (g_frame_time * 3.0f) * DEG(20);
                if (s > DEG(25)) {
                    s = DEG(25);
                }
                x = FastCos(b) * s;
                y = -FastSin(b) * s;
                hero_joint_eases[HERO_JOINT_NECK].rot_target.f[1] = x;
                hero_joint_eases[HERO_JOINT_NECK].rot_target.f[0] = y;
            }
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.displacement.f,
                                        g_frame_time_sq * 25.0f);
            } else {
                g_hero.motion.velocity.f[2] = 0.0f;
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 150.0f);
            }
            break;
#endif
#if HERO_HAS_SLIDE
        /* Carried along by the ground, and turns with it; with smoke, except on Quartu. */
        case HERO_STATE_SLIDE:
            if (g_current_level_index == LEVEL_QUARTU) {
                start_hero_voice_slot(2, (int)g_hero.moby, 29);
            } else {
                start_hero_voice_slot(2, (int)g_hero.moby, 6);
            }
            if (g_current_level_index != LEVEL_QUARTU) {
                emit_hero_randomized_motion_effects(4, BUBBLES_AT_FEET);
                vec[0][0] = g_hero.motion.pos.f[0] + random_float_between(-0.25f, 0.25f);
                vec[0][1] = g_hero.motion.pos.f[1] + random_float_between(-0.25f, 0.25f);
                vec[0][2] = g_hero.motion.pos.f[2] + random_float_between(-0.1f, 0.4f);
                FastVecScale(vec[1], g_hero.motion.displacement.f, 0.9f);
                vec[1][0] += random_float_between(g_frame_time * -0.7f, g_frame_time * 0.7f);
                vec[1][1] += random_float_between(g_frame_time * -0.7f, g_frame_time * 0.7f);
                vec[1][2] += random_float_between(g_frame_time, g_frame_time * 2.0f);
                spawn_gray_smoke_particle(vec[0], vec[1], random_float_between(37800.0f, 75600.0f));
            }
            {
                float sp;
                float old;
                float d;
                float lean;

                sp = FastVecLength(g_hero.motion.platform_delta.f);
                if (sp > g_frame_time * 0.5f) {
                    g_hero.motion.move_yaw =
                        fast_atan2(g_hero.motion.platform_delta.f[0], g_hero.motion.platform_delta.f[1]);
                } else {
                    g_hero.motion.move_yaw = g_hero.motion.rot.f[2];
                }
                old = g_hero.motion.rot.f[2];
                turn_to(0, sp * 0.125f * g_frame_scale_sq, g_frame_scale_sq * 0.2f, g_frame_time * DEG(240));
                d = FastDiffRots(g_hero.motion.rot.f[2], old);
                clear_vector(g_hero.motion.velocity.f);
                reduce_and_apply_hero_planar_velocity_addend(g_frame_time_sq * 5.0f);
                g_hero.motion.velocity.f[2] = g_hero.motion.displacement.f[2] - g_frame_time_sq * 50.0f;
                if (g_hero.motion.velocity.f[2] > g_frame_time_sq * -40.0f) {
                    g_hero.motion.velocity.f[2] = g_frame_time_sq * -40.0f;
                }
                if (d > g_frame_time * DEG(80)) {
                    d = g_frame_time * DEG(80);
                }
                lean = d * 9.0f;
                spring_angle(&g_hero.motion.rot.f[0], lean * 0.5f, &g_hero.roll_spring_velocity, 0, 0.007f, 0.17f,
                             g_frame_time * DEG(70));
                if (g_hero.state_timer > scale_ticks(100)) {
                    spring_angle(&g_hero.motion.rot.f[1], -g_hero.slide_pitch, &g_hero.slide_pitch_vel, 0,
                                 g_frame_scale_sq * 0.035f, g_frame_scale_sq * 0.3f, g_frame_time * DEG(110));
                }
                set_hero_neck_ease(0.009f, 0.22f);
                set_hero_head_base_ease(0.04f, 0.2f);
                set_hero_head_ease(0.02f, 0.2f);
                hero_joint_eases[HERO_JOINT_NECK].rot_target.f[2] = lean * 2.1f;
                hero_joint_eases[HERO_JOINT_NECK].rot_target.f[0] = lean * 3.5f;
            }
            break;
#endif
#if HERO_HAS_GRIND
        /* Grinds on a rail: jumps, changes rails, leans, and gains speed downhill. */
        case HERO_STATE_GRIND:
        case HERO_STATE_GRIND_JUMP:
        case HERO_STATE_GRIND_RAIL_TRANSFER:
        case HERO_STATE_GRIND_ATTACK:
        case HERO_STATE_GRIND_HURT: {
            int in_hand;
            int aim;
            int late;

            if (!(g_hero.state.current >= HERO_STATE_GRIND_JUMP &&
                  g_hero.state.current <= HERO_STATE_GRIND_RAIL_TRANSFER) &&
                g_hero.state.current != HERO_STATE_GRIND_HURT) {
                start_hero_voice_slot(0, (int)g_hero.moby, 0);
            } else {
                if (g_hero.grind_voice != -1) {
                    VoicePoolRow *e = (VoicePoolRow *)(voice_pool + g_hero.grind_voice * 112);

                    if (e->owner == g_hero.moby) {
                        if (e->state != 0) {
                            Sound_StopSlot(g_hero.grind_voice);
                        }
                    }
                }
                g_hero.grind_voice = -1;
            }
            if (g_hero.state.current == HERO_STATE_GRIND || g_hero.state.current == HERO_STATE_GRIND_ATTACK) {
                float a;
                float s;

                qcopy(vec[0], g_hero.motion.pos.f);
                a = FastAddRots(g_hero.rail_dir_yaw, randf_sym(0.0f, DEG(30)));
                s = random_float_between(g_frame_time * 4.0f, g_frame_time * 7.0f);
                vec[1][0] = FastCos(a) * s;
                vec[1][1] = FastSin(a) * s;
                vec[1][2] = 0.0f;
                vec[1][2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 5.0f);
                vec[1][3] = -(g_frame_time_sq * 30.0f);
                spawn_sticking_spark_particle((char *)vec[0], (char *)vec[1], 0);
            }
            in_hand = item_defs[g_hero.items[0].item_id].hands != 0;
            if (g_hero.items[0].item_id == ITEM_SWINGSHOT) {
                in_hand = 0;
            }
            aim = 0;
            if (in_hand) {
                aim = g_hero.item_anim_held != 0;
            }
            moby_point_position(g_hero.moby, 9, g_hero.joint9_world_pos.f);
            moby_point_position(g_hero.moby, 14, g_hero.joint14_world_pos.f);
            moby_point_position(g_hero.moby, 0, g_hero.root_joint_pos.f);
            if (g_hero.grind_pose >= 2 && g_hero.grind_pose <= 3) {
                g_hero.grind_pose = -1;
            }
            find_nearest_path_point(g_hero.rail_spline, g_hero.motion.pos.f, g_hero.rail_point.f, &g_hero.rail_segment,
                                    &g_hero.rail_seg_frac, g_hero.rail_spline_loops, 999.0f, 2.0f, 2.5f);
            if (g_hero.rail_switching != 0) {
                find_nearest_path_point(g_hero.transfer_from_spline, g_hero.motion.pos.f, g_hero.prev_rail_point.f,
                                        &g_hero.prev_rail_segment, &g_hero.prev_rail_seg_frac,
                                        g_hero.transfer_from_loops, 999.0f, 2.0f, 2.5f);
            }
            late = 0;
            if (g_hero.ground_distance > 0.87f && g_hero.state.current != HERO_STATE_GRIND_JUMP &&
                g_hero.state.current != HERO_STATE_GRIND_HURT && g_hero.rail_switching == 0) {
                late = g_hero.control_mode_timer > scale_ticks(30);
            }
            if (g_hero.rail_off_frames != 0 || late) {
                qcopy(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity.f);
                if (g_hero.state.current >= HERO_STATE_GRIND_JUMP &&
                    g_hero.state.current <= HERO_STATE_GRIND_RAIL_TRANSFER) {
                    hero_integrate_velocity();
                } else {
                    g_hero.motion.velocity.f[2] -= g_frame_time_sq * 24.0f;
                }
                g_hero.rail_off_frames++;
            } else {
                float step;

                step = g_hero.grind_speed * g_hero.grind_direction;
                if (g_hero.state.current == HERO_STATE_GRIND_HURT) {
                    step = g_hero.grind_recoil_speed * g_hero.grind_direction;
                }
                sample_path_dist_first(g_hero.rail_spline, vec[0], &g_hero.rail_segment, &g_hero.rail_seg_frac,
                                           step, g_hero.rail_spline_loops);
                if (g_hero.rail_switching != 0) {
                    sample_path_dist_first(g_hero.transfer_from_spline, vec[1], &g_hero.prev_rail_segment,
                                               &g_hero.prev_rail_seg_frac, step, g_hero.transfer_from_loops);
                }
                if (g_hero.control_mode_timer > scale_ticks(90)) {
                    int idx;
                    float frac;
                    float look;
                    int r0;

                    look = scale_frames(30.0f) * g_hero.motion.full_speed;
                    qcopy(vec[2], g_hero.motion.pos.f);
                    idx = g_hero.rail_segment;
                    frac = g_hero.rail_seg_frac;
                    r0 = sample_path_dist_first(g_hero.rail_spline, vec[2], &idx, &frac, look,
                                                    g_hero.rail_spline_loops);
                    qcopy(vec[3], g_hero.motion.pos.f);
                    idx = g_hero.rail_segment;
                    frac = g_hero.rail_seg_frac;
                    if ((r0 | sample_path_dist_first(g_hero.rail_spline, vec[3], &idx, &frac, look + 0.1f,
                                                         g_hero.rail_spline_loops)) == 0 ||
                        g_hero.rail_spline_loops != 0) {
                        float tilt;

                        tilt =
                            FastSubRots(g_hero.rail_dir_yaw, fast_atan2(vec[3][0] - vec[2][0], vec[3][1] - vec[2][1])) *
                            0.37f;
                        if (tilt > DEG(45)) {
                            tilt = DEG(45);
                        }
                        if (tilt < -DEG(45)) {
                            tilt = -DEG(45);
                        }
                        set_hero_base_ease(0.03f, 0.2f);
                        if (g_hero.grind_anim_variant != 0) {
                            hero_lean_angles[1] = -tilt;
                        } else {
                            hero_lean_angles[1] = tilt;
                        }
                    }
                }
                if (g_hero.state.current != HERO_STATE_GRIND_JUMP && g_hero.state.current != HERO_STATE_GRIND_HURT &&
                    g_hero.state.current != HERO_STATE_GRIND_RAIL_TRANSFER) {
                    hero_lean_angles[0] =
                        fast_atan2(vector_length_xy(g_hero.motion.displacement.f), g_hero.motion.displacement.f[2]);
                }
                if (in_hand) {
                    set_hero_head_ease(g_frame_scale_sq * 0.017f, g_frame_scale_sq * 0.3f);
                    set_hero_neck_ease(g_frame_scale_sq * 0.027f, g_frame_scale_sq * 0.3f);
                    set_hero_head_base_ease(g_frame_scale_sq * 0.027f, g_frame_scale_sq * 0.3f);
                    if (g_hero.grind_look_moby != 0) {
                        float a;

                        FastVecSub(vec[2], &g_hero.grind_look_moby->pos, g_hero.motion.pos.f);
                        transform_vector_by_basis(vec[2], vec[2], g_hero.inv_rot_matrix);
                        a = fast_atan2(vec[2][0], vec[2][1]);
                        if (g_hero.moby->seq == HERO_ANIM_GRIND) {
                            a = FastSubRots(a, DEG(90));
                            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = a * 0.3f;
                            hero_joint_eases[HERO_JOINT_HEAD_BASE].rot_target.f[2] = a * 0.2f;
                        } else {
                            a = FastSubRots(a, -DEG(90));
                            hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = a * 0.3f;
                            hero_joint_eases[HERO_JOINT_HEAD_BASE].rot_target.f[2] = a * 0.5f;
                        }
                    } else if (g_hero.moby->next_seq == HERO_ANIM_GRIND) {
                        hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = FastAddRots(-DEG(47), g_hero.rail_lean);
                        hero_joint_eases[HERO_JOINT_NECK].rot_target.f[2] =
                            FastAddRots(DEG(42), g_hero.rail_lean / 1.7f);
                        hero_joint_eases[HERO_JOINT_HEAD_BASE].rot_target.f[2] =
                            FastAddRots(DEG(42), g_hero.rail_lean / 1.7f);
                    } else if (g_hero.moby->next_seq == HERO_ANIM_GRIND_POSE + 1) {
                        hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = FastAddRots(DEG(8), g_hero.rail_lean);
                        hero_joint_eases[HERO_JOINT_NECK].rot_target.f[2] =
                            FastAddRots(-DEG(4), g_hero.rail_lean * 0.5f);
                        hero_joint_eases[HERO_JOINT_HEAD_BASE].rot_target.f[2] =
                            FastAddRots(-DEG(4), g_hero.rail_lean * 0.5f);
                    } else if (g_hero.moby->next_seq == HERO_ANIM_GRIND_POSE) {
                        hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = FastAddRots(-DEG(47), g_hero.rail_lean);
                        hero_joint_eases[HERO_JOINT_NECK].rot_target.f[2] =
                            FastAddRots(DEG(42), g_hero.rail_lean / 1.7f);
                        hero_joint_eases[HERO_JOINT_HEAD_BASE].rot_target.f[2] =
                            FastAddRots(DEG(42), g_hero.rail_lean / 1.7f);
                    }
                }
                {
                    int seg;

                    seg = offset_path_index(g_hero.rail_spline, g_hero.rail_segment, g_hero.grind_direction,
                                            g_hero.rail_spline_loops);
                    FastVecSub(vec[2], &g_hero.rail_spline->points[seg], vec[0]);
                    if (FastVecLength(vec[2]) < 0.001f) {
                        if (g_hero.rail_segment == seg) {
                            g_hero.rail_off_frames = scale_ticks(1);
                            break;
                        }
                    } else {
                        g_hero.rail_dir_yaw = fast_atan2(vec[2][0], vec[2][1]);
                        g_hero.rail_pitch = fast_atan2(vector_length_xy(vec[2]), vec[2][2]);
                    }
                    g_hero.motion.move_yaw = FastAddRots(g_hero.rail_dir_yaw, g_hero.grind_yaw_offset);
                    turn_to(0, g_frame_scale_sq * 0.015f, g_frame_scale_sq * 0.15f, g_frame_time * DEG(360));
                    if ((g_hero.state.current >= HERO_STATE_GRIND_JUMP &&
                         g_hero.state.current <= HERO_STATE_GRIND_RAIL_TRANSFER && g_hero.frames_since_landing == 0) ||
                        g_hero.state.current == HERO_STATE_GRIND_HURT) {
                        if (g_hero.rail_gap_jump != 0) {
                            float a;

                            a = fast_atan2(g_hero.jump_target_pos.f[0] - g_hero.motion.pos.f[0],
                                           g_hero.jump_target_pos.f[1] - g_hero.motion.pos.f[1]);
                            if (FastDiffRots(g_hero.motion.rot.f[2], a) < DEG(90)) {
                                g_hero.motion.move_yaw = a;
                                turn_to(0, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(360));
                            }
                        }
                        if (g_hero.rail_switching != 0 && !(g_hero.rail_transfer_frames > scale_ticks(48))) {
                            float t;

                            FastVecSub(vec[2], vec[0], vec[1]);
                            g_hero.rail_transfer_frames++;
                            FastVecScale(vec[2], vec[2], (float)g_hero.rail_transfer_frames / scale_ticks(48));
                            t = (float)(g_hero.rail_transfer_frames - 1) / scale_ticks(48);
                            FastVecSub(vec[3], vec[0], vec[1]);
                            FastVecScale(vec[3], vec[3], t);
                            g_hero.motion.pos.f[2] += vec[2][2] - vec[3][2];
                            FastVecAdd(vec[3], vec[1], vec[2]);
                            FastVecSub(vec[2], vec[3], g_hero.motion.pos.f);
                            g_hero.motion.velocity.f[0] = vec[2][0];
                            g_hero.motion.velocity.f[1] = vec[2][1];
                            FastVecSub(vec[2], vec[0], g_hero.rail_point.f);
                            g_hero.motion.pos.f[2] += vec[2][2];
                            if (g_hero.motion.pos.f[2] < g_hero.rail_point.f[2]) {
                                if (!(g_hero.rail_transfer_frames > scale_ticks(48))) {
                                    if (g_hero.motion.pos.f[2] < g_hero.rail_point.f[2]) {
                                        g_hero.motion.pos.f[2] = g_hero.rail_point.f[2];
                                    }
                                }
                            }
                        } else {
                            FastVecSub(vec[2], vec[0], g_hero.rail_point.f);
                            g_hero.motion.velocity.f[0] = vec[2][0];
                            g_hero.motion.velocity.f[1] = vec[2][1];
                            g_hero.motion.pos.f[2] += vec[2][2];
                            FastVecSub(vec[3], g_hero.rail_point.f, g_hero.motion.pos.f);
                            vec[3][2] = 0.0f;
                            if (FastVecLength(vec[3]) > g_frame_time) {
                                vec_scale_to_length(vec[3], vec[3], g_frame_time);
                            }
                            g_hero.motion.pos.f[0] += vec[3][0];
                            g_hero.motion.pos.f[1] += vec[3][1];
                        }
                        if (g_hero.state.current == HERO_STATE_GRIND_HURT) {
                            g_hero.motion.velocity.f[2] -= g_frame_time_sq * 23.0f;
                        } else {
                            hero_integrate_velocity();
                        }
                    } else {
                        float spd;
                        float tgt;
                        float slope;
                        float acc;
                        int idx;
                        float frac;

                        g_hero.rail_switching = 0;
                        spd = g_frame_time * 12.0f;
                        if (g_hero.stick_magnitude > 0.5f && !aim) {
                            float a;

                            stick_target(1.0f, 0);
                            a = FastDiffRots(g_hero.motion.move_yaw, gCameraLvl.rot.f[2]);
                            if (FastDiffRots(a, DEG(90)) < DEG(70) || FastDiffRots(a, -DEG(90)) < DEG(70)) {
                                if (FastDiffRots(FastSubRots(g_hero.motion.move_yaw, gCameraLvl.rot.f[2]), DEG(90)) <
                                    DEG(45)) {
                                    g_hero.grind_pose = 2;
                                } else {
                                    g_hero.grind_pose = 3;
                                }
                            }
                        }
                        tgt = 0.0f;
                        if (g_hero.stick_magnitude > 0.2f && aim) {
                            stick_target(1.0f, 0);
                            tgt = FastSubRots(g_hero.motion.move_yaw, g_hero.rail_dir_yaw);
                            if (tgt > DEG(45)) {
                                tgt = DEG(45);
                            } else if (tgt < -DEG(45)) {
                                tgt = -DEG(45);
                            }
                        }
                        spring_angle(&g_hero.rail_lean, tgt, &g_hero.grind_lean_vel, 0, g_frame_scale_sq * 0.015f,
                                     g_frame_scale_sq * 0.3f, 0.0f);
                        ApproachValue(&g_hero.grind_base_speed, spd, g_frame_time_sq * 15.0f);
                        idx = g_hero.rail_segment;
                        frac = g_hero.rail_seg_frac;
                        qcopy(vec[2], g_hero.motion.pos.f);
                        sample_path_dist_first(g_hero.rail_spline, vec[2], &idx, &frac, 0.3f,
                                                   g_hero.rail_spline_loops);
                        slope = fast_atan2(vec_distance_xy(g_hero.rail_point.f, vec[2]),
                                           vec[2][2] - g_hero.rail_point.f[2]);
                        if (slope > 0.0f) {
                            acc = slope * 1.9098593f * (g_frame_time * -2.5f);
                            if (slope > DEG(15) && g_hero.grind_pose != 2 && g_hero.grind_pose != 3) {
                                g_hero.grind_pose = 0;
                            } else if (slope < DEG(8)) {
                                if (g_hero.grind_pose == 0) {
                                    g_hero.grind_pose = -1;
                                }
                            }
                        } else {
                            acc = -slope * 2.864789f * (g_frame_time * 8.0f);
                            if (slope < -DEG(11) && g_hero.grind_pose != 2 && g_hero.grind_pose != 3) {
                                g_hero.grind_pose = 1;
                            } else if (slope > -DEG(7)) {
                                if (g_hero.grind_pose == 1) {
                                    g_hero.grind_pose = -1;
                                }
                            }
                        }
                        if (g_hero.grind_slope_speed.f < acc) {
                            ApproachValue(&g_hero.grind_slope_speed.f, acc, g_frame_time_sq * 8.0f);
                        } else {
                            ApproachValue(&g_hero.grind_slope_speed.f, acc, g_frame_time_sq * 2.0f);
                        }
                        if (g_hero.grind_slope_speed.f > g_frame_time * 12.0f) {
                            g_hero.grind_slope_speed.f = g_frame_time * 12.0f;
                        }
                        if (g_hero.grind_slope_speed.f < g_frame_time * -2.5f) {
                            g_hero.grind_slope_speed.f = g_frame_time * -2.5f;
                        }
                        g_hero.grind_speed = g_hero.grind_base_speed + g_hero.grind_slope_speed.f;
                        if (g_hero.grind_speed < 0.0f) {
                            g_hero.grind_speed = 0.0f;
                        }
                        FastVecSub(g_hero.motion.velocity.f, vec[0], g_hero.rail_point.f);
                        FastVecSub(vec[2], g_hero.rail_point.f, g_hero.motion.pos.f);
                        {
                            float lim;
                            float neg;
                            float len;

                            lim = g_frame_time * 7.0f;
                            neg = -FastVecLength(vec[2]);
                            Spring(&neg, 0.0f, &g_hero.rail_pull_speed, g_frame_scale_sq * 0.03f,
                                   g_frame_scale_sq * 0.3f, lim);
                            len = FastVecLength(vec[2]);
                            if (len < g_hero.rail_pull_speed) {
                                g_hero.rail_pull_speed = len;
                            }
                            if (g_hero.rail_pull_speed < len) {
                                vec_scale_to_length(vec[2], vec[2], g_hero.rail_pull_speed);
                            }
                        }
                        FastVecAdd(g_hero.motion.pos.f, g_hero.motion.pos.f, vec[2]);
                        if (g_hero.motion.pos.f[2] < g_hero.rail_point.f[2]) {
                            if (g_hero.ground_distance < 1.0f) {
                                if (g_hero.motion.pos.f[2] < g_hero.rail_point.f[2]) {
                                    g_hero.motion.pos.f[2] = g_hero.rail_point.f[2];
                                }
                            }
                        }
                    }
                }
                if (g_hero.state.current == HERO_STATE_GRIND_ATTACK && g_hero.state_timer < scale_ticks(20)) {
                    float a;

                    a = FastAddRots(g_hero.rail_dir_yaw, randf_sym(DEG(20), DEG(35)));
                    vec[5][0] = FastCos(a);
                    vec[5][1] = FastSin(a);
                    vec[5][2] = 0.0f;
                    make_hit_descriptor(vec[2], g_hero.moby, HIT_FROM_MOBY, 1.0f, vec[5]);
                    qcopy(vec[6], g_hero.motion.pos.f);
                    vec[6][2] += 0.6f;
                    coll_sphere_mobys(vec[6], 1.0f, COLL_BOTH_SIDES, g_hero.moby, vec[2]);
                }
            }
        } break;
#endif
#if HERO_HAS_ZIPLINE
        /* Slides along a path, held to it by a spring. */
        case HERO_STATE_ZIPLINE: {
            int seg;
            int n;

            get_hero_overhead_hand_pos(vec[0]);
            if (g_hero.moby->next_seq == HERO_ANIM_ZIPLINE) {
                start_hero_voice_slot(0, (int)g_hero.moby, 0);
                if (level_frame_count & 1) {
                    float a;
                    float s;

                    qcopy(vec[1], vec[0]);
                    FastVecScale(vec[2], g_hero.motion.displacement.f, 0.4f);
                    a = FastAddRots(g_hero.grab_rail_yaw, randf_sym(0.0f, DEG(30)));
                    s = random_float_between(g_frame_time * 0.0f, g_frame_time * 4.0f);
                    vec[2][0] += FastCos(a) * s;
                    vec[2][1] += FastSin(a) * s;
                    vec[2][2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 5.0f);
                    vec[2][3] = -(g_frame_time_sq * 35.0f);
                    spawn_sticking_spark_particle((char *)vec[1], (char *)vec[2], 0);
                }
            }
            find_nearest_path_point(g_hero.zipline_spline, vec[0], g_hero.grab_rail_point.f, &g_hero.zipline_segment,
                                    &g_hero.zipline_seg_frac, g_hero.zipline_loops, 999.0f, 8.0f, 2.5f);
            n = g_hero.zipline_end_frames;
            if (n != 0) {
                qcopy(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity.f);
                g_hero.zipline_end_frames = n + 1;
                g_hero.motion.velocity.f[2] -= g_frame_time_sq * 24.0f;
                break;
            }
            sample_path_dist_first(g_hero.zipline_spline, vec[1], &g_hero.zipline_segment, &g_hero.zipline_seg_frac,
                                       g_hero.zipline_speed, g_hero.zipline_loops);
            seg = offset_path_index(g_hero.zipline_spline, g_hero.zipline_segment, 1, g_hero.zipline_loops);
            FastVecSub(vec[2], &g_hero.zipline_spline->points[seg], vec[1]);
            if (FastVecLength(vec[2]) < 0.001f) {
                if (g_hero.zipline_segment == seg) {
                    g_hero.zipline_end_frames = scale_ticks(1);
                    break;
                }
            } else {
                g_hero.grab_rail_yaw = fast_atan2(vec[2][0], vec[2][1]);
                g_hero.zipline_pitch = fast_atan2(vector_length_xy(vec[2]), vec[2][2]);
            }
            g_hero.motion.move_yaw = g_hero.grab_rail_yaw;
            turn_to(0, g_frame_scale_sq * 0.018f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(370));
            ApproachValue(&g_hero.zipline_speed, g_frame_time * 14.0f, g_frame_time_sq * 9.0f);
            FastVecSub(g_hero.motion.velocity.f, vec[1], g_hero.grab_rail_point.f);
            FastVecSub(vec[2], g_hero.grab_rail_point.f, vec[0]);
            {
                float neg;
                float len;

                neg = -FastVecLength(vec[2]);
                Spring(&neg, 0.0f, &g_hero.zipline_pull_speed.f, g_frame_scale_sq * 0.05f, g_frame_scale_sq * 0.3f,
                       g_frame_time * 10.0f);
                len = FastVecLength(vec[2]);
                if (len < g_hero.zipline_pull_speed.f) {
                    g_hero.zipline_pull_speed.f = len;
                }
                if (g_hero.zipline_pull_speed.f < len) {
                    vec_scale_to_length(vec[2], vec[2], g_hero.zipline_pull_speed.f);
                }
            }
            FastVecAdd(g_hero.motion.pos.f, g_hero.motion.pos.f, vec[2]);
        } break;
#endif
        /* Hangs from a ledge. */
        case HERO_STATE_LEDGE_HANG_ENTRY:
        case HERO_STATE_LEDGE_HANG:
            g_hero.motion.move_yaw = FastAddRots(g_hero.ledge_normal_yaw, DEG(180));
            turn_to(0, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(360));
            step_angle_toward_target(&g_hero.motion.rot.f[1], 0, 0.0f, g_frame_time * DEG(270));
            FastVecSub(g_hero.motion.velocity.f, g_hero.ledge_hang_pos.f, g_hero.motion.pos.f);
            ClampVectorLength(g_hero.motion.velocity.f, g_frame_time * 4.0f);
            ApproachValue(&g_hero.ledge_smoothed_z, g_hero.motion.pos.f[2], g_frame_time * 3.0f);
            break;
#if HERO_HAS_CLANK
        case HERO_STATE_CLANK_LEDGE_HANG_ENTRY:
        case HERO_STATE_CLANK_LEDGE_HANG:
            g_hero.motion.move_yaw = FastAddRots(g_hero.ledge_normal_yaw, DEG(180));
            turn_to(0, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(270));
            FastVecSub(g_hero.motion.velocity.f, g_hero.ledge_hang_pos.f, g_hero.motion.pos.f);
            ClampVectorLength(g_hero.motion.velocity.f, g_frame_time * 1.7f);
            ApproachValue(&g_hero.ledge_smoothed_z, g_hero.motion.pos.f[2], g_frame_time * 3.0f);
            break;
#endif
        /* Moves sideways along the ledge, as fast as the animation frame says. */
        case HERO_STATE_LEDGE_SHIMMY_POSITIVE_YAW:
        case HERO_STATE_LEDGE_SHIMMY_NEGATIVE_YAW: {
            float a0;
            float a1;

            g_hero.motion.velocity.f[0] = 0.0f;
            g_hero.motion.velocity.f[1] = 0.0f;
            g_hero.motion.velocity.f[2] = 0.0f;
            qcopy(vec[2], g_hero.motion.pos.f);
            if (g_hero.state.current == HERO_STATE_LEDGE_SHIMMY_POSITIVE_YAW) {
                vec[4][0] = FastCos(FastAddRots(g_hero.motion.rot.f[2], DEG(90))) * 0.3f;
                vec[4][1] = FastSin(FastAddRots(g_hero.motion.rot.f[2], DEG(90))) * 0.3f;
                vec[4][2] = 0.0f;
            } else {
                vec[4][0] = FastCos(FastAddRots(g_hero.motion.rot.f[2], -DEG(90))) * 0.3f;
                vec[4][1] = FastSin(FastAddRots(g_hero.motion.rot.f[2], -DEG(90))) * 0.3f;
                vec[4][2] = 0.0f;
            }
            FastVecAdd(vec[3], vec[2], vec[4]);
            check_ledge_grab();
            if (g_hero.ledge_found != 0) {
                qcopy(vec[0], g_hero.ledge_hang_pos.f);
                a0 = FastAddRots(g_hero.ledge_normal_yaw, DEG(180));
                qcopy(g_hero.motion.pos.f, vec[3]);
                check_ledge_grab();
                qcopy(g_hero.motion.pos.f, vec[2]);
                if (g_hero.ledge_found != 0) {
                    qcopy(vec[1], g_hero.ledge_hang_pos.f);
                    a1 = FastAddRots(g_hero.ledge_normal_yaw, DEG(180));
                    if (!(FastDiffRots(a0, a1) > DEG(30))) {
                        float mid;
                        float spd;

                        mid = FastAddRots(FastSubRots(a0, a1) * 0.5f, a0);
                        FastVecAdd(vec[5], vec[0], vec[1]);
                        FastVecScale(vec[5], vec[5], 0.5f);
                        g_hero.motion.move_yaw = mid;
                        turn_to(0, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(360));
                        spd = g_hero.motion.flat_speed;
                        ApproachValue(&spd, g_hero.target_speed * g_frame_time, g_frame_time_sq * 5.0f);
                        FastVecSub(g_hero.motion.velocity.f, vec[5], g_hero.motion.pos.f);
                        vec_set_length_xy(
                            g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                            hero_ledge_shimmy_speeds[truncate_float_to_s32(g_hero.anim_frame)] * 0.5f);
                    }
                }
            }
        } break;
        /* Slips down a steep slope. */
        case HERO_STATE_SLIP:
            g_hero.motion.move_yaw = g_hero.downhill_yaw;
            g_hero.target_speed = g_frame_time * 5.5f;
            steer_hero_planar_velocity(g_frame_time_sq * 25.0f);
            add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                    g_frame_time_sq * 18.0f);
            break;
        /* Falls, after a jump, off an edge, or off the Swingshot (the hero tilts then). */
        case HERO_STATE_FALL:
        case HERO_STATE_GRAPPLE_SWING_FALL:
#if HERO_HAS_SWINGSHOT
            if (g_hero.state.current == HERO_STATE_GRAPPLE_SWING_FALL) {
                float lean;

                lean = 0.0f;
                if (g_hero.ground_distance > 4.0f) {
                    lean = DEG(25);
                }
                qcopy(vec[0], g_hero.motion.rot.f);
                spring_angle(&vec[0][1], lean, &g_hero.motion.rot_spring_vel.f[1], 0, g_frame_scale_sq * 0.02f,
                             g_frame_scale_sq * 0.3f, g_frame_time * DEG(150));
                spring_angle(&vec[0][0], 0.0f, &g_hero.motion.rot_spring_vel.f[0], 0, g_frame_scale_sq * 0.02f,
                             g_frame_scale_sq * 0.3f, g_frame_time * DEG(150));
                rotate_hero_about_fixed_local_pivot(g_hero.motion.rot_spring_vel.f[0],
                                                    g_hero.motion.rot_spring_vel.f[1], 0.0f);
                if (g_hero.ground_distance > 1.0f) {
                    g_hero.state.step = STEP_FALL_IS_HIGH;
                }
            }
#endif
            update_hero_target_speed_from_stick();
            if (g_hero.move_lock_timer == 0) {
                hero_move_state_velocity();
            }
            adjust_hero_pose_targets_from_motion();
            build_scaled_hero_move_impulse(0.7f, g_frame_time * 0.0f);
            add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_hero.fall_state_gravity);
            if (gravity_z(g_hero.motion.velocity.f) < -(g_frame_time * 50.0f)) {
                gravity_set_z(g_hero.motion.velocity.f, g_hero.motion.velocity.f, -(g_frame_time * 50.0f));
            }
            break;
        /* Falls to their death, tumbling. */
        case HERO_STATE_FATAL_FALL:
            g_hero.item_use_locked = 1;
            ApproachValue(&g_hero.fatal_fall_roll_rate, g_hero.pivot_rot_x_target, g_frame_time_sq * DEG(500));
            ApproachValue(&g_hero.fixed_pivot_rot_y, g_hero.fatal_fall_tumble_target_y, g_frame_time_sq * DEG(500));
            rotate_hero_about_fixed_local_pivot(g_hero.fatal_fall_roll_rate, g_hero.fixed_pivot_rot_y, 0.0f);
            {
                float len;

                len = vector_length_xy(g_hero.motion.velocity.f);
                clamp_vec_length_xy(frame_scale * -0.100000024f * len + len, g_hero.motion.velocity.f,
                                    g_hero.motion.velocity.f);
            }
            add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_hero.fall_state_gravity);
            if (gravity_z(g_hero.motion.velocity.f) < -(g_frame_time * 50.0f)) {
                gravity_set_z(g_hero.motion.velocity.f, g_hero.motion.velocity.f, -(g_frame_time * 50.0f));
            }
            break;
        /* Hovers just above the ground with the Thruster-Pack. */
        case HERO_STATE_THRUSTER_HOVER: {
            float slow_speed;
            float top_speed;
            float step;

            high_up = 1;
            start_hero_voice_slot(4, (int)g_hero.moby, 18);
            if (!(g_hero.ground_distance > 0.7f)) {
                high_up = 0;
            }
            slow_speed = g_frame_time * 4.0f;
            top_speed = g_frame_time * 5.75f;
            if (high_up) {
                top_speed = slow_speed;
            }
            stick_target(g_hero.stick_magnitude * top_speed, 0);
            if (g_hero.stick_magnitude > 0.2f && !(g_controller_state.held & (PAD_L2 | PAD_R2))) {
                turn_to(0, g_frame_scale_sq * 0.027f, g_frame_scale_sq * 0.3f,
                        g_frame_time * DEG(340) * g_hero.stick_magnitude);
            }
            if (g_controller_state.held & (PAD_L2 | PAD_R2)) {
                float keep;

                keep = g_hero.motion.move_yaw;
                g_hero.motion.move_yaw = camera_yaw;
                turn_to(0, g_frame_scale_sq * 0.017f, g_frame_scale_sq * 0.3f, g_frame_time * DEG(270));
                g_hero.motion.move_yaw = keep;
            }
            step = g_frame_time_sq * 7.0f;
            if (g_hero.stick_magnitude < 0.2f) {
                step = g_frame_time_sq * 3.5f;
            }
#if HERO_HAS_ICE
            if (g_hero.on_ice_ground != 0) {
                step = g_frame_time_sq * 3.7f;
                if (g_hero.stick_magnitude < 0.2f) {
                    step = g_frame_time_sq * 1.2f;
                }
            }
#endif
            steer_hero_planar_velocity(step);
            adjust_hero_pose_targets_from_motion();
            clip_hero_velocity_against_probed_surfaces(1);
            if (high_up) {
                gravity_flatten(g_hero.motion.velocity.f, g_hero.motion.velocity.f);
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, slow_speed * 0.72f);
                g_hero.ground_spring_velocity = g_hero.motion.velocity.f[2];
            } else {
                Spring(&g_hero.motion.pos.f[2], g_hero.ground_z.f + 0.17f, &g_hero.ground_spring_velocity,
                       g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.35f, g_frame_time * 2.5f);
            }
        } break;
        /* Falls slowly with the Heli-Pack or the Thruster-Pack. */
        case HERO_STATE_PACK_GLIDE: {
            float top_speed;

            if (hero_slot_item_id(3) == ITEM_HELI_PACK) {
                if (g_hero.voice_slot4 != -1) {
                    VoicePoolRow *e = (VoicePoolRow *)(voice_pool + g_hero.voice_slot4 * 112);

                    if (e->owner == g_hero.moby && e->state != 0) {
                        Sound_StopSlot(g_hero.voice_slot4);
                    }
                }
                g_hero.voice_slot4 = -1;
                start_hero_voice_slot(3, (int)g_hero.moby, 2);
            } else {
                if (g_hero.voice_slot3 != -1) {
                    VoicePoolRow *e = (VoicePoolRow *)(voice_pool + g_hero.voice_slot3 * 112);

                    if (e->owner == g_hero.moby && e->state != 0) {
                        Sound_StopSlot(g_hero.voice_slot3);
                    }
                }
                g_hero.voice_slot3 = -1;
                start_hero_voice_slot(4, (int)g_hero.moby, 18);
            }
            top_speed = g_frame_time * 3.0f;
            if (g_hero.items[3].item_id == ITEM_THRUSTER_PACK) {
                top_speed = g_frame_time * 5.0f;
            }
            stick_target(top_speed, 0);
            turn_to(0, g_frame_scale_sq * 0.025f, g_frame_scale_sq * 0.3f, g_frame_time * DEG(720));
            speed_step(g_frame_time_sq * 15.0f, g_frame_time_sq * 7.0f);
            set_planar_vel(99999.0f);
            adjust_hero_pose_targets_from_motion();
            gravity_flatten(g_hero.motion.velocity.f, g_hero.motion.velocity.f);
            add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, top_speed * 0.72f);
            if (g_hero.motion.pos.f[2] < g_hero.smoothed_ground_z) {
                ApproachValue(&g_hero.smoothed_ground_z, g_hero.motion.pos.f[2], g_frame_time * 4.0f);
            }
            probe_hero_airborne_wall_contact();
        } break;
        /* Every jump: steering in the air, the top of the jump, and what the packs add. */
        case HERO_STATE_JUMP:
        case HERO_STATE_RUN_JUMP:
        case HERO_STATE_PACK_JUMP:
        case HERO_STATE_HIGH_JUMP:
        case HERO_STATE_JUMP_12:
        case HERO_STATE_THRUSTER_JUMP:
        case HERO_STATE_DOUBLE_JUMP:
        case HERO_STATE_HELI_JUMP:
        case HERO_STATE_PACK_LONG_JUMP:
        case HERO_STATE_WALL_JUMP:
        case HERO_STATE_WATER_JUMP:
        case HERO_STATE_LEDGE_JUMP:
        case HERO_STATE_BURN_JUMP:
        case HERO_STATE_CLANK_JUMP:
        case HERO_STATE_CLANK_LEDGE_JUMP:
        case HERO_STATE_GIANT_CLANK_JUMP:
        case HERO_STATE_QUICKSAND_JUMP:
            if (g_hero.state.current == HERO_STATE_LEDGE_JUMP && g_hero.pack_disabled == 0 &&
                g_hero.items[3].item_id == ITEM_THRUSTER_PACK) {
                if (test_hero_animation_frame_window(10.0f)) {
                    play_hero_sound(4, 0);
                }
            }
            if (g_hero.jump_from_ice != 0 && g_hero.on_ice_ground != 0) {
                g_hero.target_speed = g_hero.ground_speed;
            } else {
                if (g_hero.frames_since_landing != 0) {
                    stick_target(g_frame_time * 5.7f, 0);
                }
                stick_target(g_hero.air_stick_speed, 0);
            }
#if HERO_HAS_SWIM
            if (g_hero.state.current == HERO_STATE_WATER_JUMP) {
                if (g_hero.state_timer == scale_ticks(20)) {
                    emit_hero_surface_effect_burst(3, 16, 1);
                    if (level_pool_draw_tiles != 0) {
                        pool_splash(level_pool_draw_tiles, level_pool_draw_count, 0, g_hero.motion.pos.f[0],
                                    g_hero.motion.pos.f[1], 0.4f, 0.35f);
                    }
                }
                if (g_hero.anim_frame >= 4.0f && g_hero.anim_frame <= 7.0f) {
                    emit_hero_randomized_motion_effects(7, BUBBLES_AT_BODY);
                }
            }
#endif
            {
                int t;
                int lim;

                t = g_hero.state_timer;
                lim = g_hero.takeoff_frame;
                if (t == lim) {
                    qcopy(g_hero.takeoff_pos.f, g_hero.motion.pos.f);
                }
                if (g_hero.frames_since_landing != 0 ||
                    (t < lim && g_hero.state.current != HERO_STATE_HIGH_JUMP &&
                     g_hero.state.current != HERO_STATE_PACK_LONG_JUMP && g_hero.state.current != HERO_STATE_JUMP_12 &&
                     g_hero.state.current != HERO_STATE_WALL_JUMP && g_hero.state.current != HERO_STATE_LEDGE_JUMP &&
                     g_hero.state.current != HERO_STATE_CLANK_LEDGE_JUMP)) {
#if HERO_HAS_ICE
                    if (g_hero.jump_from_ice != 0) {
                        update_hero_planar_movement_velocity();
                        if (g_hero.state.current == HERO_STATE_PACK_JUMP) {
                            if (g_hero.state_timer < scale_ticks(10)) {
                                if (g_hero.motion.forward_speed < g_frame_time * 7.0f) {
                                    g_hero.motion.velocity.f[0] +=
                                        FastCos(g_hero.motion.rot.f[2]) * (g_frame_time * 0.7f);
                                    g_hero.motion.velocity.f[1] +=
                                        FastSin(g_hero.motion.rot.f[2]) * (g_frame_time * 0.7f);
                                    qcopy(g_hero.motion.resolved_velocity_xy.f, g_hero.motion.velocity.f);
                                }
                            }
                        }
                    } else
#endif
                    {
                        float keep;

                        turn_to(0, g_frame_scale_sq * 0.015f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(860));
                        keep = g_hero.ground_speed;
                        if (g_hero.frames_since_landing > 1) {
                            g_hero.ground_speed = keep * 0.4f;
                        }
                        set_planar_vel(99999.0f);
                        g_hero.ground_speed = keep;
                        if (g_hero.frames_since_landing != 1) {
                            speed_step(g_hero.air_speed_step_up, g_hero.jump_decel);
                        }
                        if (g_hero.magnet_mode != 0) {
                            g_hero.ground_speed = 0.0f;
                        }
                        if (g_hero.frames_since_landing != 0) {
                            if (g_controller_state_no_direction != 0) {
                                if (g_hero.on_no_walk_moby != 0) {
                                    g_hero.ground_speed = 0.0f;
                                }
                            }
                        }
                        if (g_hero.frames_since_landing != 0) {
                            reduce_and_apply_hero_planar_velocity_addend(g_hero.jump_decel);
                        }
                        build_scaled_hero_move_impulse(0.5f, g_frame_time * 2.0f);
                        if (g_hero.state.current == HERO_STATE_RUN_JUMP &&
                            g_hero.state_timer < g_hero.takeoff_frame + scale_ticks(4)) {
                            add_hero_forward_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                                                    g_frame_time_sq * 16.0f * g_hero.state_timer);
                        }
                        if (g_hero.state.current == HERO_STATE_PACK_JUMP) {
                            if (g_hero.state_timer < scale_ticks(34)) {
                                add_hero_forward_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                                                        g_frame_time_sq * 53.0f * g_hero.state_timer);
                            }
                        }
                        if (g_hero.state_timer < scale_ticks(10) && g_hero.stick_magnitude > 0.2f) {
                            qcopy(vec[0], g_hero.motion.pos.f);
                            add_hero_up_offset(vec[0], vec[0], 0.5f);
                            qcopy(vec[1], vec[0]);
                            vec[1][0] += FastCos(g_hero.motion.rot.f[2]) * 0.85f;
                            vec[1][1] += FastSin(g_hero.motion.rot.f[2]) * 0.85f;
                            if (coll_line(vec[0], vec[1], COLL_MOVES, g_hero.moby, 0)) {
                                g_hero.jump_blocked_ahead = 1;
                            }
                        }
                    }
                } else {
                    hero_move_state_velocity();
#if HERO_HAS_SWIM
                    if (g_hero.state.current == HERO_STATE_WATER_JUMP) {
                        float len;

                        len = vector_length_xy(g_hero.motion.velocity.f);
                        if (len > g_frame_time * 3.7f) {
                            len = g_frame_time * 3.7f;
                        }
                        vec_set_length_xy(g_hero.motion.velocity.f, g_hero.motion.velocity.f, len);
                    }
#endif
                }
            }
            if (g_hero.ground_z.f > g_hero.smoothed_ground_z) {
                g_hero.smoothed_ground_z = g_hero.smoothed_ground_z + g_frame_time * 6.0f;
                if (g_hero.smoothed_ground_z > g_hero.ground_z.f) {
                    g_hero.smoothed_ground_z = g_hero.ground_z.f;
                }
            }
            if (g_hero.motion.pos.f[2] < g_hero.smoothed_ground_z) {
                g_hero.smoothed_ground_z = g_hero.motion.pos.f[2];
            }
            if (g_hero.state_timer > g_hero.takeoff_frame && gravity_z(g_hero.motion.velocity.f) < 0.001f &&
                (g_hero.velocity_keys_active == 0 || g_hero.state_timer > g_hero.velocity_keys_end_frame)) {
                g_hero.past_jump_apex = 1;
                if (g_hero.fall_gravity != 0.0f) {
                    g_hero.jump_gravity = g_hero.fall_gravity;
                }
            }
            if (g_hero.vehicle_mode == 0) {
                adjust_hero_pose_targets_from_motion();
            }
#if HERO_HAS_CLANK
            if (g_hero.vehicle_mode == HERO_AS_CLANK) {
                update_hero_motion_response_parameters();
            }
#endif
            if (g_hero.state.current == HERO_STATE_PACK_LONG_JUMP || g_hero.state.current == HERO_STATE_THRUSTER_JUMP) {
                int late;

                late = g_hero.state_timer > scale_ticks(12);
                update_moby_trail(g_hero.trail.pos[0].f, late * 2);
            }
            if (g_hero.state.current == HERO_STATE_PACK_LONG_JUMP && g_hero.state_timer > scale_ticks(8)) {
                if (g_hero.anim_frame < 28.0f) {
                    int n;

                    transform_hero_local_offset_to_world(vec[0], 0.8f, 0.0f, 0.3f);
                    n = coll_sphere_mobys(vec[0], 0.9f, 0, g_hero.moby, 0);
                    if (n != 0) {
                        int i;

                        FastVecScale(vec[1], g_hero.motion.displacement.f, 7.0f);
                        for (i = 0; i < n; i++) {
                            if (is_crate_moby((int)coll_sphere_moby_hits[i])) {
                                PostHitMessage(coll_sphere_moby_hits[i], (int)g_hero.moby, HIT_FROM_MOBY,
                                               g_hero.motion.pos.f,
                                               vec[1], 1.0f);
                            }
                        }
                    }
                }
            }
#if HERO_HAS_BURNING_GROUND
            if (g_hero.state.current == HERO_STATE_BURN_JUMP && g_hero.past_jump_apex == 0 &&
                g_hero.motion.velocity.f[2] > g_frame_time * 1.5f) {
                emit_hero_timed_effects();
            }
#endif
            hero_integrate_velocity();
            probe_hero_airborne_wall_contact();
            break;
        /* Thrown back by a hit. */
        case HERO_STATE_HURT: {
            float len;
            float dec;

            len = vector_length_xy(g_hero.motion.velocity.f);
            dec = g_frame_time_sq * 4.0f;
            if (g_hero.air_frames.s == 0 && g_hero.state_timer > scale_ticks(10)) {
                dec = g_frame_time_sq * 10.0f;
            }
            len -= dec;
            if (len < 0.0f) {
                len = 0.0f;
            }
            if (g_hero.on_magnet_ground != 0) {
                stop_hero_motion_without_forward_support(3.7f, 0.0f);
            }
            vec_set_length_xy(g_hero.motion.velocity.f, g_hero.motion.velocity.f, len);
            add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, 0.004f);
        } break;
        /* Walks to a place that the game set, and turns the way it asks. */
        case HERO_STATE_APPROACH_TARGET_POSE: {
            float len;
            float k;

            FastVecSub(vec[0], g_hero.target_pose.f, g_hero.motion.pos.f);
            g_hero.motion.move_yaw = fast_atan2(vec[0][0], vec[0][1]);
            len = vector_length_xy(vec[0]);
            if (len > 0.2f) {
                g_hero.stick_magnitude = 1.0f;
                g_hero.motion.move_yaw = fast_atan2(vec[0][0], vec[0][1]);
                g_hero.target_speed = len;
                if (len < hero_speed_steps[0].next_speed) {
                    g_hero.target_speed = hero_speed_steps[0].speed * g_frame_time;
                } else {
                    g_hero.target_speed = hero_speed_steps[1].speed * g_frame_time;
                }
                if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
                    g_hero.target_speed = g_frame_time * 1.5f;
                } else if (g_hero.vehicle_mode == HERO_AS_CLANK) {
                    g_hero.target_speed = g_frame_time * 0.9f;
                }
            } else {
                g_hero.stick_magnitude = 0.5f;
                g_hero.motion.move_yaw = g_hero.target_pose.f[3];
                g_hero.target_speed = 0.0f;
            }
            k = 1.0f;
            if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
                turn_to(0, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.3f, g_frame_time * DEG(320));
            } else if (g_hero.vehicle_mode == HERO_AS_CLANK) {
                turn_to(0, g_frame_scale_sq * 0.03f, g_frame_scale_sq * 0.3f, g_frame_time * DEG(450));
            } else if (g_hero.vehicle_mode == 0) {
                if (g_hero.state.step == STEP_RUNNING) {
                    turn_to(0, g_frame_scale_sq * 0.016f, g_frame_scale_sq * 0.15f, g_frame_time * DEG(570));
                } else {
                    turn_hero_toward_move_direction_with_stick_scale();
                }
            }
            if (g_hero.vehicle_mode == 0) {
                adjust_hero_pose_targets_from_motion();
            }
            speed_step(g_frame_time_sq * 7.5f * k, g_frame_time_sq * 8.5f);
            set_planar_vel(99999.0f);
            if (g_hero.vehicle_mode == 0) {
                clip_hero_velocity_against_probed_surfaces(1);
            }
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.displacement.f,
                                        g_frame_time_sq * 25.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
        } break;
        /* Slows down at that place. */
        case HERO_STATE_BRAKE_AT_TARGET_POSITION: {
            FastVecSub(vec[0], g_hero.target_pose.f, g_hero.motion.pos.f);
            if (FastVecDot(vec[0], g_hero.motion.momentum.f) < 0.0f) {
                clear_vector(g_hero.motion.momentum.f);
            }
            clear_vector(g_hero.motion.velocity.f);
            reduce_and_apply_hero_planar_velocity_addend(g_frame_time_sq * 12.0f);
            clip_hero_velocity_against_probed_surfaces(0);
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.displacement.f,
                                        g_frame_time_sq * 25.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
        } break;
        case HERO_STATE_FIDGET:
        case HERO_STATE_AT_TARGET_POSE:
            clear_vector(g_hero.motion.velocity.f);
            break;
#if HERO_HAS_QUICKSAND
        /* Sinks at 1 per second to a depth of 0.5, plus 0.5 for each jump made, and then at a quarter of that. */
        case HERO_STATE_QUICKSAND_STUCK: {
            clear_vector(g_hero.motion.velocity.f);
            g_hero.motion.velocity.f[2] =
                -((g_hero.sink_jump_count + 1) * 0.5f < g_hero.sink_surface_z - g_hero.motion.pos.f[2]
                      ? g_frame_time * 0.25f
                      : g_frame_time);
        } break;
        case HERO_STATE_DEADLY_GROUND_SINK:
            clear_vector(g_hero.motion.velocity.f);
            g_hero.motion.velocity.f[2] = -g_frame_time;
            break;
#endif
#if HERO_HAS_BURNING_GROUND
        /* Sinks slowly to their death, with particles. */
        case HERO_STATE_BURN_DEATH:
            spawn_hero_radial_particle_burst();
            clear_vector(g_hero.motion.velocity.f);
            g_hero.motion.velocity.f[2] = -g_frame_time;
            break;
#endif
#if HERO_HAS_CLANK
        /* Clank on his own: the same moves, slower and with fewer parts. */
        case HERO_STATE_CLANK_BURN_DEATH:
            clear_vector(g_hero.motion.velocity.f);
            g_hero.motion.velocity.f[2] = -(g_frame_time * 0.35f);
            break;
        case HERO_STATE_CLANK_IDLE:
        case HERO_STATE_CLANK_DYING:
            stop_hero_motion_without_forward_support(3.7f, 0.0f);
            stick_target(1.0f, 0);
            g_hero.target_speed = 0.0f;
            speed_step(0.0f, g_frame_time_sq * 12.6f);
            clear_vector(g_hero.motion.velocity.f);
            clip_hero_velocity_against_probed_surfaces(0);
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                        g_frame_time_sq * 25.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
            break;
        case HERO_STATE_CLANK_ATTACK: {
            HeroAttack *r;

            g_hero.target_speed = 0.0f;
            r = &attack_records[g_hero.attack_record];
            switch (r->swing) {
                case 0:
                    if (g_hero.anim_frame < 5.5f) {
                        g_hero.target_speed = g_frame_time * 3.5f;
                    }
                    break;
                case 1:
                    if (g_hero.anim_frame < 5.5f) {
                        g_hero.target_speed = g_frame_time * 3.5f;
                    }
                    break;
            }
            if (g_hero.anim_changing == 0 && r->hit_start_frame <= g_hero.anim_frame &&
                g_hero.anim_frame <= r->hit_end_frame) {
                int joint;

                joint = 2;
                if (r->swing == 1) {
                    joint = 0;
                }
                moby_point_position(g_hero.moby, joint, vec[1]);
                moby_point_position(g_hero.moby, joint | 1, vec[2]);
                FastVecAdd(vec[0], vec[1], vec[2]);
                FastVecScale(vec[0], vec[0], 0.5f);
                MobySphereHitDirectional((int)g_hero.moby, 0.25f, vec[0], HIT_FROM_MOBY, 1.0f, 1.0f, HIT_KIND_WRENCH,
                                         1, 0);
            }
            ApproachValue(&g_hero.anim_speed, 1.0f, 0.2f);
            if (g_hero.heading_locked != 0 || g_hero.melee_target != 0) {
                if (r->swing == 1 && FastSubRots(g_hero.attack_target_yaw, g_hero.motion.rot.f[2]) > 0.0f) {
                    g_hero.anim_speed = 1.0f / (FastDiffRots(g_hero.attack_target_yaw, g_hero.motion.rot.f[2]) + 1.0f);
                }
                g_hero.motion.move_yaw = g_hero.attack_target_yaw;
                turn_to(0, g_frame_scale_sq * 0.05f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(860));
            } else {
                int ok;

                ok = 1;
                if (r->swing == 1 && g_hero.anim_changing == 0 && g_hero.anim_frame > 7.0f) {
                    ok = 0;
                }
                if (ok) {
                    update_hero_target_heading(5.0f, DEG(45), DEG(45));
                }
            }
            speed_step(g_frame_time_sq * 37.0f, g_frame_time_sq * 28.0f);
            if (g_hero.heading_locked != 0) {
                set_planar_vel(g_hero.attack_target_yaw);
            } else {
                set_planar_vel(99999.0f);
            }
            if (g_hero.air_frames.s != 0) {
                g_hero.motion.velocity.f[2] = g_hero.motion.displacement.f[2] - g_frame_time_sq * 25.0f;
                correct_hero_airborne_wall_velocity();
            } else {
                g_hero.motion.velocity.f[2] -= g_frame_time_sq * 54.0f;
            }
            stop_hero_motion_without_forward_support(3.7f, 0.0f);
        } break;
        case HERO_STATE_CLANK_GLIDE: {
            float top_speed;

            top_speed = g_frame_time * 2.0f;
            stick_target(top_speed, 0);
            turn_to(0, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(500));
            speed_step(g_frame_time_sq * 15.0f, g_frame_time_sq * 7.0f);
            set_planar_vel(99999.0f);
            gravity_flatten(g_hero.motion.velocity.f, g_hero.motion.velocity.f);
            add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, top_speed * 0.72f);
        } break;
        case HERO_STATE_CLANK_SLIP:
            g_hero.motion.move_yaw = g_hero.downhill_yaw;
            g_hero.target_speed = g_frame_time * 5.5f;
            steer_hero_planar_velocity(g_frame_time_sq * 25.0f);
            add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                    g_frame_time_sq * 18.0f);
            break;
        case HERO_STATE_CLANK_FALL:
            stick_target(g_frame_time * 3.0f, 0);
            if (g_hero.move_lock_timer == 0) {
                hero_move_state_velocity();
            }
            add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 12.0f);
            if (g_hero.motion.velocity.f[2] < g_frame_time * -10.0f) {
                g_hero.motion.velocity.f[2] = g_frame_time * -10.0f;
            }
            break;
        case HERO_STATE_CLANK_RUN:
        case HERO_STATE_CLANK_80: {
            float yaw_off;
            float top_speed;
            float accel_scale;
            float turn_scale;

            accel_scale = 1.0f;
            yaw_off = FastDiffRots(g_hero.motion.rot.f[2], g_hero.motion.move_yaw);
            top_speed = g_frame_time * 3.0f;
            stick_target(top_speed, 0);
            accel_scale -= yaw_off * 0.3f;
            turn_scale = g_hero.stick_magnitude + 0.35f;
            if (accel_scale < 0.0f) {
                accel_scale = 0.0f;
            }
            if (g_hero.motion.full_speed < top_speed * 0.5f) {
                turn_to(0, g_frame_scale_sq * 0.035f * turn_scale, g_frame_scale_sq * 0.15f,
                        g_frame_time * DEG(550) * turn_scale);
            } else {
                turn_to(0, g_frame_scale_sq * 0.008f * turn_scale, g_frame_scale_sq * 0.15f,
                        g_frame_time * DEG(570) * turn_scale);
            }
            speed_step(g_frame_time_sq * 7.5f * accel_scale, g_frame_time_sq * 8.5f);
            if (g_hero.run_turning != 0 && g_hero.magnet_mode == 0) {
                set_planar_vel(g_hero.motion.move_yaw);
            } else {
                set_planar_vel(99999.0f);
            }
            clip_hero_velocity_against_probed_surfaces(1);
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                        g_frame_time_sq * 25.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
        } break;
        case HERO_STATE_CLANK_HURT: {
            float len;

            vel = g_hero.motion.velocity.f;
            len = vector_length_xy(vel);
            clamp_vec_length_xy(
                (g_hero.air_frames.s != 0 ? frame_scale * -0.00999999f : frame_scale * -0.07999998f) * len + len,
                g_hero.motion.velocity.f, g_hero.motion.velocity.f);
            g_hero.motion.velocity.f[2] = 0.0f;
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity.f,
                                        g_frame_time_sq * 24.0f);
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, 0.004f);
            }
        } break;
        case HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_PLUS_90:
        case HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_MINUS_90: {
            float a0;
            float a1;

            g_hero.motion.velocity.f[0] = 0.0f;
            g_hero.anim_speed = 1.3f;
            g_hero.motion.velocity.f[1] = 0.0f;
            g_hero.motion.velocity.f[2] = 0.0f;
            qcopy(vec[2], g_hero.motion.pos.f);
            if (g_hero.state.current == HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_PLUS_90) {
                vec[4][0] = FastCos(FastAddRots(g_hero.motion.rot.f[2], DEG(90))) * 0.3f;
                vec[4][1] = FastSin(FastAddRots(g_hero.motion.rot.f[2], DEG(90))) * 0.3f;
                vec[4][2] = 0.0f;
            } else {
                vec[4][0] = FastCos(FastAddRots(g_hero.motion.rot.f[2], -DEG(90))) * 0.3f;
                vec[4][1] = FastSin(FastAddRots(g_hero.motion.rot.f[2], -DEG(90))) * 0.3f;
                vec[4][2] = 0.0f;
            }
            FastVecAdd(vec[3], vec[2], vec[4]);
            check_ledge_grab();
            if (g_hero.ledge_found != 0) {
                qcopy(vec[0], g_hero.ledge_hang_pos.f);
                a0 = FastAddRots(g_hero.ledge_normal_yaw, DEG(180));
                qcopy(g_hero.motion.pos.f, vec[3]);
                check_ledge_grab();
                qcopy(g_hero.motion.pos.f, vec[2]);
                if (g_hero.ledge_found != 0) {
                    qcopy(vec[1], g_hero.ledge_hang_pos.f);
                    a1 = FastAddRots(g_hero.ledge_normal_yaw, DEG(180));
                    if (!(FastDiffRots(a0, a1) > DEG(30))) {
                        float mid;
                        float spd;

                        mid = FastAddRots(FastSubRots(a0, a1) * 0.5f, a0);
                        FastVecAdd(vec[5], vec[0], vec[1]);
                        FastVecScale(vec[5], vec[5], 0.5f);
                        g_hero.motion.move_yaw = mid;
                        turn_to(0, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(360));
                        spd = g_hero.motion.flat_speed;
                        ApproachValue(&spd, g_hero.target_speed * g_frame_time, g_frame_time_sq * 5.0f);
                        FastVecSub(g_hero.motion.velocity.f, vec[5], g_hero.motion.pos.f);
                        vec_scale_to_length(
                            g_hero.motion.velocity.f, g_hero.motion.velocity.f,
                            clank_ledge_shimmy_speeds[truncate_float_to_s32(g_hero.anim_frame)] * 0.5f);
                    }
                }
            }
        } break;
#endif
#if HERO_HAS_GIANT_CLANK
        /* Giant Clank: punches, the charged blast, missiles, and steps that shake the camera and hit what is near. */
        case HERO_STATE_GIANT_CLANK_IDLE:
        case HERO_STATE_GIANT_CLANK_DYING:
            stop_hero_motion_without_forward_support(3.7f, 0.0f);
            stick_target(1.0f, 0);
            g_hero.target_speed = 0.0f;
            speed_step(0.0f, g_frame_time_sq * 12.6f);
            clear_vector(g_hero.motion.velocity.f);
            reduce_and_apply_hero_planar_velocity_addend(g_frame_time_sq * 12.6f);
            clip_hero_velocity_against_probed_surfaces(0);
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                        g_frame_time_sq * 25.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
            break;
        case HERO_STATE_GIANT_CLANK_PUNCH:
            stick_target(1.0f, 0);
            turn_to(0, g_frame_scale_sq * 0.02f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(110));
            g_hero.target_speed = 0.0f;
            clear_vector(g_hero.motion.velocity.f);
            reduce_and_apply_hero_planar_velocity_addend(g_frame_time_sq * 12.6f);
            if (g_hero.anim_changing == 0) {
                int i;
                float rad;

                rad = 2.0f;
                vec[4][0] = FastCos(g_hero.motion.rot.f[2]);
                vec[4][1] = FastSin(g_hero.motion.rot.f[2]);
                vec[4][2] = 0.0f;
                make_hit_descriptor(vec[1], g_hero.moby, HIT_FROM_MOBY | HIT_BREAKS_METAL | HIT_FROM_GIANT_CLANK,
                                    4.0f, vec[4]);
                ((HitInfo *)vec[1])->push.f[2] = 1.0f;
                ((HitInfo *)vec[1])->push.f[3] = HIT_PUSH_MARK;
                ((HitInfo *)vec[1])->kind = HIT_KIND_7;
                ((HitInfo *)vec[1])->strength = 1;
                ((HitInfo *)vec[1])->source_class = g_hero.moby->oclass;
                switch (g_hero.attack_record) {
                    case 0:
                        if (g_hero.anim_frame > 7.0f && g_hero.anim_frame < 14.0f) {
                            moby_point_position(g_hero.moby, 3, vec[0]);
                            coll_sphere_mobys(vec[0], rad, COLL_BOTH_SIDES, g_hero.moby, vec[1]);
                        }
                        break;
                    case 1:
                        if (g_hero.anim_frame > 7.0f && g_hero.anim_frame < 14.0f) {
                            moby_point_position(g_hero.moby, 4, vec[0]);
                            coll_sphere_mobys(vec[0], rad, COLL_BOTH_SIDES, g_hero.moby, vec[1]);
                        }
                        break;
                    case 2:
                        if (g_hero.anim_frame > 14.0f && g_hero.anim_frame < 21.0f) {
                            moby_point_position(g_hero.moby, 3, vec[0]);
                            coll_sphere_mobys(vec[0], rad, COLL_BOTH_SIDES, g_hero.moby, vec[1]);
                            moby_point_position(g_hero.moby, 4, vec[0]);
                            coll_sphere_mobys(vec[0], rad, COLL_BOTH_SIDES, g_hero.moby, vec[1]);
                        }
                        break;
                }
                for (i = 0; i < 3; i++) {
                    transform_hero_polar_offset_to_world(vec[5], 1.8f, FastAddRots(-DEG(45), i * DEG(45)), 1.4f);
                    MobySphereHitDirectional((int)g_hero.moby, 2.2f, vec[5], HIT_FROM_MOBY | HIT_BREAKS_METAL, 40.0f,
                                             1.0f, HIT_KIND_WRENCH, 1, 0);
                }
            }
            switch (g_hero.attack_record) {
                case 0:
                case 1:
                    if (g_hero.anim_changing == 0 && g_hero.anim_frame >= 7.0f && g_hero.anim_frame < 15.0f) {
                        g_hero.target_speed = g_frame_time * 21.0f;
                    }
                    speed_step(g_frame_time_sq * 180.0f, g_frame_time_sq * 140.0f);
                    set_planar_vel(99999.0f);
                    break;
                case 2:
                    if (g_hero.anim_changing == 0 && g_hero.anim_frame >= 11.0f && g_hero.anim_frame < 20.0f) {
                        g_hero.target_speed = g_frame_time * 30.0f;
                    }
                    speed_step(g_frame_time_sq * 150.0f, g_frame_time_sq * 120.0f);
                    set_planar_vel(99999.0f);
                    break;
            }
            clip_hero_velocity_against_probed_surfaces(1);
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                        g_frame_time_sq * 25.0f);
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
            stop_hero_motion_without_forward_support(3.7f, 0.0f);
            break;
        case HERO_STATE_GIANT_CLANK_TRIANGLE_ATTACK:
            g_hero.target_speed = 0.0f;
            speed_step(g_hero.target_speed, g_frame_time_sq * 12.6f);
            clear_vector(g_hero.motion.velocity.f);
            reduce_and_apply_hero_planar_velocity_addend(g_frame_time_sq * 12.6f);
            if (g_hero.anim_changing == 0 && g_hero.anim_frame > 22.0f && g_hero.anim_frame < 55.0f) {
                g_hero.anim_speed = 1.0f;
            } else if (g_hero.anim_changing == 0 && g_hero.anim_frame <= 22.0f) {
                vec_scale_to_length(vec[0], g_hero.rot_matrix, 3.0f);
                vec[0][2] += 5.0f;
                add_vectors(vec[1], vec[0], &moby->pos);
                set_giant_clank_charged_blast_position((int)moby, (char *)vec[0]);
                g_hero.anim_speed = 0.5f;
            }
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                        g_frame_time_sq * 25.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
            break;
        case HERO_STATE_GIANT_CLANK_CIRCLE_ATTACK: {
            g_hero.target_speed = 0.0f;
            speed_step(0.0f, g_frame_time_sq * 12.6f);
            stick_target(1.0f, 0);
            turn_to(0, g_frame_scale_sq * 0.01f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(70));
            clear_vector(g_hero.motion.velocity.f);
            reduce_and_apply_hero_planar_velocity_addend(g_frame_time_sq * 12.6f);
            if (test_hero_animation_frame_window(4.0f)) {
                int i;

                for (i = 0; i < 2; i++) {
                    moby_point_position(g_hero.moby, i + 3, vec[0]);
                    vec[0][0] += FastCos(g_hero.motion.rot.f[2]) * 1.4f;
                    vec[0][1] += FastSin(g_hero.motion.rot.f[2]) * 1.4f;
                    spawn_giant_clank_missile(g_hero.moby, vec[0], g_hero.motion.rot.f[2], 0.0f, 0.5f, 0,
                                              g_hero.motion.rot.f[2], 0.0f);
                }
            }
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                        g_frame_time_sq * 25.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
        } break;
        case HERO_STATE_GIANT_CLANK_FALL: {
            stick_target(g_frame_time * 6.0f, 0);
            qcopy(vec[0], g_hero.motion.pos.f);
            vec[0][2] -= 1.0f;
            MobySphereHitDirectional((int)g_hero.moby, 3.5f, vec[0], HIT_FROM_MOBY | HIT_BREAKS_METAL, 40.0f, 1.0f,
                                     HIT_KIND_WRENCH, 1, 0);
            if (g_hero.move_lock_timer == 0) {
                hero_move_state_velocity();
            }
            add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 12.0f);
            if (g_hero.motion.velocity.f[2] < g_frame_time * -10.0f) {
                g_hero.motion.velocity.f[2] = g_frame_time * -10.0f;
            }
        } break;
        case HERO_STATE_GIANT_CLANK_RUN: {
            float yaw_off;
            float accel_scale;
            float turn_scale;
            float lean;
            int i;

            yaw_off = FastDiffRots(g_hero.motion.rot.f[2], g_hero.motion.move_yaw);
            for (i = 0; i < 3; i++) {
                transform_hero_polar_offset_to_world(vec[0], 1.8f, FastAddRots(-DEG(45), i * DEG(45)), 1.4f);
                MobySphereHitDirectional((int)g_hero.moby, 2.7f, vec[0], HIT_FROM_MOBY | HIT_BREAKS_METAL, 40.0f,
                                         1.0f, HIT_KIND_WRENCH, 1, 0);
            }
            if (test_hero_animation_frame_window(30.0f) || test_hero_animation_frame_window(0.0f)) {
                gCameraLvl.shake[0].amplitude = 0.1f;
                gCameraLvl.shake[0].frames = scale_ticks(20);
            }
            accel_scale = 1.0f;
            stick_target(g_frame_time * 6.0f, 0);
            accel_scale -= yaw_off * 0.3f;
            turn_scale = g_hero.stick_magnitude + 0.35f;
            if (accel_scale < 0.0f) {
                accel_scale = 0.0f;
            }
            turn_to(0, g_frame_scale_sq * 0.021f * turn_scale, g_frame_scale_sq * 0.3f,
                    g_frame_time * DEG(130) * turn_scale);
            speed_step(g_frame_time_sq * 7.5f * accel_scale, g_frame_time_sq * 8.5f);
            lean = g_hero.motion.yaw_error;
            if (lean > 1.7f) {
                lean = 1.7f;
            } else if (lean < -1.7f) {
                lean = -1.7f;
            }
            hero_joint_eases[29].accel = g_frame_scale_sq * 0.01f;
            hero_joint_eases[29].max_speed = g_frame_scale_sq * 0.3f;
            hero_joint_eases[27].accel = g_frame_scale_sq * 0.015f;
            hero_joint_eases[27].max_speed = g_frame_scale_sq * 0.3f;
            hero_joint_eases[CLANK_JOINT_BIG_HEAD].accel = g_frame_scale_sq * 0.02f;
            hero_joint_eases[CLANK_JOINT_BIG_HEAD].max_speed = g_frame_scale_sq * 0.3f;
            hero_joint_eases[27].rot_target.f[0] = -lean * 0.14f;
            hero_joint_eases[27].rot_target.f[2] = lean * 0.25f;
            hero_joint_eases[CLANK_JOINT_BIG_HEAD].rot_target.f[2] = lean * 0.57f;
            if (g_hero.run_turning != 0 && g_hero.magnet_mode == 0) {
                set_planar_vel(g_hero.motion.move_yaw);
            } else {
                set_planar_vel(99999.0f);
            }
            clip_hero_velocity_against_probed_surfaces(1);
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                        g_frame_time_sq * 25.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
        } break;
        case HERO_STATE_GIANT_CLANK_HURT: {
            float len;

            vel = g_hero.motion.velocity.f;
            len = vector_length_xy(vel);
            clamp_vec_length_xy(
                (g_hero.air_frames.s != 0 ? frame_scale * -0.00999999f : frame_scale * -0.07999998f) * len + len,
                g_hero.motion.velocity.f, g_hero.motion.velocity.f);
            g_hero.motion.velocity.f[2] = 0.0f;
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity.f,
                                        g_frame_time_sq * 24.0f);
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, 0.004f);
            }
        } break;
#endif
        /* Disguised with the Hologuise: slower, and with no jumps. */
        case HERO_STATE_HOLOGUISE_IDLE:
        case HERO_STATE_HOLOGUISE_DYING:
        case HERO_STATE_HOLOGUISE_GESTURE:
            stop_hero_motion_without_forward_support(3.7f, 0.0f);
            stick_target(1.0f, 0);
            g_hero.target_speed = 0.0f;
            speed_step(0.0f, g_frame_time_sq * 12.6f);
            clear_vector(g_hero.motion.velocity.f);
            reduce_and_apply_hero_planar_velocity_addend(g_frame_time_sq * 12.6f);
            clip_hero_velocity_against_probed_surfaces(0);
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                        g_frame_time_sq * 25.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
            break;
        case HERO_STATE_HOLOGUISE_SLIP:
            g_hero.motion.move_yaw = g_hero.downhill_yaw;
            g_hero.target_speed = g_frame_time * 5.5f;
            steer_hero_planar_velocity(g_frame_time_sq * 25.0f);
            add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                    g_frame_time_sq * 18.0f);
            break;
        case HERO_STATE_HOLOGUISE_FALL:
            stick_target(g_frame_time * 1.5f, 0);
            if (g_hero.move_lock_timer == 0) {
                hero_move_state_velocity();
            }
            add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 21.0f);
            if (g_hero.motion.velocity.f[2] < g_frame_time * -15.0f) {
                g_hero.motion.velocity.f[2] = g_frame_time * -15.0f;
            }
            break;
        case HERO_STATE_HOLOGUISE_RUN: {
            float yaw_off;
            float accel_scale;
            float turn_scale;

            yaw_off = FastDiffRots(g_hero.motion.rot.f[2], g_hero.motion.move_yaw);
            stick_target(g_frame_time * 1.5f, 0);
            if (g_hero.target_speed < g_frame_time * 1.5f * 0.55f) {
                g_hero.target_speed = g_frame_time * 1.5f * 0.55f;
            }
            accel_scale = 1.0f;
            accel_scale -= yaw_off * 0.3f;
            turn_scale = g_hero.stick_magnitude + 0.35f;
            if (accel_scale < 0.0f) {
                accel_scale = 0.0f;
            }
            turn_to(0, g_frame_scale_sq * 0.035f * turn_scale, g_frame_scale_sq * 0.1f,
                    g_frame_time * DEG(130) * turn_scale);
            speed_step(g_frame_time_sq * 7.5f * accel_scale, g_frame_time_sq * 8.5f);
            if (g_hero.run_turning != 0 && g_hero.magnet_mode == 0) {
                set_planar_vel(g_hero.motion.move_yaw);
            } else {
                set_planar_vel(99999.0f);
            }
            clip_hero_velocity_against_probed_surfaces(1);
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity_z.f,
                                        g_frame_time_sq * 25.0f);
                correct_hero_airborne_wall_velocity();
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, g_frame_time_sq * 54.0f);
            }
        } break;
        case HERO_STATE_HOLOGUISE_HURT: {
            float len;

            vel = g_hero.motion.velocity.f;
            len = vector_length_xy(vel);
            clamp_vec_length_xy(
                (g_hero.air_frames.s != 0 ? frame_scale * -0.00999999f : frame_scale * -0.07999998f) * len + len,
                g_hero.motion.velocity.f, g_hero.motion.velocity.f);
            g_hero.motion.velocity.f[2] = 0.0f;
            if (g_hero.air_frames.s != 0) {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.resolved_velocity.f,
                                        g_frame_time_sq * 24.0f);
            } else {
                add_hero_gravity_offset(g_hero.motion.velocity.f, g_hero.motion.velocity.f, 0.004f);
            }
        } break;
        /* A cutscene moves the hero. */
        case HERO_STATE_CUTSCENE_99:
        case HERO_STATE_CUTSCENE:
            clear_vector(g_hero.motion.velocity.f);
            break;
    }
    if (prev_step != g_hero.state.step) {
        g_hero.step_frames = 0;
    }
    if (prev_anim != moby->next_seq) {
        g_hero.anim_seq_frames = 0;
    }
#undef SWING_ROT
#undef SWING_BASIS
#undef SWING_INV_BASIS
#undef SWING_PUSH
#undef RISE_HIT
#undef RISE_HIT_DIR
