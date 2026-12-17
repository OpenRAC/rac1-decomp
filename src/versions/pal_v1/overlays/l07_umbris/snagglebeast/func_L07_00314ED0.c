/* The PAL v1.00 version. The shared one, in src/overlays/l07_umbris/snagglebeast.c, says what it does. */
int update_snagglebeast_chase_movement(Moby *m, char *a, void *p6, float *p7, float thr) {
    float v[4];
    char *mp = (char *)&m->pos;
    float d = vec_distance_xy(mp, p6);
    int r = 4;
    char *tbl = umbris_paths[*(int *)(a + 656)];
    if (thr < d) {
        r = ClassifyTargetInCone(m, a + 112, p7, a + 256);
        if (r == 2) {
            int i = select_point_index_by_distance(mp, tbl, 0.0f);
            FastVecSub(v, tbl + (i * 16 + 16), mp);
            clamp_vec_length(v, v, *(float *)(a + 148));
            FastVecAdd(mp, mp, v);
        }
    } else {
        Hero *g = (Hero *)g_hero;
        float h;
        float dx = g->motion.pos.f[0] - m->pos.x;
        float dy = g->motion.pos.f[1] - m->pos.y;
        h = fast_atan2(dx, dy);
        MobySpringTurn_v(m, h, (float *)(a + 360), g_frame_time_sq * DEG(120), g_frame_time_sq * DEG(40),
                         g_frame_time * DEG(120));
    }
    if ((umbris_frame_count & 3) == 3) {
        char *mp2 = (char *)&m->pos;
        if (probe_vertical_ground_collision(mp2, (int)m, 0, 0.1f, 1.0f)) {
            int *t = umbris_coll_hit;
            Moby *q = (Moby *)(*(unsigned char **)(t + 6));
            if (q != 0 && t[7] > 0 && q->oclass == 1069 && q->command == 0) {
                if (((struct SnagglebeastVars *)q->pvars)->unk_BE != 0) {
                    FastVecSub(v, &q->pos, mp2);
                    v[2] = 0;
                    FastVecScale(v, v, 0.5f);
                    FastVecAdd(mp2, mp2, v);
                }
                (*(unsigned char **)(t + 6))[188] = 1;
            }
        }
    }
    return r;
}
