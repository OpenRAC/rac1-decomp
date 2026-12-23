/* snagglebeast_ammo_items, at its address in each of the two versions */
#if defined(VERSION_US)
extern int ammo_items_here[][4] __asm__("D_U_L07_0020C600");
#else
extern int ammo_items_here[][4] __asm__("D_E1_L07_0020C500");
#endif
/* The US and PAL v1.00 version. The shared one, in src/overlays/l07_umbris/snagglebeast.c, says what it does. */
void snagglebeast_update(Moby *m) {
    Vec4 old_pos;
    TargetLock target;
    Vec4 va;
    Vec4 vb;
    Vec4 vc;
    Vec4 ve;
    Vec4 vf;
    Vec4 vg;
    Vec4 vh;
    struct SnagglebeastVars *d = (struct SnagglebeastVars *)m->pvars;
    int wants_chase;
    int may_stomp;
    int may_sweep;
    int may_suck;
    int may_throw;
    int goes_to_exit;
    int hero_on_pillar;
    float dist;
    float target_yaw;
    float hero_dist;
    float hero_yaw;
    int i;
    float *health;

    apply_big_head_cheat(m, 11, &d->scale_manip, 2.5f);
    apply_snagglebeast_big_head_cheat((char *)m);
    if (umbris_game_mode == GAME_MODE_CUTSCENE)
        return;
    if (d->arena_cuboid != -1 && !is_point_in_cuboid(&g_hero.motion.pos, d->arena_cuboid))
        return;
    if (m->visible != 0) {
        if (fast_vec_dist(&m->pos, umbris_camera_pos) < 35.0f) {
            set_ground_height_band(m);
            m->shadow_range = 28;
        }
    }
    qcopy(&old_pos, &m->pos);
    health = &d->info.health;
    process_snagglebeast_damage(m, d, health);
    wants_chase = 0;
    FindNearestTargetMoby(m, 30.0f, &target);
    dist = vec_distance_xy(&target, &m->pos);
    target_yaw = fast_atan2(target.pos.f[0] - m->pos.x, target.pos.f[1] - m->pos.y);
    hero_dist = vec_distance_xy(&m->pos, &g_hero.motion.pos);
    {
        Hero *g = &g_hero;
        hero_yaw = fast_atan2(g->motion.pos.f[0] - m->pos.x, g->motion.pos.f[1] - m->pos.y);
    }
    if (fast_dec_byte_timer(&d->blocked_wait)) {
        if ((vec_distance_xy(&m->pos, &g_hero.motion.pos) > 8.0f && m->state != SNAGGLEBEAST_CHASES) ||
            (vec_distance_xy(&m->pos, &g_hero.motion.pos) > 6.0f &&
             (m->state == SNAGGLEBEAST_CHASES || m->command % 3U == STAGE_SHIELDED))) {
            wants_chase = 1;
        }
    }
    may_sweep = 0;
    may_stomp = FastDecTimer(&d->stomp_cooldown) != 0;
    if (FastDecTimer(&d->sweep_cooldown) && dist > 9.0f)
        may_sweep = 1;
    may_suck = 0;
    if (d->wants_suction != 0) {
        Hero *g = &g_hero;
        if (target.moby == g->moby && dist < 30.0f && absolute_float(FastSubRots(target_yaw, m->rot.z)) < DEG(80)) {
            may_suck = 1;
        }
    }
    may_throw = 0;
    if (FastDecTimer(&d->throw_cooldown)) {
        if (((m->state == SNAGGLEBEAST_CHASES || m->command % 3U == STAGE_SHIELDED) && dist < 14.0f) ||
            (m->state != SNAGGLEBEAST_CHASES && dist < 10.0f))
            may_throw = 1;
    }
    {
        Hero *g = &g_hero;
        goes_to_exit = 0;
        hero_on_pillar = 0;
        if (m->pos.z + 1.0f < g->ground_z.f) {
            if (g->ground_moby != 0 && g->ground_moby->oclass >= FIRST_PILLAR_CLASS &&
                g->ground_moby->oclass < LAST_PILLAR_CLASS + 1) {
                hero_on_pillar = 1;
            }
        }
    }
    /* What each stage allows, out of what the distances and timers would allow. */
    switch (m->command) {
        /* The open stages: it stands and sweeps, stomps or throws. After a pit it first goes to its exit waypoint,
           and does not stomp or throw on the way. */
        case STAGE_OPEN:
            wants_chase = 0;
            may_suck = 0;
            break;
        case 3 + STAGE_OPEN:
            if (d->exit_goal != -1) {
                wants_chase = 1;
                goes_to_exit = 1;
                may_stomp = 0;
                may_throw = 0;
            } else {
                wants_chase = 0;
            }
            may_suck = 0;
            break;
        /* The same, and the only stage with the suction beam. */
        case 6 + STAGE_OPEN:
            if (d->exit_goal != -1) {
                wants_chase = 1;
                goes_to_exit = 1;
                may_stomp = 0;
                may_throw = 0;
            } else {
                wants_chase = 0;
            }
            break;
        /* The shielded stages: it chases and throws; it sweeps only from where it stands. */
        case STAGE_SHIELDED:
        case 3 + STAGE_SHIELDED:
        case 6 + STAGE_SHIELDED:
            may_stomp = 0;
            may_suck = 0;
            if (m->state != SNAGGLEBEAST_WAITS)
                may_sweep = 0;
            break;
        /* The fallen stages: no attack. */
        case STAGE_FALLEN:
        case 3 + STAGE_FALLEN:
        case STAGE_LAST_FALL:
            may_throw = 0;
            may_stomp = 0;
            may_suck = 0;
            may_sweep = 0;
            break;
    }
    d->hud_value = truncate_float_to_s32(d->info.health * 16.0f) & 0xFFF0;
    if (d->hud_value >= truncate_float_to_s32(((float)d->info.max_health - 0.5f) * 16.0f)) {
        d->hud_value |= 0xF;
    }
    if (m->command % 3U == STAGE_OPEN) {
        if (d->info.health > 0.5f) {
            int r = ((truncate_float_to_s32(d->info.health) % (d->info.max_health / SNAGGLEBEAST_METER_PARTS)) * 16) /
                    (d->info.max_health / SNAGGLEBEAST_METER_PARTS);
            if (r < 0)
                r = 0;
            d->hud_value += r & 0xF;
        } else {
            d->hud_value = 0;
        }
    }
    if (m->command % 3U == STAGE_FALLEN)
        d->hud_value += 15;
    /* While it does not suck, what is left of the suction beam fades out. */
    if (m->state != SNAGGLEBEAST_SUCKS && m->state != SNAGGLEBEAST_STARTS)
        fade_snagglebeast_suction_beam((int)m);
    if (d->shield_mode == SHIELD_GROWS) {
        if (d->voice == -1)
            d->voice = Moby_PlaySound(SOUND_SHIELD, VOICE_LOOPS, m);
        d->shield_size += frame_scale * 0.01f;
        if (d->shield_size >= 1.0f)
            d->shield_mode = SHIELD_STAYS;
        if (d->shield_size > 1.0f)
            d->shield_size = 1.0f;
    }
    if (d->shield_mode == SHIELD_SHRINKS) {
        if (d->voice == -1)
            d->voice = Moby_PlaySound(SOUND_SHIELD, VOICE_LOOPS, m);
        d->shield_size -= frame_scale * 0.01f;
        if (d->shield_size <= 0.0f) {
            if (d->voice != -1) {
                VoicePoolRow *row = VOICE_ROW(d->voice);
                if (row->owner == m && row->state != VOICE_FREE) {
                    Sound_StopSlot(d->voice);
                }
            }
            d->shield_mode = SHIELD_STAYS;
            d->voice = -1;
        }
        if (d->shield_size < 0.0f)
            d->shield_size = 0.0f;
    }
    if (d->shield_size > 0.0f)
        AddDrawCallback(draw_snagglebeast_sphere_effect, m);
    update_snagglebeast_target_joint_animation(m, d, g_hero.motion.pos.f);
    if (m->state != SNAGGLEBEAST_STARTS && m->state != SNAGGLEBEAST_DIES && m->state != SNAGGLEBEAST_IS_GONE) {
        /* base + 32 is draw_hud_segment_meter */
        d->hud_element = show_hud_element(HUD_SLOT_METER | HUD_KEEP_VISIBLE, HUD_NO_ICON, (int)init_hud_counter,
                                          (int)Hud_UpdateCounter, (int)((char *)draw_segmented_hud_meter_base + 32),
                                          (int)&d->hud_value, (d->info.max_health << 4) | 0xF);
    }
    switch (m->state) {
        /* Once: measures its paths, finds the straight ways between the points it can go to, and sets the start
           values. */
        case SNAGGLEBEAST_STARTS:
            snagglebeast_start_cleared_word = 0;
            m->state = SNAGGLEBEAST_WAITS;
            m->command = 0;
            d->light_slot = -1;
            d->ammo_path_length = 0.0f;
            if (d->ammo_path != -1) {
                int i;
                for (i = 0; i < UMBRIS_PATH(d->ammo_path)->count; i++) {
                    UMBRIS_PATH(d->ammo_path)->points[i].w =
                        fast_vec_dist(&UMBRIS_PATH(d->ammo_path)->points[i],
                                      &UMBRIS_PATH(d->ammo_path)->points[(i + 1) % UMBRIS_PATH(d->ammo_path)->count]);
                    d->ammo_path_length += UMBRIS_PATH(d->ammo_path)->points[i].w;
                }
            }
            if (d->chase_path != -1) {
                LevelPath *path = UMBRIS_PATH(d->chase_path);
                int i;
                for (i = 0; i < path->count; i++) {
                    path->points[i].w = fast_vec_dist(&path->points[i], &path->points[(i + 1) % path->count]);
                }
            }
            if (d->waypoint_path != -1) {
                int i;
                for (i = 0; i < UMBRIS_PATH(d->waypoint_path)->count; i++) {
                    int k = truncate_float_to_s32(UMBRIS_PATH(d->waypoint_path)->points[i].w);
                    if ((unsigned int)k < 4)
                        d->exit_waypoints[k] = i;
                }
            }
            d->walk.flags &= ~8;
            m->flags |= MOBY_IS_TARGET;
            find_straight_ways_between_path_points(d->wall_paths, 3, d->waypoint_path);
            d->standing_bridges = 7;
            m->update_dist = 255;
            m->draw_dist = 255;
            d->exit_goal = -1;
            d->hud_element = -1;
            d->start_waypoint = select_point_index_by_distance(&m->pos, umbris_paths[d->waypoint_path], 0.0f);
            reset_snagglebeast_suction_beam(m);
            m->scale *= 1.75f;
            d->wants_suction = 0;
            d->walk.walk_angle = DEG(100);
            d->info.wrench_sound = 1;
            d->info.look_range = truncate_float_to_s32(30.0f);
            d->info.look_height = truncate_float_to_s32(40.0f);
            break;
        /* Stands. When the pause after the last attack is over it starts an attack that is allowed. It runs after
           the target when it stands too far away. */
        case SNAGGLEBEAST_WAITS:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                if (m->next_seq != (rand() & 1)) {
                    int r1 = rand() & 1;
                    int r2 = random_int_between(0, 15);
                    MobyBlendAnimation(m, r1, r2, random_int_between(30, 42));
                }
            }
            if (fast_dec_timer(&d->phase_timer)) {
                if (may_sweep) {
                    d->phase = 0;
                    d->phase_timer = 0;
                    if (m->next_seq != BEAST_ANIM_SWEEPS) {
                        int r = random_int_between(0, 2);
                        MobyBlendAnimation(m, BEAST_ANIM_SWEEPS, r, random_int_between(18, 20));
                    }
                    m->state = SNAGGLEBEAST_SWEEPS;
                }
                if (may_stomp) {
                    /* always true: the state is never SNAGGLEBEAST_CHASES in this case */
                    if (m->state != SNAGGLEBEAST_CHASES || random_integer_below(4) == 0) {
                        d->phase = 0;
                        if (m->next_seq != BEAST_ANIM_STOMPS) {
                            int r = random_int_between(0, 9);
                            MobyBlendAnimation(m, BEAST_ANIM_STOMPS, r, random_int_between(20, 40));
                        }
                        m->state = SNAGGLEBEAST_STOMPS;
                        m->anim_speed = 1.0f;
                    }
                }
                if (may_suck) {
                    if (m->next_seq != BEAST_ANIM_SUCKS) {
                        int r = random_int_between(0, 2);
                        MobyBlendAnimation(m, BEAST_ANIM_SUCKS, r, random_int_between(15, 25));
                    }
                    d->phase = 0;
                    d->attack_reach = 0.0f;
                    d->hero_caught = 0;
                    m->state = SNAGGLEBEAST_SUCKS;
                    d->suction_started = 0;
                    d->voice = Moby_PlaySound(SOUND_SUCTION, VOICE_LOOPS, m);
                }
                if (may_throw) {
                    if (m->next_seq != BEAST_ANIM_THROWS) {
                        int r = random_int_between(0, 2);
                        MobyBlendAnimation(m, BEAST_ANIM_THROWS, r, random_int_between(17, 25));
                    }
                    m->state = SNAGGLEBEAST_THROWS;
                }
            }
            if (wants_chase && m->state != SNAGGLEBEAST_SUCKS) {
                if (m->next_seq != BEAST_ANIM_RUNS) {
                    int r = random_int_between(0, 4);
                    MobyBlendAnimation(m, BEAST_ANIM_RUNS, r, random_int_between(20, 30));
                }
                m->anim_speed = 1.5f;
                d->chase_frame = 0;
                m->state = SNAGGLEBEAST_CHASES;
            }
            break;
        /* Turns to the target and throws. Ends after the last ball, or when the target gets out of reach. */
        case SNAGGLEBEAST_THROWS: {
            float rot;
            rot = m->rot.z;
            if (umbris_frame_count % 6 == 0)
                spawn_animated_glow_on_joint_particle((char *)m, 0, 600000.0f, 5.0f);
            if ((umbris_frame_count - 2) % 6 == 0)
                spawn_animated_glow_on_joint_particle((char *)m, 1, 600000.0f, 5.0f);
            if (start_snagglebeast_turn_toward_target(m, d, g_hero.motion.pos.f, BEAST_ANIM_THROWS, 0))
                break;
            MobySpringTurn(m, target_yaw, &d->turn_vel, g_frame_time_sq * DEG(120), g_frame_time_sq * DEG(40),
                           g_frame_time * DEG(120));
            if (FastDiffRots(m->rot.z, rot) > g_frame_time * DEG(10)) {
                if (m->next_seq != BEAST_ANIM_TURNS_AND_THROWS) {
                    int r = random_int_between(0, 1);
                    MobyBlendAnimation(m, BEAST_ANIM_TURNS_AND_THROWS, r, random_int_between(15, 22));
                }
            } else {
                if (m->next_seq != BEAST_ANIM_THROWS) {
                    int r = random_int_between(0, 1);
                    MobyBlendAnimation(m, BEAST_ANIM_THROWS, r, random_int_between(15, 22));
                }
            }
            if (m->seq == BEAST_ANIM_THROWS || m->seq == BEAST_ANIM_TURNS_AND_THROWS)
                /* Each ball bursts with a damage of 1 (glow_ball_update). After ball 21 the call returns
                   SNAGGLEBEAST_WAITS, before that the state as it is.
                   BUG: the count of balls is not cleared at the start of a burst. */
                m->state = throw_snagglebeast_glow_balls(m, d, &target);
            if ((m->command % 3U == STAGE_OPEN && vec_distance_xy(&target, &m->pos) > 13.0f) ||
                (m->command % 3U == STAGE_SHIELDED && vec_distance_xy(&target, &m->pos) > 20.0f)) {
                d->throw_cooldown = scale_ticks(35);
                d->phase_timer = scale_ticks(30);
                m->state = SNAGGLEBEAST_WAITS;
            }
            break;
        }
        /* Stomps four times, a shock wave from each, then waits. */
        case SNAGGLEBEAST_STOMPS:
            MobySpringTurn(m, target_yaw, &d->turn_vel, g_frame_time_sq * DEG(90), g_frame_time_sq * DEG(40),
                           g_frame_time * DEG(60));
            /* A foot comes down: at 31, 67, 101 and, when the animation has looped, 31 again. Four rings. */
            if (moby_anim_passes_frame(m, 31.0f) || moby_anim_passes_frame(m, 67.0f) ||
                moby_anim_passes_frame(m, 101.0f)) {
                d->phase += 1;
                qcopy(&va, &m->pos);
                d->turn_vel = 0.0f;
                /* The ring hits the hero with a damage of 1 when it passes them, unless they are above it. */
                spawn_shock_wave((int)m, &va, 58, 1.0f, 25.0f, 2.0f, g_frame_time * 8.0f, 1.0f);
                moby_point_position(m, (d->phase & 1) + 5, &va);
                configure_timed_point_light(m, d, 1, &va, scale_ticks(30), 0x800060FF, 0, 10.0f);
                va.f[2] = m->pos.z;
                for (i = 0; i < 55; i++) {
                    float r1 = random_angle_radians();
                    float r2 = random_float_between(DEG(22.5), DEG(45));
                    BuildSphericalOffset(&vb, g_frame_time * 5.0f, r1, r2);
                    vec_scale_to_length(&vc, &vb, 0.75f);
                    vc.f[2] += 0.1f;
                    FastVecAdd(&vc, &vc, &va);
                    vb.i[3] = 0;
                    spawn_white_spark_particle(&vc, &vb);
                }
                camera_shake_by_distance(m);
            }
            if (d->phase >= 3 && moby_anim_passes_frame(m, 51.0f)) {
                if (may_sweep) {
                    d->stomp_cooldown = 192;
                    d->phase_timer = 170;
                } else {
                    d->stomp_cooldown = scale_ticks(60);
                    d->phase_timer = scale_ticks(55);
                    if (d->sweep_cooldown <= scale_ticks(55))
                        d->sweep_cooldown += scale_ticks(60);
                }
                m->anim_speed = 1.0f;
                if (m->next_seq != (rand() & 1)) {
                    int r1 = rand() & 1;
                    int r2 = random_int_between(0, 15);
                    MobyBlendAnimation(m, r1, r2, random_int_between(30, 42));
                }
                m->state = SNAGGLEBEAST_WAITS;
            }
            break;
        /* Turns to the hero, lays out a line on the ground, and lets the beam go along it for 60 ticks. Then it
           waits. */
        case SNAGGLEBEAST_SWEEPS:
            if (start_snagglebeast_turn_toward_target(m, d, g_hero.motion.pos.f, BEAST_ANIM_SWEEPS, 0))
                break;
            if (d->phase_timer < scale_ticks(60) / 2) {
                moby_point_position(m, 2, &va);
                configure_timed_point_light(m, d, 2, &va, scale_ticks(30), 0x800060FF, 0, 10.0f);
                if ((umbris_frame_count & 7) == 0)
                    spawn_animated_glow_on_joint_particle((char *)m, 2, 0.0f, 0.2f);
                if (((umbris_frame_count - 4) & 7) == 0)
                    spawn_animated_glow_on_joint_particle((char *)m, 3, 0.0f, 0.2f);
            }
            if (m->seq == BEAST_ANIM_SWEEPS) {
                qcopy(&va, &target);
                va.f[2] = probe_ground_height(&va, 0, 0.5f);
                d->phase_timer += 1;
                if (d->phase == SWEEP_AIMS) {
                    /* Lays out the line on the ground that the beam follows. vb: from the target towards the boss. */
                    FastVecSub(&vb, &m->pos, &va);
                    vb.f[2] = 0.0f;
                    vec_scale_to_length(&vb, &vb, 1.0f);
                    vec_scale_to_length(&vg, &vb, 0.075f);
                    /* vc: the way the target faces, without its part along vb, so it points to one side */
                    vc.f[0] = FastCos(target.rot.f[2]);
                    vc.f[1] = FastSin(target.rot.f[2]);
                    vc.f[2] = 0.0f;
                    {
                        float s = FastVecDot(&vc, &vb);
                        vec_scale_to_length(&vh, &vb, s);
                    }
                    FastVecSub(&vc, &vc, &vh);
                    vc.f[2] = 0.0f;
                    /* ve, the start: 8 from the target towards the boss, and 4 to the side behind them */
                    vec_scale_to_length(&ve, &vb, 8.0f);
                    vec_scale_to_length(&vc, &vc, 4.0f);
                    FastVecAdd(&ve, &ve, &va);
                    FastVecSub(&ve, &ve, &vc);
                    /* vc, the end: 2 from the target away from the boss, and 8 to the side that they face */
                    vec_scale_to_length(&vc, &vc, 8.0f);
                    FastVecAdd(&vc, &vc, &va);
                    vec_scale_to_length(&vb, &vb, 2.0f);
                    FastVecSub(&vc, &vc, &vb);
                    /* moves the line until its middle is where the hero will be in 40 ticks */
                    qcopy(&vh, &g_hero.motion.displacement);
                    vh.f[2] = 0.0f;
                    FastVecScale(&vf, &vh, (float)scale_ticks(40));
                    FastVecSub(&vb, &vc, &ve);
                    FastVecScale(&vb, &vb, 0.5f);
                    FastVecAdd(&vb, &vb, &ve);
                    FastVecSub(&vb, &vb, &va);
                    FastVecSub(&vb, &vb, &vg);
                    FastVecSub(&vb, &vf, &vb);
                    FastVecAdd(&ve, &ve, &vb);
                    FastVecAdd(&vc, &vc, &vb);
                    qcopy(&d->attack_start, &ve);
                    qcopy(&d->attack_end, &vc);
                    qcopy(&d->attack_point, &ve);
                    FastVecSub(&d->attack_dir, &vc, &ve);
                    FastVecScale(&d->attack_dir, &d->attack_dir, 1.0f / (float)scale_ticks(60));
                    qcopy(&d->mark, &d->attack_point);
                    d->mark.i[3] = 0;
                    d->phase = SWEEP_READY;
                } else {
                    if (d->phase_timer < scale_ticks(60)) {
                        FastVecAdd(&d->attack_point, &d->attack_point, &d->attack_dir);
                        /* The beam does not hurt, but the fires that it lights on the ground do
                           (update_ground_fire_particle). */
                        AddDrawCallback(draw_snagglebeast_sweep_beam, m);
                        d->phase = SWEEP_RUNS;
                    } else {
                        d->phase = SWEEP_AIMS;
                        d->sweep_cooldown = scale_ticks(240);
                        d->phase_timer = scale_ticks(200);
                        m->state = SNAGGLEBEAST_WAITS;
                    }
                }
            }
            break;
        /* Runs to a goal: the exit waypoint after a pit, else the target. Turns on the spot first when the way is
           too far to the side. Ends when it arrives, is stopped, has no reason to chase, or can attack. */
        case SNAGGLEBEAST_CHASES:
        case SNAGGLEBEAST_LEAVES_PIT: {
            float arrive_dist = 2.0f;
            float rot = m->rot.z;
            float way;
            collect_snagglebeast_navigation_ids(m, d, &vc);
            if (!goes_to_exit) {
                arrive_dist = 6.0f;
                if (d->middle_cuboid != -1 && (d->standing_bridges & 3) == 0 &&
                    is_point_in_cuboid(&target, d->middle_cuboid)) {
                    qcopy(&vb,
                          &UMBRIS_PATH(d->exit_path)
                               ->points[select_point_index_by_distance(&target, umbris_paths[d->exit_path], 0.0f)]);
                    way = vec_distance_xy(&m->pos, &vb);
                } else {
                    /* to the point of the chase path nearest to the target; when it is there, to the target itself */
                    qcopy(&vb, &target);
                    qcopy(&vb, &UMBRIS_PATH(d->chase_path)
                                    ->points[select_point_index_by_distance(&vb, umbris_paths[d->chase_path], 0.0f)]);
                    way = vec_distance_xy(&m->pos, &vb);
                    if (way < d->walk.arrive_distance + 1.0f)
                        qcopy(&vb, &target);
                }
            } else {
                qcopy(&vb, &UMBRIS_PATH(d->waypoint_path)->points[d->exit_goal]);
                way = vec_distance_xy(&m->pos, &vb);
            }
            update_snagglebeast_chase_speed(m, d, way, arrive_dist, 1.5f);
            if ((d->chase_frame & 3) == 0)
                select_snagglebeast_chase_waypoint(m, d, &vb, &d->attack_point);
            qcopy(&va, &d->attack_point);
            d->chase_frame += 1;
            if (d->walk.walk_angle < FastDiffRots(m->rot.z, fast_atan2(va.f[0] - m->pos.x, va.f[1] - m->pos.y))) {
                m->anim_speed = 1.0f;
                d->state_after_turn = m->state;
                d->seq_after_turn = BEAST_ANIM_RUNS;
                d->turn_target_fixed = 1;
                qcopy(&d->turn_target, &va);
                if (m->next_seq != BEAST_ANIM_TURNS_RIGHT) {
                    int r = random_int_between(0, 1);
                    MobyBlendAnimation(m, BEAST_ANIM_TURNS_RIGHT, r, random_int_between(15, 22));
                }
                m->state = SNAGGLEBEAST_TURNS;
            } else {
                int hit = update_snagglebeast_chase_movement(m, d, &vb, va.f, arrive_dist);
                float speed;
                int near;
                int moving;
                FastDiffRots(m->rot.z, rot);
                speed = FastVecLength(&d->move);
                near = 0;
                if (!goes_to_exit && dist < 20.0f)
                    near = 1;
                moving = g_frame_time * 0.01f < speed;
                /* FAKEMATCH: v1 tested these two here and later versions do not; retail still shows both compares.
                   What it did then left nothing behind, so the store is a guess. */
                if (hit == WALK_ARRIVED || hit == WALK_BLOCKED)
                    speed = 0.0f;
                if (hit == WALK_ARRIVED || !moving) {
                    d->blocked_wait = scale_ticks(90);
                    if (m->next_seq != (rand() & 1)) {
                        int r1 = rand() & 1;
                        int r2 = random_int_between(0, 9);
                        MobyBlendAnimation(m, r1, r2, random_int_between(20, 40));
                    }
                    d->exit_goal = -1;
                    m->state = SNAGGLEBEAST_WAITS;
                    break;
                }
                if (m->next_seq != BEAST_ANIM_RUNS) {
                    if (!near && (m->anim_flags & MOBY_ANIM_LOOPED))
                        MobyBlendAnimation(m, BEAST_ANIM_RUNS, 5, random_int_between(10, 13));
                } else {
                    if (near && (m->anim_flags & MOBY_ANIM_LOOPED))
                        MobyBlendAnimation(m, BEAST_ANIM_RUNS_AND_THROWS, 5, random_int_between(10, 13));
                }
                if (fast_dec_timer(&d->phase_timer)) {
                    if (may_sweep) {
                        d->phase = 0;
                        d->phase_timer = 0;
                        m->anim_speed = 1.0f;
                        if (m->next_seq != BEAST_ANIM_SWEEPS) {
                            int r = random_int_between(0, 2);
                            MobyBlendAnimation(m, BEAST_ANIM_SWEEPS, r, random_int_between(20, 25));
                        }
                        m->state = SNAGGLEBEAST_SWEEPS;
                    }
                    /* never true here: no stage allows both a chase and a stomp */
                    if (may_stomp) {
                        d->phase = 0;
                        if (m->next_seq != BEAST_ANIM_STOMPS) {
                            int r = random_int_between(0, 5);
                            MobyBlendAnimation(m, BEAST_ANIM_STOMPS, r, random_int_between(20, 40));
                        }
                        m->state = SNAGGLEBEAST_STOMPS;
                        m->anim_speed = 1.0f;
                    }
                    if (hero_on_pillar) {
                        d->phase = 0;
                        {
                            Hero *g = &g_hero;
                            qcopy(&d->mark, &g->ground_moby->pos);
                        }
                        d->mark.f[2] += 3.0f;
                        m->state = SNAGGLEBEAST_BREAKS_PILLAR;
                    }
                    if (may_suck) {
                        m->anim_speed = 1.0f;
                        if (m->next_seq != BEAST_ANIM_SUCKS) {
                            int r = random_int_between(0, 2);
                            MobyBlendAnimation(m, BEAST_ANIM_SUCKS, r, random_int_between(20, 25));
                        }
                        d->phase = 0;
                        d->attack_reach = 0.0f;
                        d->hero_caught = 0;
                        d->suction_started = 0;
                        m->state = SNAGGLEBEAST_SUCKS;
                        d->voice = Moby_PlaySound(SOUND_SUCTION, VOICE_LOOPS, m);
                    }
                }
                if (!wants_chase) {
                    m->anim_speed = 1.0f;
                    if (m->next_seq != (rand() & 1)) {
                        int r1 = rand() & 1;
                        int r2 = random_int_between(0, 2);
                        MobyBlendAnimation(m, r1, r2, random_int_between(28, 40));
                    }
                    m->state = SNAGGLEBEAST_WAITS;
                }
                /* It throws on while it runs, so the state that the call returns after the last ball is not used. */
                if (m->seq == BEAST_ANIM_RUNS_AND_THROWS)
                    throw_snagglebeast_glow_balls(m, d, &target);
            }
            if (m->seq == BEAST_ANIM_RUNS || m->seq == BEAST_ANIM_RUNS_AND_THROWS) {
                if (moby_anim_passes_frame(m, 27.5f))
                    camera_shake_by_distance(m);
                if (moby_anim_passes_frame(m, 73.0f))
                    camera_shake_by_distance(m);
            }
            break;
        }
        /* Turns to turn_target, or to the hero, and then goes back to state_after_turn. */
        case SNAGGLEBEAST_TURNS: {
            float diff;
            if (d->turn_target_fixed == 0)
                qcopy(&d->turn_target, &g_hero.motion.pos);
            diff = FastSubRots(fast_atan2(d->turn_target.f[0] - m->pos.x, d->turn_target.f[1] - m->pos.y), m->rot.z);
            if (!may_throw && (m->anim_flags & MOBY_ANIM_LOOPED)) {
                if (diff < 0.0001f) {
                    if (m->next_seq != BEAST_ANIM_TURNS_RIGHT)
                        MobyBlendAnimation(m, BEAST_ANIM_TURNS_RIGHT, 5, random_int_between(10, 13));
                } else {
                    if (m->next_seq != BEAST_ANIM_TURNS_LEFT)
                        MobyBlendAnimation(m, BEAST_ANIM_TURNS_LEFT, 5, random_int_between(10, 13));
                }
            }
            if (m->seq == BEAST_ANIM_TURNS_RIGHT || m->seq == BEAST_ANIM_TURNS_LEFT ||
                m->seq == BEAST_ANIM_TURNS_AND_THROWS) {
                float dz = get_moby_anim_frame(m);
                if (dz < 14.5f || (dz > 19.0f && dz < 35.5f) || dz > 40.5f) {
                    MobySpringTurn(m, fast_atan2(d->turn_target.f[0] - m->pos.x, d->turn_target.f[1] - m->pos.y),
                                   &d->turn_vel, g_frame_time_sq * DEG(120), g_frame_time_sq * DEG(40),
                                   g_frame_time * DEG(120));
                }
                if (diff > 0.001f && m->next_seq == BEAST_ANIM_TURNS_RIGHT) {
                    MobyBlendAnimation(m, BEAST_ANIM_TURNS_LEFT, 5, random_int_between(10, 13));
                } else if (diff < 0.001f && m->next_seq == BEAST_ANIM_TURNS_LEFT) {
                    MobyBlendAnimation(m, BEAST_ANIM_TURNS_RIGHT, 5, random_int_between(10, 13));
                }
            } else {
                d->walk.turn_velocity = 0.0f;
            }
            if (FastDiffRots(m->rot.z, fast_atan2(d->turn_target.f[0] - m->pos.x, d->turn_target.f[1] - m->pos.y)) <
                d->walk.walk_angle * 0.25f) {
                qzero(&d->move);
                if (m->next_seq != d->seq_after_turn) {
                    int anim = d->seq_after_turn;
                    int r = random_int_between(0, 2);
                    MobyBlendAnimation(m, anim, r, random_int_between(15, 27));
                }
                m->state = d->state_after_turn;
            }
            if (m->seq == BEAST_ANIM_TURNS_RIGHT || m->seq == BEAST_ANIM_TURNS_LEFT) {
                if (moby_anim_passes_frame(m, 16.0f))
                    camera_shake_by_distance(m);
                if (moby_anim_passes_frame(m, 37.0f))
                    camera_shake_by_distance(m);
            } else if (m->seq == BEAST_ANIM_TURNS_AND_THROWS) {
                if (moby_anim_passes_frame(m, 13.0f))
                    camera_shake_by_distance(m);
                if (moby_anim_passes_frame(m, 34.0f))
                    camera_shake_by_distance(m);
            }
            break;
        }
        /* The plate under it is gone: the stage goes up to STAGE_FALLEN, and the camera scene of this pit starts. */
        case SNAGGLEBEAST_STARTS_FALL: {
            int k;
            if (d->info.health <= IntToFloat(d->info.max_health / SNAGGLEBEAST_METER_PARTS)) {
                if (m->next_seq != BEAST_ANIM_LAST_FALL)
                    MobyBlendAnimation(m, BEAST_ANIM_LAST_FALL, 53, random_int_between(10, 13));
            } else {
                if (m->next_seq != BEAST_ANIM_FALLS)
                    MobyBlendAnimation(m, BEAST_ANIM_FALLS, 61, 1);
            }
            m->state = SNAGGLEBEAST_FALLS;
            d->move.f[2] = 0.0f;
            if (m->command % 3U < STAGE_FALLEN)
                m->command += 1;
            if (m->command % 3U < STAGE_FALLEN)
                m->command += 1;
            if (m->command >= STAGE_LAST_FALL)
                m->command = STAGE_LAST_FALL;
            if (d->fall_scenes[d->pit] != -1) {
                int k2;
                k = d->pit;
                k2 = k + 3;
                if (d->fall_scenes[k2] != -1) {
                    FallSceneVars *scene1 = (FallSceneVars *)LEVEL_MOBY(d->fall_scenes[k])->pvars;
                    FallSceneVars *scene2 = (FallSceneVars *)LEVEL_MOBY(d->fall_scenes[k2])->pvars;
                    if (scene1->hero_point != -1 && scene2->hero_point != -1) {
                        float d1 = vec_distance_xy(&g_hero.motion.pos, &umbris_cuboids[scene1->hero_point].pos);
                        int sel;
                        if (vec_distance_xy(&g_hero.motion.pos, &umbris_cuboids[scene2->hero_point].pos) < d1) {
                            sel = scene2->hero_point;
                            k = k2;
                        } else {
                            sel = scene1->hero_point;
                        }
                        m->rot.z = fast_atan2(umbris_cuboids[sel].pos.f[0] - m->pos.x,
                                              umbris_cuboids[sel].pos.f[1] - m->pos.y);
                    }
                }
                umbris_mobys[d->fall_scenes[k]].command = CAMERA_TRIGGER_STARTS;
            }
            break;
        }
        /* Falls until it lies in the pit. In the last fall it is moved by hand, down to pit_floor_z. */
        case SNAGGLEBEAST_FALLS: {
            int done = 0;
            if (get_moby_anim_frame(m) > 10.0f) {
                moby_point_position(m, 10, &va);
                va.f[2] = 34.6f;
                if (random_integer_below(26) == 0)
                    spawn_ripple_particle(&va, 0, 0x40103080, 1.6f, 14700.0f);
            }
            if (m->command == STAGE_LAST_FALL) {
                float z = d->move.f[2];
                FastVecScale(&d->move, &d->move, 0.7f);
                d->move.f[2] = z;
                d->move.f[2] -= g_frame_time * 9.8f;
                FastVecAdd(&m->pos, &m->pos, &d->move);
                if (m->pos.z < d->pit_floor_z)
                    done = 1;
            } else {
                if (get_moby_anim_frame(m) > 79.0f)
                    done = 1;
            }
            if (done) {
                d->phase_timer = scale_ticks(10);
                d->shield_mode = SHIELD_SHRINKS;
                m->state = SNAGGLEBEAST_IN_PIT;
                d->phase = d->info.max_health / SNAGGLEBEAST_METER_PARTS;
            }
            break;
        }
        /* Loses the health of one part of the meter, a point every 10 ticks. Then it dies, or climbs out with a new
           exit_goal. */
        case SNAGGLEBEAST_IN_PIT:
            FastVecScale(&d->move, &d->move, 0.4f);
            FastVecAdd(&m->pos, &m->pos, &d->move);
            if (get_moby_anim_frame(m) < 168.0f) {
                moby_point_position(m, 10, &va);
                va.f[2] = 34.6f;
                if (random_integer_below(26) == 0)
                    spawn_ripple_particle(&va, 0, 0x40103080, 1.6f, 14700.0f);
            }
            /* It jumps out and lands with both feet at 168. Each sends out a ring as a stomp does. */
            if (moby_anim_passes_frame(m, 168.0f)) {
                moby_point_position(m, 5, &va);
                spawn_shock_wave((int)m, &va, 58, 1.0f, 25.0f, 2.0f, g_frame_time * 8.0f, 1.0f);
            }
            if (moby_anim_passes_frame(m, 168.5f)) {
                moby_point_position(m, 6, &va);
                spawn_shock_wave((int)m, &va, 58, 1.0f, 25.0f, 2.0f, g_frame_time * 8.0f, 1.0f);
                camera_shake_by_distance(m);
            }
            if (d->phase > 0) {
                if (fast_dec_timer(&d->phase_timer)) {
                    d->phase -= 1;
                    *health -= 1.0f;
                    d->color_fade.color[0] = 250;
                    StartColorFade(m, &d->color_fade);
                    if (*health <= 0.0f) {
                        *health = 0.0f;
                        if (m->next_seq != BEAST_ANIM_LAST_FALL)
                            MobyBlendAnimation(m, BEAST_ANIM_LAST_FALL, 0, random_int_between(10, 13));
                        if (d->checkpoint_cuboid != -1) {
                            set_moby_map_point_state(m, 1);
                            SetDeathBits(m, 0, -1);
                            mission_set_done(m->mission);
                            set_checkpoint(&umbris_cuboids[d->checkpoint_cuboid].pos,
                                           &umbris_cuboids[d->checkpoint_cuboid].rot);
                        }
                        m->state = SNAGGLEBEAST_DIES;
                    } else {
                        if (d->phase > 0) {
                            d->phase_timer = scale_ticks(10);
                        } else {
                            d->phase_timer = scale_ticks(20);
                        }
                    }
                }
            } else {
                if (fast_dec_timer(&d->phase_timer)) {
                    switch (d->pit) {
                        case 0:
                            qcopy(&d->attack_end, &UMBRIS_PATH(d->exit_path)->points[0]);
                            d->standing_bridges &= 0xFE;
                            break;
                        case 1:
                            qcopy(&d->attack_end, &UMBRIS_PATH(d->exit_path)->points[1]);
                            d->standing_bridges &= 0xFD;
                            break;
                        case 2: {
                            /* The farther of two exits. Only the height of the point is read, in the next state. */
                            float d1 = vec_distance_xy(&g_hero.motion.pos, &UMBRIS_PATH(d->exit_path)->points[2]);
                            if (vec_distance_xy(&g_hero.motion.pos, &UMBRIS_PATH(d->exit_path)->points[3]) < d1) {
                                qcopy(&d->attack_end, &UMBRIS_PATH(d->exit_path)->points[2]);
                            } else {
                                qcopy(&d->attack_end, &UMBRIS_PATH(d->exit_path)->points[3]);
                            }
                            d->standing_bridges &= 0xFB;
                            break;
                        }
                    }
                    d->exit_goal = d->exit_waypoints[d->pit];
                    find_straight_ways_between_path_points(
                        (int *)&va, (int)collect_snagglebeast_navigation_ids(m, d, &va), d->waypoint_path);
                    m->state = SNAGGLEBEAST_CLIMBS_OUT;
                }
            }
            break;
        /* After the climb it is put beside the pit, the next stage begins, and it runs off. */
        case SNAGGLEBEAST_CLIMBS_OUT: {
            int iF0;
            if (get_moby_anim_frame(m) > 198.0f) {
                if (m->next_seq != BEAST_ANIM_RUNS)
                    MobyBlendAnimation(m, BEAST_ANIM_RUNS, 0, 0);
                moby_point_position(m, 10, &va);
                qcopy(&d->turn_target, &va);
                d->turn_target.f[2] = d->attack_end.f[2];
                iF0 = 10;
                get_moby_joint_matrices(m, 1, &iF0, &vb);
                matrix_to_euler(&vb, &vg);
                d->turn_target.f[3] = FastAddRots(m->rot.z, vg.f[2]);
            }
            if (m->seq == BEAST_ANIM_RUNS) {
                qcopy(&m->pos, &d->turn_target);
                m->rot.z = d->turn_target.f[3];
                if (d->fall_scenes[d->pit] != -1) {
                    umbris_mobys[d->fall_scenes[d->pit]].command = CAMERA_TRIGGER_OFF;
                }
                m->anim_speed = 1.5f;
                m->command += 1;
                d->chase_frame = 0;
                m->state = SNAGGLEBEAST_LEAVES_PIT;
                d->phase_timer = scale_ticks(55);
            }
            break;
        }
        /* Turns to the hero and pulls with the beam. When it has them it holds them in the air and shakes the ammo
           of one weapon after the other out of them. Ends when no weapon is left, or when it may not suck any more;
           it can also go on to throw. */
        case SNAGGLEBEAST_SUCKS: {
            float beam_distance;
            if (d->suction_started <= 0) {
                if (start_snagglebeast_turn_toward_target(m, d, g_hero.motion.pos.f, BEAST_ANIM_SUCKS, 0))
                    break;
            }
            d->suction_started = 1;
            MobySpringTurn(m, hero_yaw, &d->turn_vel, g_frame_time_sq * DEG(120), g_frame_time_sq * DEG(40),
                           g_frame_time * DEG(120));
            moby_point_position(m, 4, &va);
            beam_distance = update_snagglebeast_suction_beam(m, &va);
            if (m->seq != BEAST_ANIM_SUCKS)
                break;
            qcopy(&d->attack_point, &g_hero.motion.pos);
            d->attack_point.f[2] += 0.6f;
            if (d->attack_reach < hero_dist) {
                d->phase_timer = 0;
                d->attack_reach += g_frame_time * 15.0f;
            } else {
                if (d->hero_caught != 0 || (fast_dec_timer(&d->phase_timer) && beam_distance < 0.6f)) {
                    int item;
                    Hero *g = &g_hero;
                    d->hero_caught = 1;
                    if (g->state.current != HERO_STATE_BEAM_HELD) {
                        /* here attack_start is where they are held now, and attack_end where they are lifted to */
                        qcopy(&d->attack_start, &g_hero.motion.pos);
                        qcopy(&d->attack_end, &g_hero.motion.pos);
                        if (m->pos.z < g->motion.pos.f[2]) {
                            d->attack_end.f[2] = g->motion.pos.f[2] + 2.0f;
                        } else {
                            d->attack_end.f[2] = m->pos.z + 2.0f;
                        }
                        /* the state in which the beam holds them: they have no control and do not move by themselves */
                        HeroEnterMoveState(HERO_STATE_BEAM_HELD, 1);
                        d->phase = 0;
                        d->ammo_path_distance = 20.0f;
                        d->ammo_per_drop = 0;
                    }
                    FastVecSub(&vb, &d->attack_end, &d->attack_start);
                    FastVecScale(&vb, &vb, frame_scale * 0.1f);
                    FastVecAdd(&d->attack_start, &d->attack_start, &vb);
                    qcopy(&HERO_HELD_POS, &d->attack_start);
                    qcopy(&g_hero.motion.pos, &d->attack_start);
                    {
                        Hero *g2 = &g_hero;
                        HERO_HELD_YAW(g2) = FastAddRots(HERO_HELD_YAW(g2), g_frame_time * DEG(1440));
                        g2->motion.rot.f[2] = FastAddRots(HERO_HELD_YAW(g2), g_frame_time * DEG(1440));
                    }
                    d->attack_reach = hero_dist;
                    item = ammo_items_here[d->phase][0];
                    if (item == -1) {
                        d->phase = 0;
                        d->suction_cooldown = scale_ticks(800);
                        d->phase_timer = scale_ticks(240);
                        stop_snagglebeast_suction_beam((int)m);
                        {
                            Hero *g3 = &g_hero;
                            if (g3->state.current == HERO_STATE_BEAM_HELD)
                                HeroEnterMoveState(HERO_STATE_IDLE, 1);
                        }
                        d->wants_suction = 0;
                        if (d->voice != -1) {
                            VoicePoolRow *row = VOICE_ROW(d->voice);
                            if (row->owner == m && row->state != VOICE_FREE) {
                                Sound_StopSlot(d->voice);
                            }
                        }
                        d->voice = -1;
                        m->state = SNAGGLEBEAST_WAITS;
                    } else {
                        /* The ammo of one weapon after the other flies out of them, a pickup a frame: up to
                           8 of the same size, and the first also has what is left over. The weapon is empty then. */
                        int amount = umbris_item_defs[item].min_ammo_drop;
                        int rest;
                        int pos;
                        if (d->ammo_per_drop == 0) {
                            d->ammo_per_drop = weapon_ammo_counts[item] / 8;
                            if (d->ammo_per_drop < amount)
                                d->ammo_per_drop = amount;
                            d->ammo_path_distance =
                                random_float_between(d->ammo_path_distance + 20.0f, d->ammo_path_distance + 100.0f);
                        }
                        amount = d->ammo_per_drop;
                        /* not enough for a whole pickup: drops what there is and goes on to the next weapon */
                        if (weapon_ammo_counts[item] < amount) {
                            amount = weapon_ammo_counts[item];
                            d->ammo_per_drop = 0;
                            d->phase += 1;
                        }
                        rest = weapon_ammo_counts[item] - amount * 8;
                        pos = rest > 0;
                        amount = amount + pos * rest;
                        if (amount > 0) {
                            float landing_z = 0.0f;
                            if (d->ammo_path == -1) {
                                random_vector(vb.f, g_frame_time * 4.0f, g_frame_time * 10.0f);
                                if (vb.f[2] < g_frame_time * 2.0f)
                                    vb.f[2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 6.0f);
                                vec_scale_to_length(&vc, &vb, 0.9f);
                                FastVecAdd(&vc, &vc, &g_hero.motion.pos);
                            } else {
                                char *path = umbris_paths[d->ammo_path];
                                int pidx = 0;
                                float pfrac = 0.0f;
                                float d1;
                                float d2;
                                pidx = select_point_index_by_distance(&g_hero.motion.pos, path, 0.0f);
                                do {
                                    d->ammo_path_distance += 10.0f;
                                    sample_path_dist_first(path, &ve, &pidx, &pfrac, d->ammo_path_distance, 1);
                                    d1 = vec_distance_xy(&g_hero.motion.pos, &ve);
                                    d2 = vec_distance_xy(&m->pos, &ve);
                                } while (d1 < 8.0f || d2 < 12.0f);
                                add_random_xy_offset(ve.f, 0.5f);
                                FastVecSub(&vc, &ve, &g_hero.motion.pos);
                                landing_z = ve.f[2];
                                vec_scale_to_length(&vc, &vc, 0.9f);
                                qcopy(&vb, &vc);
                                vb.f[2] = 0.0f;
                                vec_scale_to_length(&vb, &vb, g_frame_time * 15.0f);
                                FastVecAdd(&vc, &vc, &g_hero.motion.pos);
                                vb.f[2] =
                                    get_jump_rise_speed(&vc, &ve, 0, g_frame_time * 15.0f, g_frame_time_sq * -9.8f);
                                d->ammo_path_distance += random_float_between(0.7f, 2.0f);
                            }
                            Moby_PlaySound(SOUND_AMMO_FALLS, 0, m);
                            {
                                Moby *obj = spawn_ammo_pickup(&vc, item, amount, 0);
                                if (obj != 0) {
                                    qcopy_nc(&((AmmoPickupVars *)obj->pvars)->velocity, &vb);
                                    ((AmmoPickupVars *)obj->pvars)->resting_height = landing_z;
                                    weapon_ammo_counts[item] -= amount;
                                    d->phase_timer = scale_ticks(0);
                                }
                            }
                        }
                    }
                }
            }
            if (!may_suck) {
                d->phase = 0;
                d->suction_cooldown = scale_ticks(15);
                stop_snagglebeast_suction_beam((int)m);
                {
                    Hero *g3 = &g_hero;
                    if (g3->state.current == HERO_STATE_BEAM_HELD)
                        HeroEnterMoveState(HERO_STATE_IDLE, 1);
                }
                d->phase_timer = scale_ticks(70);
                d->wants_suction = 0;
                if (d->voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(d->voice);
                    if (row->owner == m && row->state != VOICE_FREE) {
                        Sound_StopSlot(d->voice);
                    }
                }
                d->voice = -1;
                m->state = SNAGGLEBEAST_WAITS;
            }
            if (may_throw) {
                d->suction_cooldown = scale_ticks(30);
                if (m->next_seq != BEAST_ANIM_THROWS) {
                    int r = random_int_between(0, 2);
                    MobyBlendAnimation(m, BEAST_ANIM_THROWS, r, random_int_between(16, 25));
                }
                stop_snagglebeast_suction_beam((int)m);
                {
                    Hero *g3 = &g_hero;
                    if (g3->state.current == HERO_STATE_BEAM_HELD)
                        HeroEnterMoveState(HERO_STATE_IDLE, 1);
                }
                if (d->voice != -1) {
                    VoicePoolRow *row = VOICE_ROW(d->voice);
                    if (row->owner == m && row->state != VOICE_FREE) {
                        Sound_StopSlot(d->voice);
                    }
                }
                d->voice = -1;
                m->state = SNAGGLEBEAST_THROWS;
            }
            break;
        }
        /* Turns to the pillar and charges. Then a beam grows to the pillar until it is as long as the way to the
           target, and fades. Then it waits. */
        case SNAGGLEBEAST_BREAKS_PILLAR:
            if (d->phase <= PILLAR_ATTACK_STARTS) {
                if (start_snagglebeast_turn_toward_target(m, d, d->mark.f, BEAST_ANIM_BREAKS_PILLAR, 1))
                    break;
            }
            MobySpringTurn(m, fast_atan2(d->mark.f[0] - m->pos.x, d->mark.f[1] - m->pos.y), &d->turn_vel,
                           g_frame_time_sq * DEG(120), g_frame_time_sq * DEG(40), g_frame_time * DEG(120));
            switch (d->phase) {
                case PILLAR_ATTACK_STARTS:
                    if (m->next_seq != BEAST_ANIM_BREAKS_PILLAR)
                        MobyBlendAnimation(m, BEAST_ANIM_BREAKS_PILLAR, 0, random_int_between(10, 13));
                    d->phase_timer = 0;
                    d->phase = PILLAR_ATTACK_AIMS;
                    break;
                case PILLAR_ATTACK_AIMS:
                    /* reads seq and next_seq together: true unless both are BEAST_ANIM_BREAKS_PILLAR */
                    if ((*(unsigned long *)&m->frame & 0xFFFF0000) != 0x07070000 &&
                        m->next_seq != BEAST_ANIM_BREAKS_PILLAR) {
                        MobyBlendAnimation(m, BEAST_ANIM_BREAKS_PILLAR, 0, random_int_between(10, 13));
                    }
                    if (m->seq == BEAST_ANIM_BREAKS_PILLAR) {
                        if (get_moby_anim_frame(m) >= 9.5f) {
                            moby_point_position(m, 0, &vb);
                            moby_point_position(m, 1, &vc);
                            FastVecAdd(&va, &vb, &vc);
                            FastVecScale(&va, &va, 0.5f);
                            qcopy(&d->attack_start, &va);
                            FastVecSub(&d->attack_dir, &d->mark, &d->attack_start);
                            vec_scale_to_length(&d->attack_dir, &d->attack_dir, frame_scale);
                            d->phase = PILLAR_ATTACK_CHARGES;
                        }
                    }
                    break;
                case PILLAR_ATTACK_CHARGES:
                    if ((*(unsigned long *)&m->frame & 0xFFFF0000) != 0x07070000 &&
                        m->next_seq != BEAST_ANIM_BREAKS_PILLAR) {
                        MobyBlendAnimation(m, BEAST_ANIM_BREAKS_PILLAR, 0, random_int_between(7, 10));
                    }
                    if (fast_dec_timer(&d->phase_timer)) {
                        d->phase_timer = scale_ticks(10);
                        spawn_animated_glow_on_joint_particle((char *)m, 0, 800000.0f, 5.0f);
                        spawn_animated_glow_on_joint_particle((char *)m, 1, 800000.0f, 5.0f);
                    }
                    if (get_moby_anim_frame(m) >= 31.5f) {
                        d->attack_reach = 0.0f;
                        d->phase = PILLAR_ATTACK_GROWS;
                        d->attack_start.i[3] = 0;
                    }
                    break;
                case PILLAR_ATTACK_GROWS: {
                    /* It aims at the pillar, but grows until it is as long as the way to the target on top of it. */
                    float r = vec_distance_xy(&m->pos, &target.body_point);
                    d->attack_reach += frame_scale;
                    if (r <= d->attack_reach)
                        d->phase = PILLAR_ATTACK_FADES;
                    if (fast_dec_timer(&d->phase_timer))
                        d->phase_timer = scale_ticks(20);
                    AddDrawCallback(draw_and_probe_snagglebeast_pillar_attack, m);
                    break;
                }
                case PILLAR_ATTACK_FADES:
                    FastVecSub(&va, &d->attack_end, &d->attack_start);
                    vec_scale_to_length(&va, &va, frame_scale);
                    FastVecAdd(&d->attack_start, &d->attack_start, &va);
                    configure_timed_point_light(m, d, 3, &d->attack_start, scale_ticks(30), 0x800060FF, 0, 10.0f);
                    if (d->phase != PILLAR_ATTACK_STARTS) {
                        if (fast_dec_timer(&d->phase_timer))
                            d->phase = PILLAR_ATTACK_ENDS;
                    }
                    AddDrawCallback(draw_and_probe_snagglebeast_pillar_attack, m);
                    break;
                case PILLAR_ATTACK_ENDS:
                    m->anim_speed = 1.0f;
                    d->phase = 0;
                    d->phase_timer = 0;
                    if (m->next_seq != (rand() & 1)) {
                        int r1 = rand() & 1;
                        int r2 = random_int_between(0, 7);
                        MobyBlendAnimation(m, r1, r2, random_int_between(27, 45));
                    }
                    m->state = SNAGGLEBEAST_WAITS;
                    break;
            }
            break;
        /* When the animation of its death is over it explodes, and the infobot appears. */
        case SNAGGLEBEAST_DIES:
            if (d->hud_element != -1) {
                set_hud_element_flags(d->hud_element, 0);
                d->hud_element = -1;
            }
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                vec_scale_to_length(&d->move, &d->move, 1.0f);
                d->move.f[2] = 1.0f;
                qcopy(&va, &m->pos);
                va.f[2] = d->pit_floor_z + 1.0f;
                spawn_explosion(m, &d->move, &va, 0.0f, 0.0f, 20, 12, 64, 7.0f, 5.0f, 10.0f, 1.0f, -1, 50.0f, 1, 1, -1,
                                0);
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                if (d->reward_moby != -1)
                    infobot_appear(&umbris_mobys[d->reward_moby]);
                m->state = SNAGGLEBEAST_IS_GONE;
                m->pos.z = 20.0f;
            }
            break;
        /* After the animation it breaks the pillar when the hero stands on one, else it waits. */
        case SNAGGLEBEAST_IS_HURT:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                if (hero_on_pillar) {
                    d->phase = 0;
                    {
                        Hero *g = &g_hero;
                        qcopy(&d->mark, &g->ground_moby->pos);
                    }
                    d->mark.f[2] += 3.0f;
                    m->state = SNAGGLEBEAST_BREAKS_PILLAR;
                } else {
                    m->state = SNAGGLEBEAST_WAITS;
                }
            }
            break;
        /* Not to be seen any more: raises raised_moby to the surface of the pit, then removes itself. */
        case SNAGGLEBEAST_IS_GONE:
            if (d->light_slot != -1)
                release_point_light_slot(d->light_slot);
            if (d->raised_moby == -1 || !(LEVEL_MOBY(d->raised_moby)->pos.z < 34.5f)) {
                DeleteMoby(m);
                return;
            }
            LEVEL_MOBY(d->raised_moby)->pos.z += (34.6f - LEVEL_MOBY(d->raised_moby)->pos.z) * 0.1f;
            break;
        case SNAGGLEBEAST_STATE_17:
            break;
    }
    FastVecSub(&d->move, &m->pos, &old_pos);
    if (m->state < SNAGGLEBEAST_DIES)
        add_ground_shadow(m, 2.5f);
    update_timed_point_light_color(d);
}
