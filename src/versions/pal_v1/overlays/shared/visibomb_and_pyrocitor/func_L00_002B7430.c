/* The PAL v1.00 version. The shared one, in src/overlays/shared/visibomb_and_pyrocitor.c, says what it does. */
void visibomb_missile_update(Moby *m) {
    Vec4 last_pos;
    Vec4 bounce;
    Vec4 up;
    Vec4 velocity;
    Vec4 edge;
    HitInfo hit;
    Vec4 place;
    VisibombMissileVars *vars = (VisibombMissileVars *)m->pvars;
    int hit_hero = 0;

    up.q = 0;
    up.f[2] = g_frame_time * 8.0f;
    bounce.q = up.q;
    up.q = 0;
    up.f[2] = 1.0f;
    visibomb_occlusion_skip_flag = 1;
    visibomb_missile_cam_flag = 1;
    jet_camera_mode();
    visibomb_view_active_flag = 1;
    force_help_message(6, 0);
    vars->timer--;
    if (!(-MISSILE_END_FRAMES < vars->timer) || g_hero.state.current == HERO_STATE_HURT ||
        g_hero.state.current == HERO_STATE_DYING || g_hero.state.current == HERO_STATE_STAND_STILL ||
        g_hero.state.control_mode == HERO_MODE_FALL || g_hero.state.control_mode == HERO_MODE_JUMP ||
        g_hero.state.control_mode == HERO_MODE_LEDGE || g_hero.state.control_mode > HERO_MODE_CROUCH ||
        g_hero.state.control_mode == HERO_MODE_HURT || g_hero.state.control_mode == HERO_MODE_PUSHBACK ||
        g_hero.state.control_mode == 16 || g_hero.state.control_mode == HERO_MODE_LAND ||
        g_hero.state.current == HERO_STATE_APPROACH_TARGET_POSE || g_hero.grounded_frames == 0 ||
        (((Moby *)g_hero.ground_moby) != 0 && (((Moby *)g_hero.ground_moby)->oclass == MOBY_CLASS_TELEPORTER_318 ||
                                               ((Moby *)g_hero.ground_moby)->oclass == MOBY_CLASS_TELEPORTER_1135))) {
        terminate_visibomb_missile(m, vars);
        return;
    }
    if (vars->timer < 0) {
        if (vars->camera != 0)
            update_orbit_camera_from_target_moby((void *)vars->camera, m);
        moby_restore_globals_state(m, 0);
        update_attached_moby_transform(m, vars);
        return;
    }
    {
        float speed = visibomb_missile_default_speed_gp * g_frame_time;
        if (g_controller_state.held & PAD_CROSS)
            speed = visibomb_missile_boost_speed * g_frame_time;
        vars->wanted_speed += (speed - vars->wanted_speed) * visibomb_missile_speed_blend;
        vars->speed += (vars->wanted_speed - vars->speed) * visibomb_missile_speed_follow;
        if (visibomb_missile_boost_speed * g_frame_time < vars->speed)
            vars->speed = visibomb_missile_boost_speed * g_frame_time;
    }
    Sound_SetPitchBend(vars->sound, truncate_float_to_s32(
                                        (vars->wanted_speed - visibomb_missile_default_speed_gp * g_frame_time /
                                                                  (visibomb_missile_boost_speed * g_frame_time -
                                                                   visibomb_missile_default_speed_gp * g_frame_time)) *
                                        visibomb_missile_pitch_range));
    if (vars->timer > 0) {
        if (vars->timer < MISSILE_FRAMES - scale_ticks(5)) {
            float pitch;
            float dx = g_hero.stick_x - vars->turn_x;
            float dy = g_hero.stick_y - vars->turn_y;
            float follow = frame_scale * 0.1f;
            float roll_follow = frame_scale * 0.06f;
            float turn = frame_scale * 0.0122718466f;
            vars->turn_x += dx * follow;
            vars->turn_y += dy * follow;
            m->rot.x += (vars->turn_x - m->rot.x) * roll_follow;
            pitch = FastSubRots(m->rot.y, vars->turn_y * turn);
            m->rot.y = pitch;
            if (DEG(90) <= pitch) {
                m->rot.y = 1.56979632f;
            } else if (pitch <= -DEG(90)) {
                m->rot.y = -1.56979632f;
            }
            m->rot.z = FastSubRots(m->rot.z, vars->turn_x * (frame_scale * 0.0122718466f));
            add_ground_shadow(m, 0.2f);
        }
    }
    BuildSphericalOffset(&velocity, vars->speed, m->rot.z, -m->rot.y);
    qcopy(&last_pos, &m->pos);
    FastVecAdd(&m->pos, &m->pos, &velocity);
    if (MISSILE_FRAMES - scale_ticks(60) < vars->timer) {
        float lowest = probe_ground_height(&m->pos, 0, 0.5f) + vars->ground_height;
        if (m->pos.z < lowest) {
            if (g_coll_hit_moby == 0 ||
                (g_coll_hit_moby->pclass != 0 && g_coll_hit_moby->pclass->type == MOBY_TYPE_CREATURE)) {
                float turn = fast_atan2(vars->speed, ApproachValue(&m->pos.z, lowest, g_frame_time * 6.0f));
                if (g_frame_time * DEG(90) < turn)
                    turn = g_frame_time * DEG(90);
                m->rot.y -= turn;
            }
        }
    }
    if (m->pos.x < 4.5f || 1018.5f < m->pos.x || m->pos.y < 4.5f || 1018.5f < m->pos.y || m->pos.z < 4.5f ||
        1018.5f < m->pos.z) {
        terminate_visibomb_missile(m, vars);
        return;
    }
    update_attached_moby_transform(m, vars);
    {
        Moby *ignored = m;
        build_axis_rotation_quaternion(
            &vars->fin[0]->quat, 1,
            -(vars->turn_y * 0.5f + absolute_float(vars->turn_x / 3.0f) + (vars->turn_x - m->rot.x) * 1.1f) * 0.7f);
        build_axis_rotation_quaternion(
            &vars->fin[1]->quat, 1,
            -(vars->turn_y * 0.5f + absolute_float(vars->turn_x / 3.0f) - (vars->turn_x - m->rot.x) * 1.1f) * 0.7f);
        hit.source = m;
        hit.flags = 0x830000;
        hit.damage = 6.0f;
        hit.has_push = 1;
        hit.push.q = velocity.q;
        vec_set_length_xy(&hit, &hit, 1.0f);
        hit.kind = 3;
        hit.push.f[3] = HIT_PUSH_MARK;
        hit.push.f[2] = 1.0f;
        hit.strength = 2;
        hit.source_class = (*(unsigned short *)&m->oclass);
        /* at the start it may not hit the hero */
        if (MISSILE_FRAMES - 40 < vars->timer)
            ignored = g_hero.moby;
        if (coll_line_r3(&last_pos, &m->pos, 0, ignored, &hit)) {
            if (coll_hit_result.moby != 0) {
                hit_hero = 0;
                if (coll_hit_result.moby == (int)g_hero.moby)
                    hit_hero = 1;
                m->command = MISSILE_HIT_MOBY;
                qcopy(&m->pos, &coll_hit_result.point);
                FastVecSub(&edge, &coll_hit_result.velocity_end, &coll_hit_result.velocity_start);
                vec_scale_to_length(&edge, &edge, 1.0f);
                reflect_vector(&bounce, &velocity, &coll_hit_result.normal);
                vec_scale_to_length(&bounce, &bounce, g_frame_time + g_frame_time);
                vec_scale_to_length(&up, &coll_hit_result.normal, 1.0f);
                if (vars->sound != -1) {
                    STOP_VOICE_OF(m, vars->sound)
                }
                vars->sound = -1;
            } else if (coll_hit_result.unk1C > 0) {
                m->command = MISSILE_HIT_WALL;
                qcopy(&m->pos, &coll_hit_result.point);
                FastVecSub(&edge, &coll_hit_result.velocity_end, &coll_hit_result.velocity_start);
                vec_scale_to_length(&edge, &edge, 1.0f);
                reflect_vector(&bounce, &velocity, &coll_hit_result.normal);
                vec_scale_to_length(&bounce, &bounce, g_frame_time + g_frame_time);
                vec_scale_to_length(&up, &coll_hit_result.normal, 1.0f);
                if (vars->sound != -1) {
                    STOP_VOICE_OF(m, vars->sound)
                }
                vars->sound = -1;
            }
        } else if (vars->timer == 0) {
            terminate_visibomb_missile(m, vars);
            return;
        }
    }
    if (vars->timer < MISSILE_FRAMES - scale_ticks(60)) {
        if (g_controller_state.pressed & PAD_CIRCLE) {
            m->command = MISSILE_HIT_WALL;
            if (vars->sound != -1) {
                STOP_VOICE_OF(m, vars->sound)
            }
            vars->sound = -1;
        }
    }
    if (m->command != MISSILE_FLIES) {
        int i;
        int count;
        if (hit_hero == 0) {
            spawn_explosion(m, &bounce, 0, 0.0f, 0.0f, 10, 3, 16, 4.0f, 2.0f, 0.0f, 1.0f, 1, 20.0f, 1, 1, -1, 0);
            count = coll_sphere_mobys_r(&m->pos, 4.0f, 16, m, 0);
            place.q = ((Vec4 *)&m->pos)->q;
            SendRadialMessageToMobys(m, &place, coll_sphere_moby_hits, count, 0, 0x830000, 3, 2, 6.0f, 1.0f, 1.0f);
        }
        m->flags |= MOBY_HIDDEN;
        vars->speed = frame_scale * 0.0199999996f;
        vars->turn_x = vars->turn_x * 0.00999999978f;
        if (MISSILE_FRAMES - scale_ticks(30) < vars->timer) {
            vars->timer = -MISSILE_END_FRAMES;
        } else {
            vars->timer = -1;
        }
        qcopy(&place, &m->pos);
        for (i = 4; i >= 0; i--) {
            qcopy(&m->pos, &place);
            add_random_offset_to_vector_xyz(&m->pos, 1.5f);
            spawn_moby_particle_and_glow_burst(m, 1);
            qcopy(&m->pos, &place);
        }
        velocity.f[0] = 0.0f;
        m->command = MISSILE_FLIES;
    }
    if (vars->camera != 0)
        update_orbit_camera_from_target_moby((void *)vars->camera, m);
}
