/* Steers the velocity toward move_yaw and target_speed, by step at most in a frame. Turning back is quicker: step
   times 1.5 across the way they go, up to 3 against it. In a jump against something that blocks them the hero only
   gets 2.1 units a second. Where down is not straight down only the length changes, and the velocity goes the way
   they face. The body of steer_hero_planar_velocity, for every level: see hero_features.h. */
    float change[4];
    Vec4 impulse;
    float speed, turn, wanted_length, length;

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN: {
            Vec4 *source;
            float yaw = g_hero.motion.move_yaw;

            speed = g_hero.target_speed;
            if (g_hero.state.control_mode == HERO_MODE_JUMP) {
                if (g_hero.on_no_walk_moby == 0 && g_hero.jump_blocked_ahead != 0 && g_hero.wall_hit != 0) {
                    speed = g_frame_time * 2.1f; /* no climbing up a wall by jumping at it (assumed) */
                }
            }
            if (g_hero.on_no_walk_moby != 0) {
                if (g_hero.state.current == HERO_STATE_DOUBLE_JUMP && g_frame_time < speed)
                    speed = g_frame_time;
            }
            /* First the velocity to go to, then how it differs from the one there is. */
            change[0] = FastCos(yaw) * speed;
            change[1] = FastSin(yaw) * speed;
            change[2] = g_hero.motion.velocity.f[2];
            /* From -1 for the same way to 1 for back, and from that a factor of the step: 1 to 3. */
            turn = -(g_hero.motion.velocity.f[0] * change[0] + g_hero.motion.velocity.f[1] * change[1]);
            wanted_length = vector_length_xy(change);
            length = vector_length_xy(&g_hero.motion.velocity);
            if (wanted_length == 0.0f) {
                turn = 0.0f;
            } else if (length == 0.0f) {
                turn = 0.0f;
            } else {
                turn /= wanted_length;
                turn /= length;
            }
            turn = turn + 1.0f;
            turn *= 1.5f;
            if (g_hero.state.current == HERO_STATE_THRUSTER_HOVER) {
                if (1.7f < turn)
                    turn = 1.7f;
                if (turn < 1.0f)
                    turn = 1.0f;
            } else {
                if (3.0f < turn)
                    turn = 3.0f;
                if (turn < 1.0f)
                    turn = 1.0f;
            }
            step *= turn;
            FastVecSub(change, change, &g_hero.motion.velocity);
            if (step < vector_length_xy(change))
                vec_set_length_xy(change, change, step);
            FastVecAdd(&g_hero.motion.velocity, &g_hero.motion.velocity, change);
#if HERO_HAS_ICE
            qcopy(&g_hero.motion.resolved_velocity_xy, &g_hero.motion.velocity);
#endif
            source = &g_hero.move_impulse; /* KEPT: the pointer; the copy is made through it */
            impulse = *source;
            /* A push does not count as walking. */
            g_hero.ground_speed = g_hero.motion.forward_speed - forward_component(&impulse);
            break;
        }
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT: {
            float flat_speed = gravity_length_xy(g_hero.motion.velocity.f);

            ApproachValue(&flat_speed, g_hero.target_speed, step);
            set_gravity_relative_vector_length_xy(g_hero.motion.velocity.f, g_hero.motion.velocity.f, 0.0f);
            add_hero_forward_offset(&g_hero.motion.velocity, &g_hero.motion.velocity, flat_speed);
            break;
        }
    }
