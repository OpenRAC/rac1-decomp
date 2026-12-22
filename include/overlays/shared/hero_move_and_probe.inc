/* Moves the hero, and looks ahead of them now and then. Every third frame: how far a wall is, up to 4 units, how
   steep it is, and whether it is a crate. Every fifth frame, on the ground: whether they stand before an edge, and
   how deep the drop is there (edge_ahead, edge_drop_depth), with a ray 1.1 units ahead, 20 down. The depth counts
   from 1 unit over the feet. edge_probe_offset is how far ahead the edge is. Ground less than 2 units below their
   feet is no edge. The body of update_hero_motion_and_collision_probes, for every level: see hero_features.h. */
    Vec4 above, below, at;
#if HERO_HAS_HOVERBOARD
    float moby_rotation[16], rotation[16], combined[16];
#endif
    float depth;
    float out;
    int ground;
    if (g_hero.tilt_disabled == 0) {
        apply_hero_motion_and_resolve_collisions();
    }
    /* A wall ahead. */
    if (level_frame_counter % 3 == 0) {
        g_hero.wall_probe_distance = 4.0f;
        g_hero.wall_is_crate = 0;
        g_hero.wall_is_moby = 0;
        if (probe_hero_forward_collision(0.7f, 4.0f, &g_hero.wall_probe_distance)) {
            g_hero.wall_normal_pitch =
                fast_atan2(coll_hit_result.normal.f[2], vector_length_xy(coll_hit_result.normal.f));
            if (coll_hit_result.moby != 0) {
                g_hero.wall_is_moby = 1;
                if (is_crate_moby(coll_hit_result.moby))
                    g_hero.wall_is_crate = 1;
            }
        }
    }
    /* An edge ahead, with a drop of 2 units or more under the feet: the ray starts 1 unit over them. */
    if (level_frame_counter % 5 == 0) {
        g_hero.edge_ahead = 0;
        g_hero.edge_drop_depth = 0.0f;
        if (g_hero.grounded_frames) {
            transform_hero_local_offset_to_world(&above, 1.1f, 0.0f, 1.0f);
            transform_hero_local_offset_to_world(&below, 1.1f, 0.0f, -20.0f);
            if (below.f[2] < 0.5f)
                below.f[2] = 0.5f;
            depth = 20.0f;
            ground = coll_line(&above, &below, COLL_NO_SHAPES, g_hero.moby, 0);
            if (ground)
                depth = fast_vec_dist(&above, &coll_hit_result.point);
            if (!ground || depth > 3.0f) {
                /* Goes forward in steps of 0.1 until the hero would no longer touch the ground: how far the edge is. */
                for (out = -0.4f; out < 0.5f; out += 0.1f) {
                    transform_hero_local_offset_to_world(&at, 1.1f + out, 0.0f, 0.0f);
                    if (!coll_sphere(g_hero.capsule_radius, &at, COLL_NO_SHAPES, 0)) {
                        g_hero.edge_ahead = 1;
                        if (!ground)
                            g_hero.edge_drop_depth = 20.0f;
                        else
                            g_hero.edge_drop_depth = depth;
                        g_hero.edge_probe_offset = g_hero.capsule_radius + out;
                        if (g_hero.edge_probe_offset < 0.0f)
                            g_hero.edge_probe_offset = 0.0f;
                        break;
                    }
                }
            }
        }
    }
#if HERO_HAS_HOVERBOARD
    /* The board goes along, 0.21 off along the hero's own up. */
    if ((unsigned)(g_hero.state.control_mode - HERO_MODE_OLD_HOVERBOARD) < 2 && g_hero.hoverboard_moby) {
        qcopy(&g_hero.hoverboard_moby->pos, &g_hero.motion.pos);
        above.q = 0;
        above.f[2] = 0.21f;
        transform_vector_by_basis(&above, &above, &g_hero.moby->rot_row0);
        euler_to_matrix(rotation, hero_bob_attach_euler);
        transform_vector(&above, &above, rotation);
        FastVecAdd(&g_hero.hoverboard_moby->pos, &g_hero.hoverboard_moby->pos, &above);
        copy_matrix_rotation(moby_rotation, &g_hero.moby->rot_row0);
        multiply_matrix(combined, moby_rotation, rotation);
        copy_matrix3x4(&g_hero.hoverboard_moby->rot_row0, combined);
    }
#endif
