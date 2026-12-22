/* In how many frames the hero lands. a: how many frames ahead to look for ground, and the answer when there is none.
   b: the gravity per frame. c: the height of the ground, or -1 to look for it; with gravity that is not down it
   always looks. Ground steeper than 50 degrees does not count, but only while gravity is straight down. Solves
   height + speed * n - b * (n * n - n) / 2 = ground; the ray goes to n * n + n. The body of
   predict_hero_trajectory_intercept_time, for every level: see hero_features.h. */
    f32 end[4];
    Vec4 v;
    Vec4 t1;
    Vec4 start;
    f32 roots[6];
    f32 height, ground_height, up_speed;

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            if (c < 0.0f) {
                FastVecScale(end, &g_hero.motion.velocity, a);
                end[2] -= ((a * a + a) * 0.5f) * b;
                FastVecAdd(end, end, &g_hero.motion.pos);
                v.q = g_hero.motion.pos.q;
                clip_negative_segment_endpoint_xyz(&v, end);
                qcopy(&v, &g_hero.motion.pos);
                if (coll_line(&v, end, COLL_SOLID | COLL_GROUND(HERO_LIQUID_GROUND), 0, 0) != 0) {
                    if (compute_gravity_relative_vector_inclination(coll_hit_result.normal.f) <= DEG(50)) {
                        c = coll_hit_result.point.f[2]; /* the z of the point that was hit */
                    }
                }
            }
            if (c > 0.0f) {
                if (solve_quadratic_equation(&roots[0], &roots[1], b * -0.5f, g_hero.motion.velocity.f[2] - b * -0.5f,
                                             g_hero.motion.pos.f[2] - c) > 0 &&
                    roots[0] > 0.0f) {
                    return roots[0];
                }
            }
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
            qcopy(&v, &g_hero.ground_normal);
            vec_scale_to_length(&v, &v, b);
            FastVecScale(&v, &v, -1.0f);
            FastVecScale(end, &g_hero.motion.velocity, a);
            /* BUG: v has the length b already, so the gravity counts twice (b * b) and the ray hardly bends. */
            FastVecScale(&t1, &v, ((a * a + a) * 0.5f) * b);
            FastVecAdd(end, &t1, end);
            FastVecAdd(end, &g_hero.motion.pos, end);
            start.q = g_hero.motion.pos.q;
            clip_negative_segment_endpoint_xyz(&start, end);
            if (coll_line(&g_hero.motion.pos, end, COLL_SOLID | COLL_GROUND(HERO_LIQUID_GROUND), 0, 0) != 0) {
                f32 half_down;
                half_down = b * -0.5f;
                up_speed = gravity_z(g_hero.motion.velocity.f) - half_down;
                height = gravity_z(g_hero.motion.pos.f);
                ground_height = gravity_z(coll_hit_result.point.f);
                if (solve_quadratic_equation(&roots[2], &roots[3], half_down, up_speed, height - ground_height) > 0 &&
                    roots[2] > 0.0f) {
                    return roots[2];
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
            FastVecScale(end, &g_hero.motion.velocity, a);
            /* BUG: v has the length b already, so the gravity counts twice (b * b) and the ray hardly bends. */
            FastVecScale(&t1, &v, ((a * a + a) * 0.5f) * b);
            FastVecAdd(end, &t1, end);
            FastVecAdd(end, &g_hero.motion.pos, end);
            start.q = g_hero.motion.pos.q;
            clip_negative_segment_endpoint_xyz(&start, end);
            if (coll_line(&g_hero.motion.pos, end, COLL_SOLID | COLL_GROUND(HERO_LIQUID_GROUND), 0, 0) != 0) {
                f32 half_down;
                half_down = b * -0.5f;
                up_speed = gravity_z(g_hero.motion.velocity.f) - half_down;
                height = gravity_z(g_hero.motion.pos.f);
                ground_height = gravity_z(coll_hit_result.point.f);
                if (solve_quadratic_equation(&roots[4], &roots[5], half_down, up_speed, height - ground_height) > 0 &&
                    roots[4] > 0.0f) {
                    return roots[4];
                }
            }
            break;
    }
    return a;
