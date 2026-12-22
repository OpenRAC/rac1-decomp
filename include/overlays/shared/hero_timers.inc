/* The last part of hero_update: tilts the hero (update_hero_tilt), counts all their timers, and works out a few
   places that others use. A hero lower than 1 unit in the level starts again, after a fade to black. The Hologuise
   goes on or off when vehicle_toggle_timer runs out; a Square press in those 18 frames, when it comes off, puts the
   wrench in the hand. still_frames counts how long a falling hero has not really moved, by the last 8 steps: stuck.
   reach_distance and reach_height are how far bolts and the like come to them, four times as far and 2.6 times as
   high with the Bolt Grabber, which does nothing for either Clank. near_ground_point is just over the ground under a
   hero who is less than 4 units over it, or else their middle. The body of update_hero_timers_and_reach_state, for
   every level: see hero_features.h. */
    Vec4 moves;
    Vec4 moved;
    struct Moby *hologuise;
    s32 i;
    s32 at;
    s32 samples;

    if (g_hero.tilt_disabled == 0) {
        update_hero_tilt();
    }
    g_hero.state_timer++;
    g_hero.control_mode_timer++;
    g_hero.step_frames++;
    g_hero.anim_seq_frames++;
    fast_dec_timer(&g_hero.move_lock_timer);
    fast_dec_timer(&g_hero.invulnerable_frames);
    FastDecTimer(&g_hero.item_select_unlock_timer);
    fast_dec_timer(&g_hero.long_jump_lockout);
    FastDecTimer(&g_hero.jump_lockout_timer);
    FastDecTimer(&g_hero.dive_lockout);
    fast_dec_timer(&g_hero.wall_jump_window);
    FastDecTimer(&g_hero.ledge_ahead_timer);
    FastDecTimer(&g_hero.ledge_probe_cooldown);
    FastDecTimer(&g_hero.rail_grab_lockout);
    FastDecTimer(&g_hero.rail_catch_grace);
    FastDecTimer(&g_hero.rail_grab_cooldown);
    FastDecTimer(&g_hero.grapple_lockout_timer);
    fast_dec_timer(&g_hero.collision_off_frames);
    fast_dec_timer(&g_hero.item_release_timer);
    fast_dec_timer(&g_hero.jump_buffer_lockout);
    FastDecTimer(&g_hero.fidget_cooldown);
    FastDecTimer(&g_hero.slide_timer);
    FastDecTimer(&g_hero.hurt_glow_timer);
    FastDecTimer(&g_hero.wall_push_timer);
    FastDecTimer(&g_hero.carried_timer);
    FastDecTimer(&g_hero.jump_lock_timer);
    FastDecTimer(&g_hero.condition_anim_timer);
    FastDecTimer(&g_hero.path_push_timer);
    FastDecTimer(&g_hero.item_hold_up_timer);
    FastDecTimer(&g_hero.ground_tilt_timer);
    if (!(g_controller_state.held & (PAD_L2 | PAD_L1))) {
        g_hero.unk_1EC = 0;
    }
    if (g_hero.item_anim_active != 0) {
        g_hero.item_anim_frames++;
    } else {
        g_hero.item_anim_frames = 0;
    }
    if (g_controller_state.no_direction != 0) {
        g_hero.stick_held_frames = 0;
        g_hero.stick_idle_frames++;
    } else {
        g_hero.stick_idle_frames = 0;
        g_hero.stick_held_frames++;
    }
    if (g_hero.vehicle_toggle_timer != 0 && FastDecTimer(&g_hero.vehicle_toggle_timer) != 0 && g_hero.health.hp != 0 &&
        level_game_mode_s == GAME_MODE_PLAY) {
        if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
            exit_hero_vehicle_mode();
            if (pad_pressed_within(PAD_SQUARE, scale_ticks(HOLOGUISE_TOGGLE_FRAMES), 0)) {
                g_hero.force_slot0_item8 = 1;
            }
        } else {
            hologuise = CreateMoby(CLASS_HOLOGUISE);
            g_hero.hologuise_moby = hologuise;
            if (hologuise != 0) {
                qcopy(&hologuise->pos, &g_hero.motion.pos);
                qcopy(&hologuise->rot, &g_hero.motion.rot);
                hologuise->draw_dist = 64;
                ((struct Moby *)g_hero.hologuise_moby)->visible = 1;
                ((struct Moby *)g_hero.hologuise_moby)->glow_color = 0;
                ((struct Moby *)g_hero.hologuise_moby)->spawn_frame = g_hero.moby->spawn_frame;
                moby_build_matrix(g_hero.hologuise_moby);
                enter_hero_vehicle_mode(HERO_AS_HOLOGUISE, HERO_STATE_HOLOGUISE_IDLE, g_hero.hologuise_moby);
            }
        }
    }
    if (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
#if HERO_HAS_GIANT_CLANK
        FastDecTimer(&g_hero.vehicle_triangle_cooldown);
#endif
    }
    for (i = 0; i < 5; i++) {
        fast_dec_timer(&hero_countdown_records[i].wait_timer);
    }
    g_hero.current_path_dist = 9999.0f;
    /* A falling hero who has not really moved in the last 8 steps is stuck: still_frames. */
    if (g_hero.air_frames.s != 0 && gravity_z(&g_hero.motion.velocity) < 0.0f) {
        if (g_hero.pos_history_count != HERO_POS_HISTORY)
            goto skip;
        clear_u64_value(&moves);
        samples = 8;
        for (i = 0; i < samples; i++) {
            at = g_hero.pos_history_index - i;
            {
                s32 a = (at + 31) % 32;
                s32 b = (at + 30) % 32;
                FastVecSub(&moved, &g_hero.pos_history[a], &g_hero.pos_history[b]);
            }
            FastVecAdd(&moves, &moves, &moved);
        }
        FastVecScale(&moves, &moves, 1.0f / (f32)samples);
        if (FastVecLength(&moves) < g_frame_time) {
            g_hero.still_frames++;
            goto skip;
        }
    }
    g_hero.still_frames = 0;
skip:
    push_hero_off_wall();
    switch (g_hero.vehicle_mode) {
#if HERO_HAS_CLANK
        case HERO_AS_CLANK:
            transform_hero_local_offset_to_world(&g_hero.motion.body_center, 0.0f, 0.0f, 0.4f);
            g_hero.reach_distance = 2.125f;
            g_hero.reach_height = 1.25f;
            break;
#endif
#if HERO_HAS_GIANT_CLANK
        case HERO_AS_GIANT_CLANK:
            transform_hero_local_offset_to_world(&g_hero.motion.body_center, 0.0f, 0.0f, 4.0f);
            g_hero.reach_distance = 15.0f;
            g_hero.reach_height = 3.0f;
            break;
#endif
        default:
            transform_hero_local_offset_to_world(&g_hero.motion.body_center, 0.0f, 0.0f, 0.7f);
            if (gHaveBoltGrabber) {
                g_hero.reach_distance = 12.0f;
                g_hero.reach_height = 4.5f;
            } else {
                g_hero.reach_distance = 3.0f;
                g_hero.reach_height = 1.75f;
            }
            break;
    }
    {
        f32 z = g_hero.ground_z.f;
        if (g_hero.motion.pos.f[2] - z < 4.0f) {
            qcopy(&g_hero.motion.near_ground_point, &g_hero.motion.pos);
            g_hero.motion.near_ground_point.f[2] = z + 0.5f;
        } else {
            qcopy(&g_hero.motion.near_ground_point, &g_hero.motion.body_center);
        }
    }
    if (g_hero.motion.pos.f[2] < 1.0f) {
        count_hero_death();
    }
