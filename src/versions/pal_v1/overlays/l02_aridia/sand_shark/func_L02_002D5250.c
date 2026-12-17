/* The PAL v1.00 version. The shared one, in src/overlays/l02_aridia/sand_shark.c, says what it does. */
void sand_shark_update(Moby *moby) {
    float v0[4];
    float v1[4];
    float v2[4];
    float v3[4];
    float v4[4];
    Vars *d;
    char *m;
    float a;
    float g;
    int hit;

    if (sand_shark_updates_disabled != 0) {
        return;
    }
    *(volatile int *)0x10000010 = 129;
    *(volatile int *)0x10000000 = 0;
    d = ((Vars *)moby->pvars);
    Manipulator_ApplyScale(2.1f, (int)moby, 0, d->blink);
    if (moby->visible != 0 && fast_vec_dist((char *)moby + 16, aridia_camera_pos) < 28.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 22;
    }
    handle_sand_shark_damage_and_targeting(moby);
    *(volatile int *)0x10000000;
    switch (moby->state) {
        case 0:
            if (d->i290 == -1) {
                STUB_printf(sand_shark_no_path_fmt, *(short *)&moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (*(int *)aridia_paths[d->i290] == 0) {
                STUB_printf(sand_shark_empty_path_fmt, *(short *)&moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (d->i288 >= 0) {
                *(int *)(*(char **)((d->i288 << 8) + aridia_mobys_m + 120) + 332) += 1;
            }
            qcopy(d->home, (char *)moby + 16);
            qcopy(d->start, (char *)moby + 16);
            d->s24 = 1;
            d->f20 = 1.0f;
            d->b58 = sand_shark_vars_b58_init;
            d->b5C = 1;
            d->b2E = 1;
            d->b29 = 1;
            d->t25E = 0;
            MoveCtl_Init((char *)&d->i180);
            d->f188 = d->f18C = 2.0f;
            d->i180 = 512;
            d->f184 = 0.5f;
            d->f1A4 = d->f254 * g_frame_time;
            if (func_001160D8() & 1) {
                moby->flags |= 0x8000;
            }
            d->pD0 = &sand_shark_spawn_d0_record;
            if (d->i26C >= 0) {
                if (d->i28C == -1) {
                    DeleteMoby(moby);
                    return;
                }
                moby->pos.z += 10.0f;
                moby->state = 12;
                *(int *)&moby->collision = 0;
                moby->flags |= MOBY_HIDDEN;
                moby->flags &= ~MOBY_IS_TARGET;
                if (moby->next_seq != 0) {
                    MobyBlendAnimation(moby, 0, 0, scale_ticks(3));
                }
            } else if (d->i278 >= 0) {
                d->f18C = 0.2f;
                moby->state = 3;
                if (moby->next_seq != 2) {
                    MobyBlendAnimation(moby, 2, 0, scale_ticks(3));
                }
            } else if (d->i258 >= 0) {
                moby->state = 29;
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                *(int *)&moby->collision = 0;
                moby->flags &= ~MOBY_IS_TARGET;
            } else {
                moby->state = 1;
                if (moby->next_seq != 2) {
                    MobyBlendAnimation(moby, 2, 0, scale_ticks(3));
                }
            }
            break;
        case 29: {
            unsigned char *w = (unsigned char *)(aridia_mobys_m + (d->i258 << 8));
            if (w[32] < 5) {
                break;
            }
            if (g_hero.state.current == HERO_STATE_STAND_STILL) {
                break;
            }
            moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            moby->flags |= MOBY_IS_TARGET;
            *(int *)&moby->collision = *(int *)(*(char **)((char *)moby + 36) + 16);
            d->i258 = -1;
            d->t25C = scale_ticks(5400);
            moby->state = 0;
            moby->pos.z -= sand_shark_sink_depth;
            break;
        }
        case 1:
            FastVecSub(v0, &g_hero.motion.pos, (char *)moby + 16);
            moby->state = 18;
            if (moby->next_seq != 0) {
                MobyBlendAnimation(moby, 0, 0, scale_ticks(3));
            }
            break;
        case 2:
            moby->pos.z += sand_shark_sink_depth;
            qcopy(v0, d->home);
            a = fast_atan2(v0[0] - moby->pos.x, v0[1] - moby->pos.y);
            a = FastAddRots(a, d->f244);
            MobySpringTurn_v((char *)moby, a, &d->f240, 0.05f, 0.3f, 0.04f);
            moby->pos.x += FastCos(moby->rot.z) * g_frame_time;
            moby->pos.y += FastSin(moby->rot.z) * g_frame_time;
            if (fast_dec_timer(&d->i260)) {
                d->i260 = scale_ticks(60);
                a = d->f248 * DEG_TO_RAD;
                d->f244 = random_float_between(-a, a);
            }
            if (moby->visible != 0 && (random_integer_below(255) & 1)) {
                *(u128b *)v1 = *(u128b *)((char *)moby + 16);
                emit_sand_shark_single_particle(v1);
            }
            moby->pos.z -= sand_shark_sink_depth;
            if (d->i214 == 2) {
                if (d->t25E == 0) {
                    break;
                }
                if (random_integer_below(19) != 0) {
                    break;
                }
                moby->state = 21;
                Moby_PlaySound(4, 0, (int)moby);
                if (moby->next_seq != 0) {
                    MobyBlendAnimation(moby, 0, 0, 0);
                }
                d->i274 = -1;
                break;
            }
            if (d->i274 >= 0) {
                if (is_point_in_cuboid(d->tgt, d->i274) == 0 || d->t25E != 0) {
                    if (random_integer_below(9) == 0) {
                        d->i274 = -1;
                    }
                }
                break;
            }
            if (random_integer_below(4) != 0) {
                break;
            }
            d->f244 = d->f248 * DEG_TO_RAD;
            if (d->i284 != 0) {
                d->f244 = d->f244 * (float)d->i284;
            } else if (random_integer_below(0x100) & 1) {
                d->f244 = -d->f244;
            }
            d->i260 = scale_ticks((int)random_float_between(30.0f, 90.0f));
            d->f1A4 = g_frame_time * 4.0f;
            moby->state = 17;
            if (moby->next_seq != 12) {
                MobyBlendAnimation(moby, 12, 0, scale_ticks(3));
            }
            break;
        case 3:
            if (d->i214 == 2) {
                break;
            }
            if (is_point_in_cuboid(d->tgt, d->i278) == 0) {
                break;
            }
            moby->state = 5;
            if (moby->next_seq != 0) {
                MobyBlendAnimation(moby, 0, 0, scale_ticks(3));
            }
            break;
        case 14:
            qcopy(v1, d->tgt);
            hit = 0;
            a = fast_atan2(v1[0] - moby->pos.x, v1[1] - moby->pos.y);
            MobySpringTurn_v((char *)moby, a + d->f244, &d->f240, 0.05f, 0.3f, 0.2f);
            v0[0] = FastCos(moby->rot.z) * 2.0f;
            v0[1] = FastSin(moby->rot.z) * 2.0f;
            v0[2] = 0.0f;
            FastVecAdd(v0, v0, (char *)moby + 16);
            MobySteerToward(moby, &d->i180, v0, v2, 1.0f);
            begin_sand_shark_return_home_if_outside_path(moby);
            if (path_8808(d->i290, (char *)moby + 16, v1, v3) && fast_vec_dist((char *)moby + 16, v3) < d->f294) {
                hit = 1;
            }
            if (d->t25E == 0) {
                moby->state = 18;
                break;
            }
            if (hit) {
                moby->state = 15;
                if (moby->next_seq != 5) {
                    MobyBlendAnimation(moby, 5, 0, scale_ticks(10));
                }
                break;
            }
            if (vec_distance_xy((char *)moby + 16, v1) < 1.5f) {
                moby->state = 6;
                if (moby->next_seq != 1) {
                    MobyBlendAnimation(moby, 1, 0, scale_ticks(10));
                }
                break;
            }
            if (d->i214 == 2) {
                break;
            }
            moby->state = 5;
            if (moby->next_seq != 0) {
                MobyBlendAnimation(moby, 0, 0, scale_ticks(15));
            }
            break;
        case 15: {
            float *ang = (float *)((char *)moby + 72);
            a = fast_atan2(d->tgt[0] - moby->pos.x, d->tgt[1] - moby->pos.y);
            SteerAngleWithVelocity(ang, &d->f240, a, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                   g_frame_time * DEG(360));
            if (d->t25E == 0) {
                moby->state = 18;
                break;
            }
            if (vec_distance_xy((char *)moby + 16, d->tgt) < 1.5f) {
                moby->state = 6;
                if (moby->next_seq != 1) {
                    MobyBlendAnimation(moby, 1, 0, scale_ticks(10));
                }
                break;
            }
            if (d->i214 == 2) {
                break;
            }
            moby->state = 5;
            if (moby->next_seq != 0) {
                MobyBlendAnimation(moby, 0, 0, scale_ticks(15));
            }
            break;
        }
        case 17:
        case 18:
            moby->pos.z += sand_shark_sink_depth;
            g = probe_ground_height((char *)moby + 16, 0, 0.5f);
            if (g < d->home[2]) {
                g = d->home[2];
            }
            qcopy(v0, (char *)moby + 16);
            v0[2] = g;
            ApproachValue((float *)((char *)moby + 24), g, g_frame_time * 4.0f);
            if (g == moby->pos.z) {
                if (moby->next_seq != 12) {
                    MobyBlendAnimation(moby, 12, 0, scale_ticks(5));
                }
                if (moby->state == 17) {
                    moby->state = 22;
                } else {
                    moby->state = 23;
                }
            }
            moby->pos.z -= sand_shark_sink_depth;
            if (scale_ticks(10) < frame_counter_ref) {
                emit_sand_shark_radial_particles(v0, 6);
            }
            break;
        case 19:
        case 20:
        case 21: {
            float z;
            moby->pos.z += sand_shark_sink_depth;
            z = probe_ground_height((char *)moby + 16, 0, 0.5f);
            qcopy(v0, (char *)moby + 16);
            v0[2] = z;
            if (ApproachValue((float *)((char *)moby + 24), z + sand_shark_sink_depth, g_frame_time * 4.0f) == 0.0f) {
                if (moby->state == 19) {
                    moby->state = 5;
                    if (moby->next_seq != 0) {
                        MobyBlendAnimation(moby, 0, 0, scale_ticks(3));
                    }
                } else if (moby->state == 20) {
                    moby->state = 7;
                    if (moby->next_seq != 0) {
                        MobyBlendAnimation(moby, 0, 0, scale_ticks(3));
                    }
                } else {
                    d->f294 = random_float_between(2.0f, 3.5f);
                    d->f1A4 = g_frame_time * 4.0f;
                    moby->state = 14;
                    if (moby->next_seq != 0) {
                        MobyBlendAnimation(moby, 0, 0, scale_ticks(3));
                    }
                }
            }
            moby->pos.z -= sand_shark_sink_depth;
            emit_sand_shark_radial_particles(v0, 6);
            break;
        }
        case 5:
        case 22:
            if (moby->state == 22) {
                moby->pos.z += sand_shark_sink_depth;
                if (random_integer_below(255) & 1) {
                    *(u128b *)v4 = *(u128b *)((char *)moby + 16);
                    emit_sand_shark_single_particle(v4);
                }
            }
            qcopy(v3, d->tgt);
            a = fast_atan2(v3[0] - moby->pos.x, v3[1] - moby->pos.y);
            MobySpringTurn_v((char *)moby, a + d->f244, &d->f240, 0.05f, 0.3f, 0.2f);
            v0[0] = FastCos(moby->rot.z) * 2.0f;
            v0[1] = FastSin(moby->rot.z) * 2.0f;
            v0[2] = 0.0f;
            FastVecAdd(v0, v0, (char *)moby + 16);
            MobySteerToward(moby, &d->i180, v0, v1, 1.0f);
            begin_sand_shark_return_home_if_outside_path(moby);
            if (moby->state == 22) {
                moby->pos.z -= sand_shark_sink_depth;
            }
            if (d->i214 != 2) {
                if (d->i278 >= 0 && is_point_in_cuboid(d->tgt, d->i278) == 0) {
                    moby->state = 7;
                    break;
                }
                FastVecSub(v2, d->tgt, d->home);
                if (vec_distance_xy((char *)moby + 16, v3) < 12.0f && moby->state == 22) {
                    moby->state = 19;
                    Moby_PlaySound(4, 0, (int)moby);
                    if (moby->next_seq != 0) {
                        MobyBlendAnimation(moby, 0, 0, scale_ticks(3));
                    }
                    break;
                }
                if (vec_distance_xy((char *)moby + 16, v3) < 1.5f && moby->state == 5) {
                    moby->state = 6;
                    if (moby->next_seq != 1) {
                        MobyBlendAnimation(moby, 1, 0, scale_ticks(3));
                    }
                }
                break;
            }
            if (d->i278 >= 0) {
                moby->state = 7;
            } else if (d->t25E != 0) {
                moby->state = 14;
            } else {
                moby->state = 18;
            }
            break;
        case 6:
            a = fast_atan2(d->tgt[0] - moby->pos.x, d->tgt[1] - moby->pos.y);
            MobySpringTurn_v((char *)moby, a, &d->f240, 0.05f, 0.3f, 0.2f);
            if (moby->seq == moby->next_seq && moby_anim_passes_frame((char *)moby, 13.0f)) {
                vec_scale_to_length(v0, (char *)moby + 192, 0.75f);
                FastVecAdd(v0, v0, (char *)moby + 16);
                v0[2] += 0.5f;
                MobySphereHitDirectional(moby, 0.5f, v0, 1, 1.0f, 1.0f, 0, 1, 0);
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (vec_distance_xy((char *)moby + 16, d->tgt) > 1.5f) {
                    moby->state = 5;
                    if (moby->next_seq != 0) {
                        MobyBlendAnimation(moby, 0, 0, scale_ticks(3));
                    }
                }
            }
            {
                float gr = probe_ground_height((char *)moby + 16, 0, 0.5f);
                d->f198 -= g_frame_time_sq * 9.8f;
                moby->pos.z += d->f198;
                if (moby->pos.z < gr) {
                    *(int *)&d->f198 = 0;
                    moby->pos.z = gr;
                }
            }
            break;
        case 7:
        case 23:
            if (moby->state == 23) {
                moby->pos.z += sand_shark_sink_depth;
                if (random_integer_below(255) & 1) {
                    *(u128b *)v4 = *(u128b *)((char *)moby + 16);
                    emit_sand_shark_single_particle(v4);
                }
            }
            qcopy(v3, d->home);
            a = fast_atan2(v3[0] - moby->pos.x, v3[1] - moby->pos.y);
            MobySpringTurn_v((char *)moby, a, &d->f240, 0.02f, 0.3f, 0.1f);
            v0[0] = FastCos(moby->rot.z) * 2.0f;
            v0[1] = FastSin(moby->rot.z) * 2.0f;
            v0[2] = 0.0f;
            FastVecAdd(v0, v0, (char *)moby + 16);
            MobySteerToward(moby, &d->i180, v0, v1, 1.0f);
            if (moby->state == 23) {
                moby->pos.z -= sand_shark_sink_depth;
            }
            if (vec_distance_xy((char *)moby + 16, d->home) < 0.5f) {
                d->i298 = 0;
                if (moby->state == 7) {
                    if (d->i278 >= 0) {
                        moby->state = 3;
                        if (moby->next_seq != 2) {
                            MobyBlendAnimation(moby, 2, 0, scale_ticks(3));
                        }
                    } else {
                        moby->state = 18;
                        d->f1A4 = g_frame_time * 1.5f;
                        if (moby->next_seq != 0) {
                            MobyBlendAnimation(moby, 0, 0, scale_ticks(3));
                        }
                    }
                } else {
                    moby->state = 2;
                    d->f1A4 = g_frame_time * 1.5f;
                    if (moby->next_seq != 12) {
                        MobyBlendAnimation(moby, 12, 0, scale_ticks(5));
                    }
                }
            }
            if (d->i298 == 0) {
                if (d->i214 != 2) {
                    FastVecSub(v2, d->tgt, d->home);
                    if (d->i278 >= 0) {
                        if (is_point_in_cuboid(d->tgt, d->i278)) {
                            moby->state = 5;
                            d->f1A4 = d->f254 * g_frame_time;
                        }
                        break;
                    }
                    if (FastVecLength(v2) < d->f24C) {
                        if (moby->state == 7) {
                            moby->state = 5;
                        } else {
                            moby->state = 22;
                        }
                        d->f1A4 = d->f254 * g_frame_time;
                        if (moby->next_seq != 0) {
                            MobyBlendAnimation(moby, 0, 0, scale_ticks(3));
                        }
                    }
                    break;
                }
                if (d->t25E == 0) {
                    break;
                }
                if (random_integer_below(19) != 0) {
                    break;
                }
                moby->state = 21;
                Moby_PlaySound(4, 0, (int)moby);
                if (moby->next_seq != 0) {
                    MobyBlendAnimation(moby, 0, 0, 0);
                }
                d->i274 = -1;
                break;
            }
            vec_scale_to_length(v4, (char *)moby + 192, g_frame_time * 0.5f);
            FastVecAdd((char *)moby + 16, (char *)moby + 16, v4);
            break;
        case 8:
            if (step_moby_motion(moby, d->knock) & 1) {
                moby->state = 11;
                if (moby->next_seq != 4) {
                    MobyBlendAnimation(moby, 4, 8, scale_ticks(3));
                }
                return;
            }
            if (moby->pos.z < 0.0f) {
                emit_sand_shark_dust_burst(moby);
                DeleteMoby(moby);
                return;
            }
            break;
        case 9:
            if (CarriedMobyUpdate(moby, d->knock)) {
                moby->state = 1;
                d->sC8 = 0;
            }
            break;
        case 12: {
            int in;
            if (is_point_in_cuboid(&g_hero.motion.pos, d->i26C)) {
                in = 1;
            } else {
                in = is_point_in_cuboid(&g_hero.motion.pos, d->i270) != 0;
            }
            if (in) {
                float dz, vz, ft, k;
                m = (char *)(aridia_mobys_m + (d->i28C << 8));
                dz = *(float *)(m + 24) - d->home[2];
                vz = random_float_between(6.0f, 10.0f) * g_frame_time;
                ft = (square_root(g_frame_time_sq * 10.8f * 2.0f * dz) + vz * 2.0f) / (g_frame_time_sq * 10.8f);
                k = vec_distance_xy(d->home, m + 16) / ft;
                FastVecSub(d->vel, d->home, m + 16);
                d->vel[2] = 0.0f;
                vec_scale_to_length(d->vel, d->vel, k);
                d->vel[2] = vz;
                qcopy((char *)moby + 16, m + 16);
                *(int *)&moby->collision = *(int *)(*(char **)((char *)moby + 36) + 16);
                moby->flags &= ~MOBY_HIDDEN;
                moby->flags |= MOBY_IS_TARGET;
                if (moby->next_seq != 11) {
                    MobyBlendAnimation(moby, 11, 0, 0);
                }
                moby->state = 13;
            }
            break;
        }
        case 27: {
            int n;
            random_vector(v1, 0.0f, 0.2f);
            FastVecAdd(v0, v1, (char *)moby + 16);
            FastVecScale(v1, v1, g_frame_time * 5.0f);
            n = scale_ticks(random_int_between(20, 40));
            spawn_growing_spark_particle((char *)moby + 16, v1, sand_shark_puff_start_color, sand_shark_puff_end_color,
                                         n, 100, random_int_between(120, 150), 0);
        } /* fall through */
        case 13: {
            float lim;
            moby->rot.y = FastSubRots(moby->rot.y, g_frame_time * DEG(720));
            FastVecAdd((char *)moby + 16, (char *)moby + 16, d->vel);
            d->vel[2] -= g_frame_time_sq * 10.8f;
            lim = sand_shark_sink_depth;
            if (moby->pos.z < d->home[2] - lim) {
                *(int *)&moby->collision = *(int *)(*(char **)((char *)moby + 36) + 16);
                moby->flags |= MOBY_IS_TARGET;
                moby->pos.z = d->home[2] - lim;
                moby->state = 23;
                moby->rot.y = 0.0f;
                if (moby->next_seq != 12) {
                    MobyBlendAnimation(moby, 12, 0, scale_ticks(1));
                }
                break;
            }
            if (moby->pos.z < d->home[2] + 0.6f) {
                *(u128b *)v0 = *(u128b *)((char *)moby + 16);
                emit_sand_shark_radial_particles(v0, 6);
            }
            break;
        }
        case 24: {
            int res = step_moby_motion(moby, d->knock);
            if ((res & 1) && d->i29C == 0) {
                d->i29C = 1;
                *(u128b *)v0 = *(u128b *)((char *)moby + 16);
                emit_sand_shark_radial_particles(v0, 27);
            }
            if (res & 0x140) {
                SetDeathBits(moby, 0, -1);
                if ((d->i27C = select_group_sand_shark_nest_moby(moby)) != 0) {
                    emit_sand_shark_dust_burst(moby);
                    moby->anim_speed = 0.0f;
                    moby->state = 26;
                    qcopy((char *)moby + 16, d->home);
                    moby->pos.z -= 10.0f;
                    *(int *)&moby->collision = 0;
                    moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    break;
                }
                emit_sand_shark_dust_burst(moby);
                DeleteMoby(moby);
                return;
            }
            if (moby->pos.z < 0.0f) {
                emit_sand_shark_dust_burst(moby);
                DeleteMoby(moby);
                return;
            }
            break;
        }
        case 25:
            if (moby->alpha >= 8) {
                moby->alpha -= 8;
                break;
            }
            if ((d->i27C = select_group_sand_shark_nest_moby(moby)) != 0) {
                emit_sand_shark_dust_burst(moby);
                moby->alpha = 128;
                moby->state = 26;
                qcopy((char *)moby + 16, d->home);
                *(int *)&moby->collision = 0;
                moby->pos.z -= 10.0f;
                break;
            }
            emit_sand_shark_dust_burst(moby);
            DeleteMoby(moby);
            return;
        case 26:
            if ((d->i27C = select_group_sand_shark_nest_moby(moby)) == 0) {
                DeleteMoby(moby);
                return;
            }
            break;
    }
    *(volatile int *)0x10000000;
}
