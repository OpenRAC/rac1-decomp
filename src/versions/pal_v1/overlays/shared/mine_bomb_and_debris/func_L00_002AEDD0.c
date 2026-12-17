/* Adapted from Lombyte's project (GPL-3.0). */
void bomb_update(Moby *m) {
    FlashLight flash = bomb_blast_fx;
    Vec4 delta;
    Vec4 last_pos;
    Vec4 blast_velocity;
    Vec4 away;
    Vec4 part;
    BombVars *vars;

    away.q = 0;
    away.f[2] = g_frame_time * 2.0f;
    blast_velocity.q = away.q;
    away.q = 0;
    away.f[2] = 1.0f;
    vars = (BombVars *)m->pvars;
    if ((g_hero.items[0].moby == 0 || g_hero.items[0].moby->oclass != MOBY_CLASS_BOMB_GLOVE) &&
        m->state == BOMB_IN_HAND) {
        DeleteMoby(m);
        return;
    }
    if (g_hero.vehicle_mode != 0 && m->state == BOMB_IN_HAND) {
        DeleteMoby(m);
        return;
    }
    if ((g_hero.hide_hero != 0 || g_hero.hide_item != 0) && m->state == BOMB_IN_HAND) {
        m->flags |= MOBY_NO_ANIM | MOBY_HIDDEN;
    } else {
        m->flags &= ~(MOBY_NO_ANIM | MOBY_HIDDEN);
    }
    if (vars->owner->oclass == MOBY_CLASS_BOMB_GLOVE && vars->released == 0 && FastVecLength(&vars->velocity) > 0.0f) {
        if (g_hero.ground_moby == 0 || get_moby_pvars_link(g_hero.ground_moby) == 0) {
            predict_throw_landing(vars, m, PREDICT_ANY);
        } else if (predict_throw_landing(vars, m, PREDICT_MOVING_GROUND) == 0) {
            predict_throw_landing(vars, m, PREDICT_HIDE_ON_MOVING_GROUND);
        }
    }
    if (m->state == BOMB_FLIES) {
        Vec4 pale;
        float left;
        int red;
        int green;
        int blue;

        pale.q = 0;
        pale.f[0] = 128.0f;
        pale.f[1] = 128.0f;
        pale.f[2] = 128.0f;
        pale.f[3] = 255.0f;
        FastDecTimer(&vars->glow_timer);
        left = IntToFloat(vars->glow_timer) / IntToFloat(scale_ticks(30));
        red = truncate_float_to_s32((pale.f[0] - 255.0f) * left + 255.0f);
        green = truncate_float_to_s32((pale.f[1] - 64.0f) * left + 64.0f);
        blue = truncate_float_to_s32((pale.f[2] - 64.0f) * left + 64.0f);
        m->glow_color = (blue << 16) | (0xFF << 24) | (green << 8) | red;
        if (vars->water_frames == 0) {
            if ((level_frame_counter & 7) == 0) {
                int i;

                for (i = 0; i < bomb_trail_spark_count; i++) {
                    Vec4 velocity;
                    Vec4 velocity2;
                    Vec4 jitter;
                    int color;
                    int color_end;
                    int frames_a;
                    int frames_b;
                    int frames_c;

                    FastVecScale(&velocity, &vars->velocity, bomb_trail_spark_speed_scale);
                    random_vector(jitter.f, 0.0f, bomb_trail_spark_jitter * g_frame_time);
                    FastVecAdd(&velocity, &jitter, &velocity);
                    clear_u64_value(velocity2.f);
                    velocity.f[3] =
                        random_float_between(bomb_trail_spark_start_size_min, bomb_trail_spark_start_size_max);
                    velocity2.f[3] = random_float_between(bomb_trail_spark_end_size_min, bomb_trail_spark_end_size_max);
                    color = FastTweenColor(bomb_trail_spark_lower_color_a, bomb_trail_spark_lower_color_b,
                                           random_float_between(0.0f, 1.0f));
                    color_end = FastTweenColor(bomb_trail_spark_upper_color_a, bomb_trail_spark_upper_color_b,
                                               random_float_between(0.0f, 1.0f));
                    frames_a = truncate_float_to_s32(multiply_global_factor(
                        (float)bomb_trail_spark_ticks1 * random_float_between(0.0f, 1.0f) + 1.0f));
                    frames_b = truncate_float_to_s32(multiply_global_factor(
                        (float)bomb_trail_spark_ticks2 *
                        (random_float_between(-bomb_trail_spark_time_jitter, bomb_trail_spark_time_jitter) + 1.0f)));
                    frames_c = truncate_float_to_s32(multiply_global_factor(
                        (float)bomb_trail_spark_ticks3 *
                        (random_float_between(-bomb_trail_spark_time_jitter, bomb_trail_spark_time_jitter) + 1.0f)));
                    velocity2.f[2] -= bomb_trail_spark_gravity * g_frame_time_sq * (float)frames_b;
                    PartType02Spawn(&m->pos, &velocity, &velocity2, color, color_end, frames_a, frames_b, frames_c,
                                    bomb_trail_spark_texture);
                }
            }
        }
        {
            HitInfo hit;

            m->rot.x = FastAddRots(m->rot.x, g_frame_time * DEG(120));
            m->rot.y = FastAddRots(m->rot.y, g_frame_time * DEG(450));
            qcopy_nc(&last_pos, &m->pos);
            FastVecAdd(&m->pos, &m->pos, &vars->velocity);
            if (vars->water_frames == 0) {
                vars->velocity.f[2] -= g_frame_time_sq * BOMB_GRAVITY;
            } else {
                vars->velocity.f[2] -= g_frame_time_sq * BOMB_GRAVITY / 10.0f;
                if (random_integer_below(scale_ticks(6) - 1) == 0) {
                    float surface = resolve_camera_surface_height((float *)&m->pos, &hit);

                    FastVecScale(&hit, &vars->velocity, 0.25f);
                    PartType34Spawn(&m->pos, &hit, random_float_between(0.05f, 0.1f) * 210000.0f, surface);
                }
            }
            hit.source = m;
            hit.flags = HIT_FROM_HERO;
            if (vars->fuse < scale_ticks(300) - scale_ticks(10)) {
                /* By now it can also hurt the hero. (assumed) */
                hit.flags |= 1;
            }
            hit.has_push = 1;
            hit.damage = 2.0f;
            qcopy(&hit, &vars->velocity);
            vec_set_length_xy(&hit, &hit, 1.0f);
            hit.push.f[2] = 1.0f;
            hit.push.f[3] = HIT_PUSH_MARK;
            hit.kind = 2;
            hit.source_class = m->oclass;
            hit.strength = 1;
            if (vars->water_frames != 0) {
                vars->water_frames++;
            }
            if (coll_line(&last_pos, &m->pos, 0x10, (int)m, (int)&hit)) {
                if (vars->water_frames == 0 && CollType() == GROUND_WATER && vars->velocity.f[2] < 0.0f) {
                    Vec4 p;
                    Vec4 vel;
                    Moby *splash;
                    int i;

                    pool_splash(water_patches, water_patch_count, 1, m->pos.x, m->pos.y, 0.5f, -0.35f);
                    vars->water_frames = 1;
                    clear_u64_value(vars->velocity.f);
                    vars->velocity.f[2] = g_frame_time * -1.5f;
                    p.f[0] = m->pos.x;
                    p.f[1] = m->pos.y;
                    p.f[2] = collision_hit_z[0];
                    splash = (Moby *)spawn_burst_moby(&p, 2.0f);
                    if (splash != 0) {
                        splash->alpha = 112;
                    }
                    for (i = 0; i < 16; i++) {
                        float angle = random_angle_radians();
                        float r = random_float_between(g_frame_time * 0.0f, g_frame_time * 3.0f);
                        int n;

                        vel.f[0] = FastCos(angle) * r;
                        vel.f[1] = FastSin(angle) * r;
                        vel.f[2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 6.5f);
                        n = random_int_between(90, 120);
                        PartType35Spawn(&p, &vel, random_integer_below(2), n);
                    }
                } else if (vars->water_frames != 0 || CollType() != GROUND_WATER) {
                    if (HIT_MOBY != 0) {
                        if ((HIT_MOBY != g_hero.moby && HIT_MOBY != vars->owner) ||
                            vars->fuse < scale_ticks(300) - scale_ticks(10)) {
                            if ((int)HIT_MOBY->update != bomb_hit_skip_update_fn ||
                                HIT_MOBY->oclass == MOBY_CLASS_METROPOLIS_TRAIN_LOCOMOTIVE) {
                                CollisionHit *found = &coll_hit_result;

                                m->command = 1;
                                qcopy(&m->pos, &found->point);
                                reflect_vector(&blast_velocity, &vars->velocity, &found->normal);
                                vec_scale_to_length(&blast_velocity, &blast_velocity, g_frame_time * 2.0f);
                                vec_scale_to_length(&away, &found->normal, 1.0f);
                            }
                        }
                    } else if (coll_hit_result.unk1C > 0) {
                        CollisionHit *found = &coll_hit_result;

                        m->command = 1;
                        qcopy(&m->pos, &found->point);
                        reflect_vector(&blast_velocity, &vars->velocity, &found->normal);
                        vec_scale_to_length(&blast_velocity, &blast_velocity, g_frame_time * 2.0f);
                        vec_scale_to_length(&away, &found->normal, 1.0f);
                    }
                }
            } else if (FastDecTimer(&vars->fuse)) {
                m->command = 1;
                FastVecAdd(&blast_velocity, &blast_velocity, &vars->velocity);
            }
            if (m->command != 0) {
                float scale = IntToFloat(gold_weapon_purchased[ITEM_BOMB_GLOVE]) + 1.0f;
                float distance;
                Vec4 way;
                int i;

                FastVecScale(&blast_velocity, &blast_velocity, scale);
                FastVecSub(&delta, g_debug_camera, &m->pos);
                distance = FastVecLength(&delta);
                if (vars->water_frames < scale_ticks(20)) {
                    int n;

                    n = coll_sphere_mobys_v(&m->pos, 0x10, m, 0, scale * 0.5f);
                    way = *(Vec4 *)&m->pos;
                    SendRadialMessageToMobys(m, &way, coll_sphere_moby_hits, n, 0, HIT_FROM_HERO, 2, 1, 2.0f, 1.0f,
                                             1.0f);
                    m->state = BOMB_BLAST;
                }
                {
                    int k;

                    for (k = 0; k < 10; k++) {
                        Vec4 t;
                        float along;

                        t.q = 0;
                        t.f[0] = random_float_between(-1.0f, 1.0f);
                        t.f[1] = random_float_between(-1.0f, 1.0f);
                        way.q = t.q;
                        along = FastVecDot(&way, &away);
                        vec_scale_to_length(&part, &away, along);
                        FastVecSub(&way, &way, &part);
                        vec_scale_to_length(&part, &away, random_float_between(0.0f, 1.0f));
                        FastVecAdd(&way, &way, &part);
                        vec_scale_to_length(&way, &way, scale * random_float_between(3.5f, 6.5f) * g_frame_time);
                        FastVecAdd(&way, &way, &blast_velocity);
                        SpawnFallingSpark((char *)&m->pos, (char *)&way,
                                          random_int_between(scale_ticks(60), scale_ticks(120)), 0,
                                          gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                    }
                }
                if (vars->water_frames < scale_ticks(20)) {
                    Vec4 t;
                    float g;
                    int red;
                    int green;
                    int blue;
                    int count;

                    {
                        int k;

                        for (k = 0; k < 4; k++) {
                            float along;

                            t.q = 0;
                            t.f[0] = random_float_between(-1.0f, 1.0f);
                            t.f[1] = random_float_between(-1.0f, 1.0f);
                            way.q = t.q;
                            along = FastVecDot(&way, &away);
                            vec_scale_to_length(&part, &away, along);
                            FastVecSub(&way, &way, &part);
                            vec_scale_to_length(&part, &away, random_float_between(0.0f, 1.0f));
                            FastVecAdd(&way, &way, &part);
                            vec_scale_to_length(&way, &way, scale * random_float_between(6.5f, 10.0f) * g_frame_time);
                            FastVecAdd(&way, &way, &blast_velocity);
                            SpawnFallingSpark((char *)&m->pos, (char *)&way,
                                              random_int_between(scale_ticks(60), scale_ticks(90)), 1,
                                              gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                        }
                    }
                    t.q = 0;
                    t.f[0] = random_float_between(-1.0f, 1.0f);
                    t.f[1] = random_float_between(-1.0f, 1.0f);
                    t.f[2] = random_float_between(-1.0f, 1.0f);
                    way.q = t.q;
                    delta.f[2] += distance * 0.5f;
                    vec_scale_to_length(&way, &way, distance / 5.0f * g_frame_time);
                    vec_scale_to_length(&delta, &delta, distance * 2.0f * g_frame_time);
                    FastVecAdd(&way, &way, &delta);
                    clamp_vec_length(&way, &way, g_frame_time * 10.0f);
                    SpawnFallingSpark((char *)&m->pos, (char *)&way,
                                      random_int_between(scale_ticks(60), scale_ticks(90)), 1,
                                      gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                    if (distance < 6.0f) {
                        count = truncate_float_to_s32(distance) + 1;
                    } else {
                        count = 4;
                    }
                    g = 0.0f;
                    if (distance < 7.0f) {
                        g = 7.0f - distance;
                    }
                    for (i = 0; i < count; i++) {
                        float speed = scale * random_float_between(8.0f, 10.0f) * g_frame_time - g * g_frame_time;
                        BlastColors colors = bomb_blast_colors;
                        BlastColors end_colors = bomb_blast_fade_colors;

                        PartType11Spawn(&m->pos, &blast_velocity,
                                        swap_packed_color_channels(colors.color[random_integer_below(6)],
                                                                   gold_weapon_purchased[ITEM_BOMB_GLOVE]),
                                        swap_packed_color_channels(end_colors.color[random_integer_below(6)],
                                                                   gold_weapon_purchased[ITEM_BOMB_GLOVE]),
                                        scale * 400000.0f, random_int_between(scale_ticks(15), scale_ticks(20)),
                                        random_int_between(scale_ticks(25), scale_ticks(30)), 0, 0, speed);
                    }
                    if (distance > 9.0f) {
                        int r;
                        int green;
                        int blue;

                        spawn_randomly_rotated_colored_moby(m, &m->pos, &blast_velocity, scale * 4.0f, scale_ticks(15),
                                                            127, 127, 127, 32);
                        r = 127;
                        green = 32;
                        blue = 0;
                        swap_color_channel_words(&r, &green, &blue, gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                        spawn_randomly_rotated_colored_moby(m, &m->pos, &blast_velocity, scale * 4.0f, scale_ticks(24),
                                                            r, green, blue, 32);
                    }
                    red = 127;
                    green = 63;
                    blue = 0;
                    swap_color_channel_words(&red, &green, &blue, gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                    spawn_randomly_rotated_colored_moby(m, &m->pos, &blast_velocity, scale * 4.0f, scale_ticks(20), red,
                                                        green, blue, 48);
                    red = 96;
                    green = 16;
                    blue = 0;
                    swap_color_channel_words(&red, &green, &blue, gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                    spawn_randomly_rotated_colored_moby(m, &m->pos, &blast_velocity, scale * 3.5f, scale_ticks(27), red,
                                                        green, blue, 64);
                    red = 32;
                    green = 0;
                    blue = 0;
                    swap_color_channel_words(&red, &green, &blue, gold_weapon_purchased[ITEM_BOMB_GLOVE]);
                    spawn_randomly_rotated_colored_moby(m, &m->pos, &blast_velocity, scale * 3.0f, scale_ticks(29), red,
                                                        green, blue, 32);
                }
                if (vars->water_frames >= scale_ticks(20)) {
                    float surface;

                    m->pos.z += 1.0f;
                    surface = resolve_camera_surface_height((float *)&m->pos, &way);
                    m->pos.z -= 1.0f;
                    {
                        int i;

                        for (i = 0; i < 150; i++) {
                            Vec4 u;
                            Vec4 t;

                            t.q = 0;
                            t.f[0] = random_float_between(-1.0f, 1.0f);
                            t.f[1] = random_float_between(-1.0f, 1.0f);
                            t.f[2] = random_float_between(-0.5f, 2.0f);
                            u.q = t.q;
                            vec_scale_to_length(&u, &u,
                                                scale * random_float_between(g_frame_time * 4.0f, g_frame_time * 8.0f));
                            PartType34Spawn(&m->pos, &u, random_float_between(0.05f, 0.1f) * 210000.0f, surface);
                        }
                    }
                }
                vars->velocity.f[0] = 0.0f;
                m->command = 0;
                if (vars->water_frames >= scale_ticks(20)) {
                    Sound_PlayClassSound(22, 0, (int)m, 0);
                } else if (gold_weapon_purchased[ITEM_BOMB_GLOVE] != 0) {
                    Moby_PlaySound(1, 0, (int)m);
                } else {
                    Moby_PlaySound(0, 0, (int)m);
                }
                if (vars->water_frames != 0) {
                    float water_z;
                    float ground_z;
                    /* Water colour, and the tick count spawn_gravity_floor_burst_particle stores in each droplet. */
                    int red = 96;
                    int green = 96;
                    int blue = 127;
                    /* KEPT: the third argument of the splash, as a variable: it is one more instruction when GCSE sizes
                       its expression table, and that size orders the stack slots of five cached addresses. With a
                       plain 0 at the call those slots change places (39 bytes). */
                    int delay = 0;

                    way = *(Vec4 *)&m->pos;
                    way.f[2] += 3.5f;
                    water_z = probe_ground_height(&way, 0, 0.5f);
                    ground_z = probe_ground_height_flag20(&way);
                    if (water_z != ground_z && water_z - ground_z < 1.2f) {
                        Vec4 velocity2;
                        Vec4 w;
                        int i;
                        int j;

                        for (i = 0; i < 100; i++) {
                            float r;
                            float angle;

                            w.q = 0;
                            w.f[0] = random_float_between(g_frame_time * -0.75f, g_frame_time * 0.75f);
                            w.f[1] = random_float_between(g_frame_time * -0.75f, g_frame_time * 0.75f);
                            w.f[2] = random_float_between(g_frame_time * 4.0f, g_frame_time * 14.0f);
                            velocity2.q = w.q;
                            r = random_float_between(0.0f, 0.35f);
                            angle = random_angle_radians();
                            w.f[0] = FastCos(angle) * r;
                            w.f[1] = FastSin(angle) * r;
                            w.f[2] = 0.0f;
                            FastVecAdd(&w, &w, &m->pos);
                            w.f[2] = water_z + 0.5f;
                            velocity2.f[2] -= r * g_frame_time * 8.0f;
                            spawn_gravity_floor_burst_particle(&w, &velocity2, delay, random_float_between(0.25f, 1.0f),
                                                               water_z, g_frame_time_sq * 20.0f,
                                                               (0x16 << 24) | (blue << 16) | (green << 8) | red,
                                                               (blue << 16) | (green << 8) | red, 1);
                        }
                        for (j = 0; j < 20; j++) {
                            int c0 = blend_color(0x7F << 24, (0x7F << 24) | (blue << 16) | (green << 8) | red,
                                                 random_float_between(0.25f, 1.0f));
                            int c1 = blend_color(0, ((blue / 2) << 16) | ((green / 2) << 8) | (red / 2),
                                                 random_float_between(0.5f, 1.0f));
                            float size;
                            int life;

                            w.f[0] = random_float_between(-3.0f, 3.0f);
                            w.f[1] = random_float_between(-3.0f, 3.0f);
                            w.f[2] = random_float_between(g_frame_time * 4.0f, g_frame_time * 14.0f);
                            vec_scale_to_length(&w, &w, random_float_between(1.5f, 3.0f) * g_frame_time);
                            w.f[2] = random_float_between(3.0f, 6.0f) * g_frame_time;
                            velocity2 = *(Vec4 *)&m->pos;
                            velocity2.f[2] = water_z;
                            size = random_float_between(31500.002f, 52500.0f);
                            life = random_int_between(scale_ticks(90), scale_ticks(150));
                            spawn_shrinking_effect_particle_with_gravity_and_secondary_spawns(
                                &velocity2, &w, c0, c1, size, life, 1, part_type_textures[11][0], -1);
                        }
                    }
                }
                gCameraLvl.shake[0].amplitude = BLAST_SHAKE(distance, 0.4f - 20.0f * 0.0175f);
                gCameraLvl.shake[0].frames = scale_ticks(25);
                fast_vec_dist(&m->pos, g_hero.motion.pos.f);
                mine_camera_blast(&flash, &m->pos, 0, 0);
                if (m->state != BOMB_BLAST) {
                    DeleteMoby(m);
                    return;
                }
            }
        }
    } else if (m->state != BOMB_BLAST) {
        int light;

        vars->glow_timer++;
        light = truncate_float_to_s32(FastSin(normalize_angle((float)vars->glow_timer * 0.068f)) * 96.0f) + 0x9F;
        m->glow_color = (light << 16) | (0xFF << 24) | (light << 8) | light;
    }
    if (m->state == BOMB_BLAST) {
        Vec4 p;
        float r;
        int n;

        m->flags |= MOBY_NO_ANIM | MOBY_HIDDEN;
        r = interpolate_scalar_linear(0.5f, (IntToFloat(gold_weapon_purchased[ITEM_BOMB_GLOVE]) + 1.0f) * 3.0f - 0.5f,
                                      IntToFloat(m->command) / (float)scale_ticks(15));
        n = coll_sphere_mobys_v(&m->pos, 0x10, m, 0, r);
        p = *(Vec4 *)&m->pos;
        SendRadialMessageToMobys(m, &p, coll_sphere_moby_hits, n, 0, HIT_FROM_HERO, 2, 1, 2.0f, 1.0f, 1.0f);
        if (++m->command > scale_ticks(15)) {
            DeleteMoby(m);
        }
    }
}
