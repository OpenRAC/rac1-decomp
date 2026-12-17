/* The PAL v1.00 version. The shared one, in src/game/system/space.c, says what it does. */
void render_level_frame(void) {
    f32 angle;
    f32 screen_y;
    f32 quad_extent;
    s32 banner_alpha;
    f32 tan_half_fov;
    ScreenExtent *screen;
    s64 texture;
    append_gif_transfer_packet();
    update_camera_view_matrices();
    free_moby_blend_slots();
    ResetGsRegisters();
    tan_half_fov = view_context.tan_half_fov;
    font_state_gp = -1;
    if (tan_half_fov < SPACE_TAN_HALF_FOV) {
        view_context.tan_half_fov = SPACE_TAN_HALF_FOV;
    }
    UpdateViewContext();
    update_camera_view_matrices();
    draw_sky_shells();
    view_context.tan_half_fov = tan_half_fov;
    UpdateViewContext();
    update_camera_view_matrices();
    if (level_render_state.scene == SPACE_SCENE_ARRIVES) {
        SetupGifPaging(1);
        draw_resident_textured_quad();
        DoGifPaging();
    }
    DrawMobys();
    append_dma_tag(0x2080000);
    SetupGifPaging(1);
    if ((g_current_level_index_r != LEVEL_VELDIN1) &&
        ((g_current_level_index_r != LEVEL_NOVALIS) || (level_available_base[0] != 0))) {
        build_resident_indexed_texture_warp_meshes(render_sequence_slots[0]);
    }
    if ((level_render_state.scene == SPACE_SCENE_ARRIVES) && (render_sequence_time[0] >= 61)) {
        banner_alpha = (render_sequence_time[0] - 60) * 2;
        if (banner_alpha >= 129) {
            banner_alpha = 128;
        }
        draw_resident_textured_banner(banner_alpha);
    }
    if ((g_current_level_index_r != LEVEL_VELDIN1) &&
        ((g_current_level_index_r != LEVEL_NOVALIS) || (level_available_base[0] != 0))) {
        render_environment_mapped_object_r(render_sequence_slots[0]);
    }
    if ((memory_card_state_r.state >= 3) || (memory_card_state_r.job >= 0)) {
        VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_ALWAYS);
        quad_extent = 272.0f;
        texture = GetEffectTex_r(2);
        screen = &g_screen_extent_r;
        DrawTexturedQuad(44, screen->height - 96, 64, 64, 0, 0, 64, 64, 0x80808080, texture);
        screen_y = (f32)((screen->height - 64) * 16);
        angle = ((game_frame_counter % 55) * (-DEG(360))) / 55.0f;
        draw_rotated_sprite_v(1216.0f, screen_y, quad_extent, 272.0f, 64, 64, GetEffectTex_r(3), angle);
    }
    DoGifPaging();
    if (gFade > 0.0f) {
        if (gFade > 1.0f) {
            gFade = 1.0f;
        }
        emit_rgba_draw_packet(0, 0, 0, truncate_float_to_s32(gFade * 128.0f));
    }
    VU1_syncChain(16);
    PatchMobyGifs();
}
