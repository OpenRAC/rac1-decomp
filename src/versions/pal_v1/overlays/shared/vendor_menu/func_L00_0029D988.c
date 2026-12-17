extern int D_E1_L00_00161E30 SDATA(D_E1_L00_00161E30);
extern float D_E1_L00_00161E24 MACRO_ADDR;
/* The PAL v1.00 version. The shared one, in src/overlays/shared/vendor_menu.c, says what it does. */
void update_vendor_menu(void) {
    Vec4 a;
    Vec4 b;
    f32 m[4][4];
    s32 step;
    s32 has_scene;
    s32 i;
    s32 j;
    s32 k;
    s32 id;
    f32 pitch_speed;
    f32 roll;
    f32 yaw_speed;
    f32 yaw;
    HeroManipulator *door;
    CutsceneState *scene;
    CutsceneCameraKey *cam;
    f32 *rot;
    Moby *moby;
    Moby *actor;
    Vec4 *path;
    s32 first_chunk_frame;
    u8 cut;

    switch (vendor_menu.step) {
        case VENDOR_OPENING:
        case VENDOR_CLOSING:
            if (vendor_menu.is_portable == 0 || vendor_menu.step == VENDOR_CLOSING) {
                if (RUNS(DEBUG_RUN_MOBYS)) {
                    reset_frame_counters();
                }
                if (RUNS(DEBUG_RUN_MOBYS)) {
                    update_visible_resident_objects();
                    enqueue_voice_request();
                }
                Profile_Mark(vendor_profile_mark_after_mobys, 3);
                if (RUNS(DEBUG_RUN_HERO)) {
                    coordinate_hero_frame_update();
                }
                Profile_Mark(vendor_profile_mark_after_hero, 7);
                if (RUNS(DEBUG_RUN_PARTS)) {
                    UpdateParts();
                }
                Profile_Mark(vendor_profile_mark_after_parts, 5);
            }
            step = vendor_menu.step;
            if (step == VENDOR_OPENING) {
                gFadeLvl -= 0.34f;
                if (gFadeLvl < 0.0f) {
                    gFadeLvl = 0.0f;
                }
                vendor_menu.timer++;
                if (vendor_menu.timer >= scale_ticks(40) || vendor_menu.is_portable != 0) {
                    gFadeLvl = 0.0f;
                    vendor_menu.draw_wanted = 1;
                    vendor_menu.step = VENDOR_OPEN;
                    vendor_menu.timer = 0;
                    MobyBlendAnimation(vendor_menu.moby, 3, 0, 8);
                    vendor_menu.moby->anim_speed = 1.0f;
                    l00_vendor_opening_countdown_active = 1;
                    vendor_opening_countdown_frames = 8;
                    Moby_PlaySound(4, 0, vendor_menu.moby);
                }
            } else if (step == VENDOR_CLOSING) {
                has_scene = 0;
                if (vendor_menu.is_portable == 0 && vendor_menu.bought_item >= 0) {
                    if (vendor_exit_cutscene_ids_by_item[vendor_menu.bought_item] >= 0) {
                        has_scene = 1;
                    }
                }
                vendor_menu.timer++;
                if (vendor_menu.timer >= scale_ticks(40) || vendor_menu.is_portable != 0) {
                    MobyBlendAnimation(vendor_menu.moby, 1, 0, 8);
                    door = vendor_slot_manipulators;
                    for (k = 0; k < 4; k++) {
                        if (door->attached == 1) {
                            DetachManipulator(vendor_menu.moby, door);
                        }
                        door++;
                    }
                    if (has_scene) {
                        start_vendor_exit_cutscene();
                    } else {
                        close_vendor_menu(0);
                        Moby_PlaySound(6, 0, vendor_menu.moby);
                    }
                }
                update_hud_elements(1);
            }
            if (vendor_menu.timer <= scale_ticks(36)) {
                AddDrawCallback(draw_vendor_inset_quads, vendor_menu.moby);
            }
            if (vendor_menu.is_portable == 0) {
                set_camera_position(&vendor_menu.camera_pos);
                set_camera_rotation(&vendor_menu.camera_rot);
            }
            UpdateAllPointLights();
            if (RUNS(DEBUG_RUN_MOBYS)) {
                update_game_frame_and_idle_counters();
            }
            break;
        case VENDOR_OPEN:
            if (vendor_auxiliary_moby_active == 0 && *(s16 *)cd_read_active == 0 &&
                vendor_auxiliary_moby_load_pending != 0) {
                decompress_and_relocate_vendor_moby_assets();
                vendor_menu.shopkeeper = (Moby *)vendor_menu.memory;
                InitMobyInstance(vendor_menu.shopkeeper, MOBY_CLASS_SHOPKEEPER);
                vendor_menu.shopkeeper->draw_dist = 64;
                vendor_menu.shopkeeper->rot.z = vendor_menu.moby->rot.z;
                moby_build_matrix(vendor_menu.shopkeeper);
                pack_render_command_fields(vendor_menu.shopkeeper, 0x202020, 14, 14, 0);
                vendor_auxiliary_moby_active = 1;
                vendor_auxiliary_moby_load_pending = 0;
                handle_vendor_auxiliary_moby_event(VENDOR_EVENT_OPENED);
            }
            MobyAnimAdvance(vendor_menu.moby);
            moby_build_matrix(vendor_menu.moby);
            if (vendor_auxiliary_moby_active == 1) {
                transform_vector_by_basis(&vendor_menu.shopkeeper->pos, &vendor_auxiliary_moby_local_offset,
                                          &vendor_menu.moby->rot_row0);
                FastVecAdd(&vendor_menu.shopkeeper->pos, &vendor_menu.shopkeeper->pos, &vendor_menu.moby->pos);
                MobyAnimAdvance(vendor_menu.shopkeeper);
                moby_build_matrix(vendor_menu.shopkeeper);
                update_resident_dialogue_animation_state(vendor_menu.shopkeeper);
            }
            pitch_speed = -0.05f;
            roll = -0.36f;
            transform_vector_by_basis(&vendor_menu.models[VENDOR_MODEL_PRICE_BOLT].pos, &vendor_spin_moby0_local_offset,
                                      &vendor_menu.moby->rot_row0);
            yaw_speed = 0.05f;
            FastVecAdd(&vendor_menu.models[VENDOR_MODEL_PRICE_BOLT].pos,
                       &vendor_menu.models[VENDOR_MODEL_PRICE_BOLT].pos, &vendor_menu.moby->pos);
            vendor_menu.models[VENDOR_MODEL_PRICE_BOLT].rot.x =
                FastAddRots(vendor_menu.models[VENDOR_MODEL_PRICE_BOLT].rot.x, multiply_global_factor(pitch_speed));
            vendor_menu.models[VENDOR_MODEL_PRICE_BOLT].rot.y = roll;
            vendor_menu.models[VENDOR_MODEL_PRICE_BOLT].rot.z =
                FastAddRots(vendor_menu.models[VENDOR_MODEL_PRICE_BOLT].rot.z, multiply_global_factor(yaw_speed));
            moby_build_matrix(&vendor_menu.models[VENDOR_MODEL_PRICE_BOLT]);
            transform_vector_by_basis(&vendor_menu.models[VENDOR_MODEL_BUY_BOLT].pos, &vendor_spin_moby5_local_offset,
                                      &vendor_menu.moby->rot_row0);
            FastVecAdd(&vendor_menu.models[VENDOR_MODEL_BUY_BOLT].pos, &vendor_menu.models[VENDOR_MODEL_BUY_BOLT].pos,
                       &vendor_menu.moby->pos);
            vendor_menu.models[VENDOR_MODEL_BUY_BOLT].rot.x =
                FastAddRots(vendor_menu.models[VENDOR_MODEL_BUY_BOLT].rot.x, multiply_global_factor(pitch_speed));
            vendor_menu.models[VENDOR_MODEL_BUY_BOLT].rot.y = roll;
            vendor_menu.models[VENDOR_MODEL_BUY_BOLT].rot.z =
                FastAddRots(vendor_menu.models[VENDOR_MODEL_BUY_BOLT].rot.z, multiply_global_factor(yaw_speed));
            moby_build_matrix(&vendor_menu.models[VENDOR_MODEL_BUY_BOLT]);
            D_E1_L00_00161E24 = FastAddRots(D_E1_L00_00161E24, multiply_global_factor(yaw_speed));
            MobyAnimAdvance(&vendor_menu.models[VENDOR_MODEL_ITEM]);
            if (!vendor_menu.models[VENDOR_MODEL_ITEM].prev_seq &&
                (vendor_menu.models[VENDOR_MODEL_ITEM].anim_flags & 2)) {
                MobyBlendAnimation(&vendor_menu.models[VENDOR_MODEL_ITEM], 1, 0, 8);
            }
            moby_build_matrix(&vendor_menu.models[VENDOR_MODEL_ITEM]);
            b.q = 0;
            b.f[2] = FastSin(D_E1_L00_00161E24) / 20.0f;
            a.q = b.q;
            FastVecAdd(&a, &vendor_item_display_local_offset, &a);
            FastVecAdd(&a, &a, &vendor_item_slot2_placement[vendor_menu.rows[vendor_menu.selected].item].offset);
            transform_vector_by_basis(&vendor_menu.models[VENDOR_MODEL_AMMO_HOLOGRAM].pos, &a,
                                      &vendor_menu.moby->rot_row0);
            FastVecAdd(&vendor_menu.models[VENDOR_MODEL_AMMO_HOLOGRAM].pos,
                       &vendor_menu.models[VENDOR_MODEL_AMMO_HOLOGRAM].pos, &vendor_menu.moby->pos);
            vendor_menu.models[VENDOR_MODEL_AMMO_HOLOGRAM].rot.x =
                vendor_item_slot2_placement[vendor_menu.rows[vendor_menu.selected].item].rot.f[0];
            vendor_menu.models[VENDOR_MODEL_AMMO_HOLOGRAM].rot.y =
                vendor_item_slot2_placement[vendor_menu.rows[vendor_menu.selected].item].rot.f[1];
            vendor_menu.models[VENDOR_MODEL_AMMO_HOLOGRAM].rot.z = D_E1_L00_00161E24;
            moby_build_matrix(&vendor_menu.models[VENDOR_MODEL_AMMO_HOLOGRAM]);
            b.q = 0;
            b.f[2] = FastSin(D_E1_L00_00161E24) / 20.0f;
            a.q = b.q;
            FastVecAdd(&a, &vendor_item_display_local_offset, &a);
            FastVecAdd(&a, &a, &vendor_item_slot3_placement[vendor_menu.rows[vendor_menu.selected].item].offset);
            transform_vector_by_basis(&vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].pos, &a,
                                      &vendor_menu.moby->rot_row0);
            FastVecAdd(&vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].pos,
                       &vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].pos, &vendor_menu.moby->pos);
            vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].rot.x =
                vendor_item_slot3_placement[vendor_menu.rows[vendor_menu.selected].item].rot.f[0];
            vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].rot.y =
                vendor_item_slot3_placement[vendor_menu.rows[vendor_menu.selected].item].rot.f[1];
            vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].rot.z = D_E1_L00_00161E24;
            MobyAnimAdvance(&vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM]);
            if (!vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].prev_seq &&
                (vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].anim_flags & 2)) {
                MobyBlendAnimation(&vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM], 1, 0, 8);
            }
            moby_build_matrix(&vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM]);
            b.f[0] = vendor_item_slot3_placement[vendor_menu.rows[vendor_menu.selected].item].center.f[0];
            b.f[1] = vendor_item_slot3_placement[vendor_menu.rows[vendor_menu.selected].item].center.f[1];
            b.f[2] = vendor_item_slot3_placement[vendor_menu.rows[vendor_menu.selected].item].center.f[2];
            euler_rotation_basis(&vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].rot_row0,
                                 &vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].rot);
            transform_vector_by_basis(&b, &b, &vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].rot_row0);
            FastVecAdd(&vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].pos,
                       &vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM].pos, &b);
            vendor_menu.timer++;
            if (vendor_menu.buy_step == VENDOR_BUY_NONE && l00_vendor_close_pending == 0) {
                if (vendor_menu.row_count < 8) {
                    if ((g_controller_state.pressed_unmasked & PAD_RIGHT) && !(D_E1_L00_00161E30 & PAD_RIGHT)) {
                        if (vendor_menu.selected < vendor_menu.row_count - 1) {
                            vendor_selection_changed = 1;
                            handle_vendor_auxiliary_moby_event(VENDOR_EVENT_OTHER_ITEM);
                            vendor_menu.selected++;
                            Moby_PlaySound(1, 0, vendor_menu.moby);
                            set_scrolling_status_message(
                                msg_string(vendor_item_info[vendor_menu.rows[vendor_menu.selected].item].text_id));
                            if (vendor_menu.ammo_hud != -1) {
                                set_hud_element_flags(vendor_menu.ammo_hud, 0);
                            }
                            vendor_menu.ammo_hud = -1;
                            if (vendor_menu.rows[vendor_menu.selected].is_ammo == 1) {
                                vendor_menu.ammo_hud = show_hud_element(
                                    HUD_SLOT_AMMO | HUD_KEEP_VISIBLE | HUD_SWAP_AT_ONCE,
                                    vendor_menu.rows[vendor_menu.selected].item + HUD_ICON_WEAPON_FIRST,
                                    initialize_numeric_hud_timer_and_base_dimensions, Hud_UpdateCounter,
                                    draw_weapon_ammo_hud_panel,
                                    &weapon_ammo_counts[vendor_menu.rows[vendor_menu.selected].item],
                                    item_price_table[vendor_menu.rows[vendor_menu.selected].item].max_ammo);
                            }
                        }
                    }
                    if ((g_controller_state.pressed_unmasked & PAD_LEFT) && !(D_E1_L00_00161E30 & PAD_LEFT)) {
                        if (vendor_menu.selected > 0) {
                            vendor_selection_changed = 1;
                            handle_vendor_auxiliary_moby_event(VENDOR_EVENT_OTHER_ITEM);
                            vendor_menu.selected--;
                            Moby_PlaySound(1, 0, vendor_menu.moby);
                            set_scrolling_status_message(
                                msg_string(vendor_item_info[vendor_menu.rows[vendor_menu.selected].item].text_id));
                            if (vendor_menu.ammo_hud != -1) {
                                set_hud_element_flags(vendor_menu.ammo_hud, 0);
                            }
                            vendor_menu.ammo_hud = -1;
                            if (vendor_menu.rows[vendor_menu.selected].is_ammo == 1) {
                                vendor_menu.ammo_hud = show_hud_element(
                                    HUD_SLOT_AMMO | HUD_KEEP_VISIBLE | HUD_SWAP_AT_ONCE,
                                    vendor_menu.rows[vendor_menu.selected].item + HUD_ICON_WEAPON_FIRST,
                                    initialize_numeric_hud_timer_and_base_dimensions, Hud_UpdateCounter,
                                    draw_weapon_ammo_hud_panel,
                                    &weapon_ammo_counts[vendor_menu.rows[vendor_menu.selected].item],
                                    item_price_table[vendor_menu.rows[vendor_menu.selected].item].max_ammo);
                            }
                        }
                    }
                } else {
                    if ((g_controller_state.pressed_unmasked & PAD_RIGHT) && !(D_E1_L00_00161E30 & PAD_RIGHT)) {
                        if (vendor_menu.row_scroll <= VENDOR_ITEM_WIDTH) {
                            vendor_selection_changed = 1;
                            vendor_menu.row_scroll += VENDOR_ITEM_WIDTH;
                            Moby_PlaySound(1, 0, vendor_menu.moby);
                            handle_vendor_auxiliary_moby_event(VENDOR_EVENT_OTHER_ITEM);
                            if (vendor_menu.selected < vendor_menu.row_count - 1) {
                                vendor_menu.selected++;
                            } else {
                                vendor_menu.selected = 0;
                            }
                            set_scrolling_status_message(
                                msg_string(vendor_item_info[vendor_menu.rows[vendor_menu.selected].item].text_id));
                            if (vendor_menu.ammo_hud != -1) {
                                set_hud_element_flags(vendor_menu.ammo_hud, 0);
                            }
                            vendor_menu.ammo_hud = -1;
                            if (vendor_menu.rows[vendor_menu.selected].is_ammo == 1) {
                                vendor_menu.ammo_hud = show_hud_element(
                                    HUD_SLOT_AMMO | HUD_KEEP_VISIBLE | HUD_SWAP_AT_ONCE,
                                    vendor_menu.rows[vendor_menu.selected].item + HUD_ICON_WEAPON_FIRST,
                                    initialize_numeric_hud_timer_and_base_dimensions, Hud_UpdateCounter,
                                    draw_weapon_ammo_hud_panel,
                                    &weapon_ammo_counts[vendor_menu.rows[vendor_menu.selected].item],
                                    item_price_table[vendor_menu.rows[vendor_menu.selected].item].max_ammo);
                            }
                        }
                    }
                    if ((g_controller_state.pressed_unmasked & PAD_LEFT) && !(D_E1_L00_00161E30 & PAD_LEFT)) {
                        if (vendor_menu.row_scroll >= -VENDOR_ITEM_WIDTH) {
                            vendor_selection_changed = 1;
                            vendor_menu.row_scroll -= VENDOR_ITEM_WIDTH;
                            Moby_PlaySound(1, 0, vendor_menu.moby);
                            handle_vendor_auxiliary_moby_event(VENDOR_EVENT_OTHER_ITEM);
                            if (vendor_menu.selected > 0) {
                                vendor_menu.selected--;
                            } else {
                                vendor_menu.selected = vendor_menu.row_count - 1;
                            }
                            set_scrolling_status_message(
                                msg_string(vendor_item_info[vendor_menu.rows[vendor_menu.selected].item].text_id));
                            if (vendor_menu.ammo_hud != -1) {
                                set_hud_element_flags(vendor_menu.ammo_hud, 0);
                            }
                            vendor_menu.ammo_hud = -1;
                            if (vendor_menu.rows[vendor_menu.selected].is_ammo == 1) {
                                vendor_menu.ammo_hud = show_hud_element(
                                    HUD_SLOT_AMMO | HUD_KEEP_VISIBLE | HUD_SWAP_AT_ONCE,
                                    vendor_menu.rows[vendor_menu.selected].item + HUD_ICON_WEAPON_FIRST,
                                    initialize_numeric_hud_timer_and_base_dimensions, Hud_UpdateCounter,
                                    draw_weapon_ammo_hud_panel,
                                    &weapon_ammo_counts[vendor_menu.rows[vendor_menu.selected].item],
                                    item_price_table[vendor_menu.rows[vendor_menu.selected].item].max_ammo);
                            }
                        }
                    }
                }
                if ((g_controller_state.pressed_unmasked & PAD_CROSS) && !(D_E1_L00_00161E30 & PAD_CROSS) &&
                    vendor_menu.rows[vendor_menu.selected].locked == 0) {
                    vendor_menu.buy_step = VENDOR_BUY_START;
                    Moby_PlaySound(0, 0, vendor_menu.moby);
                }
                if ((g_controller_state.pressed_unmasked & PAD_TRIANGLE) && vendor_auxiliary_moby_load_pending == 0) {
                    vendor_close_delay_frames_remaining = 8;
                    l00_vendor_close_pending = 1;
                    Moby_PlaySound(5, 0, vendor_menu.moby);
                }
            }
            update_vendor_purchase();
            D_E1_L00_00161E30 = g_controller_state.pressed_unmasked;
            if (l00_vendor_opening_countdown_active == 1) {
                if (vendor_opening_countdown_frames == 0) {
                    l00_vendor_opening_countdown_active = 0;
                } else {
                    vendor_opening_countdown_frames--;
                }
            }
            if (l00_vendor_close_pending == 1) {
                if (--vendor_close_delay_frames_remaining == 0) {
                    skip_frame = 1;
                    select_level_vu_chain();
                    MobyBlendAnimation(vendor_menu.moby, 4, 9, 8);
                    vendor_menu.moby->anim_speed = frame_scale * -0.5f;
                    if (vendor_menu.is_portable != 0) {
                        qcopy(&gCameraLvl.rot, &vendor_menu.camera_rot);
                    }
                    {
                        Vec4 *matrix = gCameraLvl.matrix;
                        matrix[0].q = vendor_saved_camera_basis[0].q;
                        matrix[1].q = vendor_saved_camera_basis[1].q;
                        matrix[2].q = vendor_saved_camera_basis[2].q;
                    }
                    vendor_menu.step = VENDOR_CLOSING;
                    vendor_menu.draw_ready = 0;
                    vendor_menu.timer = 0;
                    if (g_hero.items[0].moby != 0) {
                        select_world_object_resource_tables(g_hero.items[0].moby->oclass, -1);
                        g_hero.items[0].moby->pclass = moby_class_headers[g_hero.items[0].moby->class_slot];
                        update_moby_animation_state(g_hero.items[0].moby);
                    }
                }
            } else if (vendor_selection_changed != 0) {
                initialize_vendor_selected_item_mobys();
            }
            update_hud_elements(1);
            break;
        case VENDOR_GIVES_ITEM:
            reset_frame_counters();
            update_visible_resident_objects();
            enqueue_voice_request();
            coordinate_hero_frame_update();
            UpdateParts();
            cutscene_state.camera_frame++;
            cutscene_state.frame++;
            if (cutscene_state.length - 12 < cutscene_state.frame) {
                gFadeLvl += 0.1f;
                if (gFadeLvl > 1.0f) {
                    gFadeLvl = 1.0f;
                }
            } else {
                gFadeLvl -= 0.125f;
                if (gFadeLvl < 0.0f) {
                    gFadeLvl = 0.0f;
                }
            }
            scene = &cutscene_state;
            if (scene->frame >= scene->length) {
                gFadeLvl = 0.0f;
                select_level_vu_chain();
                render_view_tan_half_fov = 0.63f;
                UpdateViewContext();
                for (j = 0; j < cutscene_state.moby_count; j++) {
                    actor = cutscene_state.mobys[j];
                    if (actor != 0) {
                        actor->pclass->seq_count--;
                        actor->pclass->seqs[actor->pclass->seq_count] = 0;
                        DeleteMoby(actor);
                    }
                }
                if (vendor_menu.giver != 0) {
                    restore_hero_after_vendor_exit_cutscene();
                } else {
                    close_vendor_menu(1);
                }
                break;
            }
            first_chunk_frame = pal_mode ? 80 : 96;
            if (scene->camera_frame >= first_chunk_frame) {
                scene->chunk++;
                parse_space_scene_chunk(scene->chunk);
            }
            cam = &scene->camera_path[scene->camera_frame];
            rot = cam->rot;
            cut = cam->cut;
            render_view_tan_half_fov = rot[3];
            UpdateViewContext();
            qcopy(gCameraLvl.pos.f, cam);
            transform_vector_by_basis(gCameraLvl.pos.f, gCameraLvl.pos.f, vendor_menu.scene_axes);
            FastVecAdd(gCameraLvl.pos.f, gCameraLvl.pos.f, &vendor_menu.scene_pos);
            yaw = FastAddRots(rot[2], vendor_menu.scene_rot.f[2]);
            sceVu0UnitMatrix(m);
            sceVu0RotMatrixX(m, m, rot[0]);
            sceVu0RotMatrixY(m, m, rot[1]);
            sceVu0RotMatrixZ(m, m, yaw);
            gCameraLvl.matrix[0].f[0] = -m[2][0];
            gCameraLvl.matrix[1].f[0] = -m[0][0];
            gCameraLvl.matrix[2].f[0] = m[1][0];
            gCameraLvl.matrix[0].f[1] = -m[2][1];
            gCameraLvl.matrix[1].f[1] = -m[0][1];
            gCameraLvl.matrix[2].f[1] = m[1][1];
            gCameraLvl.matrix[0].f[2] = -m[2][2];
            gCameraLvl.matrix[1].f[2] = -m[0][2];
            gCameraLvl.matrix[2].f[2] = m[1][2];
            for (i = 0; i < cutscene_state.moby_count; i++) {
                moby = cutscene_state.mobys[i];
                id = cutscene_state.camera_frame >> 1;
                moby->prev_frame = id + 1;
                moby->frame = id;
                update_moby_animation_state(moby);
                moby->anim_time = IntToFloat(cutscene_state.camera_frame & 1) * 0.5f;
                if (cut && (cutscene_state.camera_frame & 1)) {
                    moby->anim_time = 1.0f;
                }
                path = (Vec4 *)moby->pvars;
                FastVecScale(&a, &path[moby->frame], 1.0f - moby->anim_time);
                FastVecScale(&b, &path[moby->prev_frame], moby->anim_time);
                FastVecAdd(&moby->pos, &a, &b);
                transform_vector_by_basis(&moby->pos, &moby->pos, vendor_menu.scene_axes);
                FastVecAdd(&moby->pos, &moby->pos, &vendor_menu.scene_pos);
                moby->rot.z = vendor_menu.scene_rot.f[2];
                moby->unk71 = 255;
                moby_build_matrix(moby);
                if (moby->shadow_range) {
                    update_moby_shadow_range(moby);
                }
                if (moby->oclass == MOBY_CLASS_RATCHET) {
                    HeroAttachManipulators(moby);
                }
            }
            UpdateAllPointLights();
            update_game_frame_and_idle_counters();
            break;
    }
    sound_update();
}
