/* The JP version. The shared one, in src/overlays/shared/pause_menu.c, says what it does. */
void initialize_pause_menu(void) {
    MenuSystem *menu = &level_menu_system;
    MenuPage *page;
    int map_open = 0;
    int state, i, j, n, anim, texture, palette;
    int *slot;

    coll_hit_result[4] |= 0x80000000;
    state = menu->state;
    menu->close_locked = 0;
    menu->previous = 0;
    if (state == MENU_OPEN_MAP) {
        level_menu_system.state = MENU_MAP;
        page = &pause_menu_map_page;
        menu->current = page;
        menu->next = page;
        map_open = 1;
    } else if (state == MENU_OPEN_PLANETS) {
        level_menu_system.state = MENU_PLANETS;
        page = &pause_menu_planets_page;
        menu->current = page;
        menu->next = page;
        map_open = 1;
    } else if (state == MENU_OPEN_GAME_WON) {
        level_menu_system.state = MENU_GAME_WON;
        page = &pause_menu_game_won_page;
        menu->current = page;
        menu->next = page;
        menu->close_locked = 1;
        pause_menu_game_won_opened = 1;
    } else if (state == 35) {
        page = &pause_menu_state_23_page;
        menu->current = page;
        menu->next = page;
    } else if (state == 45) {
        page = &pause_menu_state_2d_page;
        level_menu_system.state = MENU_MAIN;
        menu->current = page;
        menu->next = page;
    } else {
        page = &pause_menu_default_page;
        level_menu_system.state = MENU_MAIN;
        menu->current = page;
        menu->next = page;
    }

    if (level_menu_system.return_page != 0) {
        int return_state;
        decode_mode = level_menu_system.saved_decode_mode;
        level_menu_system.current = level_menu_system.return_page;
        level_menu_system.next = level_menu_system.return_page;
        return_state = level_menu_system.return_state;
        level_menu_system.state = return_state;
        if (return_state == MENU_MAP || return_state == MENU_PLANETS) {
            map_open = 1;
            map_menu_state.level = level_menu_system.action_value;
        }
        level_menu_system.return_page = 0;
        level_menu_system.return_state = 0;
    }

    /* The panels have one light of their own. */
    {
        Vec4 *light = level_moby_lights_14_direction;
        FastVecScale(light, &pause_menu_light_direction, 1.0f);
        qcopy(light - 1, &pause_menu_light_color);
        light += 2;
        qzero(light);
    }
    qzero(&level_moby_lights_14_direction[1]);
    qcopy(&level_menu_system.saved_camera_pos, &g_debug_camera[0]);
    qcopy(&level_menu_system.saved_camera_rot, &g_debug_camera[1]);
    {
        float fog_far = 524288.0f;
        float no_fog = 255.0f;
        float tan_half_fov = 0.63f;
        level_menu_system.saved_tan_half_fov = render_view_params.tan_half_fov;
        render_view_params.tan_half_fov = tan_half_fov;
        render_view_params.fog_far = fog_far;
        render_view_params.fog_near_intensity = no_fog;
        render_view_params.fog_far_intensity = 0;
        render_view_params.fog_near = 0;
    }
    UpdateViewContext();
    reset_active_camera_position_and_basis();
    update_camera_view_matrices();
    VU1_syncChain(1);
    sce_gs_sync_v(0);
    rendered_frame_count = rendered_frame_count + 1;

    if (map_open) {
        int buffer, background, help_text, packed_picture;
        buffer = lvl_resource_buffers.draw_lists[0] + MAP_DRAW_LIST_SIZE;
        background = lvl_resource_buffers.draw_lists[1] + MAP_DRAW_LIST_SIZE;
        help_text = buffer + 0x3C000;
        packed_picture = background + 0xE0000;
        level_menu_system.unkFC = help_text + STREAMED_PICTURE_SIZE;
        lvl_vu_chain_buffer_size = MAP_DRAW_LIST_SIZE;
        level_menu_system.unk104 = buffer;
        level_menu_system.background = background;
        level_menu_system.help_text_buffer = help_text;
        level_menu_system.unk10C = packed_picture;
        level_menu_system.unk100 = packed_picture;
        initialize_menu_stream_buffers(0);
    } else {
        int buffer, background, help_text, packed_picture, picture, picture_end;
        buffer = lvl_resource_buffers.draw_lists[0] + MENU_DRAW_LIST_SIZE;
        background = lvl_resource_buffers.draw_lists[1] + MENU_DRAW_LIST_SIZE;
        background = background + 0xC000;
        buffer = buffer + 0xC000;
        help_text = buffer + 0x30000;
        packed_picture = background + 0xE0000;
        picture = help_text + 0xC1000;
        picture_end = packed_picture + STREAMED_PICTURE_SIZE;
        level_menu_system.unkFC = picture;
        lvl_vu_chain_buffer_size = MENU_DRAW_LIST_SIZE;
        level_menu_system.unk104 = buffer;
        level_menu_system.background = background;
        level_menu_system.help_text_buffer = help_text;
        level_menu_system.unk10C = packed_picture;
        level_menu_system.unk100 = picture_end;
        initialize_menu_stream_buffers(1);
    }
    level_vu1_chain_reserved_bytes = 8192;
    VU1_initChain();

    if (level_menu_system.state == MENU_MAP || level_menu_system.state == MENU_PLANETS) {
        initialize_render_archive_transfer();
    }
    apply_group_entry_adjustment(0);
    if (level_menu_system.state == MENU_MAP || level_menu_system.state == MENU_PLANETS ||
        level_menu_system.state == 18) {
        decompress_and_relocate_selected_groups(1);
    } else {
        decompress_and_relocate_selected_groups(0);
    }
    transfer_draw_buffer_chunks(level_menu_system.background, draw_buffer_address, frame_size << 11);
    texture = g_gs_texture_allocation_start;
    level_menu_system.saved_texture_start = texture;
    if (level_menu_system.state == MENU_MAP || level_menu_system.state == MENU_PLANETS) {
        map_menu_state.map_image_vram = texture;
        palette = texture + 512 * 512;
        map_menu_state.tex_clut_vram = palette;
        g_gs_texture_allocation_start = palette + 1024;
        for (j = 0; j < 4; j++) {
            int picture = g_gs_texture_allocation_start;
            (&map_menu_state.tex0_vram)[j] = picture;
            g_gs_texture_allocation_start = picture + 128 * 128;
        }
    } else {
        int z;
        map_menu_state.map_image_vram = 0;
        map_menu_state.tex_clut_vram = 0;
        slot = &(&map_menu_state.tex0_vram)[3];
        for (z = 0; z < 4; z++) {
            *slot = 0;
            slot--;
        }
    }
    select_moby_context(1);
    level_menu_system.streamed_animation_base = moby_class_headers[0]->seq_count;
    moby_class_headers[0]->seq_count += MENU_HERO_ANIMS;
    for (n = 0; n < 4; n++) {
        level_menu_system.equipped[n] = last_weapon_id[n];
    }

    if (level_menu_system.current != 0) {
        for (i = 0; i < MENU_PANELS; i++) {
            Moby *panel = create_menu_preview_moby(MOBY_CLASS_MENU_PANEL);
            pause_menu_panel_mobys[i] = panel;
            if (panel != 0) {
                CameraSystem *camera;
                panel->flags &= ~PANEL_FLAG_2;
                pause_menu_panel_mobys[i]->update = (void *)quad_moby_update;
                camera = &gCameraLvl;
                pause_menu_panel_mobys[i]->pos.x = camera->pos.f[0];
                pause_menu_panel_mobys[i]->pos.y = camera->pos.f[1];
                pause_menu_panel_mobys[i]->pos.z = camera->pos.f[2];
                pause_menu_panel_mobys[i]->rot.x = 0;
                pause_menu_panel_mobys[i]->rot.y = 0;
                pause_menu_panel_mobys[i]->rot.z = 0;
                anim = level_menu_system.current->moby_anims[i];
                MobySetAnimation(pause_menu_panel_mobys[i], anim,
                                 pause_menu_panel_mobys[i]->pclass->seqs[anim]->nframes - 1);
            }
        }
    }
}
