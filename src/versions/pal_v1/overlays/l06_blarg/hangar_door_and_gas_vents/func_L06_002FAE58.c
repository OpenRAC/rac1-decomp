/* The PAL v1.00 version. The shared one, in src/overlays/l06_blarg/hangar_door_and_gas_vents.c, says what it does. */
void alien_queen_update(Moby *moby) {
    struct AlienQueenVars *data = (struct AlienQueenVars *)moby->pvars;
    struct Moby *target;
    float v[4];

    update_alien_queen_hit_response_and_recovery(moby);
    target = (struct Moby *)(*(char **)&data->target);
    Manipulator_ApplyScale_q(moby, alien_queen_scale_manip_flag, 1.9f, &data->manip);
    if ((unsigned char)moby->visible != 0 && fast_vec_dist(&moby->pos, blarg_camera_pos) < 45.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 36;
    }
    if ((unsigned char)moby->state >= 3 && (unsigned char)moby->state <= 13) {
        data->hud_handle = show_hud_element(22, 65535, init_hud_counter, Hud_UpdateCounter,
                                            draw_segmented_hud_meter_base + 32, &data->hud_value, 495);
    }
    switch ((unsigned char)moby->state) {
        case 0: {
            int *p;
            data->health = 30.0f;
            data->unk_24 = 30;
            data->unk_29 = 1;
            data->unk_28 = 3;
            data->hit_state = 1;
            data->unk_58 = truncate_float_to_s32(14.0f);
            data->unk_5A = truncate_float_to_s32(18.4f);
            data->timer = scale_ticks(1200);
            data->unk_178 = 0;
            qcopy(&data->home_x, &moby->pos);
            data->hud_handle = -1;
            data->path_len = *blarg_paths_q[data->path];
            p = blarg_paths_q[data->path];
            lerp_vector(data->path_mid, p + 4, (char *)p + ((*p / 2) * 16 + 16), 0.5f);
            data->path_mid_dist = vec_distance_xy(&data->home_x, data->path_mid);
            data->angle = random_angle_radians();
            data->timer2 = scale_ticks(30);
            moby->collision = 0;
            moby->flags = (moby->flags | 0x4001) & 0xEFFF;
            moby->pos.z = moby->pos.z + 17.5f;
            set_moby_list_state_18(data->list_f4);
            if (menu_item_enabled_19[4] != 0 && race_gates_base[8] == 0) {
                DeleteMoby(moby);
                return;
            }
            moby->state = 1;
            break;
        }
        case 1:
            if (data->phase == 2)
                return;
            if (target->oclass != MOBY_CLASS_RATCHET)
                return;
            if (data->unk_170 == 0) {
                data->unk_170 = 1;
                data->timer2 = scale_ticks(10);
                break;
            }
            if (data->timer2 != 0)
                return;
            set_moby_and_links_to_states_8_and_9(level_mobys_q + (data->door_a << 8));
            set_moby_and_links_to_states_8_and_9(level_mobys_q + (data->door_b << 8));
            set_listed_alien_queen_sliders_state_2_and_data_28_to_one(data->list_16f);
            data->unk_170 = 0;
            moby->state = 2;
            moby->collision = moby->pclass->collision;
            moby->flags = (moby->flags | MOBY_IS_TARGET) & 0xFFFE;
            if ((unsigned char)moby->next_seq != 8) {
                MobyBlendAnimation(moby, 8, 0, scale_ticks(1));
            }
            start_alien_queen_intro(moby);
            return;
        case 2: {
            float g = g_frame_time_sq_q * 30.0f;
            moby->pos.z = moby->pos.z + data->vel_z;
            data->vel_z = data->vel_z - g;
            if ((unsigned char)moby->next_seq == 8) {
                if (absolute_float((moby->pos.z - data->home_z) / data->vel_z) <= 6.0f &&
                    (unsigned char)moby->next_seq != 9) {
                    MobyBlendAnimation(moby, 9, 0, scale_ticks(5));
                }
            } else {
                if (moby->pos.z < data->home_z) {
                    moby->pos.z = data->home_z;
                }
                if (moby->anim_time == 0.0f && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                    if ((unsigned char)moby->next_seq == 9) {
                        MobyBlendAnimation(moby, 6, 0, scale_ticks(30));
                    } else if ((unsigned char)moby->next_seq != 1) {
                        MobyBlendAnimation(moby, 1, 0, scale_ticks(30));
                    }
                }
            }
            if (update_alien_queen_intro_camera(moby) != 0) {
                moby->state = 7;
                finish_alien_queen_intro(moby);
            }
            break;
        }
        case 3:
            if ((unsigned char)moby->next_seq == 6 && moby->anim_time == 0.0f &&
                (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, 1, 0, scale_ticks(20));
                activate_listed_state_15_mobys_at_raised_positions(moby);
            }
            if (update_alien_queen_first_recovery_camera(moby) != 0) {
                moby->state = 4;
                finish_alien_queen_first_recovery(moby);
                return;
            }
            break;
        case 5:
            if ((unsigned char)moby->next_seq == 6 && moby->anim_time == 0.0f &&
                (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, 1, 0, scale_ticks(20));
                clear_moby_list_state_18(data->list_f4);
            }
            if (update_alien_queen_second_recovery_camera(moby) != 0) {
                moby->state = 6;
                finish_alien_queen_second_recovery(moby);
            }
            break;
        case 4:
            activate_listed_state_15_mobys_at_raised_positions(moby); /* fall through */
        case 6:
            update_alien_queen_orbit_movement(moby);
            if (((unsigned char)moby->state == 4 && check_all_listed_frog_states_fe_fd_or_10(data->unk_F0) != 0) ||
                ((unsigned char)moby->state == 6 && count_active_moby_group_members(data->list_f4, -1) == 0)) {
                moby->state = 8;
                data->timer = scale_ticks(1200);
                if ((unsigned char)moby->next_seq != 3) {
                    MobyBlendAnimation(moby, 3, 0, scale_ticks(20));
                }
            }
            return;
        case 7:
            if (data->phase == 2)
                break;
            moby->state = 8;
            if ((unsigned char)moby->next_seq == 3)
                break;
            MobyBlendAnimation(moby, 3, 0, scale_ticks(20));
            return;
        case 8: {
            float dist = vec_distance_xy(&moby->pos, &target->pos);
            float turn =
                FastDiffRots(moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y));
            SteerAngleWithVelocity_q(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                     &data->unk_E0, g_frame_time_sq_q * DEG(360), g_frame_time_sq_q * DEG(360),
                                     g_frame_time_q * DEG(180));
            if (turn < DEG(45) && alien_queen_attack_range < dist) {
                ApproachValue(&data->unk_E8, alien_queen_walk_speed * g_frame_time_q,
                              alien_queen_movement_acceleration_gp * g_frame_time_sq_q);
            } else if (dist < alien_queen_back_off_range) {
                ApproachValue(&data->unk_E8, -(alien_queen_walk_speed * g_frame_time_q),
                              alien_queen_movement_acceleration_gp * g_frame_time_sq_q);
            } else {
                ApproachValue(&data->unk_E8, 0.0f, g_frame_time_sq_q * 8.0f);
            }
            FastVecSub(v, &target->pos, &moby->pos);
            v[2] = 0.0f;
            vec_scale_to_length(v, v, data->unk_E8);
            FastVecAdd(&moby->pos, &moby->pos, v);
            resolve_point_path_segment_xy_clearance_q(data->path, &moby->pos, 1.0f, &moby->pos);
            if (data->phase == 2) {
                moby->state = 13;
                break;
            }
            if (fast_dec_timer(&data->timer) != 0) {
                data->timer = scale_ticks(360);
                moby->state = 12;
                break;
            }
            if (dist < alien_queen_attack_range && turn < alien_queen_attack_arc * DEG_TO_RAD) {
                moby->state = 9;
                moby->command = 7;
                if ((unsigned char)moby->next_seq != 4) {
                    MobyBlendAnimation(moby, 4, 0, scale_ticks(20));
                    return;
                }
            }
            break;
        }
        case 12:
            update_alien_queen_orbit_movement(moby);
            if (fast_dec_timer(&data->timer) != 0) {
                data->timer = scale_ticks(1200);
                moby->state = 11;
                moby->command = 7;
                if ((unsigned char)moby->next_seq != 6) {
                    MobyBlendAnimation(moby, 6, 0, scale_ticks(20));
                }
            }
            return;
        case 9:
            fast_dec_timer(&data->timer);
            SteerAngleWithVelocity_q(&moby->rot.z, moby->rot.z, &data->unk_E0, g_frame_time_sq_q * DEG(360),
                                     g_frame_time_sq_q * DEG(360), g_frame_time_q * DEG(180));
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = 10;
                if ((unsigned char)moby->next_seq != 5) {
                    MobyBlendAnimation(moby, 5, 0, scale_ticks(20));
                    return;
                }
            }
            break;
        case 10: {
            QueenProbe probe;
            float buf[4];
            fast_dec_timer(&data->timer);
            if (1.0f < get_moby_anim_frame(moby) && get_moby_anim_frame(moby) < 8.0f) {
                v[0] = FastCos(moby->rot.z) * 0.45f;
                v[1] = FastSin(moby->rot.z) * 0.45f;
                v[2] = 0.0f;
                probe.owner = (char *)moby;
                probe.flags = 1;
                probe.scale = 1.0f;
                probe.count = 1;
                probe.dir[0] = FastCos(moby->rot.z);
                probe.dir[1] = FastSin(moby->rot.z);
                probe.dir[2] = 0.0f;
                moby_point_position(moby, 0, buf);
                coll_sphere_mobys_q(buf, 0.5f, 0, moby, &probe);
                moby_point_position(moby, 1, buf);
                coll_sphere_mobys_q(buf, 0.5f, 0, moby, &probe);
                moby_point_position(moby, 2, buf);
                coll_sphere_mobys_q(buf, 0.5f, 0, moby, &probe);
                moby_point_position(moby, 3, buf);
                coll_sphere_mobys_q(buf, 0.5f, 0, moby, &probe);
                moby_point_position(moby, 4, buf);
                coll_sphere_mobys_q(buf, 0.5f, 0, moby, &probe);
                moby_point_position(moby, 5, buf);
                coll_sphere_mobys_q(buf, 1.1f, 0, moby, &probe);
                moby_point_position(moby, 6, buf);
                coll_sphere_mobys_q(buf, 1.1f, 0, moby, &probe);
                return;
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = moby->command;
                if ((unsigned char)moby->next_seq != 1) {
                    MobyBlendAnimation(moby, 1, 0, scale_ticks(20));
                }
            }
            return;
        }
        case 11:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = moby->command;
                if ((unsigned char)moby->next_seq != 1) {
                    MobyBlendAnimation(moby, 1, 0, scale_ticks(20));
                }
            }
            return;
        case 13: {
            char *pos = (unsigned char *)&moby->pos;
            char *home = (unsigned char *)&data->home_x;
            float dist = vec_distance_xy(pos, home);
            float turn = FastDiffRots(moby->rot.z, fast_atan2(data->home_x - moby->pos.x, data->home_y - moby->pos.y));
            SteerAngleWithVelocity_q(&moby->rot.z, fast_atan2(data->home_x - moby->pos.x, data->home_y - moby->pos.y),
                                     &data->unk_E0, g_frame_time_sq_q * DEG(360), g_frame_time_sq_q * DEG(360),
                                     g_frame_time_q * DEG(180));
            if (turn < DEG(45)) {
                FastVecSub(v, home, pos);
                v[2] = 0.0f;
                vec_scale_to_length(v, v, alien_queen_walk_speed * g_frame_time_q);
                FastVecAdd(pos, pos, v);
                resolve_point_path_segment_xy_clearance_q(data->path, pos, 1.0f, pos);
            }
            if (data->phase != 2) {
                moby->state = 7;
                break;
            }
            if (dist < 1.0f) {
                moby->state = 7;
                if ((unsigned char)moby->next_seq != 1) {
                    MobyBlendAnimation(moby, 1, 0, scale_ticks(20));
                    return;
                }
            }
            break;
        }
        case 14: {
            unsigned char *flag;
            menu_item_enabled_19[4] = 1;
            data->hud_value = 0;
            moby->update_dist = 255;
            if (data->hit_state == 2) {
                set_moby_and_links_to_states_4_and_5(level_mobys_q + (data->door_b << 8));
                set_listed_alien_queen_sliders_state_2_and_clear_data_28(data->list_16f);
                moby->flags |= MOBY_HIDDEN;
                moby->state = 15;
                moby->visible = 0;
                moby->collision = 0;
                if ((unsigned char)moby->next_seq != 1) {
                    MobyBlendAnimation(moby, 1, 0, scale_ticks(20));
                    return;
                }
                break;
            }
            if (!(moby->anim_flags & MOBY_ANIM_LOOPED))
                break;
            qcopy(v, &moby->pos);
            v[2] = v[2] + 1.0f;
            spawn_small_gold_explosion(moby, v, -1, 2.0f, 20.0f);
            spawn_moby_break_fragments(moby, 1698, 1, 1699, 3, 6, 2);
            set_moby_and_links_to_states_4_and_5(level_mobys_q + (data->door_b << 8));
            set_listed_alien_queen_sliders_state_2_and_clear_data_28(data->list_16f);
            moby->state = 15;
            if ((unsigned char)moby->next_seq != 1) {
                MobyBlendAnimation(moby, 1, 0, scale_ticks(20));
            }
            moby->collision = 0;
            moby->visible = 0;
            moby->flags |= MOBY_HIDDEN;
            if (data->unk_178 != 0)
                return;
            flag = gSkillPoints;
            if (flag[10] != 0)
                return;
            flag[10] = 1;
            allocate_voice_for_bank_entry(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            return;
        }
        case 15: {
            int i;
            char *m = 0;
            for (i = 0; i < 48; i++) {
                if (l06_post_death_scan_record_gates[i] != 0) {
                    m = l06_post_death_scan_records + i * 160;
                    if (*(short *)(m + 134) == 18) {
                        release_moby_camera_control(m);
                        break;
                    }
                }
            }
            if (level_game_mode_q == 2) {
                set_moby_and_links_to_states_4_and_5(level_mobys_q + (data->door_a << 8));
                DeleteMoby(moby);
            }
            break;
        }
    }
}
