/* The body of hero_update_transitions, for every level: looks whether the state the hero is in ends, and
   which one comes next. Each level's file includes it with its own names for the
   level's data and functions, and hero_features.h switches its parts on and off. */
    Moby *moby;
    int prev_mode;
    int prev_step;
    int prev_anim;
    float v0[4] __attribute__((aligned(16)));
    float v1[4] __attribute__((aligned(16)));

    moby = g_hero.moby;
    prev_mode = g_hero.state.control_mode;
    prev_step = g_hero.state.step;
    prev_anim = moby->next_seq;
    /* A hit chooses the state itself. */
    if (hero_check_damage(1) == 0) {
        /* No health left while standing or running. In the air, the landing does this. */
        if (g_hero.health.hp <= 0 && g_hero.state.control_mode != HERO_MODE_DYING &&
            (g_hero.state.current == HERO_STATE_IDLE || g_hero.state.current == HERO_STATE_RUN)) {
            HeroEnterMoveState(HERO_STATE_DYING, 1);
        } else if (process_hero_equipped_item_input() == 0 &&
#if HERO_HAS_SWIM
                   try_enter_hero_water_state() == 0 && try_transition_hero_water_state() == 0 &&
#endif
                   try_start_hero_weapon_fire_state() == 0) {
            /* Triangle opens the quick select. */
            if ((g_controller_state.pressed & PAD_TRIANGLE) || (g_controller_state.pressed_unmasked & PAD_TRIANGLE)) {
                if (g_hero.items[0].switch_lock != HERO_SWITCH_LOCKED && level_help_message_owner == 0 &&
                    (g_hero.item_use_locked == 0 || g_hero.vehicle_mode == HERO_AS_CLANK ||
                     g_hero.item_select_unlock_timer != 0) &&
                    (g_hero.item_select_blocked == 0 || g_hero.vehicle_mode == HERO_AS_CLANK ||
                     g_hero.item_select_unlock_timer != 0)) {
                    switch (g_hero.vehicle_mode) {
                        case HERO_AS_RATCHET:
                        case HERO_AS_HOLOGUISE: {
                            int id;

                            if (g_hero.quick_swap_tap_window != 0) {
                                g_hero.item_selector_timer = scale_ticks(27);
                            } else {
                                g_hero.item_selector_timer = scale_ticks(15);
                            }
                            show_hud_element(HUD_SLOT_SELECTOR, 0, (int)init_quick_select, (int)update_quick_select,
                                             (int)draw_quick_select, 0, 0);
                            id = show_health_hud();
                            hud_keep_visible(id, scale_ticks(180));
                            id = show_hud_element(HUD_SLOT_BOLTS, HUD_ICON_BOLTS, (int)init_bolt_hud,
                                                  (int)update_bolt_hud, (int)draw_bolt_hud, (int)&gBolts, 9999999);
                            hud_keep_visible(id, scale_ticks(180));
                        } break;
#if HERO_HAS_CLANK
                        case HERO_AS_CLANK:
                            show_hud_element(HUD_SLOT_SELECTOR, 0, (int)init_gadgebot_selector,
                                             (int)update_gadgebot_selector, (int)draw_gadgebot_selector, 0, 0);
                            break;
#endif
                    }
                }
            }
            /* Two short taps of Triangle swap to the last item. */
            FastDecTimer(&g_hero.quick_swap_tap_timer);
            FastDecTimer(&g_hero.quick_swap_tap_window);
            if (g_controller_state.pressed & PAD_TRIANGLE) {
                g_hero.quick_swap_tap_timer = scale_ticks(20);
            }
            if ((g_hero.quick_swap_tap_timer != 0 || g_hero.quick_swap_tap_window != 0) &&
                (g_controller_state.raw_released & PAD_TRIANGLE)) {
                if (g_hero.quick_swap_tap_window == 0) {
                    g_hero.quick_swap_tap_window = scale_ticks(20);
                } else {
                    int next = quick_swap_item;
                    if (g_hero.items[0].item_id == ITEM_WRENCH) {
                        next = chosen_items;
                    }
                    if (next != 0 && g_hero.items[0].item_id != quick_swap_item) {
                        COUNT_USE(usage_stats[USAGE_QUICK_SWAP])
                        g_hero.pending_item[0] = next;
                        g_hero.quick_swap_tap_timer = 0;
                        g_hero.quick_swap_tap_window = 0;
                    }
                }
            }
            /* Below the floor of the level. */
            if (level_death_height > g_hero.motion.pos.f[2] && g_hero.ground_distance > 2.0f &&
                g_hero.vehicle_mode != HERO_AS_GIANT_CLANK && g_hero.state.current != HERO_STATE_FATAL_FALL) {
                HeroEnterMoveState(HERO_STATE_FATAL_FALL, 1);
            } else {
                /* What may follow the state the hero is in. */
                switch (g_hero.state.current) {
                    /* Standing still: plays the idle moves, and leaves for any action the pad asks for. */
                    case HERO_STATE_IDLE:
                        if (g_controller_state.held & (PAD_L2 | PAD_L1)) {
                            HeroEnterMoveState(HERO_STATE_LOOK, 1);
                            break;
                        }
                        clear_hero_queued_animation();
                        if (g_hero.hover_active != 0) {
                            if (g_hero.magnet_mode == 0 || item_available[ITEM_MAGNEBOOTS] == 0) {
                                HeroEnterMoveState(HERO_STATE_THRUSTER_HOVER, 1);
                                break;
                            }
                        }
                        {
                            int may_fidget;
                            Moby *m;
                            int anim;

                            may_fidget = 1;
                            if (hero_slot_item_id(0) == ITEM_METAL_DETECTOR) {
                                if (g_hero.moby->next_seq != hero_idle_sequence(0)) {
                                    set_hero_animation(hero_idle_sequence(0), 0, -2.0f);
                                }
                                may_fidget = 0;
                            }
#if HERO_HAS_ICE
                            if (g_hero.on_ice_ground != 0) {
                                may_fidget = 0;
                            }
#endif
                            if (g_hero.items[3].state == HERO_ITEM_READY) {
                                m = g_hero.items[3].moby;
                                if (m != 0 && (m->anim_flags & MOBY_ANIM_LOOPED) && m->next_seq != 1) {
                                    MobyBlendAnimation(m, 1, 0, scale_ticks(7));
                                }
                                m = g_hero.items[3].moby2;
                                if (m != 0 && (m->anim_flags & MOBY_ANIM_LOOPED) && m->next_seq != 1) {
                                    MobyBlendAnimation(m, 1, 0, scale_ticks(7));
                                }
                            }
                            if (DEG(35) < hero_joint_eases[HERO_JOINT_HEAD].rot.f[2] ||
                                hero_joint_eases[HERO_JOINT_HEAD].rot.f[1] > DEG(25)) {
                                m = g_hero.items[3].moby;
                                if (m != 0 && m->next_seq != 1) {
                                    MobyBlendAnimation(m, 1, 0, scale_ticks(12));
                                }
                                m = g_hero.items[3].moby2;
                                if (m != 0 && m->next_seq != 1) {
                                    MobyBlendAnimation(m, 1, 0, scale_ticks(12));
                                }
                            }
                            anim = return_hero_animation_id_unchanged(moby->next_seq);
                            if (anim == hero_idle_sequence(0) && may_fidget) {
                                int fidget;

                                if (pick_idle_fidget(&fidget)) {
                                    HeroIdleFidget *rec;

                                    g_hero.fidget_index = fidget;
                                    rec = &idle_fidgets[fidget];
                                    g_hero.fidget_cooldown = scale_ticks(120);
                                    rec->wait_timer = scale_frames(rec->wait) * 60.0f;
                                    if (rec->is_state != 0) {
                                        HeroEnterMoveState(HERO_STATE_FIDGET, 1);
                                    } else {
                                        set_hero_animation(rec->anim, 0, scale_ticks(12));
                                    }
                                }
                            } else if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                                int keep = 0;
                                if (g_hero.item_anim_active != 0 && g_hero.item_anim_held != 0) {
                                    if (g_hero.moby->next_seq == g_hero.item_hold_anim ||
                                        g_hero.held_item_anim_blend[0] != 0) {
                                        keep = 1;
                                    }
                                }
                                if (!keep) {
                                    g_hero.item_anim_active = 0;
                                    if (hero_idle_sequence(0) == HERO_ANIM_IDLE_HURT) {
                                        set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(18));
                                    } else {
                                        set_hero_animation(hero_idle_sequence(0), 0, -2.0f);
                                    }
                                }
                            }
                        }
                        if (scale_ticks(10) < g_hero.state_timer) {
                            if (g_hero.items[3].moby2 != 0 && g_hero.items[3].moby2->next_seq == 1) {
                                if (fast_dec_timer(&g_hero.slot3_anim_timer)) {
                                    if (DEG(32) > hero_joint_eases[HERO_JOINT_HEAD].rot.f[2] &&
                                        hero_joint_eases[HERO_JOINT_HEAD].rot.f[1] < DEG(20) &&
                                        g_hero.items[3].state == HERO_ITEM_READY) {
                                        g_hero.slot3_anim_timer =
                                            random_int_between(scale_ticks(110), scale_ticks(270));
                                        blend_hero_slot3_animation_pair();
                                    }
                                }
                            }
                        }
                        if (g_hero.item_anim_active != 0 && g_hero.anim_changing == 0 && g_hero.item_anim_held != 0 &&
                            g_hero.item_near_wall == 0) {
                            int id = hero_slot_item_id(0);
                            if (id != g_hero.item_anim_item_id) {
                                cancel_hero_item_animation();
                            } else {
                                int anim = item_defs[id].idle_anim;
                                if (g_hero.moby->next_seq != anim) {
                                    if (g_hero.held_item_anim_blend[0] != 0) {
                                        g_hero.item_anim_fade = 1;
                                    }
                                    g_hero.item_hold_anim = anim;
                                    set_hero_animation(g_hero.item_hold_anim, 0, scale_ticks(11));
                                }
                            }
                        }
                        stick_target_v(0, 1.0f);
                        if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                            HeroEnterMoveState(HERO_STATE_SLIP, 1);
                            break;
                        }
                        if (g_hero.air_frames.s > scale_ticks(4)) {
                            if (g_hero.ground_distance > 0.4f) {
                                if (g_hero.state.prev != HERO_STATE_PACK_GLIDE) {
                                    HeroEnterMoveState(HERO_STATE_FALL, 1);
                                    break;
                                }
                                if (scale_ticks(15) > g_hero.state_timer) {
                                    break;
                                }
                                HeroEnterMoveState(HERO_STATE_FALL, 1);
                                break;
                            }
                        }
                        if (g_hero.move_lock_timer != 0) {
                            break;
                        }
                        {
                            int ok = 1;
                            if (g_hero.state.prev == HERO_STATE_LOOK ||
                                g_hero.state.prev == HERO_STATE_LOOK_WITH_WEAPON) {
                                if (scale_ticks(5) > g_hero.state_timer) {
                                    ok = 0;
                                }
                            }
                            if (ok) {
                                if (g_hero.magnet_mode != 1) {
                                    int buffer = scale_ticks(7);
                                    if (g_hero.jump_buffer_lockout != 0) {
                                        buffer = 1;
                                    }
                                    if (try_start_hero_jump(buffer, 0)) {
                                        break;
                                    }
                                }
                            }
                        }
                        if (g_hero.magnet_mode == 1) {
                            if (pad_pressed_within(PAD_CROSS, scale_ticks(7), 0)) {
                                HeroEnterMoveState(HERO_STATE_MAGNET_JUMP, 1);
                                break;
                            }
                        }
                        if ((g_controller_state.held & (PAD_R2 | PAD_R1)) && g_hero.grounded_frames != 0) {
                            if (g_hero.moby->next_seq != HERO_ANIM_WRENCH_THROW || !(g_hero.anim_frame < 108.0f)) {
                                HeroEnterMoveState(HERO_STATE_CROUCH, 1);
                                break;
                            }
                        }
#if HERO_HAS_GRIND
                        if (g_hero.grind_rail != 0) {
                            HeroEnterMoveState(HERO_STATE_GRIND, 1);
                            break;
                        }
#endif
#if HERO_HAS_ICE
                        if (g_hero.on_ice_ground != 0 && g_hero.ground_slope.f > DEG(5)) {
                            HeroEnterMoveState(HERO_STATE_ICE_RUN, 1);
                            break;
                        }
#endif
                        {
                            int ok = 1;
                            if (g_hero.state.prev == HERO_STATE_LOOK ||
                                g_hero.state.prev == HERO_STATE_LOOK_WITH_WEAPON) {
                                if (scale_ticks(24) > g_hero.state_timer && g_hero.magnet_mode == 0) {
                                    stick_target_v(0, 1.0f);
                                    if (FastDiffRots(g_hero.motion.move_yaw, camera_yaw) > DEG(70)) {
                                        ok = 0;
                                    }
                                }
                            }
                            if (ok && 0.22f < g_hero.stick_magnitude) {
                                if (g_current_level_index == LEVEL_HOVEN) {
                                    int slot = g_hero.ground_sound_class;
                                    play_hero_footstep(slot, 0, 0);
                                    play_hero_footstep(slot, 1, 0);
                                }
                                HeroEnterMoveState(HERO_STATE_RUN, 1);
                            }
                        }
                        break;
                    /* An idle move with a prop. Anything the player does ends it. */
                    case HERO_STATE_FIDGET:
                        if (g_controller_state.held & (PAD_L2 | PAD_L1)) {
                            HeroEnterMoveState(HERO_STATE_LOOK, 1);
                            break;
                        }
                        if (g_hero.air_frames.s != 0) {
                            HeroEnterMoveState(HERO_STATE_FIDGET_END, 1);
                            break;
                        }
                        if (g_controller_state.held & PAD_CROSS) {
                            HeroEnterMoveState(HERO_STATE_FIDGET_END, 1);
                            break;
                        }
                        if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                            HeroEnterMoveState(HERO_STATE_FIDGET_END, 1);
                            break;
                        }
                        update_hero_target_speed_from_stick();
                        if (g_hero.target_speed > 0.0f) {
                            HeroEnterMoveState(HERO_STATE_FIDGET_END, 1);
                            break;
                        }
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            remove_hero_cached_moby_and_clear_slot_three_moby_flags();
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_FIDGET_END:
                        if (scale_ticks(8) < g_hero.state_timer) {
                            remove_hero_cached_moby_and_clear_slot_three_moby_flags();
                            if (g_hero.air_frames.s != 0) {
                                HeroEnterMoveState(HERO_STATE_FALL, 1);
                                break;
                            }
                            if (try_start_hero_jump(scale_ticks(7), 0)) {
                                break;
                            }
                            if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                                HeroEnterMoveState(HERO_STATE_CROUCH, 1);
                                break;
                            }
                            update_hero_target_speed_from_stick();
                            if (g_hero.target_speed > 0.0f) {
                                HeroEnterMoveState(HERO_STATE_RUN, 1);
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
                    /* Dead: respawns when the animation is over. */
                    case HERO_STATE_DYING:
                    case HERO_STATE_CLANK_DYING:
                    case HERO_STATE_HOLOGUISE_DYING:
                    case HERO_STATE_GIANT_CLANK_DYING:
                    case HERO_STATE_DROWN:
                    case HERO_STATE_ELECTRIC_DEATH:
                    case HERO_STATE_DYING_UNDERWATER:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            count_hero_death();
                            return;
                        }
                        break;
#if HERO_HAS_ICE_WATER
                    /* Dead in ice water: starts again after 220 ticks. */
                    case HERO_STATE_FREEZE_IN_WATER:
                        if (g_hero.state_timer > scale_ticks(220)) {
                            count_hero_death();
                            return;
                        }
                        break;
#endif
#if HERO_HAS_SWIM
                    /* Under water, then at its surface, then hurt in the water. */
                    case HERO_STATE_SWIM:
                    case HERO_STATE_HYDRO_PACK_DASH:
                        if (g_hero.state.current == HERO_STATE_SWIM) {
                            g_hero.anim_speed = g_hero.ground_speed * 15.0f;
                            if (g_hero.anim_speed < 0.25f) {
                                g_hero.anim_speed = 0.25f;
                            }
                            if (g_hero.anim_speed > 0.75f) {
                                g_hero.anim_speed = 0.75f;
                            }
                        }
                        if (g_hero.state.current == HERO_STATE_SWIM) {
                            float lim = g_frame_time * 2.0f;
                            if (!(g_controller_state.held & (PAD_CROSS | PAD_SQUARE)) && g_hero.anim_frame > 9.0f &&
                                g_hero.anim_frame < 19.0f && g_hero.state.step != STEP_DIVES &&
                                g_hero.stick_magnitude < 0.1f &&
                                g_hero.ground_speed < lim) {
                                HeroEnterMoveState(HERO_STATE_SWIM_IDLE, 1);
                                break;
                            }
                        }
                        if (item_available[ITEM_HYDRO_PACK] != 0 && (g_controller_state.held & (PAD_R2 | PAD_R1))) {
                            if (g_hero.state.current == HERO_STATE_SWIM && scale_ticks(20) < g_hero.state_timer) {
                                HeroEnterMoveState(HERO_STATE_HYDRO_PACK_DASH, 1);
                                break;
                            }
                        } else if (g_hero.state.current == HERO_STATE_HYDRO_PACK_DASH &&
                                   g_hero.stick_magnitude > 0.5f) {
                            HeroEnterMoveState(HERO_STATE_SWIM, 1);
                            break;
                        }
                        if (g_hero.state.current == HERO_STATE_HYDRO_PACK_DASH &&
                            !(g_controller_state.held & (PAD_CROSS | PAD_SQUARE)) && g_hero.state.step != STEP_DIVES &&
                            g_hero.stick_magnitude < 0.7f && !(g_controller_state.held & (PAD_R2 | PAD_R1))) {
                            HeroEnterMoveState(HERO_STATE_SWIM_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_SWIM_IDLE:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            if (g_hero.moby->next_seq != HERO_ANIM_SWIM_IDLE) {
                                set_hero_animation(HERO_ANIM_SWIM_IDLE, 0, scale_ticks(11));
                            }
                        }
                        if (0.2f < g_hero.stick_magnitude || (g_controller_state.held & (PAD_CROSS | PAD_SQUARE)) ||
                            (item_available[ITEM_HYDRO_PACK] != 0 && (g_controller_state.held & (PAD_R2 | PAD_R1)))) {
                            if (item_available[ITEM_HYDRO_PACK] != 0 && (g_controller_state.held & (PAD_R2 | PAD_R1))) {
                                HeroEnterMoveState(HERO_STATE_HYDRO_PACK_DASH, 1);
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_SWIM, 1);
                        }
                        break;
                    case HERO_STATE_WATER_SURFACE_ENTRY:
                        if (g_hero.jump_lockout_timer == 0) {
                            if (pad_pressed_within(PAD_CROSS, scale_ticks(8), 0)) {
                                if (scale_ticks(10) < g_hero.state_timer) {
                                    HeroEnterMoveState(HERO_STATE_WATER_JUMP, 1);
                                    break;
                                }
                            }
                        }
                        g_hero.item_select_blocked = 1;
                        if (g_hero.dive_lockout == 0) {
                            if (pad_pressed_within(PAD_SQUARE, scale_ticks(7), 0) ||
                                (item_available[ITEM_HYDRO_PACK] != 0 &&
                                 pad_pressed_within((PAD_R2 | PAD_R1), scale_ticks(7), 0))) {
                                if (item_available[ITEM_HYDRO_PACK] != 0 &&
                                    (g_controller_state.held & (PAD_R2 | PAD_R1))) {
                                    HeroEnterMoveState(HERO_STATE_HYDRO_PACK_DASH, 1);
                                    break;
                                }
                                HeroEnterMoveState(HERO_STATE_SWIM, 1);
                                break;
                            }
                        }
                        if (g_hero.wading != 0 && g_hero.water_depth < 0.4f) {
                            if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(18));
                            }
                        }
                        if (0.2f < g_hero.stick_magnitude) {
                            if (scale_ticks(10) < g_hero.state_timer) {
                                HeroEnterMoveState(HERO_STATE_WATER_SURFACE_MOVE, 1);
                            }
                        }
                        break;
                    case HERO_STATE_WATER_SURFACE_MOVE:
                        if (g_hero.jump_lockout_timer == 0) {
                            if (pad_pressed_within(PAD_CROSS, scale_ticks(8), 0)) {
                                HeroEnterMoveState(HERO_STATE_WATER_JUMP, 1);
                                break;
                            }
                        }
                        if (g_hero.dive_lockout == 0) {
                            if (pad_pressed_within(PAD_SQUARE, scale_ticks(7), 0)) {
                                if (item_available[ITEM_HYDRO_PACK] != 0 &&
                                    (g_controller_state.held & (PAD_R2 | PAD_R1))) {
                                    HeroEnterMoveState(HERO_STATE_HYDRO_PACK_DASH, 1);
                                    break;
                                }
                                HeroEnterMoveState(HERO_STATE_SWIM, 1);
                                break;
                            }
                        }
                        if (g_hero.wading != 0 && g_hero.water_depth < 0.7f) {
                            HeroEnterMoveState(HERO_STATE_WADE, 0);
                            set_hero_animation(HERO_ANIM_WADE, 0, scale_ticks(17));
                            g_hero.motion.velocity.f[2] = 0.0f;
                            g_hero.motion.displacement.f[2] = 0.0f;
                        }
                        if (0.1f > g_hero.stick_magnitude && g_hero.ground_speed == 0.0f &&
                            g_hero.surface_still_timer == 0) {
                            HeroEnterMoveState(HERO_STATE_WATER_SURFACE_ENTRY, 1);
                        }
                        break;
                    case HERO_STATE_SWIM_HURT:
                        if (g_hero.health.hp <= 0) {
                            if (g_current_level_index == LEVEL_QUARTU || g_current_level_index == LEVEL_FLEET) {
                                HeroEnterMoveState(HERO_STATE_DYING_UNDERWATER, 1);
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_DROWN, 1);
                            set_hero_animation(HERO_ANIM_DROWN, 40, scale_ticks(18));
                            break;
                        }
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            HeroEnterMoveState(HERO_STATE_SWIM_IDLE, 1);
                            break;
                        }
                        if (scale_ticks(50) < g_hero.state_timer) {
                            HeroEnterMoveState(HERO_STATE_SWIM_IDLE, 0);
                        }
                        break;
                    case HERO_STATE_WATER_SURFACE_HURT:
                        if (g_hero.health.hp <= 0) {
                            HeroEnterMoveState(HERO_STATE_DROWN, 1);
                            set_hero_animation(HERO_ANIM_DROWN, 37, scale_ticks(18));
                            break;
                        }
                        if (scale_ticks(50) < g_hero.state_timer) {
                            HeroEnterMoveState(HERO_STATE_WATER_SURFACE_ENTRY, 0);
                        }
                        break;
#endif
#if HERO_HAS_HYDRODISPLACER
                    /* Filling or emptying with the Hydrodisplacer, until it is put away or the animation is over. */
                    case HERO_STATE_HYDRODISPLACER_START:
                    case HERO_STATE_HYDRODISPLACER_USE:
                        if (g_hero.items[0].item_id != ITEM_HYDRODISPLACER) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_HYDRODISPLACER_END:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
#endif
                    /* Looking around, until L1 and L2 are released. */
                    case HERO_STATE_LOOK:
                        if (g_hero.vehicle_mode == 0) {
                            if (g_hero.item_anim_held == 0 || g_hero.hide_hero != 0) {
                                if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                                    if (g_hero.moby->next_seq != HERO_ANIM_CROUCH) {
                                        set_hero_animation(HERO_ANIM_CROUCH, 0, scale_ticks(8));
                                    }
                                } else {
                                    int anim = hero_idle_sequence(1);
                                    if (g_hero.moby->next_seq != anim) {
                                        set_hero_animation(anim, 0, scale_ticks(8));
                                    }
                                }
                            }
                        }
                        {
                            Moby *m = g_hero.items[0].moby;
                            int ok = 1;
                            if (m != 0 && is_wrench_moby(m) && m->state != 0) {
                                ok = 0;
                            }
                            if (g_controller_state.held & (PAD_L2 | PAD_L1)) {
                                break;
                            }
                            if (!ok) {
                                break;
                            }
                        }
                        if (g_hero.vehicle_mode != 0) {
                            set_hero_idle_state_for_vehicle_mode();
                            break;
                        }
                        if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                            HeroEnterMoveState(HERO_STATE_CROUCH, 1);
                            break;
                        }
                        HeroEnterMoveState(HERO_STATE_IDLE, 0);
                        {
                            int anim = hero_idle_sequence(1);
                            if (g_hero.moby->next_seq != anim) {
                                set_hero_animation(anim, 0, scale_ticks(8));
                            }
                        }
                        break;
                    /* Using an item, until its button is released. */
                    case HERO_STATE_ITEM_BUTTON_RELEASE_WAIT:
                        if (g_controller_state.held & g_hero.items[0].button_mask) {
                            break;
                        }
                        if (g_hero.item_release_timer != 0) {
                            break;
                        }
                        HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        break;
                    case HERO_STATE_WAIT_FOR_ITEM_RELEASE_THEN_IDLE:
                        if (g_controller_state.held & g_hero.items[0].button_mask) {
                            break;
                        }
                        if (g_hero.item_release_timer != 0) {
                            break;
                        }
                        if (g_hero.moby->next_seq == HERO_ANIM_ITEM_RELEASE) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 0);
                            break;
                        }
                        HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        break;
                    case HERO_STATE_ITEM_BUTTON_HOLD_ANIMATION_WAIT: {
                        int mask = g_hero.items[0].button_mask;
                        if (g_hero.moby->seq == HERO_ANIM_ITEM_BUTTON_HOLD && g_hero.anim_frame > 28.0f) {
                            if (g_controller_state.held & mask) {
                                HeroEnterMoveState(HERO_STATE_ITEM_BUTTON_RELEASE_WAIT, 1);
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                    } break;
                    /* Swinging the wrench: a jump may cut the swing short. */
                    case HERO_STATE_WRENCH_COMBO:
                    case HERO_STATE_WRENCH_SLAM:
                    case HERO_STATE_WRENCH_THROW:
                        if (g_hero.state.current == HERO_STATE_WRENCH_SLAM) {
                            int frames = truncate_float_to_s32(
                                predict_hero_trajectory_intercept_time(60.0f, g_frame_time_sq * 130.0f, -1.0f));
                            int target_frame = 26;
                            if (g_hero.slam_descending == 0.0f) {
                                g_hero.anim_speed = 0.33f;
                            } else if (g_hero.slam_descending != 0.0f && g_hero.air_frames.s != 0 && frames != 0 &&
                                       (float)target_frame - g_hero.anim_frame > 1.0f) {
                                adjust_hero_animation_speed_for_target_frame(target_frame, frames, 0.5f, -1.0f);
                                if (g_hero.ground_distance < 0.7f && g_hero.anim_speed < 0.75f) {
                                    g_hero.anim_speed = 0.75f;
                                }
                            } else if (g_hero.air_frames.s == 0 && g_hero.anim_frame < (float)target_frame) {
                                g_hero.anim_speed = 2.0f;
                            } else {
                                g_hero.anim_speed = 1.0f;
                            }
                        }
                        {
                            HeroAttack *rec = &attack_records[g_hero.attack_record];
                            int buffer = (truncate_float_to_s32(g_hero.anim_frame) - rec->buffer_frame) * 2;
                            if ((float)rec->jump_frame < g_hero.anim_frame && g_hero.anim_changing == 0 &&
                                !(g_hero.state.current == HERO_STATE_WRENCH_THROW && g_hero.magnet_mode != 0)) {
                                if (pad_pressed_within(PAD_CROSS, buffer, 0)) {
                                    if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                                        if (hero_handle_jump_press()) {
                                            break;
                                        }
                                    } else if (g_hero.jump_lock_timer == 0) {
                                        HeroEnterMoveState(HERO_STATE_JUMP, 1);
                                        break;
                                    }
                                }
                            }
                            if (g_hero.anim_changing == 0 && (float)rec->end_frame < g_hero.anim_frame) {
                                HeroEnterMoveState(HERO_STATE_IDLE, 0);
                                break;
                            }
                        }
                        if (g_hero.state.current == HERO_STATE_WRENCH_THROW) {
                            if (g_hero.items[0].item_id != ITEM_WRENCH) {
                                HeroEnterMoveState(HERO_STATE_IDLE, 1);
                                break;
                            }
                            if (scale_ticks(100) < g_hero.state_timer && g_hero.queued_anim_frame < 26) {
                                hero_release_queued_animation(2);
                                g_hero.queued_anim_frame = 26;
                            }
                        }
                        break;
                    /* The wrench or the hero bounced off something hard. */
                    case HERO_STATE_ATTACK_BOUNCE:
                    case HERO_STATE_WALL_BONK:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
                    /* Running, also on ice and through shallow water. */
                    case HERO_STATE_RUN:
                    case HERO_STATE_ICE_RUN:
                    case HERO_STATE_WADE:
                    case HERO_STATE_RUN_126:
                        if (g_hero.run_start_blending != 0 && (moby->anim_time > 0.9f || moby->seq != 255)) {
                            g_hero.run_start_blending = 0;
                        }
                        if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                            HeroEnterMoveState(HERO_STATE_SLIP, 1);
                            break;
                        }
                        if (!(g_hero.air_frames.s < scale_ticks(5)) &&
                            !(g_hero.state.prev_control_mode == HERO_MODE_WATER_SURFACE && g_hero.wading != 0) &&
                            g_hero.ground_distance > 1.35f) {
                            if (hero_has_ground_ahead() == 0) {
                                HeroEnterMoveState(HERO_STATE_FALL, 1);
                                break;
                            }
                        }
                        {
                            int buffer = scale_ticks(9);
                            if (g_hero.jump_buffer_lockout != 0) {
                                buffer = 1;
                            }
                            if (pad_pressed_within(PAD_CROSS, buffer, 0)) {
                                if (!(g_hero.air_frames.s > scale_ticks(4)) || g_hero.still_frames != 0) {
                                    stick_target_v(0, 1.0f);
                                    if (try_start_hero_jump(buffer, 1)) {
                                        break;
                                    }
                                    if (g_hero.state.step <= STEP_WALKING) {
                                        HeroEnterMoveState(HERO_STATE_JUMP, 1);
                                        break;
                                    }
                                    if (g_hero.target_speed > hero_speed_steps[0].next_speed &&
                                        FastDiffRots(g_hero.motion.move_yaw, g_hero.motion.rot.f[2]) < DEG(60) &&
                                        hero_speed_steps[1].speed * g_frame_time * 0.85f < g_hero.motion.flat_speed) {
                                        HeroEnterMoveState(HERO_STATE_RUN_JUMP, 1);
                                        break;
                                    }
                                    HeroEnterMoveState(HERO_STATE_JUMP, 1);
                                    break;
                                }
                            }
                        }
                        if (g_hero.air_frames.s != 0) {
                            break;
                        }
                        if (g_hero.on_ice_ground == 0 ||
                            (g_frame_time * 2.0f > g_hero.motion.flat_speed && g_hero.ground_slope.f < DEG(5))) {
                            if (g_controller_state.held & (PAD_L2 | PAD_L1)) {
                                HeroEnterMoveState(HERO_STATE_LOOK, 1);
                                break;
                            }
                        }
                        if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                            HeroEnterMoveState(HERO_STATE_CROUCH, 1);
                            break;
                        }
#if HERO_HAS_ICE
                        if (g_hero.on_ice_ground != 0 && g_hero.state.current == HERO_STATE_ICE_RUN) {
                            float len = vector_length_xy(g_hero.motion.displacement.f);
                            if (g_hero.stick_magnitude < 0.17f &&
                                (g_hero.moby->next_seq == HERO_ANIM_ICE_RUN ||
                                 (g_hero.moby->next_seq == hero_idle_sequence(0) && g_hero.ground_slope.f > DEG(5))) &&
                                scale_ticks(8) < g_hero.stick_idle_frames && g_hero.anim_changing == 0) {
                                set_hero_animation(HERO_ANIM_ICE_STOP, 0, scale_ticks(14));
                            } else if (0.3f < g_hero.stick_magnitude && g_hero.moby->next_seq != HERO_ANIM_ICE_RUN &&
                                       g_hero.anim_changing == 0) {
                                set_hero_animation(HERO_ANIM_ICE_RUN, 0, scale_ticks(14));
                            } else if (g_hero.moby->next_seq == HERO_ANIM_ICE_STOP && g_hero.anim_changing == 0 &&
                                       g_hero.stick_magnitude < 0.17f && g_hero.ground_slope.f < DEG(5) &&
                                       len < g_frame_time * 1.7f) {
                                set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(20));
                            }
                        }
                        if (g_hero.state.current == HERO_STATE_RUN || g_hero.state.current == HERO_STATE_RUN_126) {
                            if (g_hero.on_ice_ground != 0) {
                                HeroEnterMoveState(HERO_STATE_ICE_RUN, 1);
                            }
                        } else if (g_hero.state.current == HERO_STATE_ICE_RUN) {
                            if (g_hero.on_ice_ground == 0) {
                                HeroEnterMoveState(HERO_STATE_RUN, 1);
                            }
                        }
#endif
#if HERO_HAS_SWIM
                        if (g_hero.state.current == HERO_STATE_RUN) {
                            if (g_hero.wading != 0) {
                                HeroEnterMoveState(HERO_STATE_WADE, 1);
                            }
                        } else if (g_hero.state.current == HERO_STATE_WADE) {
                            if (g_hero.wading == 0) {
                                HeroEnterMoveState(HERO_STATE_RUN, 1);
                            }
                        }
#endif
#if HERO_HAS_MAGNEBOOTS
                        if (g_hero.state.current == HERO_STATE_RUN && g_hero.magnet_mode != 0) {
                            HeroEnterMoveState(HERO_STATE_MAGNET_RUN, 1);
                        }
#endif
#if HERO_HAS_GRIND
                        if (g_hero.grind_rail != 0) {
                            HeroEnterMoveState(HERO_STATE_GRIND, 1);
                            break;
                        }
#endif
                        if (g_hero.state_timer > scale_ticks(15) || (g_hero.state.prev_control_mode != HERO_MODE_IDLE &&
                                                                     g_hero.state.prev_control_mode != HERO_MODE_RUN)) {
                            if ((g_controller_state.pressed & PAD_STICK_FLICK) && g_hero.item_anim_held == 0) {
                                g_hero.run_quick_turn = 1;
                            }
                        }
                        if (g_hero.state.current == HERO_STATE_RUN) {
                            if (g_hero.stick_magnitude < 0.17f) {
                                if (g_frame_time * 2.7f < g_hero.motion.full_speed && g_hero.item_anim_held == 0) {
                                    if (g_hero.motion.full_speed < g_frame_time * 4.4f ||
                                        read_pad_float_history(4) < 0.8f) {
                                        if (HeroEnterMoveState(HERO_STATE_STOP, 0) == 0) {
                                            break;
                                        }
                                        if (hero_idle_sequence(0) == HERO_ANIM_IDLE_HURT) {
                                            set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(18));
                                        } else {
                                            set_hero_animation(HERO_ANIM_RUN_END, 7, scale_ticks(9));
                                        }
                                        break;
                                    }
                                    HeroEnterMoveState(HERO_STATE_STOP, 1);
                                    break;
                                }
                                if (!(g_hero.state_timer > scale_ticks(25))) {
                                    break;
                                }
                                if (try_start_hero_item_idle_animation()) {
                                    break;
                                }
                                if (HeroEnterMoveState(HERO_STATE_IDLE, 0) == 0) {
                                    break;
                                }
                                if (hero_idle_sequence(0) == HERO_ANIM_IDLE_HURT) {
                                    set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(18));
                                } else {
                                    set_hero_animation(hero_idle_sequence(0), 0, -1.0f);
                                }
                                break;
                            }
                            update_hero_animation_for_movement_speed();
                            break;
#if HERO_HAS_ICE
                        } else if (g_hero.state.current == HERO_STATE_ICE_RUN) {
                            if (g_controller_state.no_direction != 0) {
                                if (vector_length_xy(g_hero.motion.velocity.f) < g_frame_time * 0.05f &&
                                    g_hero.ground_slope.f < DEG(5)) {
                                    if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                        set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(17));
                                    }
                                }
                            }
                            if (moby->next_seq == HERO_ANIM_ICE_RUN) {
                                g_hero.anim_speed = (1.0f - g_hero.slide_control) * 2.0f;
                                if (g_hero.anim_speed > 1.7f) {
                                    g_hero.anim_speed = 1.7f;
                                }
                                if (g_hero.anim_speed < 0.75f) {
                                    g_hero.anim_speed = 0.75f;
                                }
                            } else if (moby->next_seq == HERO_ANIM_ICE_STOP) {
                                g_hero.anim_speed = g_hero.motion.full_speed * 10.0f;
                                if (g_hero.anim_speed > 1.1f) {
                                    g_hero.anim_speed = 1.1f;
                                }
                                if (g_hero.anim_speed < 0.3f) {
                                    g_hero.anim_speed = 0.3f;
                                }
                            }
#endif
#if HERO_HAS_SWIM
                        } else if (g_hero.state.current == HERO_STATE_WADE) {
                            if (g_controller_state.no_direction != 0) {
                                if (vector_length_xy(g_hero.motion.velocity.f) < g_frame_time * 3.2f) {
                                    if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                        set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(17));
                                    }
                                }
                            }
                            g_hero.anim_speed = g_hero.motion.full_speed * 35.0f;
                            if (g_hero.anim_speed < 0.6f) {
                                g_hero.anim_speed = 0.6f;
                            }
                            if (g_hero.anim_speed > 1.05f) {
                                g_hero.anim_speed = 1.05f;
                            }
#endif
                        }
                        break;
                    /* Walking to a place and a direction that something else chose. */
                    case HERO_STATE_APPROACH_TARGET_POSE:
                        if (vec_distance_xy(g_hero.motion.pos.f, g_hero.target_pose.f) < 0.2f) {
                            if (g_frame_time * 2.7f > g_hero.motion.full_speed) {
                                if (FastDiffRots(g_hero.motion.rot.f[2], g_hero.target_pose.f[3]) < DEG(2)) {
                                    HeroEnterMoveState(HERO_STATE_AT_TARGET_POSE, 1);
                                    break;
                                }
                            }
                            if (g_hero.vehicle_mode != 0 && g_frame_time * 2.7f <= g_hero.motion.full_speed) {
                                HeroEnterMoveState(HERO_STATE_BRAKE_AT_TARGET_POSITION, 1);
                            }
                            break;
                        }
                        update_hero_animation_for_movement_speed();
                        break;
                    case HERO_STATE_BRAKE_AT_TARGET_POSITION:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            HeroEnterMoveState(HERO_STATE_APPROACH_TARGET_POSE, 1);
                        }
                        break;
                    case HERO_STATE_AT_TARGET_POSE:
                        if ((g_hero.anim_flags & MOBY_ANIM_LOOPED) || g_hero.target_pose_quick != 0) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        if (0.2f < vec_distance_xy(g_hero.motion.pos.f, g_hero.target_pose.f)) {
                            HeroEnterMoveState(HERO_STATE_APPROACH_TARGET_POSE, 1);
                        }
                        break;
#if HERO_HAS_QUICKSAND
                    /* Sinking: two jumps may still save the hero, then they respawn. */
                    case HERO_STATE_QUICKSAND_STUCK:
                        if (g_hero.sink_jump_count < 2) {
                            if (scale_ticks(15) + g_hero.sink_jump_count * scale_ticks(25) < g_hero.state_timer) {
                                int frames_ago;

                                if (pad_pressed_within(PAD_CROSS, scale_ticks(7), &frames_ago)) {
                                    HeroEnterMoveState(HERO_STATE_QUICKSAND_JUMP, 1);
                                }
                            }
                        }
                        if (g_hero.sink_surface_z - 1.2f > g_hero.motion.pos.f[2] ||
                            g_hero.state_timer > scale_ticks(170)) {
                            count_hero_death();
                            return;
                        }
                        break;
                    case HERO_STATE_DEADLY_GROUND_SINK:
                        if (g_hero.sink_surface_z - 1.2f > g_hero.motion.pos.f[2] ||
                            g_hero.state_timer > scale_ticks(150)) {
                            count_hero_death();
                            return;
                        }
                        break;
#endif
#if HERO_HAS_BURNING_GROUND
                    /* Sinking with no way out. */
                    case HERO_STATE_BURN_DEATH:
                        if (g_hero.sink_surface_z - 1.2f > g_hero.motion.pos.f[2] ||
                            g_hero.state_timer > scale_ticks(100)) {
                            count_hero_death();
                            return;
                        }
                        break;
#endif
#if HERO_HAS_CLANK
                    /* The same for Clank. */
                    case HERO_STATE_CLANK_BURN_DEATH:
                        if (g_hero.sink_surface_z - 0.8f > g_hero.motion.pos.f[2] ||
                            g_hero.state_timer > scale_ticks(150)) {
                            count_hero_death();
                            return;
                        }
                        break;
#endif
#if HERO_HAS_MAGNEBOOTS
                    /* On a magnetic path with the Magneboots. */
                    case HERO_STATE_MAGNET_RUN:
                        g_hero.anim_speed = g_hero.ground_speed * 27.0f;
                        if (g_hero.anim_speed < 0.5f) {
                            g_hero.anim_speed = 0.5f;
                        }
                        if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                            HeroEnterMoveState(HERO_STATE_CROUCH, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_CROSS, scale_ticks(7), 0)) {
                            HeroEnterMoveState(HERO_STATE_MAGNET_JUMP, 1);
                            break;
                        }
                        if (!(g_hero.air_frames.s < scale_ticks(5)) && g_hero.ground_distance > 0.8f) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                            break;
                        }
                        g_hero.ground_tilt_timer = scale_ticks(40);
                        if (absolute_float(g_hero.motion.rot.f[1]) > DEG(45) ||
                            absolute_float(g_hero.motion.rot.f[0]) > DEG(45)) {
                            g_hero.ledge_probe_cooldown = scale_ticks(40);
                        }
#if HERO_HAS_V200_FIXES
                        if (g_hero.grounded_frames != 0 && g_hero.on_magnet_ground == 0 &&
                            absolute_float(g_hero.motion.rot.f[1]) < DEG(45) &&
                            absolute_float(g_hero.motion.rot.f[0]) < DEG(45)) {
#else
                        if ((g_hero.grounded_frames != 0 && g_hero.on_magnet_ground == 0) ||
                            (g_hero.air_frames.s > scale_ticks(7) && g_hero.ground_distance > 1.0f)) {
#endif
                            HeroEnterMoveState(HERO_STATE_RUN, 1);
                            break;
                        }
                        if (g_hero.moby->next_seq != HERO_ANIM_MAGNET_RUN) {
                            set_hero_animation(HERO_ANIM_MAGNET_RUN, 0, scale_ticks(8));
                        }
                        if (g_controller_state.no_direction != 0 && !(g_hero.state_timer < scale_ticks(30))) {
                            if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                clear_vector(g_hero.motion.momentum.f);
                                set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(15));
                            }
                        }
                        break;
                    case HERO_STATE_MAGNET_ATTACK:
                        if (g_hero.anim_frame > (float)attack_records[g_hero.attack_record].end_frame) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_MAGNET_JUMP:
                        if (25.0f < g_hero.anim_frame) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
#endif
#if HERO_HAS_SLIDE
                    /* Ends when the ground no longer slides the hero, and stops its sound. */
                    case HERO_STATE_SLIDE:
                        if (g_hero.on_slide_ground != 0) {
                            break;
                        }
                        if (g_hero.slide_timer != 0) {
                            break;
                        }
                        if (g_hero.voice_slot2 != -1) {
                            VoicePoolRow *e = (VoicePoolRow *)(voice_pool + g_hero.voice_slot2 * 112);
                            if (e->owner == g_hero.moby && e->state != 0) {
                                Sound_StopSlot(g_hero.voice_slot2);
                            }
                        }
                        g_hero.voice_slot2 = -1;
                        if (HeroEnterMoveState(HERO_STATE_IDLE, 0) == 0) {
                            break;
                        }
                        set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(17));
                        qcopy(g_hero.motion.momentum.f, g_hero.motion.platform_carry.f);
                        break;
#endif
                    /* Braking after a run. */
                    case HERO_STATE_STOP:
                        if (g_controller_state.held & (PAD_L2 | PAD_L1)) {
                            HeroEnterMoveState(HERO_STATE_LOOK, 1);
                            break;
                        }
                        if (g_hero.move_lock_timer == 0) {
                            if (g_controller_state.pressed & PAD_CROSS) {
                                HeroEnterMoveState(HERO_STATE_JUMP, 1);
                                break;
                            }
                            if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                                HeroEnterMoveState(HERO_STATE_CROUCH, 1);
                                break;
                            }
                        }
                        if (g_hero.air_frames.s > scale_ticks(8) && g_hero.ground_distance > 0.3f) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                            break;
                        }
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                            break;
                        }
#if HERO_HAS_GRIND
                        if (g_hero.grind_rail != 0) {
                            HeroEnterMoveState(HERO_STATE_GRIND, 1);
                            break;
                        }
#endif
                        if (!(g_hero.stick_magnitude > 0.2f)) {
                            break;
                        }
                        if (hero_idle_sequence(0) != HERO_ANIM_IDLE_HURT) {
                            if (g_hero.ground_speed == 0.0f) {
                                HeroEnterMoveState(HERO_STATE_IDLE, 0);
                                break;
                            }
                        } else if (g_hero.anim_frame > 10.0f) {
                            if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(17));
                            }
                        }
                        if (0.5f < g_hero.stick_magnitude) {
                            HeroEnterMoveState(HERO_STATE_RUN, 1);
                        }
                        break;
                    /* Crouching. */
                    case HERO_STATE_CROUCH:
                        if (g_controller_state.held & (PAD_L2 | PAD_L1)) {
                            HeroEnterMoveState(HERO_STATE_LOOK, 1);
                            break;
                        }
                        if (g_hero.state_timer > scale_ticks(11) && !(g_controller_state.held & (PAD_R2 | PAD_R1))) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 0);
                            set_hero_animation(hero_idle_sequence(0), 0, -2.0f);
                            break;
                        }
                        if (g_hero.on_slip_ground != 0 && g_hero.frames_off_ground.s == 0) {
                            HeroEnterMoveState(HERO_STATE_SLIP, 1);
                            break;
                        }
                        if (g_hero.magnet_mode == 1) {
                            if (pad_pressed_within(PAD_CROSS, scale_ticks(7), 0)) {
                                HeroEnterMoveState(HERO_STATE_MAGNET_JUMP, 1);
                                break;
                            }
                        } else if (hero_handle_jump_press()) {
                            break;
                        }
                        if (pad_pressed_within(PAD_SQUARE, scale_ticks(15), 0)) {
                            if (g_hero.items[0].item_id == ITEM_WRENCH) {
                                HeroEnterMoveState(HERO_STATE_WRENCH_THROW, 1);
                            }
                        }
                        if (g_hero.air_frames.s > scale_ticks(8)) {
                            if (g_hero.state.prev != HERO_STATE_PACK_GLIDE) {
                                HeroEnterMoveState(HERO_STATE_FALL, 1);
                                break;
                            }
                            if (scale_ticks(15) > g_hero.state_timer) {
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                        }
                        break;
#if HERO_HAS_SWINGSHOT
                    /* Swingshot: aiming, being pulled, hanging and swinging, until its button is released. */
                    case HERO_STATE_GRAPPLE_SHOOT:
                        if (g_hero.items[0].item_id != ITEM_SWINGSHOT) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_GRAPPLE_PULL:
                        adjust_hero_animation_speed_for_target_frame(10.0f, g_hero.target_arrival_frames, 0.5f, -1.0f);
                        if ((float)scale_ticks(22) > g_hero.target_arrival_frames &&
                            (float)scale_ticks(30) > g_hero.target_arrival_frames) {
                            set_hero_animation(HERO_ANIM_FALL_LOW, 0, scale_ticks(16));
                        }
                        {
                            int go = 0;
                            if (!(g_controller_state.held & g_hero.items[0].button_mask)) {
                                if ((float)scale_ticks(25) < g_hero.target_arrival_frames) {
                                    g_hero.swingshot_released = 1;
                                }
                                go = 1;
                            }
                            if (g_hero.state.step == STEP_PULL_BRAKES &&
                                g_frame_time * 4.0f > g_hero.grapple_pull_speed) {
                                go = 1;
                            }
                            if (!go) {
                                break;
                            }
                        }
                        g_hero.ground_speed = g_hero.grapple_pull_speed;
                        if (g_frame_time * 7.0f < g_hero.ground_speed) {
                            g_hero.ground_speed = g_frame_time * 7.0f;
                        }
                        if (g_hero.ground_distance < 0.3f) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 0);
                            set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(30));
                            break;
                        }
                        if (g_hero.moby->next_seq == HERO_ANIM_FALL_LOW) {
                            HeroEnterMoveState(HERO_STATE_FALL, 0);
                        } else {
                            HeroEnterMoveState(HERO_STATE_FALL, 0);
                            set_hero_animation(HERO_ANIM_FALL_LOW, 0, scale_ticks(17));
                        }
                        g_hero.camera_id = HERO_CAMERA_FOLLOW;
                        g_hero.stickless_decel = g_frame_time_sq * 42.0f;
                        g_hero.fall_state_gravity = g_frame_time_sq * 29.0f;
                        break;
                    case HERO_STATE_GRAPPLE_HANG:
                        if (g_controller_state.held & g_hero.items[0].button_mask) {
                            break;
                        }
                        g_hero.ground_speed = g_hero.grapple_pull_speed;
                        if (g_frame_time * 7.0f < g_hero.ground_speed) {
                            g_hero.ground_speed = g_frame_time * 7.0f;
                        }
                        if (g_hero.ground_distance < 0.4f) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                            break;
                        }
                        HeroEnterMoveState(HERO_STATE_FALL, 1);
                        g_hero.camera_id = HERO_CAMERA_FOLLOW;
                        break;
                    case HERO_STATE_GRAPPLE_SWING:
                        if (g_controller_state.held & g_hero.items[0].button_mask) {
                            break;
                        }
                        if (scale_ticks(10) < g_hero.state_timer) {
                            if (scale_ticks(40) > g_hero.state_timer) {
                                g_hero.swingshot_released = 1;
                            }
                            HeroEnterMoveState(HERO_STATE_GRAPPLE_SWING_FALL, 1);
                            g_hero.stickless_decel = g_frame_time_sq * 7.0f;
                            g_hero.fall_state_gravity = g_frame_time_sq * 27.0f;
                        }
                        break;
#endif
                    /* The slam with the Thruster-Pack: timed to land with the ground. */
                    case HERO_STATE_THRUSTER_SLAM:
                        if (g_hero.state_timer < scale_ticks(12) &&
                            (g_hero.state.prev2 != HERO_STATE_PACK_LONG_JUMP ||
                             (g_hero.state.prev != HERO_STATE_PACK_GLIDE && g_hero.state.prev != HERO_STATE_FALL)) &&
                            g_hero.state.prev != HERO_STATE_HELI_JUMP && g_hero.state.prev != HERO_STATE_PACK_JUMP &&
                            g_hero.state.prev != HERO_STATE_PACK_LONG_JUMP &&
                            g_hero.state.prev != HERO_STATE_WATER_JUMP && g_hero.state.prev != HERO_STATE_BURN_JUMP &&
                            (g_controller_state.pressed & PAD_CROSS)) {
                            HeroEnterMoveState(HERO_STATE_PACK_LONG_JUMP, 1);
                        }
                        {
                            int frames = truncate_float_to_s32(
                                predict_hero_trajectory_intercept_time(60.0f, g_hero.slam_gravity, -1.0f));
                            g_hero.slam_frames_to_land = frames;
                            if (g_hero.slam_past_apex != 0.0f && g_hero.frames_off_ground.s != 0 && frames != 0) {
                                if (frames == 2) {
                                    scale_ticks(10);
                                }
                                adjust_hero_animation_speed_for_target_frame(g_hero.slam_target_anim_frame,
                                                                             g_hero.slam_frames_to_land, 0.5f, -1.0f);
                            } else {
                                g_hero.anim_speed = 1.0f;
                            }
                        }
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
#if HERO_HAS_GRIND
                    /* Grinding on a rail, and the jumps, hits and attacks on it. */
                    case HERO_STATE_GRIND:
                    case HERO_STATE_GRIND_JUMP:
                    case HERO_STATE_GRIND_RAIL_TRANSFER:
                    case HERO_STATE_GRIND_ATTACK:
                    case HERO_STATE_GRIND_HURT:
                        if (g_hero.state.current == HERO_STATE_GRIND_HURT) {
                            g_hero.grind_hit = 0;
                        } else {
                            int hit_obstacle;
                            float len;

                            hit_obstacle = 0;
                            /* Hit something on the rail, or stopped by it. */
                            if (g_current_level_index == LEVEL_KALEBO3 && g_hero.wall_hit != 0) {
                                Moby *m = (Moby *)g_hero.coll_hit_moby;
                                if (m != 0 && m->oclass == MOBY_CLASS_RAIL_OBSTACLE) {
                                    hit_obstacle = 1;
                                    m->command = 1;
                                }
                            }
                            len = vector_length_xy(g_hero.motion.displacement.f);
                            if (len < vector_length_xy(g_hero.motion.velocity.f) * 0.5f || hit_obstacle ||
                                g_hero.grind_hit != 0) {
                                int ok = 1;

                                if (g_current_level_index != LEVEL_KALEBO3) {
                                    qcopy(v0, g_hero.rail_point.f);
                                    v0[2] += 2.0f;
                                    v1[0] = FastCos(g_hero.rail_dir_yaw) * 5.0f;
                                    v1[1] = FastSin(g_hero.rail_dir_yaw) * 5.0f;
                                    v1[2] = 0.0f;
                                    FastVecAdd(v1, v1, v0);
                                    if (coll_line(v0, v1, COLL_NO_SHAPES, 0, 0)) {
                                        ok = 0;
                                    }
                                }
                                g_hero.grind_hit = 0;
                                if (g_hero.health.hp >= 2 && ok) {
                                    HeroEnterMoveState(HERO_STATE_GRIND_HURT, 1);
                                    if (hit_obstacle) {
                                        if (g_hero.ground_distance > 1.7f) {
                                            g_hero.motion.velocity.f[2] = g_frame_time * 8.0f;
                                        } else if (g_hero.ground_distance > 1.0f) {
                                            g_hero.motion.velocity.f[2] = g_frame_time * 10.0f;
                                        } else {
                                            g_hero.motion.velocity.f[2] = g_frame_time * 13.0f;
                                        }
                                    }
                                    break;
                                }
                                {
                                    float ang;

                                    ang = FastAddRots(
                                        fast_atan2(g_hero.motion.velocity.f[0], g_hero.motion.velocity.f[1]), DEG(180));
                                    ang = FastAddRots(ang, randf_sym(DEG(30), DEG(35)));
                                    g_hero.motion.resolved_velocity.f[0] = FastCos(ang) * g_hero.grind_speed * 0.7f;
                                    g_hero.motion.resolved_velocity.f[1] = FastSin(ang) * g_hero.grind_speed * 0.7f;
                                    g_hero.motion.resolved_velocity.f[2] = g_frame_time * 4.5f;
                                }
                                if (scale_ticks(15) < g_hero.rail_off_frames && g_hero.health.hp < 2) {
                                    g_hero.health.hp = 2;
                                }
                                HeroEnterMoveState(HERO_STATE_HURT, 1);
                                g_hero.rail_grab_lockout = scale_ticks(70);
                                break;
                            }
                        }
                        if (g_hero.state.current == HERO_STATE_GRIND) {
                            int can_jump = 1;

                            if (g_current_level_index == LEVEL_BATALIA) {
                                *(u128 *)v0 = 0;
                                v0[0] = 342.0f;
                                v0[1] = 111.1f;
                                v0[2] = 42.0f;
                                if (fast_vec_dist(g_hero.motion.pos.f, v0) < 7.0f) {
                                    can_jump = 0;
                                    g_hero.move_lock_timer = scale_ticks(100);
                                }
                            }
                            if (can_jump) {
                                if (pad_pressed_within(PAD_CROSS, scale_ticks(7), 0)) {
                                    if (g_hero.rail_gap_ahead != 0) {
                                        g_hero.rail_jump_queued = 1;
                                        break;
                                    }
                                    HeroEnterMoveState(HERO_STATE_GRIND_JUMP, 1);
                                    break;
                                }
                            }
                            if (scale_ticks(5) < g_hero.rail_off_frames) {
                                if (g_hero.ground_distance > 8.0f) {
                                    g_hero.move_lock_timer = scale_ticks(70);
                                }
                                HeroEnterMoveState(HERO_STATE_FALL, 1);
                                g_hero.rail_grab_lockout = scale_ticks(8);
                                break;
                            }
                            if (pad_pressed_within(PAD_SQUARE, scale_ticks(7), 0)) {
                                HeroEnterMoveState(HERO_STATE_GRIND_ATTACK, 1);
                                break;
                            }
                            if (g_hero.grind_pose == -1) {
                                int anim = g_hero.grind_anim_variant + HERO_ANIM_GRIND;
                                if (g_hero.moby->next_seq != anim) {
                                    set_hero_animation(anim, 0, scale_ticks(12));
                                }
                            } else {
                                int anim = g_hero.grind_pose + HERO_ANIM_GRIND_POSE;
                                if (g_hero.moby->next_seq != anim) {
                                    set_hero_animation(anim, 0, scale_ticks(12));
                                }
                            }
                            if (g_hero.rail_gap_reached != 0) {
                                if (g_hero.rail_jump_queued != 0) {
                                    float rise_speed;
                                    float height;

                                    HeroEnterMoveState(HERO_STATE_GRIND_JUMP, 1);
                                    g_hero.rail_gap_jump = 1;
                                    rise_speed = get_jump_rise_speed(g_hero.motion.pos.f, g_hero.jump_target_pos.f, 0,
                                                                     g_hero.motion.flat_speed, -g_hero.jump_gravity);
                                    *(u128 *)v0 = 0;
                                    *(u128 *)v1 = 0;
                                    v1[2] = rise_speed;
                                    height = predict_fall_height(v0, v1, 0, g_hero.jump_gravity);
                                    g_hero.jump_height_start = height;
                                    g_hero.jump_gravity = g_hero.rail_jump_gravity;
                                    g_hero.jump_height = height;
                                    g_hero.jump_height_max = height + 0.05f;
                                }
                            }
                            g_hero.rail_gap_ahead = 0;
                            g_hero.rail_gap_reached = 0;
                        } else if (g_hero.state.current == HERO_STATE_GRIND_ATTACK) {
                            int next_frame;

                            if (pad_pressed_within(PAD_CROSS, scale_ticks(5), 0) &&
                                g_hero.anim_frame >= (float)attack_records[g_hero.attack_record].jump_frame) {
                                HeroEnterMoveState(HERO_STATE_GRIND_JUMP, 1);
                                break;
                            }
                            next_frame = 14;
                            if (g_hero.attack_record == 0) {
                                next_frame = 23;
                            }
                            if (pad_pressed_within(PAD_SQUARE, scale_ticks(7), 0)) {
                                if ((float)next_frame < g_hero.anim_frame) {
                                    HeroEnterMoveState(HERO_STATE_GRIND_ATTACK, 1);
                                }
                                break;
                            }
                            if (g_hero.anim_frame > (float)attack_records[g_hero.attack_record].end_frame) {
                                HeroEnterMoveState(HERO_STATE_GRIND, 1);
                                break;
                            }
                            if (scale_ticks(5) < g_hero.rail_off_frames) {
                                HeroEnterMoveState(HERO_STATE_FALL, 1);
                                g_hero.rail_grab_lockout = scale_ticks(8);
                            }
                        } else if (g_hero.state.current == HERO_STATE_GRIND_JUMP ||
                                   g_hero.state.current == HERO_STATE_GRIND_RAIL_TRANSFER) {
                            if ((scale_ticks(5) < g_hero.rail_off_frames || g_hero.rail_gap_jump != 0) &&
                                g_hero.grind_rail != 0 && g_hero.motion.pos.f[2] - g_hero.rail_point.f[2] < 0.35f) {
                                HeroEnterMoveState(HERO_STATE_GRIND, 1);
                                break;
                            }
                            if (g_hero.state.current == HERO_STATE_GRIND_JUMP && g_hero.state_timer < scale_ticks(10) &&
                                g_hero.past_jump_apex == 0 && g_hero.on_no_ledge_ground == 0 &&
                                g_hero.stick_magnitude > 0.5f && g_hero.rail_switching == 0) {
                                stick_target_v(0, 1.0f);
                                if (FastDiffRots(FastDiffRots(g_hero.motion.move_yaw, g_hero.rail_dir_yaw), DEG(90)) <
                                    DEG(70)) {
                                    float ang;
                                    float d;
                                    float lim;

                                    ang = FastAddRots(g_hero.rail_dir_yaw, DEG(90));
                                    if (FastDiffRots(g_hero.motion.move_yaw, ang) > DEG(90)) {
                                        ang = FastAddRots(g_hero.rail_dir_yaw, -DEG(90));
                                    }
                                    lim = 4.5f;
                                    /* Another rail beside this one, further out each time. */
                                    for (d = 2.0f; d <= lim; d += 0.75f) {
                                        int new_loops;
                                        float new_frac;
                                        int new_segment;
                                        int new_spline;
                                        float seg_frac;
                                        int segment;
                                        float dist = g_hero.motion.full_speed * (float)scale_ticks(0);

                                        qcopy(v0, g_hero.motion.pos.f);
                                        segment = g_hero.rail_segment;
                                        seg_frac = g_hero.rail_seg_frac;
                                        if (sample_path((int *)g_hero.rail_spline, v0, &segment, &seg_frac,
                                                        g_hero.rail_spline_loops, dist)) {
                                            FastVecScale(v1, g_hero.motion.displacement.f, scale_ticks(48));
                                            FastVecAdd(v0, g_hero.motion.pos.f, v1);
                                        }
                                        v0[0] += FastCos(ang) * d;
                                        v0[1] += FastSin(ang) * d;
                                        if (nearest_rail_point(v0, &new_spline, v1, &new_segment, &new_frac, &new_loops,
                                                               g_hero.rail_spline, 0)) {
                                            g_hero.transfer_from_spline = g_hero.rail_spline;
                                            g_hero.prev_rail_segment = g_hero.rail_segment;
                                            g_hero.prev_rail_seg_frac = g_hero.rail_seg_frac;
                                            g_hero.transfer_from_loops = g_hero.rail_spline_loops;
                                            qcopy(g_hero.prev_rail_point.f, g_hero.rail_point.f);
                                            g_hero.rail_spline = new_spline;
                                            g_hero.rail_spline_loops = new_loops;
                                            find_nearest_path_point((void *)g_hero.rail_spline, g_hero.motion.pos.f,
                                                                    g_hero.rail_point.f, &g_hero.rail_segment,
                                                                    &g_hero.rail_seg_frac, g_hero.rail_spline_loops,
                                                                    999.0f, 2.0f, 0.0f);
                                            g_hero.rail_transfer_frames = 0;
                                            g_hero.rail_switching = 1;
                                            HeroEnterMoveState(HERO_STATE_GRIND_RAIL_TRANSFER, 1);
                                            break;
                                        }
                                    }
                                }
                            }
                            if (g_hero.state_timer > g_hero.takeoff_frame) {
                                if (gravity_z(g_hero.motion.velocity.f) < 0.001f) {
                                    g_hero.past_jump_apex = 1;
                                }
                            }
                            if (g_hero.state_timer >= g_hero.takeoff_frame + scale_ticks(1) &&
                                g_hero.state_timer < g_hero.takeoff_frame + scale_ticks(9) &&
                                g_hero.past_jump_apex == 0 && g_hero.anim_changing == 0) {
                                int apex_frames;

                                predict_hero_trajectory_z(g_hero.motion.pos.f, g_hero.motion.velocity.f, &apex_frames,
                                                          g_hero.jump_gravity);
                                adjust_hero_animation_speed_for_target_frame(g_hero.apex_anim_frame, apex_frames, 0.5f,
                                                                             g_frame_scale_sq * 0.25f);
                                if (g_hero.rail_switching != 0) {
                                    if (g_hero.anim_speed > 2.0f) {
                                        g_hero.anim_speed = 2.0f;
                                    }
                                    if (g_hero.anim_speed < 0.5f) {
                                        g_hero.anim_speed = 0.5f;
                                    }
                                }
                            } else if (g_hero.past_jump_apex != 0 && g_hero.frames_since_landing == 0) {
                                g_hero.frames_to_land = scale_ticks(30);
                                if (g_hero.rail_off_frames == 0) {
                                    g_hero.frames_to_land =
                                        truncate_float_to_s32(predict_hero_trajectory_intercept_time(
                                            60.0f, g_hero.jump_gravity, g_hero.rail_point.f[2]));
                                }
                                if (g_hero.frames_to_land != 0) {
                                    adjust_hero_animation_speed_for_target_frame(g_hero.target_anim_frame,
                                                                                 g_hero.frames_to_land, 0.5f,
                                                                                 g_frame_scale_sq * 0.25f);
                                }
                                if (g_hero.rail_switching != 0) {
                                    if (g_hero.anim_speed > 2.0f) {
                                        g_hero.anim_speed = 2.0f;
                                    }
                                    if (g_hero.anim_speed < 0.5f) {
                                        g_hero.anim_speed = 0.5f;
                                    }
                                }
                                if (g_hero.rail_off_frames == 0 && g_hero.ground_distance < 0.5f) {
                                    if (g_hero.motion.pos.f[2] + g_hero.motion.velocity.f[2] < g_hero.rail_point.f[2]) {
                                        g_hero.motion.velocity.f[2] = g_hero.rail_point.f[2] - g_hero.motion.pos.f[2];
                                        g_hero.frames_since_landing = scale_ticks(1);
                                        g_hero.anim_speed = 1.0f;
                                    }
                                }
                                if (-0.5f > g_hero.motion.pos.f[2] - g_hero.rail_point.f[2]) {
                                    HeroEnterMoveState(HERO_STATE_FALL, 1);
                                    g_hero.move_lock_timer = scale_ticks(70);
                                    g_hero.rail_grab_lockout = scale_ticks(8);
                                    break;
                                }
                            }
                            if (g_hero.frames_since_landing != 0) {
                                g_hero.frames_since_landing = g_hero.frames_since_landing + 1;
                                if (scale_ticks(2) < g_hero.frames_since_landing) {
                                    int anim;

                                    g_hero.state.current = HERO_STATE_GRIND;
                                    anim = g_hero.grind_anim_variant + HERO_ANIM_GRIND;
                                    set_hero_animation(anim, 0, scale_ticks(7));
                                    break;
                                }
                            }
                            if (g_hero.rail_off_frames != 0 && g_hero.air_frames.s == 0 && g_hero.past_jump_apex != 0) {
                                if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                    set_hero_animation(HERO_ANIM_LAND, 4, scale_ticks(6));
                                }
                            }
                        } else if (g_hero.state.current == HERO_STATE_GRIND_HURT) {
                            if (g_hero.motion.velocity.f[2] > 0.0f) {
                                int apex_frames;

                                predict_hero_trajectory_z(g_hero.motion.pos.f, g_hero.motion.velocity.f, &apex_frames,
                                                          g_frame_time_sq * 23.0f);
                                adjust_hero_animation_speed_for_target_frame(9.0f, apex_frames, 0.5f, -1.0f);
                            }
                            if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                                HeroEnterMoveState(HERO_STATE_GRIND, 1);
                                break;
                            }
                            if (g_hero.motion.velocity.f[2] < 0.0f) {
                                if (absolute_float(g_hero.motion.pos.f[2] - g_hero.rail_point.f[2]) < 0.3f) {
                                    HeroEnterMoveState(HERO_STATE_GRIND, 1);
                                }
                            }
                        }
                        break;
#endif
#if HERO_HAS_ZIPLINE
                    /* Hangs from a rail by the hands and slides along it. */
                    case HERO_STATE_ZIPLINE:
                        if (g_hero.moby->next_seq == HERO_ANIM_ZIPLINE_START) {
                            if (test_hero_animation_frame_window(11.0f)) {
                                play_hero_sound(13, 0);
                                emit_randomized_sparkle_pairs(g_hero.grab_rail_point.f, 4);
                            }
                            if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                                set_hero_animation(HERO_ANIM_ZIPLINE, 0, scale_ticks(30));
                            }
                        }
                        if (scale_ticks(5) < g_hero.zipline_end_frames) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                            g_hero.rail_grab_cooldown = scale_ticks(8);
                        }
                        break;
#endif
                    /* Hanging from a ledge, and moving along it. */
                    case HERO_STATE_LEDGE_HANG_ENTRY:
                        if (13.5f < g_hero.anim_frame) {
                            HeroEnterMoveState(HERO_STATE_LEDGE_HANG, 0);
                        }
                        break;
                    case HERO_STATE_LEDGE_HANG: {
                        float ledge_yaw;

                        if ((g_hero.anim_flags & MOBY_ANIM_LOOPED) &&
                            g_hero.moby->next_seq == HERO_ANIM_LEDGE_HANG_ENTRY) {
                            set_hero_animation(HERO_ANIM_LEDGE_HANG, 0, scale_ticks(6));
                        }
                        stick_target_v(0, 1.0f);
                        qcopy(v0, g_hero.motion.pos.f);
                        ledge_yaw = g_hero.motion.rot.f[2];
                        if (probe_hero_ledge_edge(v0, &ledge_yaw) == 0) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                            g_hero.ledge_probe_cooldown = scale_ticks(10);
                            break;
                        }
                        if ((g_hero.stick_magnitude > 0.5f && pad_pressed_within(PAD_CROSS, scale_ticks(9), 0) &&
                             DEG(135) < FastDiffRots(g_hero.motion.move_yaw, g_hero.motion.rot.f[2])) ||
                            (g_controller_state.pressed & (PAD_R2 | PAD_R1))) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                            g_hero.ledge_probe_cooldown = scale_ticks(10);
                            break;
                        }
                        if (pad_pressed_within(PAD_CROSS, scale_ticks(17), 0)) {
                            HeroEnterMoveState(HERO_STATE_LEDGE_JUMP, 1);
                            break;
                        }
                        if (0.5f < g_hero.stick_magnitude &&
                            FastDiffRots(g_hero.motion.move_yaw, FastAddRots(g_hero.motion.rot.f[2], DEG(90))) <
                                DEG(45)) {
                            float ledge_yaw;

                            qcopy(v1, g_hero.motion.pos.f);
                            v1[0] += FastCos(FastAddRots(g_hero.motion.rot.f[2], DEG(90))) * 0.3f;
                            v1[1] += FastSin(FastAddRots(g_hero.motion.rot.f[2], DEG(90))) * 0.3f;
                            ledge_yaw = g_hero.motion.rot.f[2];
                            if (probe_hero_ledge_edge(v1, &ledge_yaw)) {
                                HeroEnterMoveState(HERO_STATE_LEDGE_SHIMMY_POSITIVE_YAW, 1);
                            }
                            break;
                        }
                        if (0.5f < g_hero.stick_magnitude &&
                            FastDiffRots(g_hero.motion.move_yaw, FastAddRots(g_hero.motion.rot.f[2], -DEG(90))) <
                                DEG(45)) {
                            float ledge_yaw;

                            qcopy(v1, g_hero.motion.pos.f);
                            v1[0] += FastCos(FastAddRots(g_hero.motion.rot.f[2], -DEG(90))) * 0.3f;
                            v1[1] += FastSin(FastAddRots(g_hero.motion.rot.f[2], -DEG(90))) * 0.3f;
                            ledge_yaw = g_hero.motion.rot.f[2];
                            if (probe_hero_ledge_edge(v1, &ledge_yaw)) {
                                HeroEnterMoveState(HERO_STATE_LEDGE_SHIMMY_NEGATIVE_YAW, 1);
                            }
                        }
                        break;
                    }
                    case HERO_STATE_LEDGE_SHIMMY_POSITIVE_YAW:
                    case HERO_STATE_LEDGE_SHIMMY_NEGATIVE_YAW: {
                        float ledge_yaw;
                        float ang;

                        qcopy(v0, g_hero.motion.pos.f);
                        ang = DEG(90);
                        if (g_hero.state.current == HERO_STATE_LEDGE_SHIMMY_NEGATIVE_YAW) {
                            ang = -DEG(90);
                        }
                        v0[0] += FastCos(FastAddRots(g_hero.motion.rot.f[2], ang)) * 0.3f;
                        v0[1] += FastSin(FastAddRots(g_hero.motion.rot.f[2], ang)) * 0.3f;
                        ledge_yaw = g_hero.motion.rot.f[2];
                        stick_target_v(0, 1.0f);
                        if (g_hero.stick_magnitude < 0.5f ||
                            DEG(45) < FastDiffRots(g_hero.motion.move_yaw, FastAddRots(g_hero.motion.rot.f[2], ang)) ||
                            probe_hero_ledge_edge(v0, &ledge_yaw) == 0) {
                            if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                                HeroEnterMoveState(HERO_STATE_LEDGE_HANG, 1);
                                break;
                            }
                        }
                    }
                        if (0.5f < g_hero.stick_magnitude && pad_pressed_within(PAD_CROSS, scale_ticks(9), 0) &&
                            DEG(135) < FastDiffRots(g_hero.motion.move_yaw, g_hero.motion.rot.f[2])) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                            g_hero.ledge_probe_cooldown = scale_ticks(40);
                            break;
                        }
                        if (pad_pressed_within(PAD_CROSS, scale_ticks(9), 0)) {
                            HeroEnterMoveState(HERO_STATE_LEDGE_JUMP, 1);
                        }
                        break;
                    /* Slipping down steep ground. */
                    case HERO_STATE_SLIP:
                        if (scale_ticks(300) < g_hero.state_timer) {
                            count_hero_death();
                        }
                        if (g_hero.on_slip_ground != 0) {
                            break;
                        }
                        if (g_hero.air_frames.s != 0) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                            break;
                        }
                        HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        break;
                    /* Falling: how long the fall was chooses how the hero lands. */
                    case HERO_STATE_FALL:
                    case HERO_STATE_GRAPPLE_SWING_FALL:
                        if (g_hero.state.step == STEP_FALL_IS_LOW) {
                            if (!(scale_ticks(18) > g_hero.state_timer) || g_hero.ground_distance > 1.75f) {
                                set_hero_animation(HERO_ANIM_FALL, 0, scale_ticks(16));
                                g_hero.state.step = STEP_FALL_IS_HIGH;
                                if (g_hero.state.current == HERO_STATE_GRAPPLE_SWING_FALL) {
                                    g_hero.camera_id = HERO_CAMERA_SWINGSHOT;
                                } else {
                                    g_hero.camera_id = HERO_CAMERA_FOLLOW;
                                }
                            }
                        }
                        if (g_hero.air_frames.s == 0) {
                            int on_level_ground;
                            int high;

                            play_hero_footstep(g_hero.ground_sound_class, 0, 1);
                            play_hero_footstep(g_hero.ground_sound_class, 1, 1);
                            if (g_frame_time * -9.0f > g_hero.motion.displacement.f[2]) {
                                g_hero.motion.displacement.f[2] = g_frame_time * -9.0f;
                            }
                            if (g_frame_time * -9.0f > g_hero.motion.velocity.f[2]) {
                                g_hero.motion.velocity.f[2] = g_frame_time * -9.0f;
                            }
                            if (g_hero.health.hp <= 0) {
                                HeroEnterMoveState(HERO_STATE_DYING, 1);
                                break;
                            }
                            on_level_ground = g_hero.ground_moby == 0;
                            high = STEP_FALL_IS_HIGH;
                            if (!(scale_ticks(90) > g_hero.state_timer)) {
                                if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                    set_hero_animation(HERO_ANIM_LAND, 4, scale_ticks(6));
                                }
                                if (on_level_ground) {
                                    g_hero.move_lock_timer = scale_ticks(22);
                                }
                                configure_hero_point_effect_emission(0.022f, 0.004f, 10, 4, 0, 1);
                                break;
                            }
                            if (g_hero.state.step == high) {
                                if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                    set_hero_animation(HERO_ANIM_LAND, 9, -1.0f);
                                }
                                gravity_set_z(g_hero.motion.momentum.f, g_hero.motion.momentum.f, 0.0f);
                                ClampVectorLength(g_hero.motion.momentum.f, g_frame_time * 7.0f);
                                g_hero.move_lock_timer = scale_ticks(7);
                                if (g_hero.state.prev == HERO_STATE_GRAPPLE_SWING_FALL) {
                                    g_hero.move_lock_timer = scale_ticks(10);
                                }
                                if (on_level_ground) {
                                    if (scale_ticks(50) < g_hero.state_timer) {
                                        g_hero.move_lock_timer = scale_ticks(18);
                                    }
                                }
                                configure_hero_point_effect_emission(0.019f, 0.002f, 10, 2, 0, 1);
                                break;
                            }
                            if (g_hero.stick_magnitude > 0.5f && g_hero.move_lock_timer == 0) {
                                HeroEnterMoveState(HERO_STATE_RUN, 1);
                                configure_hero_point_effect_emission(0.016f, 0.002f, 7, 2, 0, 1);
                                break;
                            }
                            if (g_frame_time * 3.0f < g_hero.motion.flat_speed) {
                                if (HeroEnterMoveState(HERO_STATE_STOP, 0) == 0) {
                                    break;
                                }
                                set_hero_animation(HERO_ANIM_STOP, 0, scale_ticks(12));
                                ClampVectorLength(g_hero.motion.momentum.f, g_frame_time * 7.7f);
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                            configure_hero_point_effect_emission(0.016f, 0.002f, 5, 2, 0, 1);
                            break;
                        }
                        if (g_hero.health.hp <= 0) {
                            break;
                        }
                        if ((g_controller_state.held & PAD_CROSS) && item_available[ITEM_HELI_PACK] != 0 &&
                            hero_slot_item_id(3) != ITEM_HYDRO_PACK && g_hero.pack_disabled == 0 &&
                            g_hero.move_lock_timer == 0 && g_hero.ground_distance > 0.6f) {
                            HeroEnterMoveState(HERO_STATE_PACK_GLIDE, 1);
                            break;
                        }
                        if (g_hero.still_frames > scale_ticks(20)) {
                            int buffer = scale_ticks(6);
                            if (g_hero.jump_buffer_lockout != 0) {
                                buffer = 1;
                            }
                            if (try_start_hero_jump(buffer, 0)) {
                                break;
                            }
                        }
                        if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK && g_hero.pack_disabled == 0) {
                            if (check_pad_press_separation(PAD_CROSS, 10, scale_ticks(9), scale_ticks(8))) {
                                if ((g_controller_state.held & (PAD_R2 | PAD_R1)) &&
                                    (g_controller_state.pressed & PAD_CROSS)) {
                                    if (g_hero.past_jump_apex == 0 || g_hero.ground_distance > 1.5f) {
                                        HeroEnterMoveState(HERO_STATE_PACK_LONG_JUMP, 1);
                                        break;
                                    }
                                }
                            }
                        }
                        if (g_hero.ledge_found != 0) {
                            HeroEnterMoveState(HERO_STATE_LEDGE_HANG_ENTRY, 1);
                            break;
                        }
#if HERO_HAS_GRIND
                        if (g_hero.grind_rail != 0) {
                            HeroEnterMoveState(HERO_STATE_GRIND, 1);
                            break;
                        }
#endif
#if HERO_HAS_ZIPLINE
                        if (g_hero.grab_rail_found != 0) {
                            HeroEnterMoveState(HERO_STATE_ZIPLINE, 1);
                        }
#endif
                        break;
                    /* Falling out of the level. */
                    case HERO_STATE_FATAL_FALL:
                        if ((g_current_level_index == LEVEL_KERWAN && 5.0f > g_hero.motion.pos.f[2]) ||
                            (g_current_level_index == LEVEL_BLARG && 50.0f > g_hero.motion.pos.f[2]) ||
                            (g_current_level_index == LEVEL_KALEBO3 &&
                             (77.0f > g_hero.motion.pos.f[2] || (g_hero.state_timer > 20 && g_hero.wall_hit != 0 &&
                                                                 g_hero.motion.displacement.f[2] >= 0.0f))) ||
                            g_hero.state_timer > scale_ticks(120)) {
#if HERO_HAS_CLANK
                        respawn:
#endif
                            count_hero_death();
                            return;
                        }
                        break;
                    /* Hovering with the Thruster-Pack, until Cross or a double tap of R1. */
                    case HERO_STATE_THRUSTER_HOVER:
                        if (g_hero.on_slip_ground != 0 && g_hero.ground_distance < 0.5f) {
                            HeroEnterMoveState(HERO_STATE_SLIP, 1);
                            break;
                        }
                        {
                            int end_tap = 0;

                            fast_dec_timer(&hero_hover_end_tap_timer);
                            if (hero_hover_end_tap_timer != 0) {
                                end_tap = 1;
                                if (!((g_controller_state.held & PAD_R1) && (g_controller_state.pressed & PAD_R1))) {
                                    end_tap = 0;
                                }
                            }
                            if (g_controller_state.pressed & PAD_R1) {
                                hero_hover_end_tap_timer = scale_ticks(30);
                            }
                            if (!(g_hero.state_timer > scale_ticks(20))) {
                                break;
                            }
                            if (
#if HERO_HAS_HOVER_PACK_FIX
                                hero_slot_item_id(3) == ITEM_THRUSTER_PACK &&
#endif
                                !(g_controller_state.pressed & PAD_CROSS) && !end_tap) {
                                break;
                            }
                        }
                        g_hero.hover_active = 0;
                        g_hero.move_lock_timer = scale_ticks(25);
                        if (g_hero.air_frames.s != 0) {
                            if (HeroEnterMoveState(HERO_STATE_IDLE, 0) == 0) {
                                break;
                            }
                            set_hero_animation(HERO_ANIM_JUMP, 23, scale_ticks(9));
                            configure_hero_point_effect_emission(0.016f, 0.002f, 5, 2, 0, 1);
                            break;
                        }
                        if (HeroEnterMoveState(HERO_STATE_IDLE, 0) == 0) {
                            break;
                        }
                        set_hero_animation(hero_idle_sequence(0), 0, -2.0f);
                        configure_hero_point_effect_emission(0.016f, 0.002f, 5, 2, 0, 1);
                        break;
                    /* Gliding with a pack, while Cross is held. */
                    case HERO_STATE_PACK_GLIDE:
                        if (g_hero.wall_jump_window != 0) {
                            if (scale_ticks(9) > g_hero.state_timer) {
                                int can_wall_jump = 0;
                                if (g_hero.state.prev == HERO_STATE_JUMP || g_hero.state.prev == HERO_STATE_RUN_JUMP ||
                                    g_hero.state.prev == HERO_STATE_DOUBLE_JUMP ||
                                    g_hero.state.prev == HERO_STATE_WALL_JUMP) {
                                    can_wall_jump = 1;
                                }
                                if (can_wall_jump) {
                                    HeroEnterMoveState(HERO_STATE_WALL_JUMP, 1);
                                }
                                break;
                            }
                        }
                        if (g_hero.state_timer > scale_ticks(30) && !(g_controller_state.held & PAD_CROSS) &&
                            !(g_controller_state.held_unmasked & PAD_CROSS)) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                            break;
                        }
                        if (g_hero.ledge_found != 0) {
                            HeroEnterMoveState(HERO_STATE_LEDGE_HANG_ENTRY, 1);
                            break;
                        }
                        if (g_hero.air_frames.s != 0 && !(g_hero.motion.pos.f[2] - g_hero.ground_z.f < 0.4f)) {
                            break;
                        }
                        if (scale_ticks(10) > g_hero.state_timer) {
                            g_hero.jump_buffer_lockout = scale_ticks(12) - g_hero.state_timer;
                        }
                        stick_target_v(0, 1.0f);
                        if (g_hero.state.prev == HERO_STATE_PACK_LONG_JUMP && scale_ticks(4) > g_hero.state_timer) {
                            if (HeroEnterMoveState(HERO_STATE_STOP, 0) == 0) {
                                break;
                            }
                            set_hero_animation(HERO_ANIM_STOP_FROM_STEP, 0, -1.0f);
                            g_hero.move_lock_timer = scale_ticks(34);
                            break;
                        }
                        if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                            HeroEnterMoveState(HERO_STATE_CROUCH, 1);
                            configure_hero_point_effect_emission(0.016f, 0.002f, 5, 2, 0, 1);
                            break;
                        }
                        if (g_hero.target_speed > hero_speed_steps[0].next_speed &&
                            FastDiffRots(g_hero.motion.move_yaw, g_hero.motion.rot.f[2]) < DEG(90)) {
                            if (g_hero.on_ice_ground != 0 || g_hero.wading != 0) {
                                HeroEnterMoveState(HERO_STATE_RUN, 1);
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_RUN, 0);
                            if (g_hero.state.current == HERO_STATE_RUN) {
                                g_hero.state.step = STEP_RUNNING;
                                set_hero_animation(HERO_ANIM_RUN, 2, scale_ticks(8));
                                g_hero.run_start_blending = 1;
                            }
                            configure_hero_point_effect_emission(0.016f, 0.002f, 5, 2, 1, 0);
                            break;
                        }
                        if (hero_speed_steps[0].next_speed < g_hero.target_speed) {
                            if (g_hero.on_ice_ground != 0 || g_hero.wading != 0) {
                                HeroEnterMoveState(HERO_STATE_RUN, 1);
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_RUN, 0);
                            if (g_hero.state.current == HERO_STATE_RUN) {
                                g_hero.state.step = STEP_RUNNING;
                                set_hero_animation(HERO_ANIM_RUN, hero_run_step_start_frames_1, scale_ticks(12));
                            }
                            configure_hero_point_effect_emission(0.016f, 0.002f, 5, 2, 1, 0);
                            break;
                        }
                        if (g_hero.air_frames.s == 0) {
                            if (HeroEnterMoveState(HERO_STATE_IDLE, 0) == 0) {
                                break;
                            }
                            set_hero_animation(hero_idle_sequence(0), 0, -2.0f);
                            configure_hero_point_effect_emission(0.016f, 0.002f, 5, 2, 0, 1);
                            break;
                        }
                        if (HeroEnterMoveState(HERO_STATE_IDLE, 0) == 0) {
                            break;
                        }
                        set_hero_animation(HERO_ANIM_JUMP, 23, scale_ticks(9));
                        configure_hero_point_effect_emission(0.016f, 0.002f, 5, 2, 0, 1);
                        break;
                    /* All the jumps: chaining into another one, matching the animation to the flight, and landing. */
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
                    case HERO_STATE_QUICKSAND_JUMP:
                        if (g_hero.can_chain_high_jump != 0) {
                            int window = get_hero_high_jump_input_window_frames();
                            if (window > 0 && (g_hero.state_timer < window || g_hero.frames_since_landing != 0) &&
                                g_hero.grounded_frames != 0) {
                                if (g_hero.state.current != HERO_STATE_HIGH_JUMP ||
                                    pad_pressed_within(PAD_CROSS, scale_ticks(7), 0)) {
                                    int ok = 1;
                                    if (g_hero.state.current == HERO_STATE_LEDGE_JUMP ||
                                        g_hero.frames_since_landing != 0) {
                                        if (pad_pressed_within(PAD_CROSS, scale_ticks(7), 0) == 0) {
                                            ok = 0;
                                        }
                                    }
                                    if (g_hero.state.current == HERO_STATE_HIGH_JUMP) {
                                        if (g_hero.frames_since_landing == 0) {
                                            ok = 0;
                                        }
                                    }
                                    if (ok) {
                                        if (pad_pressed_within(PAD_MOVE, scale_ticks(5), 0)) {
                                            if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                                                HeroEnterMoveState(HERO_STATE_HIGH_JUMP, 1);
                                                break;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK && g_hero.pack_disabled == 0 &&
                            g_hero.state.current != HERO_STATE_PACK_LONG_JUMP &&
                            g_hero.state.current != HERO_STATE_WALL_JUMP &&
                            g_hero.state.current != HERO_STATE_WATER_JUMP &&
                            g_hero.state.current != HERO_STATE_BURN_JUMP &&
                            g_hero.state.current != HERO_STATE_HELI_JUMP &&
                            g_hero.state.current != HERO_STATE_PACK_JUMP &&
                            g_hero.state.current != HERO_STATE_QUICKSAND_JUMP &&
                            (g_hero.state.current == HERO_STATE_DOUBLE_JUMP || scale_ticks(9) < g_hero.state_timer) &&
                            (g_controller_state.held & (PAD_R2 | PAD_R1))) {
                            if (pad_pressed_within(PAD_CROSS, scale_ticks(8), 0)) {
                                HeroEnterMoveState(HERO_STATE_PACK_LONG_JUMP, 1);
                                break;
                            }
                        }
                        if (scale_ticks(7) > g_hero.state_timer && pad_pressed_within((PAD_R2 | PAD_R1), 2, 0) &&
                            g_hero.state.current != HERO_STATE_PACK_LONG_JUMP &&
                            g_hero.state.current != HERO_STATE_PACK_JUMP &&
                            g_hero.state.current != HERO_STATE_WATER_JUMP &&
                            g_hero.state.current != HERO_STATE_BURN_JUMP &&
                            g_hero.state.current != HERO_STATE_WALL_JUMP &&
                            g_hero.state.current != HERO_STATE_DOUBLE_JUMP &&
                            g_hero.state.current != HERO_STATE_QUICKSAND_JUMP) {
                            if (hero_slot_item_id(3) == ITEM_HELI_PACK && item_available[ITEM_HELI_PACK] != 0 &&
                                g_hero.pack_disabled == 0 && g_frame_time * 0.9f < g_hero.motion.forward_speed) {
                                HeroEnterMoveState(HERO_STATE_PACK_JUMP, 1);
                            } else if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK && g_hero.pack_disabled == 0 &&
                                       g_frame_time * 0.9f < g_hero.motion.forward_speed &&
                                       g_hero.long_jump_lockout == 0) {
                                HeroEnterMoveState(HERO_STATE_PACK_LONG_JUMP, 1);
                            }
                        }
                        if (g_hero.takeoff_frame + scale_ticks(8) < g_hero.state_timer &&
                            (g_hero.past_jump_apex == 0 || scale_ticks(10) < g_hero.frames_to_land) &&
                            g_hero.stick_magnitude < 0.3f &&
                            (g_hero.state.current == HERO_STATE_JUMP || g_hero.state.current == HERO_STATE_RUN_JUMP ||
                             g_hero.state.current == HERO_STATE_THRUSTER_JUMP ||
                             g_hero.state.current == HERO_STATE_HELI_JUMP ||
                             g_hero.state.current == HERO_STATE_DOUBLE_JUMP)) {
                            if (pad_pressed_within((PAD_R2 | PAD_R1), scale_ticks(9), 0)) {
                                if (hero_slot_item_id(3) != ITEM_THRUSTER_PACK) {
                                    break;
                                }
                                if (g_hero.pack_disabled != 0) {
                                    break;
                                }
                                HeroEnterMoveState(HERO_STATE_THRUSTER_SLAM, 1);
                                break;
                            }
                        }
#if HERO_HAS_GRIND
                        if (g_hero.grind_rail != 0) {
                            HeroEnterMoveState(HERO_STATE_GRIND, 1);
                            break;
                        }
#endif
#if HERO_HAS_ZIPLINE
                        if (g_hero.grab_rail_found != 0) {
                            HeroEnterMoveState(HERO_STATE_ZIPLINE, 1);
                            break;
                        }
#endif
                        if (g_hero.jump_max_frames < g_hero.state_timer) {
                            if (g_hero.frames_since_landing == 0) {
                                HeroEnterMoveState(HERO_STATE_FALL, 1);
                                break;
                            }
                        } else if (g_hero.frames_since_landing == 0 &&
                                   (g_hero.state.current == HERO_STATE_PACK_JUMP ||
                                    g_hero.state.current == HERO_STATE_PACK_LONG_JUMP) &&
                                   g_hero.wall_probe_distance < 0.9f && g_hero.wall_hit != 0) {
                            if (FastVecLength(g_hero.motion.velocity.f) > g_frame_time * 7.0f) {
                                float len = FastVecLength(g_hero.motion.displacement.f);
                                if (len < FastVecLength(g_hero.motion.velocity.f) * 0.5f && g_hero.ledge_found == 0 &&
                                    g_hero.ground_distance < 2.0f) {
                                    HeroEnterMoveState(HERO_STATE_WALL_BONK, 1);
                                    break;
                                }
                            }
                        }
                        {
                            int flipping;

                            flipping = 0;
                            if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP && g_hero.anim_frame < 35.0f) {
                                flipping = 1;
                            }
                            if (!(g_hero.state_timer > g_hero.takeoff_frame)) {
                                break;
                            }
                            if (g_hero.state_timer == g_hero.takeoff_frame + 1) {
                                int apex_frames;

                                if (g_hero.velocity_keys_active != 0) {
                                    float frames = g_hero.velocity_keys_start_frame - g_hero.state_timer;
                                    if (0.0f < frames) {
                                        adjust_hero_animation_speed_for_target_frame(
                                            g_hero.keyed_move_target_frame, frames, g_hero.jump_anim_retime_scale,
                                            -1.0f);
                                    }
                                    break;
                                }
                                if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP) {
                                    break;
                                }
                                predict_hero_trajectory_z(g_hero.motion.pos.f, g_hero.motion.velocity.f, &apex_frames,
                                                          g_hero.jump_gravity);
                                adjust_hero_animation_speed_for_target_frame(g_hero.apex_anim_frame, apex_frames,
                                                                             g_hero.jump_anim_retime_scale, -1.0f);
                                if (1.5f < g_hero.anim_speed) {
                                    g_hero.anim_speed = 1.5f;
                                }
                                break;
                            }
                            if (g_hero.velocity_keys_active != 0 &&
                                !(g_hero.state_timer < g_hero.velocity_keys_start_frame) &&
                                g_hero.state_timer < g_hero.velocity_keys_end_frame) {
                                float frames = g_hero.keyed_anim_target_frame - g_hero.velocity_keys_start_frame;
                                if (0.0f < frames) {
                                    adjust_hero_animation_speed_for_target_frame(g_hero.apex_anim_frame, frames,
                                                                                 g_hero.jump_anim_retime_scale, -1.0f);
                                }
                                break;
                            }
                            if (g_hero.in_water_frames == 1) {
                                play_hero_sound(17, 0);
                                emit_hero_surface_effect_burst(3, 24, 1);
                            }
                            if (g_hero.frames_since_landing != 0) {
                                g_hero.frames_since_landing = g_hero.frames_since_landing + 1;
                            } else if (g_hero.air_frames.s == 0 && g_hero.past_jump_apex != 0 && !flipping) {
                                int frame;

                                g_hero.frames_since_landing = scale_ticks(1);
                                configure_hero_point_effect_emission(0.016f, 0.002f, 5, 2, 0, 1);
                                frame = truncate_float_to_s32(g_hero.jump_land_anim_frame) + 2;
                                if (g_hero.target_anim_frame - 1.5f > g_hero.anim_frame) {
                                    set_hero_animation(return_hero_animation_id_unchanged(moby->next_seq), frame,
                                                       scale_ticks(7));
                                }
                            }
                            if (g_hero.frames_since_landing != 0) {
                                g_hero.anim_speed = 1.0f;
                            } else if (g_hero.past_jump_apex != 0) {
                                if (moby->next_frame < truncate_float_to_s32(g_hero.jump_land_anim_frame)) {
                                    if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP && g_hero.anim_frame < 37.0f) {
                                        ApproachValue(&g_hero.anim_speed, 1.0f, g_frame_scale_sq * 0.15f);
                                    } else {
                                        int frames = truncate_float_to_s32(
                                            predict_hero_trajectory_intercept_time(60.0f, g_hero.jump_gravity, -1.0f));
                                        g_hero.frames_to_land = frames;
                                        adjust_hero_animation_speed_for_target_frame(g_hero.target_anim_frame, frames,
                                                                                     g_hero.jump_anim_retime_scale,
                                                                                     g_frame_scale_sq * 0.2f);
                                    }
                                    if (!flipping) {
                                        int frame = truncate_float_to_s32(g_hero.jump_land_anim_frame) + 2;
                                        if (g_hero.anim_speed > 1.8f) {
                                            set_hero_animation(return_hero_animation_id_unchanged(moby->next_seq),
                                                               frame, g_hero.frames_to_land + 3);
                                        }
                                    }
                                    if (0.2f > g_hero.anim_speed) {
                                        g_hero.anim_speed = 0.2f;
                                    }
                                    if (g_hero.anim_speed > 2.7f) {
                                        g_hero.anim_speed = 2.7f;
                                    }
                                }
                                if (g_hero.state.current == HERO_STATE_RUN_JUMP &&
                                    g_hero.target_anim_frame - g_hero.anim_frame > 6.0f &&
                                    (return_hero_animation_id_unchanged(moby->seq) == HERO_ANIM_RUN_JUMP ||
                                     return_hero_animation_id_unchanged(moby->seq) == 9) &&
                                    moby->seq == moby->next_seq &&
                                    hero_speed_steps[1].speed * g_frame_time * 0.1f > g_hero.target_speed &&
                                    g_frame_time * 2.5f > g_hero.motion.flat_speed) {
                                    float blend = (float)scale_ticks(9) / g_hero.anim_speed;
                                    if ((float)scale_ticks(10) < blend) {
                                        blend = scale_ticks(10);
                                    }
                                    set_hero_animation(HERO_ANIM_JUMP,
                                                       (truncate_float_to_s32(g_hero.anim_frame) + 4) / 2, blend);
                                    g_hero.state.current = HERO_STATE_JUMP;
                                }
                                if (truncate_float_to_s32(g_hero.anim_frame) ==
                                    truncate_float_to_s32(g_hero.target_anim_frame)) {
                                    g_hero.anim_speed = 0.0f;
                                }
                            }
                        }
                        if (g_hero.frames_since_landing != 0) {
                            if (g_hero.state.current == HERO_STATE_PACK_JUMP) {
                                if (HeroEnterMoveState(HERO_STATE_STOP, 0) == 0) {
                                    break;
                                }
                                set_hero_animation(HERO_ANIM_STOP_FROM_STEP, 0, -2.0f);
                                FastVecScale(g_hero.motion.momentum.f, g_hero.motion.momentum.f, 0.8f);
                                break;
                            }
                            if (g_hero.on_slip_ground == 0 && g_hero.move_lock_timer == 0) {
                                if (pad_pressed_within(PAD_CROSS, scale_ticks(8), 0)) {
                                    if (g_hero.air_frames.s < scale_ticks(4)) {
                                        if (g_hero.target_speed > hero_speed_steps[0].next_speed &&
                                            FastDiffRots(g_hero.motion.move_yaw, g_hero.motion.rot.f[2]) < DEG(60) &&
                                            hero_speed_steps[1].speed * g_frame_time * 0.85f <
                                                g_hero.motion.flat_speed) {
                                            HeroEnterMoveState(HERO_STATE_RUN_JUMP, 1);
                                            break;
                                        }
                                        HeroEnterMoveState(HERO_STATE_JUMP, 1);
                                        break;
                                    }
                                }
                            }
                        }
                        if (g_hero.frames_since_landing > scale_ticks(1) &&
                            g_hero.state.current != HERO_STATE_PACK_JUMP) {
                            update_hero_locomotion_state();
                        } else if (g_hero.past_jump_apex != 0 && !(g_hero.fall_delay_frames > g_hero.state_timer) &&
                                   g_hero.ground_distance > g_hero.fall_start_distance) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                        }
                        if (g_hero.state.current == HERO_STATE_PACK_LONG_JUMP && scale_ticks(60) < g_hero.state_timer &&
                            g_hero.ground_distance > 1.5f) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                            break;
                        }
                        {
                            int can_wall_jump = 0;
                            if (g_hero.state.current == HERO_STATE_JUMP ||
                                g_hero.state.current == HERO_STATE_RUN_JUMP ||
                                g_hero.state.current == HERO_STATE_WALL_JUMP) {
                                can_wall_jump = 1;
                            }
                            if (g_hero.wall_jump_window != 0 && g_hero.frames_since_landing == 0 && can_wall_jump) {
                                if (g_hero.state.current != HERO_STATE_WALL_JUMP ||
                                    scale_ticks(25) < g_hero.state_timer) {
                                    int frames_ago;
                                    int buffer = scale_ticks(7);
                                    if (g_hero.state.current == HERO_STATE_WALL_JUMP) {
                                        buffer = scale_ticks(7);
                                    }
                                    if (pad_pressed_within(PAD_CROSS, buffer, &frames_ago)) {
                                        if (frames_ago < g_hero.state_timer) {
                                            HeroEnterMoveState(HERO_STATE_WALL_JUMP, 1);
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                        if (g_hero.state.current == HERO_STATE_PACK_JUMP ||
                            g_hero.state.current == HERO_STATE_PACK_LONG_JUMP) {
                            if (scale_ticks(25) < g_hero.state_timer && g_hero.on_no_walk_moby != 0) {
                                g_hero.glide_min_frames = scale_ticks(20);
                            }
                        }
                        {
                            int delay;
                            int buffer;

                            delay = scale_ticks(20);
                            if (g_hero.state.current == HERO_STATE_PACK_LONG_JUMP) {
                                delay = scale_ticks(8);
                            }
                            if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP && g_hero.ground_distance > 4.0f) {
                                if (g_hero.past_jump_apex == 0 && g_hero.anim_speed < 1.3f) {
                                    ApproachValue(&g_hero.anim_speed, 1.3f, frame_scale * 0.1f);
                                }
                                delay = scale_ticks(17);
                                g_hero.glide_min_frames = delay;
                            }
                            buffer = g_hero.state_timer - 4;
                            if (buffer < 2) {
                                buffer = 2;
                            }
                            if (scale_ticks(30) < buffer) {
                                buffer = scale_ticks(30);
                            }
                            if (g_hero.frames_since_landing == 0 && g_hero.state.current != HERO_STATE_WATER_JUMP &&
                                g_hero.state.current != HERO_STATE_LEDGE_JUMP &&
                                g_hero.state.current != HERO_STATE_WALL_JUMP &&
                                g_hero.state.current != HERO_STATE_HIGH_JUMP &&
                                g_hero.state.current != HERO_STATE_BURN_JUMP &&
                                g_hero.state.current != HERO_STATE_QUICKSAND_JUMP) {
                                if (pad_pressed_within(PAD_CROSS, buffer, 0) ||
                                    g_hero.state.current == HERO_STATE_DOUBLE_JUMP ||
                                    g_hero.state.current == HERO_STATE_HELI_JUMP ||
                                    g_hero.state.current == HERO_STATE_THRUSTER_JUMP) {
                                    if (g_hero.state.current != HERO_STATE_DOUBLE_JUMP &&
                                        g_hero.item_anim_active == 0 &&
                                        (g_hero.on_slip_ground == 0 || !(g_hero.ground_distance < 0.4f)) &&
                                        g_hero.can_double_jump != 0 && scale_ticks(14) < g_hero.state_timer &&
                                        (g_hero.past_jump_apex == 0 ||
                                         (g_hero.ground_distance > 0.7f &&
                                          absolute_float(gravity_z(g_hero.motion.velocity.f)) < g_frame_time * 5.8f))) {
                                        HeroEnterMoveState(HERO_STATE_DOUBLE_JUMP, 1);
                                    } else if (item_available[ITEM_HELI_PACK] != 0 &&
                                               hero_slot_item_id(3) != ITEM_HYDRO_PACK && g_hero.pack_disabled == 0 &&
                                               (g_controller_state.held & PAD_CROSS) && delay < g_hero.state_timer &&
                                               g_hero.glide_min_frames < g_hero.state_timer) {
                                        float lim = 0.6f;
                                        if (g_hero.state.current == HERO_STATE_RUN_JUMP ||
                                            g_hero.state.current == HERO_STATE_JUMP) {
                                            lim = 1.0f;
                                        }
                                        if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP) {
                                            lim = 1.5f;
                                        }
                                        if (lim < g_hero.ground_distance) {
                                            HeroEnterMoveState(HERO_STATE_PACK_GLIDE, 1);
                                        }
                                    }
                                }
                            }
                        }
                        if (g_hero.ledge_found != 0 && g_hero.state.current != HERO_STATE_HIGH_JUMP) {
                            HeroEnterMoveState(HERO_STATE_LEDGE_HANG_ENTRY, 1);
                        }
                        break;
                    /* Thrown back by a hit. */
                    case HERO_STATE_HURT:
                        if (12.5f < g_hero.anim_frame && g_hero.air_frames.s != 0 && g_hero.ground_distance > 1.0f) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                            break;
                        }
#if HERO_HAS_GRIND
                        if (g_current_level_index == LEVEL_KALEBO3 && 0.0f > g_hero.motion.velocity.f[2] &&
                            g_hero.health.hp == 0 && g_hero.state.prev_control_mode == HERO_MODE_GRIND) {
                            HeroEnterMoveState(HERO_STATE_FATAL_FALL, 1);
                            break;
                        }
#endif
                        if (g_hero.state_timer > scale_ticks(27)) {
                            if (g_hero.health.hp <= 0) {
#if HERO_HAS_BURNING_GROUND
                                if (g_hero.on_burning_ground != 0) {
                                    HeroEnterMoveState(HERO_STATE_BURN_DEATH, 1);
                                    break;
                                }
#endif
                                HeroEnterMoveState(HERO_STATE_DYING, 1);
                                break;
                            }
                            if (g_hero.state.prev == HERO_STATE_THRUSTER_HOVER) {
                                HeroEnterMoveState(HERO_STATE_THRUSTER_HOVER, 1);
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_IDLE, 0);
                        }
                        break;
#if HERO_HAS_HOVERBOARD
                    /* The hoverboard race: riding, jumping (higher uphill), tricks and crashes. */
                    case HERO_STATE_HOVERBOARD:
                        FastDecTimer(&g_hero.board_jump_cooldown);
                        if (update_hero_hoverboard_crash()) {
                            break;
                        }
                        if (g_hero.board_jump_frames != 0) {
                            if (g_hero.air_frames.s == 0) {
                                g_hero.hoverboard_airborne = 0;
                                g_hero.board_jump_frames = 0;
                                g_hero.board_jump_cooldown = scale_ticks(5);
                            }
                            if (g_hero.board_jump_frames != 0) {
                                g_hero.board_jump_frames++;
                            }
                        }
                        {
                            float top;
                            float up;
                            int i;

                            top = 0.0f;
                            g_hero.ground_distance_history[g_hero.ground_distance_history_index] =
                                g_hero.ground_distance;
                            g_hero.height_ring_count++;
                            if (g_hero.height_ring_count > 32) {
                                g_hero.height_ring_count = 32;
                            }
                            g_hero.ground_distance_history_index = (g_hero.ground_distance_history_index + 1) % 32;
                            for (i = 0; i < scale_ticks(30); i++) {
                                int idx = (g_hero.ground_distance_history_index - i + 32) % 32;
                                if (g_hero.height_ring_count - 1 < idx) {
                                    idx = g_hero.height_ring_count - 1;
                                }
                                if (top < g_hero.ground_distance_history[idx]) {
                                    top = g_hero.ground_distance_history[idx];
                                }
                            }
                            qcopy_nc(v0, g_hero.motion.resolved_velocity.f);
                            if (-0.025f < v0[2]) {
                                up = FastSin(g_hero.ground_slope.f) * g_hero.motion.flat_speed;
                                if (up < 0.0f) {
                                    up = 0.0f;
                                }
                                if (up > g_hero.motion.flat_speed * 0.5f) {
                                    up = g_hero.motion.flat_speed * 0.5f;
                                }
                            } else {
                                up = v0[2];
                            }
                            if (v0[2] < 0.0f) {
                                v0[2] = 0.0f;
                            }
                            if (up < 0.0f) {
                                up = 0.0f;
                            }
                            if (g_hero.on_jump_boost_ground != 0) {
                                g_hero.high_jump_window = scale_ticks(7);
                            }
                            FastDecTimer(&g_hero.high_jump_window);
                            if (g_hero.board_jump_frames == 0) {
                                if ((g_hero.air_frames.s < scale_ticks(4) || g_hero.hoverboard_airborne == 0) &&
                                    g_hero.board_jump_cooldown == 0) {
                                    if (pad_pressed_within(PAD_CROSS, scale_ticks(9), 0)) {
                                        g_hero.board_jump_frames = 1;
                                        g_hero.hoverboard_airborne = 1;
                                        FastMemSet(&g_hero.smoothed_spin_stick, 0, 96);
                                        if (g_hero.high_jump_window != 0) {
                                            float z = up + g_frame_time * 14.7f;
                                            g_hero.motion.resolved_velocity.f[2] = z;
                                            g_hero.motion.resolved_velocity_z.f[2] = z;
                                            g_hero.motion.displacement.f[2] = z;
                                            HeroEnterMoveState(HERO_STATE_HOVERBOARD_JUMP, 1);
                                            break;
                                        }
                                        {
                                            int blend = scale_ticks(10);
                                            float z;

                                            set_hero_animation(select_hero_hoverboard_animation_variant(), 5, blend);
                                            if (g_hero.hoverboard_moby != 0) {
                                                MobyBlendAnimation(g_hero.hoverboard_moby, 6, 5, blend);
                                            }
                                            z = up + g_frame_time * 5.5f;
                                            g_hero.motion.resolved_velocity.f[2] = z;
                                            g_hero.motion.resolved_velocity_z.f[2] = z;
                                            g_hero.motion.displacement.f[2] = z;
                                        }
                                        break;
                                    }
                                }
                            }
                            if (g_hero.board_jump_frames != 0 && g_hero.board_jump_frames < scale_ticks(17) &&
                                g_hero.state.current != HERO_STATE_HOVERBOARD_JUMP &&
                                ((g_controller_state.held & PAD_CROSS) || g_hero.board_jump_frames < scale_ticks(4))) {
                                float dz = g_frame_time * 0.59f;
                                g_hero.motion.displacement.f[2] += dz;
                                g_hero.motion.resolved_velocity.f[2] = v0[2] + dz;
                                g_hero.motion.resolved_velocity_z.f[2] = v0[2] + dz;
                            }
                        }
                        update_hero_hoverboard_trick_animations();
                        process_hero_race_object_interactions();
                        update_hero_hoverboard_trick_score();
                        if ((g_hero.moby->next_seq == HERO_ANIM_BOARD_AIR ||
                             g_hero.moby->next_seq == HERO_ANIM_BOARD_AIR_ARMED) &&
                            g_hero.moby->next_frame < 12) {
                            if (g_hero.board_jump_land_frames != 0) {
                                adjust_hero_animation_speed_for_target_frame(27.0f, g_hero.board_jump_land_frames, 0.5f,
                                                                             -1.0f);
                            }
                            if (g_hero.anim_speed > 1.2f) {
                                g_hero.anim_speed = 1.2f;
                            }
                        }
                        {
                            int next = select_board_ground_anim();

                            if ((moby->next_seq == HERO_ANIM_BOARD_RIDE ||
                                 moby->next_seq == HERO_ANIM_BOARD_RIDE_ARMED) &&
                                (next == 104 || next == 126)) {
                                set_hero_animation(next, 0, scale_ticks(7));
                            } else if ((moby->next_seq == HERO_ANIM_BOARD_BOOST ||
                                        moby->next_seq == HERO_ANIM_BOARD_BOOST_ARMED) &&
                                       (next == 82 || next == 125)) {
                                set_hero_animation(next, 0, scale_ticks(17));
                            }
                            if (g_hero.frames_off_ground.s == 0) {
                                g_hero.anim_speed = 1.0f;
                                if ((g_hero.moby->next_seq == HERO_ANIM_BOARD_AIR ||
                                     g_hero.moby->next_seq == HERO_ANIM_BOARD_AIR_ARMED) &&
                                    g_hero.anim_frame < 25.0f) {
                                    set_hero_animation(select_hero_hoverboard_animation_variant(), 14, scale_ticks(8));
                                }
                            }
                            if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                                if (g_hero.moby->next_seq != next) {
                                    set_hero_animation(next, 0, scale_ticks(10));
                                }
                            }
                        }
                        break;
                    case HERO_STATE_HOVERBOARD_JUMP:
                        if (g_hero.moby->next_seq == HERO_ANIM_BOARD_AIR ||
                            g_hero.moby->next_seq == HERO_ANIM_BOARD_AIR_ARMED) {
                            g_hero.board_jump_land_frames = truncate_float_to_s32(
                                predict_hero_trajectory_intercept_time(60.0f, g_hero.board_gravity, -1.0f));
                            if (g_hero.board_jump_land_frames != 0) {
                                adjust_hero_animation_speed_for_target_frame(27.0f, g_hero.board_jump_land_frames, 0.5f,
                                                                             -1.0f);
                            }
                            if (g_hero.anim_speed > 2.2f) {
                                g_hero.anim_speed = 2.2f;
                            }
                        }
                        if (update_hero_hoverboard_crash()) {
                            break;
                        }
                        update_hero_hoverboard_trick_animations();
                        process_hero_race_object_interactions();
                        update_hero_hoverboard_trick_score();
                        break;
                    case HERO_STATE_HOVERBOARD_CRASH:
                        if (g_current_level_index == LEVEL_RILGAR && 61.4f > g_hero.motion.pos.f[2]) {
                            g_hero.board_floor_z = 61.4f;
                            HeroEnterMoveState(HERO_STATE_HOVERBOARD_SPLASH, 1);
                            g_hero.board_respawn_delay = scale_ticks(70) - g_hero.state_timer;
                            if (g_hero.board_respawn_delay < scale_ticks(30)) {
                                g_hero.board_respawn_delay = scale_ticks(30);
                            }
                            return;
                        }
                        if (g_current_level_index == LEVEL_KALEBO3 && 76.0f > g_hero.motion.pos.f[2]) {
                            g_hero.board_floor_z = 76.0f;
                            HeroEnterMoveState(HERO_STATE_HOVERBOARD_SPLASH, 1);
                            g_hero.board_respawn_delay = scale_ticks(70) - g_hero.state_timer;
                            if (g_hero.board_respawn_delay < scale_ticks(30)) {
                                g_hero.board_respawn_delay = scale_ticks(30);
                            }
                            return;
                        }
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            compute_hero_hoverboard_respawn_transform(v0, v1);
                            g_hero.board_air_yaw = v1[2];
                            place_hero(v0, v1, HERO_STATE_HOVERBOARD, 1);
                        }
                        break;
                    case HERO_STATE_HOVERBOARD_SPLASH:
                        if (5.0f > g_hero.motion.pos.f[0] || 5.0f > g_hero.motion.pos.f[1] ||
                            g_hero.state_timer > g_hero.board_respawn_delay) {
                            compute_hero_hoverboard_respawn_transform(v0, v1);
                            g_hero.board_air_yaw = v1[2];
                            place_hero(v0, v1, HERO_STATE_HOVERBOARD, 1);
                        }
                        break;
                    case HERO_STATE_HOVERBOARD_WALL_HIT:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            compute_hero_hoverboard_respawn_transform(v0, v1);
                            g_hero.board_air_yaw = v1[2];
                            place_hero(v0, v1, HERO_STATE_HOVERBOARD, 1);
                        }
                        break;
#endif
#if HERO_HAS_CLANK
                    /* Clank on his own: the same moves as above, fewer of them. */
                    case HERO_STATE_CLANK_IDLE:
                        if (g_hero.antenna_flash_timer > scale_ticks(57) - scale_ticks(15)) {
                            set_hero_animation(CLANK_ANIM_ANTENNA_FLASH, 0, scale_ticks(10));
                            break;
                        }
                        if (g_hero.antenna_flash_timer == 0 && (g_hero.anim_flags & MOBY_ANIM_LOOPED)) {
                            if (g_hero.moby->next_seq != CLANK_ANIM_IDLE) {
                                set_hero_animation(CLANK_ANIM_IDLE, 0, scale_ticks(12));
                            } else if (random_float_between(0.0f, 1.0f) < 0.5f) {
                                set_hero_animation(CLANK_ANIM_IDLE_FIDGET, 0, scale_ticks(8));
                            }
                        }
                        if (g_hero.on_slip_ground != 0) {
                            HeroEnterMoveState(HERO_STATE_CLANK_SLIP, 1);
                            break;
                        }
                        if (g_controller_state.held & (PAD_L2 | PAD_L1)) {
                            HeroEnterMoveState(HERO_STATE_LOOK, 1);
                            break;
                        }
                        if (g_hero.air_frames.s != 0) {
                            HeroEnterMoveState(HERO_STATE_CLANK_FALL, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_CROSS, scale_ticks(8), 0)) {
                            HeroEnterMoveState(HERO_STATE_CLANK_JUMP, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_SQUARE, scale_ticks(9), 0)) {
                            HeroEnterMoveState(HERO_STATE_CLANK_ATTACK, 1);
                            break;
                        }
                        stick_target_v(0, 1.0f);
                        if (g_hero.stick_magnitude > 0.2f && g_hero.target_speed > 0.0f) {
                            HeroEnterMoveState(HERO_STATE_CLANK_RUN, 1);
                            break;
                        }
                        if (g_hero.antenna_flash_timer == 0 && g_hero.moby->next_seq == CLANK_ANIM_ANTENNA_FLASH) {
                            set_hero_animation(CLANK_ANIM_IDLE, 0, scale_ticks(12));
                        }
                        break;
                    case HERO_STATE_CLANK_ATTACK:
                        if (g_hero.on_slip_ground != 0) {
                            HeroEnterMoveState(HERO_STATE_CLANK_SLIP, 1);
                            break;
                        }
                        {
                            HeroAttack *rec = &attack_records[g_hero.attack_record];
                            int jump_buffer;

                            if (g_hero.anim_changing == 0 && (float)rec->end_frame < g_hero.anim_frame) {
                                HeroEnterMoveState(HERO_STATE_CLANK_IDLE, 0);
                            }
                            if (g_hero.anim_changing == 0 && (float)rec->next_frame <= g_hero.anim_frame) {
                                int buffer = truncate_float_to_s32(g_hero.anim_frame) - rec->buffer_frame;

                                if (buffer < 1) {
                                    buffer = 1;
                                }
                                if (scale_ticks(15) < buffer) {
                                    buffer = scale_ticks(15);
                                }
                                if (pad_pressed_within(PAD_SQUARE, buffer, 0)) {
                                    HeroEnterMoveState(HERO_STATE_CLANK_ATTACK, 1);
                                }
                            }
                            jump_buffer = (truncate_float_to_s32(g_hero.anim_frame) - rec->buffer_frame) * 2;
                            if ((float)rec->jump_frame < g_hero.anim_frame && g_hero.anim_changing == 0) {
                                if (pad_pressed_within(PAD_CROSS, jump_buffer, 0)) {
                                    HeroEnterMoveState(HERO_STATE_CLANK_JUMP, 1);
                                }
                            }
                        }
                        break;
                    case HERO_STATE_CLANK_JUMP:
                    case HERO_STATE_CLANK_LEDGE_JUMP:
                        if (!(g_hero.state_timer > g_hero.takeoff_frame)) {
                            break;
                        }
                        if (g_hero.state_timer == g_hero.takeoff_frame + scale_ticks(1)) {
                            int apex_frames;

                            predict_hero_trajectory_z(g_hero.motion.pos.f, g_hero.motion.velocity.f, &apex_frames,
                                                      g_hero.jump_gravity);
                            adjust_hero_animation_speed_for_target_frame(g_hero.apex_anim_frame, apex_frames, 0.5f,
                                                                         -1.0f);
                            break;
                        }
                        if (g_hero.velocity_keys_active != 0 &&
                            !(g_hero.state_timer < g_hero.velocity_keys_start_frame) &&
                            g_hero.state_timer < g_hero.velocity_keys_end_frame) {
                            float frames = g_hero.keyed_anim_target_frame - g_hero.velocity_keys_start_frame;
                            if (0.0f < frames) {
                                adjust_hero_animation_speed_for_target_frame(g_hero.apex_anim_frame, frames, 0.5f,
                                                                             -1.0f);
                            }
                            break;
                        }
                        if (g_hero.frames_since_landing != 0) {
                            g_hero.frames_since_landing = g_hero.frames_since_landing + 1;
                        } else if (g_hero.air_frames.s == 0 && g_hero.past_jump_apex != 0) {
                            int frame;

                            g_hero.frames_since_landing = scale_ticks(1);
                            frame = truncate_float_to_s32(g_hero.target_anim_frame) + 3;
                            if (g_hero.anim_frame < g_hero.target_anim_frame) {
                                set_hero_animation(moby->next_seq, frame, scale_ticks(6));
                            }
                        }
                        if (g_hero.frames_since_landing != 0) {
                            g_hero.anim_speed = 1.0f;
                        } else if (g_hero.past_jump_apex != 0) {
                            if (moby->next_frame < truncate_float_to_s32(g_hero.target_anim_frame)) {
                                int frames = truncate_float_to_s32(
                                    predict_hero_trajectory_intercept_time(60.0f, g_hero.jump_gravity, -1.0f));
                                int frame;

                                g_hero.frames_to_land = frames;
                                adjust_hero_animation_speed_for_target_frame(g_hero.target_anim_frame, frames, 0.5f,
                                                                             -1.0f);
                                frame = truncate_float_to_s32(g_hero.target_anim_frame) + 1;
                                if (g_hero.anim_speed > 1.8f) {
                                    set_hero_animation(moby->next_seq, frame, g_hero.frames_to_land + 2);
                                }
                                if (g_hero.anim_speed < 0.2f) {
                                    g_hero.anim_speed = 0.2f;
                                }
                                if (g_hero.anim_speed > 2.7f) {
                                    g_hero.anim_speed = 2.7f;
                                }
                            }
                            if (truncate_float_to_s32(g_hero.anim_frame) ==
                                truncate_float_to_s32(g_hero.target_anim_frame)) {
                                g_hero.anim_speed = 0.0f;
                            }
                        }
                        if (g_hero.frames_since_landing != 0 && g_hero.move_lock_timer == 0) {
                            if (pad_pressed_within(PAD_CROSS, scale_ticks(4), 0)) {
                                if (g_hero.air_frames.s < scale_ticks(4)) {
                                    stick_target_v(0, 1.0f);
                                    HeroEnterMoveState(HERO_STATE_CLANK_JUMP, 1);
                                    break;
                                }
                            }
                        }
                        if (scale_ticks(1) < g_hero.frames_since_landing) {
                            g_hero.camera_id = HERO_CAMERA_FOLLOW;
                            stick_target_v(0, 1.0f);
                            if (g_hero.target_speed > hero_speed_steps[0].next_speed && g_hero.stick_magnitude > 0.5f &&
                                g_hero.on_slip_ground == 0 && g_hero.move_lock_timer == 0 &&
                                FastDiffRots(g_hero.motion.move_yaw, g_hero.motion.rot.f[2]) < DEG(90)) {
                                HeroEnterMoveState(HERO_STATE_CLANK_RUN, 1);
                            } else if (g_hero.frames_since_landing > scale_ticks(12)) {
                                HeroEnterMoveState(HERO_STATE_CLANK_IDLE, 1);
                            }
                        }
                        if (2.0f < g_hero.ground_distance && g_hero.past_jump_apex != 0 &&
                            scale_ticks(40) < g_hero.state_timer) {
                            HeroEnterMoveState(HERO_STATE_CLANK_FALL, 1);
                            break;
                        }
                        if (g_hero.past_jump_apex != 0 && g_hero.ground_distance < 0.2f) {
                            if (pad_pressed_within(PAD_SQUARE, scale_ticks(5), 0)) {
                                HeroEnterMoveState(HERO_STATE_CLANK_ATTACK, 1);
                                break;
                            }
                        }
                        if (g_hero.ledge_found != 0) {
                            HeroEnterMoveState(HERO_STATE_CLANK_LEDGE_HANG_ENTRY, 1);
                            break;
                        }
                        if (g_hero.state.current != HERO_STATE_CLANK_LEDGE_JUMP) {
                            if (pad_pressed_within(PAD_CROSS, scale_ticks(5), 0)) {
                                if (g_hero.ground_distance > 0.55f) {
                                    HeroEnterMoveState(HERO_STATE_CLANK_GLIDE, 1);
                                }
                            }
                        }
                        break;
                    case HERO_STATE_CLANK_GLIDE:
                        if (g_hero.state_timer > scale_ticks(30) && !(g_controller_state.held & PAD_CROSS)) {
                            HeroEnterMoveState(HERO_STATE_CLANK_FALL, 1);
                            break;
                        }
                        if (g_hero.ledge_found != 0) {
                            HeroEnterMoveState(HERO_STATE_CLANK_LEDGE_HANG_ENTRY, 1);
                            break;
                        }
                        if (g_hero.air_frames.s != 0 && !(g_hero.motion.pos.f[2] - g_hero.ground_z.f < 0.0f)) {
                            break;
                        }
                        if (scale_ticks(10) > g_hero.state_timer) {
                            g_hero.jump_buffer_lockout = scale_ticks(12) - g_hero.state_timer;
                        }
                        if (g_hero.stick_magnitude > 0.3f) {
                            HeroEnterMoveState(HERO_STATE_CLANK_RUN, 1);
                            break;
                        }
                        if (g_hero.air_frames.s == 0) {
                            HeroEnterMoveState(HERO_STATE_CLANK_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_CLANK_FALL:
                        if (g_current_level_index == LEVEL_BLARG && 115.0f > g_hero.motion.pos.f[2]) {
                            goto respawn;
                        }
                        if (g_hero.air_frames.s == 0) {
                            if (g_frame_time * -9.0f > g_hero.motion.displacement.f[2]) {
                                g_hero.motion.displacement.f[2] = g_frame_time * -9.0f;
                            }
                            if (g_frame_time * -9.0f > g_hero.motion.velocity.f[2]) {
                                g_hero.motion.velocity.f[2] = g_frame_time * -9.0f;
                            }
                            if (g_hero.health.hp <= 0) {
                                HeroEnterMoveState(HERO_STATE_CLANK_DYING, 1);
                                break;
                            }
                            if (g_hero.stick_magnitude > 0.5f && g_hero.move_lock_timer == 0) {
                                HeroEnterMoveState(HERO_STATE_CLANK_RUN, 1);
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_CLANK_IDLE, 1);
                            break;
                        }
                        if (g_hero.health.hp <= 0) {
                            break;
                        }
                        if (g_hero.ledge_found != 0) {
                            HeroEnterMoveState(HERO_STATE_CLANK_LEDGE_HANG_ENTRY, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_CROSS, scale_ticks(5), 0)) {
                            if (g_hero.ground_distance > 0.6f) {
                                HeroEnterMoveState(HERO_STATE_CLANK_GLIDE, 1);
                            }
                        }
                        break;
                    case HERO_STATE_CLANK_SLIP:
                        if (scale_ticks(300) < g_hero.state_timer) {
                            count_hero_death();
                        }
                        if (g_hero.on_slip_ground != 0) {
                            break;
                        }
                        if (g_hero.air_frames.s != 0) {
                            HeroEnterMoveState(HERO_STATE_CLANK_FALL, 1);
                            break;
                        }
                        HeroEnterMoveState(HERO_STATE_CLANK_IDLE, 1);
                        break;
                    case HERO_STATE_CLANK_RUN:
                    case HERO_STATE_CLANK_80:
                        if (g_hero.on_slip_ground != 0) {
                            HeroEnterMoveState(HERO_STATE_CLANK_SLIP, 1);
                            break;
                        }
                        if (g_hero.state.current == HERO_STATE_CLANK_RUN) {
                            if (g_hero.anim_changing == 0 && g_frame_time * 3.0f * 0.5f > g_hero.motion.full_speed &&
                                g_hero.moby->next_seq != CLANK_ANIM_WALK) {
                                Moby *m = g_hero.moby;
                                int frame =
                                    (m->next_frame * m->pclass->seqs[2]->nframes / m->pclass->seqs[3]->nframes + 1) %
                                    m->pclass->seqs[2]->nframes;

                                set_hero_animation(CLANK_ANIM_WALK, frame, scale_ticks(8));
                            } else if (g_hero.anim_changing == 0 &&
                                       g_frame_time * 3.0f * 0.6f < g_hero.motion.full_speed &&
                                       g_hero.moby->next_seq != CLANK_ANIM_RUN) {
                                Moby *m = g_hero.moby;
                                int frame =
                                    (m->next_frame * m->pclass->seqs[3]->nframes / m->pclass->seqs[2]->nframes + 7) %
                                    m->pclass->seqs[3]->nframes;

                                set_hero_animation(CLANK_ANIM_RUN, frame, scale_ticks(8));
                            }
                            if (g_hero.moby->next_seq == CLANK_ANIM_WALK) {
                                g_hero.anim_speed = g_hero.motion.full_speed * 90.0f;
                            } else if (g_hero.moby->next_seq == CLANK_ANIM_RUN) {
                                g_hero.anim_speed = g_hero.motion.full_speed * 20.0f;
                            }
                        } else {
                            g_hero.anim_speed = g_hero.motion.full_speed * 196.0f;
                        }
                        if (pad_pressed_within(PAD_CROSS, scale_ticks(8), 0)) {
                            HeroEnterMoveState(HERO_STATE_CLANK_JUMP, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_SQUARE, scale_ticks(9), 0)) {
                            HeroEnterMoveState(HERO_STATE_CLANK_ATTACK, 1);
                            break;
                        }
                        if (!(g_hero.air_frames.s < scale_ticks(5))) {
                            if (g_hero.ground_distance > 0.8f || g_hero.ground_slope.f > DEG(50)) {
                                HeroEnterMoveState(HERO_STATE_CLANK_FALL, 1);
                                break;
                            }
                        }
                        if (g_hero.air_frames.s == 0 && g_hero.stick_magnitude < 0.17f) {
                            HeroEnterMoveState(HERO_STATE_CLANK_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_CLANK_HURT:
                        if (!(g_hero.state_timer < scale_ticks(32)) && g_hero.air_frames.s != 0 &&
                            g_hero.ground_distance > 1.0f) {
                            HeroEnterMoveState(HERO_STATE_CLANK_FALL, 1);
                            break;
                        }
                        if (g_hero.state_timer > scale_ticks(35)) {
                            if (g_hero.health.hp <= 0) {
                                HeroEnterMoveState(HERO_STATE_CLANK_DYING, 1);
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_CLANK_IDLE, 0);
                        }
                        break;
                    case HERO_STATE_CLANK_LEDGE_HANG_ENTRY:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            HeroEnterMoveState(HERO_STATE_CLANK_LEDGE_HANG, 1);
                        }
                        break;
                    case HERO_STATE_CLANK_LEDGE_HANG: {
                        float ledge_yaw;

                        stick_target_v(0, 1.0f);
                        qcopy(v0, g_hero.motion.pos.f);
                        ledge_yaw = g_hero.motion.rot.f[2];
                        if (probe_hero_ledge_edge(v0, &ledge_yaw) == 0) {
                            HeroEnterMoveState(HERO_STATE_CLANK_FALL, 1);
                            g_hero.ledge_probe_cooldown = scale_ticks(10);
                            break;
                        }
                        if ((g_hero.stick_magnitude > 0.5f && pad_pressed_within(PAD_CROSS, scale_ticks(9), 0) &&
                             DEG(135) < FastDiffRots(g_hero.motion.move_yaw, g_hero.motion.rot.f[2])) ||
                            (g_controller_state.held & (PAD_R2 | PAD_R1))) {
                            HeroEnterMoveState(HERO_STATE_CLANK_FALL, 1);
                            g_hero.ledge_probe_cooldown = scale_ticks(10);
                            break;
                        }
                        if (pad_pressed_within(PAD_CROSS, scale_ticks(9), 0)) {
                            HeroEnterMoveState(HERO_STATE_CLANK_LEDGE_JUMP, 1);
                            break;
                        }
                        if (0.5f < g_hero.stick_magnitude &&
                            FastDiffRots(g_hero.motion.move_yaw, FastAddRots(g_hero.motion.rot.f[2], DEG(90))) <
                                DEG(45)) {
                            float ledge_yaw;

                            qcopy(v1, g_hero.motion.pos.f);
                            v1[0] += FastCos(FastAddRots(g_hero.motion.rot.f[2], DEG(90))) * 0.3f;
                            v1[1] += FastSin(FastAddRots(g_hero.motion.rot.f[2], DEG(90))) * 0.3f;
                            ledge_yaw = g_hero.motion.rot.f[2];
                            if (probe_hero_ledge_edge(v1, &ledge_yaw)) {
                                HeroEnterMoveState(HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_PLUS_90, 1);
                            }
                            break;
                        }
                        if (0.5f < g_hero.stick_magnitude &&
                            FastDiffRots(g_hero.motion.move_yaw, FastAddRots(g_hero.motion.rot.f[2], -DEG(90))) <
                                DEG(45)) {
                            float ledge_yaw;

                            qcopy(v1, g_hero.motion.pos.f);
                            v1[0] += FastCos(FastAddRots(g_hero.motion.rot.f[2], -DEG(90))) * 0.3f;
                            v1[1] += FastSin(FastAddRots(g_hero.motion.rot.f[2], -DEG(90))) * 0.3f;
                            ledge_yaw = g_hero.motion.rot.f[2];
                            if (probe_hero_ledge_edge(v1, &ledge_yaw)) {
                                HeroEnterMoveState(HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_MINUS_90, 1);
                            }
                        }
                        break;
                    }
                    case HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_PLUS_90:
                    case HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_MINUS_90: {
                        float ledge_yaw;
                        float ang;

                        qcopy(v0, g_hero.motion.pos.f);
                        ang = DEG(90);
                        if (g_hero.state.current == HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_MINUS_90) {
                            ang = -DEG(90);
                        }
                        v0[0] += FastCos(FastAddRots(g_hero.motion.rot.f[2], ang)) * 0.3f;
                        v0[1] += FastSin(FastAddRots(g_hero.motion.rot.f[2], ang)) * 0.3f;
                        ledge_yaw = g_hero.motion.rot.f[2];
                        stick_target_v(0, 1.0f);
                        if (g_hero.stick_magnitude < 0.5f ||
                            DEG(45) < FastDiffRots(g_hero.motion.move_yaw, FastAddRots(g_hero.motion.rot.f[2], ang)) ||
                            probe_hero_ledge_edge(v0, &ledge_yaw) == 0) {
                            if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                                HeroEnterMoveState(HERO_STATE_CLANK_LEDGE_HANG, 1);
                                break;
                            }
                        }
                    }
                        if (0.5f < g_hero.stick_magnitude && pad_pressed_within(PAD_CROSS, scale_ticks(9), 0) &&
                            DEG(135) < FastDiffRots(g_hero.motion.move_yaw, g_hero.motion.rot.f[2])) {
                            HeroEnterMoveState(HERO_STATE_CLANK_FALL, 1);
                            g_hero.ledge_probe_cooldown = scale_ticks(40);
                            break;
                        }
                        if (pad_pressed_within(PAD_CROSS, scale_ticks(9), 0)) {
                            HeroEnterMoveState(HERO_STATE_CLANK_LEDGE_JUMP, 1);
                        }
                        break;
#endif
#if HERO_HAS_GIANT_CLANK
                    /* Giant Clank: the same again, with his own attacks. */
                    case HERO_STATE_GIANT_CLANK_IDLE:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            if (g_hero.moby->next_seq != GIANT_CLANK_ANIM_IDLE) {
                                set_hero_animation(GIANT_CLANK_ANIM_IDLE, 0, scale_ticks(12));
                            } else if (scale_ticks(50) < g_hero.state_timer) {
                                float r = random_float_between(0.0f, 1.0f);
                                if (r < 0.1f) {
                                    set_hero_animation(GIANT_CLANK_ANIM_IDLE_FIDGET_1, 0, scale_ticks(8));
                                } else if (r < 0.5f) {
                                    set_hero_animation(GIANT_CLANK_ANIM_IDLE_FIDGET_2, 0, scale_ticks(8));
                                }
                            }
                        }
                        if (g_controller_state.held & (PAD_L2 | PAD_L1)) {
                            HeroEnterMoveState(HERO_STATE_LOOK, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_CROSS, scale_ticks(8), 0)) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_JUMP, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_SQUARE, scale_ticks(15), 0)) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_PUNCH, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_TRIANGLE, scale_ticks(8), 0) &&
                            g_hero.vehicle_triangle_cooldown == 0) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_TRIANGLE_ATTACK, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_CIRCLE, scale_ticks(8), 0)) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_CIRCLE_ATTACK, 1);
                            break;
                        }
                        if (g_hero.air_frames.s != 0 && g_hero.ground_distance > 2.0f) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_FALL, 1);
                            break;
                        }
                        stick_target_v(0, 1.0f);
                        if (0.22f < g_hero.stick_magnitude && g_hero.target_speed > 0.0f) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_RUN, 1);
                        }
                        break;
                    case HERO_STATE_GIANT_CLANK_JUMP:
                        if (g_hero.past_jump_apex != 0) {
                            qcopy(v0, g_hero.motion.pos.f);
                            v0[2] -= 1.0f;
                            MobySphereHitDirectional((int)g_hero.moby, 3.5f, v0, HIT_FROM_MOBY | HIT_BREAKS_METAL,
                                                     40.0f, 1.0f, HIT_KIND_WRENCH, 1, 0);
                        }
                        if (!(g_hero.state_timer > g_hero.takeoff_frame)) {
                            break;
                        }
                        if (g_hero.state_timer == g_hero.takeoff_frame + scale_ticks(1)) {
                            int apex_frames;

                            predict_hero_trajectory_z(g_hero.motion.pos.f, g_hero.motion.velocity.f, &apex_frames,
                                                      g_hero.jump_gravity);
                            adjust_hero_animation_speed_for_target_frame(g_hero.apex_anim_frame, apex_frames,
                                                                         g_hero.jump_anim_retime_scale, -1.0f);
                            break;
                        }
                        if (g_hero.frames_since_landing != 0) {
                            g_hero.frames_since_landing = g_hero.frames_since_landing + 1;
                        } else if (g_hero.air_frames.s == 0 && g_hero.past_jump_apex != 0) {
                            int frame;

                            g_hero.frames_since_landing = scale_ticks(1);
                            gCameraLvl.shake[0].amplitude = 0.15f;
                            gCameraLvl.shake[0].frames = scale_ticks(30);
                            frame = truncate_float_to_s32(g_hero.jump_land_anim_frame) + 3;
                            if (g_hero.anim_frame < g_hero.target_anim_frame) {
                                set_hero_animation(moby->next_seq, frame, scale_ticks(6));
                            }
                        }
                        if (g_hero.frames_since_landing != 0) {
                            g_hero.anim_speed = 1.0f;
                        } else if (g_hero.past_jump_apex != 0) {
                            if (moby->next_frame < truncate_float_to_s32(g_hero.target_anim_frame)) {
                                int frames = truncate_float_to_s32(
                                    predict_hero_trajectory_intercept_time(60.0f, g_hero.jump_gravity, -1.0f));
                                int frame;

                                g_hero.frames_to_land = frames;
                                adjust_hero_animation_speed_for_target_frame(g_hero.target_anim_frame, frames,
                                                                             g_hero.jump_anim_retime_scale, -1.0f);
                                frame = truncate_float_to_s32(g_hero.jump_land_anim_frame) + 1;
                                if (g_hero.anim_speed > 1.8f) {
                                    set_hero_animation(moby->next_seq, frame, g_hero.frames_to_land + 2);
                                }
                                if (g_hero.anim_speed < 0.2f) {
                                    g_hero.anim_speed = 0.2f;
                                }
                                if (g_hero.anim_speed > 2.7f) {
                                    g_hero.anim_speed = 2.7f;
                                }
                            }
                            if (truncate_float_to_s32(g_hero.anim_frame) ==
                                truncate_float_to_s32(g_hero.target_anim_frame)) {
                                g_hero.anim_speed = 0.0f;
                            }
                        }
                        if (g_hero.frames_since_landing == 1) {
                            qcopy(v0, g_hero.motion.pos.f);
                            v0[2] = g_hero.ground_z.f + 0.2f;
                            spawn_giant_clank_hit_sphere((int)g_hero.moby, v0, scale_ticks(25), 2.0f,
                                                         g_frame_time * 15.0f, 40.0f);
                        }
                        if (g_hero.frames_since_landing != 0 && g_hero.move_lock_timer == 0) {
                            if (pad_pressed_within(PAD_CROSS, scale_ticks(4), 0)) {
                                if (g_hero.air_frames.s < scale_ticks(4)) {
                                    stick_target_v(0, 1.0f);
                                    HeroEnterMoveState(HERO_STATE_GIANT_CLANK_JUMP, 1);
                                    break;
                                }
                            }
                        }
                        if (scale_ticks(1) < g_hero.frames_since_landing) {
                            g_hero.camera_id = HERO_CAMERA_FOLLOW;
                            stick_target_v(0, 1.0f);
                            if (g_hero.target_speed > hero_speed_steps[0].next_speed && g_hero.stick_magnitude > 0.5f &&
                                g_hero.move_lock_timer == 0 &&
                                FastDiffRots(g_hero.motion.move_yaw, g_hero.motion.rot.f[2]) < DEG(90)) {
                                HeroEnterMoveState(HERO_STATE_GIANT_CLANK_RUN, 1);
                                break;
                            }
                            if (g_hero.frames_since_landing > scale_ticks(12)) {
                                HeroEnterMoveState(HERO_STATE_GIANT_CLANK_IDLE, 1);
                            }
                        }
                        break;
                    case HERO_STATE_GIANT_CLANK_FALL:
                        if (g_hero.past_jump_apex != 0) {
                            qcopy(v0, g_hero.motion.pos.f);
                            v0[2] -= 1.0f;
                            MobySphereHitDirectional((int)g_hero.moby, 3.5f, v0, HIT_FROM_MOBY | HIT_BREAKS_METAL,
                                                     1.0f, 1.0f, HIT_KIND_WRENCH, 1, 0);
                        }
                        if (g_hero.air_frames.s != 0) {
                            break;
                        }
                        if (g_frame_time * -9.0f > g_hero.motion.displacement.f[2]) {
                            g_hero.motion.displacement.f[2] = g_frame_time * -9.0f;
                        }
                        if (g_frame_time * -9.0f > g_hero.motion.velocity.f[2]) {
                            g_hero.motion.velocity.f[2] = g_frame_time * -9.0f;
                        }
                        if (g_hero.vehicle_hp <= 0) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_DYING, 1);
                            break;
                        }
                        if (g_hero.stick_magnitude > 0.5f && g_hero.move_lock_timer == 0) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_RUN, 1);
                            break;
                        }
                        HeroEnterMoveState(HERO_STATE_GIANT_CLANK_IDLE, 1);
                        break;
                    case HERO_STATE_GIANT_CLANK_PUNCH: {
                        float lim = 21.0f;
                        if (g_hero.moby->next_seq == 11) {
                            lim = 25.5f;
                        }
                        if (g_hero.anim_changing == 0 && lim < g_hero.anim_frame) {
                            if (scale_ticks(20) < g_hero.state_timer) {
                                if (pad_pressed_within(PAD_SQUARE, scale_ticks(17), 0)) {
                                    HeroEnterMoveState(HERO_STATE_GIANT_CLANK_PUNCH, 1);
                                }
                            }
                        }
                    }
                        if ((28.5f < g_hero.anim_frame && g_hero.anim_changing == 0) ||
                            (g_hero.anim_flags & MOBY_ANIM_LOOPED)) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_IDLE, 0);
                        }
                        break;
                    case HERO_STATE_GIANT_CLANK_TRIANGLE_ATTACK:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            g_hero.vehicle_triangle_cooldown = scale_ticks(301);
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_GIANT_CLANK_CIRCLE_ATTACK:
                        if (g_controller_state.held & PAD_CIRCLE) {
                            break;
                        }
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_GIANT_CLANK_RUN:
                        g_hero.anim_speed = g_hero.motion.full_speed * 8.0f;
                        if (g_hero.anim_speed < 0.75f) {
                            g_hero.anim_speed = 0.75f;
                        }
                        if (pad_pressed_within(PAD_CROSS, scale_ticks(8), 0)) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_JUMP, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_SQUARE, scale_ticks(8), 0)) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_PUNCH, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_TRIANGLE, scale_ticks(8), 0) &&
                            g_hero.vehicle_triangle_cooldown == 0) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_TRIANGLE_ATTACK, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_CIRCLE, scale_ticks(8), 0)) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_CIRCLE_ATTACK, 1);
                            break;
                        }
                        if (!(g_hero.air_frames.s < scale_ticks(5)) && g_hero.ground_distance > 1.5f) {
                            if (g_hero.ground_distance > 1.5f || g_hero.ground_slope.f > DEG(50)) {
                                HeroEnterMoveState(HERO_STATE_GIANT_CLANK_FALL, 1);
                                break;
                            }
                        }
                        if (g_hero.air_frames.s == 0 && g_hero.stick_magnitude < 0.17f) {
                            if (scale_ticks(20) < g_hero.state_timer) {
                                HeroEnterMoveState(HERO_STATE_GIANT_CLANK_IDLE, 1);
                            }
                        }
                        break;
                    case HERO_STATE_GIANT_CLANK_HURT:
                        if (!(g_hero.state_timer < scale_ticks(32)) && g_hero.air_frames.s != 0 &&
                            g_hero.ground_distance > 1.5f) {
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_FALL, 1);
                            break;
                        }
                        if (g_hero.state_timer > scale_ticks(40) || (g_hero.anim_flags & MOBY_ANIM_LOOPED)) {
                            if (g_hero.vehicle_hp <= 0) {
                                HeroEnterMoveState(HERO_STATE_GIANT_CLANK_DYING, 1);
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_GIANT_CLANK_IDLE, 0);
                        }
                        break;
#endif
                    /* Ratchet dressed as a robot. Square takes the Hologuise off. */
                    case HERO_STATE_HOLOGUISE_IDLE:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            if (g_hero.moby->next_seq != HOLOGUISE_ANIM_IDLE) {
                                set_hero_animation(HOLOGUISE_ANIM_IDLE, 0, scale_ticks(12));
                            } else if (random_float_between(0.0f, 1.0f) < 0.5f) {
                                set_hero_animation(HOLOGUISE_ANIM_IDLE_FIDGET, 0, scale_ticks(8));
                            }
                        }
#if HERO_HAS_V200_FIXES
                        if (g_hero.on_slip_ground != 0) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_SLIP, 1);
                            break;
                        }
#endif
                        if (g_controller_state.held & (PAD_L2 | PAD_L1)) {
                            HeroEnterMoveState(HERO_STATE_LOOK, 1);
                            break;
                        }
                        if (g_hero.air_frames.s != 0) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_FALL, 1);
                            break;
                        }
                        if (g_controller_state.pressed & PAD_CIRCLE) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_GESTURE, 1);
                            break;
                        }
                        if (pad_pressed_within(PAD_SQUARE, scale_ticks(7), 0)) {
                            if (g_hero.vehicle_toggle_timer == 0) {
                                play_hero_sound(25, 0);
                                g_hero.vehicle_toggle_timer = 18;
                                g_hero.scale_sequence_step = 1;
                            }
                            hero_switch_item(0);
                            break;
                        }
                        stick_target_v(0, 1.0f);
                        if (g_hero.stick_magnitude > 0.22f && g_hero.target_speed > 0.0f) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_RUN, 1);
                        }
                        break;
                    case HERO_STATE_HOLOGUISE_SLIP:
                        if (scale_ticks(300) < g_hero.state_timer) {
                            count_hero_death();
                        }
                        if (g_hero.on_slip_ground != 0) {
                            break;
                        }
                        if (g_hero.air_frames.s != 0) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_FALL, 1);
                            break;
                        }
                        HeroEnterMoveState(HERO_STATE_HOLOGUISE_IDLE, 1);
                        break;
                    case HERO_STATE_HOLOGUISE_GESTURE:
#if HERO_HAS_V200_FIXES
                        if (g_hero.on_slip_ground != 0 && g_hero.ground_distance < 0.3f) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_SLIP, 1);
                            break;
                        }
#endif
                        if (g_hero.state_timer > scale_ticks(45) && !(g_controller_state.held & PAD_CIRCLE)) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_IDLE, 0);
                            set_hero_animation(HOLOGUISE_ANIM_IDLE, 0, scale_ticks(20));
                        }
                        break;
                    case HERO_STATE_HOLOGUISE_FALL:
                        if (g_hero.air_frames.s != 0) {
                            break;
                        }
                        if (g_frame_time * -9.0f > g_hero.motion.displacement.f[2]) {
                            g_hero.motion.displacement.f[2] = g_frame_time * -9.0f;
                        }
                        if (g_frame_time * -9.0f > g_hero.motion.velocity.f[2]) {
                            g_hero.motion.velocity.f[2] = g_frame_time * -9.0f;
                        }
                        if (g_hero.health.hp <= 0) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_DYING, 1);
                            break;
                        }
                        if (g_hero.stick_magnitude > 0.5f && scale_ticks(40) > g_hero.state_timer &&
                            g_hero.move_lock_timer == 0) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_RUN, 1);
                            break;
                        }
                        HeroEnterMoveState(HERO_STATE_HOLOGUISE_IDLE, 0);
                        set_hero_animation(HOLOGUISE_ANIM_LAND, 0, -1.0f);
                        g_hero.anim_speed = 0.35f;
                        g_hero.move_lock_timer = scale_ticks(20);
                        break;
                    case HERO_STATE_HOLOGUISE_RUN:
                        g_hero.anim_speed = g_hero.motion.full_speed * 54.0f;
#if HERO_HAS_V200_FIXES
                        if (g_hero.on_slip_ground != 0 && g_hero.ground_distance < 0.2f) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_SLIP, 1);
                            break;
                        }
#endif
                        if (!(g_hero.air_frames.s < scale_ticks(5))) {
                            if (g_hero.ground_distance > 0.8f || g_hero.ground_slope.f > DEG(50)) {
                                HeroEnterMoveState(HERO_STATE_HOLOGUISE_FALL, 1);
                                break;
                            }
                        }
                        if (pad_pressed_within(PAD_SQUARE, scale_ticks(7), 0)) {
                            if (g_hero.vehicle_toggle_timer == 0) {
                                play_hero_sound(25, 0);
                                g_hero.vehicle_toggle_timer = 18;
                                g_hero.scale_sequence_step = 1;
                            }
                            hero_switch_item(0);
                            break;
                        }
                        if (g_controller_state.pressed & PAD_CIRCLE) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_GESTURE, 1);
                            break;
                        }
                        if (g_hero.air_frames.s == 0 && g_hero.stick_magnitude < 0.17f) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_HOLOGUISE_HURT:
                        if (!(g_hero.state_timer < scale_ticks(32)) && g_hero.air_frames.s != 0 &&
                            g_hero.ground_distance > 1.0f) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_FALL, 1);
                            break;
                        }
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_IDLE, 1);
                            break;
                        }
                        if (scale_ticks(45) < g_hero.state_timer) {
                            if (g_hero.health.hp <= 0) {
                                HeroEnterMoveState(HERO_STATE_HOLOGUISE_DYING, 1);
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_IDLE, 0);
                        }
                        break;
                    /* First person with a weapon, until L1 and L2 are let go. */
                    case HERO_STATE_LOOK_WITH_WEAPON:
                        if (g_hero.vehicle_mode == 0) {
                            if (g_hero.item_anim_held == 0 || g_hero.hide_hero != 0) {
                                if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                                    if (g_hero.moby->next_seq != HERO_ANIM_CROUCH) {
                                        set_hero_animation(HERO_ANIM_CROUCH, 0, scale_ticks(8));
                                    }
                                } else {
                                    int anim = hero_idle_sequence(1);
                                    if (g_hero.moby->next_seq != anim) {
                                        set_hero_animation(anim, 0, scale_ticks(8));
                                    }
                                }
                            }
                        }
                        if (g_controller_state.held & (PAD_L2 | PAD_L1)) {
                            break;
                        }
                        if (g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) {
                            int anim;

                            HeroEnterMoveState(HERO_STATE_IDLE, 0);
                            anim = hero_idle_sequence(1);
                            if (g_hero.moby->next_seq != anim) {
                                set_hero_animation(anim, 0, scale_ticks(8));
                            }
                        }
                        level_render_setup_packet_default = 0;
                        break;
                    /* Attacking with an item in the hand. */
                    case HERO_STATE_WALLOPER_ATTACK:
                        if (g_hero.items[0].moby != 0 && g_hero.anim_changing == 0 && g_hero.anim_frame > 20.0f) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 0);
                        }
                        break;
                    /* Throwing with a glove. */
                    case HERO_STATE_GLOVE_THROW:
                        if (19.0f < g_hero.anim_frame && pad_pressed_within(PAD_CROSS, scale_ticks(11), 0)) {
                            if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                                hero_handle_jump_press();
                                break;
                            }
                            HeroEnterMoveState(HERO_STATE_JUMP, 1);
                            break;
                        }
                        if (21.0f <= g_hero.anim_frame) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 0);
                        }
                        break;
                }
            }
        }
    }
    /* Clean up after the state that ended. */
    if (prev_mode != g_hero.state.control_mode) {
        release_and_clear_hero_voice_slots();
    }
    if ((g_hero.state.prev == HERO_STATE_FIDGET && g_hero.state.current != HERO_STATE_FIDGET_END) ||
        (g_hero.state.prev == HERO_STATE_FIDGET_END && g_hero.fidget_moby != 0)) {
        remove_hero_cached_moby_and_clear_slot_three_moby_flags();
    }
    if (prev_step != g_hero.state.step) {
        g_hero.step_frames = 0;
    }
    if (prev_anim != moby->next_seq) {
        g_hero.anim_seq_frames = 0;
    }
