#if defined(VERSION_PAL_V1) /* the tools do not find their places there */
#undef startlevel_clear_end
extern u8 D_E1_001653B0[];
#define startlevel_clear_end D_E1_001653B0
#undef startlevel_sound_defs
extern VoiceDefinition D_E1_00186080[];
#define startlevel_sound_defs D_E1_00186080
#undef menu_panel_sound_defs
extern VoiceDefinition D_E1_00186160[];
#define menu_panel_sound_defs D_E1_00186160
#endif
/* The US and PAL v1.00 version. The shared one, in src/game/system/bmain.c, says what it does. */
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
    u8 *p;

    boot_level_active = 1;
    InitOnce();
    reset_gs_texture_allocation();
    for (i = 0; i < startlevel_clear_end - menu_state_frame_count; i++) {
        menu_state_frame_count[i] = 0;
    }
    prev = 0;
    frames = 0;
    VU1_initChain();
    DMAC_VIF1_Enable();
    reset_draw_config();
    game_frame_counter = 0;
    sce_gs_sync_v(0);
    g_game_mode_r = 0;
    PutDispBuffer();
    SetBackgroundColor_r(0, 0, 0);
    archive = (BootArchive *)(((u32)image_end_round_16k & 0xFFFFC000) + 0x2C0000);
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
            VU1_initChain();
            SetBackgroundColor_r(0, 0, 0);
            PutDrawBufferLarge();
            clear_large_picture();
            draw_boot_image(archive->iop_modules[0].offset + (s32)archive);
            PutDrawBufferSmall();
            make_small_picture();
            VU1_sendChain();
            VU1_swapChain();
            VU1_syncChain(1);
        }
        sce_gs_sync_v(0);
        prev = cur;
        UpdatePad();
        frames++;
    }
    if (prev != 0) {
        FadeToBlack(10);
    }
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
    FadeToBlack(scale_game_frame_count(18));
    flush_cache(0);
    if (pal_mode_r != 0) {
        fast_decompress(archive->picture_50hz.offset + (s32)archive, archive->iop_modules[0].offset + (s32)archive);
    } else {
        fast_decompress(archive->picture_60hz.offset + (s32)archive, archive->iop_modules[0].offset + (s32)archive);
    }
    flush_cache(0);
    VU1_initChain();
    SetBackgroundColor_r(0, 0, 0);
    PutDrawBufferLarge();
    clear_large_picture();
    draw_boot_image(archive->iop_modules[0].offset + (s32)archive);
    PutDrawBufferSmall();
    make_small_picture();
    VU1_sendChain();
    VU1_swapChain();
    VU1_syncChain(1);
    sce_gs_sync_v(0);
    game_frame_counter++;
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
