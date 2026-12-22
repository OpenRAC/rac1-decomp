/* The hero's whole frame, for Ratchet; the other bodies go through update_hero_in_vehicle_mode. First the moves
   (hero_update, and hero_update_transitions, which changes state), then what the joints should do on top of the
   animation, then the mobys of the hero and the items, then looks, help and cheats. A level is 1024 units wide:
   within 2 of its border the screen fades to black and the hero starts again. The body of
   coordinate_hero_frame_update, for every level: see hero_features.h. */
/* Calls update_hero_item_slot_blends, update_hero_held_items_and_orientation and update_hero_condition_animation.
   begin_draw_frame calls three others and is the same otherwise, so the two have one symbol. */
#define pose_hero_items begin_draw_frame
    if (g_hero.motion.pos.f[0] < MAP_EDGE_MIN || g_hero.motion.pos.f[1] < MAP_EDGE_MIN ||
        g_hero.motion.pos.f[0] > MAP_EDGE_MAX || g_hero.motion.pos.f[1] > MAP_EDGE_MAX) {
        FadeToBlack(scale_ticks(16));
        g_hero.fall_fade_pending = 1;
        return;
    }
    g_hero.glow_draw_queued = 0;
    g_hero.draw_queue_count = 0;
    if (g_hero.vehicle_mode != HERO_AS_RATCHET) {
        update_hero_in_vehicle_mode();
        return;
    }
    advance_hero_animation();
    hero_update();
    apply_hero_ground_effects();
    check_ledge_grab();
#if HERO_HAS_GRIND
    find_grind_rail();
#endif
#if HERO_HAS_ZIPLINE
    find_hanging_rail();
#endif
    hero_update_transitions();
    if (g_hero.vehicle_mode != HERO_AS_RATCHET) {
        return;
    }
    update_hero_delayed_voice_requests();
    update_hero_easing_targets_and_point_effects();
    lift_hero_arms_near_wall();
    update_hero_head_look();
    update_hero_target_tracking();
    update_hero_idle_tail();
    update_hero_rotation_targets_and_random_manipulators();
    update_hero_glow_and_extra_manipulators();
    bend_hero_to_real_down();
    update_hero_easing_records();
    update_hero_moby();
    update_hero_world_matrices(0);
    update_hero_equipped_items();
    pose_hero_items();
    update_screen_fade();
    apply_hero_and_item_scale_sequence();
    check_hero_item_reward_conditions();
    update_metal_detector_hud();
    dispatch_hero_animation_timed_events();
    scan_hero_input_sequences();
    Profile_Mark(g_hero.moby);
    if (g_hero.state.control_mode != HERO_MODE_HOVERBOARD && g_hero.state.current != HERO_STATE_RIDE) {
        reveal_map_around_position(&g_hero.motion.pos);
    }
    apply_env_zone_lighting(g_hero.moby);
    update_hero_color_and_item_tint();
    update_hero_moby_probed_height_bounds();
