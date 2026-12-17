/* The PAL v1.00 version. The shared one, in src/game/system/space.c, says what it does. */
void play_level_loading_slides(s32 language, s32 first_slide, s32 second_slide, s32 duration, s32 loads_level) {
    u64 back_tex0;
    u64 first_tex0;
    u64 second_tex0;
    s32 frame;
    s32 alpha;
    s32 early_alpha;
    f32 scroll;
    f32 scroll_start;
    f32 scroll_end;

    prepare_loading_slide_textures(language, first_slide, second_slide, &back_tex0, &first_tex0, &second_tex0);
    if (loads_level != 0) {
        read_file_entry_with_retry_r((*(s32 *)&g_current_level_index));
        level_archive_load_state_r[0] = 0;
        level_archive_load_busy_r[0] = 0;
    }
    sce_gs_sync_v(0);
    VU1_initChain();
    for (frame = 0; frame < duration && memory_card_state_r.state < 3 && memory_card_state_r.job < 0; frame++) {
        alpha = 128;
        ResetGsRegisters();
        PutDrawBufferSmall();
        VU1_addGSregister_r2(GS_REG_RGBAQ, (u64)0x8000 << 16);
        VU1_addGSregister_r2(GS_REG_CLAMP, GS_CLAMP_REPEAT);
        g_render_packet_cursor_r.words[0] = DMA_REF(20);
        early_alpha = frame * 4;
        if (frame <= 31) {
            alpha = early_alpha;
        }
        g_render_packet_cursor_r.words[1] = (s32)second_clear_packet;
        g_render_packet_cursor_r.words[2] = 0;
        g_render_packet_cursor_r.words[3] = VIF_DIRECT(20);
        g_render_packet_cursor_r.words += 4;
        if (duration - 16 < frame) {
            alpha = (duration - frame) * 8;
        }
        scroll = IntToFloat(frame % 600) * (1.0f / 600.0f);
        if (first_slide == second_slide) {
            append_scrolling_textured_quad_r(0, g_screen_extent_r2.half_height - 32, 512, 64, (alpha << 24) | 0x808080,
                                             back_tex0, 0.0f, 4.0f, scroll + 0.0f, scroll + 0.4f);
            DrawTexturedQuad_r(0, g_screen_extent_r2.half_height - 32, 512, 64, 0, 0, 512, 64, 0x80808080, first_tex0);
        } else {
            scroll_start = scroll + 0.0f;
            scroll_end = scroll + 0.4f;
            append_scrolling_textured_quad_r(0, g_screen_extent_r2.half_height - 46, 512, 64, (alpha << 24) | 0x808080,
                                             back_tex0, 0.0f, 4.0f, scroll_start, scroll_end);
            DrawTexturedQuad_r(0, g_screen_extent_r2.half_height - 46, 512, 64, 0, 0, 512, 64, 0x80808080, first_tex0);
            if (frame > 64) {
                if (frame < 96) {
                    alpha = (frame - 64) * 4;
                }
                append_scrolling_textured_quad_r(0, g_screen_extent_r2.half_height, 512, 64, (alpha << 24) | 0x808080,
                                                 back_tex0, 0.0f, 4.0f, scroll_start, scroll_end);
                DrawTexturedQuad_r(0, g_screen_extent_r2.half_height, 512, 64, 0, 0, 512, 64, 0x80808080, second_tex0);
            }
        }
        memcard_update_state();
        Menu_RunStateHandler();
        VU1_syncChain(1);
        sce_gs_sync_v(0);
        ResetGsRegistersPr();
        VU1_sendChain();
        VU1_swapChain();
        if (loads_level != 0) {
            if (service_level_archive_load() == 0) {
                if (duration < frame + 20) {
                    duration = frame + 20;
                }
            } else {
                loads_level = 0;
            }
        }
    }
    FadeToBlack(2);
}
