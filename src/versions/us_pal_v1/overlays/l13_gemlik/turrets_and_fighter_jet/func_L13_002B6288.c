/* The US and PAL v1.00 version. It has no quick drops of
   the bolts near height 248 and keeps all birds of a crowd, and side_timer has 32 bits. The shared one, in
   src/overlays/l13_gemlik/turrets_and_fighter_jet.c, says what it does. */
extern void InitKnockback(void *, void *, float, int, int, int);
/* The numbers for hits and jumps, at their places in each of the two versions; the tools do not find them. */
#undef robosquawker_knockback_speed
#undef robosquawker_knockback_lift
#undef robosquawker_jump_speed
#undef robosquawker_jump_gravity
#undef robosquawker_suck_anims
#undef robosquawker_explosion_slots
#if defined(VERSION_US)
#define robosquawker_knockback_speed D_U_L13_00161394
#define robosquawker_knockback_lift D_U_L13_00161390
#define robosquawker_jump_speed D_U_L13_00161398
#define robosquawker_jump_gravity D_U_L13_0016139C
#define robosquawker_suck_anims D_U_L13_001613A0
#define robosquawker_explosion_slots D_U_L13_001613B0
#else
#define robosquawker_knockback_speed D_E1_L13_00161314
#define robosquawker_knockback_lift D_E1_L13_00161310
#define robosquawker_jump_speed D_E1_L13_00161318
#define robosquawker_jump_gravity D_E1_L13_0016131C
#define robosquawker_suck_anims D_E1_L13_00161320
#define robosquawker_explosion_slots D_E1_L13_00161330
#endif
extern float robosquawker_knockback_speed SDATA(robosquawker_knockback_speed);
extern float robosquawker_knockback_lift SDATA(robosquawker_knockback_lift);
extern float robosquawker_jump_speed SDATA(robosquawker_jump_speed);
extern float robosquawker_jump_gravity SDATA(robosquawker_jump_gravity);
extern short robosquawker_suck_anims;
extern int robosquawker_explosion_slots[] MACRO_ADDR;
/* Update of a Robosquawker. It waits in the air or on the ground, drops down or starts to run when a target comes
   within its range, and pecks it for 1 damage. A hit, or one that attacks, alerts its whole group. One hit kills.
   When it dies it flies away and blows up. */
void robosquawker_update(Moby *moby) {
    RobosquawkerVars *vars;
    PlainVec old_pos;
    TargetLock target;
    PlainVec way; /* also the push of a hit */
    PlainVec place; /* where it goes */
    PlainVec from_home; /* from its home to the target */
    int result;
    float damage;
    float yaw;
    float speed;
    float time;
    HitMessage *hit;
    Moby *target_moby;

    vars = (RobosquawkerVars *)moby->pvars;
    apply_big_head_cheat(moby, 0, &vars->size, 2.5f);
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, gemlik_camera_pos) < 28.0f) {
            set_ground_height_band(moby);
            moby->shadow_range = 22;
        }
    }
    if (gemlik_game_mode == GAME_MODE_CUTSCENE) {
        moby->collision = 0;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        return;
    }
    moby->collision = moby->pclass->collision;
    moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    FindNearestTargetMoby(moby, vars->range + 4.0f, &target);
    target_moby = target.moby;
    if (target_moby == 0 ||
        (vars->alert_timer == 0 && vars->target_area != -1 && is_point_in_cuboid(&target, vars->target_area) == 0)) {
        target.moby = 0;
        target_moby = 0;
        qzero(&target);
    }
    qcopy(&old_pos, &moby->pos);
    if (vars->info.taunter != 0) {
        vars->alert_timer = scale_ticks(240);
    }
    vars->info.taunter = 0;
    FastDecTimer(&vars->unk_208);
    if (moby->state != SQUAWKER_STARTS) {
        if (FastDecTimer(&vars->alert_timer) != 0) {
            vars->range = vars->home.f[3];
        } else {
            vars->range = vars->alert_range;
        }
    }
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    ComputeHitResponse(moby, hit, &vars->info.health, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    FastDecTimer(&vars->info.hurt_timer);
    /* after a hit it cannot be hurt for the first quarter of a second */
    if (vars->info.hurt_timer < scale_ticks(45) && hit != 0 && moby->state != SQUAWKER_DIES) {
        if (((Moby *)hit->source)->oclass >= MOBY_CLASS_PYROCITOR &&
            ((Moby *)hit->source)->oclass <= MOBY_CLASS_TESLA_CLAW && vars->info.hurt_timer != 0) {
            /* these two go on hitting: only the first one counts */
            hit->damage = 0.0f;
        }
        ALERT_GROUP(SQUAWKER_ATTACK);
        if (hit->damage != 0.0f) {
            yaw = fast_atan2(moby->pos.x - target.pos.f[0], moby->pos.y - target.pos.f[1]);
            vars->knock.height = 0.5f;
            vars->knock.radius = 514;
            vars->info.health -= hit->damage;
            vars->knock.gravity = 0.0055f;
            vars->knock.drag = 0.0011f;
            vars->knock.speed = robosquawker_knockback_speed * g_frame_time;
            vars->knock.rise_speed = robosquawker_knockback_lift * g_frame_time;
            vars->knock.flags = 9;
            vars->knock.unk_3D = 0;
            if (vars->info.health <= 0.0f) {
                moby->flags &= ~MOBY_IS_TARGET;
                vars->knock.speed = g_frame_time * 10.0f;
                vars->knock.rise_speed = g_frame_time * 5.5f;
                way = *(PlainVec *)&hit->push;
                split_hit_push(&way, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, yaw, (rand() & 1) + SQUAWKER_ANIM_THROWN, 1, 0);
                vars->knock.top_anim_time = 11.0f;
                vars->knock.land_anim_time = 18.0f;
                moby->state = SQUAWKER_DIES;
                release_robosquawker_beam(vars);
                vars->fade.color[0] = 120;
                StartColorFade(moby, &vars->fade);
                SetDeathBits(moby, 0, -1);
            } else {
                way = *(PlainVec *)&hit->push;
                split_hit_push(&way, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, yaw, (rand() & 1) + SQUAWKER_ANIM_THROWN, 1, 0);
                vars->knock.top_anim_time = 5.0f;
                vars->knock.land_anim_time = 10.0f;
                moby->state = SQUAWKER_IS_THROWN;
                release_robosquawker_beam(vars);
                vars->fade.color[0] = 250;
                vars->info.hurt_timer = scale_ticks(60);
                StartColorFade(moby, &vars->fade);
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    switch (moby->state) {
        /* Once: its home is where the level puts it. It stands there, or hovers 6 above it. */
        case SQUAWKER_STARTS:
            qcopy(&vars->home, &moby->pos);
            vars->home.f[3] = vars->range;
            if (vars->kind != SQUAWKER_KIND_FLIES) {
                moby->state = SQUAWKER_STANDS;
                PLAY_ANIM(SQUAWKER_ANIM_STAND, 0, 0);
            } else {
                moby->state = SQUAWKER_HOVERS;
                moby->pos.z += 6.0f;
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, 0);
            }
            vars->alert_timer = 0;
            vars->unk_208 = 0;
            vars->info.wrench_sound = 0;
            vars->info.health = 1.0f;
            vars->info.max_health = 1;
            vars->info.look_range = 8;
            vars->info.look_height = 4;
            MoveCtl_Init(&vars->walk);
            vars->walk.radius = 909;
            vars->walk.max_step_up = 2.0f;
            vars->walk.max_step_down = 2.0f;
            vars->walk.max_speed = vars->speed * g_frame_time;
            vars->walk.flags |= WALK_NOT_ON_MOBYS | WALK_INTO_WATER;
            if (rand() & 1) {
                moby->flags |= MOBY_MIRRORED;
            }
            vars->suck.anims = (u8 *)&robosquawker_suck_anims;
            if (vars->fly_path != -1) {
                vars->fly_point = select_point_index_by_distance(&moby->pos, gemlik_paths[vars->fly_path], 0.0f);
            }
            break;
        /* In the air. Drops when a target is near or the group attacks. Else it goes on along its path, or from time
           to time to another place near its home. It only drops where there is ground. */
        case SQUAWKER_HOVERS: {
            float ground;

            update_robosquawker_beam(moby, vars);
            FastVecSub(&way, &target, &moby->pos);
            ground = probe_ground_height(&moby->pos, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f);
            /* 1 or less: there is no ground below */
            if (ground > 1.0f && vector_length_xy(&way) < vars->range + 4.0f &&
                absolute_float(moby->pos.z - target.pos.f[2]) < 10.0f && random_integer_below(19) == 0) {
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                moby->state = SQUAWKER_DROPS;
                release_robosquawker_beam(vars);
            } else if (ground > 1.0f && moby->command == SQUAWKER_ATTACK && random_integer_below(4) == 0) {
                PICK_SIDE();
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                release_robosquawker_beam(vars);
                moby->state = SQUAWKER_DROPS;
                clear_vector(&vars->info.velocity);
                moby->command = SQUAWKER_NO_COMMAND;
            } else if (vars->fly_path != -1) {
                LevelPath *path;

                path = (LevelPath *)gemlik_paths[vars->fly_path];
                if (fast_vec_dist(&moby->pos, &path->points[vars->fly_point]) < 0.25f) {
                    vars->fly_point += 1;
                    if (vars->fly_point >= path->count) {
                        vars->fly_point = 0;
                    }
                }
                qcopy(&vars->goal, &path->points[vars->fly_point]);
                moby->state = SQUAWKER_FLIES_PATH;
            } else if (fast_dec_timer(&vars->wait_timer) != 0) {
                int i;

                vars->wait_timer = scale_ticks(random_int_between(40, 120));
                /* a place 5 to 7 m above its home and up to 4 m beside it, with ground below */
                for (i = 0; i < 10; i++) {
                    float dist;
                    float angle;

                    dist = random_float_between(0.0f, 4.0f);
                    angle = random_angle_radians();
                    place.f[0] = FastCos(angle) * dist;
                    place.f[1] = FastSin(angle) * dist;
                    place.f[2] = 0.0f;
                    place.f[2] = random_float_between(5.0f, 7.0f);
                    FastVecAdd(&vars->goal, &place, &vars->home);
                    if (probe_ground_height(&vars->goal, 288, 0.5f) > 1.0f) {
                        break;
                    }
                }
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                moby->state = SQUAWKER_FLIES;
            }
            break;
        }
        /* Flies to `goal`, slower on the last metre, and hovers there. */
        case SQUAWKER_FLIES: {
            float yaw_to_place;

            yaw_to_place = fast_atan2(vars->goal.f[0] - moby->pos.x, vars->goal.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw_to_place, &vars->turn_velocity, 0.03f, 0.6f, 0.09f);
            speed = FastVecLength(&vars->info.velocity);
            moby->anim_speed = speed * 20.0f + 1.0f;
            FastVecSub(&vars->info.velocity, &vars->goal, &moby->pos);
            if (FastVecLength(&vars->info.velocity) > 1.0f) {
                ApproachValue(&speed, g_frame_time * 4.0f, (&g_frame_time)[1] * 6.0f);
            } else {
                ApproachValue(&speed, g_frame_time, (&g_frame_time)[1] * 8.0f);
            }
            ClampVectorLength(&vars->info.velocity, speed);
            FastVecAdd(&way, &vars->info.velocity, &moby->pos);
            /* it stops at a wall, and looks for another place */
            if (coll_sphere(&way, 1.2f, 0, moby) != 0) {
                clear_vector(&vars->info.velocity);
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                moby->state = SQUAWKER_HOVERS;
            } else {
                qcopy(&moby->pos, &way);
            }
            if (fast_vec_dist(&moby->pos, &vars->goal) < speed || speed == 0.0f) {
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                moby->state = SQUAWKER_HOVERS;
            }
            update_robosquawker_beam(moby, vars);
            break;
        }
        /* Flies along its path from point to point. At each point it looks for a target, as in SQUAWKER_HOVERS. */
        case SQUAWKER_FLIES_PATH: {
            LevelPath *path;
            float yaw_to_place;
            float left;

            path = (LevelPath *)gemlik_paths[vars->fly_path];
            yaw_to_place = fast_atan2(vars->goal.f[0] - moby->pos.x, vars->goal.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw_to_place, &vars->turn_velocity, 0.018f, 0.8f, 0.09f);
            FastVecSub(&vars->info.velocity, &vars->goal, &moby->pos);
            ClampVectorLength(&vars->info.velocity, g_frame_time * 4.0f);
            FastVecAdd(&way, &vars->info.velocity, &moby->pos);
            moby->anim_speed = FastVecLength(&vars->info.velocity) * 20.0f + 1.0f;
            if (coll_sphere(&way, 1.2f, 0, moby) != 0) {
                /* something is in the way: a place near its home, as in SQUAWKER_HOVERS */
                int i;

                vars->wait_timer = scale_ticks(120);
                for (i = 0; i < 10; i++) {
                    float dist;
                    float angle;

                    dist = random_float_between(0.0f, 3.0f);
                    angle = random_angle_radians();
                    place.f[0] = FastCos(angle) * dist;
                    place.f[1] = FastSin(angle) * dist;
                    place.f[2] = 0.0f;
                    place.f[2] = random_float_between(5.0f, 7.0f);
                    FastVecAdd(&vars->goal, &place, &vars->home);
                    if (probe_ground_height(&vars->goal, 288, 0.5f) > 1.0f) {
                        break;
                    }
                }
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                moby->state = SQUAWKER_FLIES;
            } else {
                qcopy(&moby->pos, &way);
            }
            left = fast_vec_dist(&moby->pos, &vars->goal);
            if (left < FastVecLength(&vars->info.velocity)) {
                float ground;

                vars->fly_point += 1;
                if (vars->fly_point >= path->count) {
                    vars->fly_point = 0;
                }
                qcopy(&vars->goal, &path->points[vars->fly_point]);
                vars->goal.f[2] = vars->goal.f[2] + random_float_between(-0.2f, 0.2f);
                ground = probe_ground_height(&moby->pos, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f);
                /* BUG: `place` is not the way to the target here. It was never set, unless it
                   hit something in this frame. */
                if (ground > 1.0f && vector_length_xy(&place) < vars->range + 4.0f &&
                    absolute_float(moby->pos.z - target.pos.f[2]) < 10.0f && random_integer_below(19) == 0) {
                    PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                    qzero(&vars->info.velocity);
                    moby->state = SQUAWKER_DROPS;
                    release_robosquawker_beam(vars);
                } else if (ground > 1.0f && moby->command == SQUAWKER_ATTACK && random_integer_below(4) == 0) {
                    PICK_SIDE();
                    PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                    release_robosquawker_beam(vars);
                    qzero(&vars->info.velocity);
                    moby->state = SQUAWKER_DROPS;
                    clear_vector(&vars->info.velocity);
                    moby->command = SQUAWKER_NO_COMMAND;
                }
            }
            update_robosquawker_beam(moby, vars);
            break;
        }
        /* Falls, lands and starts to run at the target. */
        case SQUAWKER_DROPS: {
            float ground;

            ground = probe_ground_height(&moby->pos, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f);
            ApproachValue(&vars->info.velocity.z, -(g_frame_time * 8.0f), (&g_frame_time)[1] * 10.8f);
            MoveMobyWithCollision_v(moby, &vars->info.velocity, 0.6f, 0.5f, 0.0f, 0);
            /* the animation starts 45 frames before it lands */
            if (moby->next_seq != SQUAWKER_ANIM_LAND &&
                moby->pos.z - ground <= g_frame_time * 8.0f * scale_frames(45.0f) &&
                moby->next_seq != SQUAWKER_ANIM_LAND) {
                MobyBlendAnimation(moby, SQUAWKER_ANIM_LAND, 0, scale_ticks(5));
            }
            if (moby->pos.z <= ground) {
                moby->pos.z = ground;
                PICK_SIDE();
                moby->state = SQUAWKER_CHASES;
                clear_vector(&vars->info.velocity);
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            }
            break;
        }
        /* Flies up to 6 above the ground, then hovers. */
        case SQUAWKER_TAKES_OFF: {
            float ground;

            ground = probe_ground_height(&moby->pos, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f);
            if (moby->pos.z - ground < 3.0f) {
                ApproachValue(&vars->info.velocity.z, g_frame_time * 8.0f, (&g_frame_time)[1] * 10.8f);
            } else {
                ApproachValue(&vars->info.velocity.z, g_frame_time, (&g_frame_time)[1] * 10.8f);
            }
            MoveMobyWithCollision_v(moby, &vars->info.velocity, 0.6f, 0.5f, 0.0f, 0);
            moby->anim_speed = 6.0f - (moby->pos.z - ground) / 6.0f * 5.0f;
            if (ground + 6.0f <= moby->pos.z) {
                moby->pos.z = ground + 6.0f;
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                moby->state = SQUAWKER_HOVERS;
                clear_vector(&vars->info.velocity);
            }
            update_robosquawker_beam(moby, vars);
            break;
        }
        /* On the ground. A near target startles it; it joins the attack of its group; a flier takes off when the
           target is far away. */
        case SQUAWKER_STANDS:
            FastVecSub(&way, &target, &moby->pos);
            if (FastVecLength(&way) < vars->range + 4.0f && absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f &&
                random_integer_below(19) == 0) {
                moby->state = SQUAWKER_IS_STARTLED;
                PLAY_ANIM(SQUAWKER_ANIM_LOOK, 0, scale_ticks(3));
            } else if (moby->command == SQUAWKER_ATTACK && random_integer_below(19) == 0) {
                PICK_SIDE();
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
                moby->command = SQUAWKER_NO_COMMAND;
            } else if (FastVecLength(&way) > vars->range + 6.0f && vars->kind == SQUAWKER_KIND_FLIES) {
                qzero(&vars->info.velocity);
                moby->state = SQUAWKER_TAKES_OFF;
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
            }
            update_robosquawker_ground_height(moby, vars);
            break;
        /* As standing, but the target has to come closer. */
        case SQUAWKER_STATE_8:
            FastVecSub(&way, &target, &moby->pos);
            if (FastVecLength(&way) < vars->range - 4.0f && absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f &&
                random_integer_below(19) == 0) {
                moby->state = SQUAWKER_IS_STARTLED;
                moby->pos.z += 1.0f;
                PLAY_ANIM(SQUAWKER_ANIM_LOOK, 0, scale_ticks(3));
            }
            break;
        /* Turns to its home, and jumps there when the target is near that home or the group jumps. */
        case SQUAWKER_WAITS_TO_JUMP: {
            float yaw_to_place;

            yaw_to_place = fast_atan2(vars->home.f[0] - moby->pos.x, vars->home.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw_to_place, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            FastVecSub(&way, &target, &vars->home);
            if ((FastVecLength(&way) < vars->range && absolute_float(vars->home.f[2] - target.pos.f[2]) < 8.0f) ||
                moby->command == SQUAWKER_JUMP) {
                ALERT_GROUP(SQUAWKER_JUMP);
                PLAY_ANIM((rand() & 1) + SQUAWKER_ANIM_THROWN, 0, scale_ticks(3));
                vars->knock.drag = 0.0f;
                vars->knock.gravity = robosquawker_jump_gravity;
                vars->knock.speed = robosquawker_jump_speed * g_frame_time;
                vars->knock.rise_speed = get_jump_rise_speed(
                    &moby->pos, &vars->home, &time, robosquawker_jump_speed * g_frame_time, -robosquawker_jump_gravity);
                vars->knock.flags = KNOCK_NO_TURN | 8 | 1; /* what 8 and 1 do is not known */
                vars->knock.unk_3D = 0;
                InitKnockback(moby, &vars->knock, moby->rot.z, (rand() & 1) + SQUAWKER_ANIM_THROWN, 1, 0);
                vars->knock.top_anim_time = 5.0f;
                vars->knock.land_anim_time = 10.0f;
                update_robosquawker_beam(moby, vars);
                moby->state = SQUAWKER_JUMPS;
            }
            break;
        }
        /* In the air. Runs at the target when it lands, and is removed when it falls below 5. */
        case SQUAWKER_JUMPS:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_HIT_GROUND) {
                release_robosquawker_beam(vars);
                qzero(&vars->knock);
                moby->state = SQUAWKER_CHASES;
                PICK_SIDE();
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 8, scale_ticks(3));
                return;
            } else if (moby->pos.z < 5.0f) {
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
                return;
            }
            break;
        /* By chance it soon alerts the group and runs at the target. Otherwise it keeps standing. */
        case SQUAWKER_IS_STARTLED: {
            float yaw_away;

            yaw_away = fast_atan2(moby->pos.x - target.pos.f[0], moby->pos.y - target.pos.f[1]);
            MobySpringTurn(moby, yaw_away, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            FastVecSub(&way, &target, &moby->pos);
            if (FastVecLength(&way) < vars->range && absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f &&
                random_integer_below(19) == 0) {
                ALERT_GROUP(SQUAWKER_ATTACK);
                PICK_SIDE();
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
                moby->command = SQUAWKER_NO_COMMAND;
            } else if (moby->command == SQUAWKER_ATTACK && random_integer_below(19) == 0) {
                PICK_SIDE();
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
                moby->command = SQUAWKER_NO_COMMAND;
            }
            if (moby->next_seq == SQUAWKER_ANIM_LOOK && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, SQUAWKER_ANIM_STAND, 0, scale_ticks(3));
            }
            update_robosquawker_ground_height(moby, vars);
            break;
        }
        /* Runs at the target, or along its path to it, a bit to one side. It pecks when it is near enough. It goes
           home when the target is far from there and the group does not attack. */
        case SQUAWKER_CHASES: {
            float steepness;
            int walked;
            float yaw_to_place;
            float dist;

            steepness = absolute_float(moby->pos.z - target.pos.f[2]);
            steepness = steepness / vec_distance_xy(&moby->pos, &target);
            if (vars->area_path != -1) {
                select_list_point_toward_target(moby, gemlik_paths[vars->area_path], &target, &place);
            } else {
                qcopy(&place, &target);
            }
            yaw_to_place = fast_atan2(place.f[0] - moby->pos.x, place.f[1] - moby->pos.y) + vars->side_angle;
            MobySpringTurn(moby, yaw_to_place, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            way.f[0] = FastCos(moby->rot.z) * 2.0f;
            way.f[1] = FastSin(moby->rot.z) * 2.0f;
            way.f[2] = 0.0f;
            walked = MobySteerToward(moby, &vars->walk, &way, &place, 1.0f);
            if (fast_dec_timer(&vars->side_timer) != 0) {
                vars->side_timer = scale_ticks((int)random_float_between(30.0f, 90.0f));
                vars->side_angle = -vars->side_angle;
            }
            FastVecSub(&from_home, &target, &vars->home);
            dist = vec_distance_xy(&moby->pos, &target);
            if ((dist < 1.5f || (TARGET_IS_CHICKEN && dist < 2.3f)) && !(walked & WALK_BLOCKED)) {
                moby->state = SQUAWKER_PECKS;
                PLAY_ANIM(SQUAWKER_ANIM_PECK, 0, scale_ticks(3));
            } else {
                /* it does not go up or down to a target that is more above it than away */
                if (steepness > 1.0f || (walked & WALK_BLOCKED)) {
                    moby->pos.x = old_pos.f[0];
                    moby->pos.y = old_pos.f[1];
                }
                if (FastVecLength(&from_home) < vars->range + 4.0f &&
                    absolute_float(moby->pos.z - target.pos.f[2]) < 8.0f) {
                    ALERT_GROUP(SQUAWKER_ATTACK);
                } else if (moby->command != SQUAWKER_ATTACK) {
                    moby->state = SQUAWKER_GOES_HOME;
                }
            }
            moby->command = SQUAWKER_NO_COMMAND;
            update_robosquawker_ground_height(moby, vars);
            break;
        }
        /* Pecks until the target is more than 1.5 away, then runs again. */
        case SQUAWKER_PECKS: {
            float yaw_to_target;
            int pecking;
            float frame;
            float height_off;
            float dist;
            float off;
            float ground;

            yaw_to_target = fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw_to_target, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            pecking = moby->seq == moby->next_seq;
            frame = get_moby_anim_frame(moby);
            height_off = absolute_float(moby->pos.z - target.pos.f[2]);
            dist = vec_distance_xy(&moby->pos, &target);
            off = FastDiffRots(fast_atan2(target.pos.f[0] - moby->pos.x, target.pos.f[1] - moby->pos.y), moby->rot.z);
            /* its beak comes down in frame 13 */
            if (pecking && absolute_float(frame - 13.0f) < 0.2f && height_off < 1.5f &&
                (dist < 2.0f || (TARGET_IS_CHICKEN && dist < 2.6f)) && off < DEG(15)) {
                way.f[0] = FastCos(moby->rot.z) * 0.2f;
                way.f[1] = FastSin(moby->rot.z) * 0.2f;
                way.f[2] = 0.0f;
                qcopy(&place, &target);
                place.f[2] += 0.75f;
                if (target_moby != 0) {
                    PostHitMessage(target_moby, (int)moby, HIT_HURTS_HERO, &place, &way, 1.0f);
                }
            }
            if ((moby->anim_flags & MOBY_ANIM_LOOPED) && vec_distance_xy(&moby->pos, &target) > 1.5f) {
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            }
            ground = probe_ground_height(&moby->pos, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f);
            vars->walk.fall_speed -= (&g_frame_time)[1] * 9.8f;
            moby->pos.z += vars->walk.fall_speed;
            if (moby->pos.z < ground) {
                vars->walk.fall_speed = 0.0f;
                moby->pos.z = ground;
            }
            update_robosquawker_ground_height(moby, vars);
            break;
        }
        /* Runs home and stands there. Attacks again when the target comes near that home, or when the group attacks. */
        case SQUAWKER_GOES_HOME: {
            int walked;
            float yaw_to_place;

            if (vars->area_path != -1) {
                select_list_point_toward_target(moby, gemlik_paths[vars->area_path], &vars->home, &place);
            } else {
                qcopy(&place, &vars->home);
            }
            yaw_to_place = fast_atan2(place.f[0] - moby->pos.x, place.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw_to_place, &vars->turn_velocity, 0.02f, 0.3f, 0.1f);
            way.f[0] = FastCos(moby->rot.z) * 2.0f;
            way.f[1] = FastSin(moby->rot.z) * 2.0f;
            way.f[2] = 0.0f;
            walked = MobySteerToward(moby, &vars->walk, &way, &place, 1.0f);
            if (vec_distance_xy(&moby->pos, &vars->home) < 2.0f) {
                moby->state = SQUAWKER_STANDS;
                PLAY_ANIM(SQUAWKER_ANIM_STAND, 0, scale_ticks(3));
            }
            FastVecSub(&from_home, &target, &vars->home);
            if (FastVecLength(&from_home) < vars->range) {
                ALERT_GROUP(SQUAWKER_ATTACK);
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            } else if (moby->command == SQUAWKER_ATTACK) {
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            } else if (walked & WALK_BLOCKED) {
                moby->pos.x = old_pos.f[0];
                moby->pos.y = old_pos.f[1];
                moby->state = SQUAWKER_IS_STUCK;
                PLAY_ANIM(SQUAWKER_ANIM_LOOK, 0, scale_ticks(3));
            }
            update_robosquawker_ground_height(moby, vars);
            moby->command = SQUAWKER_NO_COMMAND;
            break;
        }
        /* Thrown by a hit that did not kill. Runs at the target when it lands. */
        case SQUAWKER_IS_THROWN:
            if (step_moby_motion(moby, &vars->knock) & KNOCK_HIT_GROUND) {
                qzero(&vars->knock);
                moby->state = SQUAWKER_CHASES;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
                return;
            } else if (moby->pos.z < 5.0f) {
                SetDeathBits(moby, 0, -1);
                DeleteMoby(moby);
                return;
            }
            break;
        /* The Suck Cannon has it. When that is over it hovers. */
        case SQUAWKER_IS_CARRIED:
            release_robosquawker_beam(vars);
            if (CarriedMobyUpdate(moby, &vars->knock) != 0) {
                moby->state = SQUAWKER_HOVERS;
                PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, 0);
                vars->suck.state = SUCK_FREE;
            }
            break;
        /* Thrown by the hit that killed it. It blows up when that is over. */
        case SQUAWKER_DIES: {
            int ticks;

            moby->flags &= ~MOBY_IS_TARGET;
            if (step_moby_motion(moby, &vars->knock) & (KNOCK_LOST | KNOCK_ANIM_ENDED)) {
                clear_vector(&way);
                ticks = (int)((float)scale_ticks(1) * 60.0f);
                /* no more than three explosions in a second */
                if (reserve_expired_frame_slot(robosquawker_explosion_slots, 3, ticks) >= 0) {
                    spawn_small_explosion(moby, &moby->pos, 4, 0.5f, 13.0f);
                }
                DeleteMoby(moby);
                return;
            } else if (moby->pos.z < 0.0f) {
                DeleteMoby(moby);
                return;
            }
            break;
        }
        /* Tries to go home. Pecks a target that is near, goes on when the way is free, and now and then takes off. */
        case SQUAWKER_IS_STUCK: {
            float steepness;
            int walked;
            float yaw_to_place;

            steepness = absolute_float(moby->pos.z - target.pos.f[2]);
            steepness = steepness / vec_distance_xy(&moby->pos, &target);
            if (vars->area_path != -1) {
                select_list_point_toward_target(moby, gemlik_paths[vars->area_path], &vars->home, &place);
            } else {
                qcopy(&place, &vars->home);
            }
            yaw_to_place = fast_atan2(place.f[0] - moby->pos.x, place.f[1] - moby->pos.y);
            MobySpringTurn(moby, yaw_to_place, &vars->turn_velocity, 0.05f, 0.3f, 0.2f);
            way.f[0] = FastCos(moby->rot.z) * 2.0f;
            way.f[1] = FastSin(moby->rot.z) * 2.0f;
            way.f[2] = 0.0f;
            walked = MobySteerToward(moby, &vars->walk, &way, &place, 1.0f);
            FastVecSub(&from_home, &target, &vars->home);
            if (vec_distance_xy(&moby->pos, &target) < 1.5f && steepness <= 1.0f) {
                moby->state = SQUAWKER_PECKS;
                PLAY_ANIM(SQUAWKER_ANIM_PECK, 0, scale_ticks(3));
            } else if (steepness <= 1.0f && !(walked & WALK_BLOCKED)) {
                moby->state = SQUAWKER_GOES_HOME;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            } else {
                if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                    int anim;

                    anim = SQUAWKER_ANIM_LOOK;
                    random_integer_below(4);
                    if (random_integer_below(4) != 0) {
                        anim = SQUAWKER_ANIM_STAND;
                    }
                    MobyBlendAnimation(moby, anim, 0, scale_ticks(3));
                }
                if (random_integer_below(99) == 0) {
                    qzero(&vars->info.velocity);
                    moby->state = SQUAWKER_TAKES_OFF;
                    PLAY_ANIM(SQUAWKER_ANIM_FLY, 0, scale_ticks(3));
                }
            }
            moby->command = SQUAWKER_NO_COMMAND;
            break;
        }
        /* Runs straight on, until it is too far from its leader. Then it goes home. */
        case SQUAWKER_FOLLOWS: {
            Moby *other;
            float ground;

            if (moby->seq != SQUAWKER_ANIM_RUN && moby->next_seq != SQUAWKER_ANIM_RUN) {
                MobyBlendAnimation(moby, SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            }
            way.f[0] = FastCos(moby->rot.z) * (vars->speed * g_frame_time);
            way.f[1] = FastSin(moby->rot.z) * (vars->speed * g_frame_time);
            way.f[2] = 0.0f;
            FastVecAdd(&place, &moby->pos, &way);
            for (other = gemlik_updated_mobys; other != 0; other = other->next) {
                if (other == moby) {
                    continue;
                }
                if (*(s8 *)&other->state < 0) {
                    continue;
                }
                if (other->oclass != MOBY_CLASS_RATCHET && other->oclass != MOBY_CLASS_ROBOSQUAWKER) {
                    continue;
                }
                if (vec_distance_xy(&place, &other->pos) < 2.0f) {
                    /* it keeps 2 m away from the hero and the others */
                    float z;
                    float side;
                    float turn;

                    z = moby->pos.z;
                    side = fast_atan2(other->pos.x - moby->pos.x, other->pos.y - moby->pos.y);
                    side = FastSubRots(moby->rot.z, side);
                    turn = g_frame_time * DEG(90);
                    if (!(side > 0.0f)) {
                        turn = -turn;
                    }
                    moby->rot.z = FastAddRots(moby->rot.z, turn);
                    FastVecSub(&place, &moby->pos, &other->pos);
                    vec_scale_to_length(&place, &place, 2.0f);
                    FastVecAdd(&place, &place, &other->pos);
                    place.f[2] = z;
                }
            }
            qcopy(&moby->pos, &place);
            ground = probe_ground_height(&moby->pos, COLL_SKIPS_GROUND | COLL_GROUND(GROUND_BURNING), 0.5f);
            vars->walk.fall_speed -= (&g_frame_time)[1] * 9.8f;
            moby->pos.z += vars->walk.fall_speed;
            if (moby->pos.z < ground) {
                vars->walk.fall_speed = 0.0f;
                moby->pos.z = ground;
            }
            if (vars->leader == 0 || vec_distance_xy(&moby->pos, &vars->leader->pos) > IntToFloat(vars->follow_range)) {
                moby->state = SQUAWKER_GOES_HOME;
                PLAY_ANIM(SQUAWKER_ANIM_RUN, 0, scale_ticks(3));
            }
            moby->command = SQUAWKER_NO_COMMAND;
            break;
        }
    }
    StepColorFade(moby, &vars->fade);
    if (moby->pos.x < 2.0f || moby->pos.x > 1021.0f || moby->pos.y < 2.0f || moby->pos.y > 1021.0f ||
        moby->pos.z < 2.0f || moby->pos.z > 1021.0f) {
        DeleteMoby(moby);
        return;
    }
}
