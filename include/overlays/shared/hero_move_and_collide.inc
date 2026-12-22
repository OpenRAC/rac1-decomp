/* Moves the hero by their velocity, and then by the platform they stand on. After the last of these steps it pushes
   them out of walls and puts them on the ground. Between the two steps it measures what was left of the velocity
   (resolved_velocity, full_speed, flat_speed, forward_speed), and at the end how far they really went (displacement,
   move_slope). The body of apply_hero_motion_and_resolve_collisions, for every level: see hero_features.h. */
    Vec4 previous;
    Vec4 work;
    Vec4 work2;
    Vec4 *resolved;
    float amount;

    qcopy(&previous, &g_hero.motion.pos);
    update_hero_attachment(g_hero.ledge_moby, &g_hero.motion.platform_delta, &g_hero.motion.rot);
    /* A step may not be longer than the radius of the hero's capsule. */
    if (g_hero.state.current == HERO_STATE_THRUSTER_SLAM || g_hero.state.current == HERO_STATE_WRENCH_SLAM) {
        float lowest;

        if (!g_hero.collision_off_frames) {
            float limit;

            amount = gravity_length_xy(g_hero.motion.velocity.f);
            limit = g_hero.capsule_radius - 0.02f;
            if (limit < amount)
                vec_scale_to_length(&g_hero.motion.velocity, &g_hero.motion.velocity, limit);
        }
        amount = gravity_z(&g_hero.motion.velocity);
        lowest = -g_hero.ground_distance;
        if (amount < lowest) {
            if (lowest > 0.0f)
                lowest = 0.0f;
            gravity_set_z(&g_hero.motion.velocity, &g_hero.motion.velocity, lowest);
        }
#if HERO_HAS_GRIND
    } else if (g_hero.state.control_mode == HERO_MODE_GRIND) {
        if (!g_hero.collision_off_frames) {
            float limit;

            amount = vector_length_xy(&g_hero.motion.velocity);
            limit = g_hero.capsule_radius - 0.02f;
            if (limit < amount)
                vec_set_length_xy(&g_hero.motion.velocity, &g_hero.motion.velocity, limit);
        }
#endif
#if HERO_HAS_OLD_HOVERBOARD
    } else if (g_hero.state.control_mode == HERO_MODE_OLD_HOVERBOARD) {
        float limit = 0.6f;

        if (!g_hero.collision_off_frames) {
            if (FastVecLength(&g_hero.motion.velocity) > limit)
                vec_scale_to_length(&g_hero.motion.velocity, &g_hero.motion.velocity, limit);
        }
#endif
#if HERO_HAS_HOVERBOARD
    } else if (g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
        qcopy(&work, &g_hero.motion.pos);
        work.f[2] += 0.5f;
        FastVecAdd(&work2, &work, &g_hero.motion.velocity);
        if (coll_line(&g_hero.motion.pos, &work2, COLL_NO_SHAPES, 0, 0)) {
            Moby *hit = (Moby *)coll_hit_result.moby;

            if (!hit || hit->oclass == MOBY_CLASS_METAL_CRATE || hit->oclass == MOBY_CLASS_GRINDRAIL_GATE_1439) {
                if (!g_hero.collision_off_frames) {
                    float limit;

                    amount = vector_length_xy(&g_hero.motion.velocity);
                    limit = g_hero.capsule_radius - 0.02f;
                    if (limit < amount)
                        vec_set_length_xy(&g_hero.motion.velocity, &g_hero.motion.velocity, limit);
                }
            }
        }
#endif
#if HERO_HAS_SWINGSHOT
    } else if (g_hero.state.control_mode != HERO_MODE_GRAPPLE) {
        /* KEPT: an if of its own; joined with the one above, the compiler makes one range test of the two. */
        if (g_hero.state.control_mode != HERO_MODE_GRAPPLE_SWING)
#else
    } else {
#endif
            if (!g_hero.collision_off_frames) {
                float limit;

                amount = FastVecLength(&g_hero.motion.velocity);
                limit = g_hero.capsule_radius - 0.02f;
                if (limit < amount)
                    vec_scale_to_length(&g_hero.motion.velocity, &g_hero.motion.velocity, limit);
            }
    }
    /* First the hero's own step. */
    FastVecAdd(&g_hero.motion.pos, &g_hero.motion.pos, &g_hero.motion.velocity);
    FastVecAdd(&g_hero.motion.pos, &g_hero.motion.pos, &g_hero.move_impulse);
    clear_vector(&g_hero.move_impulse);
    g_hero.wall_hit = 0;
    g_hero.coll_hit_moby = 0;
    if (FastVecLength(&g_hero.motion.platform_delta) <= 0.0001f) {
        resolve_hero_collisions_with_history();
        update_hero_ground_contact_and_surface_slopes();
        FastVecSub(&g_hero.motion.displacement, &g_hero.motion.pos, &previous);
        correct_hero_ground_penetration();
    } else {
        update_hero_ground_contact_and_surface_slopes();
    }
    /* How much of the velocity was left after the collisions: as a whole, flat, and up or down. When the platform moves
       there were no collisions yet. */
    FastVecSub(&g_hero.motion.resolved_velocity, &g_hero.motion.pos, &previous);
    qcopy(&g_hero.motion.resolved_velocity_xy, &g_hero.motion.resolved_velocity);
    qcopy(&g_hero.motion.resolved_velocity_z, &g_hero.motion.resolved_velocity);
    vec_scale_to_length(&g_hero.motion.resolved_velocity, &g_hero.motion.resolved_velocity, 1.0f);
    amount = FastVecDot(&g_hero.motion.resolved_velocity, &g_hero.motion.velocity);
    if (amount < 0.0f)
        amount = 0.0f;
    vec_scale_to_length(&g_hero.motion.resolved_velocity, &g_hero.motion.velocity, amount);
    qcopy(&work, &g_hero.motion.velocity);
    gravity_flatten(&work, &work);
    gravity_flatten(&g_hero.motion.resolved_velocity_xy, &g_hero.motion.resolved_velocity_xy);
    vec_scale_to_length(&g_hero.motion.resolved_velocity_xy, &g_hero.motion.resolved_velocity_xy, 1.0f);
    amount = FastVecDot(&g_hero.motion.resolved_velocity_xy, &work);
    if (amount < 0.0f)
        amount = 0.0f;
    vec_scale_to_length(&g_hero.motion.resolved_velocity_xy, &work, amount);
    qcopy(&work2, &g_hero.motion.velocity);
    set_gravity_relative_vector_length_xy(&work2, &work2, 0.0f);
    set_gravity_relative_vector_length_xy(&g_hero.motion.resolved_velocity_z, &g_hero.motion.resolved_velocity_z, 0.0f);
    vec_scale_to_length(&g_hero.motion.resolved_velocity_z, &g_hero.motion.resolved_velocity_z, 1.0f);
    amount = FastVecDot(&g_hero.motion.resolved_velocity_z, &work2);
    if (amount < 0.0f)
        amount = 0.0f;
    vec_scale_to_length(&g_hero.motion.resolved_velocity_z, &work2, amount);
    resolved = &g_hero.motion.resolved_velocity; /* KEPT: the pointer; the copy to work is made through it */
    g_hero.motion.full_speed = FastVecLength(resolved);
    g_hero.motion.flat_speed = vector_length_xy(resolved);
    work.q = resolved->q;
    g_hero.motion.forward_speed = forward_component(&work);
    if (g_hero.motion.forward_speed < 0.0f)
        g_hero.motion.forward_speed = 0.0f;
    /* Then the step of the platform they stand on. */
    qcopy(&work, &g_hero.motion.pos);
    if (FastVecLength(&g_hero.motion.platform_delta) > 0.0001f) {
        float saved;

        FastVecAdd(&g_hero.motion.pos, &g_hero.motion.pos, &g_hero.motion.platform_delta);
        saved = g_hero.motion.platform_delta.f[3];
        clear_vector(&g_hero.motion.platform_delta);
        g_hero.motion.platform_delta.f[3] = saved;
        resolve_hero_collisions_with_history();
        update_hero_ground_contact_and_surface_slopes();
        FastVecSub(&g_hero.motion.displacement, &g_hero.motion.pos, &previous);
        correct_hero_ground_penetration();
    }
    FastVecSub(&g_hero.motion.platform_carry, &g_hero.motion.pos, &work);
    g_hero.motion.platform_carry.f[3] = g_hero.motion.platform_delta.f[3];
    g_hero.motion.platform_delta.f[3] = 0.0f;
    FastVecSub(&g_hero.motion.displacement, &g_hero.motion.pos, &previous);
    g_hero.motion.move_slope = 0.0f;
    if (g_hero.motion.flat_speed > 0.004f) {
        g_hero.motion.move_slope = g_hero.motion.displacement.f[2] / g_hero.motion.flat_speed;
        if (g_hero.motion.move_slope > 0.5f)
            g_hero.motion.move_slope = 0.5f;
        else if (g_hero.motion.move_slope < -0.5f)
            g_hero.motion.move_slope = -0.5f;
    }
    /* The speed counts as 52 a second at most. */
    amount = g_frame_time * 52.0f;
    if (amount < g_hero.motion.full_speed) {
        FastVecScale(&g_hero.motion.displacement, &g_hero.motion.displacement, amount / g_hero.motion.full_speed);
        g_hero.motion.full_speed = g_frame_time * 52.0f;
    }
