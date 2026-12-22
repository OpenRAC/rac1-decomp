/* In how many frames the hero lands. a: how many frames ahead to look for ground, and the answer when there is none.
   b: the gravity per frame. c: the height of the ground, or -1 to look for it; with gravity that is not down it
   always looks. Ground steeper than 50 degrees does not count, but only while gravity is straight down. Solves
   height + speed * n - b * (n * n - n) / 2 = ground; the ray goes to n * n + n. The body of
   predict_hero_trajectory_intercept_time, for every level: see hero_features.h. */
    f32 t[4];
    Vec4 v;
    Vec4 t1;
    Vec4 v2;
    f32 o[6];
    f32 x, y, z;

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            if (c < 0.0f) {
                FastVecScale(t, &g_hero.motion.velocity, a);
                t[2] -= ((a * a + a) * 0.5f) * b;
                FastVecAdd(t, t, &g_hero.motion.pos);
                v.q = g_hero.motion.pos.q;
                clip_negative_segment_endpoint_xyz(&v, t);
                qcopy(&v, &g_hero.motion.pos);
                if (coll_line(&v, t, COLL_SOLID | COLL_GROUND(HERO_LIQUID_GROUND), 0, 0) != 0) {
                    if (compute_gravity_relative_vector_inclination(coll_hit_result.normal.f) <= DEG(50)) {
                        c = coll_hit_result.point.f[2]; /* the z of the point that was hit */
                    }
                }
            }
            if (c > 0.0f) {
                if (solve_quadratic_equation(&o[0], &o[1], b * -0.5f, g_hero.motion.velocity.f[2] - b * -0.5f,
                                             g_hero.motion.pos.f[2] - c) > 0 &&
                    o[0] > 0.0f) {
                    return o[0];
                }
            }
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
            qcopy(&v, &g_hero.ground_normal);
            vec_scale_to_length(&v, &v, b);
            FastVecScale(&v, &v, -1.0f);
            FastVecScale(t, &g_hero.motion.velocity, a);
            /* BUG: v has the length b already, so the gravity counts twice (b * b) and the ray hardly bends. */
            FastVecScale(&t1, &v, ((a * a + a) * 0.5f) * b);
            FastVecAdd(t, &t1, t);
            FastVecAdd(t, &g_hero.motion.pos, t);
            v2.q = g_hero.motion.pos.q;
            clip_negative_segment_endpoint_xyz(&v2, t);
            if (coll_line(&g_hero.motion.pos, t, COLL_SOLID | COLL_GROUND(HERO_LIQUID_GROUND), 0, 0) != 0) {
                f32 nb;
                nb = b * -0.5f;
                z = gravity_z(g_hero.motion.velocity.f) - nb;
                x = gravity_z(g_hero.motion.pos.f);
                y = gravity_z(coll_hit_result.point.f);
                if (solve_quadratic_equation(&o[2], &o[3], nb, z, x - y) > 0 && o[2] > 0.0f) {
                    return o[2];
                }
            }
            break;
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            /* The point that pulls the hero, as a number here and not from Hero. */
            t1.f[2] = 100.0f;
            t1.f[1] = 100.0f;
            t1.f[0] = 100.0f;
            FastVecSub(&v, &g_hero.motion.pos, &t1);
            vec_scale_to_length(&v, &v, b);
            FastVecScale(&v, &v, -1.0f);
            FastVecScale(t, &g_hero.motion.velocity, a);
            /* BUG: v has the length b already, so the gravity counts twice (b * b) and the ray hardly bends. */
            FastVecScale(&t1, &v, ((a * a + a) * 0.5f) * b);
            FastVecAdd(t, &t1, t);
            FastVecAdd(t, &g_hero.motion.pos, t);
            v2.q = g_hero.motion.pos.q;
            clip_negative_segment_endpoint_xyz(&v2, t);
            if (coll_line(&g_hero.motion.pos, t, COLL_SOLID | COLL_GROUND(HERO_LIQUID_GROUND), 0, 0) != 0) {
                f32 nb;
                nb = b * -0.5f;
                z = gravity_z(g_hero.motion.velocity.f) - nb;
                x = gravity_z(g_hero.motion.pos.f);
                y = gravity_z(coll_hit_result.point.f);
                if (solve_quadratic_equation(&o[4], &o[5], nb, z, x - y) > 0 && o[4] > 0.0f) {
                    return o[4];
                }
            }
            break;
    }
    return a;
