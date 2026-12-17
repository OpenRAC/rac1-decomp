/* Puts the hero into a state: its mode, its camera, its speeds, and its animation when play_anim is set (2: also while
   a cutscene runs). Returns 0 when the state is refused, or when another one starts in its place. */
int HeroEnterMoveState(int state, int play_anim) {
    int old_step;
    Moby *moby;
    int item_select_was_blocked;
    Vec4A dir;
    Vec4A rail_pos;
    /* Dead: only a forced cutscene gets them out of it. */
    if (g_hero.state.control_mode == HERO_MODE_DYING && (state != HERO_STATE_CUTSCENE || play_anim != 2))
        return 0;
    if ((cinematic_mode == 2 || cinematic_mode == 6) && play_anim != 2)
        return 0;
    /* No health left, but still in the air or thrown back: only falling or a way to die may follow. */
    if (g_hero.health.hp == 0 &&
        (g_hero.state.control_mode == HERO_MODE_FALL || g_hero.state.control_mode == HERO_MODE_HURT) &&
        state != HERO_STATE_FALL && state != HERO_STATE_DYING && state != HERO_STATE_CLANK_DYING &&
        state != HERO_STATE_HOLOGUISE_DYING && state != HERO_STATE_GIANT_CLANK_DYING &&
        state != HERO_STATE_FATAL_FALL && state != HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT &&
        state != HERO_STATE_DEATH_DESCENT && state != HERO_STATE_SINK && state != HERO_STATE_DROWN &&
        state != HERO_STATE_DYING_SPEED_LIMITED && state != HERO_STATE_DYING_ZERO_HEALTH)
        return 0;
    old_step = g_hero.state.step;
    moby = g_hero.moby;
    item_select_was_blocked = g_hero.item_select_blocked;
    g_hero.state.prev2 = g_hero.state.prev;
    g_hero.state.prev2_control_mode = g_hero.state.prev_control_mode;
    g_hero.state.prev_timer = g_hero.state_timer;
    g_hero.state.prev = g_hero.state.current;
    g_hero.state.prev_control_mode = g_hero.state.control_mode;
    g_hero.state.current = state;
    g_hero.state.step = 0;
    g_hero.hide_hero = 0;
    g_hero.item_use_locked = 0;
    if (g_hero.vehicle_mode == 0) {
        moby->collision_disable = 0;
        g_hero.tilt_disabled = 0;
        g_hero.item_select_blocked = 0;
        g_hero.unk20B2 = 0;
        g_hero.hide_item = 0;
        g_hero.glow_pulse_level = 0;
        clear_moby_transform_history(&g_hero.trail);
    }
    /* Any other state takes the Hologuise off. */
    if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
        int s = g_hero.state.current;
        if (!(s >= HERO_STATE_HOLOGUISE_IDLE && s <= HERO_STATE_HOLOGUISE_GESTURE) &&
            !(s >= HERO_STATE_APPROACH_TARGET_POSE && s <= HERO_STATE_AT_TARGET_POSE) && s != HERO_STATE_IDLE &&
            s != HERO_STATE_LOOK) {
            exit_hero_vehicle_mode_if_mode_three();
        }
    }
    create_missing_hero_item_slot_animations(g_hero.state.prev, g_hero.state.current);
    g_hero.rand_timer.range = 0;
    switch (state) {
        case HERO_STATE_IDLE:
            g_hero.state.control_mode = HERO_MODE_IDLE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.idle_look_timer = random_int_between(scale_ticks(50), scale_ticks(100));
            clear_hero_idle_rotation_targets();
            if (g_hero.vehicle_mode != 0) {
                set_hero_idle_state_for_vehicle_mode();
                return 1;
            }
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            if (g_hero.on_ice_ground != 0 && vector_length_xy(&g_hero.motion.momentum) > g_frame_time * 0.5f) {
                HeroEnterMoveState(HERO_STATE_RUN_CLEAR_VELOCITY_Z, 1);
                return 0;
            }
            if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                HeroEnterMoveState(HERO_STATE_SLIP, 1);
                return 0;
            }
            g_hero.rand_timer.range = 104;
            if (play_anim) {
                if (hero_idle_sequence(0) == HERO_ANIM_IDLE_HURT) {
                    set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(18));
                } else {
                    set_hero_animation(hero_idle_sequence(0), 0, -1.0f);
                }
            }
            break;
        case HERO_STATE_AT_TARGET_POSE:
            g_hero.state.control_mode = HERO_MODE_IDLE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            clear_u64_value(&g_hero.motion.momentum);
            g_hero.rand_timer.range = 104;
            if (play_anim) {
                if (hero_idle_sequence(0) == HERO_ANIM_IDLE_HURT) {
                    set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(18));
                } else {
                    set_hero_animation(hero_idle_sequence(0), 0, -1.0f);
                }
            }
            break;
        case HERO_STATE_FIDGET_ALT: {
            int blend = scale_ticks(9);
            set_hero_animation(hero_idle_sequence(0), 0, blend);
            if (g_hero.fidget_moby != 0) {
                MobyBlendAnimation(g_hero.fidget_moby, 0, 0, blend);
            }
            break;
        }
        case HERO_STATE_DYING:
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(HERO_ANIM_DYING, 0, scale_ticks(12));
            break;
        case HERO_STATE_DYING_SPEED_LIMITED:
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.health.hp = 0;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            ClampVectorLength(&g_hero.motion.momentum, g_frame_time * 3.5f);
            if (play_anim)
                set_hero_animation(HERO_ANIM_DYING_SPEED_LIMITED, 0, scale_ticks(12));
            break;
        case HERO_STATE_SINK:
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.health.hp = 0;
            g_hero.surface_bob_vel = g_hero.motion.displacement.f[2] * 0.2f;
            g_hero.surface_z = g_hero.water_surface_z - 0.37f;
            if (g_hero.surface_bob_vel < g_frame_time * -7.0f)
                g_hero.surface_bob_vel = g_frame_time * -7.0f;
            g_hero.item_select_blocked = 1;
            g_hero.surface_z_vel = 0;
            g_hero.surface_bob = g_hero.motion.pos.f[2] - g_hero.surface_z;
            if (play_anim)
                set_hero_animation(HERO_ANIM_SINK, 0, scale_ticks(11));
            break;
        case HERO_STATE_SWIM:
            g_hero.state.control_mode = HERO_MODE_SWIM;
            g_hero.camera_id = HERO_CAMERA_SWIM;
            g_hero.item_select_blocked = 1;
            g_hero.drown_sink_speed = 0.0f;
            if (g_hero.state.prev_control_mode == HERO_MODE_WATER_SURFACE) {
                allocate_hero_voice_for_entry(3, 0);
                g_hero.state.step = 1;
            } else {
                g_hero.swim_enter_timer = scale_ticks(45);
            }
            {
                int blend;
                g_hero.rand_timer.range = 104;
                g_hero.swim_enter_frames = 0;
                blend = scale_ticks(12);
                if (play_anim)
                    set_hero_animation(HERO_ANIM_SWIM, 0, blend);
            }
            break;
        case HERO_STATE_HYDRO_PACK_DASH: {
            int blend;
            g_hero.state.control_mode = HERO_MODE_SWIM;
            g_hero.camera_id = HERO_CAMERA_SWIM;
            g_hero.item_select_blocked = 1;
            g_hero.swim_enter_timer = scale_ticks(60);
            if (g_hero.state.prev_control_mode == HERO_MODE_WATER_SURFACE) {
                allocate_hero_voice_for_entry(3, 0);
                g_hero.state.step = 1;
            }
            g_hero.swim_enter_frames = 0;
            g_hero.rand_timer.range = 104;
            blend = scale_ticks(11);
            if (g_hero.state.prev == HERO_STATE_SWIM)
                blend = scale_ticks(15);
            if (play_anim)
                set_hero_animation(HERO_ANIM_HYDRO_PACK_DASH, 0, blend);
            break;
        }
        case HERO_STATE_SWIM_IDLE: {
            int blend;
            g_hero.state.control_mode = HERO_MODE_SWIM;
            g_hero.camera_id = HERO_CAMERA_SWIM;
            g_hero.item_select_blocked = 1;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            g_hero.rand_timer.range = 104;
            blend = scale_ticks(35);
            if (g_hero.state.prev == HERO_STATE_HYDRO_PACK_DASH)
                blend = -2;
            if (play_anim)
                set_hero_animation(HERO_ANIM_SWIM_IDLE, 0, blend);
            break;
        }
        case HERO_STATE_WATER_SURFACE_ENTRY:
            g_hero.state.control_mode = HERO_MODE_WATER_SURFACE;
            g_hero.item_select_blocked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.splash_effect_timer = 0;
            if (g_hero.state.prev_control_mode == HERO_MODE_SWIM) {
                emit_hero_surface_effect_burst(3, 10, 0);
                if (water_patches != 0) {
                    pool_splash(water_patches, water_patch_count, 0, g_hero.motion.pos.f[0], g_hero.motion.pos.f[1],
                                0.4f, 0.3f);
                }
            } else if (g_hero.motion.displacement.f[2] < g_frame_time * -0.5f) {
                int drops = truncate_float_to_s32(absolute_float(g_hero.motion.displacement.f[2]) * 300.0f);
                emit_hero_surface_effect_burst(3, drops < 40 ? drops : 40, 1);
                if (water_patches != 0) {
                    pool_splash(water_patches, water_patch_count, 0, g_hero.motion.pos.f[0], g_hero.motion.pos.f[1],
                                0.5f, -0.4f);
                }
                g_hero.splash_effect_timer = scale_ticks(75);
            }
            g_hero.surface_still_timer = 0;
            if (g_hero.state.prev_control_mode == HERO_MODE_SWIM) {
                if ((float)g_hero.underwater_air < 2500.0f) {
                    queue_hero_sound(8, scale_ticks(30), 0);
                } else if ((float)g_hero.underwater_air < 7500.0f) {
                    queue_hero_sound(7, scale_ticks(27), 0);
                }
                if (g_hero.state.prev_control_mode == HERO_MODE_SWIM) {
                    if ((float)g_hero.underwater_air < 2500.0f) {
                        queue_hero_sound(8, scale_ticks(30), 0);
                    } else if ((float)g_hero.underwater_air < 7500.0f) {
                        queue_hero_sound(7, scale_ticks(40), 0);
                    }
                }
            }
            g_hero.surface_bob_vel = g_hero.motion.displacement.f[2] * 0.37f;
            if (g_hero.surface_bob_vel < g_frame_time * -7.0f)
                g_hero.surface_bob_vel = g_frame_time * -7.0f;
            g_hero.surface_z = g_hero.water_surface_z;
            g_hero.surface_z_vel = 0;
            g_hero.surface_bob = g_hero.motion.pos.f[2] - g_hero.surface_z - -0.12f;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            g_hero.motion.momentum.f[2] = 0.0f;
            ClampVectorLength(&g_hero.motion.momentum, g_frame_time * 5.5f);
            g_hero.rand_timer.range = 104;
            if (play_anim)
                set_hero_animation(HERO_ANIM_WATER_SURFACE_ENTRY, 0, scale_ticks(22));
            break;
        case HERO_STATE_WATER_SURFACE_HURT:
        case HERO_STATE_SWIM_HURT: {
            HitMessage *hit;
            g_hero.state.control_mode = HERO_MODE_HURT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            scale_hero_motion(0.5f);
            g_hero.item_select_blocked = 1;
            qcopy(&g_hero.motion.velocity, &g_hero.motion.displacement);
            hit = MobyGetHitMessage(g_hero.moby, 1, 0);
            if (hit != 0) {
                hero_change_health(truncate_float_to_s32(hit->damage));
            } else {
                hero_change_health(1);
            }
            {
                int t = scale_ticks(77);
                g_hero.invulnerable_frames = t;
                if (play_anim) {
                    if (g_hero.state.current == HERO_STATE_WATER_SURFACE_HURT) {
                        set_hero_animation(HERO_ANIM_WATER_SURFACE_HURT, 3, -3.0f);
                    } else {
                        set_hero_animation(HERO_ANIM_SWIM_HURT, 3, -3.0f);
                    }
                    g_hero.moby->anim_time = hero_anim_blend_curves[g_hero.anim_blend_curve][g_hero.anim_blend_step++];
                }
            }
            break;
        }
        case HERO_STATE_WATER_SURFACE_MOVE:
            g_hero.state.control_mode = HERO_MODE_WATER_SURFACE;
            g_hero.item_select_blocked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.drown_sink_speed = 0.0f;
            g_hero.surface_still_timer = scale_ticks(45);
            g_hero.rand_timer.range = 104;
            if (play_anim)
                set_hero_animation(HERO_ANIM_WATER_SURFACE_MOVE, 0, scale_ticks(17));
            break;
        case HERO_STATE_DROWN:
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.item_select_blocked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.health.hp = 0;
            /* BUG: only the count is under the ifs; the time and the level are always saved. */
            if (g_hero.jump_button_frames > scale_ticks(50))
                COUNT_USE(usage_stats[USAGE_DROWN])
            if (g_hero.swim_cross_tap_count >= 3)
                COUNT_USE(usage_stats[USAGE_DROWN_TAPPING_CROSS]) {
                    qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
                }
            if (play_anim)
                set_hero_animation(HERO_ANIM_DROWN, 0, scale_ticks(10));
            break;
        case HERO_STATE_DYING_ZERO_HEALTH:
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.item_select_blocked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.health.hp = 0;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(HERO_ANIM_DYING_ZERO_HEALTH, 0, scale_ticks(10));
            break;
        case HERO_STATE_HYDRODISPLACER_START:
            g_hero.state.control_mode = HERO_MODE_HYDRODISPLACER;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (play_anim)
                set_hero_animation(HERO_ANIM_HYDRODISPLACER_START, 0, scale_ticks(8));
            break;
        case HERO_STATE_HYDRODISPLACER_USE:
            g_hero.state.control_mode = HERO_MODE_HYDRODISPLACER;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (play_anim)
                set_hero_animation(HERO_ANIM_HYDRODISPLACER_USE, 0, scale_ticks(8));
            break;
        case HERO_STATE_HYDRODISPLACER_END:
            g_hero.state.control_mode = HERO_MODE_HYDRODISPLACER;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (play_anim)
                set_hero_animation(HERO_ANIM_HYDRODISPLACER_END, 0, scale_ticks(8));
            break;
        case HERO_STATE_LOOK: {
            int anim;
            g_hero.state.control_mode = HERO_MODE_IDLE;
            g_hero.camera_id = HERO_CAMERA_LOOK;
            veldin1_look_stat_timer = scale_ticks(60);
            if (g_hero.item_anim_held == 0) {
                anim = hero_idle_sequence(1);
                if (g_hero.moby->prev_seq != anim && play_anim) {
                    set_hero_animation(anim, 0, scale_ticks(18));
                }
            }
            break;
        }
        case HERO_STATE_ITEM_BUTTON_RELEASE_WAIT:
            g_hero.state.control_mode = HERO_MODE_ITEM_RELEASE_WAIT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.displacement);
            set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(10));
            g_hero.item_release_timer = scale_ticks(7);
            break;
        case HERO_STATE_WAIT_FOR_ITEM_RELEASE_THEN_IDLE:
            g_hero.state.control_mode = HERO_MODE_ITEM_RELEASE_WAIT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.displacement);
            set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(5));
            g_hero.item_release_timer = scale_ticks(7);
            break;
        case HERO_STATE_ITEM_BUTTON_HOLD_ANIMATION_WAIT:
            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.ground_speed = vector_length_xy(&g_hero.motion.displacement);
            g_hero.state.step = 0;
            g_hero.run_turning = 0;
            g_hero.run_start_blending = 0;
            set_hero_animation(HERO_ANIM_ITEM_BUTTON_HOLD, 0, scale_ticks(5));
            break;
        case HERO_STATE_RUN:
        case HERO_STATE_RUN_CLEAR_VELOCITY_Z:
        case HERO_STATE_MAGNET_RUN:
        case HERO_STATE_WADE:
            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_hero.state.prev_control_mode != HERO_MODE_JUMP && g_hero.state.prev2_control_mode != HERO_MODE_JUMP) {
                g_hero.ground_speed = vector_length_xy(&g_hero.motion.resolved_velocity);
            }
            if (g_frame_time * 7.0f < g_hero.ground_speed)
                g_hero.ground_speed = g_frame_time * 7.0f;
            g_hero.run_quick_turn = 0;
            stick_target_v(0, 1.0f);
            if (1.5707964f < FastDiffRots(g_hero.motion.rot.f[2], g_hero.motion.move_yaw)) {
                if (g_hero.state.prev_control_mode == HERO_MODE_HURT || g_hero.state.prev == HERO_STATE_STOP ||
                    g_hero.state.prev2 == HERO_STATE_STOP) {
                    g_hero.ground_speed = 0.0f;
                }
            }
            g_hero.rand_timer.range = 104;
            if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                HeroEnterMoveState(HERO_STATE_SLIP, 1);
                return 0;
            }
            if (g_hero.on_ice_ground != 0 || g_hero.state.current == HERO_STATE_RUN_CLEAR_VELOCITY_Z) {
                if (g_frame_time * 7.7f < g_hero.ground_speed)
                    g_hero.ground_speed = g_frame_time * 7.7f;
                g_hero.motion.velocity.f[2] = 0.0f;
                ClampVectorLength(&g_hero.motion.velocity, g_frame_time * 7.7f);
                g_hero.ice_ground_pitch.i = 0;
                g_hero.state.current = HERO_STATE_RUN_CLEAR_VELOCITY_Z;
                set_hero_animation(HERO_ANIM_ICE_RUN, 0, scale_ticks(8));
            } else if (g_hero.wading != 0 || g_hero.state.current == HERO_STATE_WADE) {
                g_hero.state.current = HERO_STATE_WADE;
                set_hero_animation(HERO_ANIM_WADE, 0, scale_ticks(8));
            } else if (g_hero.magnet_mode == 1 || g_hero.state.current == HERO_STATE_MAGNET_RUN) {
                g_hero.state.current = HERO_STATE_MAGNET_RUN;
                set_hero_animation(HERO_ANIM_MAGNET_RUN, 0, scale_ticks(8));
            } else {
                int blend;
                g_hero.state.step = 0;
                g_hero.run_turning = 0;
                g_hero.run_start_blending = 0;
                blend = scale_ticks(8);
                if (g_hero.health.hp == 1)
                    blend = scale_ticks(12);
                if (g_hero.state.prev2 == HERO_STATE_THROW)
                    blend = scale_ticks(15);
                if (g_hero.state.prev2 == HERO_STATE_FALL || g_hero.state.prev2 == HERO_STATE_ITEM_RELEASE_FALL)
                    blend = scale_ticks(18);
                if (g_hero.state.prev2_control_mode == HERO_MODE_JUMP && scale_ticks(5) < g_hero.rail_land_frames)
                    blend = scale_ticks(13);
                if (play_anim) {
                    set_hero_animation(g_hero.state.step + HERO_ANIM_WALK,
                                       ((int *)&hero_run_step_start_frames)[g_hero.state.step], (float)blend);
                }
            }
            break;
        case HERO_STATE_MAGNET_JUMP:
            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (play_anim) {
                if (g_hero.state.prev == HERO_STATE_CROUCH) {
                    set_hero_animation(HERO_ANIM_MAGNET_JUMP, 2, scale_ticks(5));
                } else {
                    set_hero_animation(HERO_ANIM_MAGNET_JUMP, 1, scale_ticks(8));
                }
            }
            break;
        case HERO_STATE_APPROACH_TARGET_POSE:
            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.ground_speed = vector_length_xy(&g_hero.motion.resolved_velocity);
            g_hero.item_use_locked = 1;
            if (g_hero.vehicle_mode == 0)
                cancel_hero_item_animation();
            if (play_anim) {
                if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
                    set_hero_animation(HOLOGUISE_ANIM_RUN, 0, scale_ticks(8));
                } else if (g_hero.vehicle_mode == HERO_AS_CLANK) {
                    set_hero_animation(CLANK_ANIM_RUN, 0, scale_ticks(8));
                } else if (g_hero.vehicle_mode == 0) {
                    set_hero_animation(g_hero.state.step + HERO_ANIM_WALK,
                                       ((int *)&hero_run_step_start_frames)[g_hero.state.step], (float)scale_ticks(8));
                }
            }
            break;
        case HERO_STATE_VOICE_SLOT_CLEANUP_IDLE_EXIT:
            g_hero.state.control_mode = 16;
            g_hero.camera_id = HERO_CAMERA_RAIL;
            g_hero.item_select_blocked = 1;
            FastMemSet(&g_hero.rail_yaw, 0, 32);
            qcopy(&g_hero.motion.momentum, &g_hero.motion.displacement);
            if (play_anim)
                set_hero_animation(100, 0, scale_ticks(15));
            break;
        case HERO_STATE_STOP:
            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            if (g_hero.on_ice_ground != 0) {
                HeroEnterMoveState(HERO_STATE_RUN_CLEAR_VELOCITY_Z, 1);
                return 0;
            }
            if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                HeroEnterMoveState(HERO_STATE_SLIP, 1);
                return 0;
            }
            if (try_start_hero_item_idle_animation())
                return 0;
            if (hero_idle_sequence(0) == HERO_ANIM_IDLE_HURT) {
                if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                    set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(18));
                }
                return 0;
            }
            if (play_anim) {
                float frame = g_hero.anim_frame;
                int anim = HERO_ANIM_STOP;
                if (return_hero_animation_id_unchanged(moby->seq) == HERO_ANIM_WALK + 1 && 3.0f < frame &&
                    frame < 16.0f)
                    anim = HERO_ANIM_STOP_FROM_STEP;
                set_hero_animation(anim, 4, scale_ticks(9));
            }
            break;
        case HERO_STATE_BRAKE_AT_TARGET_POSITION:

            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.ground_speed = gravity_length_xy(g_hero.motion.resolved_velocity.f);
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            if (play_anim) {
                int anim = HERO_ANIM_STOP;
                float frame = g_hero.anim_frame;
                if (return_hero_animation_id_unchanged(moby->seq) == HERO_ANIM_WALK + 1 && 3.0f < frame &&
                    frame < 16.0f)
                    anim = HERO_ANIM_STOP_FROM_STEP;
                set_hero_animation(anim, 4, scale_ticks(9));
            }
            break;
        case HERO_STATE_CROUCH:
            g_hero.state.control_mode = HERO_MODE_CROUCH;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.ground_speed = vector_length_xy(&g_hero.motion.resolved_velocity);
            if (g_frame_time * 7.0f < g_hero.ground_speed)
                g_hero.ground_speed = g_frame_time * 7.0f;
            if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                HeroEnterMoveState(HERO_STATE_SLIP, 1);
                return 0;
            }
            g_hero.rand_timer.range = 104;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            ClampVectorLength(&g_hero.motion.momentum, g_frame_time * 7.0f);
            if (g_frame_time * 3.5f < g_hero.motion.forward_speed)
                allocate_hero_voice_for_entry(12, 0);
            if (play_anim) {
                if (g_hero.moby->seq == hero_idle_sequence(0)) {
                    set_hero_animation(HERO_ANIM_CROUCH, 2, scale_ticks(9));
                } else {
                    set_hero_animation(HERO_ANIM_CROUCH, 2, scale_ticks(14));
                }
                hero_queue_sequence(3, 18);
            }
            break;
        case HERO_STATE_GRAPPLE_TARGET_ENTRY:
            g_hero.state.control_mode = HERO_MODE_GRAPPLE;
            g_hero.camera_id = HERO_CAMERA_SWINGSHOT;
            {COUNT_USE(item_usage[ITEM_SWINGSHOT])} g_hero.motion.move_yaw =
                fast_atan2(g_hero.grapple_target->pos.x - g_hero.motion.pos.f[0],
                           g_hero.grapple_target->pos.y - g_hero.motion.pos.f[1]);
            if (play_anim) {
                set_hero_animation(HERO_ANIM_GRAPPLE_ENTRY, 2, scale_ticks(5));
                hero_queue_sequence(10, 14);
            }
            break;
        case HERO_STATE_APPROACH_TARGET_MOBY:
            g_hero.state.control_mode = HERO_MODE_GRAPPLE;
            g_hero.camera_id = HERO_CAMERA_SWINGSHOT;
            g_hero.grapple_pull_speed = 0.0f;
            g_hero.grapple_pull_ending = 0;
            g_hero.item_use_locked = 1;
            if (play_anim)
                set_hero_animation(HERO_ANIM_GRAPPLE, 1, scale_ticks(10));
            break;
        case HERO_STATE_CONSTRAIN_TO_TARGET_RADIUS:
            g_hero.state.control_mode = HERO_MODE_GRAPPLE;
            g_hero.camera_id = HERO_CAMERA_SWINGSHOT;
            g_hero.item_use_locked = 1;
            g_hero.grapple_pull_speed = 0.0f;
            g_hero.grapple_pull_ending = 0;
            g_hero.tether_radius = fast_vec_dist(&g_hero.motion.pos, &g_hero.grapple_target->pos);
            if (play_anim)
                set_hero_animation(HERO_ANIM_GRAPPLE, 1, scale_ticks(5));
            break;
        case HERO_STATE_GRAPPLE_SWING_ENTRY: {
            SwingTargetVars *target;
            g_hero.state.control_mode = HERO_MODE_GRAPPLE_SWING;
            g_hero.camera_id = HERO_CAMERA_SWINGSHOT;
            {COUNT_USE(item_usage[ITEM_SWINGSHOT])} g_hero.swing_entry_push = 1;
            g_hero.swing_length_vel = 0.0f;
            g_hero.item_use_locked = 1;
            g_hero.swing_target_moby = g_hero.swing_target;
            g_hero.swing_hooked = 0;
            g_hero.swing_anim_dir = 0;
            g_hero.swing_push_speed = 0.0f;
            g_hero.swing_yaw_vel = 0.0f;
            target = (SwingTargetVars *)g_hero.swing_target_moby->pvars;
            g_hero.swing_rest_length = target->length;
            if (target->first_max_speed == g_hero.swing_length_vel) {
                target->unk_14 = target->max_speed;
            } else {
                target->unk_14 = target->first_max_speed;
            }
            g_hero.swing_rope_spring_k = g_frame_scale_sq * 0.025f;
            g_hero.swing_rope_damping = g_frame_scale_sq * 0.33f;
            g_hero.swing_rope_max_speed = g_frame_time * 11.0f;
            clear_u64_value(&g_hero.motion.rot_spring_vel);
            g_hero.grapple_lockout_timer = scale_ticks(40);
            if (target->rope_spring != 0.0f)
                g_hero.swing_rope_spring_k = target->rope_spring;
            if (target->rope_damping != 0.0f)
                g_hero.swing_rope_damping = target->rope_damping;
            if (target->rope_max_speed != 0.0f)
                g_hero.swing_rope_max_speed = target->rope_max_speed;
            g_hero.swing_yaw = fast_atan2(g_hero.swing_target_moby->pos.x - g_hero.motion.pos.f[0],
                                          g_hero.swing_target_moby->pos.y - g_hero.motion.pos.f[1]);
            g_hero.swing_length = fast_vec_dist(&g_hero.motion.pos, &g_hero.swing_target_moby->pos);
            g_hero.swing_gravity = g_frame_time_sq * 27.0f;
            if (g_hero.state.prev_control_mode == HERO_MODE_JUMP) {
                g_hero.swing_gravity = g_hero.jump_gravity;
            } else if (g_hero.state.prev_control_mode == HERO_MODE_FALL) {
                g_hero.swing_gravity = g_hero.fall_state_gravity;
            }
            if (play_anim) {
                set_hero_animation(HERO_ANIM_SWING, 0, scale_ticks(11));
                g_hero.anim_speed = 0.7f;
            }
            break;
        }
        case HERO_STATE_ITEM_RELEASE_FALL:
            g_hero.state.control_mode = HERO_MODE_FALL;
            g_hero.camera_id = HERO_CAMERA_SWINGSHOT;
            clear_u64_value(&g_hero.motion.rot_spring_vel);
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(HERO_ANIM_FALL, 0, scale_ticks(15));
            break;
        case HERO_STATE_RISE_THEN_FALL_WITH_AIRBORNE_HIT_QUERY:
            g_hero.state.control_mode = 11;
            g_hero.rise_fall_target_frame = 39.0f;
            g_hero.camera_id = HERO_CAMERA_JUMP;
            g_hero.past_apex = 0.0f;
            g_hero.rise_fall_land_frames = 0;
            g_hero.rise_fall_gravity = g_frame_time_sq * 100.0f;
            if (play_anim)
                set_hero_animation(HERO_ANIM_RISE, 0, scale_ticks(6));
            break;
        case HERO_STATE_GRIND: {
            int segment;
            float frac;
            float start;
            g_hero.state.control_mode = HERO_MODE_GRIND;
            g_hero.camera_id = HERO_CAMERA_RAIL;
            g_hero.rand_timer.range = 104;
            g_hero.grind_direction = 1;
            g_hero.grind_yaw_offset = -1.5707964f;
            g_hero.rail_off_frames = 0;
            g_hero.grind_anim_variant = 0;
            if (g_hero.state.prev_control_mode != HERO_MODE_GRIND) {
                g_hero.grind_slope_speed.i = 0;
                g_hero.grind_pose = -1;
                g_hero.grind_base_speed = 0.0f;
            }
            start = g_hero.rail_seg_frac;
            segment = g_hero.rail_segment;
            frac = start;
            g_hero.grind_hook_flying = 0;
            g_hero.rail_gap_ahead = 0;
            g_hero.rail_gap_reached = 0;
            g_hero.rail_jump_queued = 0;
            sample_path(g_hero.rail_spline, &rail_pos, &segment, &frac, g_hero.rail_spline_loops, 1.0f);
            FastVecSub(&dir, &rail_pos, &g_hero.motion.pos);
            if (0.001f < FastVecLength(&dir)) {
                vec_scale_to_length(&dir, &dir, 1.0f);
                if (g_hero.state.prev_control_mode != HERO_MODE_GRIND) {
                    g_hero.grind_base_speed = FastVecDot(&g_hero.motion.displacement, &dir);
                }
            }
            if (g_hero.grind_look_moby != 0) {
                if (1.5707964f < FastDiffRots(fast_atan2(g_hero.grind_look_moby->pos.x - g_hero.motion.pos.f[0],
                                                         g_hero.grind_look_moby->pos.y - g_hero.motion.pos.f[1]),
                                              FastAddRots(g_hero.grind_yaw_offset, fast_atan2(dir.x, dir.y)))) {
                    g_hero.grind_yaw_offset = 1.5707964f;
                    g_hero.grind_anim_variant = 1;
                }
            }
            if (play_anim) {
                set_hero_animation(g_hero.grind_anim_variant + HERO_ANIM_GRIND, 0, scale_ticks(6));
            }
            break;
        }
        case HERO_STATE_FOLLOW_PATH: {
            int segment;
            float frac;
            float start;
            g_hero.state.control_mode = HERO_MODE_FOLLOW_PATH;
            g_hero.camera_id = HERO_CAMERA_RAIL;
            g_hero.item_select_blocked = 1;
            g_hero.rand_timer.range = 104;
            g_hero.follow_path_end_frames = 0;
            g_hero.follow_path_offset.i = 0;
            start = g_hero.rail_candidate_frac;
            segment = g_hero.follow_path_segment;
            frac = start;
            sample_path(g_hero.follow_path_spline, &rail_pos, &segment, &frac, g_hero.rail_candidate_kind, 1.0f);
            FastVecSub(&dir, &rail_pos, &g_hero.motion.pos);
            if (0.001f < FastVecLength(&dir)) {
                vec_scale_to_length(&dir, &dir, 1.0f);
                g_hero.follow_path_speed = FastVecDot(&g_hero.motion.displacement, &dir);
            }
            g_hero.follow_path_speed = g_hero.follow_path_speed * 0.5f;
            if (g_hero.follow_path_speed < 0.0f)
                g_hero.follow_path_speed = 0.0f;
            set_hero_animation(HERO_ANIM_FOLLOW_PATH, 0, scale_ticks(8));
            break;
        }
        case HERO_STATE_LEDGE_HANG_ENTRY:
            g_hero.state.control_mode = HERO_MODE_LEDGE;
            g_hero.camera_id = HERO_CAMERA_LEDGE;
            g_hero.ledge_pull_gravity = g_frame_time_sq * 24.0f;
            g_hero.ledge_smoothed_z = g_hero.motion.pos.f[2];
            if (g_hero.state.prev_control_mode == HERO_MODE_JUMP) {
                g_hero.ledge_pull_gravity = g_hero.jump_gravity;
                g_hero.ledge_smoothed_z = g_hero.smoothed_ground_z;
            }
            g_hero.item_select_blocked = 1;
            if (play_anim) {
                if (g_frame_time * 3.5f < g_hero.motion.flat_speed) {
                    set_hero_animation(HERO_ANIM_LEDGE_HANG_ENTRY, 0, scale_ticks(9));
                } else {
                    set_hero_animation(HERO_ANIM_LEDGE_HANG_ENTRY, 1, scale_ticks(9) + 2);
                }
            }
            break;
        case HERO_STATE_LEDGE_HANG:
            g_hero.state.control_mode = HERO_MODE_LEDGE;
            g_hero.camera_id = HERO_CAMERA_LEDGE;
            g_hero.item_select_blocked = 1;
            g_hero.rand_timer.range = 104;
            if (play_anim)
                set_hero_animation(HERO_ANIM_LEDGE_HANG, 0, scale_ticks(6));
            break;
        case HERO_STATE_LEDGE_SHIMMY_POSITIVE_YAW:
            g_hero.state.control_mode = HERO_MODE_LEDGE;
            g_hero.camera_id = HERO_CAMERA_LEDGE;
            g_hero.item_select_blocked = 1;
            if (play_anim)
                set_hero_animation(HERO_ANIM_LEDGE_SHIMMY_POSITIVE_YAW, 0, scale_ticks(6));
            break;
        case HERO_STATE_LEDGE_SHIMMY_NEGATIVE_YAW:
            g_hero.state.control_mode = HERO_MODE_LEDGE;
            g_hero.camera_id = HERO_CAMERA_LEDGE;
            g_hero.item_select_blocked = 1;
            if (play_anim)
                set_hero_animation(HERO_ANIM_LEDGE_SHIMMY_NEGATIVE_YAW, 0, scale_ticks(6));
            break;
        case HERO_STATE_SLIP:
            g_hero.state.control_mode = HERO_MODE_FALL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(HERO_ANIM_FALL, 0, scale_ticks(12));
            break;
        case HERO_STATE_FALL:
        case HERO_STATE_FATAL_FALL:
            g_hero.state.control_mode = HERO_MODE_FALL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.fall_state_gravity = g_frame_time_sq * 24.0f;
            g_hero.stickless_decel = g_frame_time_sq * 7.0f;
            if (g_hero.state.current == HERO_STATE_FATAL_FALL) {
                if (g_hero.vehicle_mode == 0) {
                    g_hero.health.unk22B2 = allocate_hero_voice_for_entry(23, 32);
                }
                g_hero.pivot_rot_x_target = randf_sym(g_frame_time * 3.1415927f, g_frame_time * 4.3633232f);
                g_hero.fatal_fall_tumble_target_y = randf_sym(g_frame_time * 3.1415927f, g_frame_time * 4.3633232f);
            }
            g_hero.rand_timer.range = 104;
            g_hero.state.step = 0;
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim) {
                if (g_hero.vehicle_mode == HERO_AS_CLANK) {
                    set_hero_animation(CLANK_ANIM_FALL, 0, scale_ticks(8));
                    return 1;
                }
                if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
                    set_hero_animation(HOLOGUISE_ANIM_FALL, 0, scale_ticks(8));
                    return 1;
                }
                if (1.75f < g_hero.ground_distance) {
                    set_hero_animation(HERO_ANIM_FALL, 0, scale_ticks(12));
                    g_hero.state.step = 1;
                } else {
                    set_hero_animation(HERO_ANIM_FALL_LOW, 0, scale_ticks(10));
                }
            }
            break;
        case HERO_STATE_THRUSTER_HOVER: {
            int t81 = -2;
            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.hover_active = 1;
            g_hero.rand_timer.range = 104;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_frame_time * 4.5f < g_hero.motion.speed_xy) {
                scale_hero_motion(g_frame_time * 4.5f / g_hero.motion.speed_xy);
            }
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim) {
                set_hero_animation(HERO_ANIM_PACK_GLIDE, 0, t81);
            }
            break;
        }
        case HERO_STATE_PACK_GLIDE: {
            int t8 = -2;
            g_hero.state.control_mode = HERO_MODE_LAND;
            g_hero.rand_timer.range = 104;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_frame_time * 4.5f < g_hero.motion.speed_xy) {
                scale_hero_motion(g_frame_time * 4.5f / g_hero.motion.speed_xy);
            }
            qcopy(&g_hero.motion.velocity, &g_hero.motion.displacement);
            if (play_anim) {
                set_hero_animation(HERO_ANIM_PACK_GLIDE, 0, t8);
            }
            break;
        }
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
        case HERO_STATE_GRIND_JUMP:
        case HERO_STATE_GRIND_RAIL_TRANSFER:
        case HERO_STATE_SINK_JUMP:
        case HERO_STATE_CLANK_JUMP:
        case HERO_STATE_CLANK_LEDGE_JUMP:
        case HERO_STATE_GIANT_CLANK_JUMP:
        case HERO_STATE_JUMP_FROM_RESPAWN_WAIT:
            if (g_hero.jump_lock_timer != 0) {
                g_hero.state.current = g_hero.state.prev;
                g_hero.state.step = old_step;
                g_hero.state_timer = g_hero.state.prev_timer;
                return 0;
            }
            g_hero.state.control_mode = HERO_MODE_JUMP;
            if (state >= HERO_STATE_GRIND_JUMP && state <= HERO_STATE_GRIND_RAIL_TRANSFER) {
                g_hero.camera_id = HERO_CAMERA_RAIL;
            } else {
                g_hero.camera_id = HERO_CAMERA_JUMP;
            }
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (g_hero.state.current != HERO_STATE_WATER_JUMP) {
                if (g_hero.base_condition != 0 && g_hero.motion.pos.f[2] < g_hero.water_surface_z + 0.5f) {
                    emit_hero_surface_effect_burst(3, 16, 0);
                }
            }
            if (g_hero.state.current == HERO_STATE_JUMP_FROM_RESPAWN_WAIT)
                allocate_hero_voice_for_entry(10, 0);
            g_hero.smoothed_ground_z = g_hero.motion.pos.f[2];
            g_hero.jump_gravity = g_frame_time_sq * 29.7f;
            g_hero.velocity_key = -1;
            g_hero.air_speed_step_up = g_frame_time_sq * 20.0f;
            g_hero.jump_decel = g_frame_time_sq * 11.0f;
            g_hero.jump_from_ice = g_hero.on_ice_ground;
            g_hero.past_jump_apex = 0;
            g_hero.rail_land_frames = 0;
            g_hero.jump_push = 0.0f;
            g_hero.jump_push_total = 0.0f;
            g_hero.velocity_keys_active = 0;
            g_hero.fall_start_distance = 2.5f;
            g_hero.jump_blocked_ahead = 0;
            g_hero.jump_allows_items = 0;
            g_hero.can_chain_high_jump = 0;
            g_hero.can_double_jump = 0;
            g_hero.jump_max_frames = scale_ticks(80);
            g_hero.fall_delay_frames = scale_ticks(70);
            g_hero.glide_min_frames = 0;
            g_hero.jump_anim_retime_scale = 0.5f;
            g_hero.air_stick_speed = g_frame_time * 5.7f;
            g_hero.air_turn_rate = g_frame_time * 15.0098314f;
            g_hero.fall_gravity = 0.0f;
            g_hero.wall_jump_used = 0;
            if (g_hero.state.current == HERO_STATE_JUMP) {
                g_hero.jump_height = 1.47f;
                g_hero.takeoff_frame = scale_ticks(5);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 30.0f;
                g_hero.jump_land_anim_frame = 12.0f;
                g_hero.jump_height_max = 2.62f;
                g_hero.jump_height_start = 1.47f;
                g_hero.jump_rise_frames = scale_ticks(15);
                g_hero.jump_allows_items = 1;
                g_hero.can_chain_high_jump = 1;
                g_hero.can_double_jump = 1;
                g_hero.fall_gravity = g_hero.jump_gravity * 1.17f;
            } else if (g_hero.state.current == HERO_STATE_WATER_JUMP) {
                g_hero.jump_height = 0.1f;
                g_hero.takeoff_frame = scale_ticks(2);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 28.0f;
                g_hero.jump_land_anim_frame = 14.0f;
                g_hero.jump_height_max = 0.2f;
                g_hero.jump_height_start = 0.1f;
                g_hero.jump_rise_frames = scale_ticks(10);
                if (g_hero.water_depth < 1.25f) {
                    g_hero.takeoff_frame = scale_ticks(15);
                    g_hero.jump_height_start = 1.95f;
                    g_hero.jump_height_max = 1.98f;
                    g_hero.jump_height = 1.95f;
                } else {
                    gravity_set_z(g_hero.motion.velocity.f, g_hero.motion.velocity.f, 0.0f);
                    g_hero.velocity_keys_active = 1;
                    g_hero.velocity_keys_start_frame = scale_ticks(2);
                    g_hero.velocity_keys_end_frame = scale_ticks(35) + g_hero.velocity_keys_start_frame;
                    g_hero.keyed_move_target_frame = 0.0f;
                    g_hero.keyed_apex_anim_frame = 18.0f;
                    g_hero.keyed_anim_target_frame = scale_ticks(40);
                    g_hero.velocity_keys = hero_state_12_jump_velocity_keys;
                }
                g_hero.item_select_blocked = 1;
            } else if (g_hero.state.current == HERO_STATE_SINK_JUMP) {
                g_hero.jump_height = 5.5f;
                g_hero.takeoff_frame = scale_ticks(5);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 26.0f;
                g_hero.jump_land_anim_frame = 13.0f;
                g_hero.jump_height_max = 5.55f;
                g_hero.jump_height_start = 5.5f;
                g_hero.jump_rise_frames = scale_ticks(2);
                g_hero.jump_max_frames = scale_ticks(120);
                hero_change_health(1);
                if (g_current_level_index == LEVEL_ORXON) {
                    HeroEnterMoveState(HERO_STATE_DEATH_DESCENT, 1);
                    return 0;
                }
                if (g_current_level_index != LEVEL_BLARG) {
                    if (g_hero.state.prev == HERO_STATE_SINK_JUMP || g_hero.state.prev2 == HERO_STATE_SINK_JUMP ||
                        g_hero.health.hp == 0) {
                        g_hero.sink_jump_count++;
                        if (g_hero.sink_jump_count >= 2 || g_hero.health.hp == 0) {
                            HeroEnterMoveState(HERO_STATE_DEATH_DESCENT, 1);
                            return 0;
                        }
                    } else {
                        g_hero.sink_jump_count = 0;
                    }
                }
                g_hero.fall_delay_frames = scale_ticks(150);
                g_hero.jump_gravity = g_frame_time_sq * 15.0f;
                g_hero.foot_smoke_timer = scale_ticks(5);
                g_hero.foot_spark_timer = scale_ticks(4);
            } else if (g_hero.state.current == HERO_STATE_JUMP_FROM_RESPAWN_WAIT) {
                float v;
                g_hero.state.control_mode = HERO_MODE_RESPAWN_WAIT;
                if (g_hero.motion.pos.f[2] < g_hero.sink_surface_z) {
                    v = g_hero.sink_surface_z - g_hero.motion.pos.f[2];
                } else {
                    v = g_hero.fall_gravity;
                }
                g_hero.jump_height = v + 1.7f;
                g_hero.takeoff_frame = scale_ticks(5);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 30.0f;
                g_hero.jump_land_anim_frame = 12.0f;
                g_hero.jump_height_max = v + 1.75f;
                g_hero.jump_height_start = v + 1.7f;
                g_hero.jump_rise_frames = scale_ticks(19);
            } else if (g_hero.state.current == HERO_STATE_GRIND_JUMP) {
                g_hero.jump_height = 2.4f;
                g_hero.takeoff_frame = scale_ticks(5);
                g_hero.jump_capsule_bottom = 0.8f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 28.0f;
                g_hero.jump_land_anim_frame = 14.0f;
                g_hero.jump_height_max = 2.45f;
                g_hero.jump_height_start = 2.4f;
                g_hero.jump_rise_frames = scale_ticks(17);
                g_hero.jump_gravity = g_frame_time_sq * 27.0f;
                g_hero.state.control_mode = HERO_MODE_GRIND;
                g_hero.rail_gap_jump = 0;
                if (g_hero.selector_5 != 0) {
                    float h = 4.7f;
                    g_hero.jump_height += h;
                    g_hero.jump_height_start += h;
                    g_hero.jump_height_max += h;
                    g_hero.jump_gravity = g_frame_time_sq * 14.0f;
                    dir = (Vec4A){331.0f, 104.0f, 145.0f};
                    if (fast_vec_dist(&g_hero.motion.pos, &dir) < 10.0f) {
                        h = 0.7f;
                        g_hero.jump_height += h;
                        g_hero.jump_height_start += h;
                        g_hero.jump_height_max += h;
                    }
                }
            } else if (g_hero.state.current == HERO_STATE_GRIND_RAIL_TRANSFER) {
                g_hero.jump_height = 2.5f;
                g_hero.takeoff_frame = scale_ticks(2);
                g_hero.jump_capsule_bottom = 0.8f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 31.0f;
                g_hero.jump_land_anim_frame = 14.0f;
                g_hero.jump_height_max = 2.55f;
                g_hero.jump_height_start = 2.5f;
                g_hero.jump_rise_frames = scale_ticks(10);
                g_hero.jump_gravity = g_frame_time_sq * 24.0f;
                g_hero.state.control_mode = HERO_MODE_GRIND;
                g_hero.rail_gap_jump = 0;
            } else if (g_hero.state.current == HERO_STATE_RUN_JUMP) {
                g_hero.jump_height = 1.0f;
                g_hero.takeoff_frame = scale_ticks(5);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 29.0f;
                g_hero.jump_land_anim_frame = 11.0f;
                g_hero.jump_height_max = 2.7f;
                g_hero.jump_height_start = 1.0f;
                g_hero.jump_rise_frames = scale_ticks(15);
                g_hero.air_stick_speed = g_frame_time * 5.7f;
                g_hero.jump_allows_items = 1;
                g_hero.can_chain_high_jump = 1;
                g_hero.can_double_jump = 1;
            } else if (g_hero.state.current == HERO_STATE_GIANT_CLANK_JUMP) {
                g_hero.jump_height = 4.2f;
                g_hero.takeoff_frame = scale_ticks(19);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 17.0f;
                g_hero.target_anim_frame = 22.0f;
                g_hero.jump_land_anim_frame = 40.0f;
                g_hero.jump_height_max = 4.3f;
                g_hero.jump_height_start = 4.2f;
                g_hero.jump_rise_frames = scale_ticks(15);
                g_hero.jump_gravity = g_frame_time_sq * 30.0f;
                g_hero.air_turn_rate = g_frame_time * 4.3633232f;
                g_hero.fall_gravity = g_frame_time_sq * 50.0f;
                g_hero.jump_anim_retime_scale = 2.0f;
                g_hero.air_stick_speed = g_frame_time * 4.0f;
            } else if (g_hero.state.current == HERO_STATE_CLANK_JUMP) {
                g_hero.jump_height = 1.3f;
                g_hero.takeoff_frame = scale_ticks(5);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 27.0f;
                g_hero.jump_land_anim_frame = 27.0f;
                g_hero.jump_height_max = 1.35f;
                g_hero.jump_height_start = 1.3f;
                g_hero.jump_rise_frames = scale_ticks(14);
                g_hero.jump_gravity = g_frame_time_sq * 25.0f;
                g_hero.air_stick_speed = g_frame_time * 2.0f;
                g_hero.jump_decel = g_frame_time_sq * 50.0f;
            } else if (g_hero.state.current == HERO_STATE_PACK_JUMP) {
                g_hero.jump_height = 1.9f;
                g_hero.takeoff_frame = scale_ticks(5);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 29.0f;
                g_hero.jump_land_anim_frame = 10.0f;
                g_hero.jump_height_max = 1.95f;
                g_hero.jump_height_start = 1.9f;
                g_hero.jump_rise_frames = scale_ticks(14);
                g_hero.can_chain_high_jump = 1;
                g_hero.jump_gravity = g_frame_time_sq * 11.0f;
                g_hero.jump_max_frames = scale_ticks(120);
                g_hero.fall_delay_frames = scale_ticks(90);
                g_hero.glide_min_frames = scale_ticks(70);
            } else if (g_hero.state.current == HERO_STATE_PACK_LONG_JUMP) {

                g_hero.jump_height = 1.5f;
                g_hero.takeoff_frame = scale_ticks(5);
                g_hero.jump_capsule_bottom = 0.8f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 30.0f;
                g_hero.jump_land_anim_frame = 11.0f;
                g_hero.jump_height_max = 1.55f;
                g_hero.jump_height_start = 1.5f;
                g_hero.jump_rise_frames = scale_ticks(1);
                g_hero.jump_height = 0.4f;
                g_hero.jump_height_start = 0.4f;
                g_hero.jump_height_max = 0.9f;
                initialize_moby_transform_history((int)g_hero.moby, &g_hero.trail);
                create_moby_transform_history_entry(&g_hero.trail, 40, 2);
                create_moby_transform_history_entry(&g_hero.trail, 20, 4);
                create_moby_transform_history_entry(&g_hero.trail, 10, 6);
                g_hero.can_chain_high_jump = 1;
                g_hero.long_jump_speed = g_frame_time * 11.5f;
                if (1.4f < g_hero.ground_distance)
                    g_hero.long_jump_speed = g_frame_time * 5.7f;
                g_hero.jump_gravity = g_frame_time_sq * 8.5f;
                g_hero.air_speed_step_up = g_frame_time_sq * 44.0f;
                g_hero.jump_decel = g_frame_time_sq * 50.0f;
            } else if (g_hero.state.current == HERO_STATE_LEDGE_JUMP) {
                g_hero.jump_height = 2.0f;
                g_hero.takeoff_frame = scale_ticks(10);
                g_hero.jump_capsule_bottom = 0.85f;
                g_hero.apex_anim_frame = 20.0f;
                g_hero.target_anim_frame = 29.0f;
                g_hero.jump_land_anim_frame = 19.0f;
                g_hero.jump_height_max = 2.05f;
                g_hero.jump_height_start = 2.0f;
                g_hero.jump_rise_frames = scale_ticks(1);
                g_hero.jump_anim_retime_scale = 1.0f;
                g_hero.jump_gravity = g_frame_time_sq * 25.0f;
                g_hero.ledge_jump_speed = 0.0f;
                g_hero.item_select_blocked = 1;
                g_hero.can_chain_high_jump = 1;
            } else if (g_hero.state.current == HERO_STATE_CLANK_LEDGE_JUMP) {
                g_hero.jump_height = 1.55f;
                g_hero.takeoff_frame = scale_ticks(13);
                g_hero.jump_capsule_bottom = 0.85f;
                g_hero.apex_anim_frame = 10.0f;
                g_hero.target_anim_frame = 18.0f;
                g_hero.jump_land_anim_frame = 18.0f;
                g_hero.jump_height_max = 1.59f;
                g_hero.jump_height_start = 1.55f;
                g_hero.jump_rise_frames = scale_ticks(1);
                g_hero.jump_gravity = g_frame_time_sq * 28.0f;
                g_hero.ledge_jump_speed = 0.0f;
            } else if (g_hero.state.current == HERO_STATE_WALL_JUMP) {
                g_hero.jump_height = 3.3f;
                g_hero.takeoff_frame = scale_ticks(9);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 12.0f;
                g_hero.target_anim_frame = 20.0f;
                g_hero.jump_land_anim_frame = 10.0f;
                g_hero.jump_height_max = 3.35f;
                g_hero.jump_height_start = 3.3f;
                g_hero.jump_rise_frames = scale_ticks(12);
                g_hero.fall_delay_frames = scale_ticks(80);
                g_hero.jump_gravity = g_frame_time_sq * 29.0f;
                qcopy(&g_hero.wall_jump_plane, &g_hero.wall_plane);
                g_hero.wall_jump_used = 1;
                g_hero.item_select_blocked = 1;
                g_hero.jump_allows_items = 1;
            } else if (g_hero.state.current == HERO_STATE_THRUSTER_JUMP) {

                g_hero.jump_height = 0.1f;
                g_hero.takeoff_frame = scale_ticks(9);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 26.0f;
                g_hero.target_anim_frame = 38.0f;
                g_hero.jump_land_anim_frame = 18.0f;
                g_hero.jump_height_max = 0.2f;
                g_hero.jump_height_start = 0.1f;
                g_hero.jump_rise_frames = scale_ticks(14);
                g_hero.fall_start_distance = 4.5f;
                g_hero.jump_max_frames = scale_ticks(120);
                g_hero.air_stick_speed = g_frame_time * 1.9f;
                initialize_moby_transform_history((int)g_hero.moby, &g_hero.trail);
                create_moby_transform_history_entry(&g_hero.trail, 40, 3);
                create_moby_transform_history_entry(&g_hero.trail, 20, 5);
                g_hero.velocity_keys_active = 1;
                g_hero.velocity_keys_start_frame = scale_ticks(9);
                g_hero.velocity_keys_end_frame = scale_ticks(35) + g_hero.velocity_keys_start_frame;
                g_hero.keyed_apex_anim_frame = 26.0f;
                g_hero.keyed_move_target_frame = 0.0f;
                g_hero.keyed_anim_target_frame = scale_ticks(45);
                g_hero.velocity_keys = hero_state_d_jump_velocity_keys;
                g_hero.can_chain_high_jump = 1;
            } else if (g_hero.state.current == HERO_STATE_HELI_JUMP) {
                g_hero.jump_height = 1.9f;
                g_hero.takeoff_frame = scale_ticks(9);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 50.0f;
                g_hero.target_anim_frame = 64.0f;
                g_hero.jump_land_anim_frame = 28.0f;
                g_hero.jump_height_max = 1.95f;
                g_hero.jump_height_start = 1.9f;
                g_hero.jump_rise_frames = scale_ticks(5);
                g_hero.fall_start_distance = 4.5f;
                g_hero.jump_max_frames = scale_ticks(130);
                g_hero.air_stick_speed = g_frame_time * 3.3f;
                g_hero.glide_min_frames = scale_ticks(85);
                g_hero.ledge_probe_cooldown = scale_ticks(70);
                g_hero.velocity_keys_active = 1;
                if (pal_mode != 0) {
                    g_hero.velocity_keys_start_frame = scale_ticks(34);
                } else {
                    g_hero.velocity_keys_start_frame = scale_ticks(35);
                }
                g_hero.velocity_keys_end_frame = scale_ticks(36) + g_hero.velocity_keys_start_frame;
                g_hero.keyed_move_target_frame = 29.0f;
                g_hero.keyed_apex_anim_frame = 50.0f;
                g_hero.keyed_anim_target_frame = scale_ticks(86);
                g_hero.velocity_keys = (HeroVelocityKey *)&hero_state_f_jump_velocity_keys;
                g_hero.can_chain_high_jump = 1;
            } else if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP) {
                float v = 0.7f;
                if (g_hero.ground_distance < 2.0f)
                    v = (2.5f - g_hero.ground_distance) * 0.5f + 0.7f;
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 32.0f;
                g_hero.target_anim_frame = 43.0f;
                g_hero.jump_land_anim_frame = 19.0f;
                g_hero.jump_height_max = v + 0.05f;
                g_hero.jump_height = v;
                g_hero.jump_height_start = v;
                g_hero.takeoff_frame = -1;
                g_hero.jump_rise_frames = scale_ticks(14);
                g_hero.jump_anim_retime_scale = 1.0f;
                g_hero.air_stick_speed = g_frame_time * 3.5f;
                g_hero.glide_min_frames = scale_ticks(30);
            } else if (g_hero.state.current == HERO_STATE_HIGH_JUMP) {
                g_hero.jump_height = 3.2f;
                g_hero.takeoff_frame = scale_ticks(5);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 31.0f;
                g_hero.jump_land_anim_frame = 24.0f;
                g_hero.jump_height_max = 3.25f;
                g_hero.jump_height_start = 3.2f;
                g_hero.jump_rise_frames = scale_ticks(14);
                g_hero.fall_start_distance = 4.5f;
                g_hero.fall_delay_frames = scale_ticks(50);
                g_hero.jump_anim_retime_scale = 1.0f;
                g_hero.takeoff_yaw = get_hero_yaw_history(scale_ticks(10));
                g_hero.high_jump_dir = stick_direction_vs_facing();
                g_hero.high_jump_drift_yaw = g_hero.motion.move_yaw;
                if (g_frame_time * 1.5f < g_hero.motion.flat_speed) {
                    g_hero.air_target_speed = g_hero.motion.flat_speed;
                } else {
                    g_hero.air_target_speed = 0.0f;
                }
                g_hero.jump_allows_items = 1;
                g_hero.can_chain_high_jump = 1;
                g_hero.high_jump_drift_speed = 0.0f;
            }
            if (g_hero.fall_start_distance == 0.0f)
                g_hero.fall_start_distance = g_hero.jump_height * 1.5f;
            if (play_anim) {
                if (g_hero.state.current == HERO_STATE_JUMP) {
                    set_hero_animation(HERO_ANIM_JUMP, 0, scale_ticks(5));
                } else if (g_hero.state.current == HERO_STATE_WATER_JUMP) {
                    set_hero_animation(HERO_ANIM_WATER_JUMP, 1, -1.0f);
                } else if (g_hero.state.current == HERO_STATE_SINK_JUMP) {
                    set_hero_animation(HERO_ANIM_SINK_JUMP, 0, scale_ticks(4));
                } else if (g_hero.state.current == HERO_STATE_JUMP_FROM_RESPAWN_WAIT) {
                    set_hero_animation(HERO_ANIM_JUMP, 0, scale_ticks(5));
                } else if (g_hero.state.current == HERO_STATE_GRIND_JUMP) {
                    set_hero_animation(HERO_ANIM_GRIND_JUMP, 4, scale_ticks(5));
                } else if (g_hero.state.current == HERO_STATE_GRIND_RAIL_TRANSFER) {
                    int anim = HERO_ANIM_RAIL_TRANSFER;
                    if (1.5707964f < FastDiffRots(g_hero.motion.rot.f[2],
                                                  fast_atan2(g_hero.rail_point.f[0] - g_hero.prev_rail_point.f[0],
                                                             g_hero.rail_point.f[1] - g_hero.prev_rail_point.f[1])))
                        anim = HERO_ANIM_RAIL_TRANSFER_BACK;
                    set_hero_animation(anim, 0, scale_ticks(5));
                } else if (g_hero.state.current == HERO_STATE_RUN_JUMP) {
                    int anim = HERO_ANIM_RUN_JUMP;
                    int frame = truncate_float_to_s32(g_hero.anim_frame);
                    if (return_hero_animation_id_unchanged(moby->seq) == HERO_ANIM_WALK + 1)
                        anim = hero_run_jump_anim_ids[frame];
                    set_hero_animation(anim, 0, scale_ticks(5));
                } else if (g_hero.state.current == HERO_STATE_GIANT_CLANK_JUMP) {
                    set_hero_animation(GIANT_CLANK_ANIM_JUMP, 0, scale_ticks(8));
                } else if (g_hero.state.current == HERO_STATE_CLANK_JUMP) {
                    set_hero_animation(CLANK_ANIM_JUMP, 5, scale_ticks(5));
                } else if (g_hero.state.current == HERO_STATE_PACK_JUMP) {
                    set_hero_animation(HERO_ANIM_PACK_JUMP, 0, scale_ticks(5));
                } else if (g_hero.state.current == HERO_STATE_PACK_LONG_JUMP) {
                    if (g_hero.state.prev_control_mode == HERO_MODE_JUMP ||
                        (g_hero.state.prev == HERO_STATE_CROUCH && scale_ticks(7) > g_hero.state_timer)) {
                        set_hero_animation(HERO_ANIM_PACK_LONG_JUMP, 0, scale_ticks(8));
                        g_hero.takeoff_frame += scale_ticks(3);
                    } else {
                        set_hero_animation(HERO_ANIM_PACK_LONG_JUMP, 0, scale_ticks(5));
                    }
                } else if (g_hero.state.current == HERO_STATE_LEDGE_JUMP) {
                    set_hero_animation(HERO_ANIM_LEDGE_JUMP, 0, scale_ticks(4));
                } else if (g_hero.state.current == HERO_STATE_CLANK_LEDGE_JUMP) {
                    set_hero_animation(CLANK_ANIM_LEDGE_JUMP, 0, scale_ticks(4));
                } else if (g_hero.state.current == HERO_STATE_WALL_JUMP) {
                    set_hero_animation(HERO_ANIM_WALL_JUMP, 2, scale_ticks(7));
                } else if (g_hero.state.current == HERO_STATE_THRUSTER_JUMP) {
                    set_hero_animation(HERO_ANIM_THRUSTER_JUMP, 0, scale_ticks(5));
                } else if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP) {
                    set_hero_animation(HERO_ANIM_DOUBLE_JUMP, 3, scale_ticks(7));
                    g_hero.anim_speed = frame_scale * 0.8f;
                } else if (g_hero.state.current == HERO_STATE_HELI_JUMP) {
                    set_hero_animation(HERO_ANIM_JUMP_15, 0, scale_ticks(5));
                } else if (g_hero.state.current == HERO_STATE_HIGH_JUMP) {
                    int anim;
                    if (g_hero.high_jump_dir == 2)
                        g_hero.high_jump_dir = 0;
                    anim = g_hero.high_jump_dir + HERO_ANIM_HIGH_JUMP;
                    if (draw_map51[1] != 0) {
                        if (anim == HERO_ANIM_HIGH_JUMP) {
                            anim = HERO_ANIM_HIGH_JUMP + 1;
                        } else if (anim == HERO_ANIM_HIGH_JUMP + 1) {
                            anim = HERO_ANIM_HIGH_JUMP;
                        }
                    }
                    if (g_hero.state.prev_control_mode == HERO_MODE_JUMP) {
                        set_hero_animation(anim, 1, scale_ticks(4));
                        g_hero.takeoff_frame = scale_ticks(1);
                    } else {
                        set_hero_animation(anim, 0, scale_ticks(5));
                    }
                }
            }
            break;
        case HERO_STATE_WRENCH_COMBO:
        case HERO_STATE_WRENCH_SLAM:
        case HERO_STATE_CROUCH_SWING:
        case HERO_STATE_HELD_ITEM_ATTACK:
        case HERO_STATE_THROW:
        case HERO_STATE_CLANK_ATTACK:
            g_hero.state.control_mode = HERO_MODE_ATTACK;
            g_hero.speed_scale = 1.0f;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.heading_locked = 0;
            g_hero.melee_target = 0;
            g_hero.wrench_hit_latch = 0;
            switch (g_hero.state.current) {
                case HERO_STATE_WRENCH_SLAM:
                    COUNT_USE(usage_stats[USAGE_WRENCH_SLAM])
                    g_hero.camera_id = HERO_CAMERA_JUMP;
                    g_hero.attack_record = 4;
                    g_hero.saved_item[0] = 0;
                    update_hero_target_heading(8.0f, 1.0471976f, -1.0f);
                    g_hero.slam_descending = 0.0f;
                    g_hero.items[0].timer = 10;
                    if (play_anim) {
                        Moby *wrench;
                        int blend = scale_ticks(11);
                        if (g_hero.state.prev == HERO_STATE_HIGH_JUMP && scale_ticks(42) > g_hero.state.prev_timer)
                            blend = scale_ticks(17);
                        set_hero_animation(HERO_ANIM_WRENCH_SLAM, 4, blend);
                        wrench = (Moby *)hero_slot_moby(0);
                        if (is_wrench_moby(wrench))
                            MobyBlendAnimation(wrench, 10, 4, blend + 2);
                    }
                    break;
                case HERO_STATE_CROUCH_SWING:
                    COUNT_USE(usage_stats[USAGE_CROUCH_SWING])
                    COUNT_USE(item_usage[37])
                    g_hero.attack_record = 3;
                    g_hero.saved_item[0] = 0;
                    update_hero_target_heading(14.0f, 0.5235988f, -1.0f);
                    g_hero.crouch_swing_flip = g_hero.crouch_swing_flip == 0;
                    if (play_anim) {
                        int blend = scale_ticks(10);
                        if (g_hero.moby->prev_seq == HERO_ANIM_CROUCH_SWING)
                            blend = scale_ticks(3);
                        if (g_hero.state.prev == HERO_STATE_LOOK)
                            blend = scale_ticks(17);
                        set_hero_animation(HERO_ANIM_CROUCH_SWING, 0, blend);
                        hero_queue_sequence(6, 21);
                    }
                    break;
                case HERO_STATE_HELD_ITEM_ATTACK:
                    if (g_hero.items[0].moby == 0)
                        break;
                    if (play_anim) {
                        set_hero_animation(HERO_ANIM_HELD_ITEM_ATTACK, 4, -1.0f);
                        MobyBlendAnimation(g_hero.items[0].moby, 3, 4, -1);
                    }
                    update_hero_target_heading(11.0f, 0.87266463f, -1.0f);
                    break;
                case HERO_STATE_WRENCH_COMBO: {
                    HeroAttack *attack;
                    int swing;
                    COUNT_USE(item_usage[ITEM_WRENCH])
                    attack = &attack_records[g_hero.attack_record];
                    g_hero.saved_item[0] = 0;
                    swing = 0;
                    if (g_hero.state.prev_control_mode == HERO_MODE_ATTACK && attack->kind == 0 &&
                        g_hero.anim_frame < (float)attack->chain_frame) {
                        swing = (attack->swing + 1) % 3;
                    }
                    g_hero.attack_record = swing;
                    update_hero_target_heading(5.0f, 0.7853982f, 0.7853982f);
                    if (play_anim) {
                        Moby *wrench;
                        int start_frame = 0;
                        int blend;
                        if (swing == 0) {
                            blend = scale_ticks(5);
                        } else if (swing == 1) {
                            start_frame = 2;
                            blend = scale_ticks(7);
                        } else {
                            start_frame = 4;
                            blend = scale_ticks(7);
                        }
                        if (g_hero.heading_locked != 0 && swing < 2) {
                            blend += truncate_float_to_s32(
                                FastDiffRots(g_hero.attack_target_yaw, g_hero.motion.rot.f[2]) * 1.5f);
                        }
                        start_frame = start_frame / 2;
                        set_hero_animation(swing + HERO_ANIM_WRENCH_COMBO, start_frame, blend);
                        wrench = (Moby *)hero_slot_moby(0);
                        if (is_wrench_moby(wrench))
                            MobyBlendAnimation(wrench, swing + 3, start_frame, blend);
                    }
                    break;
                }
                case HERO_STATE_CLANK_ATTACK: {
                    HeroAttack *attack = &attack_records[g_hero.attack_record];
                    int swing = 0;
                    if ((g_hero.state.prev_control_mode == HERO_MODE_ATTACK ||
                         (g_hero.state.prev2_control_mode == HERO_MODE_ATTACK &&
                          (unsigned int)(g_hero.moby->prev_seq - CLANK_ANIM_ATTACK) < 2)) &&
                        attack->kind == 0 && g_hero.anim_frame < (float)attack->chain_frame) {
                        swing = (attack->swing + 1) % 2;
                    }
                    g_hero.attack_record = swing + 7;
                    update_hero_target_heading(5.0f, 0.7853982f, 0.7853982f);
                    if (play_anim) {
                        int blend;
                        if (swing == 0) {
                            blend = scale_ticks(5);
                        } else {
                            blend = scale_ticks(5);
                        }
                        set_hero_animation(swing + CLANK_ANIM_ATTACK, 1, blend);
                    }
                    break;
                }
                case HERO_STATE_THROW:
                    if (play_anim)
                        set_hero_animation(HERO_ANIM_THROW, 7, scale_ticks(9));
                    if (g_hero.items[0].item_id == ITEM_BOMB_GLOVE && g_hero.throw_target != 0) {
                        g_hero.heading_locked = 1;
                        g_hero.attack_target_yaw = fast_atan2(g_hero.throw_target->pos.x - g_hero.motion.pos.f[0],
                                                              g_hero.throw_target->pos.y - g_hero.motion.pos.f[1]);
                    }
                    break;
            }
            break;
        case HERO_STATE_MAGNET_ATTACK:
            g_hero.state.control_mode = HERO_MODE_ATTACK;
            g_hero.wrench_hit_latch = 0;
            if (g_hero.state.prev == HERO_STATE_MAGNET_ATTACK) {
                int next = 5;
                if (attack_records[g_hero.attack_record].swing == 0)
                    next = 6;
                g_hero.attack_record = next;
            } else {
                g_hero.attack_record = 5;
            }
            {
                int swing = attack_records[g_hero.attack_record].swing;
                if (play_anim) {
                    Moby *wrench;
                    int start_frame = swing == 0;
                    int blend = scale_ticks(5);
                    set_hero_animation(swing + HERO_ANIM_MAGNET_ATTACK, start_frame, blend);
                    wrench = (Moby *)hero_slot_moby(0);
                    if (is_wrench_moby(wrench))
                        MobyBlendAnimation(wrench, swing + 0xC, start_frame, blend);
                }
            }
            break;
        case HERO_STATE_GRIND_ATTACK:
            g_hero.state.control_mode = HERO_MODE_GRIND;
            g_hero.wrench_hit_latch = 0;
            if (g_hero.state.prev == HERO_STATE_GRIND_ATTACK) {
                g_hero.attack_record = g_hero.attack_record == 0;
            } else {
                g_hero.attack_record = 0;
            }
            if (play_anim) {
                Moby *wrench;
                int blend = scale_ticks(4);
                set_hero_animation(g_hero.attack_record + HERO_ANIM_GRIND_ATTACK, 0, blend);
                wrench = (Moby *)hero_slot_moby(0);
                if (is_wrench_moby(wrench))
                    MobyBlendAnimation(wrench, g_hero.attack_record + 0xC, 0, blend);
            }
            break;
        case HERO_STATE_ATTACK_BOUNCE:
            g_hero.state.control_mode = HERO_MODE_PUSHBACK;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.ground_speed = g_frame_time * 9.0f;
            if (play_anim) {
                Moby *wrench;
                HeroAttack *attack = &attack_records[g_hero.attack_record];
                int swing = attack->swing;
                int blend;
                if (attack->kind == 1)
                    swing = 2;
                blend = scale_ticks(5);
                set_hero_animation(swing + HERO_ANIM_ATTACK_BOUNCE, 5, blend);
                wrench = (Moby *)hero_slot_moby(0);
                if (is_wrench_moby(wrench))
                    MobyBlendAnimation(wrench, swing + 7, 5, blend);
            }
            break;
        case HERO_STATE_WALL_BONK:
            g_hero.state.control_mode = HERO_MODE_PUSHBACK;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.pushback_yaw = FastAddRots(g_hero.motion.rot.f[2], 3.1415927f);
            g_hero.ground_speed = g_frame_time * 9.0f;
            if (play_anim)
                set_hero_animation(HERO_ANIM_WALL_BONK, 5, scale_ticks(8));
            break;
        case HERO_STATE_HURT: {
            HitMessage *hit;
            g_hero.state.control_mode = HERO_MODE_HURT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            scale_hero_motion(0.5f);
            g_hero.hurt_glow_timer = scale_ticks(45);
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            ClampVectorLength(&g_hero.motion.velocity, g_frame_time * 7.0f);
            hit = MobyGetHitMessage(g_hero.moby, 1, 0);
            if (hit != 0) {
                hero_change_health(truncate_float_to_s32(hit->damage));
            } else {
                hero_change_health(1);
            }
            g_hero.invulnerable_frames = scale_ticks(77);
            if (play_anim) {
                set_hero_animation(HERO_ANIM_HURT, 3, -3.0f);
                g_hero.moby->anim_time = hero_anim_blend_curves[g_hero.anim_blend_curve][g_hero.anim_blend_step++];
            }
            break;
        }
        case HERO_STATE_WAIT_FOR_JUMP_OR_RESPAWN:
            if (g_hero.state.prev == HERO_STATE_JUMP_FROM_RESPAWN_WAIT ||
                (g_hero.state.prev2 == HERO_STATE_JUMP_FROM_RESPAWN_WAIT &&
                 g_hero.state.prev_control_mode != HERO_MODE_IDLE && g_hero.state.prev != HERO_STATE_JUMP)) {
                g_hero.sink_jump_count++;
            } else {
                g_hero.sink_jump_count = 0;
            }
            g_hero.state.control_mode = HERO_MODE_RESPAWN_WAIT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            allocate_hero_voice_for_entry(9, 0);
            g_hero.rand_timer.range = 104;
            g_hero.target_speed = 0.0f;
            g_hero.ground_speed = 0.0f;
            if (play_anim)
                set_hero_animation(HERO_ANIM_RESPAWN_WAIT, 0, scale_ticks(8));
            break;
        case HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT:
            g_hero.state.control_mode = HERO_MODE_RESPAWN_WAIT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_current_level_index == LEVEL_QUARTU)
                spawn_hero_radial_particle_burst();
            g_hero.collision_off_frames = 10000;
            allocate_hero_voice_for_entry(9, 0);
            g_hero.rand_timer.range = 104;
            if (play_anim)
                set_hero_animation(HERO_ANIM_RESPAWN_WAIT, 0, scale_ticks(8));
            break;
        case HERO_STATE_DEATH_DESCENT:
            if (g_current_level_index == LEVEL_BLARG) {
                int c0;
                int c1;
                int c2;
                HeroEnterMoveState(HERO_STATE_DYING, 1);
                g_hero.color_fade_active = 1;
                get_moby_color(g_hero.moby, &c0, &c1, &c2);
                g_hero.tint_color = (c2 << 16) | ((c1 << 8) | 0x80000000) | c0;
                return 0;
            }
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.health.hp = 0;
            g_hero.collision_off_frames = 10000;
            g_hero.sink_surface_z = g_hero.ground_z.f;
            allocate_hero_voice_for_entry(9, 0);
            if (play_anim)
                set_hero_animation(HERO_ANIM_RESPAWN_WAIT, 0, scale_ticks(8));
            break;
        case HERO_STATE_CLANK_SINK_DEATH: {
            Moby *ratchet;
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.health.hp = 0;
            g_hero.collision_off_frames = 10000;
            g_hero.sink_surface_z = g_hero.ground_z.f;
            ratchet = g_hero.own_moby;
            qcopy(&ratchet->pos, &g_hero.motion.pos);
            Moby_PlaySound(9, 0, (int)ratchet);
            if (play_anim)
                set_hero_animation(CLANK_ANIM_SINK_DEATH, 0, scale_ticks(8));
            break;
        }
        case HERO_STATE_CLANK_IDLE:
            g_hero.state.control_mode = HERO_MODE_IDLE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                HeroEnterMoveState(HERO_STATE_CLANK_SLIP, 1);
                return 0;
            }
            if (play_anim)
                set_hero_animation(CLANK_ANIM_IDLE, 0, scale_ticks(9));
            break;
        case HERO_STATE_CLANK_LAND:
            g_hero.state.control_mode = HERO_MODE_LAND;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_frame_time * 4.5f < g_hero.motion.speed_xy) {
                scale_hero_motion(g_frame_time * 4.5f / g_hero.motion.speed_xy);
            }
            qcopy(&g_hero.motion.velocity, &g_hero.motion.displacement);
            if (play_anim)
                set_hero_animation(CLANK_ANIM_LAND, 0, scale_ticks(12));
            break;
        case HERO_STATE_CLANK_FALL:
            g_hero.state.control_mode = HERO_MODE_FALL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.stickless_decel = g_frame_time_sq * 7.0f;
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(CLANK_ANIM_FALL, 0, scale_ticks(8));
            break;
        case HERO_STATE_CLANK_SLIP:
            g_hero.state.control_mode = HERO_MODE_FALL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(CLANK_ANIM_FALL, 0, scale_ticks(12));
            break;
        case HERO_STATE_CLANK_HURT:
            g_hero.state.control_mode = HERO_MODE_HURT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            scale_hero_motion(0.5f);
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            ClampVectorLength(&g_hero.motion.velocity, g_frame_time * 5.0f);
            hero_change_health(1);
            g_hero.hurt_glow_timer = scale_ticks(45);
            g_hero.invulnerable_frames = scale_ticks(50);
            if (play_anim) {
                set_hero_animation(CLANK_ANIM_HURT, 3, -3.0f);
                g_hero.moby->anim_time = hero_anim_blend_curves[g_hero.anim_blend_curve][g_hero.anim_blend_step++];
            }
            break;
        case HERO_STATE_CLANK_RUN:
            if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                HeroEnterMoveState(HERO_STATE_CLANK_SLIP, 1);
                return 0;
            }
            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.ground_speed = vector_length_xy(&g_hero.motion.resolved_velocity);
            if (g_hero.state.prev == HERO_STATE_STOP)
                g_hero.ground_speed = 0.0f;
            if (g_hero.state.prev_control_mode == HERO_MODE_IDLE)
                g_hero.ground_speed = vector_length_xy(&g_hero.motion.momentum);
            g_hero.run_turning = 0;
            if (play_anim)
                set_hero_animation(CLANK_ANIM_RUN, 0, scale_ticks(8));
            break;
        case HERO_STATE_CLANK_DYING:
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.health.hp = 0;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(CLANK_ANIM_DYING, 0, scale_ticks(12));
            break;
        case HERO_STATE_CLANK_LEDGE_HANG_ENTRY:
            g_hero.state.control_mode = HERO_MODE_LEDGE;
            g_hero.camera_id = HERO_CAMERA_LEDGE;
            g_hero.ledge_pull_gravity = g_frame_time_sq * 12.0f;
            g_hero.ledge_smoothed_z = g_hero.motion.pos.f[2];
            if (g_hero.state.prev_control_mode == HERO_MODE_JUMP) {
                g_hero.ledge_pull_gravity = g_hero.jump_gravity;
                g_hero.ledge_smoothed_z = g_hero.smoothed_ground_z;
            }
            if (play_anim)
                set_hero_animation(CLANK_ANIM_LEDGE_HANG_ENTRY, 18, scale_ticks(7) + 2);
            break;
        case HERO_STATE_CLANK_LEDGE_HANG:
            g_hero.state.control_mode = HERO_MODE_LEDGE;
            g_hero.camera_id = HERO_CAMERA_LEDGE;
            if (play_anim)
                set_hero_animation(CLANK_ANIM_LEDGE_HANG, 0, scale_ticks(6));
            break;
        case HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_PLUS_90:
            g_hero.state.control_mode = HERO_MODE_LEDGE;
            g_hero.camera_id = HERO_CAMERA_LEDGE;
            if (play_anim)
                set_hero_animation(CLANK_ANIM_LEDGE_SHIMMY_YAW_PLUS_90, 0, scale_ticks(6));
            break;
        case HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_MINUS_90:
            g_hero.state.control_mode = HERO_MODE_LEDGE;
            g_hero.camera_id = HERO_CAMERA_LEDGE;
            if (play_anim)
                set_hero_animation(CLANK_ANIM_LEDGE_SHIMMY_YAW_MINUS_90, 0, scale_ticks(6));
            break;
        case HERO_STATE_GIANT_CLANK_IDLE:
            g_hero.state.control_mode = HERO_MODE_IDLE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (play_anim)
                set_hero_animation(GIANT_CLANK_ANIM_IDLE, 0, scale_ticks(15));
            break;
        case HERO_STATE_GIANT_CLANK_PUNCH:
            g_hero.state.control_mode = HERO_MODE_ATTACK;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_hero.state.prev == HERO_STATE_GIANT_CLANK_PUNCH ||
                (g_hero.state.prev2 == HERO_STATE_GIANT_CLANK_PUNCH && scale_ticks(10) > g_hero.state.prev_timer)) {
                g_hero.attack_record = (g_hero.attack_record + 1) % 3;
            } else {
                g_hero.attack_record = 0;
            }
            {
                int blend = scale_ticks(7);
                if (g_hero.state.prev == HERO_STATE_GIANT_CLANK_PUNCH)
                    blend = scale_ticks(13);
                if (play_anim)
                    set_hero_animation(g_hero.attack_record + GIANT_CLANK_ANIM_PUNCH, 1, blend);
            }
            break;
        case HERO_STATE_GIANT_CLANK_TRIANGLE_ATTACK:
            g_hero.state.control_mode = HERO_MODE_ATTACK;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (play_anim)
                set_hero_animation(GIANT_CLANK_ANIM_TRIANGLE_ATTACK, 0, scale_ticks(8));
            break;
        case HERO_STATE_GIANT_CLANK_CIRCLE_ATTACK:
            g_hero.state.control_mode = HERO_MODE_ATTACK;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (play_anim)
                set_hero_animation(GIANT_CLANK_ANIM_CIRCLE_ATTACK, 0, scale_ticks(8));
            break;
        case HERO_STATE_GIANT_CLANK_FALL:
            g_hero.state.control_mode = HERO_MODE_FALL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.fall_state_gravity = g_frame_time_sq * 24.0f;
            g_hero.stickless_decel = g_frame_time_sq * 7.0f;
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim) {
                if (2.5f < g_hero.ground_distance) {
                    set_hero_animation(GIANT_CLANK_ANIM_FALL, 0, scale_ticks(8));
                } else {
                    set_hero_animation(GIANT_CLANK_ANIM_IDLE, 0, scale_ticks(11));
                }
            }
            break;
        case HERO_STATE_GIANT_CLANK_RUN:
            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.ground_speed = vector_length_xy(&g_hero.motion.resolved_velocity);
            g_hero.run_turning = 0;
            if (play_anim)
                set_hero_animation(GIANT_CLANK_ANIM_RUN, 18, scale_ticks(8));
            break;
        case HERO_STATE_GIANT_CLANK_DYING:
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(GIANT_CLANK_ANIM_DYING, 0, scale_ticks(12));
            break;
        case HERO_STATE_GIANT_CLANK_HURT:
            g_hero.state.control_mode = HERO_MODE_HURT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            scale_hero_motion(0.5f);
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            ClampVectorLength(&g_hero.motion.velocity, g_frame_time * 7.0f);
            g_hero.invulnerable_frames = scale_ticks(77);
            if (play_anim) {
                set_hero_animation(GIANT_CLANK_ANIM_HURT, 3, -3.0f);
                g_hero.moby->anim_time = hero_anim_blend_curves[g_hero.anim_blend_curve][g_hero.anim_blend_step++];
            }
            break;
        case HERO_STATE_HOLOGUISE_IDLE:
            g_hero.state.control_mode = HERO_MODE_IDLE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (play_anim)
                set_hero_animation(HOLOGUISE_ANIM_IDLE, 0, scale_ticks(14));
            break;
        case HERO_STATE_HOLOGUISE_GESTURE:
            g_hero.state.control_mode = HERO_MODE_IDLE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (play_anim) {
                set_hero_animation(HOLOGUISE_ANIM_GESTURE, 0, scale_ticks(7));
                hero_queue_sequence(14, 34);
            }
            break;
        case HERO_STATE_HOLOGUISE_SLIP:
            g_hero.state.control_mode = HERO_MODE_FALL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(HOLOGUISE_ANIM_FALL, 0, scale_ticks(12));
            break;
        case HERO_STATE_HOLOGUISE_FALL:
            g_hero.state.control_mode = HERO_MODE_FALL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.fall_state_gravity = g_frame_time_sq * 24.0f;
            g_hero.stickless_decel = g_frame_time_sq * 7.0f;
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(HOLOGUISE_ANIM_FALL, 0, scale_ticks(7));
            break;
        case HERO_STATE_HOLOGUISE_RUN:
            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.ground_speed = vector_length_xy(&g_hero.motion.resolved_velocity);
            if (g_frame_time * 1.5f < g_hero.ground_speed)
                g_hero.ground_speed = g_frame_time * 1.5f;
            g_hero.run_turning = 0;
            if (play_anim)
                set_hero_animation(HOLOGUISE_ANIM_RUN, 0, scale_ticks(8));
            break;
        case HERO_STATE_HOLOGUISE_DYING:
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(HOLOGUISE_ANIM_DYING, 0, scale_ticks(12));
            break;
        case HERO_STATE_HOLOGUISE_HURT:
            g_hero.state.control_mode = HERO_MODE_HURT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            scale_hero_motion(0.5f);
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            ClampVectorLength(&g_hero.motion.velocity, g_frame_time * 5.0f);
            hero_change_health(1);
            g_hero.invulnerable_frames = scale_ticks(77);
            if (play_anim) {
                set_hero_animation(HOLOGUISE_ANIM_HURT, 3, -3.0f);
                g_hero.moby->anim_time = hero_anim_blend_curves[g_hero.anim_blend_curve][g_hero.anim_blend_step++];
            }
            break;
        case HERO_STATE_GRIND_COLLISION_RECOVERY:
            g_hero.state.control_mode = HERO_MODE_GRIND;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_hero.rail_off_frames == 0)
                hero_change_health(1);
            g_hero.invulnerable_frames = scale_ticks(77);
            g_hero.grind_recoil_speed = g_frame_time * 2.5f;
            if (g_frame_time * 2.5f < g_hero.grind_base_speed)
                g_hero.grind_base_speed = g_frame_time * 2.5f;
            g_hero.grind_slope_speed.i = 0;
            clear_u64_value(&g_hero.motion.velocity);
            clear_u64_value(&g_hero.motion.displacement);
            g_hero.motion.velocity.f[2] = g_frame_time * 10.0f;
            if (play_anim)
                set_hero_animation(HERO_ANIM_HURT, 2, -3.0f);
            break;
        case HERO_STATE_VISIBOMB:
            g_hero.state.control_mode = HERO_MODE_NO_CONTROL;
            g_hero.item_use_locked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(10));
            break;
        case HERO_STATE_LOOK_RELEASE_WAIT:
            g_hero.camera_id = HERO_CAMERA_LOOK_END;
            g_hero.state.control_mode = HERO_MODE_IDLE;
            if (return_hero_animation_id_unchanged(g_hero.moby->prev_seq) != hero_idle_sequence(1)) {
                set_hero_animation(hero_idle_sequence(1), 0, scale_ticks(5));
            }
            break;
        case HERO_STATE_STAND_STILL_31:
            g_hero.state.control_mode = HERO_MODE_NO_CONTROL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(10));
            break;
        case HERO_STATE_STAND_STILL:
            g_hero.state.control_mode = HERO_MODE_NO_CONTROL;
            g_hero.item_use_locked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            cancel_hero_item_animation();
            set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(10));
            break;
        case HERO_STATE_ITEM_RELEASE_WAIT_39:
            g_hero.state.control_mode = HERO_MODE_ITEM_RELEASE_WAIT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(10));
            break;
        case HERO_STATE_RIDE:
            g_hero.state.control_mode = HERO_MODE_NO_CONTROL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.item_select_blocked = 1;
            g_hero.tilt_disabled = 1;
            g_hero.item_use_locked = 1;
            if (play_anim)
                set_hero_animation(hero_idle_sequence(0), 0, -1.0f);
            break;
        case HERO_STATE_CLEAR_VELOCITY:
            g_hero.state.control_mode = HERO_MODE_NO_CONTROL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.item_select_blocked = 1;
            g_hero.item_use_locked = 1;
            clear_u64_value(&g_hero.motion.velocity);
            if (play_anim)
                set_hero_animation(HERO_ANIM_FALL, 0, -1.0f);
            break;
        case HERO_STATE_CRANK: {
            Moby *wrench;
            int blend;
            g_hero.state.control_mode = HERO_MODE_NO_CONTROL;
            g_hero.item_select_blocked = 1;
            g_hero.tilt_disabled = 1;
            blend = scale_ticks(8);
            set_hero_animation(HERO_ANIM_CRANK, 2, blend);
            wrench = g_hero.items[0].moby;
            if (is_wrench_moby(wrench))
                MobyBlendAnimation(wrench, 11, 2, blend + scale_ticks(5));
            break;
        }
        case HERO_STATE_CUTSCENE_99:
        case HERO_STATE_CUTSCENE:
            g_hero.state.control_mode = HERO_MODE_CUTSCENE;
            g_hero.item_use_locked = 1;
            cancel_hero_item_animation();
            if (play_anim)
                set_hero_animation(hero_idle_sequence(0), 0, -1.0f);
            break;
    }
    /* The items that the old state put away come back. */
    if (item_select_was_blocked != 0) {
        if (g_hero.item_select_blocked == 0) {
            g_hero.restore_item[0] = 1;
        }
    }
    if (g_hero.magnet_mode == 0 && g_hero.items[1].item_id == ITEM_MAGNEBOOTS && g_hero.saved_item[1] != 0) {
        g_hero.restore_item[1] = 1;
    }
    if (g_hero.state.control_mode != HERO_MODE_GRIND && g_hero.items[1].item_id == ITEM_GRINDBOOTS &&
        g_hero.saved_item[1] != 0) {
        g_hero.restore_item[1] = 1;
    }
    if (hero_is_in_special_state() == 0) {
        if (g_hero.items[1].item_id == 0 && g_hero.saved_item[1] != 0) {
            g_hero.restore_item[1] = 1;
        }
    }
    if (g_hero.state.control_mode == HERO_MODE_DYING) {
        cancel_hero_item_animation();
        g_hero.item_use_locked = 1;
    }
    if (g_hero.state.control_mode != g_hero.state.prev_control_mode) {
        release_and_clear_hero_voice_slots();
    }
    g_hero.state_timer = 0;
    g_hero.step_frames = 0;
    if (g_hero.state.control_mode != g_hero.state.prev_control_mode) {
        g_hero.control_mode_timer = 0;
    }
    g_hero.anim_seq_frames = 0;
    return 1;
}
