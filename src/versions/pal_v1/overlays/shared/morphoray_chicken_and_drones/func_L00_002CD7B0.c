/* The mobys that run are a linked list here, not a table. */
extern Moby *g_first_active_moby __asm__("D_E1_L00_0015FFA4") MACRO_ADDR;
/* The PAL v1.00 version. The shared one, in src/overlays/shared/morphoray_chicken_and_drones.c, says what it does. */
char *select_ryno_target(float *pos, float *rot, int *skip, float max_yaw, float max_pitch, float max_distance) {
    char *best = 0;
    float best_score = 1e9f;
    Moby *m = g_first_active_moby;
    while (m != 0) {
        if (m->draw_dist != 0) {
            if (skip != 0) {
                int found = 0;
                int k;
                for (k = 0; k < RYNO_SHOTS; k++) {
                    if (skip[k] == (int)m) {
                        found = 1;
                        break;
                    }
                }
                if (found)
                    goto next;
            } else if (m->visible == 0) {
                goto next;
            }
            {
                MobyTargetInfo *info = (MobyTargetInfo *)get_moby_target_info_lvl(m);
                if (info != 0 && !(info->health < 0.0f) && (m->flags & MOBY_IS_TARGET) && m != 0 && m->pclass != 0 &&
                    m->pclass->type == MOBY_TYPE_CREATURE) {
                    float score;
                    Vec4f *target_pos = &m->pos;
                    float distance = vec_distance_xy(pos, target_pos);
                    if (distance < max_distance) {
                        float aim[4];
                        float yaw, pitch, pitch_sq;
                        qcopy(aim, target_pos);
                        aim[2] = aim[2] + (info->aim_height + 0.1f);
                        yaw = fast_atan2(aim[0] - pos[0], aim[1] - pos[1]);
                        yaw = FastDiffRots(rot[2], yaw);
                        score = yaw * yaw;
                        if (score < max_yaw * max_yaw) {
                            pitch = fast_atan2(distance, aim[2] - pos[2]);
                            pitch = FastDiffRots(rot[1], pitch);
                            pitch_sq = pitch * pitch;
                            if (pitch_sq < max_pitch * max_pitch) {
                                if (distance > 5.0f) {
                                    score = score * pitch_sq * distance;
                                    score = score + distance;
                                } else
                                    score = distance / 5.0f;
                                if (score < best_score) {
                                    if (coll_line(pos, aim, 2, (int)m, 0) == 0) {
                                        best_score = score;
                                        best = (char *)m;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    next:
        m = m->next;
    }
    return best;
}
