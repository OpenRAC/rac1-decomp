/* The JP version. The shared one, in src/overlays/shared/hero_item_input_and_hud.c, says what it does. */
void hero_update_transitions(void) {
    Moby *moby;
    int prevSub;
    int prevState;
    int prevAnim;
    float v0[4] __attribute__((aligned(16)));
    float v1[4] __attribute__((aligned(16)));

    moby = g_hero.moby;
    prevSub = g_hero.state.control_mode;
    prevState = g_hero.state.step;
    prevAnim = moby->prev_seq;
    if (hero_check_damage(1) == 0) {
        if (g_hero.health.hp <= 0 && g_hero.state.control_mode != HERO_MODE_DYING &&
            (g_hero.state.current == HERO_STATE_IDLE || g_hero.state.current == HERO_STATE_RUN)) {
            HeroEnterMoveState(HERO_STATE_DYING, 1);
        } else if (process_hero_equipped_item_input() == 0 && try_enter_hero_water_state() == 0 &&
                   try_transition_hero_water_state() == 0 && try_start_hero_weapon_fire_state() == 0) {
            if ((g_controller_state.pressed & PAD_TRIANGLE) || (g_controller_state.pressed_unmasked & PAD_TRIANGLE)) {
                if (g_hero.items[0].switch_lock != 2 && timed_hud_visible == 0 &&
                    (g_hero.item_use_locked == 0 || g_hero.vehicle_mode == HERO_AS_CLANK ||
                     g_hero.item_select_unlock_timer != 0) &&
                    (g_hero.item_select_blocked == 0 || g_hero.vehicle_mode == HERO_AS_CLANK ||
                     g_hero.item_select_unlock_timer != 0)) {
                    switch (g_hero.vehicle_mode) {
                        case 0:
                        case 3: {
                            int id;

                            if (g_hero.quick_swap_tap_window != 0) {
                                g_hero.item_selector_timer = scale_ticks(27);
                            } else {
                                g_hero.item_selector_timer = scale_ticks(15);
                            }
                            queue_animation_update(3, 0, (int)initialize_eight_slot_hud_selector,
                                                   (int)update_hud_item_selector_selection_and_visibility,
                                                   (int)draw_hud_item_selector_panel, 0, 0);
                            id = show_health_hud();
                            hud_keep_visible(id, scale_ticks(180));
                            id = queue_animation_update(2, 30030, (int)initialize_bolt_counter_hud,
                                                        (int)update_bolt_counter_hud_animation_and_visibility,
                                                        (int)draw_bolt_counter_hud_panel, (int)&gBolts, 9999999);
                            hud_keep_visible(id, scale_ticks(180));
                        } break;
                        case 1:
                            queue_animation_update(3, 0, (int)initialize_four_slot_hud_selector,
                                                   (int)update_hud_radial_selector_selection_and_visibility,
                                                   (int)draw_hud_radial_selector_panel, 0, 0);
                            break;
                    }
                }
            }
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
                        next = last_weapon_id;
                    }
                    if (next != 0 && g_hero.items[0].item_id != quick_swap_item) {
                        COUNT_USE(usage_stats[USAGE_QUICK_SWAP])
                        g_hero.pending_item[0] = next;
                        g_hero.quick_swap_tap_timer = 0;
                        g_hero.quick_swap_tap_window = 0;
                    }
                }
            }
            if (veldin1_hero_fall_state_height > g_hero.motion.pos.f[2] && g_hero.ground_distance > 2.0f &&
                g_hero.vehicle_mode != HERO_AS_GIANT_CLANK && g_hero.state.current != HERO_STATE_FATAL_FALL) {
                HeroEnterMoveState(HERO_STATE_FATAL_FALL, 1);
            } else {
                switch (g_hero.state.current) {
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
                            int flag;
                            Moby *m;
                            int r;

                            flag = 1;
                            if (hero_slot_item_id(0) == ITEM_METAL_DETECTOR) {
                                if (g_hero.moby->prev_seq != hero_idle_sequence(0)) {
                                    set_hero_animation(hero_idle_sequence(0), 0, -2.0f);
                                }
                                flag = 0;
                            }
                            if (g_hero.on_ice_ground != 0) {
                                flag = 0;
                            }
                            if (g_hero.items[3].state == 2) {
                                m = g_hero.items[3].moby;
                                if (m != 0 && (m->anim_flags & MOBY_ANIM_LOOPED) && m->prev_seq != 1) {
                                    MobyBlendAnimation(m, 1, 0, scale_ticks(7));
                                }
                                m = g_hero.items[3].moby2;
                                if (m != 0 && (m->anim_flags & MOBY_ANIM_LOOPED) && m->prev_seq != 1) {
                                    MobyBlendAnimation(m, 1, 0, scale_ticks(7));
                                }
                            }
                            if (DEG(35) < hero_joint_eases[HERO_JOINT_HEAD].rot.f[2] ||
                                hero_joint_eases[HERO_JOINT_HEAD].rot.f[1] > DEG(25)) {
                                m = g_hero.items[3].moby;
                                if (m != 0 && m->prev_seq != 1) {
                                    MobyBlendAnimation(m, 1, 0, scale_ticks(12));
                                }
                                m = g_hero.items[3].moby2;
                                if (m != 0 && m->prev_seq != 1) {
                                    MobyBlendAnimation(m, 1, 0, scale_ticks(12));
                                }
                            }
                            r = return_hero_animation_id_unchanged(moby->prev_seq);
                            if (r == hero_idle_sequence(0) && flag) {
                                int fidget;

                                if (pick_idle_fidget(&fidget)) {
                                    HeroIdleFidget *rec;

                                    g_hero.fidget_index = fidget;
                                    rec = &idle_fidgets[fidget];
                                    g_hero.fidget_cooldown = scale_ticks(120);
                                    rec->wait_timer = multiply_global_factor(rec->wait) * 60.0f;
                                    if (rec->is_state != 0) {
                                        HeroEnterMoveState(HERO_STATE_FIDGET, 1);
                                    } else {
                                        set_hero_animation(rec->anim, 0, scale_ticks(12));
                                    }
                                }
                            } else if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                                int keep = 0;
                                if (g_hero.item_anim_active != 0 && g_hero.item_anim_held != 0) {
                                    if (g_hero.moby->prev_seq == g_hero.item_hold_anim ||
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
                            if (g_hero.items[3].moby2 != 0 && g_hero.items[3].moby2->prev_seq == 1) {
                                if (fast_dec_timer(&g_hero.slot3_anim_timer)) {
                                    if (DEG(32) > hero_joint_eases[HERO_JOINT_HEAD].rot.f[2] &&
                                        hero_joint_eases[HERO_JOINT_HEAD].rot.f[1] < DEG(20) &&
                                        g_hero.items[3].state == 2) {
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
                                if (g_hero.moby->prev_seq != anim) {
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
                                g_hero.state.prev == HERO_STATE_LOOK_RELEASE_WAIT) {
                                if (scale_ticks(5) > g_hero.state_timer) {
                                    ok = 0;
                                }
                            }
                            if (ok) {
                                if (g_hero.magnet_mode != 1) {
                                    int t = scale_ticks(7);
                                    if (g_hero.jump_buffer_lockout != 0) {
                                        t = 1;
                                    }
                                    if (try_start_hero_jump(t, 0)) {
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
                            if (g_hero.moby->prev_seq != HERO_ANIM_CROUCH_SWING || !(g_hero.anim_frame < 108.0f)) {
                                HeroEnterMoveState(HERO_STATE_CROUCH, 1);
                                break;
                            }
                        }
                        if (g_hero.grind_rail != 0) {
                            HeroEnterMoveState(HERO_STATE_GRIND, 1);
                            break;
                        }
                        if (g_hero.on_ice_ground != 0 && g_hero.ground_slope.f > DEG(5)) {
                            HeroEnterMoveState(HERO_STATE_ICE_RUN, 1);
                            break;
                        }
                        {
                            int ok = 1;
                            if (g_hero.state.prev == HERO_STATE_LOOK ||
                                g_hero.state.prev == HERO_STATE_LOOK_RELEASE_WAIT) {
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
                                    emit_hero_animation_voice_and_ground_particle(slot, 0, 0);
                                    emit_hero_animation_voice_and_ground_particle(slot, 1, 0);
                                }
                                HeroEnterMoveState(HERO_STATE_RUN, 1);
                            }
                        }
                        break;
                    case HERO_STATE_FIDGET:
                        if (g_controller_state.held & (PAD_L2 | PAD_L1)) {
                            HeroEnterMoveState(HERO_STATE_LOOK, 1);
                            break;
                        }
                        if (g_hero.air_frames.s != 0) {
                            HeroEnterMoveState(HERO_STATE_FIDGET_ALT, 1);
                            break;
                        }
                        if (g_controller_state.held & PAD_CROSS) {
                            HeroEnterMoveState(HERO_STATE_FIDGET_ALT, 1);
                            break;
                        }
                        if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                            HeroEnterMoveState(HERO_STATE_FIDGET_ALT, 1);
                            break;
                        }
                        update_hero_target_speed_from_stick();
                        if (g_hero.target_speed > 0.0f) {
                            HeroEnterMoveState(HERO_STATE_FIDGET_ALT, 1);
                            break;
                        }
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            remove_hero_cached_moby_and_clear_slot_three_moby_flags();
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_FIDGET_ALT:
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
                    case HERO_STATE_DYING:
                    case HERO_STATE_CLANK_DYING:
                    case HERO_STATE_HOLOGUISE_DYING:
                    case HERO_STATE_GIANT_CLANK_DYING:
                    case HERO_STATE_DROWN:
                    case HERO_STATE_DYING_SPEED_LIMITED:
                    case HERO_STATE_DYING_ZERO_HEALTH:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            hero_respawn();
                            return;
                        }
                        break;
                    case HERO_STATE_SINK:
                        if (g_hero.state_timer > scale_ticks(220)) {
                            hero_respawn();
                            return;
                        }
                        break;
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
                                g_hero.anim_frame < 19.0f && g_hero.state.step != 1 && g_hero.stick_magnitude < 0.1f &&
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
                            !(g_controller_state.held & (PAD_CROSS | PAD_SQUARE)) && g_hero.state.step != 1 &&
                            g_hero.stick_magnitude < 0.7f && !(g_controller_state.held & (PAD_R2 | PAD_R1))) {
                            HeroEnterMoveState(HERO_STATE_SWIM_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_SWIM_IDLE:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            if (g_hero.moby->prev_seq != HERO_ANIM_SWIM_IDLE) {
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
                                HeroEnterMoveState(HERO_STATE_DYING_ZERO_HEALTH, 1);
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
                    case HERO_STATE_LOOK:
                        if (g_hero.vehicle_mode == 0) {
                            if (g_hero.item_anim_held == 0 || g_hero.hide_hero != 0) {
                                if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                                    if (g_hero.moby->prev_seq != HERO_ANIM_CROUCH) {
                                        set_hero_animation(HERO_ANIM_CROUCH, 0, scale_ticks(8));
                                    }
                                } else {
                                    int a = hero_idle_sequence(1);
                                    if (g_hero.moby->prev_seq != a) {
                                        set_hero_animation(a, 0, scale_ticks(8));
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
                            int a = hero_idle_sequence(1);
                            if (g_hero.moby->prev_seq != a) {
                                set_hero_animation(a, 0, scale_ticks(8));
                            }
                        }
                        break;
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
                        if (g_hero.moby->prev_seq == HERO_ANIM_ITEM_RELEASE) {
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
                    case HERO_STATE_WRENCH_COMBO:
                    case HERO_STATE_WRENCH_SLAM:
                    case HERO_STATE_CROUCH_SWING:
                        if (g_hero.state.current == HERO_STATE_WRENCH_SLAM) {
                            int r = truncate_float_to_s32(
                                predict_hero_trajectory_intercept_time(60.0f, g_frame_time_sq * 130.0f, -1.0f));
                            int n = 26;
                            if (g_hero.slam_descending == 0.0f) {
                                g_hero.anim_speed = 0.33f;
                            } else if (g_hero.slam_descending != 0.0f && g_hero.air_frames.s != 0 && r != 0 &&
                                       (float)n - g_hero.anim_frame > 1.0f) {
                                adjust_hero_animation_speed_for_target_frame(n, r, 0.5f, -1.0f);
                                if (g_hero.ground_distance < 0.7f && g_hero.anim_speed < 0.75f) {
                                    g_hero.anim_speed = 0.75f;
                                }
                            } else if (g_hero.air_frames.s == 0 && g_hero.anim_frame < (float)n) {
                                g_hero.anim_speed = 2.0f;
                            } else {
                                g_hero.anim_speed = 1.0f;
                            }
                        }
                        {
                            HeroAttack *rec = &attack_records[g_hero.attack_record];
                            int t = (truncate_float_to_s32(g_hero.anim_frame) - rec->buffer_frame) * 2;
                            if ((float)rec->jump_frame < g_hero.anim_frame && g_hero.anim_changing == 0 &&
                                !(g_hero.state.current == HERO_STATE_CROUCH_SWING && g_hero.magnet_mode != 0)) {
                                if (pad_pressed_within(PAD_CROSS, t, 0)) {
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
                        if (g_hero.state.current == HERO_STATE_CROUCH_SWING) {
                            if (g_hero.items[0].item_id != ITEM_WRENCH) {
                                HeroEnterMoveState(HERO_STATE_IDLE, 1);
                                break;
                            }
                            if (scale_ticks(100) < g_hero.state_timer && g_hero.queued_anim_frame < 26) {
                                hero_set_attack_ticks(2);
                                g_hero.queued_anim_frame = 26;
                            }
                        }
                        break;
                    case HERO_STATE_ATTACK_BOUNCE:
                    case HERO_STATE_WALL_BONK:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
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
                            if (check_hero_forward_collision_height() == 0) {
                                HeroEnterMoveState(HERO_STATE_FALL, 1);
                                break;
                            }
                        }
                        {
                            int t = scale_ticks(9);
                            if (g_hero.jump_buffer_lockout != 0) {
                                t = 1;
                            }
                            if (pad_pressed_within(PAD_CROSS, t, 0)) {
                                if (!(g_hero.air_frames.s > scale_ticks(4)) || g_hero.still_frames != 0) {
                                    stick_target_v(0, 1.0f);
                                    if (try_start_hero_jump(t, 1)) {
                                        break;
                                    }
                                    if (g_hero.state.step <= 0) {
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
                        if (g_hero.on_ice_ground != 0 && g_hero.state.current == HERO_STATE_ICE_RUN) {
                            float len = vector_length_xy(g_hero.motion.displacement.f);
                            if (g_hero.stick_magnitude < 0.17f &&
                                (g_hero.moby->prev_seq == HERO_ANIM_ICE_RUN ||
                                 (g_hero.moby->prev_seq == hero_idle_sequence(0) && g_hero.ground_slope.f > DEG(5))) &&
                                scale_ticks(8) < g_hero.stick_idle_frames && g_hero.anim_changing == 0) {
                                set_hero_animation(HERO_ANIM_ICE_STOP, 0, scale_ticks(14));
                            } else if (0.3f < g_hero.stick_magnitude && g_hero.moby->prev_seq != HERO_ANIM_ICE_RUN &&
                                       g_hero.anim_changing == 0) {
                                set_hero_animation(HERO_ANIM_ICE_RUN, 0, scale_ticks(14));
                            } else if (g_hero.moby->prev_seq == HERO_ANIM_ICE_STOP && g_hero.anim_changing == 0 &&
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
                        if (g_hero.state.current == HERO_STATE_RUN) {
                            if (g_hero.wading != 0) {
                                HeroEnterMoveState(HERO_STATE_WADE, 1);
                            }
                        } else if (g_hero.state.current == HERO_STATE_WADE) {
                            if (g_hero.wading == 0) {
                                HeroEnterMoveState(HERO_STATE_RUN, 1);
                            }
                        }
                        if (g_hero.state.current == HERO_STATE_RUN && g_hero.magnet_mode != 0) {
                            HeroEnterMoveState(HERO_STATE_MAGNET_RUN, 1);
                        }
                        if (g_hero.grind_rail != 0) {
                            HeroEnterMoveState(HERO_STATE_GRIND, 1);
                            break;
                        }
                        if (g_hero.state_timer > scale_ticks(15) || (g_hero.state.prev_control_mode != HERO_MODE_IDLE &&
                                                                     g_hero.state.prev_control_mode != HERO_MODE_RUN)) {
                            if ((g_controller_state.pressed & PAD_STICK_FLICK) && g_hero.item_anim_held == 0) {
                                g_hero.run_quick_turn = 1;
                            }
                        }
                        if (g_hero.state.current == HERO_STATE_RUN) {
                            if (g_hero.stick_magnitude < 0.17f) {
                                if (g_frame_time * 2.7f < g_hero.motion.speed_xy && g_hero.item_anim_held == 0) {
                                    if (g_hero.motion.speed_xy < g_frame_time * 4.4f ||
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
                        } else if (g_hero.state.current == HERO_STATE_ICE_RUN) {
                            if (g_controller_state.no_direction != 0) {
                                if (vector_length_xy(g_hero.motion.velocity.f) < g_frame_time * 0.05f &&
                                    g_hero.ground_slope.f < DEG(5)) {
                                    if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                        set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(17));
                                    }
                                }
                            }
                            if (moby->prev_seq == HERO_ANIM_ICE_RUN) {
                                g_hero.anim_speed = (1.0f - g_hero.slide_control) * 2.0f;
                                if (g_hero.anim_speed > 1.7f) {
                                    g_hero.anim_speed = 1.7f;
                                }
                                if (g_hero.anim_speed < 0.75f) {
                                    g_hero.anim_speed = 0.75f;
                                }
                            } else if (moby->prev_seq == HERO_ANIM_ICE_STOP) {
                                g_hero.anim_speed = g_hero.motion.speed_xy * 10.0f;
                                if (g_hero.anim_speed > 1.1f) {
                                    g_hero.anim_speed = 1.1f;
                                }
                                if (g_hero.anim_speed < 0.3f) {
                                    g_hero.anim_speed = 0.3f;
                                }
                            }
                        } else if (g_hero.state.current == HERO_STATE_WADE) {
                            if (g_controller_state.no_direction != 0) {
                                if (vector_length_xy(g_hero.motion.velocity.f) < g_frame_time * 3.2f) {
                                    if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                        set_hero_animation(hero_idle_sequence(0), 0, scale_ticks(17));
                                    }
                                }
                            }
                            g_hero.anim_speed = g_hero.motion.speed_xy * 35.0f;
                            if (g_hero.anim_speed < 0.6f) {
                                g_hero.anim_speed = 0.6f;
                            }
                            if (g_hero.anim_speed > 1.05f) {
                                g_hero.anim_speed = 1.05f;
                            }
                        }
                        break;
                    case HERO_STATE_APPROACH_TARGET_POSE:
                        if (vec_distance_xy(g_hero.motion.pos.f, g_hero.target_pose.f) < 0.2f) {
                            if (g_frame_time * 2.7f > g_hero.motion.speed_xy) {
                                if (FastDiffRots(g_hero.motion.rot.f[2], g_hero.target_pose.f[3]) < DEG(2)) {
                                    HeroEnterMoveState(HERO_STATE_AT_TARGET_POSE, 1);
                                    break;
                                }
                            }
                            if (g_hero.vehicle_mode != 0 && g_frame_time * 2.7f <= g_hero.motion.speed_xy) {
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
                    case HERO_STATE_WAIT_FOR_JUMP_OR_RESPAWN:
                        if (g_hero.sink_jump_count < 2) {
                            if (scale_ticks(15) + g_hero.sink_jump_count * scale_ticks(25) < g_hero.state_timer) {
                                int frames_ago;

                                if (pad_pressed_within(PAD_CROSS, scale_ticks(7), &frames_ago)) {
                                    HeroEnterMoveState(HERO_STATE_JUMP_FROM_RESPAWN_WAIT, 1);
                                }
                            }
                        }
                        if (g_hero.sink_surface_z - 1.2f > g_hero.motion.pos.f[2] ||
                            g_hero.state_timer > scale_ticks(170)) {
                            hero_respawn();
                            return;
                        }
                        break;
                    case HERO_STATE_HEIGHT_OR_TIMEOUT_RESPAWN_WAIT:
                        if (g_hero.sink_surface_z - 1.2f > g_hero.motion.pos.f[2] ||
                            g_hero.state_timer > scale_ticks(150)) {
                            hero_respawn();
                            return;
                        }
                        break;
                    case HERO_STATE_DEATH_DESCENT:
                        if (g_hero.sink_surface_z - 1.2f > g_hero.motion.pos.f[2] ||
                            g_hero.state_timer > scale_ticks(100)) {
                            hero_respawn();
                            return;
                        }
                        break;
                    case HERO_STATE_CLANK_SINK_DEATH:
                        if (g_hero.sink_surface_z - 0.8f > g_hero.motion.pos.f[2] ||
                            g_hero.state_timer > scale_ticks(150)) {
                            hero_respawn();
                            return;
                        }
                        break;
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
                        if (g_hero.grounded_frames != 0 && g_hero.on_magnet_ground == 0 &&
                            absolute_float(g_hero.motion.rot.f[1]) < DEG(45) &&
                            absolute_float(g_hero.motion.rot.f[0]) < DEG(45)) {
                            HeroEnterMoveState(HERO_STATE_RUN, 1);
                            break;
                        }
                        if (g_hero.moby->prev_seq != HERO_ANIM_MAGNET_RUN) {
                            set_hero_animation(HERO_ANIM_MAGNET_RUN, 0, scale_ticks(8));
                        }
                        if (g_controller_state.no_direction != 0 && !(g_hero.state_timer < scale_ticks(30))) {
                            if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                clear_u64_value(g_hero.motion.momentum.f);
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
                    case HERO_STATE_VOICE_SLOT_CLEANUP_IDLE_EXIT:
                        if (g_hero.on_slide_ground != 0) {
                            break;
                        }
                        if (g_hero.rail_ride_timer != 0) {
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
                        if (g_hero.grind_rail != 0) {
                            HeroEnterMoveState(HERO_STATE_GRIND, 1);
                            break;
                        }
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
                                HeroEnterMoveState(HERO_STATE_CROUCH_SWING, 1);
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
                    case HERO_STATE_GRAPPLE_TARGET_ENTRY:
                        if (g_hero.items[0].item_id != ITEM_SWINGSHOT) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_APPROACH_TARGET_MOBY:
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
                            if (g_hero.state.step == 1 && g_frame_time * 4.0f > g_hero.grapple_pull_speed) {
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
                        if (g_hero.moby->prev_seq == HERO_ANIM_FALL_LOW) {
                            HeroEnterMoveState(HERO_STATE_FALL, 0);
                        } else {
                            HeroEnterMoveState(HERO_STATE_FALL, 0);
                            set_hero_animation(HERO_ANIM_FALL_LOW, 0, scale_ticks(17));
                        }
                        g_hero.camera_id = HERO_CAMERA_FOLLOW;
                        g_hero.stickless_decel = g_frame_time_sq * 42.0f;
                        g_hero.fall_state_gravity = g_frame_time_sq * 29.0f;
                        break;
                    case HERO_STATE_CONSTRAIN_TO_TARGET_RADIUS:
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
                    case HERO_STATE_GRAPPLE_SWING_ENTRY:
                        if (g_controller_state.held & g_hero.items[0].button_mask) {
                            break;
                        }
                        if (scale_ticks(10) < g_hero.state_timer) {
                            if (scale_ticks(40) > g_hero.state_timer) {
                                g_hero.swingshot_released = 1;
                            }
                            HeroEnterMoveState(HERO_STATE_ITEM_RELEASE_FALL, 1);
                            g_hero.stickless_decel = g_frame_time_sq * 7.0f;
                            g_hero.fall_state_gravity = g_frame_time_sq * 27.0f;
                        }
                        break;
                    case HERO_STATE_RISE_THEN_FALL_WITH_AIRBORNE_HIT_QUERY:
                        if (g_hero.state_timer < scale_ticks(12) &&
                            (g_hero.state.prev2 != HERO_STATE_PACK_LONG_JUMP ||
                             (g_hero.state.prev != HERO_STATE_PACK_GLIDE && g_hero.state.prev != HERO_STATE_FALL)) &&
                            g_hero.state.prev != HERO_STATE_HELI_JUMP && g_hero.state.prev != HERO_STATE_PACK_JUMP &&
                            g_hero.state.prev != HERO_STATE_PACK_LONG_JUMP &&
                            g_hero.state.prev != HERO_STATE_WATER_JUMP && g_hero.state.prev != HERO_STATE_SINK_JUMP &&
                            (g_controller_state.pressed & PAD_CROSS)) {
                            HeroEnterMoveState(HERO_STATE_PACK_LONG_JUMP, 1);
                        }
                        {
                            int r = truncate_float_to_s32(
                                predict_hero_trajectory_intercept_time(60.0f, g_hero.rise_fall_gravity, -1.0f));
                            g_hero.predicted_land_frames = r;
                            if (g_hero.past_apex != 0.0f && g_hero.frames_off_ground.s != 0 && r != 0) {
                                if (r == 2) {
                                    scale_ticks(10);
                                }
                                adjust_hero_animation_speed_for_target_frame(g_hero.rise_fall_target_frame,
                                                                             g_hero.predicted_land_frames, 0.5f, -1.0f);
                            } else {
                                g_hero.anim_speed = 1.0f;
                            }
                        }
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        break;
                    case HERO_STATE_GRIND:
                    case HERO_STATE_GRIND_JUMP:
                    case HERO_STATE_GRIND_RAIL_TRANSFER:
                    case HERO_STATE_GRIND_ATTACK:
                    case HERO_STATE_GRIND_COLLISION_RECOVERY:
                        if (g_hero.state.current == HERO_STATE_GRIND_COLLISION_RECOVERY) {
                            g_hero.grind_hit = 0;
                        } else {
                            int grab;
                            float len;

                            grab = 0;
                            if (g_current_level_index == LEVEL_KALEBO3 && g_hero.wall_hit != 0) {
                                Moby *m = (Moby *)g_hero.coll_hit_moby;
                                if (m != 0 && m->oclass == MOBY_CLASS_RAIL_OBSTACLE) {
                                    grab = 1;
                                    m->command = 1;
                                }
                            }
                            len = vector_length_xy(g_hero.motion.displacement.f);
                            if (len < vector_length_xy(g_hero.motion.velocity.f) * 0.5f || grab ||
                                g_hero.grind_hit != 0) {
                                int ok = 1;

                                if (g_current_level_index != LEVEL_KALEBO3) {
                                    qcopy(v0, g_hero.rail_point.f);
                                    v0[2] += 2.0f;
                                    v1[0] = FastCos(g_hero.rail_dir_yaw) * 5.0f;
                                    v1[1] = FastSin(g_hero.rail_dir_yaw) * 5.0f;
                                    v1[2] = 0.0f;
                                    FastVecAdd(v1, v1, v0);
                                    if (coll_line(v0, v1, 2, 0, 0)) {
                                        ok = 0;
                                    }
                                }
                                g_hero.grind_hit = 0;
                                if (g_hero.health.hp >= 2 && ok) {
                                    HeroEnterMoveState(HERO_STATE_GRIND_COLLISION_RECOVERY, 1);
                                    if (grab) {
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
                            int go = 1;

                            if (g_current_level_index == LEVEL_BATALIA) {
                                *(u128 *)v0 = 0;
                                v0[0] = 342.0f;
                                v0[1] = 111.1f;
                                v0[2] = 42.0f;
                                if (fast_vec_dist(g_hero.motion.pos.f, v0) < 7.0f) {
                                    go = 0;
                                    g_hero.move_lock_timer = scale_ticks(100);
                                }
                            }
                            if (go) {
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
                                int a = g_hero.grind_anim_variant + HERO_ANIM_GRIND;
                                if (g_hero.moby->prev_seq != a) {
                                    set_hero_animation(a, 0, scale_ticks(12));
                                }
                            } else {
                                int a = g_hero.grind_pose + HERO_ANIM_GRIND_POSE;
                                if (g_hero.moby->prev_seq != a) {
                                    set_hero_animation(a, 0, scale_ticks(12));
                                }
                            }
                            if (g_hero.rail_gap_reached != 0) {
                                if (g_hero.rail_jump_queued != 0) {
                                    float t;

                                    HeroEnterMoveState(HERO_STATE_GRIND_JUMP, 1);
                                    g_hero.rail_gap_jump = 1;
                                    t = jump_speed_4318(g_hero.motion.pos.f, g_hero.jump_target_pos.f, 0,
                                                        g_hero.motion.flat_speed, -g_hero.jump_gravity);
                                    *(u128 *)v0 = 0;
                                    *(u128 *)v1 = 0;
                                    v1[2] = t;
                                    t = calculate_triangular_corrected_scalar(v0, v1, 0, g_hero.jump_gravity);
                                    g_hero.jump_height_start = t;
                                    g_hero.jump_gravity = g_hero.rail_jump_gravity;
                                    g_hero.jump_height = t;
                                    g_hero.jump_height_max = t + 0.05f;
                                }
                            }
                            g_hero.rail_gap_ahead = 0;
                            g_hero.rail_gap_reached = 0;
                        } else if (g_hero.state.current == HERO_STATE_GRIND_ATTACK) {
                            int n;

                            if (pad_pressed_within(PAD_CROSS, scale_ticks(5), 0) &&
                                g_hero.anim_frame >= (float)attack_records[g_hero.attack_record].jump_frame) {
                                HeroEnterMoveState(HERO_STATE_GRIND_JUMP, 1);
                                break;
                            }
                            n = 14;
                            if (g_hero.attack_record == 0) {
                                n = 23;
                            }
                            if (pad_pressed_within(PAD_SQUARE, scale_ticks(7), 0)) {
                                if ((float)n < g_hero.anim_frame) {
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
                                    if (DEG(90) < FastDiffRots(g_hero.motion.move_yaw, ang)) {
                                        ang = FastAddRots(g_hero.rail_dir_yaw, -DEG(90));
                                    }
                                    lim = 4.5f;
                                    for (d = 2.0f; d <= lim; d += 0.75f) {
                                        int new_loops;
                                        int new_frac;
                                        int new_segment;
                                        int new_spline;
                                        float seg_frac;
                                        int segment;
                                        float t = g_hero.motion.speed_xy * (float)scale_ticks(0);

                                        qcopy(v0, g_hero.motion.pos.f);
                                        segment = g_hero.rail_segment;
                                        seg_frac = g_hero.rail_seg_frac;
                                        if (sample_path((int *)g_hero.rail_spline, v0, &segment, &seg_frac,
                                                        g_hero.rail_spline_loops, t)) {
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
                            } else if (g_hero.past_jump_apex != 0 && g_hero.rail_land_frames == 0) {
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
                                        g_hero.rail_land_frames = scale_ticks(1);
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
                            if (g_hero.rail_land_frames != 0) {
                                g_hero.rail_land_frames = g_hero.rail_land_frames + 1;
                                if (scale_ticks(2) < g_hero.rail_land_frames) {
                                    int a;

                                    g_hero.state.current = HERO_STATE_GRIND;
                                    a = g_hero.grind_anim_variant + HERO_ANIM_GRIND;
                                    set_hero_animation(a, 0, scale_ticks(7));
                                    break;
                                }
                            }
                            if (g_hero.rail_off_frames != 0 && g_hero.air_frames.s == 0 && g_hero.past_jump_apex != 0) {
                                if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                    set_hero_animation(HERO_ANIM_LAND, 4, scale_ticks(6));
                                }
                            }
                        } else if (g_hero.state.current == HERO_STATE_GRIND_COLLISION_RECOVERY) {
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
                    case HERO_STATE_FOLLOW_PATH:
                        if (g_hero.moby->prev_seq == HERO_ANIM_FOLLOW_PATH) {
                            if (test_hero_animation_frame_window(11.0f)) {
                                allocate_hero_voice_for_entry(13, 0);
                                emit_randomized_sparkle_pairs(g_hero.grab_rail_point.f, 4);
                            }
                            if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                                set_hero_animation(HERO_ANIM_FOLLOW_PATH_LOOP, 0, scale_ticks(30));
                            }
                        }
                        if (scale_ticks(5) < g_hero.follow_path_end_frames) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                            g_hero.rail_grab_cooldown = scale_ticks(8);
                        }
                        break;
                    case HERO_STATE_LEDGE_HANG_ENTRY:
                        if (13.5f < g_hero.anim_frame) {
                            HeroEnterMoveState(HERO_STATE_LEDGE_HANG, 0);
                        }
                        break;
                    case HERO_STATE_LEDGE_HANG: {
                        float ledge_yaw;

                        if ((g_hero.anim_flags & MOBY_ANIM_LOOPED) &&
                            g_hero.moby->prev_seq == HERO_ANIM_LEDGE_HANG_ENTRY) {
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
                    case HERO_STATE_SLIP:
                        if (scale_ticks(300) < g_hero.state_timer) {
                            hero_respawn();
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
                    case HERO_STATE_FALL:
                    case HERO_STATE_ITEM_RELEASE_FALL:
                        if (g_hero.state.step == 0) {
                            if (!(scale_ticks(18) > g_hero.state_timer) || g_hero.ground_distance > 1.75f) {
                                set_hero_animation(HERO_ANIM_FALL, 0, scale_ticks(16));
                                g_hero.state.step = 1;
                                if (g_hero.state.current == HERO_STATE_ITEM_RELEASE_FALL) {
                                    g_hero.camera_id = HERO_CAMERA_SWINGSHOT;
                                } else {
                                    g_hero.camera_id = HERO_CAMERA_FOLLOW;
                                }
                            }
                        }
                        if (g_hero.air_frames.s == 0) {
                            int first;
                            int one;

                            emit_hero_animation_voice_and_ground_particle(g_hero.ground_sound_class, 0, 1);
                            emit_hero_animation_voice_and_ground_particle(g_hero.ground_sound_class, 1, 1);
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
                            first = g_hero.ground_moby == 0;
                            one = 1;
                            if (!(scale_ticks(90) > g_hero.state_timer)) {
                                if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                    set_hero_animation(HERO_ANIM_LAND, 4, scale_ticks(6));
                                }
                                if (first) {
                                    g_hero.move_lock_timer = scale_ticks(22);
                                }
                                configure_hero_point_effect_emission(0.022f, 0.004f, 10, 4, 0, 1);
                                break;
                            }
                            if (g_hero.state.step == one) {
                                if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
                                    set_hero_animation(HERO_ANIM_LAND, 9, -1.0f);
                                }
                                gravity_set_z(g_hero.motion.momentum.f, g_hero.motion.momentum.f, 0.0f);
                                ClampVectorLength(g_hero.motion.momentum.f, g_frame_time * 7.0f);
                                g_hero.move_lock_timer = scale_ticks(7);
                                if (g_hero.state.prev == HERO_STATE_ITEM_RELEASE_FALL) {
                                    g_hero.move_lock_timer = scale_ticks(10);
                                }
                                if (first) {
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
                            int t = scale_ticks(6);
                            if (g_hero.jump_buffer_lockout != 0) {
                                t = 1;
                            }
                            if (try_start_hero_jump(t, 0)) {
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
                        if (g_hero.grind_rail != 0) {
                            HeroEnterMoveState(HERO_STATE_GRIND, 1);
                            break;
                        }
                        if (g_hero.grab_rail_found != 0) {
                            HeroEnterMoveState(HERO_STATE_FOLLOW_PATH, 1);
                        }
                        break;
                    case HERO_STATE_FATAL_FALL:
                        if ((g_current_level_index == LEVEL_KERWAN && 5.0f > g_hero.motion.pos.f[2]) ||
                            (g_current_level_index == LEVEL_BLARG && 50.0f > g_hero.motion.pos.f[2]) ||
                            (g_current_level_index == LEVEL_KALEBO3 &&
                             (77.0f > g_hero.motion.pos.f[2] || (g_hero.state_timer > 20 && g_hero.wall_hit != 0 &&
                                                                 g_hero.motion.displacement.f[2] >= 0.0f))) ||
                            g_hero.state_timer > scale_ticks(120)) {
                        respawn:
                            hero_respawn();
                            return;
                        }
                        break;
                    case HERO_STATE_THRUSTER_HOVER:
                        if (g_hero.on_slip_ground != 0 && g_hero.ground_distance < 0.5f) {
                            HeroEnterMoveState(HERO_STATE_SLIP, 1);
                            break;
                        }
                        {
                            int both = 0;

                            fast_dec_timer(&veldin1_hero_double_tap_timer);
                            if (veldin1_hero_double_tap_timer != 0) {
                                both = 1;
                                if (!((g_controller_state.held & PAD_R1) && (g_controller_state.pressed & PAD_R1))) {
                                    both = 0;
                                }
                            }
                            if (g_controller_state.pressed & PAD_R1) {
                                veldin1_hero_double_tap_timer = scale_ticks(30);
                            }
                            if (!(g_hero.state_timer > scale_ticks(20))) {
                                break;
                            }
                            if (!(g_controller_state.pressed & PAD_CROSS) && !both) {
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
                    case HERO_STATE_PACK_GLIDE:
                        if (g_hero.wall_jump_window != 0) {
                            if (scale_ticks(9) > g_hero.state_timer) {
                                int hit = 0;
                                if (g_hero.state.prev == HERO_STATE_JUMP || g_hero.state.prev == HERO_STATE_RUN_JUMP ||
                                    g_hero.state.prev == HERO_STATE_DOUBLE_JUMP ||
                                    g_hero.state.prev == HERO_STATE_WALL_JUMP) {
                                    hit = 1;
                                }
                                if (hit) {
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
                                g_hero.state.step = 1;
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
                                g_hero.state.step = 1;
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
                    case HERO_STATE_SINK_JUMP:
                    case HERO_STATE_JUMP_FROM_RESPAWN_WAIT:
                        if (g_hero.can_chain_high_jump != 0) {
                            int t = get_hero_high_jump_input_window_frames();
                            if (t > 0 && (g_hero.state_timer < t || g_hero.rail_land_frames != 0) &&
                                g_hero.grounded_frames != 0) {
                                if (g_hero.state.current != HERO_STATE_HIGH_JUMP ||
                                    pad_pressed_within(PAD_CROSS, scale_ticks(7), 0)) {
                                    int ok = 1;
                                    if (g_hero.state.current == HERO_STATE_LEDGE_JUMP || g_hero.rail_land_frames != 0) {
                                        if (pad_pressed_within(PAD_CROSS, scale_ticks(7), 0) == 0) {
                                            ok = 0;
                                        }
                                    }
                                    if (g_hero.state.current == HERO_STATE_HIGH_JUMP) {
                                        if (g_hero.rail_land_frames == 0) {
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
                            g_hero.state.current != HERO_STATE_SINK_JUMP &&
                            g_hero.state.current != HERO_STATE_HELI_JUMP &&
                            g_hero.state.current != HERO_STATE_PACK_JUMP &&
                            g_hero.state.current != HERO_STATE_JUMP_FROM_RESPAWN_WAIT &&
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
                            g_hero.state.current != HERO_STATE_SINK_JUMP &&
                            g_hero.state.current != HERO_STATE_WALL_JUMP &&
                            g_hero.state.current != HERO_STATE_DOUBLE_JUMP &&
                            g_hero.state.current != HERO_STATE_JUMP_FROM_RESPAWN_WAIT) {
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
                                HeroEnterMoveState(HERO_STATE_RISE_THEN_FALL_WITH_AIRBORNE_HIT_QUERY, 1);
                                break;
                            }
                        }
                        if (g_hero.grind_rail != 0) {
                            HeroEnterMoveState(HERO_STATE_GRIND, 1);
                            break;
                        }
                        if (g_hero.grab_rail_found != 0) {
                            HeroEnterMoveState(HERO_STATE_FOLLOW_PATH, 1);
                            break;
                        }
                        if (g_hero.jump_max_frames < g_hero.state_timer) {
                            if (g_hero.rail_land_frames == 0) {
                                HeroEnterMoveState(HERO_STATE_FALL, 1);
                                break;
                            }
                        } else if (g_hero.rail_land_frames == 0 &&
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
                            int isNear;

                            isNear = 0;
                            if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP && g_hero.anim_frame < 35.0f) {
                                isNear = 1;
                            }
                            if (!(g_hero.state_timer > g_hero.takeoff_frame)) {
                                break;
                            }
                            if (g_hero.state_timer == g_hero.takeoff_frame + 1) {
                                int apex_frames;

                                if (g_hero.velocity_keys_active != 0) {
                                    float d = g_hero.velocity_keys_start_frame - g_hero.state_timer;
                                    if (0.0f < d) {
                                        adjust_hero_animation_speed_for_target_frame(
                                            g_hero.keyed_move_target_frame, d, g_hero.jump_anim_retime_scale, -1.0f);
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
                                float d = g_hero.keyed_anim_target_frame - g_hero.velocity_keys_start_frame;
                                if (0.0f < d) {
                                    adjust_hero_animation_speed_for_target_frame(g_hero.apex_anim_frame, d,
                                                                                 g_hero.jump_anim_retime_scale, -1.0f);
                                }
                                break;
                            }
                            if (g_hero.in_water_frames == 1) {
                                allocate_hero_voice_for_entry(17, 0);
                                emit_hero_surface_effect_burst(3, 24, 1);
                            }
                            if (g_hero.rail_land_frames != 0) {
                                g_hero.rail_land_frames = g_hero.rail_land_frames + 1;
                            } else if (g_hero.air_frames.s == 0 && g_hero.past_jump_apex != 0 && !isNear) {
                                int fr;

                                g_hero.rail_land_frames = scale_ticks(1);
                                configure_hero_point_effect_emission(0.016f, 0.002f, 5, 2, 0, 1);
                                fr = truncate_float_to_s32(g_hero.jump_land_anim_frame) + 2;
                                if (g_hero.target_anim_frame - 1.5f > g_hero.anim_frame) {
                                    set_hero_animation(return_hero_animation_id_unchanged(moby->prev_seq), fr,
                                                       scale_ticks(7));
                                }
                            }
                            if (g_hero.rail_land_frames != 0) {
                                g_hero.anim_speed = 1.0f;
                            } else if (g_hero.past_jump_apex != 0) {
                                if (moby->prev_frame < truncate_float_to_s32(g_hero.jump_land_anim_frame)) {
                                    if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP && g_hero.anim_frame < 37.0f) {
                                        ApproachValue(&g_hero.anim_speed, 1.0f, g_frame_scale_sq * 0.15f);
                                    } else {
                                        int r = truncate_float_to_s32(
                                            predict_hero_trajectory_intercept_time(60.0f, g_hero.jump_gravity, -1.0f));
                                        g_hero.frames_to_land = r;
                                        adjust_hero_animation_speed_for_target_frame(g_hero.target_anim_frame, r,
                                                                                     g_hero.jump_anim_retime_scale,
                                                                                     g_frame_scale_sq * 0.2f);
                                    }
                                    if (!isNear) {
                                        int fr = truncate_float_to_s32(g_hero.jump_land_anim_frame) + 2;
                                        if (g_hero.anim_speed > 1.8f) {
                                            set_hero_animation(return_hero_animation_id_unchanged(moby->prev_seq), fr,
                                                               g_hero.frames_to_land + 3);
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
                                    moby->seq == moby->prev_seq &&
                                    hero_speed_steps[1].speed * g_frame_time * 0.1f > g_hero.target_speed &&
                                    g_frame_time * 2.5f > g_hero.motion.flat_speed) {
                                    float sp = (float)scale_ticks(9) / g_hero.anim_speed;
                                    if ((float)scale_ticks(10) < sp) {
                                        sp = scale_ticks(10);
                                    }
                                    set_hero_animation(HERO_ANIM_JUMP,
                                                       (truncate_float_to_s32(g_hero.anim_frame) + 4) / 2, sp);
                                    g_hero.state.current = HERO_STATE_JUMP;
                                }
                                if (truncate_float_to_s32(g_hero.anim_frame) ==
                                    truncate_float_to_s32(g_hero.target_anim_frame)) {
                                    g_hero.anim_speed = 0.0f;
                                }
                            }
                        }
                        if (g_hero.rail_land_frames != 0) {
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
                        if (g_hero.rail_land_frames > scale_ticks(1) && g_hero.state.current != HERO_STATE_PACK_JUMP) {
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
                            int hit = 0;
                            if (g_hero.state.current == HERO_STATE_JUMP ||
                                g_hero.state.current == HERO_STATE_RUN_JUMP ||
                                g_hero.state.current == HERO_STATE_WALL_JUMP) {
                                hit = 1;
                            }
                            if (g_hero.wall_jump_window != 0 && g_hero.rail_land_frames == 0 && hit) {
                                if (g_hero.state.current != HERO_STATE_WALL_JUMP ||
                                    scale_ticks(25) < g_hero.state_timer) {
                                    int frames_ago;
                                    int a = scale_ticks(7);
                                    if (g_hero.state.current == HERO_STATE_WALL_JUMP) {
                                        a = scale_ticks(7);
                                    }
                                    if (pad_pressed_within(PAD_CROSS, a, &frames_ago)) {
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
                            if (scale_ticks(25) < g_hero.state_timer && g_hero.on_flagged_ground_moby != 0) {
                                g_hero.glide_min_frames = scale_ticks(20);
                            }
                        }
                        {
                            int delay;
                            int n;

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
                            n = g_hero.state_timer - 4;
                            if (n < 2) {
                                n = 2;
                            }
                            if (scale_ticks(30) < n) {
                                n = scale_ticks(30);
                            }
                            if (g_hero.rail_land_frames == 0 && g_hero.state.current != HERO_STATE_WATER_JUMP &&
                                g_hero.state.current != HERO_STATE_LEDGE_JUMP &&
                                g_hero.state.current != HERO_STATE_WALL_JUMP &&
                                g_hero.state.current != HERO_STATE_HIGH_JUMP &&
                                g_hero.state.current != HERO_STATE_SINK_JUMP &&
                                g_hero.state.current != HERO_STATE_JUMP_FROM_RESPAWN_WAIT) {
                                if (pad_pressed_within(PAD_CROSS, n, 0) ||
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
                    case HERO_STATE_HURT:
                        if (12.5f < g_hero.anim_frame && g_hero.air_frames.s != 0 && g_hero.ground_distance > 1.0f) {
                            HeroEnterMoveState(HERO_STATE_FALL, 1);
                            break;
                        }
                        if (g_current_level_index == LEVEL_KALEBO3 && 0.0f > g_hero.motion.velocity.f[2] &&
                            g_hero.health.hp == 0 && g_hero.state.prev_control_mode == HERO_MODE_GRIND) {
                            HeroEnterMoveState(HERO_STATE_FATAL_FALL, 1);
                            break;
                        }
                        if (g_hero.state_timer > scale_ticks(27)) {
                            if (g_hero.health.hp <= 0) {
                                if (g_hero.on_burning_ground != 0) {
                                    HeroEnterMoveState(HERO_STATE_DEATH_DESCENT, 1);
                                    break;
                                }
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
                    case HERO_STATE_CLANK_IDLE:
                        if (g_hero.antenna_flash_timer > scale_ticks(57) - scale_ticks(15)) {
                            set_hero_animation(CLANK_ANIM_ANTENNA_FLASH, 0, scale_ticks(10));
                            break;
                        }
                        if (g_hero.antenna_flash_timer == 0 && (g_hero.anim_flags & MOBY_ANIM_LOOPED)) {
                            if (g_hero.moby->prev_seq != CLANK_ANIM_IDLE) {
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
                        if (g_hero.antenna_flash_timer == 0 && g_hero.moby->prev_seq == CLANK_ANIM_ANTENNA_FLASH) {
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
                            int t;

                            if (g_hero.anim_changing == 0 && (float)rec->end_frame < g_hero.anim_frame) {
                                HeroEnterMoveState(HERO_STATE_CLANK_IDLE, 0);
                            }
                            if (g_hero.anim_changing == 0 && (float)rec->next_frame <= g_hero.anim_frame) {
                                int n = truncate_float_to_s32(g_hero.anim_frame) - rec->buffer_frame;

                                if (n < 1) {
                                    n = 1;
                                }
                                if (scale_ticks(15) < n) {
                                    n = scale_ticks(15);
                                }
                                if (pad_pressed_within(PAD_SQUARE, n, 0)) {
                                    HeroEnterMoveState(HERO_STATE_CLANK_ATTACK, 1);
                                }
                            }
                            t = (truncate_float_to_s32(g_hero.anim_frame) - rec->buffer_frame) * 2;
                            if ((float)rec->jump_frame < g_hero.anim_frame && g_hero.anim_changing == 0) {
                                if (pad_pressed_within(PAD_CROSS, t, 0)) {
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
                            float d = g_hero.keyed_anim_target_frame - g_hero.velocity_keys_start_frame;
                            if (0.0f < d) {
                                adjust_hero_animation_speed_for_target_frame(g_hero.apex_anim_frame, d, 0.5f, -1.0f);
                            }
                            break;
                        }
                        if (g_hero.rail_land_frames != 0) {
                            g_hero.rail_land_frames = g_hero.rail_land_frames + 1;
                        } else if (g_hero.air_frames.s == 0 && g_hero.past_jump_apex != 0) {
                            int fr;

                            g_hero.rail_land_frames = scale_ticks(1);
                            fr = truncate_float_to_s32(g_hero.target_anim_frame) + 3;
                            if (g_hero.anim_frame < g_hero.target_anim_frame) {
                                set_hero_animation(moby->prev_seq, fr, scale_ticks(6));
                            }
                        }
                        if (g_hero.rail_land_frames != 0) {
                            g_hero.anim_speed = 1.0f;
                        } else if (g_hero.past_jump_apex != 0) {
                            if (moby->prev_frame < truncate_float_to_s32(g_hero.target_anim_frame)) {
                                int r = truncate_float_to_s32(
                                    predict_hero_trajectory_intercept_time(60.0f, g_hero.jump_gravity, -1.0f));
                                int fr;

                                g_hero.frames_to_land = r;
                                adjust_hero_animation_speed_for_target_frame(g_hero.target_anim_frame, r, 0.5f, -1.0f);
                                fr = truncate_float_to_s32(g_hero.target_anim_frame) + 1;
                                if (g_hero.anim_speed > 1.8f) {
                                    set_hero_animation(moby->prev_seq, fr, g_hero.frames_to_land + 2);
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
                        if (g_hero.rail_land_frames != 0 && g_hero.move_lock_timer == 0) {
                            if (pad_pressed_within(PAD_CROSS, scale_ticks(4), 0)) {
                                if (g_hero.air_frames.s < scale_ticks(4)) {
                                    stick_target_v(0, 1.0f);
                                    HeroEnterMoveState(HERO_STATE_CLANK_JUMP, 1);
                                    break;
                                }
                            }
                        }
                        if (scale_ticks(1) < g_hero.rail_land_frames) {
                            g_hero.camera_id = HERO_CAMERA_FOLLOW;
                            stick_target_v(0, 1.0f);
                            if (g_hero.target_speed > hero_speed_steps[0].next_speed && g_hero.stick_magnitude > 0.5f &&
                                g_hero.on_slip_ground == 0 && g_hero.move_lock_timer == 0 &&
                                FastDiffRots(g_hero.motion.move_yaw, g_hero.motion.rot.f[2]) < DEG(90)) {
                                HeroEnterMoveState(HERO_STATE_CLANK_RUN, 1);
                            } else if (g_hero.rail_land_frames > scale_ticks(12)) {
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
                                    HeroEnterMoveState(HERO_STATE_CLANK_LAND, 1);
                                }
                            }
                        }
                        break;
                    case HERO_STATE_CLANK_LAND:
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
                                HeroEnterMoveState(HERO_STATE_CLANK_LAND, 1);
                            }
                        }
                        break;
                    case HERO_STATE_CLANK_SLIP:
                        if (scale_ticks(300) < g_hero.state_timer) {
                            hero_respawn();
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
                    case 80:
                        if (g_hero.on_slip_ground != 0) {
                            HeroEnterMoveState(HERO_STATE_CLANK_SLIP, 1);
                            break;
                        }
                        if (g_hero.state.current == HERO_STATE_CLANK_RUN) {
                            if (g_hero.anim_changing == 0 && g_frame_time * 3.0f * 0.5f > g_hero.motion.speed_xy &&
                                g_hero.moby->prev_seq != CLANK_ANIM_WALK) {
                                Moby *m = g_hero.moby;
                                int fr =
                                    (m->prev_frame * m->pclass->seqs[2]->nframes / m->pclass->seqs[3]->nframes + 1) %
                                    m->pclass->seqs[2]->nframes;

                                set_hero_animation(CLANK_ANIM_WALK, fr, scale_ticks(8));
                            } else if (g_hero.anim_changing == 0 &&
                                       g_frame_time * 3.0f * 0.6f < g_hero.motion.speed_xy &&
                                       g_hero.moby->prev_seq != CLANK_ANIM_RUN) {
                                Moby *m = g_hero.moby;
                                int fr =
                                    (m->prev_frame * m->pclass->seqs[3]->nframes / m->pclass->seqs[2]->nframes + 7) %
                                    m->pclass->seqs[3]->nframes;

                                set_hero_animation(CLANK_ANIM_RUN, fr, scale_ticks(8));
                            }
                            if (g_hero.moby->prev_seq == CLANK_ANIM_WALK) {
                                g_hero.anim_speed = g_hero.motion.speed_xy * 90.0f;
                            } else if (g_hero.moby->prev_seq == CLANK_ANIM_RUN) {
                                g_hero.anim_speed = g_hero.motion.speed_xy * 20.0f;
                            }
                        } else {
                            g_hero.anim_speed = g_hero.motion.speed_xy * 196.0f;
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
                    case HERO_STATE_GIANT_CLANK_IDLE:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            if (g_hero.moby->prev_seq != GIANT_CLANK_ANIM_IDLE) {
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
                            MobySphereHitDirectional((int)g_hero.moby, 3.5f, v0, 0x30000, 40.0f, 1.0f, 0, 1, 0);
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
                        if (g_hero.rail_land_frames != 0) {
                            g_hero.rail_land_frames = g_hero.rail_land_frames + 1;
                        } else if (g_hero.air_frames.s == 0 && g_hero.past_jump_apex != 0) {
                            int fr;

                            g_hero.rail_land_frames = scale_ticks(1);
                            gCameraLvl.shake[0].amplitude = 0.15f;
                            gCameraLvl.shake[0].frames = scale_ticks(30);
                            fr = truncate_float_to_s32(g_hero.jump_land_anim_frame) + 3;
                            if (g_hero.anim_frame < g_hero.target_anim_frame) {
                                set_hero_animation(moby->prev_seq, fr, scale_ticks(6));
                            }
                        }
                        if (g_hero.rail_land_frames != 0) {
                            g_hero.anim_speed = 1.0f;
                        } else if (g_hero.past_jump_apex != 0) {
                            if (moby->prev_frame < truncate_float_to_s32(g_hero.target_anim_frame)) {
                                int r = truncate_float_to_s32(
                                    predict_hero_trajectory_intercept_time(60.0f, g_hero.jump_gravity, -1.0f));
                                int fr;

                                g_hero.frames_to_land = r;
                                adjust_hero_animation_speed_for_target_frame(g_hero.target_anim_frame, r,
                                                                             g_hero.jump_anim_retime_scale, -1.0f);
                                fr = truncate_float_to_s32(g_hero.jump_land_anim_frame) + 1;
                                if (g_hero.anim_speed > 1.8f) {
                                    set_hero_animation(moby->prev_seq, fr, g_hero.frames_to_land + 2);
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
                        if (g_hero.rail_land_frames == 1) {
                            qcopy(v0, g_hero.motion.pos.f);
                            v0[2] = g_hero.ground_z.f + 0.2f;
                            spawn_giant_clank_hit_sphere((int)g_hero.moby, v0, scale_ticks(25), 2.0f,
                                                         g_frame_time * 15.0f, 40.0f);
                        }
                        if (g_hero.rail_land_frames != 0 && g_hero.move_lock_timer == 0) {
                            if (pad_pressed_within(PAD_CROSS, scale_ticks(4), 0)) {
                                if (g_hero.air_frames.s < scale_ticks(4)) {
                                    stick_target_v(0, 1.0f);
                                    HeroEnterMoveState(HERO_STATE_GIANT_CLANK_JUMP, 1);
                                    break;
                                }
                            }
                        }
                        if (scale_ticks(1) < g_hero.rail_land_frames) {
                            g_hero.camera_id = HERO_CAMERA_FOLLOW;
                            stick_target_v(0, 1.0f);
                            if (g_hero.target_speed > hero_speed_steps[0].next_speed && g_hero.stick_magnitude > 0.5f &&
                                g_hero.move_lock_timer == 0 &&
                                FastDiffRots(g_hero.motion.move_yaw, g_hero.motion.rot.f[2]) < DEG(90)) {
                                HeroEnterMoveState(HERO_STATE_GIANT_CLANK_RUN, 1);
                                break;
                            }
                            if (g_hero.rail_land_frames > scale_ticks(12)) {
                                HeroEnterMoveState(HERO_STATE_GIANT_CLANK_IDLE, 1);
                            }
                        }
                        break;
                    case HERO_STATE_GIANT_CLANK_FALL:
                        if (g_hero.past_jump_apex != 0) {
                            qcopy(v0, g_hero.motion.pos.f);
                            v0[2] -= 1.0f;
                            MobySphereHitDirectional((int)g_hero.moby, 3.5f, v0, 0x30000, 1.0f, 1.0f, 0, 1, 0);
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
                        if (g_hero.moby->prev_seq == 11) {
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
                        g_hero.anim_speed = g_hero.motion.speed_xy * 8.0f;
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
                    case HERO_STATE_HOLOGUISE_IDLE:
                        if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                            if (g_hero.moby->prev_seq != HOLOGUISE_ANIM_IDLE) {
                                set_hero_animation(HOLOGUISE_ANIM_IDLE, 0, scale_ticks(12));
                            } else if (random_float_between(0.0f, 1.0f) < 0.5f) {
                                set_hero_animation(HOLOGUISE_ANIM_IDLE_FIDGET, 0, scale_ticks(8));
                            }
                        }
                        if (g_hero.on_slip_ground != 0) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_SLIP, 1);
                            break;
                        }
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
                                allocate_hero_voice_for_entry(25, 0);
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
                            hero_respawn();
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
                        if (g_hero.on_slip_ground != 0 && g_hero.ground_distance < 0.3f) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_SLIP, 1);
                            break;
                        }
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
                        g_hero.anim_speed = g_hero.motion.speed_xy * 54.0f;
                        if (g_hero.on_slip_ground != 0 && g_hero.ground_distance < 0.2f) {
                            HeroEnterMoveState(HERO_STATE_HOLOGUISE_SLIP, 1);
                            break;
                        }
                        if (!(g_hero.air_frames.s < scale_ticks(5))) {
                            if (g_hero.ground_distance > 0.8f || g_hero.ground_slope.f > DEG(50)) {
                                HeroEnterMoveState(HERO_STATE_HOLOGUISE_FALL, 1);
                                break;
                            }
                        }
                        if (pad_pressed_within(PAD_SQUARE, scale_ticks(7), 0)) {
                            if (g_hero.vehicle_toggle_timer == 0) {
                                allocate_hero_voice_for_entry(25, 0);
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
                    case HERO_STATE_LOOK_RELEASE_WAIT:
                        if (g_hero.vehicle_mode == 0) {
                            if (g_hero.item_anim_held == 0 || g_hero.hide_hero != 0) {
                                if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                                    if (g_hero.moby->prev_seq != HERO_ANIM_CROUCH) {
                                        set_hero_animation(HERO_ANIM_CROUCH, 0, scale_ticks(8));
                                    }
                                } else {
                                    int a = hero_idle_sequence(1);
                                    if (g_hero.moby->prev_seq != a) {
                                        set_hero_animation(a, 0, scale_ticks(8));
                                    }
                                }
                            }
                        }
                        if (g_controller_state.held & (PAD_L2 | PAD_L1)) {
                            break;
                        }
                        if (g_hero.state.current == HERO_STATE_LOOK_RELEASE_WAIT) {
                            int a;

                            HeroEnterMoveState(HERO_STATE_IDLE, 0);
                            a = hero_idle_sequence(1);
                            if (g_hero.moby->prev_seq != a) {
                                set_hero_animation(a, 0, scale_ticks(8));
                            }
                        }
                        level_render_setup_packet_default = 0;
                        break;
                    case HERO_STATE_HELD_ITEM_ATTACK:
                        if (g_hero.items[0].moby != 0 && g_hero.anim_changing == 0 && g_hero.anim_frame > 20.0f) {
                            HeroEnterMoveState(HERO_STATE_IDLE, 0);
                        }
                        break;
                    case HERO_STATE_THROW:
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
    if (prevSub != g_hero.state.control_mode) {
        release_and_clear_hero_voice_slots();
    }
    if ((g_hero.state.prev == HERO_STATE_FIDGET && g_hero.state.current != HERO_STATE_FIDGET_ALT) ||
        (g_hero.state.prev == HERO_STATE_FIDGET_ALT && g_hero.fidget_moby != 0)) {
        remove_hero_cached_moby_and_clear_slot_three_moby_flags();
    }
    if (prevState != g_hero.state.step) {
        g_hero.step_frames = 0;
    }
    if (prevAnim != moby->prev_seq) {
        g_hero.anim_seq_frames = 0;
    }
}
