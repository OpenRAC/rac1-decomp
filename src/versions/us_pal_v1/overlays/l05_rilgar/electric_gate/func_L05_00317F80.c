/* The US and PAL v1.00 version. The shared one, in src/overlays/l05_rilgar/electric_gate.c, says what it does. */
void hoverboard_girl_update(Moby *moby) {
    HoverboardGirlVars *vars = (HoverboardGirlVars *)moby->pvars;
    Vec4 target_position;
    Vec4 head_position;
    Vec4 direction;
    int animation;
    int look_enabled;
    float rotation_step;
    float rotation_limit;
    float heading;
    float yaw;
    float pitch;
    float delta;

    update_hoverboard_girl_cutscene_instances(moby);
    switch (moby->state) {
        case RACE_GIRL_SETS_UP:
            if (moby->next_seq != RACE_GIRL_ANIM_STANDS) {
                MobyBlendAnimation(moby, RACE_GIRL_ANIM_STANDS, 0, scale_ticks(20));
            }
            moby->pos.z = probe_ground_height(&moby->pos, 0, 0.5f);
            if ((*(AridiaTalks *)global_map_points).aridia_talk.state == MAP_POINT_NOTHING_YET ||
                (*(AridiaTalks *)global_map_points).aridia_zoomerator_talk.state == MAP_POINT_NOTHING_YET) {
                DialogStep **entries = rilgar_dialogue_step_lists;
                int entry = ((int (*)(Moby *))get_moby_map_point)(moby);
                entries[entry]->scene = 13; /* another first scene */
            }
            vars->dialog.name = race_girl_dialogue_name;
            moby->state = RACE_GIRL_WAITS;
            DialogRequest_Init(moby, &vars->dialog);
            init_moby_height_range(moby);
            break;
        case RACE_GIRL_WAITS: {
            if (Npc_TryStartDialog(moby, &vars->dialog) != 0) {
                set_hero_in_front_of_moby_after_scene(2.0f, moby);
                moby->state = RACE_GIRL_TALKS;
            }
            if (vars->dialog.step == RACE_GIRL_STARTS_RACE) {
                vars->dialog.last_step = vars->dialog.step;
                vars->dialog.step = RACE_GIRL_OFFERS_RACE;
                vars->dialog.step_since = rilgar_frame_count;
                moby->command = 0;
                place_hero(&rilgar_race_places[0], &rilgar_race_places[1], HERO_STATE_IDLE, 1);
                qcopy(&((Vec4 *)(g_hero.saved_pos_rot))[0], &rilgar_race_places[2]);
                qcopy(&((Vec4 *)(g_hero.saved_pos_rot))[1], &rilgar_race_places[3]);
                request_music_track(2, 6); /* of the race */
            }
        }
            if (moby->command == RACE_WON) {
                place_hero(&rilgar_race_places[2], &rilgar_race_places[3], HERO_STATE_IDLE, 1);
                request_music_track(0, 8);
                if (((unsigned char *)VIA_BASE(gSpecialItems))[SPECIAL_ITEM_ZOOMERATOR] == 0) {
                    vars->dialog.last_step = vars->dialog.step;
                    vars->dialog.step = RACE_GIRL_GIVES_PRIZE;
                    vars->dialog.step_since = rilgar_frame_count;
                    vars->dialog.starts_itself = 1;
                }
                moby->command = 0;
            }
            if (moby->command == RACE_ENDED) {
                request_music_track(0, 8);
                place_hero(&rilgar_race_places[2], &rilgar_race_places[3], HERO_STATE_IDLE, 1);
                moby->command = 0;
            }
            if (moby->command == RACE_AGAIN) {
#if !defined(VERSION_US)
                request_music_track(0, 8);
#endif
                moby->command = 0;
                place_hero(&rilgar_race_places[0], &rilgar_race_places[1], HERO_STATE_IDLE, 1);
                qcopy(&((Vec4 *)(g_hero.saved_pos_rot))[0], &rilgar_race_places[2]);
                qcopy(&((Vec4 *)(g_hero.saved_pos_rot))[1], &rilgar_race_places[3]);
            }
            if ((moby->next_seq == RACE_GIRL_ANIM_STANDS || moby->next_seq == 2) && fast_dec_timer(&vars->idle_timer)) {
                vars->idle_timer = truncate_float_to_s32_r(scale_frames(random_float_between(1200.0f, 2400.0f)));
                if (moby->next_seq != RACE_GIRL_ANIM_FIDGETS) {
                    MobyBlendAnimation(moby, RACE_GIRL_ANIM_FIDGETS, 0, scale_ticks(10));
                }
            } else if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                animation = random_integer_below(2) != 0 ? 0 : 2;
                if (moby->next_seq != animation) {
                    MobyBlendAnimation(moby, animation, 0, scale_ticks(10));
                }
            }
            break;
        case RACE_GIRL_TALKS:
            if (rilgar_game_mode != GAME_MODE_CUTSCENE) {
                moby->state = RACE_GIRL_WAITS;
                if (vars->dialog.last_step == RACE_GIRL_GIVES_PRIZE) {
                    ((unsigned char *)VIA_BASE(gSpecialItems))[SPECIAL_ITEM_ZOOMERATOR] = 1;
                    queue_dialogue_message(TEXT_WON_ZOOMERATOR, scale_ticks(300));
#if !defined(VERSION_US)
                    if (((unsigned char *)VIA_BASE(gSkillPoints))[SKILL_POINT_RILGAR_RACE] != 0) {
                        Moby_PlayCommonSound(1, 0, 0);
                        queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                    }
#endif
                    memcard_Save(0, -1);
                }
            }
            break;
        default:
            if (moby->command != 0) {
                place_hero(&rilgar_race_places[2], &rilgar_race_places[3], HERO_STATE_IDLE, 1);
                moby->command = 0;
            }
            break;
    }

    rotation_step = 0.02f;
    rotation_limit = 0.3f;
    look_enabled = 0;
    if (moby->next_seq == RACE_GIRL_ANIM_STANDS || moby->next_seq == 2) {
        look_enabled = 1;
        if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 8.0f &&
            FastDiffRots(moby->rot.z, fast_atan2(g_hero.motion.body_center.f[0] - moby->pos.x,
                                                 g_hero.motion.body_center.f[1] - moby->pos.y)) < DEG(90)) {
            if (FastVecLength(&g_hero.motion.displacement) > 0.01f) {
                vars->hero_look_timer = scale_ticks(120);
            } else {
                fast_dec_timer(&vars->hero_look_timer);
            }
        } else if (vars->hero_look_timer != 0) {
            vars->hero_look_timer = 0;
            qcopy(&vars->look_target, &g_hero.motion.body_center);
        }
        if (fast_dec_timer(&vars->random_look_timer)) {
            vars->random_look_timer = truncate_float_to_s32_r(scale_frames(random_float_between(180.0f, 300.0f)));
            heading = FastAddRots(moby->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
            pitch = random_float_between(0.0f, 30.0f) * DEG_TO_RAD;
            BuildSphericalOffset(&vars->look_target, 6.0f, heading, pitch);
            FastVecAdd(&vars->look_target, &vars->look_target, &moby->pos);
        }
        if (vars->hero_look_timer != 0) {
            qcopy(&target_position, &g_hero.motion.body_center);
            rotation_step = 0.03f;
            rotation_limit = 0.3f;
        } else {
            qcopy(&target_position, &vars->look_target);
        }
    }
    if (look_enabled) {
        qcopy(&head_position, &moby->pos);
        head_position.f[2] += 1.0f;
        FastVecSub(&direction, &target_position, &head_position);
        yaw = FastSubRots(fast_atan2(direction.f[0], direction.f[1]), moby->rot.z);
        pitch = -fast_atan2(vector_length_xy(&direction), direction.f[2]);
        if (yaw > DEG(90))
            yaw = DEG(90);
        else if (yaw < -DEG(90))
            yaw = -DEG(90);
        if (pitch > DEG(30))
            pitch = DEG(30);
        else if (pitch < -DEG(30))
            pitch = -DEG(30);
        vars->joints[0].pitch = pitch;
        vars->joints[0].yaw = yaw * 0.6f;
        vars->joints[1].yaw = yaw * 0.4f;
    }

    /* A high jump in front of her adds one, crouching takes one away every 10 frames. */
    if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 15.0f &&
        FastDiffRots(moby->rot.z, fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x,
                                             g_hero.motion.pos.f[1] - moby->pos.y)) < DEG(70)) {
        if (g_hero.state.current == HERO_STATE_HIGH_JUMP && g_hero.state_timer == 15) {
            vars->growth_count++;
            if (vars->growth_count > 20)
                vars->growth_count = 20;
            g_breast_growth_count = vars->growth_count;
        }
        if (g_hero.state.current == HERO_STATE_CROUCH && scale_ticks(20) < g_hero.state_timer &&
            rilgar_frame_count % 10 == 0) {
            vars->growth_count--;
            if (vars->growth_count < 0)
                vars->growth_count = 0;
            g_breast_growth_count = vars->growth_count;
        }
    }
    if (rilgar_game_mode != GAME_MODE_CUTSCENE) {
        update_hoverboard_girl_boobs_animation(moby, vars);
        if ((gCheats[CHEAT_BIG_HEAD_NPCS]) != 0)
            vars->joints[0].scale = 2.75f;
        update_joint_turn(moby, &vars->joints[0], 0, rotation_step * g_frame_scale_sq,
                          rotation_limit * g_frame_scale_sq);
        {
            float fs = g_frame_scale_sq;
            update_joint_turn(moby, &vars->joints[1], 1, rotation_step * fs, rotation_limit * fs);
        }
    }
}
