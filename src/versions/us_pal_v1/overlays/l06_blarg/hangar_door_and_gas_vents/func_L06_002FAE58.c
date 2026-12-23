/* The US and PAL v1.00 version. The shared one, in src/overlays/l06_blarg/hangar_door_and_gas_vents.c,
   says what it does. */
void alien_queen_update(Moby *moby) {
    struct AlienQueenVars *vars = (struct AlienQueenVars *)moby->pvars;
    Moby *target;
    float step[4]; /* also the place of the explosion */

    update_alien_queen_hit_response_and_recovery(moby);
    target = vars->lock.moby;
    apply_big_head_cheat(moby, alien_queen_head_joint, &vars->manip, 1.9f);
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, blarg_camera_pos) < 45.0f) {
        set_ground_height_band(moby);
        moby->shadow_range = 36;
    }
    /* The bar of her health. */
    if (moby->state >= QUEEN_CALLS_FROGS && moby->state <= QUEEN_GOES_HOME) {
        vars->hud_element =
            show_hud_element(QUEEN_HUD_ELEMENT, HUD_NO_ICON, (int)init_hud_counter, (int)Hud_UpdateCounter,
                             (int)draw_segmented_hud_meter_base + 32, (int)&vars->hud_value, QUEEN_HUD_MAX);
    }
    switch (moby->state) {
        /* Once: her values. She hangs above the arena, unseen, and her snappers sleep. */
        case QUEEN_SETUP: {
            LevelPath *path;
            vars->info.health = QUEEN_HEALTH;
            vars->info.max_health = (int)QUEEN_HEALTH;
            vars->info.wrench_sound = 1;
            vars->info.weight = 3;
            vars->info.morph = MORPH_ALLOWED;
            vars->info.look_range = truncate_float_to_s32(14.0f);
            vars->info.look_height = truncate_float_to_s32(2.3f * 8.0f);
            vars->timer = scale_ticks(QUEEN_CHASE_TICKS);
            vars->used_item = 0;
            qcopy(&vars->home, &moby->pos);
            vars->hud_element = -1;
            vars->path_count = blarg_paths[vars->path]->count;
            path = blarg_paths[vars->path];
            lerp_vector(&vars->middle, &path->points[0], &path->points[path->count / 2], 0.5f);
            vars->radius = vec_distance_xy(&vars->home, &vars->middle);
            vars->glow_phase = random_angle_radians();
            vars->fade_timer = scale_ticks(30);
            moby->collision = 0;
            moby->flags = (moby->flags | (MOBY_TAKES_HITS | MOBY_HIDDEN)) & (0xFFFF & ~MOBY_IS_TARGET);
            moby->pos.z = moby->pos.z + QUEEN_FALL_HEIGHT;
            moby_group_sleep(vars->snapper_group);
            /* Why she is there again for a hero with the Grindboots is not known. */
            if (QUEEN_IS_DEAD != 0 && !GOT_GRINDBOOTS) {
                DeleteMoby(moby);
                return;
            }
            moby->state = QUEEN_WAITS;
            break;
        }
        /* Until Ratchet comes. The picture gets dark, the doors close, and the scene at the start begins. */
        case QUEEN_WAITS:
            if (vars->lock.result == LOCK_NONE)
                return;
            if (target->oclass != MOBY_CLASS_RATCHET)
                return;
            if (vars->fades_out == 0) {
                vars->fades_out = 1;
                vars->fade_timer = scale_ticks(10);
                break;
            }
            if (vars->fade_timer != 0)
                return;
            iris_door_close(&blarg_mobys[vars->entry_door]);
            iris_door_close(&blarg_mobys[vars->exit_door]);
            bridge_panels_pull_away(vars->panel_group);
            vars->fades_out = 0;
            moby->state = QUEEN_FALLS_IN;
            moby->collision = moby->pclass->collision;
            moby->flags = (moby->flags | MOBY_IS_TARGET) & (0xFFFF & ~MOBY_HIDDEN);
            BLEND_TO_ANIM(moby, QUEEN_ANIM_FALL, 0, scale_ticks(1))
            start_alien_queen_intro(moby);
            return;
        /* Falls, lands and roars. When the camera of the scene is done she stands. */
        case QUEEN_FALLS_IN: {
            float gravity = g_frame_time_sq * 30.0f;
            moby->pos.z = moby->pos.z + vars->info.velocity.z;
            vars->info.velocity.z = vars->info.velocity.z - gravity;
            if (moby->next_seq == QUEEN_ANIM_FALL) {
                if (absolute_float((moby->pos.z - vars->home.z) / vars->info.velocity.z) <= 6.0f &&
                    moby->next_seq != QUEEN_ANIM_LAND) {
                    MobyBlendAnimation(moby, QUEEN_ANIM_LAND, 0, scale_ticks(5));
                }
            } else {
                if (moby->pos.z < vars->home.z) {
                    moby->pos.z = vars->home.z;
                }
                if (moby->anim_time == 0.0f && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                    if (moby->next_seq == QUEEN_ANIM_LAND) {
                        MobyBlendAnimation(moby, QUEEN_ANIM_ROAR, 0, scale_ticks(30));
                    } else {
                        BLEND_TO_ANIM(moby, QUEEN_ANIM_STAND, 0, scale_ticks(30))
                    }
                }
            }
            if (update_alien_queen_intro_camera(moby) != 0) {
                moby->state = QUEEN_STANDS;
                finish_alien_queen_intro(moby);
            }
            break;
        }
        /* Roars, and the frogs drop. When the camera is done she circles. */
        case QUEEN_CALLS_FROGS:
            if (moby->next_seq == QUEEN_ANIM_ROAR && moby->anim_time == 0.0f && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20));
                alien_queen_drop_frogs(moby);
            }
            if (update_alien_queen_first_recovery_camera(moby) != 0) {
                moby->state = QUEEN_FROG_STAGE;
                finish_alien_queen_first_recovery(moby);
                return;
            }
            break;
        /* The same with the snappers. */
        case QUEEN_CALLS_SNAPPERS:
            if (moby->next_seq == QUEEN_ANIM_ROAR && moby->anim_time == 0.0f && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20));
                moby_group_wake(vars->snapper_group);
            }
            if (update_alien_queen_second_recovery_camera(moby) != 0) {
                moby->state = QUEEN_SNAPPER_STAGE;
                finish_alien_queen_second_recovery(moby);
            }
            break;
        case QUEEN_FROG_STAGE:
            alien_queen_drop_frogs(moby); /* fall through */
        /* Circles until all of them are dead, then chases. */
        case QUEEN_SNAPPER_STAGE:
            update_alien_queen_orbit_movement(moby);
            if ((moby->state == QUEEN_FROG_STAGE && frog_group_is_gone(vars->frog_group) != 0) ||
                (moby->state == QUEEN_SNAPPER_STAGE && count_active_moby_group_members(vars->snapper_group, -1) == 0)) {
                moby->state = QUEEN_CHASES;
                vars->timer = scale_ticks(QUEEN_CHASE_TICKS);
                BLEND_TO_ANIM(moby, QUEEN_ANIM_WALK, 0, scale_ticks(20))
            }
            return;
        /* Until she has a target. */
        case QUEEN_STANDS:
            if (vars->lock.result == LOCK_NONE)
                break;
            moby->state = QUEEN_CHASES;
            if (moby->next_seq == QUEEN_ANIM_WALK)
                break;
            MobyBlendAnimation(moby, QUEEN_ANIM_WALK, 0, scale_ticks(20));
            return;
        /* Walks to the target, or back when it is too near. Winds up when it is in reach and before her. After a
           time she circles. */
        case QUEEN_CHASES: {
            float distance = vec_distance_xy(&moby->pos, &target->pos);
            float turn =
                FastDiffRots(moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y));
            SteerAngleWithVelocity(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                   &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                   g_frame_time * DEG(180));
            if (turn < DEG(45) && alien_queen_attack_range < distance) {
                ApproachValue(&vars->speed, alien_queen_walk_speed * g_frame_time,
                              alien_queen_movement_acceleration_gp * g_frame_time_sq);
            } else if (distance < alien_queen_back_off_range) {
                ApproachValue(&vars->speed, -(alien_queen_walk_speed * g_frame_time),
                              alien_queen_movement_acceleration_gp * g_frame_time_sq);
            } else {
                ApproachValue(&vars->speed, 0.0f, g_frame_time_sq * 8.0f);
            }
            FastVecSub(step, &target->pos, &moby->pos);
            step[2] = 0.0f;
            vec_scale_to_length(step, step, vars->speed);
            FastVecAdd(&moby->pos, &moby->pos, step);
            push_point_out_of_path(vars->path, 1.0f, &moby->pos, &moby->pos);
            if (vars->lock.result == LOCK_NONE) {
                moby->state = QUEEN_GOES_HOME;
                break;
            }
            if (fast_dec_timer(&vars->timer) != 0) {
                vars->timer = scale_ticks(360);
                moby->state = QUEEN_CIRCLES;
                break;
            }
            if (distance < alien_queen_attack_range && turn < alien_queen_attack_arc * DEG_TO_RAD) {
                moby->state = QUEEN_WINDS_UP;
                moby->command = QUEEN_STANDS; /* the state after the bite */
                if (moby->next_seq != QUEEN_ANIM_WIND_UP) {
                    MobyBlendAnimation(moby, QUEEN_ANIM_WIND_UP, 0, scale_ticks(20));
                    return;
                }
            }
            break;
        }
        /* Keeps away for 6 seconds, then roars. */
        case QUEEN_CIRCLES:
            update_alien_queen_orbit_movement(moby);
            if (fast_dec_timer(&vars->timer) != 0) {
                vars->timer = scale_ticks(QUEEN_CHASE_TICKS);
                moby->state = QUEEN_ROARS;
                moby->command = QUEEN_STANDS; /* the state after the roar */
                BLEND_TO_ANIM(moby, QUEEN_ANIM_ROAR, 0, scale_ticks(20))
            }
            return;
        /* One round of the animation, then she bites. */
        case QUEEN_WINDS_UP:
            fast_dec_timer(&vars->timer);
            SteerAngleWithVelocity(&moby->rot.z, moby->rot.z, &vars->turn_velocity, g_frame_time_sq * DEG(360),
                                   g_frame_time_sq * DEG(360), g_frame_time * DEG(180));
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = QUEEN_BITES;
                if (moby->next_seq != QUEEN_ANIM_BITE) {
                    MobyBlendAnimation(moby, QUEEN_ANIM_BITE, 0, scale_ticks(20));
                    return;
                }
            }
            break;
        /* Seven of her joints hurt from frame 1 to 8. */
        case QUEEN_BITES: {
            HitInfo hit; /* kind, strength and source_class are never set: they are what was on the stack */
            float joint[4];
            fast_dec_timer(&vars->timer);
            if (1.0f < get_moby_anim_frame(moby) && get_moby_anim_frame(moby) < 8.0f) {
                step[0] = FastCos(moby->rot.z) * 0.45f; /* not used here */
                step[1] = FastSin(moby->rot.z) * 0.45f;
                step[2] = 0.0f;
                hit.source = moby;
                hit.flags = HIT_HURTS_HERO;
                hit.damage = 1.0f;
                hit.has_push = 1;
                hit.push.f[0] = FastCos(moby->rot.z);
                hit.push.f[1] = FastSin(moby->rot.z);
                hit.push.f[2] = 0.0f;
                moby_point_position(moby, 0, joint);
                coll_sphere_mobys(joint, 0.5f, 0, moby, &hit);
                moby_point_position(moby, 1, joint);
                coll_sphere_mobys(joint, 0.5f, 0, moby, &hit);
                moby_point_position(moby, 2, joint);
                coll_sphere_mobys(joint, 0.5f, 0, moby, &hit);
                moby_point_position(moby, 3, joint);
                coll_sphere_mobys(joint, 0.5f, 0, moby, &hit);
                moby_point_position(moby, 4, joint);
                coll_sphere_mobys(joint, 0.5f, 0, moby, &hit);
                moby_point_position(moby, 5, joint);
                coll_sphere_mobys(joint, 1.1f, 0, moby, &hit);
                moby_point_position(moby, 6, joint);
                coll_sphere_mobys(joint, 1.1f, 0, moby, &hit);
                return;
            }
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = moby->command;
                BLEND_TO_ANIM(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20))
            }
            return;
        }
        /* Then she goes on with the state in Moby.command. */
        case QUEEN_ROARS:
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                moby->state = moby->command;
                BLEND_TO_ANIM(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20))
            }
            return;
        /* Walks home and stands there, or stands as soon as there is a target. */
        case QUEEN_GOES_HOME: {
            Vec4f *pos = &moby->pos;
            Vec4f *home = &vars->home;
            float distance = vec_distance_xy(pos, home);
            float turn = FastDiffRots(moby->rot.z, fast_atan2(vars->home.x - moby->pos.x, vars->home.y - moby->pos.y));
            SteerAngleWithVelocity(&moby->rot.z, fast_atan2(vars->home.x - moby->pos.x, vars->home.y - moby->pos.y),
                                   &vars->turn_velocity, g_frame_time_sq * DEG(360), g_frame_time_sq * DEG(360),
                                   g_frame_time * DEG(180));
            if (turn < DEG(45)) {
                FastVecSub(step, home, pos);
                step[2] = 0.0f;
                vec_scale_to_length(step, step, alien_queen_walk_speed * g_frame_time);
                FastVecAdd(pos, pos, step);
                push_point_out_of_path(vars->path, 1.0f, pos, pos);
            }
            if (vars->lock.result != LOCK_NONE) {
                moby->state = QUEEN_STANDS;
                break;
            }
            if (distance < 1.0f) {
                moby->state = QUEEN_STANDS;
                if (moby->next_seq != QUEEN_ANIM_STAND) {
                    MobyBlendAnimation(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20));
                    return;
                }
            }
            break;
        }
        /* When the animation is over she explodes and the way out opens. A skill point when used_item was never set. */
        case QUEEN_DIES: {
            unsigned char *skill_points;
            QUEEN_IS_DEAD = 1;
            vars->hud_value = 0;
            moby->update_dist = 255;
            if (vars->info.morph == MORPH_DONE) {
                iris_door_open(&blarg_mobys[vars->exit_door]);
                bridge_panels_put_back(vars->panel_group);
                moby->flags |= MOBY_HIDDEN;
                moby->state = QUEEN_DEAD;
                moby->visible = 0;
                moby->collision = 0;
                if (moby->next_seq != QUEEN_ANIM_STAND) {
                    MobyBlendAnimation(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20));
                    return;
                }
                break;
            }
            if (!(moby->anim_flags & MOBY_ANIM_LOOPED))
                break;
            qcopy(step, &moby->pos);
            step[2] = step[2] + 1.0f;
            spawn_small_gold_explosion(moby, step, -1, 2.0f, 20.0f);
            spawn_moby_break_fragments(moby, QUEEN_PIECE_A, 1, QUEEN_PIECES_B, 3, 6, 2);
            iris_door_open(&blarg_mobys[vars->exit_door]);
            bridge_panels_put_back(vars->panel_group);
            moby->state = QUEEN_DEAD;
            BLEND_TO_ANIM(moby, QUEEN_ANIM_STAND, 0, scale_ticks(20))
            moby->collision = 0;
            moby->visible = 0;
            moby->flags |= MOBY_HIDDEN;
            if (vars->used_item != 0)
                return;
            skill_points = gSkillPoints;
            if (skill_points[QUEEN_SKILL_POINT] != 0)
                return;
            skill_points[QUEEN_SKILL_POINT] = 1;
            Moby_PlayCommonSound(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            return;
        }
        /* Gives the camera of the fight back. She is deleted in the next scene, and the way in opens. */
        case QUEEN_DEAD: {
            int i;
            Camera *camera = 0;
            for (i = 0; i < CAMERA_SLOTS; i++) {
                if (blarg_camera_present_flags[i] != 0) {
                    camera = &blarg_cameras[i];
                    if (camera->id == CAMERA_ID_BOSS) {
                        release_moby_camera_control(camera);
                        break;
                    }
                }
            }
            if (blarg_game_mode == GAME_MODE_CUTSCENE) {
                iris_door_open(&blarg_mobys[vars->entry_door]);
                DeleteMoby(moby);
            }
            break;
        }
    }
}
