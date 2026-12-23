/* The US and PAL v1.00 version. The shared one, in src/game/system/space.c, says what it does. */
void update_resident_gameplay_state(void) {
    Vec4 vec[4];
    s32 cut;
    s32 chunk_frames;
    s32 skip;
    s32 i;
    s32 m;
    Moby *moby;
    Moby *other;
    Moby *old_moby;
    s32 old_index;
    s32 frames_in_chunk;
    Moby *ship;
    s32 n;
    f32 accel;
    CutsceneCameraKey *key;
    f32 *key_rot;
    u8 *places;
    s32 frame;
    LevelPath *path;
    f32 angle;
    f32 maximum_turn;
    f32 turn_scale;
    f32 blend;

    level_render_state.timer++;
    switch (level_render_state.stage) {
        /* The two scenes. Each frame reads the next places of the camera and of the actors from the scene. */
        case SPACE_FLIGHT_BOARDS:
        case SPACE_FLIGHT_LANDS:
            noop_callback_i();
            update_visible_resident_objects();
            run_sound_updaters();
            noop_callback_g();
            UpdateParts();
            gFade -= 0.125f;
            render_sequence.camera_frame++;
            render_sequence.frame++;
            if (gFade < 0.0f) {
                gFade = 0.0f;
            }
            chunk_frames = pal_mode ? 80 : SCENE_CHUNK_FRAMES;
            skip = level_render_state.skip;
            if ((pad0_pressed[0] & (PAD_TRIANGLE | PAD_CROSS)) && scale_game_frame_count(30) < render_sequence.frame &&
                gFade == 0.0f) {
                if (level_render_state.stage == SPACE_FLIGHT_BOARDS &&
                    render_sequence.frame <
                        scale_game_frame_count(((s32 *)&resident_duration_base)[level_render_state.ship_model] - 30)) {
                    skip = 1;
                }
                if (level_render_state.stage == SPACE_FLIGHT_LANDS &&
                    render_sequence.frame < render_sequence.length - scale_game_frame_count(30)) {
                    skip = 1;
                }
            }
            /* Skipping a scene: getting in jumps to the end that is known for this ship, landing goes to the last
               frame. */
            if (skip) {
                if (cd_read_state.secondary.state != STREAM_STOPPING && cd_read_state.secondary.state != STREAM_ENDED) {
                    cd_read_state.secondary.state = STREAM_STOP;
                }
                if (level_render_state.stage == SPACE_FLIGHT_BOARDS) {
                    render_sequence.frame =
                        scale_game_frame_count(((s32 *)&resident_duration_base)[level_render_state.ship_model]);
                    render_sequence.chunk = render_sequence.frame / chunk_frames;
                    parse_space_scene_chunk(render_sequence.chunk);
                    render_sequence.camera_frame = render_sequence.frame % chunk_frames;
                    if (level_render_state.skip) {
                        level_render_state.skip = 0;
                    } else {
                        FadeToBlack(4);
                    }
                    gFade = 1.0f;
                } else {
                    render_sequence.frame = render_sequence.length;
                }
            }
            /* The end: the actors go. After getting in the menu of the levels opens, after landing the game goes on. */
            if (render_sequence.frame >= render_sequence.length) {
                if (cd_read_state.secondary.state != STREAM_STOPPING && cd_read_state.secondary.state != STREAM_ENDED) {
                    cd_read_state.secondary.state = STREAM_STOP;
                }
                select_level_vu_chain();
                view_tan_half_fov = SPACE_TAN_HALF_FOV;
                UpdateViewContext();
                /* BUG: gives the O2 Mask free once for each actor. */
                for (old_index = 0; old_index < render_sequence.moby_count; old_index++) {
                    old_moby = render_sequence.mobys[old_index];
                    if (old_moby != 0) {
                        old_moby->pclass->seq_count--;
                        old_moby->pclass->seqs[old_moby->pclass->seq_count] = 0;
                        DeleteMoby(old_moby);
                    }
                    if (level_render_state.mask != 0) {
                        DeleteMoby(level_render_state.mask);
                    }
                }
                level_render_state.ship->flags &= ~MOBY_HIDDEN;
                for (other = (Moby *)moby_instance_end; other->state != MOBY_LIST_END; other++) {
                    if (!(other->state & MOBY_GONE) &&
                        (other->oclass == MOBY_CLASS_MINE_74 || other->oclass == MOBY_CLASS_DECOY)) {
                        other->flags &= ~MOBY_HIDDEN_BY_SCENE;
                    }
                }
                if (level_render_state.stage == SPACE_FLIGHT_BOARDS) {
                    open_pause_menu(MENU_OPEN);
                    menu_system = 14;
                    frame_drawing_stops = 1;
                    return;
                }
                g_game_mode = 0;
                music_Unpause();
                frame_drawing_stops = 1;
                hero_hidden[0] = 0;
                noop_callback_j();
                if (level_render_state.keeps_hero_place != 0) {
                    noop_callback_d();
                    return;
                }
                noop_callback_k(&level_render_state.hero_pos, &level_render_state.hero_rot, 0, 1);
                return;
            }
            frames_in_chunk = pal_mode ? 80 : SCENE_CHUNK_FRAMES;
            if (render_sequence.camera_frame >= frames_in_chunk) {
                parse_space_scene_chunk(++render_sequence.chunk);
            }
            /* The camera: its place and rotation in the scene are those from the ship. */
            key = &render_sequence.camera_path[render_sequence.camera_frame];
            key_rot = key->rot;
            cut = key->cut;
            view_tan_half_fov = key_rot[3];
            UpdateViewContext();
            qcopy(&gCamera.pos, key->pos);
            transform_vector_by_basis(&gCamera.pos, &gCamera.pos, &level_render_state.ship->rot_row0);
            FastVecAdd(&gCamera.pos, &gCamera.pos, &level_render_state.ship->pos);
            angle = FastAddRots(key_rot[2], level_render_state.ship->rot.z);
            sceVu0UnitMatrix(vec);
            sceVu0RotMatrixX(vec, vec, key->rot[0]);
            sceVu0RotMatrixY(vec, vec, key_rot[1]);
            sceVu0RotMatrixZ(vec, vec, angle);
            gCamera.matrix[0].f[0] = -vec[2].f[0];
            gCamera.matrix[1].f[0] = -vec[0].f[0];
            gCamera.matrix[2].f[0] = vec[1].f[0];
            gCamera.matrix[0].f[1] = -vec[2].f[1];
            gCamera.matrix[1].f[1] = -vec[0].f[1];
            gCamera.matrix[2].f[1] = vec[1].f[1];
            gCamera.matrix[0].f[2] = -vec[2].f[2];
            gCamera.matrix[1].f[2] = -vec[0].f[2];
            gCamera.matrix[2].f[2] = vec[1].f[2];
            if (gCheats[CHEAT_MIRRORED_LEVELS] != 0) {
                FastVecCross(&gCamera.matrix[1], &gCamera.matrix[2], &gCamera.matrix[0]);
            }
            /* The actors: each is between two places of the scene. Then their shadows, the O2 Mask and the lights of
               the ship. */
            for (i = 0; i < render_sequence.moby_count; i++) {
                moby = render_sequence.mobys[i];
                frame = render_sequence.camera_frame >> 1;
                moby->frame = frame;
                moby->next_frame = frame + 1;
                update_moby_animation_state(moby);
                moby->anim_time = IntToFloat(render_sequence.camera_frame & 1) * 0.5f;
                if (cut != 0 && (render_sequence.camera_frame & 1)) {
                    moby->anim_time = 1.0f;
                }
                places = moby->pvars;
                FastVecScale(&vec[0], places + moby->frame * 16, 1.0f - moby->anim_time);
                FastVecScale(&vec[1], places + moby->next_frame * 16, moby->anim_time);
                FastVecAdd(&moby->pos, &vec[0], &vec[1]);
                transform_vector_by_basis(&moby->pos, &moby->pos, &level_render_state.ship->rot_row0);
                FastVecAdd(&moby->pos, &moby->pos, &level_render_state.ship->pos);
                moby->rot.z = level_render_state.ship->rot.z;
                moby->bounds_frame = 255;
                refresh_moby_spatial_bounds(moby);
                if (moby->oclass == MOBY_CLASS_RATCHET) {
                    if (level_render_state.stage == SPACE_FLIGHT_BOARDS) {
                        if (g_current_level_index_m == LEVEL_ORXON && item_available[ITEM_O2_MASK] == 0) {
                            moby->shadow_range = 0;
                        } else if (render_sequence.frame <= scale_game_frame_count(62)) {
                            moby->shadow_range = 24;
                        } else {
                            moby->shadow_range = 0;
                        }
                    } else if (scale_game_frame_count(360) < render_sequence.frame) {
                        if (g_current_level_index_m == LEVEL_ORXON && item_available[ITEM_O2_MASK] == 0) {
                            moby->shadow_range = 0;
                        } else {
                            moby->shadow_range = 24;
                        }
                    } else {
                        moby->shadow_range = 0;
                    }
                } else if (moby->oclass == MOBY_CLASS_CLANK_10) {
                    if (level_render_state.stage == SPACE_FLIGHT_BOARDS) {
                        if (render_sequence.frame <= scale_game_frame_count(350)) {
                            moby->shadow_range = 24;
                        } else {
                            moby->shadow_range = 0;
                        }
                    } else if (render_sequence.frame <= scale_game_frame_count(524)) {
                        moby->shadow_range = 0;
                    } else {
                        moby->shadow_range = 24;
                    }
                }
                if (moby->shadow_range != 0) {
                    update_moby_shadow_range(moby);
                }
                if (moby->oclass == MOBY_CLASS_CLANK_10) {
                    noop_callback_f(moby);
                }
                if (moby->oclass == MOBY_CLASS_RATCHET) {
                    noop_callback_e(moby);
                    if ((g_current_level_index_m == LEVEL_ORXON && item_available[ITEM_O2_MASK] != 0) ||
                        g_current_level_index_m == LEVEL_GEMLIK) {
                        if (level_render_state.mask == 0) {
                            level_render_state.mask = CreateMoby(MOBY_CLASS_O2_MASK);
                            level_render_state.mask->draw_dist = 64;
                            level_render_state.mask->flags |= 0x800 | MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
                            level_render_state.mask->light = moby->light;
                            if (level_render_state.mask->pclass->metal_part_count != 0) {
                                level_render_state.mask->metal_dist = 24;
                            }
                        }
                        noop_callback_m(moby, level_render_state.mask);
                    }
                }
                if ((u16)moby->oclass - 531U < 3 /* the three ships */) {
                    add_draw_callback_after_particles(render_environment_mapped_object_s, moby);
                    AddDrawCallback_void(draw_light_flare_s, moby);
                    if (level_render_state.stage == SPACE_FLIGHT_BOARDS) {
                        if (render_sequence.frame < scale_game_frame_count(360)) {
                            s32 light = BLINK(render_sequence.frame);
                            if (moby->oclass == MOBY_CLASS_HERO_SHIP_PURPLE) {
                                moby->glow_color = (light >> 1) | (light << 8) | (light << 16);
                            } else {
                                moby->glow_color = GREY(light);
                            }
                        } else if (render_sequence.frame < scale_game_frame_count(504)) {
                            s32 light = (s32)(((f32)render_sequence.frame - multiply_global_scale(360.0f)) *
                                              (frame_scale * 1.25f));
                            if (light >= 256) {
                                light = 255;
                            }
                            if (moby->oclass == MOBY_CLASS_HERO_SHIP_PURPLE) {
                                moby->glow_color = (light << 8) | (light << 16);
                            } else {
                                moby->glow_color = GREY(light);
                            }
                            if (scale_game_frame_count(420) < render_sequence.frame) {
                                level_render_state.ship->command =
                                    (s32)(((f32)render_sequence.frame - multiply_global_scale(420.0f)) *
                                          (frame_scale * 1.2f));
                                level_render_state.ship->save_id = 0;
                                AddDrawCallback_void(DRAW_FLAMES, level_render_state.ship);
                            }
                            if (scale_game_frame_count(464) < render_sequence.frame) {
                                white_fade_level_s += 0.025f;
                                if (white_fade_level_s > 1.0f) {
                                    white_fade_level_s = 1.0f;
                                }
                            }
                        } else {
                            moby->glow_color = 0xA0A0A0;
                            white_fade_level_s -= 0.025f;
                            if (white_fade_level_s < 0.0f) {
                                white_fade_level_s = 0.0f;
                            }
                        }
                    } else if (render_sequence.frame < scale_game_frame_count(240)) {
                        s32 light;
                        if (render_sequence.frame < scale_game_frame_count(200)) {
                            spawn_engine_dust(moby, g_frame_time_s * -4.0f);
                            spawn_engine_dust(moby, g_frame_time_s * -3.0f);
                        }
                        light = BLINK(render_sequence.frame);
                        if (moby->oclass == MOBY_CLASS_HERO_SHIP_PURPLE) {
                            moby->glow_color = (light >> 1) | (light << 8) | (light << 16);
                        } else {
                            moby->glow_color = GREY(light);
                        }
                        moby->command = FLAMES_BRIGHTNESS;
                        moby->save_id = FLAMES_FLICKER;
                        AddDrawCallback_void(DRAW_FLAMES, moby);
                    } else if (render_sequence.frame <= scale_game_frame_count(360)) {
                        s32 light;
                        if (render_sequence.frame < scale_game_frame_count(300)) {
                            level_render_state.ship->command =
                                (s32)((multiply_global_scale(300.0f) - (f32)render_sequence.frame) *
                                      (frame_scale * 1.5f));
                            level_render_state.ship->save_id = 0;
                            AddDrawCallback_void(DRAW_FLAMES, level_render_state.ship);
                        }
                        light =
                            (s32)((multiply_global_scale(360.0f) - (f32)render_sequence.frame) * (frame_scale * 1.25f));
                        if (moby->oclass == MOBY_CLASS_HERO_SHIP_PURPLE) {
                            moby->glow_color = (light << 8) | (light << 16);
                        } else {
                            moby->glow_color = GREY(light);
                        }
                    } else {
                        s32 light = BLINK(render_sequence.frame);
                        if (moby->oclass == MOBY_CLASS_HERO_SHIP_PURPLE) {
                            moby->glow_color = (light >> 1) | (light << 8) | (light << 16);
                        } else {
                            moby->glow_color = GREY(light);
                        }
                    }
                }
            }
            sound_update();
            UpdateAllPointLights();
            update_shadow_direction();
            noop_callback_h();
            break;

        /* Leaves the level. The first frame makes copies of Ratchet and Clank and gets the path ready. Then the ship
           goes to the start of the path in 120 frames and flies along it, faster and faster, until the picture is
           black at the end. */
        case SPACE_FLIGHT_LEAVES:
            noop_callback_i();
            update_visible_resident_objects();
            run_sound_updaters();
            noop_callback_g();
            UpdateParts();
            if (level_render_state.timer == 0) {
                music_Pause(0);
                update_audio_stream_until_idle(0);
                cd_read_state.queued_secondary_track = level_render_state.ship_model + 40015;
                FadeToBlack(scale_game_frame_count(12));
                while ((s16)cd_read_state.secondary.state != STREAM_READY) {
                    sound_update();
                    sce_gs_sync_v(0);
                }
                continue_audio_stream_if_ready();
                level_render_state.ship->seq = 1;
                level_render_state.ship->next_seq = 2;
                level_render_state.ship->anim_time = 0.0f;
                update_moby_animation_state(level_render_state.ship);
                level_render_state.ship->lod_dist = 255;
                level_render_state.ship->collision = 0;
                if (level_render_state.path >= 0) {
                    level_render_state.ratchet = CreateMoby(0);
                    level_render_state.ratchet->draw_dist = 511;
                    level_render_state.ratchet->lod_dist = 255;
                    level_render_state.ratchet->collision = 0;
                    level_render_state.ratchet->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
                    level_render_state.ratchet->light = g_hero.moby->light;
                    level_render_state.clank = CreateMoby(10);
                    level_render_state.clank->draw_dist = 511;
                    level_render_state.clank->lod_dist = 255;
                    level_render_state.clank->collision = 0;
                    level_render_state.clank->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
                    level_render_state.clank->light = g_hero.moby->light;
                }
                noop_callback_a(&gCamera.pos, &gCamera.rot, 1, 0, 0);
                level_render_state.camera_blend = 0.0f;
                level_render_state.camera_blend_velocity = 0.0f;
                if (level_render_state.path >= 0) {
                    path = space_flight_paths[level_render_state.path];
                    maximum_turn = level_render_state.camera_blend;
                    path->points[0].w = maximum_turn;
                    for (n = 1; n < path->count - 1; n++) {
                        angle = fast_arc_tan(path->points[n].x - path->points[n - 1].x,
                                             path->points[n].y - path->points[n - 1].y);
                        path->points[n].w = FastSubRots(fast_arc_tan(path->points[n + 1].x - path->points[n].x,
                                                                     path->points[n + 1].y - path->points[n].y),
                                                        angle);
                        if (maximum_turn < absolute_float(path->points[n].w)) {
                            maximum_turn = absolute_float(path->points[n].w);
                        }
                    }
                    angle = fast_arc_tan(path->points[path->count - 1].x - path->points[path->count - 2].x,
                                         path->points[path->count - 1].y - path->points[path->count - 2].y);
                    path->points[path->count - 1].w =
                        FastSubRots(fast_arc_tan(path->points[0].x - path->points[path->count - 1].x,
                                                 path->points[0].y - path->points[path->count - 1].y),
                                    angle);
                    turn_scale = DEG(20) / maximum_turn;
                    for (m = 0; m < path->count; m++) {
                        path->points[m].w *= turn_scale;
                    }
                    level_render_state.first_leg = fast_vec_dist(&path->points[0], &path->points[1]);
                    level_render_state.path_progress = 0.0f;
                    level_render_state.speed = 0.0f;
                    level_render_state.trail_newest = 0;
                    level_render_state.trail_count = 0;
                    ship = level_render_state.ship;
                    qcopy(&level_render_state.start_pos, &ship->pos);
                    qcopy(&level_render_state.path_pos, &path->points[0]);
                    qcopy(&level_render_state.start_rot, &ship->rot);
                    level_render_state.path_rot.y = fast_arc_tan(
                        vec_distance_xy_s(&path->points[1], &path->points[0], &level_render_state.start_pos),
                        path->points[0].z - path->points[1].z);
                    level_render_state.path_rot.z =
                        fast_arc_tan(path->points[1].x - path->points[0].x, path->points[1].y - path->points[0].y);
                }
            }
            /* The camera goes from one cuboid to another. */
            if (level_render_state.camera_from >= 0 && level_render_state.camera_to >= 0) {
                accel = g_frame_time_sq * 0.666f;
                ApproachWithVelocity(&level_render_state.camera_blend, 1.0f, &level_render_state.camera_blend_velocity,
                                     accel, accel, g_frame_time_s * 0.5f);
                lerp_vector(&vec[0], &resident_cuboids[level_render_state.camera_from].pos,
                            &resident_cuboids[level_render_state.camera_to].pos, level_render_state.camera_blend);
                clear_vector(&vec[1]);
                vec[1].f[1] = FastSubRots(resident_cuboids[level_render_state.camera_to].rot.f[1],
                                          resident_cuboids[level_render_state.camera_from].rot.f[1]) *
                              level_render_state.camera_blend;
                vec[1].f[1] = FastAddRots(resident_cuboids[level_render_state.camera_from].rot.f[1], vec[1].f[1]);
                vec[1].f[2] = FastSubRots(resident_cuboids[level_render_state.camera_to].rot.f[2],
                                          resident_cuboids[level_render_state.camera_from].rot.f[2]) *
                              level_render_state.camera_blend;
                vec[1].f[2] = FastAddRots(resident_cuboids[level_render_state.camera_from].rot.f[2], vec[1].f[2]);
                noop_callback_b(&vec[0]);
                noop_callback_c(&vec[1]);
            }
            if (level_render_state.path >= 0) {
                if (level_render_state.timer < scale_game_frame_count(150)) {
                    blend = (1.0f - FastCos(IntToFloat(level_render_state.timer) *
                                            (DEG(180) / IntToFloat(scale_game_frame_count(120))))) *
                            0.5f;
                    if (level_render_state.timer >= scale_game_frame_count(120)) {
                        blend = 1.0f;
                    }
                    level_render_state.ship->anim_time = blend;
                    lerp_vector(&level_render_state.ship->pos, &level_render_state.start_pos,
                                &level_render_state.path_pos, blend);
                    level_render_state.ship->rot.x = 0.0f;
                    level_render_state.ship->rot.y = FastAddRots(
                        level_render_state.start_rot.f[1],
                        FastSubRots(level_render_state.path_rot.y, level_render_state.start_rot.f[1]) * blend);
                    level_render_state.ship->rot.z = FastAddRots(
                        level_render_state.start_rot.f[2],
                        FastSubRots(level_render_state.path_rot.z, level_render_state.start_rot.f[2]) * blend);
                    if (gFade > 0.0f) {
                        gFade -= 0.125f;
                        if (gFade < 0.0f) {
                            gFade = 0.0f;
                        }
                    }
                    if (blend < 1.0f) {
                        spawn_engine_dust(level_render_state.ship, g_frame_time_s * -3.75f);
                    }
                } else {
                    LevelPath *active_path;
                    level_render_state.speed += 0.8f;
                    active_path = space_flight_paths[level_render_state.path];
                    if (level_render_state.speed > 100.0f) {
                        level_render_state.speed = 100.0f;
                    }
                    if ((pad0_pressed[0] & (PAD_TRIANGLE | PAD_CROSS)) && gFade < 0.0625f) {
                        gFade = 0.0625f;
                    }
                    if ((f32)(active_path->count - 6) < level_render_state.path_progress && gFade < 0.0625f) {
                        gFade = 0.0625f;
                    }
                    if (level_render_state.ship_model < 2) {
                        level_render_state.ship->command = FLAMES_BRIGHTNESS;
                        level_render_state.ship->save_id = FLAMES_FLICKER;
                        AddDrawCallback_void(DRAW_FLAMES, level_render_state.ship);
                    }
                    level_render_state.path_progress +=
                        level_render_state.speed * g_frame_time_s / level_render_state.first_leg;
                    if ((f32)(active_path->count - 1) < level_render_state.path_progress || gFade >= 1.0f) {
                        *(s32 *)&space_load_pending_s = 1;
                        frame_drawing_stops = 1;
                    } else {
                        sample_camera_path(level_render_state.path_progress, active_path, 1,
                                           &level_render_state.ship->pos, &level_render_state.ship->rot, 0);
                        level_render_state.ship->rot.x = level_render_state.ship->rot.w;
                        level_render_state.trail_newest =
                            (level_render_state.trail_newest + 1) & (SPACE_TRAIL_POINTS - 1);
                        if (level_render_state.trail_count < SPACE_TRAIL_POINTS) {
                            level_render_state.trail_count++;
                        }
                        transform_vector_by_basis(&level_render_state.trail[0][level_render_state.trail_newest],
                                                  &space_ship_trail_emitter_offsets[level_render_state.ship_model][0],
                                                  &level_render_state.ship->rot_row0);
                        FastVecAdd(&level_render_state.trail[0][level_render_state.trail_newest],
                                   &level_render_state.trail[0][level_render_state.trail_newest],
                                   &level_render_state.ship->pos);
                        level_render_state.trail[0][level_render_state.trail_newest].f[3] = 1.0f;
                        transform_vector_by_basis(&level_render_state.trail[1][level_render_state.trail_newest],
                                                  &space_ship_trail_emitter_offsets[level_render_state.ship_model][1],
                                                  &level_render_state.ship->rot_row0);
                        FastVecAdd(&level_render_state.trail[1][level_render_state.trail_newest],
                                   &level_render_state.trail[1][level_render_state.trail_newest],
                                   &level_render_state.ship->pos);
                        level_render_state.trail[1][level_render_state.trail_newest].f[3] = 1.0f;
                        AddDrawCallback_void(draw_ship_engine_trails, level_render_state.ship);
                        if (gFade > 0.0f) {
                            gFade += 0.0625f;
                            if (gFade > 1.0f) {
                                gFade = 1.0f;
                            }
                        }
                    }
                }
                {
                    /* Ratchet and Clank sit in the ship. */
                    Moby *p = level_render_state.ship;
                    Moby *vec = level_render_state.ratchet;
                    qcopy(&vec->rot, &p->rot);
                    transform_vector_by_basis(&vec->pos, &space_ship_ratchet_places[level_render_state.ship_model],
                                              &p->rot_row0);
                }
                FastVecAdd(&level_render_state.ratchet->pos, &level_render_state.ratchet->pos,
                           &level_render_state.ship->pos);
                refresh_moby_spatial_bounds(level_render_state.ratchet);
                {
                    Moby *vec = level_render_state.clank;
                    Moby *p = level_render_state.ship;
                    qcopy(&vec->rot, &p->rot);
                    transform_vector_by_basis(&vec->pos, &space_ship_clank_places[level_render_state.ship_model],
                                              &p->rot_row0);
                }
                FastVecAdd(&level_render_state.clank->pos, &level_render_state.clank->pos,
                           &level_render_state.ship->pos);
                refresh_moby_spatial_bounds(level_render_state.clank);
            }
            update_camera();
            sound_update();
            UpdateAllPointLights();
            update_shadow_direction();
            noop_callback_h();
            break;

        case SPACE_FLIGHT_IN_SPACE:
            update_flight_in_space();
            break;
        case SPACE_FLIGHT_STAGE_1:
        case SPACE_FLIGHT_STAGE_2:
        case SPACE_FLIGHT_STAGE_5:
        case SPACE_FLIGHT_STAGE_6:
        case SPACE_FLIGHT_SHIP_STANDS:
            break;
    }
}
