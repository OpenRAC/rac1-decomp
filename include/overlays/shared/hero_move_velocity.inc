/* The speed over the ground and the turning, for each kind of jump and fall that has its own. The body of
   hero_move_state_velocity, for every level: see hero_features.h. */
    Vec4 push;
    f32 speed;
    f32 amount; /* a speed in the high jump, an angle after the Swingshot; KEPT: one variable */
    f32 decel;
    f32 accel;
    s32 state;

    state = g_hero.state.current;
    if (state == HERO_STATE_PACK_JUMP) {
        build_scaled_hero_move_impulse(0.7f, g_frame_time * 0.0f);
        qcopy(&g_hero.motion.momentum, &g_hero.move_impulse);
        g_hero.ground_speed = g_hero.motion.flat_speed;
    } else if (state == HERO_STATE_PACK_LONG_JUMP) {
        if (scale_ticks(54) < g_hero.state_timer) {
            ApproachValue(&g_hero.jump_gravity, g_frame_time_sq * 25.0f, g_frame_time_sq * 7.0f);
        }
        if (g_hero.state_timer < scale_ticks(55)) {
            g_hero.target_speed = g_hero.long_jump_speed;
        } else {
            g_hero.target_speed = g_frame_time * 3.5f;
        }
        speed_step(g_frame_time_sq * 44.0f, g_frame_time_sq * 45.0f);
        set_gravity_relative_vector_length_xy(g_hero.motion.velocity.f, g_hero.motion.velocity.f, 0.0f);
        add_hero_forward_offset(&g_hero.motion.velocity, &g_hero.motion.velocity, g_hero.ground_speed);
    } else if (state == HERO_STATE_LEDGE_JUMP) {
        if (scale_ticks(40) < g_hero.state_timer) {
            turn_to(0, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(860));
            steer_hero_planar_velocity(g_frame_time_sq * 20.0f);
        }
        if (13.0f <= g_hero.anim_frame && g_hero.anim_frame <= 30.0f) {
            if (27.0f < g_hero.anim_frame) {
                ApproachValue(&g_hero.ledge_jump_speed, 0.0f, g_frame_time_sq * 8.0f);
            } else {
                ApproachValue(&g_hero.ledge_jump_speed, g_frame_time * 2.0f, g_frame_time_sq * 8.0f);
            }
        }
        g_hero.motion.velocity.f[0] = FastCos(g_hero.motion.rot.f[2]) * g_hero.ledge_jump_speed;
        g_hero.motion.velocity.f[1] = FastSin(g_hero.motion.rot.f[2]) * g_hero.ledge_jump_speed;
#if HERO_HAS_CLANK
    } else if (state == HERO_STATE_CLANK_LEDGE_JUMP) {
        if (5.0f <= g_hero.anim_frame && g_hero.anim_frame <= 18.0f) {
            if (15.0f < g_hero.anim_frame) {
                ApproachValue(&g_hero.ledge_jump_speed, 0.0f, g_frame_time_sq * 8.0f);
            } else {
                ApproachValue(&g_hero.ledge_jump_speed, g_frame_time * 1.25f, g_frame_time_sq * 8.0f);
            }
        }
        g_hero.motion.velocity.f[0] = FastCos(g_hero.motion.rot.f[2]) * g_hero.ledge_jump_speed;
        g_hero.motion.velocity.f[1] = FastSin(g_hero.motion.rot.f[2]) * g_hero.ledge_jump_speed;
#endif
    } else if (state == HERO_STATE_HIGH_JUMP || state == HERO_STATE_JUMP_12) {
#if !defined(VERSION_US) /* no sound of the Thruster-Pack here */
        if (g_current_level_index != LEVEL_OLTANIS && hero_slot_item_id(3) == ITEM_THRUSTER_PACK &&
            g_hero.state_timer == scale_ticks(5)) {
            play_hero_sound(1, 0);
        }
#endif
        g_hero.motion.move_yaw = g_hero.takeoff_yaw;
        turn_to(0, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(400));
        if (g_hero.high_jump_dir != STICK_BACK) {
            g_hero.ground_speed = g_hero.air_target_speed;
        } else {
            g_hero.ground_speed = 0.0f;
        }
        if (g_hero.state.current == HERO_STATE_HIGH_JUMP) {
            if (g_hero.past_jump_apex != 0 && g_hero.frames_to_land < scale_ticks(12)) {
                ApproachValue(&g_hero.high_jump_drift_speed, 0.0f, g_frame_time_sq * 8.0f);
            } else {
                ApproachValue(&g_hero.high_jump_drift_speed, g_frame_time * 4.2f, g_frame_time_sq * 8.0f);
            }
        }
        g_hero.motion.velocity.f[0] = FastCos(g_hero.high_jump_drift_yaw) * g_hero.high_jump_drift_speed;
        g_hero.motion.velocity.f[1] = FastSin(g_hero.high_jump_drift_yaw) * g_hero.high_jump_drift_speed;
        amount = g_hero.air_target_speed * FastSin(FastDiffRots(g_hero.takeoff_yaw, g_hero.high_jump_drift_yaw));
        g_hero.motion.velocity.f[0] += FastCos(g_hero.takeoff_yaw) * amount;
        g_hero.motion.velocity.f[1] += FastSin(g_hero.takeoff_yaw) * amount;
        build_scaled_hero_move_impulse(0.7f, g_frame_time * 0.0f);
        qcopy(&g_hero.motion.momentum, &g_hero.move_impulse);
    } else if (state == HERO_STATE_WALL_JUMP) {
        g_hero.motion.move_yaw = g_hero.wall_jump_plane.f[3];
        qcopy(&g_hero.motion.move_dir, &g_hero.wall_jump_plane);
        if (scale_ticks(9) < g_hero.state_timer) {
            turn_to(-1, g_frame_scale_sq * 0.042f, g_frame_scale_sq * 0.2f, g_frame_time * DEG(680));
        }
        if (scale_ticks(9) <= g_hero.state_timer) {
            if (g_hero.magnet_mode == 0) {
                g_hero.motion.velocity.f[0] = FastCos(g_hero.motion.move_yaw) * (g_frame_time * 4.9f);
                g_hero.motion.velocity.f[1] = FastSin(g_hero.motion.move_yaw) * (g_frame_time * 4.9f);
            } else {
                set_gravity_relative_vector_length_xy(g_hero.motion.velocity.f, g_hero.motion.velocity.f, 0.0f);
                vec_scale_to_length(&push, &g_hero.motion.move_dir, g_frame_time * 4.9f);
                FastVecAdd(&g_hero.motion.velocity, &g_hero.motion.velocity, &push);
            }
        }
        g_hero.ground_speed = g_hero.motion.flat_speed;
    } else {
#if HERO_HAS_SWINGSHOT
        if (state == HERO_STATE_GRAPPLE_SWING_FALL) {
            f32 yaw = g_hero.motion.rot.f[2];

            g_hero.motion.yaw_error =
                spring_angle(&yaw, g_hero.motion.move_yaw, &g_hero.motion.yaw_rate, 0, g_frame_scale_sq * 0.018f,
                             g_frame_scale_sq * 0.2f, g_frame_time * DEG(420));
            amount = FastSubRots(yaw, g_hero.motion.rot.f[2]);
            rotate_hero_about_fixed_local_pivot(0.0f, 0.0f, amount);
        } else
#endif
        {
            turn_to(0, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.2f, g_hero.air_turn_rate);
        }
        build_scaled_hero_move_impulse(0.7f, g_frame_time * 0.0f);
        qcopy(&g_hero.motion.momentum, &g_hero.move_impulse);
        accel = g_frame_time_sq * 20.0f;
        if (g_hero.target_speed < hero_speed_steps[1].speed * g_frame_time * 0.2f) {
            if (g_hero.state.control_mode == HERO_MODE_FALL) {
                decel = g_hero.stickless_decel;
#if HERO_HAS_ICE
                if (g_hero.on_ice_ground)
                    decel = g_frame_time_sq * 0.17f;
#endif
                speed = vector_length_xy(&g_hero.motion.velocity);
                ApproachValue(&speed, 0.0f, decel);
                vec_set_length_xy(g_hero.motion.velocity.f, g_hero.motion.velocity.f, speed);
                return;
            }
            if (g_hero.on_no_walk_moby != 0) {
                accel = g_frame_time_sq * 6.0f;
            } else {
                accel = g_frame_time_sq * 2.0f;
            }
        }
#if HERO_HAS_ICE
        if (g_hero.jump_from_ice && g_hero.on_ice_ground) {
            accel = g_frame_time_sq * 0.17f;
            if (g_hero.state.current == HERO_STATE_HELI_JUMP) {
                stick_target_v(0, g_frame_time * 2.5f);
                accel = g_frame_time_sq * 3.0f;
            }
            if (DEG(15) < g_hero.ground_slope.f) {
                g_hero.target_speed = 0.0f;
                accel = g_hero.ground_slope.f * (g_frame_time_sq * 9.0f) / DEG(45);
            }
        }
#endif
        steer_hero_planar_velocity(accel);
    }
