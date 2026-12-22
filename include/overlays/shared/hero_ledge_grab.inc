/* Looks for an edge ahead that the hero can hang from, and stores where: ledge_hang_pos, ledge_top_z,
   ledge_normal_yaw and ledge_moby. Only for Ratchet and Clank, and only while falling, late in a jump, or moving
   along a ledge. 1. From where the hero will be in 2 ticks, four rays down, a little further ahead each time, look
   for a flat top (within 20 degrees) at the height of the hands. No water, no ground type that forbids ledges, and a
   moby only when its flags allow it. 2. Nothing may be between the hero and that top, and it must be high enough
   over the ground. 3. Five rays below the top look for the front of the ledge, which gives its direction. The hero
   must face it within 65 degrees. 4. From the top it steps back out in steps of 0.03 until the top ends: that is the
   edge. The hero hangs 0.45 in front of it and 1.43 below, Clank 0.32 and 0.71. The body of check_ledge_grab, for
   every level: see hero_features.h. */
    float ahead[4], top_pos[4], ray_end[4], own_pos[4], head_room[4], front_from[4], front_to[4], edge_pos[4];
    float front_depth, reach, highest, lowest, hang_drop, min_rise, hang_back;
    float gravity, yaw, out;
    int allowed, found, front_found, i, row, ground, can_hang, ticks;
    MobyTargetInfo *info;
    MobyRide *ride;

    if (g_hero.magnet_mode == 2)
        return;
    g_hero.ledge_found = 0;
    if (g_hero.ledge_probe_cooldown != 0)
        return;
    allowed = 0;
    if (g_hero.vehicle_mode == HERO_AS_RATCHET) {
        if ((g_hero.state.control_mode == HERO_MODE_JUMP &&
             (g_hero.past_jump_apex != 0 || g_hero.motion.velocity.f[2] < g_frame_time * 3.5f)) ||
            g_hero.state.control_mode == HERO_MODE_FALL || g_hero.state.current == HERO_STATE_PACK_GLIDE ||
            g_hero.state.current == HERO_STATE_LEDGE_SHIMMY_POSITIVE_YAW ||
            g_hero.state.current == HERO_STATE_LEDGE_SHIMMY_NEGATIVE_YAW)
            allowed = 1;
        if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP && g_hero.anim_frame < 37.0f) /* the flip is not over */
            allowed = 0;
    }
#if HERO_HAS_CLANK
    if (g_hero.vehicle_mode == HERO_AS_CLANK) {
        if ((g_hero.state.control_mode == HERO_MODE_JUMP &&
             (g_hero.past_jump_apex != 0 || g_hero.motion.velocity.f[2] < g_frame_time * 2.5f)) ||
            g_hero.state.control_mode == HERO_MODE_FALL || g_hero.state.current == HERO_STATE_CLANK_GLIDE ||
            g_hero.state.current == HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_PLUS_90 ||
            g_hero.state.current == HERO_STATE_CLANK_LEDGE_SHIMMY_YAW_MINUS_90)
            allowed = 1;
    }
#endif
    if (!allowed)
        return;

    front_depth = -0.7f;
    reach = 0.3f;
    highest = 1.5f;
    lowest = 1.15f;
    hang_drop = -1.43f;
    min_rise = 1.8f;
    hang_back = 0.45f;
#if HERO_HAS_CLANK
    if (g_hero.vehicle_mode == HERO_AS_CLANK) {
        front_depth = -0.4f;
        reach = 0.25f;
        highest = 0.725f;
        lowest = 0.7f;
        hang_drop = -0.71f;
        min_rise = 0.7f;
        hang_back = 0.32f;
    }
#endif
    gravity = g_hero.fall_state_gravity;
    if (g_hero.state.control_mode == HERO_MODE_JUMP)
        gravity = g_hero.jump_gravity;
    ticks = scale_ticks(2);
    predict_position_with_vertical_drop(ahead, g_hero.motion.pos.f, g_hero.motion.resolved_velocity.f, ticks, gravity);
    /* 1. A flat top at the height of the hands: four rays down, a little further ahead each time. */
    found = 0;
    ahead[0] += FastCos(g_hero.motion.rot.f[2]) * g_hero.capsule_radius;
    ahead[1] += FastSin(g_hero.motion.rot.f[2]) * g_hero.capsule_radius;
    for (i = 0; !found && i < 4; i++) {
        ahead[0] += FastCos(g_hero.motion.rot.f[2]) * reach * 0.25f;
        ahead[1] += FastSin(g_hero.motion.rot.f[2]) * reach * 0.25f;
        qcopy(top_pos, ahead);
        top_pos[2] += highest + 0.15f;
        qcopy(ray_end, ahead);
        ray_end[2] += lowest;
        if (coll_line(top_pos, ray_end, COLL_MOVES, (int)g_hero.moby, 0)) {
            ground = CollType();
            if (ground != GROUND_NO_LEDGE && ground != GROUND_SLIPPERY_NO_LEDGE && ground != GROUND_WATER) {
                if (fast_atan2(coll_hit_result.normal.f[2], vector_length_xy(&coll_hit_result.normal)) < DEG(20))
                    found = 1;
            }
        }
    }
    if (!found)
        return;

    if ((char *)coll_hit_result.moby != 0) {
        can_hang = 0;
        info = get_moby_target_info_lvl((char *)coll_hit_result.moby);
        ride = get_moby_ride((char *)coll_hit_result.moby);
        if (info != 0 && (info->flags & MOBY_INFO_LEDGE)) {
            can_hang = 1;
        } else if (ride != 0) {
            can_hang = ride->flags & MOBY_RIDE_LEDGE;
        }
        if (!can_hang)
            return;
    }
    g_hero.ledge_moby = (s32)((char *)coll_hit_result.moby);
    if (g_hero.motion.pos.f[2] + highest < coll_hit_result.point.f[2])
        return;
    qcopy(top_pos, &coll_hit_result.point);
    /* 2. Nothing between the hero and that top. Whether there is room over it is only noted. */
    qcopy(ray_end, &coll_hit_result.point);
    ray_end[2] += 0.05f;
    qcopy_nc(own_pos, g_hero.motion.pos.f);
    own_pos[2] = ray_end[2];
    if (coll_line(own_pos, ray_end, COLL_MOVES, (int)g_hero.moby, 0))
        return;
    qcopy(head_room, &coll_hit_result.point);
    head_room[2] += 0.6f;
    if (rig_probe(0.45f, 0.6f, head_room, COLL_MOVES, (int)g_hero.moby)) {
        g_hero.ledge_flags |= HERO_LEDGE_NO_HEADROOM;
    } else {
        g_hero.ledge_flags &= ~HERO_LEDGE_NO_HEADROOM;
    }
    yaw = fast_atan2(top_pos[0] - g_hero.motion.pos.f[0], top_pos[1] - g_hero.motion.pos.f[1]);
    g_hero.ledge_top_z = top_pos[2];
    if (top_pos[2] - g_hero.ground_z.f < min_rise)
        return;

    /* 3. The front of the ledge, which gives its direction: five rays below the top. */
    front_found = 0;
    for (row = 0; row < 5; row++) {
        float len;

        qcopy(front_from, g_hero.motion.pos.f);
        qcopy(front_to, top_pos);
        len = g_hero.capsule_radius * 2.0f;
        front_to[0] += FastCos(yaw) * len;
        front_to[1] += FastSin(yaw) * len;
        front_to[2] += front_depth * (1.0f - (float)row / 5.0f);
        front_from[2] = front_to[2];
        if (coll_line(front_from, front_to, COLL_NO_SHAPES, 0, 0)) {
            front_found = 1;
            g_hero.ledge_normal_yaw = fast_atan2(coll_hit_result.normal.f[0], coll_hit_result.normal.f[1]);
            break;
        }
    }
    if (!front_found)
        return;
    if (!(FastDiffRots(g_hero.motion.rot.f[2], FastAddRots(g_hero.ledge_normal_yaw, DEG(180))) < DEG(65)))
        return;
    /* 4. Back out from the top in small steps until it ends: that is the edge. */
    {
        float max = 2.4f;
        float step = 0.03f;

        for (out = 0.0f; out < max; out += step) {
            qcopy(front_to, top_pos);
            front_to[2] = top_pos[2];
            front_to[0] += FastCos(g_hero.ledge_normal_yaw) * out;
            front_to[1] += FastSin(g_hero.ledge_normal_yaw) * out;
            qcopy(front_from, front_to);
            front_to[2] += 0.5f;
            front_from[2] -= 0.5f;
            if (!coll_line(front_to, front_from, COLL_MOVES, (int)g_hero.moby, 0)) {
                qcopy(edge_pos, front_to);
                out = step * 0.5f;
                out = -out;
                edge_pos[2] = top_pos[2];
                edge_pos[0] += FastCos(g_hero.ledge_normal_yaw) * out;
                edge_pos[1] += FastSin(g_hero.ledge_normal_yaw) * out;
                qcopy(g_hero.ledge_hang_pos.f, edge_pos);
                g_hero.ledge_hang_pos.f[0] += FastCos(g_hero.ledge_normal_yaw) * hang_back;
                g_hero.ledge_hang_pos.f[1] += FastSin(g_hero.ledge_normal_yaw) * hang_back;
                g_hero.ledge_found = 1;
                g_hero.ledge_hang_pos.f[2] += hang_drop;
                return;
            }
        }
    }
