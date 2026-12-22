/* The hero's frame when the player is Clank, Giant Clank or in the Hologuise (vehicle_mode). The moves come first,
   and any of them may end it, so it looks at vehicle_mode again. Clank: the two mobys of this body, the pack and the
   glow at the tip of the antenna, which pulses red and flashes in another colour when antenna_flash_request asks for
   it. Giant Clank: Ratchet on the back, and the glow. Hologuise: a green pulse, faster when a Sentrybot is on alert
   (glow_pulse_level), and red at level 2, and taking it off, by choosing another item or by standing on magnet
   ground with the Magneboots owned. The body of update_hero_in_vehicle_mode, for every level: see hero_features.h. */
    int toggle, item, blue_wave;
    int period, level, i, red, green, blue, alpha, color;
    float period_f, pulse, phase;
#if HERO_HAS_CLANK
    float points[20]; /* a point and then a matrix, or a matrix and then a rotation */
    Vec4 offset;
    float unturn[16];
#elif HERO_HAS_GIANT_CLANK
    float points[4];
#endif

    advance_hero_animation();
    hero_update();
    apply_hero_ground_effects();
#if HERO_HAS_CLANK
    if (g_hero.vehicle_mode == HERO_AS_CLANK) {
        check_ledge_grab();
        update_hero_motion_response_parameters();
    }
#endif
    hero_update_transitions();
    if (g_hero.vehicle_mode == HERO_AS_RATCHET)
        return;
    update_hero_delayed_voice_requests();
    update_hero_easing_records();
    if (g_hero.vehicle_mode == HERO_AS_RATCHET)
        return;
    update_hero_vehicle_moby();
    update_screen_fade();
    apply_hero_and_item_scale_sequence();
#if HERO_HAS_CLANK
    if (g_hero.vehicle_mode == HERO_AS_CLANK) {
        int bright, dark, pulse_color;
        float size;
        Moby *pack;

        hero_joint_eases[CLANK_JOINT_HEAD].scale = sound_volumes[10]; /* KEPT: big_head_clank_scale */
        update_hero_glow_and_extra_manipulators();
        if (g_hero.antenna_moby == 0) {
            g_hero.antenna_moby = CreateMoby(CLASS_ANTENNA_GLOW);
            if (g_hero.antenna_moby != 0) {
                g_hero.antenna_moby->glow_color = 0x801432D7;
                g_hero.antenna_glow_color = 0x301432D7;
                qcopy_nc(&g_hero.antenna_moby->pos, &g_hero.motion.pos);
                qcopy_nc(&g_hero.antenna_moby->rot, &g_hero.motion.rot);
                g_hero.antenna_moby->draw_dist = 64;
                g_hero.antenna_moby->visible = 1;
                g_hero.antenna_moby->update_dist = 0;
                g_hero.antenna_moby->flags = 0;
                g_hero.antenna_moby->scale *= 1.7f;
                g_hero.antenna_moby->flags |= MOBY_GLOWS;
                moby_build_matrix(g_hero.antenna_moby);
            }
        }
        if ((g_hero.moby->flags ^ MOBY_HIDDEN) & MOBY_HIDDEN) {
            moby_point_position(g_hero.moby, 7 /* the tip of the antenna */, points);
            qcopy(&g_hero.glow_pos[3], points);
            enqueue_hero_glow_draw_callback_once();
            if (g_hero.antenna_moby != 0) {
                get_moby_joint_matrix_in_level(g_hero.moby, 7, &points[4]);
                qcopy_nc(&g_hero.antenna_moby->pos, &points[16]);
                copy_matrix3x4(&g_hero.antenna_moby->rot_row0, &points[4]);
                offset.q = 0;
                offset.f[2] = 0.0257f;
                transform_vector_by_basis(&offset, &offset, &g_hero.antenna_moby->rot_row0);
                g_hero.antenna_moby->pos.z -= offset.f[2];
                moby_build_matrix(g_hero.antenna_moby);
                size = 1.7f;
                if (gCheats[CHEAT_BIG_HEAD_CLANK] != 0)
                    size = 3.1f;
                if (g_hero.antenna_flash_timer != 0)
                    size *= 1.4f;
                ApproachValue(&g_hero.antenna_moby->scale, g_hero.antenna_moby->pclass->scale * size, 0.02f);
            }
        }
        bright = 0x281414C8;
        dark = 0x1E00004B;
        g_hero.glow_phase = FastAddRots(g_hero.glow_phase, g_frame_time * DEG(170));
        if (FastDecTimer(&g_hero.antenna_flash_timer) == 0) {
            g_hero.glow_phase = FastAddRots(g_hero.glow_phase,
                                            g_frame_time * 12.217304229736328f /* 700 degrees, one float step less */);
            switch (g_hero.antenna_flash_kind) {
                case ANTENNA_FLASH_GREEN:
                    bright = 0x2814C814;
                    dark = 0x1E004B00;
                    break;
                case ANTENNA_FLASH_YELLOW:
                    bright = 0x2814C8C8;
                    dark = 0x1E004B4B;
                    break;
                case ANTENNA_FLASH_RED:
                    bright = 0x323232FA;
                    dark = 0x1E000078;
                    break;
                case ANTENNA_FLASH_BLUE:
                    bright = 0x28F01414;
                    dark = 0x1E4B0000;
                    break;
            }
        }
        pulse_color = FastTweenColor(bright, dark, FastSin(g_hero.glow_phase) * 0.5f + 0.5f);
        if (g_hero.antenna_moby != 0) {
            g_hero.antenna_moby->glow_color =
                FastTweenColor(g_hero.antenna_moby->glow_color, pulse_color, frame_scale * 0.1f);
        }
        g_hero.antenna_glow_color = FastTweenColor(g_hero.antenna_glow_color, pulse_color, frame_scale * 0.1f);
        if (g_hero.clank_pack_moby == 0) {
            pack = (char *)CreateMoby(CLASS_CLANK_PACK);
            g_hero.clank_pack_moby = pack;
            if (pack == 0)
                goto skip;
            {
                qcopy_nc(&pack->pos, &g_hero.motion.pos);
                qcopy_nc(&pack->rot, &g_hero.motion.rot);
                pack->draw_dist = 64;
                g_hero.clank_pack_moby->visible = 1;
                g_hero.clank_pack_moby->update_dist = 0;
                g_hero.clank_pack_moby->flags = 0;
                moby_build_matrix(g_hero.clank_pack_moby);
            }
        }
        if (g_hero.clank_pack_moby != 0) {
            get_moby_joint_matrix_in_level(g_hero.moby, 5, points);
            qcopy_nc(&g_hero.clank_pack_moby->pos, &points[12]);
            moby_build_matrix(g_hero.clank_pack_moby);
            clear_u64_value(&points[16]);
            points[18] = -g_hero.motion.rot.f[2];
            euler_to_matrix(unturn, &points[16]);
            multiply_matrix(points, points, unturn);
            copy_matrix3x4(&g_hero.clank_pack_moby->rot_row0, points);
            g_hero.clank_pack_moby->spawn_frame = g_hero.moby->spawn_frame;
            if (g_hero.state.current == HERO_STATE_CLANK_GLIDE) {
                if (g_hero.clank_pack_moby->next_seq != CLANK_PACK_ANIM_LAND) {
                    MobyBlendAnimation(g_hero.clank_pack_moby, CLANK_PACK_ANIM_LAND, 0, scale_ticks(10));
                }
            } else if (g_hero.clank_pack_moby->next_seq != CLANK_PACK_ANIM_IDLE) {
                MobyBlendAnimation(g_hero.clank_pack_moby, CLANK_PACK_ANIM_IDLE, 0, scale_ticks(17));
            }
        }
    skip:
        if (g_hero.antenna_flash_request != 0) {
            Moby_PlaySound(g_hero.antenna_flash_request + 16, 0, g_hero.moby);
            g_hero.antenna_flash_kind = (short)(int)g_hero.antenna_flash_request;
            g_hero.antenna_flash_timer = scale_ticks(57);
        }
        g_hero.antenna_flash_request = 0;
    }
#endif
    reveal_map_around_position(&g_hero.motion.pos);
#if HERO_HAS_GIANT_CLANK
    if (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
        if (gCheats[CHEAT_BIG_HEAD_CLANK] != 0) {
            hero_joint_eases[CLANK_JOINT_BIG_HEAD].scale = big_head_clank_scale * 1.4f;
        }
        update_hero_glow_and_extra_manipulators();
        update_hero_bone_attachment();
        if ((g_hero.moby->flags ^ MOBY_HIDDEN) & MOBY_HIDDEN) {
            moby_point_position(g_hero.moby, 6 /* the tip of the antenna */, points);
            qcopy(&g_hero.glow_pos[3], points);
            enqueue_hero_glow_draw_callback_once();
        }
    }
#endif
    if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
        if (gCheats[CHEAT_BIG_HEAD_RATCHET] != 0) {
            hero_joint_eases[HOLOGUISE_JOINT_HEAD].scale = 1.9f;
        }
        alpha = 128;
        period = scale_ticks(170);
        level = g_hero.glow_pulse_level;
        if (level == 2) {
            period = scale_ticks(50);
        } else if (level == 1) {
            period = scale_ticks(90);
        }
        period_f = IntToFloat(period);
        phase = (float)(level_frame_counter % period) / period_f;
        phase = phase + phase;
        phase = phase * DEG(180);
        pulse = FastSin(phase + -DEG(180));
        red = truncate_float_to_s32(pulse * 20.0f) + 50;
        green = truncate_float_to_s32(pulse * 70.0f) + 180;
        blue_wave = truncate_float_to_s32(pulse * 10.0f);
        g_hero.moby->flags |= MOBY_GLOWS;
        if (red >= 256)
            red = 255;
        if (green >= 256)
            green = 255;
        blue = blue_wave + 20;
        if (g_hero.glow_pulse_level == 2) {
            color = (alpha << 24) | (blue << 16) | ((red / 2) << 8) | green;
        } else {
            color = (alpha << 24) | (blue << 16) | (green << 8) | red;
        }
        g_hero.moby->glow_color = FastTweenColor(g_hero.moby->glow_color, color, 0.1f);
        for (i = 0; i < 3; i++) {
            moby_point_position(g_hero.moby, i, (char *)g_hero.glow_pos + i * 16);
        }
        alpha = 48;
        blue = ((u8 *)&g_hero.moby->glow_color)[2];
        green = ((u8 *)&g_hero.moby->glow_color)[1];
        red = *(u8 *)&g_hero.moby->glow_color;
        toggle = g_hero.vehicle_toggle_timer;
        if (toggle != 0) {
            pulse = IntToFloat(toggle);
            pulse = pulse / IntToFloat(HOLOGUISE_TOGGLE_FRAMES);
            alpha = truncate_float_to_s32(pulse * (float)alpha);
        }
        g_hero.hologuise_glow_color = (alpha << 24) | (blue << 16) | (green << 8) | red;
        enqueue_hero_glow_draw_callback_once();
        g_hero.glow_pulse_level = 0;
        if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
            item = g_hero.pending_item[0];
            if (item != 0 && item != ITEM_HOLOGUISE) {
                if (g_hero.vehicle_toggle_timer == 0) {
                    allocate_hero_voice_for_entry(SOUND_HOLOGUISE, 0);
                    g_hero.vehicle_toggle_timer = HOLOGUISE_TOGGLE_FRAMES;
                    g_hero.scale_sequence_step = 1;
                }
            } else {
                int magnet = g_hero.on_magnet_ground;

                g_hero.pending_item[0] = 0;
                if (magnet != 0 && g_hero.grounded_frames != 0 && HAVE_MAGNEBOOTS != 0 &&
                    g_hero.vehicle_toggle_timer == 0) {
                    allocate_hero_voice_for_entry(SOUND_HOLOGUISE, 0);
                    g_hero.vehicle_toggle_timer = HOLOGUISE_TOGGLE_FRAMES;
                    g_hero.scale_sequence_step = 1;
                }
            }
        }
    }
    update_hero_moby_probed_height_bounds();
    apply_env_zone_lighting(g_hero.moby);
