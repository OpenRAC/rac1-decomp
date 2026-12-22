/* The body of HeroEnterMoveState, for every level. Each level's file includes it with its own names for the level's
   data and functions, and hero_features.h switches its parts on and off.

   A state sets the control mode (what kind of move it is), the camera, the speeds it starts with, and the animation.
   After that hero_update_movement moves the hero each frame and hero_update_transitions looks for the next state.
   docs/game/hero.md explains how they fit together.

   Units: g_frame_time * x is a speed of x per second, g_frame_time_sq * x an acceleration of x per second per second.
   scale_ticks(n) is n frames at 60 per second. The last argument of set_hero_animation is how many frames the old pose
   blends into the new one; below 0 it picks a blend curve. */
    int old_step;
    Moby *moby;
    int item_select_was_blocked;
#if HERO_HAS_GRIND || HERO_HAS_ZIPLINE
    Vec4A dir;
    Vec4A rail_pos;
#endif
    /* Dead: only a forced cutscene gets them out of it. */
    if (g_hero.state.control_mode == HERO_MODE_DYING && (state != HERO_STATE_CUTSCENE || play_anim != 2))
        return 0;
    /* In a cutscene: only a forced change. */
    if ((level_game_mode == GAME_MODE_CUTSCENE || level_game_mode == GAME_MODE_SPACE) && play_anim != 2)
        return 0;
    /* No health left, but still in the air or thrown back: only falling or a way to die may follow. */
    if (g_hero.health.hp == 0 &&
        (g_hero.state.control_mode == HERO_MODE_FALL || g_hero.state.control_mode == HERO_MODE_HURT) &&
        state != HERO_STATE_FALL && state != HERO_STATE_DYING && state != HERO_STATE_CLANK_DYING &&
        state != HERO_STATE_HOLOGUISE_DYING && state != HERO_STATE_GIANT_CLANK_DYING &&
        state != HERO_STATE_FATAL_FALL && state != HERO_STATE_DEADLY_GROUND_SINK && state != HERO_STATE_BURN_DEATH &&
        state != HERO_STATE_FREEZE_IN_WATER && state != HERO_STATE_DROWN && state != HERO_STATE_ELECTRIC_DEATH &&
        state != HERO_STATE_DYING_UNDERWATER)
        return 0;
    old_step = g_hero.state.step;
    moby = g_hero.moby;
    item_select_was_blocked = g_hero.item_select_blocked;
    /* Remembers the last two states; many choices below depend on where the hero comes from. */
    g_hero.state.prev2 = g_hero.state.prev;
    g_hero.state.prev2_control_mode = g_hero.state.prev_control_mode;
    g_hero.state.prev_timer = g_hero.state_timer;
    g_hero.state.prev = g_hero.state.current;
    g_hero.state.prev_control_mode = g_hero.state.control_mode;
    g_hero.state.current = state;
    g_hero.state.step = 0;
    g_hero.hide_hero = 0;
    g_hero.item_use_locked = 0;
    /* Undoes what the old state may have changed. */
    if (g_hero.vehicle_mode == HERO_AS_RATCHET) {
        moby->collision_disable = 0;
        g_hero.tilt_disabled = 0;
        g_hero.item_select_blocked = 0;
        g_hero.quick_drops = 0;
        g_hero.hide_item = 0;
        g_hero.glow_pulse_level = 0;
        end_moby_trail(&g_hero.trail);
    }
    /* Any other state takes the Hologuise off. */
    if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
        int s = g_hero.state.current;
        if (!(s >= HERO_STATE_HOLOGUISE_IDLE && s <= HERO_STATE_HOLOGUISE_GESTURE) &&
            !(s >= HERO_STATE_APPROACH_TARGET_POSE && s <= HERO_STATE_AT_TARGET_POSE) && s != HERO_STATE_IDLE &&
            s != HERO_STATE_LOOK) {
            take_off_hologuise();
#if HERO_HAS_V200_FIXES
            /* Taking it off entered IDLE. */
            g_hero.state.current = state;
#endif
        }
    }
    create_missing_hero_item_slot_animations(g_hero.state.prev, g_hero.state.current);
    g_hero.rand_timer.range = 0; /* no blinking, unless the state asks for it */
    switch (state) {
        /* Stands still. On ice, when still moving, or on slippery ground the hero slides on instead. */
        case HERO_STATE_IDLE:
            g_hero.state.control_mode = HERO_MODE_IDLE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.idle_look_timer = random_int_between(scale_ticks(50), scale_ticks(100));
            clear_hero_idle_rotation_targets();
            if (g_hero.vehicle_mode != HERO_AS_RATCHET) {
                set_hero_idle_state_for_vehicle_mode();
                return 1;
            }
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
#if HERO_HAS_ICE
            if (g_hero.on_ice_ground != 0 && vector_length_xy(&g_hero.motion.momentum) > g_frame_time * 0.5f) {
                HeroEnterMoveState(HERO_STATE_ICE_RUN, 1);
                return 0;
            }
#endif
            if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                HeroEnterMoveState(HERO_STATE_SLIP, 1);
                return 0;
            }
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            if (play_anim) {
                if (hero_idle_sequence(0) == HERO_ANIM_IDLE_HURT) {
                    set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(18));
                } else {
                    set_hero_animation(hero_idle_sequence(0), 0, -1.0f);
                }
            }
            break;
        /* Has arrived at the spot that APPROACH_TARGET_POSE walks to. */
        case HERO_STATE_AT_TARGET_POSE:
            g_hero.state.control_mode = HERO_MODE_IDLE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            clear_vector(&g_hero.motion.momentum);
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            if (play_anim) {
                if (hero_idle_sequence(0) == HERO_ANIM_IDLE_HURT) {
                    set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(18));
                } else {
                    set_hero_animation(hero_idle_sequence(0), 0, -1.0f);
                }
            }
            break;
        /* Ends an idle animation (FIDGET) early: blends back to standing; the next state comes after 8 frames. The mode
           stays IDLE. */
        case HERO_STATE_FIDGET_END: {
            int blend = scale_ticks(9);
            set_hero_animation(hero_idle_sequence(0), 0, blend);
            if (g_hero.fidget_moby != 0) {
                MobyBlendAnimation(g_hero.fidget_moby, 0, 0, blend);
            }
            break;
        }
        /* Out of health, on the ground. The other ways to die follow with the places where they happen. */
        case HERO_STATE_DYING:
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(HERO_ANIM_DYING, 0, scale_ticks(12));
            break;
#if HERO_HAS_ICE_WATER
        /* Killed at once by a hit of an electric arc light or a turret shot (hero_check_damage). Keeps at most 3.5 per
           second of speed. */
        case HERO_STATE_ELECTRIC_DEATH:
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.health.hp = 0;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            ClampVectorLength(&g_hero.motion.momentum, g_frame_time * 3.5f);
            if (play_anim)
                set_hero_animation(HERO_ANIM_ELECTRIC_DEATH, 0, scale_ticks(12));
            break;
        /* Fell into GROUND_ICE_WATER: dead at once, floats at its surface while an ice cube fades in around them. */
        case HERO_STATE_FREEZE_IN_WATER:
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
                set_hero_animation(HERO_ANIM_FREEZE_IN_WATER, 0, scale_ticks(11));
            break;
#endif
#if HERO_HAS_SWIM
        /* Under water, moving. Step 1 is the dive from the surface: the hero cannot come up again during it. */
        case HERO_STATE_SWIM:
            g_hero.state.control_mode = HERO_MODE_SWIM;
            g_hero.camera_id = HERO_CAMERA_SWIM;
            g_hero.item_select_blocked = 1;
            g_hero.water_spring_vel = 0.0f;
            if (g_hero.state.prev_control_mode == HERO_MODE_WATER_SURFACE) {
                play_hero_sound(3, 0);
                g_hero.state.step = STEP_DIVES;
            } else {
                g_hero.swim_enter_timer = scale_ticks(45);
            }
            {
                int blend;
                g_hero.rand_timer.range = HERO_BLINK_RANGE;
                g_hero.swim_enter_frames = 0;
                blend = scale_ticks(12);
                if (play_anim)
                    set_hero_animation(HERO_ANIM_SWIM, 0, blend);
            }
            break;
        /* The fast way to swim: R1 or R2 with the Hydro-Pack. */
        case HERO_STATE_HYDRO_PACK_DASH: {
            int blend;
            g_hero.state.control_mode = HERO_MODE_SWIM;
            g_hero.camera_id = HERO_CAMERA_SWIM;
            g_hero.item_select_blocked = 1;
            g_hero.swim_enter_timer = scale_ticks(60);
            if (g_hero.state.prev_control_mode == HERO_MODE_WATER_SURFACE) {
                play_hero_sound(3, 0);
                g_hero.state.step = STEP_DIVES;
            }
            g_hero.swim_enter_frames = 0;
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            blend = scale_ticks(11);
            if (g_hero.state.prev == HERO_STATE_SWIM)
                blend = scale_ticks(15);
            if (play_anim)
                set_hero_animation(HERO_ANIM_HYDRO_PACK_DASH, 0, blend);
            break;
        }
        /* Under water, not moving. */
        case HERO_STATE_SWIM_IDLE: {
            int blend;
            g_hero.state.control_mode = HERO_MODE_SWIM;
            g_hero.camera_id = HERO_CAMERA_SWIM;
            g_hero.item_select_blocked = 1;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            blend = scale_ticks(35);
            if (g_hero.state.prev == HERO_STATE_HYDRO_PACK_DASH)
                blend = -2;
            if (play_anim)
                set_hero_animation(HERO_ANIM_SWIM_IDLE, 0, blend);
            break;
        }
        /* At the surface, from the air or from below, and also resting there. The faster the hero falls in, the
           bigger the splash and the deeper they bob. */
        case HERO_STATE_WATER_SURFACE_ENTRY:
            g_hero.state.control_mode = HERO_MODE_WATER_SURFACE;
            g_hero.item_select_blocked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.splash_effect_timer = 0;
            if (g_hero.state.prev_control_mode == HERO_MODE_SWIM) {
                emit_hero_surface_effect_burst(3, 10, 0);
                if (level_pool_draw_tiles != 0) {
                    pool_splash(level_pool_draw_tiles, level_pool_draw_count, 0, g_hero.motion.pos.f[0],
                                g_hero.motion.pos.f[1], 0.4f, 0.3f);
                }
            } else if (g_hero.motion.displacement.f[2] < g_frame_time * -0.5f) {
                int drops = truncate_float_to_s32(absolute_float(g_hero.motion.displacement.f[2]) * 300.0f);
                emit_hero_surface_effect_burst(3, drops < 40 ? drops : 40, 1);
                if (level_pool_draw_tiles != 0) {
                    pool_splash(level_pool_draw_tiles, level_pool_draw_count, 0, g_hero.motion.pos.f[0],
                                g_hero.motion.pos.f[1], 0.5f, -0.4f);
                }
                g_hero.splash_effect_timer = scale_ticks(75);
            }
            g_hero.surface_still_timer = 0;
            /* Gasps when little air was left, of 10000. The same test stands here twice, so two sounds are queued. */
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
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            if (play_anim)
                set_hero_animation(HERO_ANIM_WATER_SURFACE_ENTRY, 0, scale_ticks(22));
            break;
        /* Hurt in the water: half the speed, less health (what the hit says), and nothing hurts for 77 frames. */
        case HERO_STATE_WATER_SURFACE_HURT:
        case HERO_STATE_SWIM_HURT: {
            HitMessage *hit;
            g_hero.state.control_mode = HERO_MODE_HURT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            scale_hero_motion(0.5f);
            g_hero.item_select_blocked = 1;
            qcopy(&g_hero.motion.velocity, &g_hero.motion.displacement);
            hit = MobyGetHitMessage(g_hero.moby, HIT_HURTS_HERO, 0);
            if (hit != 0) {
                hero_change_health(truncate_float_to_s32(hit->damage));
            } else {
                hero_change_health(1);
            }
            {
                int frames = scale_ticks(77);
                g_hero.invulnerable_frames = frames;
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
        /* Swims along the surface. */
        case HERO_STATE_WATER_SURFACE_MOVE:
            g_hero.state.control_mode = HERO_MODE_WATER_SURFACE;
            g_hero.item_select_blocked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.water_spring_vel = 0.0f;
            g_hero.surface_still_timer = scale_ticks(45);
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            if (play_anim)
                set_hero_animation(HERO_ANIM_WATER_SURFACE_MOVE, 0, scale_ticks(17));
            break;
        /* Out of air. */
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
        /* Killed under water or at its surface by a hit. On Quartu and the Fleet SWIM_HURT without health ends here
           too. */
        case HERO_STATE_DYING_UNDERWATER:
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.item_select_blocked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.health.hp = 0;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(HERO_ANIM_DYING_UNDERWATER, 0, scale_ticks(10));
            break;
#endif
#if HERO_HAS_OLD_HOVERBOARD
        /* Left over from another kind of hoverboard, that could ride up ramps and leave the ground at their top.
           Nothing starts it, and it has no way out: hero_update_transitions does not know it. */
        case HERO_STATE_OLD_HOVERBOARD: {
            g_hero.state.control_mode = HERO_MODE_OLD_HOVERBOARD;
            g_hero.camera_id = HERO_CAMERA_HOVERBOARD;
            g_hero.item_select_blocked = 1;
            qcopy(&g_hero.board_forward, &g_hero);
            g_hero.board_gravity = g_frame_time_sq * 18.0f;
            if (play_anim)
                set_hero_animation(HERO_ANIM_BOARD_RIDE, 0, (float)scale_ticks(5));
            break;
        }
#endif
#if HERO_HAS_HOVERBOARD
        /* The hoverboard race: riding, on the ground and in the air. */
        case HERO_STATE_HOVERBOARD:
            g_hero.state.control_mode = HERO_MODE_HOVERBOARD;
            g_hero.camera_id = HERO_CAMERA_HOVERBOARD;
            g_hero.item_select_blocked = 1;
            g_hero.quick_drops = 1;
            g_hero.board_jump_frames = 0;
            g_hero.hoverboard_airborne = 0;
            if (g_hero.state.prev == HERO_STATE_HOVERBOARD_CRASH ||
                g_hero.state.prev == HERO_STATE_HOVERBOARD_WALL_HIT ||
                g_hero.state.prev == HERO_STATE_HOVERBOARD_SPLASH) {
                if (g_hero.race_path != 0) {
                    int node = select_point_index_by_distance(&g_hero.motion.pos, g_hero.race_path, 0.0f);
                    if (node < g_hero.race_path_node)
                        g_hero.race_path_node = node;
                }
                g_hero.hoverboard_airborne = 0;
                g_hero.board_jump_frames = 0;
                g_hero.boost_pad_timer = 0;
                g_hero.board_last_ground_z.f = 0.0f;
                g_hero.race_ammo = 0;
                g_hero.off_course_reset_pending = 0;
            }
            if (g_hero.state.prev_control_mode != HERO_MODE_HOVERBOARD) {
                Moby *board;
                /* Onto the start line. */
                if (g_current_level_index == LEVEL_RILGAR) {
                    g_hero.motion.pos.f[0] = 247.0f;
                    g_hero.motion.pos.f[1] = 287.0f;
                    g_hero.motion.pos.f[2] = 76.0f;
                    g_hero.motion.rot.f[2] = -2.1f;
                }
                board = g_hero.hoverboard_moby;
                /* Clears all fields of the race (Hero 0x6C0 to 0x8CF), so the board is kept aside. */
                FastMemSet(&g_hero.smoothed_spin_stick, 0, 528);
                g_hero.hoverboard_moby = board;
                g_hero.race_prize_giver = hero_level_mobys + (((HoverboardVars *)board->pvars)->prize_giver << 8);
                g_hero.board_gravity = g_frame_time_sq * 22.0f;
                g_hero.board_fov = DEG(70);
                g_hero.trick_hud_handle = -1;
                if (VIA_BASE(gSpecialItems)[SPECIAL_ITEM_ZOOMERATOR] != 0) {
                    hud_release_held_element();
                    g_hero.trick_hud_handle =
                        show_hud_element(HUD_SLOT_AMMO | HUD_KEEP_VISIBLE, HUD_NO_ICON, (int)initialize_trick_combo_hud,
                                         (int)update_trick_combo_hud, (int)draw_trick_combo_hud,
                                         (int)&g_hero.boost_frames, (int)((float)scale_ticks(17) * 60.0f));
                }
                g_hero.board_air_yaw = g_hero.motion.rot.f[2];
                show_hud_element(HUD_SLOT_COUNTER_A, HUD_NO_ICON, (int)init_race_panel_hud,
                                 (int)update_race_panel_hud, (int)draw_hud_progress_and_rank, 0, 0);
                show_hud_element(HUD_SLOT_NOTICE, HUD_NO_ICON, (int)init_race_panel_hud,
                                 (int)update_race_panel_hud, (int)draw_hud_timer, 0, 0);
            } else {
                g_hero.board_vertical_speed = -FastVecDot(&g_hero.gravity_dir, &g_hero.motion.displacement);
            }
            if (play_anim) {
                if (g_hero.race_ammo != 0) {
                    set_hero_animation(HERO_ANIM_BOARD_RIDE_ARMED, 0, (float)scale_ticks(5));
                } else {
                    set_hero_animation(HERO_ANIM_BOARD_RIDE, 0, (float)scale_ticks(5));
                }
            }
            break;
        /* The high jump from a jump pad; a normal jump stays in HOVERBOARD. The caller has set the speed upwards. */
        case HERO_STATE_HOVERBOARD_JUMP:
            g_hero.state.control_mode = HERO_MODE_HOVERBOARD;
            g_hero.camera_id = HERO_CAMERA_HOVERBOARD;
            g_hero.item_select_blocked = 1;
            g_hero.unk_870 = 0;
            if (play_anim)
                set_hero_animation(select_hero_hoverboard_animation_variant(), 5, (float)scale_ticks(8));
            break;
        /* Thrown off by a hit. This and the next two keep the mode of the race, and end back on the track. */
        case HERO_STATE_HOVERBOARD_CRASH:
            g_hero.item_select_blocked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            release_and_clear_hero_voice_slots();
            g_hero.boost_pad_timer = 0;
            FastVecScale(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity, 0.7f);
            g_hero.motion.velocity.f[2] = g_frame_time * 10.0f;
            set_hero_animation(HERO_ANIM_BOARD_CRASH, 3, (float)scale_ticks(4));
            break;
        /* Fell into the water beside the track. */
        case HERO_STATE_HOVERBOARD_SPLASH: {
            int drops;
            int count;
            g_hero.item_select_blocked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            release_and_clear_hero_voice_slots();
            g_hero.boost_pad_timer = 0;
            g_hero.board_respawn_delay = scale_ticks(70);
            g_hero.water_surface_z = g_hero.board_floor_z;
            drops = truncate_float_to_s32(absolute_float(g_hero.motion.displacement.f[2]) * 300.0f);
            count = drops;
            if (drops > 40)
                count = 40;
            emit_hero_surface_effect_burst(3, count, 1);
            play_hero_sound(3, 0);
            g_hero.splash_effect_timer = scale_ticks(75);
            g_hero.surface_bob_vel = g_hero.motion.displacement.f[2] * 0.3f;
            if (g_hero.surface_bob_vel < g_frame_time * -5.7f)
                g_hero.surface_bob_vel = g_frame_time * -5.7f;
            g_hero.surface_z = g_hero.board_floor_z;
            g_hero.surface_z_vel = 0.0f;
            g_hero.surface_bob = g_hero.motion.pos.f[2] - g_hero.surface_z - -0.12f;
            if (0.2f < g_hero.surface_bob) {
                g_hero.surface_bob = 0.2f;
            } else if (g_hero.surface_bob < -0.2f) {
                g_hero.surface_bob = -0.2f;
            }
            clear_vector(&g_hero.motion.velocity);
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            gravity_flatten(g_hero.motion.momentum.f, g_hero.motion.momentum.f);
            ClampVectorLength(&g_hero.motion.momentum, g_frame_time * 9.5f);
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            if (play_anim)
                set_hero_animation(HERO_ANIM_WATER_SURFACE_ENTRY, 0, (float)scale_ticks(17));
            break;
        }
        /* Rode into a wall: turns away from it. */
        case HERO_STATE_HOVERBOARD_WALL_HIT:
            g_hero.item_select_blocked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            release_and_clear_hero_voice_slots();
            g_hero.boost_pad_timer = 0;
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            if (play_anim)
                set_hero_animation(HERO_ANIM_BOARD_WALL_HIT, 4, (float)scale_ticks(4));
            break;
#endif
#if HERO_HAS_HYDRODISPLACER
        /* Stands on a faucet and fills or empties the Hydrodisplacer: takes it up, holds it, puts it down. */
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
#endif
        /* Looks around with L1 or L2 held. */
        case HERO_STATE_LOOK: {
            int anim;
            g_hero.state.control_mode = HERO_MODE_IDLE;
            g_hero.camera_id = HERO_CAMERA_LOOK;
            look_stat_timer = scale_ticks(60);
            if (g_hero.item_anim_held == 0) {
                anim = hero_idle_sequence(1);
                if (g_hero.moby->next_seq != anim && play_anim) {
                    set_hero_animation(anim, 0, scale_ticks(18));
                }
            }
            break;
        }
        /* Three waits after an item was used, until its button is let go. Nothing starts them. */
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
        /* Walking and running. The ground decides which one it becomes: ice, shallow water, a magnet path, or plain. */
        case HERO_STATE_RUN:
#if HERO_HAS_ICE
        case HERO_STATE_ICE_RUN:
#endif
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
            if (DEG(90) < FastDiffRots(g_hero.motion.rot.f[2], g_hero.motion.move_yaw)) {
                if (g_hero.state.prev_control_mode == HERO_MODE_HURT || g_hero.state.prev == HERO_STATE_STOP ||
                    g_hero.state.prev2 == HERO_STATE_STOP) {
                    g_hero.ground_speed = 0.0f;
                }
            }
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                HeroEnterMoveState(HERO_STATE_SLIP, 1);
                return 0;
            }
#if HERO_HAS_ICE
            if (g_hero.on_ice_ground != 0 || g_hero.state.current == HERO_STATE_ICE_RUN) {
                if (g_frame_time * 7.7f < g_hero.ground_speed)
                    g_hero.ground_speed = g_frame_time * 7.7f;
                g_hero.motion.velocity.f[2] = 0.0f;
                ClampVectorLength(&g_hero.motion.velocity, g_frame_time * 7.7f);
                g_hero.ice_ground_pitch.i = 0;
                g_hero.state.current = HERO_STATE_ICE_RUN;
                set_hero_animation(HERO_ANIM_ICE_RUN, 0, scale_ticks(8));
            } else
#endif
#if HERO_HAS_SWIM
            if (g_hero.wading != 0 || g_hero.state.current == HERO_STATE_WADE) {
                g_hero.state.current = HERO_STATE_WADE;
                set_hero_animation(HERO_ANIM_WADE, 0, scale_ticks(8));
            } else
#endif
#if HERO_HAS_MAGNEBOOTS
            if (g_hero.magnet_mode == 1 || g_hero.state.current == HERO_STATE_MAGNET_RUN) {
                g_hero.state.current = HERO_STATE_MAGNET_RUN;
                set_hero_animation(HERO_ANIM_MAGNET_RUN, 0, scale_ticks(8));
            } else
#endif
            {
                int blend;
                g_hero.state.step = STEP_WALKING;
                g_hero.run_turning = 0;
                g_hero.run_start_blending = 0;
                blend = scale_ticks(8);
                if (g_hero.health.hp == 1)
                    blend = scale_ticks(12);
                if (g_hero.state.prev2 == HERO_STATE_GLOVE_THROW)
                    blend = scale_ticks(15);
                if (g_hero.state.prev2 == HERO_STATE_FALL || g_hero.state.prev2 == HERO_STATE_GRAPPLE_SWING_FALL)
                    blend = scale_ticks(18);
                if (g_hero.state.prev2_control_mode == HERO_MODE_JUMP && scale_ticks(5) < g_hero.frames_since_landing)
                    blend = scale_ticks(13);
                if (play_anim) {
                    set_hero_animation(g_hero.state.step + HERO_ANIM_WALK,
                                       ((int *)&hero_run_step_start_frames)[g_hero.state.step], (float)blend);
                }
            }
            break;
#if HERO_HAS_MAGNEBOOTS
        /* Cross on a magnet path: only an animation. The mode is RUN, and nothing pushes the hero up. */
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
#endif
        /* Walks by itself to Hero.target_pose, before a talk or a device (request_hero_target_pose). */
        case HERO_STATE_APPROACH_TARGET_POSE:
            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.ground_speed = vector_length_xy(&g_hero.motion.resolved_velocity);
            g_hero.item_use_locked = 1;
            if (g_hero.vehicle_mode == HERO_AS_RATCHET)
                cancel_hero_item_animation();
            if (play_anim) {
                if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
                    set_hero_animation(HOLOGUISE_ANIM_RUN, 0, scale_ticks(8));
                } else if (g_hero.vehicle_mode == HERO_AS_CLANK) {
                    set_hero_animation(CLANK_ANIM_WALK, 0, scale_ticks(8));
                } else if (g_hero.vehicle_mode == HERO_AS_RATCHET) {
                    set_hero_animation(g_hero.state.step + HERO_ANIM_WALK,
                                       ((int *)&hero_run_step_start_frames)[g_hero.state.step], (float)scale_ticks(8));
                }
            }
            break;
#if HERO_HAS_SLIDE
        /* Carried along by ground of the type GROUND_SLIDE, like a current: the hero follows its path
           (slide_path_update) and only leans. */
        case HERO_STATE_SLIDE:
            g_hero.state.control_mode = HERO_MODE_SLIDE;
            g_hero.camera_id = HERO_CAMERA_RAIL;
            g_hero.item_select_blocked = 1;
            FastMemSet(&g_hero.slide_yaw, 0, 32); /* slide_yaw to slide_pitch_vel */
            qcopy(&g_hero.motion.momentum, &g_hero.motion.displacement);
            if (play_anim)
                set_hero_animation(HERO_ANIM_SLIDE, 0, scale_ticks(15));
            break;
#endif
        /* Brakes after a run. */
        case HERO_STATE_STOP:
            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
#if HERO_HAS_ICE
            if (g_hero.on_ice_ground != 0) {
                HeroEnterMoveState(HERO_STATE_ICE_RUN, 1);
                return 0;
            }
#endif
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
        /* The end of APPROACH_TARGET_POSE. */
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
        /* R1 or R2 held. Slides on a little when they were running. */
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
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            qcopy(&g_hero.motion.momentum, &g_hero.motion.resolved_velocity);
            ClampVectorLength(&g_hero.motion.momentum, g_frame_time * 7.0f);
            if (g_frame_time * 3.5f < g_hero.motion.forward_speed)
                play_hero_sound(12, 0);
            if (play_anim) {
                if (g_hero.moby->seq == hero_idle_sequence(0)) {
                    set_hero_animation(HERO_ANIM_CROUCH, 2, scale_ticks(9));
                } else {
                    set_hero_animation(HERO_ANIM_CROUCH, 2, scale_ticks(14));
                }
                hero_queue_sequence(3, 18);
            }
            break;
#if HERO_HAS_SWINGSHOT
        /* The Swingshot, at a target that pulls: throws the hook, flies to the target, and hangs at the end of the
           line. */
        case HERO_STATE_GRAPPLE_SHOOT:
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
        case HERO_STATE_GRAPPLE_PULL:
            g_hero.state.control_mode = HERO_MODE_GRAPPLE;
            g_hero.camera_id = HERO_CAMERA_SWINGSHOT;
            g_hero.grapple_pull_speed = 0.0f;
            g_hero.grapple_pull_ending = 0;
            g_hero.item_use_locked = 1;
            if (play_anim)
                set_hero_animation(HERO_ANIM_GRAPPLE, 1, scale_ticks(10));
            break;
        case HERO_STATE_GRAPPLE_HANG:
            g_hero.state.control_mode = HERO_MODE_GRAPPLE;
            g_hero.camera_id = HERO_CAMERA_SWINGSHOT;
            g_hero.item_use_locked = 1;
            g_hero.grapple_pull_speed = 0.0f;
            g_hero.grapple_pull_ending = 0;
            g_hero.tether_radius = fast_vec_dist(&g_hero.motion.pos, &g_hero.grapple_target->pos);
            if (play_anim)
                set_hero_animation(HERO_ANIM_GRAPPLE, 1, scale_ticks(5));
            break;
        /* The Swingshot, at a target to swing on: the whole swing, not only its start. The line is a spring; its
           length and its values come from the target when it has them. */
        case HERO_STATE_GRAPPLE_SWING: {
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
                target->swing_max_speed = target->max_speed;
            } else {
                target->swing_max_speed = target->first_max_speed;
            }
            g_hero.swing_rope_spring_k = g_frame_scale_sq * 0.025f;
            g_hero.swing_rope_damping = g_frame_scale_sq * 0.33f;
            g_hero.swing_rope_max_speed = g_frame_time * 11.0f;
            clear_vector(&g_hero.motion.rot_spring_vel);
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
        /* Let go of the swing. Keeps the camera of the Swingshot, and can hook on again. */
        case HERO_STATE_GRAPPLE_SWING_FALL:
            g_hero.state.control_mode = HERO_MODE_FALL;
            g_hero.camera_id = HERO_CAMERA_SWINGSHOT;
            clear_vector(&g_hero.motion.rot_spring_vel);
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(HERO_ANIM_FALL, 0, scale_ticks(15));
            break;
#endif
        /* R1 or R2 in the air with the Thruster-Pack: speeds up for 12 frames, rises on, and from frame 33 the
           gravity pulls down hard, hitting what is below. */
        case HERO_STATE_THRUSTER_SLAM:
            g_hero.state.control_mode = HERO_MODE_THRUSTER_SLAM;
            g_hero.slam_target_anim_frame = 39.0f;
            g_hero.camera_id = HERO_CAMERA_JUMP;
            g_hero.slam_past_apex = 0.0f;
            g_hero.slam_land_frames = 0;
            g_hero.slam_gravity = g_frame_time_sq * 100.0f;
            if (play_anim)
                set_hero_animation(HERO_ANIM_THRUSTER_SLAM, 0, scale_ticks(6));
            break;
#if HERO_HAS_GRIND
        /* On a grind rail, turned sideways (grind_yaw_offset). The speed along the rail is kept from the jump on to
           it. */
        case HERO_STATE_GRIND: {
            int segment;
            float frac;
            float start;
            g_hero.state.control_mode = HERO_MODE_GRIND;
            g_hero.camera_id = HERO_CAMERA_RAIL;
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            g_hero.grind_direction = 1;
            g_hero.grind_yaw_offset = -DEG(90);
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
                if (DEG(90) < FastDiffRots(fast_atan2(g_hero.grind_look_moby->pos.x - g_hero.motion.pos.f[0],
                                                      g_hero.grind_look_moby->pos.y - g_hero.motion.pos.f[1]),
                                           FastAddRots(g_hero.grind_yaw_offset, fast_atan2(dir.x, dir.y)))) {
                    g_hero.grind_yaw_offset = DEG(90);
                    g_hero.grind_anim_variant = 1;
                }
            }
            if (play_anim) {
                set_hero_animation(g_hero.grind_anim_variant + HERO_ANIM_GRIND, 0, scale_ticks(6));
            }
            break;
        }
#endif
#if HERO_HAS_ZIPLINE
        /* Hangs from a rail by the hands and slides along it, with half the speed they came with. */
        case HERO_STATE_ZIPLINE: {
            int segment;
            float frac;
            float start;
            g_hero.state.control_mode = HERO_MODE_ZIPLINE;
            g_hero.camera_id = HERO_CAMERA_RAIL;
            g_hero.item_select_blocked = 1;
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            g_hero.zipline_end_frames = 0;
            g_hero.zipline_pull_speed.i = 0;
            start = g_hero.zipline_seg_frac;
            segment = g_hero.zipline_segment;
            frac = start;
            sample_path(g_hero.zipline_spline, &rail_pos, &segment, &frac, g_hero.zipline_loops, 1.0f);
            FastVecSub(&dir, &rail_pos, &g_hero.motion.pos);
            if (0.001f < FastVecLength(&dir)) {
                vec_scale_to_length(&dir, &dir, 1.0f);
                g_hero.zipline_speed = FastVecDot(&g_hero.motion.displacement, &dir);
            }
            g_hero.zipline_speed = g_hero.zipline_speed * 0.5f;
            if (g_hero.zipline_speed < 0.0f)
                g_hero.zipline_speed = 0.0f;
            set_hero_animation(HERO_ANIM_ZIPLINE_START, 0, scale_ticks(8));
            break;
        }
#endif
        /* Holding on to a ledge: catches it, hangs, moves along it to either side. */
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
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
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
        /* Slides down ground that is too steep or slippery to stand on. */
        case HERO_STATE_SLIP:
            g_hero.state.control_mode = HERO_MODE_FALL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim)
                set_hero_animation(HERO_ANIM_FALL, 0, scale_ticks(12));
            break;
        /* Falling. FATAL_FALL is below the bottom of the level: the hero cries, tumbles, and starts again. */
        case HERO_STATE_FALL:
        case HERO_STATE_FATAL_FALL:
            g_hero.state.control_mode = HERO_MODE_FALL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.fall_state_gravity = g_frame_time_sq * 24.0f;
            g_hero.stickless_decel = g_frame_time_sq * 7.0f;
            if (g_hero.state.current == HERO_STATE_FATAL_FALL) {
                if (g_hero.vehicle_mode == HERO_AS_RATCHET) {
                    g_hero.health.fall_voice_slot = play_hero_sound(23, 32);
                }
                g_hero.pivot_rot_x_target = randf_sym(g_frame_time * DEG(180), g_frame_time * DEG(250));
                g_hero.fatal_fall_tumble_target_y = randf_sym(g_frame_time * DEG(180), g_frame_time * DEG(250));
            }
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            g_hero.state.step = STEP_FALL_IS_LOW;
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim) {
#if HERO_HAS_CLANK
                if (g_hero.vehicle_mode == HERO_AS_CLANK) {
                    set_hero_animation(CLANK_ANIM_FALL, 0, scale_ticks(8));
                    return 1;
                }
#endif
                if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
                    set_hero_animation(HOLOGUISE_ANIM_FALL, 0, scale_ticks(8));
                    return 1;
                }
                if (1.75f < g_hero.ground_distance) {
                    set_hero_animation(HERO_ANIM_FALL, 0, scale_ticks(12));
                    g_hero.state.step = STEP_FALL_IS_HIGH;
                } else {
                    set_hero_animation(HERO_ANIM_FALL_LOW, 0, scale_ticks(10));
                }
            }
            break;
        /* R1 twice with the Thruster-Pack: floats just above the ground. Starts at 4.5 per second at most. */
        case HERO_STATE_THRUSTER_HOVER: {
            int blend = -2;
            g_hero.state.control_mode = HERO_MODE_RUN;
            g_hero.hover_active = 1;
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_frame_time * 4.5f < g_hero.motion.full_speed) {
                scale_hero_motion(g_frame_time * 4.5f / g_hero.motion.full_speed);
            }
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            if (play_anim) {
                set_hero_animation(HERO_ANIM_PACK_GLIDE, 0, blend);
            }
            break;
        }
        /* Cross held in the air with the Heli-Pack or the Thruster-Pack: sinks slowly. */
        case HERO_STATE_PACK_GLIDE: {
            int blend = -2;
            g_hero.state.control_mode = HERO_MODE_GLIDE;
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_frame_time * 4.5f < g_hero.motion.full_speed) {
                scale_hero_motion(g_frame_time * 4.5f / g_hero.motion.full_speed);
            }
            qcopy(&g_hero.motion.velocity, &g_hero.motion.displacement);
            if (play_anim) {
                set_hero_animation(HERO_ANIM_PACK_GLIDE, 0, blend);
            }
            break;
        }
        /* Every jump. First the values that all share, then those of each kind, then the animation. */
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
        case HERO_STATE_BURN_JUMP:
        case HERO_STATE_CLANK_JUMP:
        case HERO_STATE_CLANK_LEDGE_JUMP:
        case HERO_STATE_GIANT_CLANK_JUMP:
        case HERO_STATE_QUICKSAND_JUMP:
            /* No jump for now: takes the change back. */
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
                if (g_hero.in_water != 0 && g_hero.motion.pos.f[2] < g_hero.water_surface_z + 0.5f) {
                    emit_hero_surface_effect_burst(3, 16, 0);
                }
            }
#if HERO_HAS_QUICKSAND
            if (g_hero.state.current == HERO_STATE_QUICKSAND_JUMP)
                play_hero_sound(10, 0);
#endif
            g_hero.smoothed_ground_z = g_hero.motion.pos.f[2];
            g_hero.jump_gravity = g_frame_time_sq * 29.7f;
            g_hero.velocity_key = -1;
            g_hero.air_speed_step_up = g_frame_time_sq * 20.0f;
            g_hero.jump_decel = g_frame_time_sq * 11.0f;
            g_hero.jump_from_ice = g_hero.on_ice_ground;
            g_hero.past_jump_apex = 0;
            g_hero.frames_since_landing = 0;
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
            g_hero.air_turn_rate = g_frame_time * DEG(860);
            g_hero.fall_gravity = 0.0f; /* 0: jump_gravity all the way */
            g_hero.wall_jump_used = 0;
            /* The hero leaves the ground at takeoff_frame, with the speed that just reaches jump_height. While Cross is
               held, for 15 frames at most, the height grows from jump_height_start towards jump_height_max. Frames of
               the animation: apex_anim_frame is shown at the top and target_anim_frame when landing; a fall that is
               too short for that skips to jump_land_anim_frame. */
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
#if HERO_HAS_SWIM
            } else if (g_hero.state.current == HERO_STATE_WATER_JUMP) {
                /* In water below 1.25 deep a jump of about 1.95; in deeper water the speed comes from a table
                   (velocity_keys). */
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
#endif
#if HERO_HAS_BURNING_GROUND
            } else if (g_hero.state.current == HERO_STATE_BURN_JUMP) {
                /* Burnt by the ground: thrown up high, one health less. After landing on it again and again there is
                   no way out. On Orxon the first touch kills; on Blarg Station it can go on. */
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
                    HeroEnterMoveState(HERO_STATE_BURN_DEATH, 1);
                    return 0;
                }
                if (g_current_level_index != LEVEL_BLARG) {
                    if (g_hero.state.prev == HERO_STATE_BURN_JUMP || g_hero.state.prev2 == HERO_STATE_BURN_JUMP ||
                        g_hero.health.hp == 0) {
                        g_hero.sink_jump_count++;
                        if (g_hero.sink_jump_count >= 2 || g_hero.health.hp == 0) {
                            HeroEnterMoveState(HERO_STATE_BURN_DEATH, 1);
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
#endif
#if HERO_HAS_QUICKSAND
            } else if (g_hero.state.current == HERO_STATE_QUICKSAND_JUMP) {
                /* Out of quicksand: as high as they are deep in it, and 1.7 more. */
                float depth;
                g_hero.state.control_mode = HERO_MODE_QUICKSAND;
                if (g_hero.motion.pos.f[2] < g_hero.sink_surface_z) {
                    depth = g_hero.sink_surface_z - g_hero.motion.pos.f[2];
                } else {
                    depth = g_hero.fall_gravity;
                }
                g_hero.jump_height = depth + 1.7f;
                g_hero.takeoff_frame = scale_ticks(5);
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 30.0f;
                g_hero.jump_land_anim_frame = 12.0f;
                g_hero.jump_height_max = depth + 1.75f;
                g_hero.jump_height_start = depth + 1.7f;
                g_hero.jump_rise_frames = scale_ticks(19);
#endif
#if HERO_HAS_GRIND
            } else if (g_hero.state.current == HERO_STATE_GRIND_JUMP) {
                /* Still in the mode GRIND: the hero comes down on the rail again. */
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
                /* GROUND_JUMP_BOOST makes it higher, and near one place even more. */
                if (g_hero.on_jump_boost_ground != 0) {
                    float extra = 4.7f;
                    g_hero.jump_height += extra;
                    g_hero.jump_height_start += extra;
                    g_hero.jump_height_max += extra;
                    g_hero.jump_gravity = g_frame_time_sq * 14.0f;
                    dir = (Vec4A){331.0f, 104.0f, 145.0f};
                    if (fast_vec_dist(&g_hero.motion.pos, &dir) < 10.0f) {
                        extra = 0.7f;
                        g_hero.jump_height += extra;
                        g_hero.jump_height_start += extra;
                        g_hero.jump_height_max += extra;
                    }
                }
#endif
#if HERO_HAS_GRIND
            } else if (g_hero.state.current == HERO_STATE_GRIND_RAIL_TRANSFER) {
                /* Over to the next rail. */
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
#endif
            } else if (g_hero.state.current == HERO_STATE_RUN_JUMP) {
                /* Low when Cross is only tapped. */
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
#if HERO_HAS_GIANT_CLANK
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
                g_hero.air_turn_rate = g_frame_time * DEG(250);
                g_hero.fall_gravity = g_frame_time_sq * 50.0f;
                g_hero.jump_anim_retime_scale = 2.0f;
                g_hero.air_stick_speed = g_frame_time * 4.0f;
#endif
#if HERO_HAS_CLANK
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
#endif
            } else if (g_hero.state.current == HERO_STATE_PACK_JUMP) {
                /* The Heli-Pack: far, with little gravity. */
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
                /* The Thruster-Pack: low, flat and fast. */
                g_hero.jump_height = 1.5f;
                g_hero.takeoff_frame = scale_ticks(5);
                g_hero.jump_capsule_bottom = 0.8f;
                g_hero.apex_anim_frame = 18.0f;
                g_hero.target_anim_frame = 30.0f;
                g_hero.jump_land_anim_frame = 11.0f;
                g_hero.jump_height_max = 1.55f;
                g_hero.jump_height_start = 1.5f;
                g_hero.jump_rise_frames = scale_ticks(1);
                /* These replace the three heights above. */
                g_hero.jump_height = 0.4f;
                g_hero.jump_height_start = 0.4f;
                g_hero.jump_height_max = 0.9f;
                start_moby_trail((int)g_hero.moby, &g_hero.trail);
                add_moby_trail_copy(&g_hero.trail, 40, 2);
                add_moby_trail_copy(&g_hero.trail, 20, 4);
                add_moby_trail_copy(&g_hero.trail, 10, 6);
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
#if HERO_HAS_CLANK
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
#endif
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
                /* Straight up; the speed comes from velocity_keys. */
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
                start_moby_trail((int)g_hero.moby, &g_hero.trail);
                add_moby_trail_copy(&g_hero.trail, 40, 3);
                add_moby_trail_copy(&g_hero.trail, 20, 5);
                g_hero.velocity_keys_active = 1;
                g_hero.velocity_keys_start_frame = scale_ticks(9);
                g_hero.velocity_keys_end_frame = scale_ticks(35) + g_hero.velocity_keys_start_frame;
                g_hero.keyed_apex_anim_frame = 26.0f;
                g_hero.keyed_move_target_frame = 0.0f;
                g_hero.keyed_anim_target_frame = scale_ticks(45);
                g_hero.velocity_keys = hero_state_d_jump_velocity_keys;
                g_hero.can_chain_high_jump = 1;
            } else if (g_hero.state.current == HERO_STATE_HELI_JUMP) {
                /* Straight up; the speed comes from velocity_keys. */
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
                /* Higher when the hero is still near the ground. No takeoff: they are in the air already. */
                float height = 0.7f;
                if (g_hero.ground_distance < 2.0f)
                    height = (2.5f - g_hero.ground_distance) * 0.5f + 0.7f;
                g_hero.jump_capsule_bottom = 0.6f;
                g_hero.apex_anim_frame = 32.0f;
                g_hero.target_anim_frame = 43.0f;
                g_hero.jump_land_anim_frame = 19.0f;
                g_hero.jump_height_max = height + 0.05f;
                g_hero.jump_height = height;
                g_hero.jump_height_start = height;
                g_hero.takeoff_frame = -1;
                g_hero.jump_rise_frames = scale_ticks(14);
                g_hero.jump_anim_retime_scale = 1.0f;
                g_hero.air_stick_speed = g_frame_time * 3.5f;
                g_hero.glide_min_frames = scale_ticks(30);
            } else if (g_hero.state.current == HERO_STATE_HIGH_JUMP) {
                /* Crouch, a push of the stick and Cross: a somersault backwards or to a side. */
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
#if HERO_HAS_SWIM
                } else if (g_hero.state.current == HERO_STATE_WATER_JUMP) {
                    set_hero_animation(HERO_ANIM_WATER_JUMP, 1, -1.0f);
#endif
#if HERO_HAS_BURNING_GROUND
                } else if (g_hero.state.current == HERO_STATE_BURN_JUMP) {
                    set_hero_animation(HERO_ANIM_BURN_JUMP, 0, scale_ticks(4));
#endif
#if HERO_HAS_QUICKSAND
                } else if (g_hero.state.current == HERO_STATE_QUICKSAND_JUMP) {
                    set_hero_animation(HERO_ANIM_JUMP, 0, scale_ticks(5));
#endif
#if HERO_HAS_GRIND
                } else if (g_hero.state.current == HERO_STATE_GRIND_JUMP) {
                    set_hero_animation(HERO_ANIM_GRIND_JUMP, 4, scale_ticks(5));
#endif
#if HERO_HAS_GRIND
                } else if (g_hero.state.current == HERO_STATE_GRIND_RAIL_TRANSFER) {
                    int anim = HERO_ANIM_RAIL_TRANSFER;
                    if (DEG(90) < FastDiffRots(g_hero.motion.rot.f[2],
                                               fast_atan2(g_hero.rail_point.f[0] - g_hero.prev_rail_point.f[0],
                                                          g_hero.rail_point.f[1] - g_hero.prev_rail_point.f[1])))
                        anim = HERO_ANIM_RAIL_TRANSFER_BACK;
                    set_hero_animation(anim, 0, scale_ticks(5));
#endif
                } else if (g_hero.state.current == HERO_STATE_RUN_JUMP) {
                    int anim = HERO_ANIM_RUN_JUMP;
                    int frame = truncate_float_to_s32(g_hero.anim_frame);
                    if (return_hero_animation_id_unchanged(moby->seq) == HERO_ANIM_WALK + 1)
                        anim = hero_run_jump_anim_ids[frame];
                    set_hero_animation(anim, 0, scale_ticks(5));
#if HERO_HAS_GIANT_CLANK
                } else if (g_hero.state.current == HERO_STATE_GIANT_CLANK_JUMP) {
                    set_hero_animation(GIANT_CLANK_ANIM_JUMP, 0, scale_ticks(8));
#endif
#if HERO_HAS_CLANK
                } else if (g_hero.state.current == HERO_STATE_CLANK_JUMP) {
                    set_hero_animation(CLANK_ANIM_JUMP, 5, scale_ticks(5));
#endif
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
#if HERO_HAS_CLANK
                } else if (g_hero.state.current == HERO_STATE_CLANK_LEDGE_JUMP) {
                    set_hero_animation(CLANK_ANIM_LEDGE_JUMP, 0, scale_ticks(4));
#endif
                } else if (g_hero.state.current == HERO_STATE_WALL_JUMP) {
                    set_hero_animation(HERO_ANIM_WALL_JUMP, 2, scale_ticks(7));
                } else if (g_hero.state.current == HERO_STATE_THRUSTER_JUMP) {
                    set_hero_animation(HERO_ANIM_THRUSTER_JUMP, 0, scale_ticks(5));
                } else if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP) {
                    set_hero_animation(HERO_ANIM_DOUBLE_JUMP, 3, scale_ticks(7));
                    g_hero.anim_speed = frame_scale * 0.8f;
                } else if (g_hero.state.current == HERO_STATE_HELI_JUMP) {
                    set_hero_animation(HERO_ANIM_HELI_JUMP, 0, scale_ticks(5));
                } else if (g_hero.state.current == HERO_STATE_HIGH_JUMP) {
                    int anim;
                    if (g_hero.high_jump_dir == STICK_FORWARD)
                        g_hero.high_jump_dir = STICK_LEFT;
                    anim = g_hero.high_jump_dir + HERO_ANIM_HIGH_JUMP;
                    if (gCheats[CHEAT_MIRRORED_HERO] != 0) {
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
        /* Attacks. attack_record is the row of attack_records with the frames of the swing. */
        case HERO_STATE_WRENCH_COMBO:
        case HERO_STATE_WRENCH_SLAM:
        case HERO_STATE_WRENCH_THROW:
        case HERO_STATE_WALLOPER_ATTACK:
        case HERO_STATE_GLOVE_THROW:
        case HERO_STATE_CLANK_ATTACK:
            g_hero.state.control_mode = HERO_MODE_ATTACK;
            g_hero.speed_scale = 1.0f;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.heading_locked = 0;
            g_hero.melee_target = 0;
            g_hero.wrench_hit_latch = 0;
            switch (g_hero.state.current) {
                /* From the air, down on the ground. */
                case HERO_STATE_WRENCH_SLAM:
                    COUNT_USE(usage_stats[USAGE_WRENCH_SLAM])
                    g_hero.camera_id = HERO_CAMERA_JUMP;
                    g_hero.attack_record = HERO_ATTACK_SLAM;
                    g_hero.saved_item[0] = 0;
                    update_hero_target_heading(8.0f, DEG(60), -1.0f);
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
                            MobyBlendAnimation(wrench, WRENCH_ANIM_SLAM, 4, blend + 2);
                    }
                    break;
                /* Throws the wrench (hero_update_movement lets it go). */
                case HERO_STATE_WRENCH_THROW:
                    COUNT_USE(usage_stats[USAGE_WRENCH_THROW])
                    COUNT_USE(item_usage[37]) /* no item has this number */
                    g_hero.attack_record = HERO_ATTACK_WRENCH_THROW;
                    g_hero.saved_item[0] = 0;
                    update_hero_target_heading(14.0f, DEG(30), -1.0f);
                    g_hero.wrench_throw_flip = g_hero.wrench_throw_flip == 0;
                    if (play_anim) {
                        int blend = scale_ticks(10);
                        if (g_hero.moby->next_seq == HERO_ANIM_WRENCH_THROW)
                            blend = scale_ticks(3);
                        if (g_hero.state.prev == HERO_STATE_LOOK)
                            blend = scale_ticks(17);
                        set_hero_animation(HERO_ANIM_WRENCH_THROW, 0, blend);
                        hero_queue_sequence(6, 21);
                    }
                    break;
                /* The Walloper. */
                case HERO_STATE_WALLOPER_ATTACK:
                    if (g_hero.items[0].moby == 0)
                        break;
                    if (play_anim) {
                        set_hero_animation(HERO_ANIM_WALLOPER_ATTACK, 4, -1.0f);
                        MobyBlendAnimation(g_hero.items[0].moby, 3, 4, -1);
                    }
                    update_hero_target_heading(11.0f, DEG(50), -1.0f);
                    break;
                /* Up to three swings in a row; each goes on from the last when Square came in time. */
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
                    update_hero_target_heading(5.0f, DEG(45), DEG(45));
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
                            MobyBlendAnimation(wrench, swing + WRENCH_ANIM_COMBO, start_frame, blend);
                    }
                    break;
                }
#if HERO_HAS_CLANK
                /* Two punches in a row. */
                case HERO_STATE_CLANK_ATTACK: {
                    HeroAttack *attack = &attack_records[g_hero.attack_record];
                    int swing = 0;
                    if ((g_hero.state.prev_control_mode == HERO_MODE_ATTACK ||
                         (g_hero.state.prev2_control_mode == HERO_MODE_ATTACK &&
                          (unsigned int)(g_hero.moby->next_seq - CLANK_ANIM_ATTACK) < 2)) &&
                        attack->kind == 0 && g_hero.anim_frame < (float)attack->chain_frame) {
                        swing = (attack->swing + 1) % 2;
                    }
                    g_hero.attack_record = swing + HERO_ATTACK_CLANK;
                    update_hero_target_heading(5.0f, DEG(45), DEG(45));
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
#endif
                /* Throws with a glove. The Bomb Glove turns the hero to its target. */
                case HERO_STATE_GLOVE_THROW:
                    if (play_anim)
                        set_hero_animation(HERO_ANIM_GLOVE_THROW, 7, scale_ticks(9));
                    if (g_hero.items[0].item_id == ITEM_BOMB_GLOVE && g_hero.throw_target != 0) {
                        g_hero.heading_locked = 1;
                        g_hero.attack_target_yaw = fast_atan2(g_hero.throw_target->pos.x - g_hero.motion.pos.f[0],
                                                              g_hero.throw_target->pos.y - g_hero.motion.pos.f[1]);
                    }
                    break;
            }
            break;
#if HERO_HAS_MAGNEBOOTS
        /* The wrench on a magnet path: two swings by turns. */
        case HERO_STATE_MAGNET_ATTACK:
            g_hero.state.control_mode = HERO_MODE_ATTACK;
            g_hero.wrench_hit_latch = 0;
            if (g_hero.state.prev == HERO_STATE_MAGNET_ATTACK) {
                int next = HERO_ATTACK_MAGNET;
                if (attack_records[g_hero.attack_record].swing == 0)
                    next = HERO_ATTACK_MAGNET + 1;
                g_hero.attack_record = next;
            } else {
                g_hero.attack_record = HERO_ATTACK_MAGNET;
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
                        MobyBlendAnimation(wrench, swing + WRENCH_ANIM_ATTACK, start_frame, blend);
                }
            }
            break;
#endif
#if HERO_HAS_GRIND
        /* The wrench on a rail: two swings by turns, in the rows of the first two combo swings. */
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
                    MobyBlendAnimation(wrench, g_hero.attack_record + WRENCH_ANIM_ATTACK, 0, blend);
            }
            break;
#endif
        /* The wrench hit something hard and throws the hero back. */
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
                    MobyBlendAnimation(wrench, swing + WRENCH_ANIM_BOUNCE, 5, blend);
            }
            break;
        /* A long jump with a pack ended at a wall, faster than 7 per second. */
        case HERO_STATE_WALL_BONK:
            g_hero.state.control_mode = HERO_MODE_PUSHBACK;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.pushback_yaw = FastAddRots(g_hero.motion.rot.f[2], DEG(180));
            g_hero.ground_speed = g_frame_time * 9.0f;
            if (play_anim)
                set_hero_animation(HERO_ANIM_WALL_BONK, 5, scale_ticks(8));
            break;
        /* Hurt: half the speed, plus the push of the hit from hero_check_damage. Nothing hurts for 77 frames. */
        case HERO_STATE_HURT: {
            HitMessage *hit;
            g_hero.state.control_mode = HERO_MODE_HURT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            scale_hero_motion(0.5f);
            g_hero.hurt_glow_timer = scale_ticks(45);
            qcopy(&g_hero.motion.velocity, &g_hero.motion.resolved_velocity);
            ClampVectorLength(&g_hero.motion.velocity, g_frame_time * 7.0f);
            hit = MobyGetHitMessage(g_hero.moby, HIT_HURTS_HERO, 0);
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
#if HERO_HAS_QUICKSAND
        /* Stuck in quicksand and going down. Cross jumps out; sink_jump_count limits how often in a row. */
        case HERO_STATE_QUICKSAND_STUCK:
            if (g_hero.state.prev == HERO_STATE_QUICKSAND_JUMP ||
                (g_hero.state.prev2 == HERO_STATE_QUICKSAND_JUMP && g_hero.state.prev_control_mode != HERO_MODE_IDLE &&
                 g_hero.state.prev != HERO_STATE_JUMP)) {
                g_hero.sink_jump_count++;
            } else {
                g_hero.sink_jump_count = 0;
            }
            g_hero.state.control_mode = HERO_MODE_QUICKSAND;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            play_hero_sound(9, 0);
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            g_hero.target_speed = 0.0f;
            g_hero.ground_speed = 0.0f;
            if (play_anim)
                set_hero_animation(HERO_ANIM_QUICKSAND, 0, scale_ticks(8));
            break;
        /* Goes under for good, in deadly ground or without health, and starts again. */
        case HERO_STATE_DEADLY_GROUND_SINK:
            g_hero.state.control_mode = HERO_MODE_QUICKSAND;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_current_level_index == LEVEL_QUARTU)
                spawn_hero_radial_particle_burst();
            g_hero.collision_off_frames = 10000; /* until the hero starts again */
            play_hero_sound(9, 0);
            g_hero.rand_timer.range = HERO_BLINK_RANGE;
            if (play_anim)
                set_hero_animation(HERO_ANIM_QUICKSAND, 0, scale_ticks(8));
            break;
#endif
#if HERO_HAS_BURNING_GROUND
        /* Burnt to death by the ground. On Blarg Station they die like anywhere else, but the colour fades. */
        case HERO_STATE_BURN_DEATH:
            if (g_current_level_index == LEVEL_BLARG) {
                int red;
                int green;
                int blue;
                HeroEnterMoveState(HERO_STATE_DYING, 1);
                g_hero.color_fade_active = 1;
                get_moby_color(g_hero.moby, &red, &green, &blue);
                g_hero.tint_color = (blue << 16) | ((green << 8) | 0x80000000) | red;
                return 0;
            }
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.health.hp = 0;
            g_hero.collision_off_frames = 10000; /* until the hero starts again */
            g_hero.sink_surface_z = g_hero.ground_z.f;
            play_hero_sound(9, 0);
            if (play_anim)
                set_hero_animation(HERO_ANIM_QUICKSAND, 0, scale_ticks(8));
            break;
#endif
#if HERO_HAS_CLANK
        /* The player is Clank. The states mirror those of Ratchet. */
        case HERO_STATE_CLANK_BURN_DEATH: {
            Moby *ratchet;
            g_hero.state.control_mode = HERO_MODE_DYING;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.health.hp = 0;
            g_hero.collision_off_frames = 10000; /* until the hero starts again */
            g_hero.sink_surface_z = g_hero.ground_z.f;
            ratchet = g_hero.own_moby;
            qcopy(&ratchet->pos, &g_hero.motion.pos);
            Moby_PlaySound(9, 0, (int)ratchet);
            if (play_anim)
                set_hero_animation(CLANK_ANIM_BURN_DEATH, 0, scale_ticks(8));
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
        /* Cross held in the air: glides down slowly, as PACK_GLIDE. */
        case HERO_STATE_CLANK_GLIDE:
            g_hero.state.control_mode = HERO_MODE_GLIDE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_frame_time * 4.5f < g_hero.motion.full_speed) {
                scale_hero_motion(g_frame_time * 4.5f / g_hero.motion.full_speed);
            }
            qcopy(&g_hero.motion.velocity, &g_hero.motion.displacement);
            if (play_anim)
                set_hero_animation(CLANK_ANIM_GLIDE, 0, scale_ticks(12));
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
                set_hero_animation(CLANK_ANIM_WALK, 0, scale_ticks(8));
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
#endif
#if HERO_HAS_GIANT_CLANK
        /* The player is Giant Clank. The health is Hero.vehicle_hp; hero_check_damage takes it. */
        case HERO_STATE_GIANT_CLANK_IDLE:
            g_hero.state.control_mode = HERO_MODE_IDLE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (play_anim)
                set_hero_animation(GIANT_CLANK_ANIM_IDLE, 0, scale_ticks(15));
            break;
        /* Three punches by turns. A pause below 10 frames does not break the row. */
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
#endif
        /* Ratchet wears the Hologuise: only walking, a gesture, and the bad ends of it. Walks at 1.5 per second. */
        case HERO_STATE_HOLOGUISE_IDLE:
            g_hero.state.control_mode = HERO_MODE_IDLE;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
#if HERO_HAS_V200_FIXES
            if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                HeroEnterMoveState(HERO_STATE_HOLOGUISE_SLIP, 1);
                return 0;
            }
#endif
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
#if HERO_HAS_V200_FIXES
            if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                HeroEnterMoveState(HERO_STATE_HOLOGUISE_SLIP, 1);
                return 0;
            }
#endif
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
        /* Hurt on a rail: one health less, a hop, almost no speed, but stays on the rail. */
        case HERO_STATE_GRIND_HURT:
            g_hero.state.control_mode = HERO_MODE_GRIND;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            if (g_hero.rail_off_frames == 0)
                hero_change_health(1);
            g_hero.invulnerable_frames = scale_ticks(77);
            g_hero.grind_recoil_speed = g_frame_time * 2.5f;
            if (g_frame_time * 2.5f < g_hero.grind_base_speed)
                g_hero.grind_base_speed = g_frame_time * 2.5f;
            g_hero.grind_slope_speed.i = 0;
            clear_vector(&g_hero.motion.velocity);
            clear_vector(&g_hero.motion.displacement);
            g_hero.motion.velocity.f[2] = g_frame_time * 10.0f;
            if (play_anim)
                set_hero_animation(HERO_ANIM_HURT, 2, -3.0f);
            break;
        /* Stands still while the player steers the missile. */
        case HERO_STATE_VISIBOMB:
            g_hero.state.control_mode = HERO_MODE_NO_CONTROL;
            g_hero.item_use_locked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(10));
            break;
        /* First person with a weapon in the hand: the update of a weapon turns HERO_STATE_LOOK into this. */
        case HERO_STATE_LOOK_WITH_WEAPON:
            g_hero.camera_id = HERO_CAMERA_LOOK_WITH_WEAPON;
            g_hero.state.control_mode = HERO_MODE_IDLE;
            if (return_hero_animation_id_unchanged(g_hero.moby->next_seq) != hero_idle_sequence(1)) {
                set_hero_animation(hero_idle_sequence(1), 0, scale_ticks(5));
            }
            break;
        /* Calls a sand mouse with the Sonic Summoner. */
        case HERO_STATE_STAND_STILL_31:
            g_hero.state.control_mode = HERO_MODE_NO_CONTROL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(10));
            break;
        /* A camera shows something. Items go away. */
        case HERO_STATE_STAND_STILL:
            g_hero.state.control_mode = HERO_MODE_NO_CONTROL;
            g_hero.item_use_locked = 1;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            cancel_hero_item_animation();
            set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(10));
            break;
        /* Nothing starts it. */
        case HERO_STATE_ITEM_RELEASE_WAIT_39:
            g_hero.state.control_mode = HERO_MODE_ITEM_RELEASE_WAIT;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(10));
            break;
        /* In a turret or a ship, which moves the hero. */
        case HERO_STATE_RIDE:
            g_hero.state.control_mode = HERO_MODE_NO_CONTROL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.item_select_blocked = 1;
            g_hero.tilt_disabled = 1;
            g_hero.item_use_locked = 1;
            if (play_anim)
                set_hero_animation(hero_idle_sequence(0), 0, -1.0f);
            break;
        /* Held in the beam of the Snagglebeast (Umbris): cannot move by themselves. */
        case HERO_STATE_BEAM_HELD:
            g_hero.state.control_mode = HERO_MODE_NO_CONTROL;
            g_hero.camera_id = HERO_CAMERA_FOLLOW;
            g_hero.item_select_blocked = 1;
            g_hero.item_use_locked = 1;
            clear_vector(&g_hero.motion.velocity);
            if (play_anim)
                set_hero_animation(HERO_ANIM_FALL, 0, -1.0f);
            break;
#if HERO_HAS_CRANK
        /* Turns a crank with the wrench. */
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
                MobyBlendAnimation(wrench, WRENCH_ANIM_CRANK, 2, blend + scale_ticks(5));
            break;
        }
#endif
        /* Movies, scenes and the vendor. Nothing starts CUTSCENE_99. */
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
    /* Off the magnet path, off the rail, out of the water: the shoes from before come back. */
    if (g_hero.magnet_mode == 0 && g_hero.items[1].item_id == ITEM_MAGNEBOOTS && g_hero.saved_item[1] != 0) {
        g_hero.restore_item[1] = 1;
    }
    if (g_hero.state.control_mode != HERO_MODE_GRIND && g_hero.items[1].item_id == ITEM_GRINDBOOTS &&
        g_hero.saved_item[1] != 0) {
        g_hero.restore_item[1] = 1;
    }
    if (is_hero_in_water_or_dying() == 0) {
        if (g_hero.items[1].item_id == 0 && g_hero.saved_item[1] != 0) {
            g_hero.restore_item[1] = 1;
        }
    }
    if (g_hero.state.control_mode == HERO_MODE_DYING) {
        cancel_hero_item_animation();
        g_hero.item_use_locked = 1;
    }
    /* The sounds that go on belong to the mode. */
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
