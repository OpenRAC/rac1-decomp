/* The PAL v1.00 version. The shared one, in src/overlays/l17_fleet/robot_dog_and_shuttle.c, says what it does. */
void shuttle_1448_update(Moby *m) {
    Vars1448 *v = ((Vars1448 *)m->pvars);
    float old_pos[4];
    float old_rot[4];
    float delta[4];
    float b[4];
    float rot[4];
    float a[4];
    int t;
    int idx;
    char *p;
    struct Hero *pl;

    qcopy(old_pos, (char *)m + 16);
    qcopy(old_rot, (char *)m + 64);
    m->scale = *(float *)(*(char **)((char *)m + 36) + 36) * shuttle_scale_near;
    switch (m->state) {
        case 0:
            if (l17_save_id_collection_state.collected[(short)m->save_id] != 0 ||
                (*(int *)(level_moby_killed + (((short)m->save_id >> 5) * 4 + (g_current_level_index_m << 8))) >>
                 (m->save_id & 0x1F)) &
                    1) {
                v->sel = 0;
                v->dir = 0;
                v->side = 0;
            }
            m->update_dist = 255;
            m->draw_dist = 128;
            *(long *)((char *)m + 56) = *(long *)(*(char **)&g_hero.moby + 56);
            m->state = 1;
            if (m->next_seq != 2) {
                MobyBlendAnimation(m, 2, 0, 0);
            }
            {
                int base = (int)fleet_camera_points;
                v->sel = 1;
                v->side = 1;
                v->dir = 1;
                *(u128_2F3450 *)((char *)m + 16) = *(u128_2F3450 *)((v->cam[1] << 7) + base + 48);
                *(u128_2F3450 *)((char *)m + 64) = *(u128_2F3450 *)((v->cam[1] << 7) + base + 112);
            }
            break;
        case 1:
            if (m->next_seq == 2 && (m->anim_flags & MOBY_ANIM_LOOPED) && v->sfx == 0) {
                Moby_PlaySound(1, 0, (int)m);
                v->sfx = 0;
            }
            pl = &g_hero;
            if (*(unsigned char **)&pl->ground_moby == m && pl->air_frames.s == 0) {
                update_shuttle_help_message(m);
                if ((pad0_pressed & PAD_TRIANGLE) && fleet_shown_help_message == 10) {
                    int s = v->dir;
                    if (s >= 0) {
                        v->go = 1;
                        switch (s) {
                            case 0: {
                                float x = shuttle_scale_near;
                                float y = shuttle_scale_far;
                                v->sel = 1;
                                v->f9C = x;
                                v->fA0 = y;
                                v->side = 0;
                                break;
                            }
                            case 1: {
                                float x = shuttle_scale_far;
                                float y = shuttle_scale_near;
                                v->side = s;
                                v->f9C = x;
                                v->fA0 = y;
                                v->sel = 0;
                                break;
                            }
                        }
                    }
                }
            }
            if (v->go != 0) {
                v->go = 0;
                remove_help_message_for_selector(10);
                m->state = 2;
                Moby_PlaySound(2, 0, (int)m);
                if (m->next_seq != 0) {
                    MobyBlendAnimation(m, 0, 0, 0);
                }
                FadeToBlack(scale_ticks(10));
                v->w88 = 0;
                idx = v->side;
                qcopy(a, ((char **)fleet_paths)[v->a[idx]] + 16);
                qcopy(b, ((char **)fleet_paths)[v->b[idx]] + 16);
                clear_u64_value(rot);
                rot[2] = fast_atan2(b[0] - a[0], b[1] - a[1]);
                rot[1] = -fast_atan2(vec_distance_xy(a, b), b[2] - a[2]);
                jet_mount(a, rot, 2, scale_ticks(300), 0);
                set_selected_object_float_triplets(0.001f, 1.0f, 1.0f, 0.001f, 1.0f, 1.0f);
                set_camera_position(a);
                set_camera_rotation(rot);
                place_hero(fleet_camera_points + (v->cut << 7) + 48, fleet_camera_points + (v->cut << 7) + 112,
                           HERO_STATE_STAND_STILL, 0);
            } else if (l17_save_id_collection_state.collected[(short)m->save_id] != 0 ||
                       (*(int *)(level_moby_killed + (((short)m->save_id >> 5) * 4 + (g_current_level_index_m << 8))) >>
                        (m->save_id & 0x1F)) &
                           1) {
                float d = vec_distance_xy(&g_hero.motion.pos, fleet_camera_points + (v->cam[v->sel] << 7) + 48);
                if (vec_distance_xy(&g_hero.motion.pos, fleet_camera_points + (v->cam[v->sel ^ 1] << 7) + 48) < d) {
                    int base;
                    int ofs;
                    t = v->sel ^ 1;
                    v->dir ^= 1;
                    v->side ^= 1;
                    v->sel = t;
                    base = (int)fleet_camera_points;
                    ofs = v->cam[t] << 7;
                    qcopy((char *)m + 16, (char *)(ofs + base + 48));
                    qcopy((char *)m + 64, (char *)(ofs + base + 112));
                    euler_rotation_basis((char *)m + 192, (char *)m + 64);
                    m->scale = *(float *)(*(char **)((char *)m + 36) + 36);
                }
            }
            break;
        case 2:
            if (update_shuttle_travel_and_camera(m, v->side)) {
                int ofs;
                int base;
                m->state = 3;
                v->wA4 = 0;
                ofs = v->cam[v->sel] << 7;
                base = (int)fleet_camera_points;
                qcopy((char *)m + 16, (char *)(ofs + base + 48));
                qcopy((char *)m + 64, (char *)(ofs + base + 112));
                euler_rotation_basis((char *)m + 192, (char *)m + 64);
                m->scale = *(float *)(*(char **)((char *)m + 36) + 36);
                qcopy(b, (char *)m + 16);
                vec_scale_to_length(a, (char *)m + 192, -2.0f);
                FastVecAdd(a, a, (char *)m + 224);
                FastVecAdd(b, b, a);
                clear_u64_value(rot);
                rot[2] = FastAddRots(m->rot.z, DEG(180));
                place_hero(b, rot, HERO_STATE_IDLE, 0);
                jet_end_mount(0);
                *(int *)(level_moby_killed + (((short)m->save_id >> 5) * 4 + (g_current_level_index_m << 8))) |=
                    1 << (m->save_id & 0x1F);
                shuttle_travel_completion_bits[(short)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
            }
            break;
        case 3:
            m->state = 1;
            if (m->next_seq != 2) {
                MobyBlendAnimation(m, 2, 0, scale_ticks(30));
            }
            Moby_PlaySound(0, 0, (int)m);
            v->sfx = 1;
            break;
    }
    FastVecSub(delta, (char *)m + 16, old_pos);
    get_moby_ride_from_poses(v->area, delta, old_rot, (char *)m + 64);
}
