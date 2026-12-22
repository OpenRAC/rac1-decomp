/* Whether there is a ledge in front of pos that the hero can grab. It takes a flat top (at most 20 degrees steep)
   that is high enough above the ground and in reach, a wall under it that the hero faces within 30 degrees (*dir is
   the way they look), and an edge at most 2.4 from the top point that was found. The numbers are in locals because
   retail loads each one once. The body of probe_hero_ledge_edge, for every level: see hero_features.h. */
    Vec4 probe, top, low, wall, edge;
    f32 lowest_wall, ahead, highest_top, lowest_top, min_height;
    f32 top_yaw, wall_yaw, distance, step, top_margin, max_slope, one, five, half, edge_step, limit;
    int top_found, wall_found, i, j, material;

    if (g_hero.magnet_mode == 2)
        return 0;

    /* How far under the top the wall is tested, how far ahead the top may be, between which heights over pos, and how
       high over the ground. Clank reaches less far. */
    lowest_wall = -0.7f;
    ahead = 0.3f;
    highest_top = 1.5f;
    lowest_top = 1.15f;
    min_height = 1.8f;
#if HERO_HAS_CLANK
    if (g_hero.vehicle_mode == HERO_AS_CLANK) {
        min_height = 0.7f;
        lowest_wall = -0.4f;
        ahead = 0.25f;
        lowest_top = min_height;
        highest_top = 0.725f;
    }
#endif
    wall_yaw = 0.0f;
    top_found = 0;
    /* The top: looks down from above at four points, each a little further ahead. */
    qcopy(&probe, pos);
    step = 0.25f;
    i = 0;
    top_margin = 0.15f;
    max_slope = DEG(20);
    probe.f[0] += FastCos(g_hero.motion.rot.f[2]) * g_hero.capsule_radius;
    probe.f[1] += FastSin(g_hero.motion.rot.f[2]) * g_hero.capsule_radius;
    do {
        probe.f[0] += FastCos(g_hero.motion.rot.f[2]) * ahead * step;
        probe.f[1] += FastSin(g_hero.motion.rot.f[2]) * ahead * step;
        qcopy(&top, &probe);
        top.f[2] += highest_top + top_margin;
        qcopy(&low, &probe);
        low.f[2] += lowest_top;
        if (coll_line(&top, &low, COLL_MOVES, g_hero.moby, 0)) {
            material = CollType();
            if (material != GROUND_NO_LEDGE && material != GROUND_SLIPPERY_NO_LEDGE) {
                if (fast_atan2(coll_hit_result.normal.f[2], vector_length_xy(&coll_hit_result.normal.f[0])) < max_slope)
                    top_found = 1;
            }
        }
        i++;
        if (top_found)
            break;
    } while (i < 4);
    if (!top_found)
        return 0;
    if (pos->f[2] + highest_top < coll_hit_result.point.f[2])
        return 0;

    qcopy(&top, &coll_hit_result.point);
    top_yaw = fast_atan2(top.f[0] - pos->f[0], top.f[1] - pos->f[1]);
    if (top.f[2] - g_hero.ground_z.f < min_height)
        return 0;

    /* The wall below the top, tested at five heights. */
    five = 5.0f;
    one = 1.0f;
    wall_found = 0;
    for (j = 0; j < 5; j++) {
        qcopy(&low, pos);
        qcopy(&wall, &top);
        circle_offset(&wall, top_yaw, g_hero.capsule_radius);
        wall.f[2] += lowest_wall * (one - j / five);
        low.f[2] = wall.f[2];
        if (coll_line(&low, &wall, COLL_NO_SHAPES, 0, 0)) {
            wall_found = 1;
            wall_yaw = fast_atan2(coll_hit_result.normal.f[0], coll_hit_result.normal.f[1]);
            break;
        }
    }
    if (!wall_found)
        return 0;

    if (FastDiffRots(*dir, FastAddRots(wall_yaw, DEG(180))) < DEG(65)) {
        /* Goes out from the wall until the top ends. */
        limit = 2.4f;
        edge_step = 0.07f;
        distance = 0.0f;
        half = 0.5f;
        do {
            qcopy(&wall, &top);
            wall.f[2] = top.f[2];
            wall.f[0] += FastCos(wall_yaw) * distance;
            wall.f[1] += FastSin(wall_yaw) * distance;
            qcopy(&low, &wall);
            wall.f[2] += half;
            low.f[2] -= half;
            if (coll_line(&wall, &low, COLL_MOVES, g_hero.moby, 0)) {
                distance += edge_step;
                continue;
            }
            /* The edge. Nothing uses its place, and the 30 degrees make the 65 above count for nothing. */
            qcopy(&edge, &wall);
            distance = edge_step * half;
            distance = -distance;
            edge.f[2] = top.f[2];
            edge.f[0] += FastCos(wall_yaw) * distance;
            edge.f[1] += FastSin(wall_yaw) * distance;
            if (DEG(30) < FastDiffRots(FastAddRots(wall_yaw, DEG(180)), *dir))
                return 0;
            return 1;
        } while (distance < limit);
    }
    return 0;
