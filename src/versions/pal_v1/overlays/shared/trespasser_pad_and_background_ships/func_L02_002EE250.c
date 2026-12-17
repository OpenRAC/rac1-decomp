/* The PAL v1.00 version. The shared one, in src/overlays/shared/trespasser_pad_and_background_ships.c,
   says what it does. */
void background_ship_2_update(Moby *moby) {
    struct BackgroundShip2Vars *vars;
    LevelPath *path;
    HitMessage *hit;
    int is_hit = 0;
    float velocity[4];
    float first_leg;
    float step;
    float glow;
    int r1;
    int r2;
    int r3;
    vars = (struct BackgroundShip2Vars *)moby->pvars;
    path = PATH(vars->path);
    hit = MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case BACKGROUND_SHIP_STARTS: {
            int none;
            moby->update_dist = 255;
            moby->draw_dist = 255;
            if (g_current_level_index_r == LEVEL_ORXON) {
                moby->scale = moby->scale * 0.5f;
            }
            none = -1;
            if (vars->path == none) {
                STUB_printf(background_ship_2_no_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (PATH(vars->path)->count == 0) {
                STUB_printf(background_ship_2_empty_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            first_leg = fast_vec_dist(&PATH(vars->path)->points[0], &PATH(vars->path)->points[1]);
            vars->info.missile_speed = 40;
            vars->first_leg = first_leg;
            vars->info.no_aim_ahead = 1;
            qcopy(&moby->pos, &PATH(vars->path)->points[0]);
            vars->blink_angle = random_angle_radians();
            vars->voice = none;
            moby->state = BACKGROUND_SHIP_FLIES;
            moby->flags |= MOBY_GLOWS;
            vars->path_pos = vars->start_part * (float)path->count;
            break;
        }
        case BACKGROUND_SHIP_FLIES:
            if (*(unsigned char *)hero_vehicle_mode == HERO_VEHICLE_MODE_CLANK &&
                g_current_level_index_r == LEVEL_ORXON) {
                DeleteMoby(moby);
                return;
            }
            qcopy(velocity, &moby->pos);
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(1, 4, (int)moby);
            }
            step = background_ship_2_speed * g_frame_time;
            if (g_current_level_index_r == LEVEL_ORXON) {
                step = step * 0.25f;
            }
            vars->path_pos = vars->path_pos + step / vars->first_leg;
            if ((float)path->count < vars->path_pos) {
                vars->path_pos = vars->path_pos - (float)path->count;
            }
            if ((unsigned int)(g_current_level_index_r - LEVEL_GASPAR) < 2) {
                sample_camera_path((int *)path, 1, &moby->pos, &moby->rot.x, 0, vars->path_pos);
            } else {
                sample_camera_path((int *)path, 0, &moby->pos, &moby->rot.x, 0, vars->path_pos);
            }
            if (moby->pos.x < 8.0f) {
                moby->collision = 0;
            } else if (moby->pos.y < 8.0f) {
                moby->collision = 0;
            } else {
                moby->collision = moby->pclass->collision;
            }
            if (moby->visible != 0) {
                if (g_current_level_index_r != LEVEL_ORXON) {
                    spawn_background_ship_2_joint_sparks(moby, velocity);
                } else {
                    spawn_background_ship_2_level_10_joint_sparks(moby, velocity);
                }
            }
            if (hit != 0 && 0.0f < hit->damage) {
                is_hit = 1;
            }
            if (is_hit) {
                moby->state = BACKGROUND_SHIP_EXPLODES;
            }
            break;
        case BACKGROUND_SHIP_EXPLODES:
            if (g_current_level_index_r == LEVEL_ARIDIA) {
                aridia_skill_ship_kills = aridia_skill_ship_kills + 1;
                if (aridia_skill_ship_kills >= 3) {
                    unsigned char *skill_points = gSkillPoints;
                    if (skill_points[SKILL_POINT_ARIDIA_SHIPS] == 0) {
                        skill_points[SKILL_POINT_ARIDIA_SHIPS] = 1;
                        allocate_voice_for_bank_entry(1, 0, 0);
                        queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                    }
                }
            }
            if (g_current_level_index_r == LEVEL_GASPAR) {
                if (*(int *)hero_current_state == HERO_STATE_RIDE) {
                    gaspar_skill_ship_kills = gaspar_skill_ship_kills + 1;
                    if (gaspar_skill_ship_kills >= 5) {
                        unsigned char *skill_points = gSkillPoints;
                        if (skill_points[SKILL_POINT_GASPAR_SHIPS] == 0) {
                            skill_points[SKILL_POINT_GASPAR_SHIPS] = 1;
                            allocate_voice_for_bank_entry(1, 0, 0);
                            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                        }
                    }
                }
            }
            Moby_PlaySound(0, 0, (int)moby);
            FastVecScale(velocity, &moby->rot_row0, background_ship_2_debris_speed * frame_scale);
            velocity[2] = velocity[2] + background_ship_2_debris_lift * frame_scale;
            r1 = scale_ticks(90);
            SpawnBreakFragment(moby, 1526, &moby->pos.x, &moby->rot, r1, 0, g_frame_time_sq * 12.0f, velocity,
                               aridia_zero_vec, aridia_zero_vec);
            r2 = scale_ticks(90);
            SpawnBreakFragment(moby, 1528, &moby->pos.x, &moby->rot, r2, 0, g_frame_time_sq * 12.0f, velocity,
                               aridia_zero_vec, aridia_zero_vec);
            r3 = scale_ticks(90);
            SpawnBreakFragment(moby, 1529, &moby->pos.x, &moby->rot, r3, 0, g_frame_time_sq * 12.0f, velocity,
                               aridia_zero_vec, aridia_zero_vec);
            DeleteMoby(moby);
            return;
        default:
            break;
    }
    if (moby->visible != 0) {
        glow = FastSin(vars->blink_angle) * 4.0f - 3.0f;
        if (1.0f < glow) {
            glow = 1.0f;
        } else if (glow < 0.0f) {
            glow = 0.0f;
        }
        {
            int color;
            float turn;
            color = FastTweenColor(background_ship_2_light_color_off, background_ship_2_light_color_on, glow);
            turn = background_ship_2_light_spin_rate * DEG_TO_RAD * g_frame_time;
            moby->glow_color = color;
            vars->blink_angle = FastAddRots(vars->blink_angle, turn);
        }
        prepare_background_ship_2_joint_draw_data(moby);
    }
}
