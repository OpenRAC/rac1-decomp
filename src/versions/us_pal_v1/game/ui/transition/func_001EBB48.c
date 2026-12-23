#if defined(VERSION_PAL_V1) /* the tools do not find its place there */
#undef transition_sound_cues
extern SceneSoundCue D_E1_00186230[];
#define transition_sound_cues D_E1_00186230
#endif
/* The US and PAL v1.00 version. The shared one, in src/game/ui/transition.c, says what it does. */
void transition_do_transition(void) {
    CommonArchive *hdr;
    u8 *p;
    s32 n;
    s32 level;
    s32 wait;
    s32 i;
    s32 old;
    s32 first_size;
    u32 alignment_mask = 0xFFFFFFF0;
    DiscTable *disc;

    g_current_level_index = 0;
    TIMER0_MODE = 131;
    TIMER0_COUNT = 0;
    memcard_restore_new_game();
    transition_load_wad();
    disc = &disc_table;
    p = *(u8 **)vu1_chain_buffer_2;
    hdr = (CommonArchive *)p;
    p = (u8 *)hdr + 96;
    level_root = hdr;
    first_size = Load(p, disc->wad_chunks[1].sector, disc->wad_chunks[1].size);
    hdr->hud_banks[0].size = first_size;
    hdr->hud_banks[0].offset = p - (u8 *)hdr;
    p += ((u32)first_size + 15) & alignment_mask;
    hdr->hud_banks[1].size = Load(p, disc->wad_chunks[2].sector, disc->wad_chunks[2].size);
    hdr->hud_banks[1].offset = p - (u8 *)hdr;
    p += ((u32)hdr->hud_banks[1].size + 15) & alignment_mask;
    hdr->hud_banks[2].size = Load(p, disc->wad_chunks[3].sector, disc->wad_chunks[3].size);
    hdr->hud_banks[2].offset = p - (u8 *)hdr;
    p += ((u32)hdr->hud_banks[2].size + 15) & alignment_mask;
    hdr->hud_banks[3].size = Load(p, disc->wad_chunks[4].sector, disc->wad_chunks[4].size);
    hdr->hud_banks[3].offset = p - (u8 *)hdr;
    p += ((u32)hdr->hud_banks[3].size + 15) & alignment_mask;
    hdr->hud_banks[4].size = Load(p, disc->wad_chunks[5].sector, disc->wad_chunks[5].size);
    hdr->hud_banks[4].offset = p - (u8 *)hdr;
    p += ((u32)hdr->hud_banks[4].size + 15) & alignment_mask;
    hdr->hud.size = Load(p, disc->wad_chunks[0].sector, disc->wad_chunks[0].size);
    hdr->hud.offset = p - (u8 *)hdr;
    Hud_HeapReset();
    initialize_sif_rpc();
    init_stash();
    init_hud();
    LoadHudBanks();
    for (n = TIMER0_COUNT / 265; n < scale_game_frame_count(180); n++) {
        sce_gs_sync_v(0);
    }
    snd_release_command_batches();
    while (snd_FlushSoundCommands() != 0) {
    }
    wait = 0;
    level = rand() % 4;
    snd_hold_command_batches();
    while (space_load_pending == 0) {
        VU1_sendChain();
        VU1_swapChain();
        PutDrawBufferSmall();
        make_small_picture();
        PutDrawBufferLarge();
        memcard_update_state();
        Menu_RunStateHandler();
        UpdatePad();
        load_help_message_group(g_game_language_t);
        frame_drawing_stops = 0;
        for (i = 0; transition_sound_cues[i].start != -1; i++) {
            if (transition_sound_cues[i].end == -1) {
                if (render_sequence.frame < transition_sound_cues[i].start) {
                    transition_sound_cues[i].voice = -1;
                    continue;
                }
                if (transition_sound_cues[i].voice != -1) {
                    continue;
                }
            } else if (render_sequence.frame < transition_sound_cues[i].start ||
                       transition_sound_cues[i].end < render_sequence.frame) {
                goto stop;
            } else if (is_voice_active(transition_sound_cues[i].voice, transition_sound_cues[i].sound) != 0) {
                continue;
            }
            transition_sound_cues[i].voice = Moby_PlayLevelSound(transition_sound_cues[i].sound, 0, 0);
            continue;
        stop:
            if (is_voice_active(transition_sound_cues[i].voice, transition_sound_cues[i].sound) != 0) {
                release_voice_slot(transition_sound_cues[i].voice);
            }
            transition_sound_cues[i].voice = -1;
        }
        update_gameplay_frame();
        Transition_DefaultDraw();
        if (g_game_mode != GAME_MODE_PLAY) {
            wait = 0;
        } else if (++wait >= scale_game_frame_count(1500)) {
            play_title_movie(level);
            wait = 0;
            level = (level + 1) % 4;
            gFade = 1.0f;
            render_sequence.frame = 0;
            render_sequence.chunk = 0;
            parse_space_scene_chunk(0);
            intro_overlay_alpha = 0;
            language_intro_overlay_alpha = 0;
            intro_overlay_timer = 0;
            VU1_initChain();
            continue;
        }
        if (requested_video_mode_byte != pal_mode) {
            pal_mode = pal_mode == 0;
            FadeToBlack(4);
            sceGsResetPath();
            sceGsResetGraph(GS_RESET_ALL, 1, pal_mode != 0 ? GS_MODE_PAL : GS_MODE_NTSC, 0);
            old = g_gs_texture_allocation_start;
            gFade = 1.0f;
            SetPalMode();
            g_gs_texture_allocation_start = old;
        }
        VU1_syncChain(1);
        sce_gs_sync_v(0);
        game_frame_counter++;
    }
    if (pal_mode == 0) {
        g_gs_texture_allocation_base_v = 0x280000;
    }
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_start = g_gs_texture_allocation_base_v;
}
