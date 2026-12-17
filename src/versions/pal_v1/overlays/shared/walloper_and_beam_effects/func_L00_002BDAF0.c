/* The PAL v1.00 version. The shared one, in src/overlays/shared/walloper_and_beam_effects.c, says what it does. */
void morphoray_update(Moby *m) {
    Vec4A way;
    Vec4A v[3];
    Vec4A view[4];
    MorphorayVars *vars;
    int put_away;
    int ready;
    Moby *target;
    int now;

    put_away = 0;
    if (g_hero.items[0].state == 3) {
        put_away = 1;
    }
    vars = (MorphorayVars *)m->pvars;
    if (m->state == MORPHORAY_STARTS) {
        m->state = MORPHORAY_READY;
        morphoray_light_slot = -1;
        morphoray_beam_voice = -1;
        morphoray_light_fade_timer = 0;
    }
    ready = 1;
    if (m->prev_seq == 0 && compute_interpolated_record_value(m) < 6.0f) {
        ready = 0;
    }
    FastDecTimer(&vars->shot_timer);
    if ((((unsigned int)g_hero.state.control_mode < 2 || g_hero.state.control_mode == HERO_MODE_CROUCH ||
          g_hero.state.control_mode == HERO_MODE_JUMP || g_hero.state.control_mode == HERO_MODE_LAND)) &&
        (pad_held[0] & g_hero.items[0].button_mask) != 0 && !put_away && ready) {
        if (g_hero.item_anim_active == 0) {
            start_equipped_item_animation();
        }
        if (vars->counted == 0) {
            vars->counted = 1;
            COUNT_USE(((UsageTable *)item_usage)->item[ITEM_MORPH_O_RAY])
        }
        if (vars->shot_timer == 0) {
            vars->shot_timer = scale_ticks(15);
        }
        moby_point_position(m, 0, vars);
        if (g_hero.state.current == HERO_STATE_LOOK) {
            HeroEnterMoveState(HERO_STATE_LOOK_RELEASE_WAIT, 1);
        }
        *(VecQuad *)&way = 0;
        if (g_hero.state.current == HERO_STATE_LOOK_RELEASE_WAIT && (g_hero.moby->flags & MOBY_HIDDEN)) {
            /* they look through the eyes of the hero */
            copy_matrix3x4(v, &gCameraLvl);
            matrix_from_basis_rows(view, v);
            way.z = 1.0f;
            transform_vector(&way, &way, view);
        } else if (g_hero.item_near_wall == 1) {
            FastVecScale(&way, &m->rot_row1, -1.0f);
        } else {
            way.x = 1.0f;
            transform_vector_by_basis(&way, &way, g_hero.basis[0].f);
        }
        vars->yaw = fast_atan2(way.x, way.y);
        vars->pitch = fast_atan2(vector_length_xy(&way), way.z);
        *(VecQuad *)&v[0] = *(VecQuad *)&vars->start;
        target = select_morphoray_target_and_adjust_aim(m, (float *)&v[0], &vars->yaw, &vars->pitch);
        fast_dec_timer(&vars->target_wait);
        if (vars->target != 0) {
            if (vars->target->state == 254) {
                vars->target = 0;
                vars->target_wait = 0;
            } else if (vars->target->state == 253) {
                vars->target = 0;
                vars->target_wait = 0;
            }
        }
        if (target != 0 || vars->target_wait != 0) {
            if (target != 0) {
                MobyTargetInfo *info = (MobyTargetInfo *)get_moby_target_info_lvl(target);
                if (target != vars->target && vars->target_wait == 0) {
                    vars->target = target;
                    vars->full_health = IntToFloat(info->kind);
                    vars->health_left = info->health;
                    vars->target_wait = scale_ticks(30);
                    if (vars->full_health <= 1.0f) {
                        vars->health_left = 0.0f;
                    }
                    vars->meter =
                        show_hud_element_v(HUD_SLOT_AIR, HUD_ICON_MORPHORAY_METER, init_hud_bubbles, update_hud_bubbles,
                                           draw_morphoray_hud_meter, &morphoray_meter, METER_FULL);
                }
            }
            {
                float strength = IntToFloat(hero_globals_base[2]) * 0.33f + 1.0f; /* the gold one */
                float left = vars->health_left - morphoray_drain_rate * g_frame_time * strength;
                vars->health_left = left;
                if (left < 0.0f) {
                    vars->health_left = 0.0f;
                }
            }
            morphoray_meter =
                METER_FULL - truncate_float_to_s32(vars->health_left * (float)METER_FULL / vars->full_health);
        }
        if (vars->target != 0 && vars->health_left <= 0.0f) {
            if (g_current_level_index == LEVEL_RILGAR && vars->target->oclass == MOBY_CLASS_EXTERMITANK &&
                ((SkillPoints *)gSkillPoints)->done[SKILL_POINT_CHICKEN_TANK] == 0) {
                ((SkillPoints *)gSkillPoints)->done[SKILL_POINT_CHICKEN_TANK] = 1;
                allocate_voice_for_bank_entry(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
            spawn_morphoray_chicken(vars->target);
            vars->target = 0;
        }
        update_morphoray_beam(m);
        if (morphoray_light_slot == -1) {
            morphoray_light_slot = allocate_packed_color_point_light_slot((float *)&m->pos, 7.5f, 0.0f, 0x207F7F);
        }
        if (morphoray_light_slot >= 0) {
            morphoray_light_fade_timer = scale_ticks(20);
            vec_scale_to_length(&v[0], &m->rot_row1, -0.5f);
            FastVecAdd(&v[1], vars, &v[0]);
            level_point_lights[morphoray_light_slot].pos.x = v[1].x;
            level_point_lights[morphoray_light_slot].pos.y = v[1].y;
            level_point_lights[morphoray_light_slot].pos.z = v[1].z;
            level_point_lights[morphoray_light_slot].pos.w = 7.5f;
        }
        if (voice_is_playing(m, morphoray_beam_voice) == 0) {
            morphoray_beam_voice = Moby_PlaySound_v(0, 4, m);
        }
    } else {
        vars->target = 0;
        vars->counted = 0;
        vars->target_wait = 0;
        if (vars->meter != -1) {
            remove_hud_item(vars->meter);
            vars->meter = -1;
        }
        morphoray_beam_is_new_gp = 1;
        if (morphoray_light_slot >= 0) {
            float bright;
            vec_scale_to_length(&way, &m->rot_row1, -0.5f);
            FastVecAdd(&v[0], vars, &way);
            level_point_lights[morphoray_light_slot].pos.x = v[0].x;
            level_point_lights[morphoray_light_slot].pos.y = v[0].y;
            level_point_lights[morphoray_light_slot].pos.z = v[0].z;
            level_point_lights[morphoray_light_slot].pos.w = 7.5f;
            bright = IntToFloat(morphoray_light_fade_timer) * 0.05f;
            level_point_lights[morphoray_light_slot].red = bright;
            level_point_lights[morphoray_light_slot].green = bright;
            level_point_lights[morphoray_light_slot].blue = bright * 0.25f;
            if (fast_dec_timer(&morphoray_light_fade_timer) != 0) {
                release_point_light_slot(morphoray_light_slot);
                morphoray_light_slot = -1;
            }
        }
        if (morphoray_light_slot >= 0 && morphoray_light_fade_timer == 0) {
            release_point_light_slot(morphoray_light_slot);
            morphoray_light_slot = -1;
        }
        if (morphoray_beam_voice >= 0) {
            if (morphoray_beam_voice != -1 && VOICE_ROW(morphoray_beam_voice)->owner == m &&
                VOICE_ROW(morphoray_beam_voice)->state != 0) {
                Sound_StopSlot(morphoray_beam_voice);
            }
            morphoray_beam_voice = -1;
        }
        cancel_hero_item_animation();
    }
    if (put_away && morphoray_light_slot >= 0) {
        release_point_light_slot(morphoray_light_slot);
        morphoray_light_slot = -1;
    }
}
