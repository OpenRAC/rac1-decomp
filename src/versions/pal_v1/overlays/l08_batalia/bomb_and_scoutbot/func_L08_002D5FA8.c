/* The PAL v1.00 version. The shared one, in src/overlays/l08_batalia/bomb_and_scoutbot.c, says what it does. */
void update_bomber_tank_damage_and_aim(Moby *m) {
    Data_2D5FA8 *d = (Data_2D5FA8 *)m->pvars;
    Hit_2D5FA8 *t;
    Hit_2D5FA8 *u;
    Hit_2D5FA8 *c;
    float vec[4];
    int hit;
    float damage = 0.0f;
    int one;

    t = MobyGetHitMessage(m, 0x330000, 0);
    if (d->partA != 0) {
        u = MobyGetHitMessage(d->partA, 0x210000, 0);
    } else {
        u = 0;
    }
    if (d->partB != 0) {
        c = MobyGetHitMessage(d->partB, 0x210000, 0);
    } else {
        c = 0;
    }
    t = select_candidate_by_max_float_2c(t, u, c, 0);
    if (t != 0 && t->moby != 0) {
        short h = t->moby->oclass;
        if (h == 425 || h == 71)
            t = 0;
    }
    ComputeHitResponse(m, t, &d->health, 0, &hit, &damage, 0, 4);
    one = 1;
    if (hit != one && m->state != 0) {
        d->health -= damage;
        if (damage != 0.0f)
            Moby_PlaySound(4, 0, m);
        if (d->health > 0.0f) {
            if (damage < 4.0f) {
                d->tint = 120;
                if ((unsigned short)(t->moby->oclass - 176) < 2) {
                    d->timer = scale_ticks(60);
                } else {
                    d->timer = scale_ticks(30);
                }
            } else if (damage < 6.0f) {
                d->tint = 200;
                d->timer = scale_ticks(30);
            } else {
                d->tint = 230;
                d->timer = scale_ticks(30);
            }
            if (m->state == 12 && m->next_seq != 1) {
                MobyBlendAnimation(m, 1, 0, 0);
            }
        } else {
            int dead = 99;
            if (m->state != dead) {
                qcopy(vec, &m->pos);
                vec[2] += 3.0f;
                d->tint = 250;
                clear_u64_value(d->f120);
                spawn_explosion(m, d->f40, vec, 0.0f, 0.0f, 20, 8, 20, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f, 1, one, -1,
                                0);
                SpawnBreakFragment(m, 1728, (float *)&m->pos, (float *)&m->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(m, 1729, (float *)&m->pos, (float *)&m->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(m, 1730, (float *)&m->pos, (float *)&m->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(m, 1731, (float *)&m->pos, (float *)&m->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(m, 1732, (float *)&m->pos, (float *)&m->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                if (m->next_seq != one)
                    MobyBlendAnimation(m, 1, 0, 3);
                m->state = dead;
                d->health = 6.0f;
                d->flags &= ~2;
            } else {
                if (g_current_level_index_r == LEVEL_BATALIA) {
                    int k = d->part_id;
                    if (k != 0 && t != 0 && t->moby != 0 && t->moby->oclass == 1633) {
                        if (k == one)
                            bomber_tank_part1_destroyed = one;
                        if (k == 2)
                            bomber_tank_part2_destroyed = one;
                        if (k == 3)
                            bomber_tank_part3_destroyed = one;
                        if (k == 4)
                            bomber_tank_part4_destroyed = one;
                        if (bomber_tank_part1_destroyed != 0 && bomber_tank_part2_destroyed != 0) {
                            unsigned char *flags = gSkillPoints;
                            if (flags[13] == 0) {
                                flags[13] = one;
                                allocate_voice_for_bank_entry(1, 0, 0);
                                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                            }
                        }
                    }
                }
                qcopy(vec, &m->pos);
                vec[2] += 1.0f;
                SetDeathBits(m, 0, -1);
                Moby_PlaySound(2, 0, m);
                spawn_explosion(m, d->f40, vec, 0.0f, 0.0f, 20, 8, 20, 4.0f, 2.0f, 9.0f, 1.0f, -1, 15.0f, 1, 1, -1, 0);
                SpawnBreakFragment(m, 1790, (float *)&m->pos, (float *)&m->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(m, 1790, (float *)&m->pos, (float *)&m->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(m, 1791, (float *)&m->pos, (float *)&m->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(m, 1791, (float *)&m->pos, (float *)&m->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                SpawnBreakFragment(m, 1791, (float *)&m->pos, (float *)&m->rot, 0, 0, 0.0f, batalia_zero_vec,
                                   batalia_zero_vec, batalia_zero_vec);
                if (d->partA != 0)
                    DeleteMoby(d->partA);
                if (d->partB != 0)
                    DeleteMoby(d->partB);
                DeleteMoby(m);
                return;
            }
        }
        StartColorFade(m, &d->anim0);
    }

    m->hit_slot = 255;
    if (d->partA != 0)
        d->partA->hit_slot = 255;
    if (d->partB != 0)
        d->partB->hit_slot = 255;

    follow_2D5FA8(100.0f, m, d->target, 0, 0, batalia_path_table_r[d->path]->list,
                  batalia_path_table_r[d->path]->count);
    if (d->fF0 == 0)
        d->fF0 = *(int *)g_hero_moby;
    if (d->mode != 2) {
        float yaw, len, pitch;
        FastVecSub(vec, d->target, (float *)&m->pos);
        vec[2] -= 3.0f;
        yaw = fast_atan2(vec[0], vec[1]);
        len = vector_length_xy(vec);
        pitch = -fast_atan2(len, vec[2]);
        if (DEG(20) < pitch) {
            pitch = DEG(20);
        } else if (pitch < -DEG(45)) {
            pitch = -DEG(45);
        }
        yaw = FastSubRots(yaw, m->rot.z);
        approach_2D5FA8(&d->yaw, yaw, &d->yaw_speed, g_frame_time_sq_r * DEG(720), g_frame_time_sq_r * DEG(720),
                        g_frame_time_r2 * DEG(540));
        approach_2D5FA8(&d->pitch, pitch, &d->pitch_speed, g_frame_time_sq_r * DEG(720), g_frame_time_sq_r * DEG(720),
                        g_frame_time_r2 * DEG(540));
    } else {
        approach_2D5FA8(&d->yaw, 0.0f, &d->yaw_speed, g_frame_time_sq_r * DEG(720), g_frame_time_sq_r * DEG(720),
                        g_frame_time_r2 * DEG(540));
        approach_2D5FA8(&d->pitch, 0.0f, &d->pitch_speed, g_frame_time_sq_r * DEG(720), g_frame_time_sq_r * DEG(720),
                        g_frame_time_r2 * DEG(540));
    }
    build_axis_rotation_quaternion(vec, 1, d->pitch);
    build_axis_rotation_quaternion(d->f110, 2, d->yaw);
    multiply_quaternions(d->f110, vec, d->f110);
    {
        short a0 = d->anim0;
        short a2 = d->anim2;
        StepColorFade(m, &d->anim0);
        if (d->partA != 0) {
            d->anim0 = a0;
            d->anim2 = a2;
            StepColorFade(d->partA, &d->anim0);
        }
        if (d->partB != 0) {
            d->anim0 = a0;
            d->anim2 = a2;
            StepColorFade(d->partB, &d->anim0);
        }
    }
}
