/* Pushes the hero out of what they are in, 8 times at most. Returns 1, or -1 when it moved them more than 1.5 radii of
   the capsule; with tries 15, the 16th and last call, it then moves them by one radius that way. The body of
   resolve_hero_current_position_collisions, for every level: see hero_features.h. */
    Vec4 old;
    Vec4 offset;
    Vec4 moved;
    s32 mask;
    s32 i;
    f32 length;

    if (g_hero.collision_off_frames != 0) {
        return 1;
    }
    qcopy(&old, &g_hero.motion.pos);
    clear_vector(&offset);
    if (g_hero.path_constrain_pending != 0) {
        resolve_hero_pending_path_clearance();
        g_hero.path_constrain_pending = 0;
    }
    /* The tests are made around a point in the body, not at the feet. */
    if (g_hero.state.control_mode == HERO_MODE_SWIM) {
#if HERO_HAS_HOVERBOARD
    } else if (g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
        transform_hero_local_offset_to_world(&offset, 0.0f, 0.0f, 0.7f);
        FastVecSub(&offset, &offset, &g_hero.motion.pos);
#endif
    } else if (g_hero.gravity_mode != HERO_GRAVITY_WORLD_DOWN || g_hero.ground_tilt_timer != 0) {
        if (g_hero.gravity_mode == HERO_GRAVITY_OPPOSITE_GROUND_NORMAL || g_hero.ground_tilt_timer != 0
#if HERO_HAS_HOVERBOARD
            || (unsigned)(g_hero.state.control_mode - HERO_MODE_OLD_HOVERBOARD) < 2
#endif
        ) {
            add_hero_up_offset(&offset, &offset, 0.6f);
        } else {
            add_hero_gravity_offset(&offset, &offset, -g_hero.capsule_bottom);
        }
    } else {
        offset.f[2] = g_hero.capsule_bottom;
    }
    FastVecAdd(&g_hero.motion.pos, &g_hero.motion.pos, &offset);
    mask = COLL_SOLID | COLL_GROUND(HERO_LIQUID_GROUND);
    if (g_hero.state.current == HERO_STATE_FREEZE_IN_WATER) {
        mask = COLL_SOLID | COLL_GROUND(GROUND_ICE_WATER);
    }
    for (i = 0; i < 8; i++) {
        if (g_hero.gravity_mode != HERO_GRAVITY_WORLD_DOWN) {
            if (!coll_sphere(&g_hero.motion.pos, frame_scale * 0.4f, mask, g_hero.moby))
                break;
#if HERO_HAS_SWIM
        } else if (g_hero.state.control_mode == HERO_MODE_SWIM) {
            if (!coll_sphere(&g_hero.motion.pos, 0.6f, mask, g_hero.moby))
                break;
#endif
#if HERO_HAS_HOVERBOARD
        } else if (g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
            if (!coll_sphere(&g_hero.motion.pos, frame_scale * 0.5f, mask, g_hero.moby))
                break;
#endif
#if HERO_HAS_GRIND
        } else if (g_hero.state.control_mode == HERO_MODE_GRIND) {
            if (!coll_sphere(&g_hero.motion.pos, frame_scale * 0.45f, mask, g_hero.moby))
                break;
#endif
        } else {
            s32 hit;

            length = g_hero.capsule_top - g_hero.capsule_bottom;
            if (length < 0.05f) {
                length = 0.05f;
            }
            hit = rig_probe(g_hero.capsule_radius, length, &g_hero.motion.pos, mask, g_hero.moby);
            hit |= coll_sphere_hero_groups(g_hero.capsule_radius, &g_hero.motion.pos);
            if (!hit)
                break;
        }
        qcopy(&g_hero.motion.pos, &coll_hit_result.pushed);
        qcopy(&g_hero.wall_contact_normal, &coll_hit_result.normal);
        qcopy(&g_hero.wall_contact_point, &coll_hit_result.point);
        g_hero.wall_hit = 1;
        g_hero.coll_hit_moby = coll_hit_result.moby;
    }
    FastVecSub(&g_hero.motion.pos, &g_hero.motion.pos, &offset);
    FastVecSub(&moved, &g_hero.motion.pos, &old);
    length = FastVecLength(&moved);
    if (g_hero.capsule_radius * 1.5f < length) {
        if (tries == 15) {
            if (512.0f < moved.f[0]) {
                moved.f[0] = 512.0f;
            } else if (moved.f[0] < -512.0f) {
                moved.f[0] = -512.0f;
            }
            if (512.0f < moved.f[1]) {
                moved.f[1] = 512.0f;
            } else if (moved.f[1] < -512.0f) {
                moved.f[1] = -512.0f;
            }
            if (512.0f < moved.f[2]) {
                moved.f[2] = 512.0f;
            } else if (moved.f[2] < -512.0f) {
                moved.f[2] = -512.0f;
            }
            vec_scale_to_length(&moved, &moved, g_hero.capsule_radius);
            FastVecAdd(&g_hero.motion.pos, &old, &moved);
        }
        return -1;
    }
    return 1;
