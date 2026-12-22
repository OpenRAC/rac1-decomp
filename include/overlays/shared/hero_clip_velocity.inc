/* Looks for a wall ahead with two rays, one at 0.37 and one near the feet, and takes the speed into it out of the
   velocity, so that the hero slides along it. A wall is steeper than 50 degrees, or slippery ground
   (GROUND_SLIPPERY, GROUND_SLIPPERY_NO_LEDGE) at the feet. The rays go the way the hero moves, or with use_facing
   set the way they face. Not with the Magneboots at work. Clank is smaller, so his rays start a little lower and are
   about half as long. The body of clip_hero_velocity_against_probed_surfaces, for every level: see hero_features.h. */
    Vec4 high_start;
    Vec4 high_end;
    Vec4 low_start;
    Vec4 low_end;
    f32 height, reach, slope, speed_into_wall;
    int low_type; /* GROUND_* of what the low probe hits */

    if (g_hero.magnet_mode != 0) {
        return;
    }
    if (gravity_length_xy(g_hero.motion.velocity.f) < g_frame_time * 0.1f) {
        return;
    }
    /* One probe at the height of the knees, and one of 1.4 times the length near the feet. */
    height = 0.37f;
    reach = 0.5f;
    if ((unsigned)(g_hero.state.control_mode - HERO_MODE_SWIM) < 2) {
        height = 0.0f;
        reach = 0.7f;
#if HERO_HAS_CLANK
    } else if (g_hero.vehicle_mode == HERO_AS_CLANK) {
        height = 0.35f;
        reach = 0.27f;
#endif
#if HERO_HAS_GIANT_CLANK
    } else if (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
        height = 1.5f;
        reach = 5.0f;
#endif
    }
    qcopy(high_start.f, &g_hero.motion.pos);
    high_start.f[2] += height;
    qcopy(low_start.f, &g_hero.motion.pos);
    low_start.f[2] += height * 0.3f;
    if (use_facing != 0 || vector_length_xy(&g_hero.motion.velocity) < 0.01f) {
        high_end.f[0] = FastCos(g_hero.motion.rot.f[2]) * reach;
        high_end.f[1] = FastSin(g_hero.motion.rot.f[2]) * reach;
        high_end.f[2] = 0.0f;
        low_end.f[0] = FastCos(g_hero.motion.rot.f[2]) * reach * 1.4f;
        low_end.f[1] = FastSin(g_hero.motion.rot.f[2]) * reach * 1.4f;
        low_end.f[2] = 0.0f;
    } else {
        qcopy(high_end.f, &g_hero.motion.velocity);
        high_end.f[2] = 0.0f;
        FastVecScale(high_end.f, high_end.f, reach / vector_length_xy(high_end.f));
        qcopy(low_end.f, high_end.f);
        FastVecScale(low_end.f, low_end.f, 1.4f);
    }
    FastVecAdd(high_end.f, high_end.f, high_start.f);
    low_type = -1;
    FastVecAdd(low_end.f, low_end.f, low_start.f);
    if (coll_line(low_start.f, low_end.f, COLL_MOVES, (int)g_hero.moby, 0)) {
        if (coll_hit_result.surface > 0) {
            low_type = CollType();
        }
    }
    slope = 0.0f;
    if (coll_line(high_start.f, high_end.f, COLL_MOVES, (int)g_hero.moby, 0)) {
        if (coll_hit_result.surface > 0) {
            slope = fast_atan2(coll_hit_result.normal.f[2], vector_length_xy(&coll_hit_result.normal));
        }
    }
    if (slope >= DEG(50) || low_type == GROUND_SLIPPERY || low_type == GROUND_SLIPPERY_NO_LEDGE) {
        coll_hit_result.normal.f[2] = 0.0f;
        g_hero.moby_ahead = coll_hit_result.moby;
        sceVu0Normalize(&coll_hit_result.normal, &coll_hit_result.normal);
        speed_into_wall = -g_hero.motion.velocity.f[0] * coll_hit_result.normal.f[0] -
                          g_hero.motion.velocity.f[1] * coll_hit_result.normal.f[1];
        if (speed_into_wall > 0.0f) {
            FastVecScale(&coll_hit_result.normal, &coll_hit_result.normal, speed_into_wall);
            FastVecAdd(g_hero.motion.velocity.f, g_hero.motion.velocity.f, &coll_hit_result.normal);
        }
    }
