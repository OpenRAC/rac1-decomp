/* Looks for a rail that passes near from, and takes the first one it finds, not the nearest. *point gets the nearest
   point on it, *rail the rail, *segment and *frac where on it that is, and *loops whether the rail is a ring. skip
   is a rail to leave out, only the one rail to look at (0 for none). The body of nearest_rail_point, for every
   level: see hero_features.h. */
    Vec4 pos;
    s32 found_segment;
    f32 found_frac;
    s32 i;
    Vec4 *place = &pos;

    place->q = from->q;
    for (i = 0; i < level_rail_count; i++) {
        if (skip != 0 && level_rails[i].spline == skip)
            continue;
        if (only != 0 && level_rails[i].spline != only)
            continue;
        if (level_rails[i].spline->count == 0)
            continue;
        if (fast_vec_dist(&level_rails[i], place) > level_rails[i].sphere.f[3])
            continue;
        if (!find_nearest_path_point(level_rails[i].spline, place, point, &found_segment, &found_frac,
                                     level_rails[i].loops, 12.0f, 10.0f, 0.0f))
            continue;
#if HERO_HAS_GRIND
        {
            /* How far the point may be to the side, and up or down: less on the ground, more while rail_catch_grace
               runs, which the rail junctions of Veldin 2 keep up. */
            f32 distance_limit = 0.9f;
            f32 height_limit = 1.5f;
            f32 distance;
            f32 height;

            if ((u32)g_hero.state.control_mode < HERO_MODE_FALL)
                distance_limit = 0.3f;
            if (g_hero.rail_catch_grace != 0) {
                height_limit = 10.0f;
                distance_limit += 0.5f;
            }
            distance = vec_distance_xy(place, point);
            height = absolute_float(place->f[2] - point->f[2]);
            if (!(distance < distance_limit && height < height_limit))
                continue;
        }
#else
        if (!(vec_distance_xy(place, point) < 1.7f))
            continue;
        if (!(absolute_float(place->f[2] - point->f[2]) < 1.5f))
            continue;
#endif
        *rail = level_rails[i].spline;
        *segment = found_segment;
        *frac = found_frac;
        *loops = level_rails[i].loops;
        return 1;
    }
    return 0;
