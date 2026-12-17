/* The PAL v1.00 version. The shared one, in src/overlays/l04_eudora/snow_plow_and_woodcut_bot.c, says what it does. */
void lieutenant_update(Moby *m) {
    struct LieutenantUpdateVars *data = ((char *)m->pvars);
    float a[4];
    float b[4];
    int g;
    int c;
    if (m->visible != 0) {
        if (fast_vec_dist(&m->pos, eudora_camera_pos) < 30.0f) {
            set_ground_height_band(m);
            m->shadow_range = 24;
        }
    }
    attach_big_head_cheat_manipulator_to_matching_moby(m);
    switch (m->state) {
        case 0:
            c = m->mission;
            g = g_current_level_index;
            if (saved_mission_state[c + (g << 4)] == 255)
                goto done;
            m->state = 1;
            DialogRequest_Init(m, data);
            break;
        case 1:
            if (is_point_in_cuboid(&g_hero.motion.pos, data->unk_140) != 0) {
                data->unk_0C = 255.0f;
            } else {
                data->unk_0C = 1.0f;
            }
            if (Npc_TryStartDialog(m, data) != 0) {
                m->state = 2;
            }
            break;
        case 2:
            if (data->unk_04 == 2) {
                unlock_planet(6);
                jet_clear_persistent(m->mission);
                vec_scale_to_length(a, &m->rot_row0, 2.0f);
                FastVecAdd(a, a, &m->pos);
                qcopy(b, &m->rot);
                b[2] = FastAddRots(b[2], 3.14159f);
                qcopy(eudora_lieutenant_respawn_point, a);
                qcopy(eudora_lieutenant_respawn_point + 16, b);
                *(short *)(eudora_lieutenant_respawn_point + 0x36) = 1;
                memcard_Save(0, -1);
            done:
                m->state = 3;
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                m->collision = 0;
            } else if (*(int *)&eudora_game_mode != 2) {
                Npc_TryStartDialog(m, data);
            }
            break;
        case 3:
            m->collision = 0;
            m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            break;
    }
}
