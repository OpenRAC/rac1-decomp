/* The PAL v1.00 version. The shared one, in src/overlays/shared/morphoray_chicken_and_drones.c, says what it does. */
void morphoray_chicken_update(Moby *m) {
    Vec4A pos;
    Vec4A step;
    Vec4A velocity;
    Vec4A way;
    ChickenVars *vars;
    Hero *hero;
    float anim_speed;
    float away;
    float size;
    float speed;
    float radius;
    float angle;
    int blocked;
    int i;
    int j;
    int count;
    HitMessage *message;

    blocked = 0;
    hero = &g_hero;
    vars = (ChickenVars *)m->pvars;
    anim_speed = m->anim_speed;
    away = fast_atan2(m->pos.x - hero->motion.pos.f[0], m->pos.y - hero->motion.pos.f[1]);
    if (m->state == CHICKEN_STARTS) {
        m->state = CHICKEN_STANDS;
        vars->wait_timer = 0;
        vars->life = -1;
        vars->sound_timer = random_int_between(scale_ticks(120), scale_ticks(300));
        vars->health = 1.0f;
    }
    if (m->state == CHICKEN_GONE) {
        return;
    }
    if (GOLD_MORPH_O_RAY != 0) {
        Manipulator_ApplyScale_v(m, chicken_head_joint, vars->head_scale, 5.0f);
    } else {
        Manipulator_ApplyScale_v(m, chicken_head_joint, vars->head_scale, 7.7f);
    }
    qcopy(&pos, &m->pos);
    /* One that has to go waits until nobody sees it. */
    if (vars->life >= 0 && fast_dec_timer(&vars->life) != 0 && m->visible == 0) {
        DeleteMoby(m);
        return;
    }
    if (vars->life >= 0) {
        if ((0.9f < level_draw_frame_load || 0.9f < cpu_frame_load) && m->visible == 0 && vars->life != -1) {
            if (random_integer_below(199) == 0) {
                DeleteMoby(m);
                return;
            }
            vars->life = random_int_between(20, 30);
        }
        if (1.0f < level_draw_frame_load || 1.0f < cpu_frame_load) {
            if (m->visible != 0) {
                if (random_integer_below(99) == 0) {
                    vars->health = 0.0f;
                } else {
                    vars->life = random_int_between(20, 30);
                }
            } else if (random_integer_below(24) == 0) {
                DeleteMoby(m);
                return;
            }
        }
    }
    if (vars->gold > 0) {
        m->scale += ((IntToFloat(vars->gold) * 3.0f + 1.0f) * m->pclass->scale - m->scale) * 0.1f;
    }
    size = m->scale / m->pclass->scale;
    if (fast_dec_timer(&vars->hurt_timer) != 0) {
        message = (HitMessage *)MobyGetHitMessage(m, -1, 0);
        if (message != 0) {
            Moby_PlaySound(1, 0, m);
            vars->health -= message->damage;
            vars->hurt_timer = scale_ticks(25);
        }
    }
    m->hit_slot = 255;
    if (vars->health < 1.0f) {
        if (vars->gold == 0) {
            for (i = 0; i < truncate_float_to_s32(size) * 20; i++) {
                radius = random_float_between(0.0f, 0.37f) * size;
                angle = random_angle_radians();
                BuildSphericalOffset(&way, radius, angle, random_angle_radians());
                way.z += random_float_between(0.25f, 0.5f) * size;
                FastVecAdd(&way, &way, &pos);
                radius = random_float_between(g_frame_time * 0.1f, g_frame_time) * size;
                angle = random_angle_radians();
                BuildSphericalOffset(&velocity, radius, angle, random_angle_radians());
                spawn_effect_particle_with_target_scalar(&way, &velocity, 0x3F7F7F7F, 0x2F2F2F, size * 150000.0f,
                                                         random_int_between(scale_ticks(30), scale_ticks(57)));
            }
        } else {
            *(VecQuad *)&way = 0;
            way.x = frame_scale * 0.5f;
            way.z = frame_scale * 0.7f;
            way.y = frame_scale * 0.5f;
            *(VecQuad *)&velocity = *(VecQuad *)&way;
            spawn_explosion(m, &velocity, 0, 0.0f, 2.0f, 0, 0, 0, 4.0f, 3.0f, 9.0f, 1.0f, -1, 12.0f, 1, 1, -1,
                            (unsigned char)vars->gold);
            count = coll_sphere_mobys_v(&m->pos, 3.0f, 16, m, 0);
            *(VecQuad *)&way = *(VecQuad *)&m->pos;
            SendRadialMessageToMobys(m, &way, coll_sphere_moby_hits, count, 0, HIT_FROM_HERO, 2, 1, 1.0f, 1.0f, 1.0f);
        }
        count = random_int_between(5, 8);
        if (0.85f < cpu_frame_load || 0.85f < level_draw_frame_load) {
            if (1.0f < cpu_frame_load || 1.0f < level_draw_frame_load) {
                count = 1;
            } else {
                count /= 2;
            }
        }
        for (j = 0; j < count; j++) {
            radius =
                random_float_between(morphoray_chicken_feather_radius_min, morphoray_chicken_feather_radius_max) * size;
            angle = random_angle_radians();
            BuildSphericalOffset(&way, radius, angle, random_angle_radians());
            way.z += morphoray_chicken_feather_lift * size;
            FastVecAdd(&way, &way, &pos);
            angle = random_float_between(morphoray_chicken_feather_speed_min * g_frame_time,
                                         morphoray_chicken_feather_speed_max * g_frame_time);
            BuildSphericalOffset(&velocity, angle, random_angle_radians(),
                                 morphoray_chicken_feather_pitch_spread_degrees * DEG_TO_RAD);
            velocity.z = random_float_between(3.5f, 5.5f) * g_frame_time;
            spawn_feather_moby(m, &way, &velocity);
        }
        Moby_PlaySound(1, 0, m);
        if (vars->life >= 0) {
            DeleteMoby(m);
            return;
        }
        m->collision = 0;
        m->flags = (m->flags & ~MOBY_IS_TARGET) | (MOBY_HIDDEN | MOBY_NO_ANIM);
        vars->gold = 0;
        m->state = CHICKEN_GONE;
        m->command = 0;
        return;
    }
    if (FastDecTimer(&vars->sound_timer) != 0) {
        Moby_PlaySound(random_integer_below(100) >= 75, 0, m);
        vars->sound_timer = random_int_between(scale_ticks(120), scale_ticks(300));
    }
    if (vars->life >= 0) {
        speed = (g_frame_time + g_frame_time) * size;
    } else {
        speed = 0.333f;
    }
    switch (m->state) {
        case CHICKEN_STARTS:
            break;
        case CHICKEN_STANDS:
            if (m->anim_flags & 2) {
                MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
            }
            if (FastDecTimer(&vars->wait_timer) != 0 && vec_distance_xy(&m->pos, &g_hero.motion.pos) < size * 5.0f) {
                step.x = FastCos(m->rot.z) * g_frame_time * size;
                step.y = FastSin(m->rot.z) * g_frame_time * size;
                step.z = 0.0f;
                FastVecAdd(&step, &step, &pos);
                blocked = move_moby_xy_with_collision_constraints(m, &pos, &step, 0, size * 0.2f, size * 0.5f, speed,
                                                                  DEG(15));
                if (blocked != 0 || (FastDiffRots(m->rot.z, fast_atan2(pos.x - m->pos.x, pos.y - m->pos.y)) < DEG(90) &&
                                     fast_vec_dist(&m->pos, &pos) > size * 0.01f)) {
                    m->state = CHICKEN_WALKS;
                    MobyBlendAnimation(m, 3, 0, scale_ticks(10));
                } else {
                    vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                }
            } else if (vec_distance_xy(&m->pos, &g_hero.motion.pos) < size * 5.0f &&
                       DEG(30) < FastDiffRots(away, m->rot.z)) {
                move_moby_xy_with_collision_constraints(m, &pos, &pos, 0, size * 0.2f, size * 0.5f, speed, DEG(15));
                m->state = CHICKEN_TURNS;
                MobyBlendAnimation(m, 3, 0, scale_ticks(10));
            } else {
                move_moby_xy_with_collision_constraints(m, &pos, &pos, 0, size * 0.2f, size * 0.5f, speed, DEG(15));
            }
            break;
        case CHICKEN_TURNS:
            MobySpringTurn(m, &vars->turn_speed, away, g_frame_time_sq * DEG(45), g_frame_time_sq * DEG(90),
                           g_frame_time * DEG(45));
            move_moby_xy_with_collision_constraints(m, &pos, &pos, 0, size * 0.2f, size * 0.5f, speed, DEG(15));
            if (FastDecTimer(&vars->wait_timer) != 0 && vec_distance_xy(&m->pos, &g_hero.motion.pos) < size * 5.0f) {
                step.x = FastCos(m->rot.z) * g_frame_time * size;
                step.y = FastSin(m->rot.z) * g_frame_time * size;
                step.z = 0.0f;
                FastVecAdd(&step, &step, &pos);
                if (absolute_float(probe_ground_height(&step, 0, 0.5f) - step.z) <=
                    (g_frame_time + g_frame_time) * size) {
                    m->state = CHICKEN_WALKS;
                    MobyBlendAnimation(m, 3, 0, scale_ticks(10));
                }
            } else if (FastDiffRots(away, m->rot.z) < DEG(5) ||
                       vec_distance_xy(&m->pos, &g_hero.motion.pos) > size * 6.0f) {
                m->state = CHICKEN_STANDS;
                vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
            }
            break;
        case CHICKEN_WALKS:
            if (vec_distance_xy(&m->pos, &g_hero.motion.pos) > size * 6.0f) {
                m->state = CHICKEN_STANDS;
                vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
                move_moby_xy_with_collision_constraints(m, &pos, &pos, 0, size * 0.2f, size * 0.5f, speed, DEG(15));
            } else if (vec_distance_xy(&m->pos, &g_hero.motion.pos) < size * 3.0f) {
                MobySpringTurn(m, &vars->turn_speed, away, g_frame_time_sq * DEG(45), g_frame_time_sq * DEG(90),
                               g_frame_time * DEG(45));
                step.x = FastCos(m->rot.z) * (g_frame_time + g_frame_time);
                step.y = FastSin(m->rot.z) * (g_frame_time + g_frame_time);
                step.z = 0.0f;
                FastVecAdd(&step, &step, &pos);
                blocked = move_moby_xy_with_collision_constraints(m, &pos, &step, 0, size * 0.2f, size * 0.5f, speed,
                                                                  DEG(15));
                if (blocked == 0 && (DEG(90) < FastDiffRots(m->rot.z, fast_atan2(pos.x - m->pos.x, pos.y - m->pos.y)) ||
                                     fast_vec_dist(&m->pos, &pos) < size * 0.01f)) {
                    m->state = CHICKEN_STANDS;
                    vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                    MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
                } else {
                    m->state = CHICKEN_RUNS;
                    MobyBlendAnimation(m, 2, 0, scale_ticks(10));
                }
            } else {
                MobySpringTurn(m, &vars->turn_speed, away, g_frame_time_sq * DEG(45), g_frame_time_sq * DEG(90),
                               g_frame_time * DEG(45));
                step.x = FastCos(m->rot.z) * g_frame_time * size;
                step.y = FastSin(m->rot.z) * g_frame_time * size;
                step.z = 0.0f;
                FastVecAdd(&step, &step, &pos);
                blocked = move_moby_xy_with_collision_constraints(m, &pos, &step, 0, size * 0.2f, size * 0.5f, speed,
                                                                  DEG(15));
                if (blocked == 0 && (DEG(90) < FastDiffRots(m->rot.z, fast_atan2(pos.x - m->pos.x, pos.y - m->pos.y)) ||
                                     fast_vec_dist(&m->pos, &pos) < size * 0.01f)) {
                    m->state = CHICKEN_STANDS;
                    vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                    MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
                }
            }
            break;
        case CHICKEN_RUNS:
            if (FastDecTimer(&vars->wait_timer) != 0 && vec_distance_xy(&m->pos, &g_hero.motion.pos) > size * 4.0f) {
                MobySpringTurn(m, &vars->turn_speed, away, g_frame_time_sq * DEG(45), g_frame_time_sq * DEG(90),
                               g_frame_time * DEG(45));
                step.x = FastCos(m->rot.z) * g_frame_time * size;
                step.y = FastSin(m->rot.z) * g_frame_time * size;
                step.z = 0.0f;
                FastVecAdd(&step, &step, &pos);
                blocked = move_moby_xy_with_collision_constraints(m, &pos, &step, 0, size * 0.2f, size * 0.5f, speed,
                                                                  DEG(15));
                if (blocked == 0 && (DEG(90) < FastDiffRots(m->rot.z, fast_atan2(pos.x - m->pos.x, pos.y - m->pos.y)) ||
                                     fast_vec_dist(&m->pos, &pos) < size * 0.01f)) {
                    m->state = CHICKEN_STANDS;
                    vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                    MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
                } else {
                    m->state = CHICKEN_WALKS;
                    MobyBlendAnimation(m, 3, 0, scale_ticks(10));
                }
            } else {
                MobySpringTurn(m, &vars->turn_speed, away, g_frame_time_sq * DEG(45), g_frame_time_sq * DEG(90),
                               g_frame_time * DEG(45));
                step.x = FastCos(m->rot.z) * (g_frame_time + g_frame_time) * size;
                step.y = FastSin(m->rot.z) * (g_frame_time + g_frame_time) * size;
                step.z = 0.0f;
                FastVecAdd(&step, &step, &pos);
                blocked = move_moby_xy_with_collision_constraints(m, &pos, &step, 0, size * 0.2f, size * 0.5f, speed,
                                                                  DEG(15));
                if (blocked == 0 && (DEG(90) < FastDiffRots(m->rot.z, fast_atan2(pos.x - m->pos.x, pos.y - m->pos.y)) ||
                                     fast_vec_dist(&m->pos, &pos) < size * 0.01f)) {
                    m->state = CHICKEN_STANDS;
                    vars->wait_timer = random_int_between(scale_ticks(60), scale_ticks(180));
                    MobyBlendAnimation(m, random_integer_below(2) == 0, 0, scale_ticks(5));
                }
            }
            break;
        case CHICKEN_CARRIED:
            if (CarriedMobyUpdate(m, vars->blocks.turn) != 0) {
                m->state = CHICKEN_STARTS;
                ((SuckRecord *)vars->blocks.suck_record)->state = SUCK_FREE;
            }
            if (random_integer_below(4) != 0) {
                return;
            }
            {
                Vec4A *way_at;
                Vec4A *velocity_at;
                way_at = &way;
                radius =
                    random_float_between(morphoray_chicken_feather_radius_min, morphoray_chicken_feather_radius_max) *
                    size;
                angle = random_angle_radians();
                BuildSphericalOffset(way_at, radius, angle, random_angle_radians());
                way.z += morphoray_chicken_feather_lift * size;
                FastVecAdd(way_at, way_at, &pos);
                velocity_at = &velocity;
                angle = random_float_between(morphoray_chicken_feather_speed_min * g_frame_time,
                                             morphoray_chicken_feather_speed_max * g_frame_time);
                BuildSphericalOffset(velocity_at, angle, random_angle_radians(),
                                     morphoray_chicken_feather_pitch_spread_degrees * DEG_TO_RAD);
                velocity.z = random_float_between(3.5f, 5.5f) * g_frame_time;
                spawn_feather_moby(m, way_at, velocity_at);
            }
            return;
    }
    if (blocked == 0) {
        float length;
        float longest;
        FastVecSub(&velocity, &pos, &m->pos);
        length = FastVecLength(&velocity);
        longest = g_frame_time * size;
        if (longest < length) {
            vec_scale_to_length(&velocity, &velocity, longest);
        }
        FastVecAdd(&pos, &m->pos, &velocity);
        if (absolute_float(probe_ground_height_flag20(&pos) - m->pos.z) <= g_frame_time * size) {
            qcopy(&m->pos, &pos);
        }
    } else {
        qcopy(&m->pos, &pos);
    }
    vars->fall_speed += g_frame_time_sq * 9.8f;
    m->pos.z -= vars->fall_speed;
    {
        float ground = probe_ground_height(&m->pos, 0, 0.5f);
        if (m->pos.z < ground && ground < m->pos.z + size * 0.25f) {
            vars->fall_speed = 0.0f;
            m->pos.z = ground;
        }
    }
    if (CollType() == GROUND_WATER) {
        vars->health = 0.0f;
    }
    if (m->state != CHICKEN_CARRIED) {
        float pitch;
        float roll;
        m->pos.z = coll_hit_result_floats[10];
        qcopy(&velocity, &coll_hit_result_floats[16]);
        way.x = velocity.x * FastCos(m->rot.z) + velocity.y * FastSin(m->rot.z);
        way.y = velocity.y * FastCos(m->rot.z) - velocity.x * FastSin(m->rot.z);
        way.z = velocity.z;
        pitch = -fast_atan2(square_root(way.x * way.x + way.z * way.z), way.y);
        roll = fast_atan2(way.z, way.x);
        m->rot.x = FastAddRots(m->rot.x, FastSubRots(pitch, m->rot.x) * (g_frame_time * DEG(360)));
        m->rot.y = FastAddRots(m->rot.y, FastSubRots(roll, m->rot.y) * (g_frame_time * DEG(360)));
    }
    if (m->pos.z < 0.0f) {
        DeleteMoby(m);
    } else {
        m->anim_speed = anim_speed;
    }
}
