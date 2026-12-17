/* The PAL v1.00 version. The shared one, in src/overlays/shared/walloper_and_beam_effects.c, says what it does. */
void update_tesla_beam(Moby *m) {
    Vec4 target_pos, target2_pos;
    TeslaHit hit;
    Vec4 camera_direction, direction, way, blend, step, offset;
    Moby *collided[128];
    Vec4 target_delta;
    union {
        struct {
            Vec4 origin;
            TeslaHit hit0;
        } first;
        TeslaHit hit1;
    } effects;
    /* Retail uses a five-vector scratch span with differences beginning at slot 1. */
    Vec4 differences[5];
    TeslaClawVars *vars = (TeslaClawVars *)m->pvars;
    int i;
    Moby *best = 0, *second = 0, *other, **list;
    MobyTargetInfo *info;
    float best_score = 0.0f, second_score = 0.0f;
    int gold = hero_globals_base[0];
    float spacing = tesla_beam_length / 20.0f;
    float distance, angle, score, n, amplitude, wave, length, factor, phase, side_wave;
    float side_phase;
    float side_sin, side_up, side_yaw, side_out;
    Hero *player;
    float *camera;
    Hero *aim_hero;
    float primary_distance, sign;
    float best_distance;
    float other_distance;
    float arc_length;
    float bend;
    float to_target;
    float camera_off;
    int k;
    int corner;
    int mirror;
    int point;
    int j, hit_result, collided_count, spin;
    char *previous, *side;
    Vec4 *beam;
    float *side_waves;
    tesla_wave_phase = FastAddRots(tesla_wave_phase, tesla_wave_speed);
    tesla_side_phase = FastSubRots(tesla_side_phase, tesla_side_speed);
    tesla_side_size_phase = FastAddRots(tesla_side_size_phase, tesla_side_size_speed);
    if (!vars->target || (gold && !vars->target2)) {
        if (vars->target2) {
            vars->target = vars->target2;
            vars->may_change = vars->may_change2;
            vars->target2 = 0;
            vars->may_change2 = 0;
        } else {
            for (k = 0; (other = active_mobies[k]) != 0; k++) {
                camera = ((float *)&gCameraLvl);
                aim_hero = &g_hero;
                if (other == vars->target || other == vars->target2 || !other || !other->pclass ||
                    other->pclass->type != MOBY_TYPE_CREATURE)
                    continue;
                if (other->state == 254)
                    goto next_candidate;
                if (other->state == 253)
                    goto next_candidate;
                if (!get_moby_target_info_lvl(other))
                    continue;
                FastVecSub(&target_pos, &other->pos, vars);
                other_distance = vector_length_xy(&target_pos);
                if (tesla_beam_length < other_distance)
                    continue;
                camera_off = FastDiffRots(camera[86], fast_atan2(other->pos.x - camera[80], other->pos.y - camera[81]));
                if (tesla_target_max_camera_angle_diff < camera_off)
                    continue;
                score = FastDiffRots(
                    fast_atan2(other->pos.x - aim_hero->motion.pos.f[0], other->pos.y - aim_hero->motion.pos.f[1]),
                    aim_hero->motion.rot.f[2]);
                if (tesla_target_max_hero_angle_diff < score)
                    continue;
                score = ((tesla_target_max_camera_angle_diff - camera_off) / tesla_target_max_camera_angle_diff) *
                            tesla_target_angle_score_weight +
                        (tesla_beam_length - other_distance) / tesla_beam_length;
                if (best_score < score) {
                    second_score = best_score;
                    second = best;
                    best_score = score;
                    best = other;
                } else if (second_score < score) {
                    second_score = score;
                    second = other;
                }
            next_candidate:;
            }
        }
    }
    if (best) {
        if (vars->target)
            second = best;
        else {
            vars->target = best;
            vars->may_change = 0;
            Moby_PlaySound(1, 0, m);
        }
    }
    if (second && gold) {
        best_distance = fast_vec_dist(vars, &best->pos);
        if (best_distance < tesla_beam_length) {
            angle = fast_vec_dist(&best->pos, &second->pos);
            if (best_distance + angle < tesla_beam_length) {
                vars->target2 = second;
                vars->may_change2 = 0;
            }
        }
    }
    primary_distance = 0.0f;
    if (vars->target) {
        info = (MobyTargetInfo *)get_moby_target_info_lvl(vars->target);
        qcopy(&target_pos, &vars->target->pos);
        target_pos.f[2] += info->aim_height;
        primary_distance = fast_vec_dist(vars, &target_pos);
        spacing = primary_distance * 0.05f;
    }
    if (vars->target2) {
        info = (MobyTargetInfo *)get_moby_target_info_lvl(vars->target2);
        qcopy(&target2_pos, &vars->target2->pos);
        target2_pos.f[2] += info->aim_height;
        spacing = (fast_vec_dist(&target_pos, &target2_pos) + primary_distance) * 0.05f;
    }
    if (gold)
        tesla_color = 0x207F20;
    else
        tesla_color = 0x7F2020;
    clear_u64_value(&camera_direction);
    InitDirectionalHitQuery_v(&hit, m, HIT_FROM_TESLA, &camera_direction, gold + 2.0f);
    hit.kind = 5;
    hit.strength = 1;
    hit.source_class = m->oclass;
    vars->point_count = 20;
    player = &g_hero;
    coll_sphere_mobys_v(vars, 16, player->moby, &hit, 0.3f);
    FastVecSub(&direction, &vars->end, vars);
    vec_scale_to_length(&direction, &direction, 1.0f);
    if (vars->target || vars->target2) {
        FastVecCross(&way, &direction, &player->gravity_dir);
        rotate_vector_around_axis(&direction, &direction, &way, DEG(10));
    }
    hit_result = 0;
    collided_count = 0;
    FastVecScale(&step, &direction, spacing);
    qcopy(tesla_beam_points, vars);
    qcopy(tesla_beam_points + 320, vars);
    beam = (Vec4 *)tesla_beam_points;
    side_waves = tesla_side_waves;
    for (point = 1; point < 20; point++) {
        previous = (char *)&beam[point - 1];
        side = (char *)&beam[point + 20];
        n = (float)point;
        factor = tesla_beam_wave_amplitude_start +
                 (tesla_beam_wave_amplitude_end - tesla_beam_wave_amplitude_start) * (IntToFloat(point) * 0.05f);
        phase = normalize_angle(tesla_wave_phase + n * tesla_beam_wave_phase_step);
        wave = factor * FastSin(phase);
        wave += randf_sym(tesla_beam_wave_jitter_min, tesla_beam_wave_jitter_max);

        beam[point].f[2] -= tesla_beam_waves[point];
        tesla_beam_waves[point] = wave;
        FastVecSub(&way, &beam[point], (char *)tesla_beam_points - 16 + point * 16);
        lerp_vector(&blend, &way, &step, 0.85f);
        {
            float blend_length = FastVecLength(&blend);
            if (blend_length == 0.0f)
                qcopy(&beam[point], previous);
            else {
                FastVecScale(&blend, &blend, spacing / blend_length);
                FastVecAdd(&beam[point], (char *)tesla_beam_points - 16 + point * 16, &blend);
                qcopy(&step, &blend);
            }
        }
        beam[point].f[2] += wave;
        FastVecSub(&way, &beam[point], (char *)tesla_beam_points - 16 + point * 16);
        if (vars->target) {
            if (!gold || !vars->target2) {
                FastVecSub(&target_delta, &target_pos, &beam[point]);
                to_target = FastVecLength(&target_delta);
                if (to_target != 0.0f) {
                    if (point == 19) {
                        bend = 0.5f;
                        spacing = to_target;
                    } else if (point >= 16) {
                        bend = 0.5f;
                        spacing = to_target / IntToFloat(19 - point);
                    } else
                        bend = 0.1f;
                    FastVecScale(&target_delta, &target_delta, spacing / to_target);
                    lerp_vector(&step, &step, &target_delta, bend);
                }
            } else {
                if (point >= 10)
                    FastVecSub(&target_delta, &target2_pos, &beam[point]);
                else
                    FastVecSub(&target_delta, &target_pos, &beam[point]);
                to_target = FastVecLength(&target_delta);
                if (to_target != 0.0f) {
                    if (point == 9 || point == 19) {
                        bend = 0.7f;
                        spacing = to_target;
                    } else if ((unsigned)(point - 5) < 5) {
                        bend = 0.7f;
                        spacing = to_target / IntToFloat(9 - point);
                    } else if (point > 14) {
                        bend = 0.7f;
                        spacing = to_target / IntToFloat(19 - point);
                    } else
                        bend = 0.2f;
                    FastVecScale(&target_delta, &target_delta, spacing / to_target);
                    lerp_vector(&step, &step, &target_delta, bend);
                }
            }
        }
        if (point < 10) {
            Vec4 *side_offset, *kept_offset;
            side_phase = normalize_angle(tesla_side_phase + (float)point * tesla_beam_side_phase_step);
            angle = normalize_angle(tesla_side_size_phase + (float)point * tesla_beam_side_amplitude_phase_step);
            factor = tesla_beam_side_wave_amplitude * FastSin(angle);
            qcopy(side, &beam[point]);
            side_sin = FastSin(side_phase);
            side_wave = randf_sym(0.0f, 0.1f);
            side_up = factor * side_sin + side_wave;
            side_waves[point] = side_up;
            SIDE_POINT_Z += side_up;
            side_yaw = FastAddRots(fast_atan2(way.f[0], way.f[1]), DEG(90));
            side_out = tesla_beam_side_offset_scale * FastCos(side_phase);
            offset.f[0] = FastCos(side_yaw) * side_out;
            offset.f[1] = FastSin(side_yaw) * side_out;
            kept_offset = &tesla_side_offsets[point];
            side_offset = &offset;
            offset.f[2] = 0.0f;
            qcopy_nc(kept_offset, side_offset);
            FastVecAdd(side, side, side_offset);
        } else {
            mirror = 21 - point;
            qcopy(side, &beam[point]);
            SIDE_POINT_Z += side_waves[mirror];
            FastVecAdd(side, side, &tesla_side_offsets[mirror]);
            qcopy(&offset, &tesla_side_offsets[point]);
        }
        if (point == 1) {
            Hero *near_hero = &g_hero;
            FastVecScale(&effects.first.origin, &near_hero->moby->rot_row2, 0.5f);
            FastVecAdd(&target_delta, &near_hero->motion.pos, &effects.first.origin);
            hit_result = coll_line((Vec4f *)&target_delta, (Vec4f *)vars, 16, near_hero->moby, 0);
        } else if (point == 19 || !(point & 1)) {
            hit_result =
                coll_line((Vec4f *)((char *)tesla_beam_points - 32 + point * 16), (Vec4f *)&beam[point], 16, m, 0);
        } else
            continue;
        FastVecSub(&camera_direction, &beam[point], g_debug_camera);
        camera_direction.f[2] = 0.0f;
        length = FastVecLength(&camera_direction);
        if (length == 0.0f)
            camera_direction.f[2] = 1.0f;
        else
            FastVecScale(&camera_direction, &camera_direction, 1.0f / length);
        camera_direction.f[3] = HIT_PUSH_MARK;
        qcopy(&hit.push, &camera_direction);
        if (hit_result) {
            other = (Moby *)BEFORE_HIT_POINT;
            if (other) {
                if (!get_moby_target_info_lvl(other) || !other->pclass || other->pclass->type != MOBY_TYPE_CREATURE)
                    record_moby_hit(other, &hit);
                else {
                    hit_result = 0;
                    collided[collided_count++] = other;
                    other->collision = 0;
                }
            }
            if (hit_result) {
                qcopy(&beam[point], &collision_hit_point);
                vars->point_count = point;
                qcopy(&vars->end, &collision_hit_point);
                if (!BEFORE_HIT_POINT || test_moby_linked_record_word8(BEFORE_HIT_POINT)) {
                    vars->target = 0;
                    vars->may_change = 0;
                }
                break;
            }
        }
    }
    for (k = 0; k < collided_count; k++)
        collided[k]->collision = collided[k]->pclass->collision;
    if (!hit_result)
        qcopy(&vars->end, tesla_beam_points + 304);
    if (vars->target && !(*(unsigned long *)&vars->may_change & 0xFFFF0000FFFFUL)) {
        AWAY_FROM_CAMERA(vars->target)
        HIT_TARGET(effects.first.hit0, vars->target, vars->hit_wait)
    }
    if (vars->target2 && !(*(unsigned long *)&vars->may_change & 0xFFFF0000FFFF0000UL)) {
        AWAY_FROM_CAMERA(vars->target2)
        HIT_TARGET(effects.hit1, vars->target2, vars->hit_wait2)
    }
    for (i = 0; i < 4; i++) {
        Vec4 *rows;
        if (i < 2) {
            qcopy(&effects.first.origin, vars);
            arc_length = 0.4f;
        } else {
            qcopy(&effects.first.origin, &vars->end);
            arc_length = 0.5f;
        }
        if (FastDecTimer(&tesla_arc_timers[i])) {
            tesla_arc_timers[i] = scale_ticks(tesla_arc_lifetimes[i]);
            ((short *)&tesla_arc_alpha_0)[i] = 0;
            angle = randf_sym(DEG(30), DEG(60));
            phase = random_float_between(-DEG(60), DEG(10));
            FastVecScale(&target_delta, &direction, arc_length);
            rows = (Vec4 *)&g_hero.basis[1];
            rotate_vector_around_axis(&target_delta, &target_delta, rows, phase);
            rotate_vector_around_axis(&target_delta, &target_delta, rows + 1, angle);
            qcopy(&TESLA_ARCS[i][0], &effects.first.origin);
            FastVecAdd(&TESLA_ARCS[i][1], &effects.first.origin, &target_delta);
            sign = 1.0f;
            for (corner = 2; corner < 5; corner++) {
                FastVecSub(&effects.first.hit0, &TESLA_ARCS[i][-1] + corner, g_debug_camera);
                phase = random_float_between(DEG(10), DEG(55)) * sign;
                sign = -sign;
                rotate_vector_around_axis(&target_delta, &target_delta, &effects.first.hit0, phase);
                FastVecAdd(&TESLA_ARCS[i][corner], &TESLA_ARCS[i][-1] + corner, &target_delta);
            }
        } else {
            int off_peak, timer;
            for (j = 1; j < 5; j++) {
                FastVecSub(&differences[j], &TESLA_ARCS[i][j], &TESLA_ARCS[i][-1] + j);
                differences[j].f[0] += randf_sym(0.0f, 0.1f);
                differences[j].f[1] += randf_sym(0.0f, 0.1f);
                differences[j].f[2] += randf_sym(0.0f, 0.1f);
            }
            qcopy(&TESLA_ARCS[i][0], &effects.first.origin);
            for (j = 1; j < 5; j++)
                FastVecAdd(&TESLA_ARCS[i][j], &TESLA_ARCS[i][-1] + j, &differences[j]);
            off_peak = tesla_arc_bright_times[i];
            timer = tesla_arc_timers[i];
            if (off_peak < timer)
                off_peak = timer - off_peak;
            else
                off_peak = off_peak - timer;
            distance = IntToFloat(off_peak) / IntToFloat(scale_ticks(15));
            ((short *)&tesla_arc_alpha_0)[i] = truncate_float_to_s32((1.0f - distance) * 32.0f);
        }
    }
    angle = randf_sym(DEG(30), DEG(60));
    phase = random_float_between(-DEG(30), DEG(60));
    FastVecScale(&target_delta, &direction, tesla_spark_speed * frame_scale);
    rotate_vector_around_axis(&target_delta, &target_delta, &g_hero.basis[1], phase);
    rotate_vector_around_axis(&target_delta, &target_delta, &g_hero.basis[2], angle);
    spin = random_int_between(1, 8);
    if (random_integer_below(2))
        spin = -spin;
    amplitude = random_float_between(0.2f, 0.6f);
    spawn_flare_particle(vars, scale_ticks(15), amplitude * 0.3f, amplitude, tesla_color | 0x7F000000, 0, spin,
                         (float *)&target_delta, 0.0f);
    spin = -spin + (*(unsigned char *)vars >> 8) + (((unsigned char *)vars)[1] >> 8);
    spawn_flare_particle(vars, scale_ticks(15), amplitude * 0.15f, amplitude * 0.5f, 0x307F7F7F, 0, spin,
                         (float *)&target_delta, 0.0f);
    spin = random_int_between(1, 8);
    if (random_integer_below(2))
        spin = -spin;
    amplitude = random_float_between(0.15f, 3.0f);
    {
        /* FAKEMATCH: a never-taken branch (cprop proves dead == 0, then jump deletes it). Retail
           had about 30 more insns before gcse that vanish later; they size the PRE hash table,
           which orders the &target_delta and &effects spill slots. */
        int dead = 0;
        if (amplitude < 0.0f)
            dead = 0;
        if (dead) {
            spawn_flare_particle(vars, scale_ticks(15), amplitude, amplitude, 0, 0, spin, (float *)&target_delta, 0.0f);
            spawn_flare_particle(vars, scale_ticks(15), amplitude, amplitude, 0, 0, spin, (float *)&target_delta, 0.0f);
            spawn_flare_particle(vars, scale_ticks(15), amplitude, amplitude, 0, 0, spin, (float *)&target_delta, 0.0f);
        }
    }
    spawn_flare_particle(&vars->end, scale_ticks(12), amplitude * 0.1f, amplitude, tesla_color | 0x7F000000, 0, spin,
                         (float *)veldin1_zero_vec, 0.0f);
}
