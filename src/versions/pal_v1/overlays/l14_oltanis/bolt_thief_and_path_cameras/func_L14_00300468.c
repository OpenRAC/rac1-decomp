extern char D_E1_L14_00161FA8[]; /* his name in this version */
/* The PAL v1.00 version: the shared one with another string, in src/overlays/l14_oltanis/bolt_thief_and_path_cameras.c,
   which says what it does. */
void sam_update(Moby *m) {
    SamVars *vars = (SamVars *)m->pvars;
    attach_big_head_cheat_manipulator_to_matching_moby(m);
    switch (m->state) {
        case SAM_STARTS: {
            unsigned short save_id;
            if (gemlik_available[2] != 0 ||
                oltanis_collected_flags_base.collected[(short)(save_id = m->save_id)] != 0 ||
                (KILLED_BITS(save_id) >> (save_id & 0x1F)) & 1 || vars->checkpoint_cuboid == -1 ||
                vars->after_cuboid == -1) {
                DeleteMoby(m);
                return;
            }
            vars->dialog.name = D_E1_L14_00161FA8;
            DialogRequest_Init(m, &vars->dialog);
            m->state = SAM_WAITS;
            vars->dialog.starts_itself = 1;
            break;
        }
        case SAM_WAITS:
            if (vars->dialog.starts_itself == 1 && is_point_in_cuboid(&g_hero.motion.pos, vars->near_cuboid) != 0) {
                if (MISSION_STATE(m->mission) != MISSION_DONE) {
                    LevelCuboid *place;
                    mission_set_done((unsigned char)m->mission);
                    place = &l14_cuboids[vars->checkpoint_cuboid];
                    set_checkpoint(&place->pos, &place->rot);
                }
                vars->dialog.range = 255.0f; /* the first talk starts from anywhere */
            } else {
                vars->dialog.range = 3.0f;
            }
            if (Npc_TryStartDialog(m, &vars->dialog) != 0) {
                CutsceneState *scene = &oltanis_cutscene_state;
                LevelCuboid *place = &l14_cuboids[vars->after_cuboid];
                scene->moves_hero = 1;
                qcopy(&scene->hero_pos, &place->pos);
                clear_u64_value(&scene->hero_rot);
                scene->hero_rot.f[2] = place->rot.f[2];
                m->state = SAM_TALKS;
            }
            break;
        case SAM_TALKS:
            if (oltanis_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            m->state = SAM_WAITS;
            if (vars->dialog.last_step != SAM_GAVE_INFOBOT) {
                break;
            }
            unlock_planet(LEVEL_QUARTU);
            queue_planet_unlock_message(LEVEL_QUARTU);
            KILLED_BITS(m->save_id) |= 1 << (m->save_id & 0x1F);
            oltanis_moby_killed_bits[(short)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
            memcard_Save(0, -1);
            /* fall through */
        case SAM_GOES:
            DeleteMoby(m);
            return;
    }
    {
        float target[4];
        float rate = 0.02f;
        float max_rate = 0.3f;
        int looks = 0;
        if (m->next_seq == 0) {
            char *hero_place = &g_hero.motion.pos;
            Hero *hero;
            looks = 1;
            if (vec_distance_xy(&m->pos, hero_place) < 8.0f &&
                FastDiffRots(m->rot.z,
                             fast_atan2((hero = (Hero *)(hero_place - 128))->motion.body_center.f[0] - m->pos.x,
                                        hero->motion.body_center.f[1] - m->pos.y)) < DEG(90)) {
                if (0.01f < FastVecLength(&g_hero.motion.displacement)) {
                    vars->moving_timer = scale_ticks(120);
                } else {
                    fast_dec_timer(&vars->moving_timer);
                }
            } else if (vars->moving_timer != 0) {
                vars->moving_timer = 0;
                qcopy(&vars->look_place, &g_hero.motion.body_center);
            }
            if (fast_dec_timer(&vars->look_timer) != 0) {
                float yaw;
                float pitch;
                float ticks = random_float_between(180.0f, 300.0f);
                vars->look_timer = truncate_float_to_s32(scale_by_frame_scale_sq(ticks));
                yaw = FastAddRots(m->rot.z, random_float_between(-90.0f, 90.0f) * DEG_TO_RAD);
                pitch = random_float_between(0.0f, 30.0f) * DEG_TO_RAD;
                BuildSphericalOffset(&vars->look_place, 6.0f, yaw, pitch);
                FastVecAdd(&vars->look_place, &vars->look_place, &m->pos);
            }
            if (vars->moving_timer != 0) {
                qcopy(target, &g_hero.motion.body_center);
                rate = 0.04f;
                max_rate = 0.3f;
            } else {
                qcopy(target, &vars->look_place);
            }
        }
        if (looks != 0) {
            float eye[4];
            float to_target[4];
            float yaw;
            float pitch;
            qcopy(eye, &m->pos);
            eye[2] = eye[2] + 1.0f;
            FastVecSub(to_target, target, eye);
            yaw = FastSubRots(fast_atan2(to_target[0], to_target[1]), m->rot.z);
            pitch = -fast_atan2(vector_length_xy(to_target), to_target[2]);
            if (yaw > DEG(90)) {
                yaw = DEG(90);
            } else if (yaw < -DEG(90)) {
                yaw = -DEG(90);
            }
            if (pitch > DEG(30)) {
                pitch = DEG(30);
            } else if (pitch < -DEG(30)) {
                pitch = -DEG(30);
            }
            vars->head.pitch = pitch;
            vars->head.yaw = yaw * 0.6f;
            vars->waist.yaw = yaw * 0.4f;
        }
        if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
            vars->head.scale = 2.75f;
        }
        update_joint_turn(m, &vars->head, 0, rate * g_frame_scale_sq, max_rate * g_frame_scale_sq);
        update_joint_turn(m, &vars->waist, 1, rate * g_frame_scale_sq, max_rate * g_frame_scale_sq);
    }
}
