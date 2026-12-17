extern s32 D_J_0015F050 MACRO_ADDR;
extern s32 D_J_0015F054 MACRO_ADDR;
extern s32 D_J_0015F058 MACRO_ADDR;
extern s32 D_J_0015F05C MACRO_ADDR;
/* The JP version. The shared one, in src/game/ui/transition.c, says what it does. */
void transition_do_transition(void) {
    WadHeader *hdr;
    u8 *p;
    s32 n;
    s32 level;
    s32 wait;
    s32 i;
    s32 old;
    s32 saved;
    s32 first_size;
    u32 alignment_mask = 0xFFFFFFF0;
    DiscTable *disc;

    g_current_level_index = 0;
    saved = playback_mode;
    load_and_initialize_level_chunk();
    playback_mode = saved;
    transition_load_wad();
    disc = &disc_table;
    p = (u8 *)vu1_chain_buffer_2[0];
    hdr = (WadHeader *)p;
    p = (u8 *)hdr + 96;
    level_root = hdr;
    first_size = Load(p, disc->wad_chunks[1].sector, disc->wad_chunks[1].size);
    hdr->chunk[1].size = first_size;
    hdr->chunk[1].off = p - (u8 *)hdr;
    p += ((u32)first_size + 15) & alignment_mask;
    hdr->chunk[2].size = Load(p, disc->wad_chunks[2].sector, disc->wad_chunks[2].size);
    hdr->chunk[2].off = p - (u8 *)hdr;
    p += ((u32)hdr->chunk[2].size + 15) & alignment_mask;
    hdr->chunk[3].size = Load(p, disc->wad_chunks[3].sector, disc->wad_chunks[3].size);
    hdr->chunk[3].off = p - (u8 *)hdr;
    p += ((u32)hdr->chunk[3].size + 15) & alignment_mask;
    hdr->chunk[4].size = Load(p, disc->wad_chunks[4].sector, disc->wad_chunks[4].size);
    hdr->chunk[4].off = p - (u8 *)hdr;
    p += ((u32)hdr->chunk[4].size + 15) & alignment_mask;
    hdr->chunk[5].size = Load(p, disc->wad_chunks[5].sector, disc->wad_chunks[5].size);
    hdr->chunk[5].off = p - (u8 *)hdr;
    p += ((u32)hdr->chunk[5].size + 15) & alignment_mask;
    hdr->chunk[0].size = Load(p, disc->wad_chunks[0].sector, disc->wad_chunks[0].size);
    hdr->chunk[0].off = p - (u8 *)hdr;
    Hud_HeapReset();
    initialize_sif_rpc();
    init_stash();
    init_hud();
    LoadHudBanks();
    snd_reset_state_and_flush_commands();
    while (snd_FlushSoundCommands() != 0) {
    }
    D_J_0015F05C = 128;
    snd_reenable_command_flush();
    level = 1;
    wait = 0;
    while (space_load_pending == 0) {
        VU1_sendChain();
        VU1_swapChain();
        PutDrawBufferSmall();
        append_palette_transfer_packet();
        PutDrawBufferLarge();
        memcard_update_state();
        Menu_RunStateHandler();
        UpdatePad();
        load_help_message_group(title_language);
        space_load_in_progress = 0;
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
            transition_sound_cues[i].voice = allocate_voice_for_group_entry(transition_sound_cues[i].sound, 0, 0);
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
            start_level(level);
            wait = 0;
            level = (level + 1) % 4;
            if (level == 0) {
                level++;
            }
            gFade = 1.0f;
            render_sequence.frame = 0;
            render_sequence.chunk = 0;
            parse_space_scene_chunk(0);
            D_J_0015F050 = 0;
            D_J_0015F05C = 128;
            D_J_0015F054 = 0;
            D_J_0015F058 = 0;
            VU1_initChain();
            continue;
        }
        if (requested_video_mode_byte != pal_mode) {
            pal_mode = pal_mode == 0;
            FadeToBlack(4);
            reset_vif1_gif();
            sceGsResetGraph(0, 1, pal_mode != 0 ? 3 : 2, 0);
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
        texture_memory_start = 0x280000;
    }
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_start = texture_memory_start;
}
