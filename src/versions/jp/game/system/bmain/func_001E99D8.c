extern int start_audio_stream_read(int, int, int);
extern short update_audio_stream_until_idle(int);
/* The JP version. The shared one, in src/game/system/bmain.c, says what it does. */
void startlevel(void) {
    BootArchive *archive;
    FilePart *pictures;
    s32 n;
    s32 i;
    s32 cur;
    s32 prev;
    s32 frames;
    s32 code;
    s32 bank;
    s32 fade;
    u8 *p;

    boot_level_active = 1;
    InitOnce();
    reset_gs_texture_allocation();
    for (i = 0; i < startlevel_clear_end - menu_state_frame_count; i++) {
        menu_state_frame_count[i] = 0;
    }
    prev = 0;
    frames = 0;
    fade = 128;
    VU1_initChain();
    DMAC_VIF1_Enable();
    reset_draw_config();
    game_frame_counter = 0;
    sce_gs_sync_v(0);
    g_game_mode_r = 0;
    ResetGsRegisters();
    ResetGsRegistersPr();
    PutDispBuffer();
    SetBackgroundColor_r(0, 0, 0);
    archive = (BootArchive *)(((u32)image_end_round_16k & 0xFFFFC000) + 0x2C0000);
    VU1_initChain();
    while ((cur = check_memory_card_at_start()) != 0 && (frames < 11 || g_controller_state.pressed == 0)) {
        if (cur != prev) {
            if (cur == 1) {
                pictures = archive->no_card_pictures;
            } else {
                pictures = archive->card_full_pictures;
            }
            flush_cache(0);
            fast_decompress(pictures[g_game_language].offset + (s32)archive,
                            archive->iop_modules[0].offset + (s32)archive);
            flush_cache(0);
        }
        SetBackgroundColor_r(0, 0, 0);
        PutDrawBufferLarge();
        clear_large_picture();
        queue_framebuffer_upload(archive->iop_modules[0].offset + (s32)archive);
        if (frames < 8) {
            VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
            emit_rgba_draw_packet(0, 0, 0, fade);
        }
        PutDrawBufferSmall();
        make_small_picture();
        VU1_sendChain();
        VU1_swapChain();
        VU1_syncChain(1);
        sce_gs_sync_v(0);
        prev = cur;
        fade -= 16;
        UpdatePad();
        frames++;
    }
    if (prev != 0) {
        FadeToBlack(8);
    }
    start_audio_stream_read(0x1400000, disc_table.title_screen.sector, disc_table.title_screen.size);
    prev = 0;
    cur = 128;
    flush_cache(0);
    fast_decompress(archive->picture_50hz.offset + (s32)archive, archive->iop_modules[0].offset + (s32)archive);
    flush_cache(0);
    VU1_initChain();
    do {
        SetBackgroundColor_r(0, 0, 0);
        PutDrawBufferLarge();
        clear_large_picture();
        queue_framebuffer_upload(archive->iop_modules[0].offset + (s32)archive);
        if (prev < 32) {
            VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
            emit_rgba_draw_packet(0, 0, 0, cur);
        }
        PutDrawBufferSmall();
        prev++;
        make_small_picture();
        cur -= 4;
        VU1_sendChain();
        VU1_swapChain();
        VU1_syncChain(1);
        sce_gs_sync_v(0);
        game_frame_counter++;
    } while (prev < 120);
    FadeToBlack(30);
    prev = 0;
    cur = 128;
    flush_cache(0);
    fast_decompress(archive->no_card_pictures[2].offset + (s32)archive, archive->iop_modules[0].offset + (s32)archive);
    flush_cache(0);
    do {
        SetBackgroundColor_r(0, 0, 0);
        PutDrawBufferLarge();
        clear_large_picture();
        queue_framebuffer_upload(archive->iop_modules[0].offset + (s32)archive);
        if (prev < 32) {
            VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
            emit_rgba_draw_packet(0, 0, 0, cur);
        }
        PutDrawBufferSmall();
        prev++;
        make_small_picture();
        cur -= 4;
        VU1_sendChain();
        VU1_swapChain();
        VU1_syncChain(1);
        sce_gs_sync_v(0);
        game_frame_counter++;
    } while (prev < 120);
    FadeToBlack(30);
    update_audio_stream_until_idle(1);
    decode_mode_r = MOVIE_NO_SKIP;
    code = archive->iop_modules[0].offset + (s32)archive;
    startlevel_code_addr = code;
    if (pal_mode_r == 0) {
        play_mpeg_movie_r(intro_movie_disc_entry_ntsc.sector, intro_movie_disc_entry_ntsc.size, (code + 0x3F) & ~0x3F,
                          (code + 0x2C003F) & ~0x3F, 0);
    } else {
        play_mpeg_movie_r(intro_movie_disc_entry_pal.sector, intro_movie_disc_entry_pal.size, (code + 0x3F) & ~0x3F,
                          (code + 0x2C003F) & ~0x3F, 0);
    }
    decode_mode_r = MOVIE_START_BUTTON;
    FadeToBlack(scale_game_frame_count(12));
    STUB_printf(str_loading_sound_bank);
    bank = load_audio_bank_by_location(disc_table.sound_bank);
    snd_ResolveBankXREFS();
    startlevel_sound_defs[0].bank = bank;
    startlevel_sound_defs[1].bank = bank;
    startlevel_sound_defs[2].bank = bank;
    startlevel_sound_defs[3].bank = bank;
    startlevel_sound_defs[4].bank = bank;
    startlevel_sound_defs[5].bank = bank;
    menu_panel_sound_defs[0].bank = bank;
    menu_panel_sound_defs[1].bank = bank;
    menu_panel_sound_defs[2].bank = bank;
    menu_panel_sound_defs[3].bank = bank;
    menu_panel_sound_defs[4].bank = bank;
    startlevel_sound_defs[6].bank = bank;
    level_sound_defs = startlevel_sound_defs;
    level_sound_def_count = 7;
    transition_do_transition();
    if (pal_mode_r != requested_video_mode[0]) {
        pal_mode_r = requested_video_mode[0];
        sceGsResetPath_r();
        sceGsResetGraph_r(GS_RESET_ALL, 1, pal_mode_r != 0 ? GS_MODE_PAL : GS_MODE_NTSC, 0);
        SetPalMode();
        PutDispBuffer();
    }
    p = level_render_state;
    space_load_level = g_current_level_index;
    ((SpaceFlight *)p)->from_title = 1;
    g_current_level_index = -1;
    DoSpaceTransition();
}
