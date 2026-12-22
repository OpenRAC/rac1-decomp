/* Looks for the ground below the hero: how far it is, how steep, what kind, and which moby. Counts the frames in the
   air and on the ground, keeps the height of a water or quicksand surface, sets the direction of gravity, and works
   out how the body and each foot tilt with the ground. The body of update_hero_ground_contact_and_surface_slopes,
   for every level: see hero_features.h. */
    Vec4 probe_end, probe_start, work, foot_start, foot_end, foot_angles, foot_normal;
    f32 height;
    s32 sound_class;
    s32 i;
    f32 side;
    MobyTargetInfo *info;
    s32 along_gravity;
    f32 probe_height;

    g_hero.ground_normal.f[2] = 1.0f;
    g_hero.air_frames.u++;
    g_hero.frames_off_ground.u++;
    g_hero.ground_normal.i[0] = 0;
    g_hero.ground_normal.i[1] = 0;
    g_hero.ground_slope.i = 0;
    g_hero.ground_z.i = 0;
    clear_vector(&g_hero.ground_point);
    g_hero.on_no_walk_moby = 0;
    g_hero.ground_distance = 32.0f;
    g_hero.ground_moby = 0;
    if (g_hero.in_water_frames != 0) {
        g_hero.in_water_frames++;
    }
    along_gravity = 0;
    if (g_hero.gravity_mode)
        along_gravity = 1;
    probe_height = g_hero.capsule_radius * 2.2f;
    if (g_hero.state.control_mode == HERO_MODE_FALL) {
        probe_height = g_hero.capsule_radius * 2.9f;
    }
    hero_get_collision_ray_endpoints(&probe_start, &probe_end, along_gravity, probe_height, -48.0f);
    if (coll_line(&probe_start, &probe_end, COLL_NO_SHAPES, (s32)g_hero.moby, 0) == 0) {
        goto count_frames;
    }
    sound_class = coll_sound_class();
    if (sound_class == -1) {
        sound_class = 3;
    }
    g_hero.ground_sound_class = sound_class;
    g_hero.ground_type = CollType();
    if (g_hero.ground_type == GROUND_WATER) {
        g_hero.water_surface_z = resolve_camera_surface_height(&coll_hit_result.point, &g_hero.water_surface_normal);
        if (g_hero.motion.pos.f[2] < g_hero.water_surface_z && g_hero.in_water_frames <= 0) {
            g_hero.in_water_frames = 1;
        }
        if (coll_line(&probe_start, &probe_end, COLL_SOLID, (s32)g_hero.moby, 0) == 0) {
            goto gravity;
        }
        sound_class = coll_sound_class();
        if (g_current_level_index == LEVEL_NOVALIS || g_current_level_index == LEVEL_VELDIN2) {
            sound_class = 3;
        }
        g_hero.ground_sound_class = sound_class;
    }
#if HERO_HAS_ICE_WATER
    if (g_hero.ground_type == GROUND_ICE_WATER) {
        g_hero.water_surface_z = coll_hit_result.point.f[2];
        probe_start.f[2] = coll_hit_result.point.f[2] - 0.01f;
        if (coll_line(&probe_start, &probe_end, COLL_MOVES, (s32)g_hero.moby, 0) == 0) {
            goto gravity;
        }
    }
#endif
#if HERO_HAS_QUICKSAND
    if (g_hero.ground_type == GROUND_QUICKSAND) {
        g_hero.sink_surface_z = coll_hit_result.point.f[2];
        probe_start.f[2] = coll_hit_result.point.f[2] - 0.01f;
        if (coll_line(&probe_start, &probe_end, COLL_MOVES, (s32)g_hero.moby, 0) == 0) {
            goto gravity;
        }
    }
#endif
#if HERO_HAS_DEADLY_GROUND
    if (g_hero.ground_type == GROUND_DEADLY) {
        g_hero.sink_surface_z = coll_hit_result.point.f[2];
        goto gravity;
    }
#endif
#if HERO_HAS_BURNING_GROUND
    if (g_hero.ground_type == GROUND_BURNING && (u32)(g_hero.state.current - HERO_STATE_BURN_DEATH) < 2) {
        goto gravity;
    }
#endif
    if (coll_hit_result.moby != 0) {
        if (is_crate_moby(coll_hit_result.moby)) {
            g_hero.on_no_walk_moby = 1;
#if HERO_HAS_HOVERBOARD
            /* For the hoverboard the ground is 1 lower there, so that it goes through a crate (assumed). */
            if ((u32)(g_hero.state.control_mode - HERO_MODE_OLD_HOVERBOARD) < 2) {
                add_hero_gravity_offset(&coll_hit_result.point, &coll_hit_result.point, 1.0f);
            }
#endif
        }
        info = get_moby_target_info_lvl(coll_hit_result.moby);
        if (info != 0 && (info->flags & MOBY_INFO_NO_WALK_GROUND)) {
            g_hero.on_no_walk_moby = 1;
        }
    }
    if (coll_hit_result.surface > 0) {
        qcopy(&g_hero.ground_point, &coll_hit_result.point);
        g_hero.ground_z.f = coll_hit_result.point.f[2];
        g_hero.ground_distance = fast_vec_dist(&g_hero.motion.pos, &g_hero.ground_point);
        g_hero.ground_moby = (struct Moby *)coll_hit_result.moby;
        sceVu0Normalize(&g_hero.ground_normal, &coll_hit_result.normal);
        g_hero.ground_slope.f = compute_gravity_relative_vector_inclination(&coll_hit_result.normal);
        g_hero.downhill_yaw = fast_atan2(coll_hit_result.normal.f[0], coll_hit_result.normal.f[1]);
        FastVecSub(&work, &g_hero.ground_point, &g_hero.motion.pos);
        if (0.0f < FastVecDot(&work, &g_hero.ground_normal)) {
            g_hero.ground_distance = -g_hero.ground_distance;
        }
        if (g_hero.ground_distance < 0.02f) {
            g_hero.frames_off_ground.s = 0;
            if (g_hero.ground_slope.f <= DEG(50) || g_hero.gravity_mode == HERO_GRAVITY_OPPOSITE_GROUND_NORMAL ||
                g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
                g_hero.air_frames.s = 0;
                g_hero.last_landed_moby = coll_hit_result.moby;
            }
        }
    }
count_frames:
    if (g_hero.air_frames.s != 0) {
        g_hero.grounded_frames = 0;
    } else {
        g_hero.grounded_frames++;
        qcopy(&g_hero.last_ground_point, &g_hero.ground_point);
    }
    if (g_hero.motion.pos.f[2] > g_hero.water_surface_z) {
        g_hero.in_water_frames = 0;
    }
gravity:
    clear_vector(&g_hero.gravity_dir);
    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            g_hero.gravity_dir.f[2] = -1.0f;
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
            qcopy(&g_hero.gravity_dir, &g_hero.ground_normal);
            FastVecScale(&g_hero.gravity_dir, &g_hero.gravity_dir, -1.0f);
            break;
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            FastVecSub(&g_hero.gravity_dir, &g_hero.motion.gravity_point, &g_hero.motion.pos);
            vec_scale_to_length(&g_hero.gravity_dir, &g_hero.gravity_dir, 1.0f);
            break;
    }
    g_hero.ground_pitch.i = 0;
    g_hero.ground_roll.i = 0;
    g_hero.foot_roll.i[0] = 0;
    g_hero.foot_roll.i[1] = 0;
    g_hero.foot_pitch.i[0] = 0;
    g_hero.foot_pitch.i[1] = 0;
    g_hero.foot_height.i[0] = 0;
    g_hero.foot_height.i[1] = 0;
    if (g_hero.state.control_mode == HERO_MODE_GRIND || g_hero.state.control_mode == HERO_MODE_OLD_HOVERBOARD ||
        g_hero.state.control_mode == HERO_MODE_ATTACK || g_hero.state.control_mode == HERO_MODE_JUMP ||
        g_hero.state.control_mode == HERO_MODE_GLIDE || g_hero.state.control_mode == HERO_MODE_LEDGE) {
        return;
    }
    if (!(g_hero.ground_distance < 0.25f)) {
        return;
    }
    compute_rotated_vector_angles(&g_hero.ground_normal, &work);
    if (-DEG(45) < work.f[1] && work.f[1] < DEG(45)) {
        g_hero.ground_pitch.f = work.f[1];
    }
    if (-DEG(45) < work.f[0] && work.f[0] < DEG(45)) {
        g_hero.ground_roll.f = work.f[0];
    }
    for (i = 0; i < 2; i++) {
        side = DEG(90);
        if (i == 1) {
            side = -side;
        }
        transform_hero_polar_offset_to_world(&foot_start, 0.2f, side, 0.45f);
        transform_hero_polar_offset_to_world(&foot_end, 0.2f, side, -0.45f);
        /* BUG: foot_end is not used; the line goes to the end of the ground probe. */
        if (coll_line(&foot_start, &probe_end, COLL_NO_SHAPES | COLL_SKIPS_GROUND, (s32)g_hero.moby, 0)) {
            height = coll_hit_result.point.f[2] - g_hero.ground_z.f;
            g_hero.foot_height.f[i] = height;
            if (0.4f < absolute_float(height)) {
                g_hero.foot_height.f[i] = 0.0f;
            }
            sceVu0Normalize(&foot_normal, &coll_hit_result.normal);
            compute_rotated_vector_angles(&foot_normal, &foot_angles);
            if (-DEG(45) < foot_angles.f[1] && foot_angles.f[1] < DEG(45)) {
                g_hero.foot_pitch.f[i] = foot_angles.f[1];
            }
            if (-DEG(45) < foot_angles.f[0] && foot_angles.f[0] < DEG(45)) {
                g_hero.foot_roll.f[i] = foot_angles.f[0];
            }
        } else {
            g_hero.foot_height.i[i] = 0;
            g_hero.foot_pitch.f[i] = g_hero.ground_pitch.f;
            g_hero.foot_roll.f[i] = g_hero.ground_roll.f;
        }
    }
