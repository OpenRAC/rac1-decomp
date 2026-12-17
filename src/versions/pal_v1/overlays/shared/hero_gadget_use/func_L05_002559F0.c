/* The PAL v1.00 version. The shared one, in src/overlays/shared/hero_gadget_use.c, says what it does. */
int update_hero_hoverboard_crash(void) {
    Hero *g;
    CollisionHit *h;
    LevelPath *pp;
    Moby *m;
    float *vp;
    LevelPath *pts;
    float v1[4];
    float v2[4];
    float v3[4];
    float f0;
    float f1;
    float f2;
    float f20;
    int r16;
    int r4;
    int ok;
    int ee;
    unsigned char c;

    g = &g_hero;
    /* A wall right in front, steeper than 70 degrees, and the hero goes faster than 12 a second. */
    if (!(g_frame_time * 12.0f < g->motion.flat_speed))
        goto no_wall;
    f20 = 0.0f;
    transform_hero_local_offset_to_world(v1, f20, f20, 0.75f);
    vp = v2;
    qcopy(vp, v1);
    qcopy(v3, g->motion.velocity.f);
    vec_scale_to_length(v3, v3, 0.55f);
    FastVecAdd(v3, v3, g->motion.velocity.f);
    v3[2] = f20;
    FastVecAdd(vp, v1, v3);
    if (!coll_line(v1, vp, 2, 0, 0))
        goto no_wall;
    h = &rilgar_coll_hit;
    if (h->moby != 0)
        goto no_wall;
    if (h->unk1C == 0)
        goto no_wall;
    if (!(DEG(70) < fast_atan2(h->normal.f[2], vector_length_xy(h->normal.f))))
        goto no_wall;
    g->wall_hit_yaw = FastAddRots(fast_atan2(h->normal.f[0], h->normal.f[1]), DEG(180));
    if (!(FastDiffRots(fast_atan2(g->motion.velocity.f[0], g->motion.velocity.f[1]), g->wall_hit_yaw) < DEG(45)))
        goto no_wall;
    if (g->ground_distance < 1.0f) {
        l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_WALL_HIT, 1);
        return 1;
    }
    l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
    return 1;

    /* Hit something with the board, or fell too low. */
no_wall:
    if (g_hero.wall_hit != 0) {
        f20 = vector_length_xy(g_hero.motion.displacement.f);
        if (f20 < vector_length_xy(g_hero.motion.velocity.f) * 0.25f) {
            l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
            return 1;
        }
    }
    ee = g_current_level_index_r;
    if (ee == LEVEL_RILGAR) {
        if (g_hero.motion.pos.f[2] < 61.4f) {
            g_hero.board_floor_z = 61.4f;
            l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_SPLASH, 1);
            return 1;
        }
    }
    if (ee == LEVEL_KALEBO3) {
        if (g_hero.motion.pos.f[2] < 76.0f) {
            g_hero.board_floor_z = 76.0f;
            l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_SPLASH, 1);
            return 1;
        }
        if (g_hero.on_slip_ground != 0) {
            if (g_hero.ground_distance < 0.1f) {
                l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
                return 1;
            }
        }
    }
    if (g_hero.frames_off_ground.s != 0)
        goto landing;
    pp = g_hero.race_path;
    if (pp == 0)
        goto on_track;
    vp = g_hero.motion.pos.f;
    r16 = select_point_index_by_distance(vp, pp, 0.0f);
    r4 = offset_path_index(g_hero.race_path, r16, -1, 1);
    g_hero.wrong_way_path_point = r16;
    if (g_current_level_index_r != LEVEL_RILGAR)
        goto on_track;
    pts = g_hero.race_path;
    f1 = ((LevelPath *)((char *)pts + (r16 << 4)))->points[0].z;
    f0 = ((LevelPath *)((char *)pts + (r4 << 4)))->points[0].z;
    if (f1 < f0)
        f20 = f1;
    else
        f20 = f0;
    f2 = vec_distance_xy(vp, &pts->points[r16]);
    if (0.5f < f20 - g_hero.motion.pos.f[2]) {
        if (4.0f < f2) {
            l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
            return 1;
        }
    }

    /* Off a ramp without a jump: the pose for the air. */
on_track:
    if (g_hero.frames_off_ground.s != 0)
        goto landing;
    if (g_hero.hoverboard_airborne == 0)
        goto landing;
    if (g_hero.board_jump_frames != 0)
        goto landing;
    m = g_hero.moby;
    if (m->prev_seq != HERO_ANIM_BOARD_AIR && m->prev_seq != HERO_ANIM_BOARD_AIR_ARMED)
        goto landing;
    if (m->prev_frame < 13) {
        int r = select_hero_hoverboard_animation_variant();
        int t = scale_ticks(7);
        set_hero_animation(r, 14, (float)t);
    }

    /* The landing. */
landing:
    ok = (g_hero.frames_off_ground.s == 0);
    if (g_hero.wall_hit != 0) {
        if (absolute_float(g_hero.wall_contact_point.f[2] - g_hero.ground_z.f) < 0.05f)
            ok = 1;
    }
    if (ok == 0)
        return 0;
    if (g_hero.board_jump_frames == 0)
        return 0;
    if (!(g_hero.motion.velocity.f[2] < 0.0f))
        return 0;
    f20 = DEG(60);
    if (f20 < absolute_float(g_hero.motion.rot.f[1])) {
        l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
        return 1;
    }
    if (f20 < absolute_float(g_hero.motion.rot.f[0])) {
        l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
        return 1;
    }
    if (DEG(80) < FastDiffRots(g_hero.motion.rot.f[2], g_hero.board_air_yaw)) {
        l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
        return 1;
    }
    if (g_hero.moby->prev_seq >= HERO_ANIM_BOARD_TRICK_1 && g_hero.moby->prev_seq <= HERO_ANIM_BOARD_TRICK_4) {
        if (g_hero.anim_frame < (float)((int *)&hoverboard_trick_min_frames)[g_hero.air_pose_index]) {
            l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
            return 1;
        }
    }

    if (gSpecialItems[SPECIAL_ITEM_ZOOMERATOR] != 0) {
        if (g_current_level_index_r == LEVEL_RILGAR && g_hero.trick_count == 4 && g_hero.trick_most_turns >= 4) {
            unsigned char *skill_points = (unsigned char *)gSkillPoints;
            if (skill_points[7] == 0) {
                skill_points[7] = 1;
                allocate_voice_for_bank_entry(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
        g_hero.trick_score = 0;
    }

    if (g_hero.state.current == HERO_STATE_HOVERBOARD_JUMP) {
        l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD, 0);
        ee = (int)g_hero.moby;
        if (((Moby *)ee)->prev_seq != HERO_ANIM_BOARD_AIR && ((Moby *)ee)->prev_seq != HERO_ANIM_BOARD_AIR_ARMED) {
            int r = select_hero_hoverboard_animation_variant();
            int t = scale_ticks(7);
            set_hero_animation(r, 14, (float)t);
        }
        return 1;
    }
    c = g_hero.moby->prev_seq;
    if (c != HERO_ANIM_BOARD_AIR && c != HERO_ANIM_BOARD_AIR_ARMED) {
        int r = select_hero_hoverboard_animation_variant();
        int t = scale_ticks(7);
        set_hero_animation(r, 14, (float)t);
    }
    return 0;
}
