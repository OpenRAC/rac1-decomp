/* The PAL v1.00 version. The shared one, in src/overlays/l04_eudora/snow_plow_and_woodcut_bot.c, says what it does. */
void snow_plow_update(VehicleMoby *m) {
    VehicleVec old, delta;
    VehicleData *d = m->data;
    u8 state = m->state;
    VehicleSub *sub;
    VehicleTrigger *trigger;
    float zero;
    s32 izero;
    qcopy(&old, &m->pos);
    if (!d)
        return;
    sub = (VehicleSub *)d->motion;
    if (state == 0) {
        if (sub->path_id != -1) {
            s32 *path = l04_paths[sub->path_id];
            if (fast_vec_dist((char *)path + 0x10, (char *)path + (*path << 4)) < 0.5f)
                --*path;
        } else {
            STUB_printf(eudora_snow_plow_no_path_msg, m->cls,
                        truncate_float_to_s32((float)((s32)((char *)m - (char *)MOBYS) >> 8)));
        }
        m->shield = 127;
        m->alpha = 255;
        d->start_speed = d->speed;
        d->shield = m->shield;
    }
    izero = 0;
    zero = *(float *)&izero;
    gunship_follow_path(m);
    if (m->cls != 484) {
        FastDecTimer(&d->phase_timer);
        switch (d->phase) {
            case 0: {
                s32 i;
                if (d->speed < d->start_speed) {
                    d->speed += g_frame_time_sq * 20.0f;
                    if (d->speed > d->start_speed)
                        d->speed = d->start_speed;
                }
                for (i = 0, trigger = d->paths; i < 4; i++, trigger++) {
                    if (d->phase_timer == 0 && d->paths[i].id != -1 &&
                        is_point_inside_clip_volume(&m->pos, d->paths[i].id)) {
                        qcopy(&d->start_pos, &m->pos);
                        d->selected = trigger->token;
                        d->phase = 1;
                        d->start_angle = m->rot.f[2];
                        d->turn_velocity = 0;
                        m->state = 3;
                        d->moving_timer = scale_ticks(0x8CA0);
                        break;
                    }
                }
                break;
            }
            case 1:
                MobySpringTurn(m, &d->turn_velocity, l04_cuboids[d->selected].angle, g_frame_time_sq * 1.0471976f,
                               g_frame_time_sq * 3.1415927f, g_frame_time * 3.1415927f);
                if (vec_distance_xy(&m->pos, &l04_cuboids[d->selected].pos) < 1.0f &&
                    FastDiffRots(m->rot.f[2], l04_cuboids[d->selected].angle) < 0.17453292f) {
                    d->phase = 2;
                    d->phase_timer = scale_ticks(300);
                }
                FastVecSub(&delta, &l04_cuboids[d->selected].pos, &m->pos);
                vec_scale_to_length(&delta, &delta, g_frame_time * 3.0f);
                FastVecAdd(&m->pos, &m->pos, &delta);
                break;
            case 2:
                if (d->phase_timer == 0) {
                    d->turn_velocity = zero;
                    d->phase = 3;
                }
                break;
            case 3: {
                float length, step;
                MobySpringTurn(m, &d->turn_velocity, d->start_angle, g_frame_time_sq * 1.0471976f,
                               g_frame_time_sq * 3.1415927f, g_frame_time * 3.1415927f);
                if (vec_distance_xy(&m->pos, &d->start_pos) < 1.0f &&
                    FastDiffRots(m->rot.f[2], d->start_angle) < 0.034906585f) {
                    d->phase = 0;
                    d->phase_timer = scale_ticks(600);
                    d->speed = zero;
                    d->turn_velocity = zero;
                    d->moving_timer = 0;
                }
                FastVecSub(&delta, &d->start_pos, &m->pos);
                length = FastVecLength(&delta);
                vec_scale_to_length(&delta, &delta, g_frame_time * 3.0f > length ? length : g_frame_time * 3.0f);
                FastVecAdd(&m->pos, &m->pos, &delta);
                break;
            }
        }
    }
    if (state == 0) {
        switch ((s16)((u16)m->cls - 0x1D2)) {
            case 0:
            case 14:
            case 19:
            case 20:
            case 28:
            case 29:
            case 32:
            case 89:
                AttachManipulator(m, 0, d->matrix0);
                d->angle0 = 0;
                break;
            case 22:
            case 27:
                AttachManipulator(m, 0, d->matrix0);
                d->angle0 = 0;
                AttachManipulator(m, 1, d->matrix1);
                d->angle1 = 0;
                break;
        }
    } else {
        switch ((s16)((u16)m->cls - 0x1D2)) {
            case 0:
            case 14:
                d->angle0 = FastAddRots(d->angle0, g_frame_time * 12.566371f);
                build_axis_rotation_quaternion(d->matrix0 + 0x10, 0, d->angle0);
                break;
            case 19:
            case 20:
            case 28:
            case 29:
            case 32:
            case 89:
                d->angle0 = FastAddRots(d->angle0, g_frame_time * 12.566371f);
                build_axis_rotation_quaternion(d->matrix0 + 0x10, 2, d->angle0);
                break;
            case 22:
            case 27:
                d->angle0 = FastAddRots(d->angle0, g_frame_time * 12.566371f);
                build_axis_rotation_quaternion(d->matrix0 + 0x10, 2, d->angle0);
                d->angle1 = FastAddRots(d->angle1, g_frame_time * 12.566371f);
                build_axis_rotation_quaternion(d->matrix1 + 0x10, 2, d->angle1);
                break;
        }
    }
    if (d->partner != -1) {
        VehicleMoby *other = MOBYS + d->partner;
        other->shield = 127;
        switch (m->cls) {
            case 480:
                delta.quad = 0;
                delta.f[0] = 0.5f;
                delta.f[2] = -5.0f;
                transform_vector_by_basis(&delta, &delta, m->matrix);
                FastVecAdd(&other->pos, &m->pos, &delta);
                qcopy(&other->rot, &m->rot);
                other->rot.f[1] = FastAddRots(other->rot.f[1], 1.5707964f);
                MobyAnimAdvance(other);
                moby_build_matrix(other);
                refresh_moby_spatial_bounds_from_basis(other);
                other->flags |= 6;
                break;
            case 494:
                delta.quad = 0;
                delta.f[2] = -2.0f;
                transform_vector_by_basis(&delta, &delta, m->matrix);
                FastVecAdd(&other->pos, &m->pos, &delta);
                qcopy(&other->rot, &m->rot);
                MobyAnimAdvance(other);
                moby_build_matrix(other);
                refresh_moby_spatial_bounds_from_basis(other);
                other->flags |= 6;
                break;
        }
    }
    if (MobyGetHitMessage(m, 0x210000, 0)) {
        if (++eudora_skill_snow_plow_hits >= 10 && gSkillPoints.flag == 0) {
            gSkillPoints.flag = 1;
            allocate_voice_for_bank_entry(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
        }
        switch ((s16)((u16)m->cls - 0x1D2)) {
            case 19:
            case 20: {
                {
                    VehicleQuery query;
                    query.flags = 0x810000;
                    query.strength = 1;
                    query.owner = m;
                    clear_u64_value(&query.vec);
                    query.result = 0;
                    coll_sphere_mobys_v(&m->pos, 4.0f, 16, m, &query);
                }
            }
                /* fall through */
            case 0:
            case 14:
            case 22:
            case 24:
            case 28:
            case 29:
            case 32:
            case 89: {
                {
                    VehicleArr_2CB800 none;
                    delta.quad = 0;
                    delta.f[2] = 0.75f;
                    clear_u64_value(none);
                    FastVecAdd(&delta, &delta, &m->pos);
                    spawn_explosion(m, none, &delta, 0.0f, 0.0f, 10, 3, 4, 2, 1, 100000, 3, -1, 15, 1, 1, -1, 0);
                    if (m->cls == 498 || m->cls == 555)
                        Moby_PlaySound(0, 0, (s32)m);
                    else if (m->cls != 486)
                        Moby_PlaySound(1, 0, (s32)m);
                    d->visibility_timer = scale_ticks(600);
                    d->visibility_active = 1;
                }
                break;
            }
            case 27: {
                {
                    VehicleArr_2CB800 offset = {0.0f, 0.0f, 0.75f};
                    VehicleArr_2CB800 none;
                    VehicleQuery query2;
                    clear_u64_value(none);
                    moby_point_position(m, 0, &delta);
                    FastVecAdd(&delta, &delta, offset);
                    cart_burst(m, &delta, -1, 1.0f, 13.0f);
                    moby_point_position(m, 1, &delta);
                    FastVecAdd(&delta, &delta, offset);
                    cart_burst(m, &delta, -1, 1.0f, 13.0f);
                    FastVecAdd(&delta, offset, &m->pos);
                    spawn_explosion(m, none, &delta, 0.0f, 0.0f, 20, 5, 4, 2, 1, 100000, 3, -1, 15, 1, 1, -1, 0);
                    Moby_PlaySound(1, 0, (s32)m);
                    query2.flags = 0x810000;
                    query2.strength = 2;
                    query2.owner = m;
                    clear_u64_value(&query2.vec);
                    query2.result = 0;
                    coll_sphere_mobys_v(&m->pos, 6.0f, 16, m, &query2);
                    d->visibility_timer = scale_ticks(600);
                    d->visibility_active = 1;
                }
                break;
            }
        }
        FastVecScale(&delta, m->matrix, frame_scale * 0.075f);
        delta.f[2] += frame_scale * 0.08f;
        if (m->cls == 466) {
            SpawnBreakFragment(m, 1599, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1601, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1602, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
        } else if (m->cls == 480) {
            SpawnBreakFragment(m, 1602, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1603, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1604, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
        } else if (m->cls == 486) {
            s32 i;
            SpawnBreakFragment(m, 1605, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            for (i = 0; i < 6; i++) {
                SpawnBreakFragment(m, 1606, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                                   eudora_zero_vector, eudora_zero_vector);
            }
        } else if (m->cls == 490) {
            SpawnBreakFragment(m, 1607, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1608, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1609, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
        } else if (m->cls == 494) {
            SpawnBreakFragment(m, 1613, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1614, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
        } else if (m->cls == 495) {
            SpawnBreakFragment(m, 1615, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1616, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1617, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1624, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
        } else if (m->cls == 498) {
            SpawnBreakFragment(m, 1618, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1619, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1620, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
        } else if (m->cls == 493) {
            s32 j, k;
            SpawnBreakFragment(m, 1939, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            SpawnBreakFragment(m, 1940, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                               eudora_zero_vector, eudora_zero_vector);
            for (j = 0; j < 3; j++) {
                SpawnBreakFragment(m, 1941, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                                   eudora_zero_vector, eudora_zero_vector);
            }
            for (k = 0; k < 3; k++) {
                SpawnBreakFragment(m, 1942, &m->pos, &m->rot, scale_ticks(90), 0, g_frame_time_sq * 12.0f, &delta,
                                   eudora_zero_vector, eudora_zero_vector);
            }
        }
    }
    m->draw_alpha = 255;
    if (d->visibility_active) {
        if (fast_dec_timer(&d->visibility_timer) &&
            FastDiffRots(eudora_camera.angle,
                         fast_atan2(m->pos.f[0] - eudora_camera.x, m->pos.f[1] - eudora_camera.y)) > 1.5707964f) {
            m->sort = *(s32 *)(m->metadata + 0x10);
            m->flags &= 0xFFBE;
            d->visibility_active = 0;
            if (d->partner != -1) {
                VehicleMoby *other = MOBYS + d->partner;
                other->flags &= 0xFFBE;
            }
            m->flags |= 0x1000;
        } else {
            m->sort = 0;
            m->flags |= 0x41;
            if (d->partner != -1) {
                VehicleMoby *other = MOBYS + d->partner;
                other->flags |= 0x41;
            }
            m->flags &= 0xEFFF;
        }
    }
}
