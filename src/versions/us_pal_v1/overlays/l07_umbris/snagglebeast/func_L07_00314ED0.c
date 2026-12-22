/* The US and PAL v1.00 version. The shared one, in src/overlays/l07_umbris/snagglebeast.c, says what it does. */
int update_snagglebeast_chase_movement(Moby *m, SnagglebeastVars *vars, void *goal, float *next, float near) {
    float v[4];
    char *mp = (char *)&m->pos;
    float d = vec_distance_xy(mp, goal);
    int r = WALK_ARRIVED;
    LevelPath *path = UMBRIS_PATH(vars->chase_path);
    if (near < d) {
        r = ClassifyTargetInCone(m, &vars->walk, next, &vars->move);
        if (r == WALK_BLOCKED) {
            int i = select_point_index_by_distance(mp, path, 0.0f);
            FastVecSub(v, &path->points[i], mp);
            clamp_vec_length(v, v, vars->walk.max_speed);
            FastVecAdd(mp, mp, v);
        }
    } else {
        Hero *g = &g_hero;
        float h;
        float dx = g->motion.pos.f[0] - m->pos.x;
        float dy = g->motion.pos.f[1] - m->pos.y;
        h = fast_atan2(dx, dy);
        MobySpringTurn_v(m, h, &vars->turn_vel, g_frame_time_sq * DEG(120), g_frame_time_sq * DEG(40),
                         g_frame_time * DEG(120));
    }
    if ((umbris_frame_count & 3) == 3) {
        char *mp2 = (char *)&m->pos;
        if (probe_vertical_ground_collision(mp2, (int)m, 0, 0.1f, 1.0f)) {
            CollisionHit *t = &umbris_coll_hit;
            Moby *q = (Moby *)t->moby;
            if (q != 0 && t->surface > 0 && q->oclass == BRIDGE_PLATE_CLASS && q->command == PLATE_NO_COMMAND) {
                if (((BridgePlateVars *)q->pvars)->is_middle != 0) {
                    FastVecSub(v, &q->pos, mp2);
                    v[2] = 0;
                    FastVecScale(v, v, 0.5f);
                    FastVecAdd(mp2, mp2, v);
                }
                ((Moby *)t->moby)->command = PLATE_IS_LOADED;
            }
        }
    }
    return r;
}
