extern s32 D_J_0015F050 MACRO_ADDR;
extern s32 D_J_0015F054 MACRO_ADDR;
extern s32 D_J_0015F05C MACRO_ADDR;
extern s64 D_J_0015F048 SDATA(D_J_0015F048);
/* The JP version. The shared one, in src/game/ui/transition.c, says what it does. */
void Transition_DefaultDraw(void) {
    s32 language;

    if (level_sky_effect_data == 0 || level_sky_effect_data->unk4 != 0) {
        append_gif_transfer_packet();
    }
    FastMemSet(occl_visibility, -1, 128);
    Transition_UpdateMovieCamera();
    update_camera_view_matrices();
    prune_moby_references();
    ResetGsRegisters();
    font_state = -1;
    if (level_sky_effect_data != 0) {
        Transition_DrawSky();
    }
    DrawTfrag();
    append_dma_tag(0x02010000);
    DrawTies_1();
    append_dma_tag(0x02020000);
    DrawShrubs();
    append_dma_tag(0x02040000);
    if (g_game_mode == GAME_MODE_MENU) {
        render_level_effects_and_screen_sprites();
    } else {
        DrawMobys();
    }
    append_dma_tag(0x02080000);
    SetupGifPaging(0);
    vu1_gs_regs_alt();
    if (draw_callback_count != 0) {
        dispatch_callback_list_1();
    }
    vu1_gs_regs_alt();
    if (transition_draw_particles[0] != 0) {
        VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_EDGE);
        vu1_gs_regs_alt();
        flush_cache(0);
        PartProc();
        font_state = 8;
    }
    AA_BlurPass();
    ResetGsRegisters();
    if (D_J_0015F050 != 0) {
        DrawTexturedQuad(236, 16, 256, 128, 0, 0, 256, 128, (long)(D_J_0015F050 << 24 | 0x808080), D_J_0015F048);
    }
    if (D_J_0015F054 != 0) {
        language = g_game_language - 1;
        if (language < 0) {
            language = 0;
        }
        DrawTexturedQuad(234, 100, 256, 128, 0, 0, 256, 128, (long)(D_J_0015F054 << 24 | 0x808080),
                         GetEffectTex_v(language + 4));
    }
    if (D_J_0015F05C != 0) {
        DrawTexturedQuad(96, 308, 256, 128, 0, 0, 256, 128, (long)(D_J_0015F05C << 24 | 0x808080), GetEffectTex_v(5));
        DrawTexturedQuad(352, 308, 256, 128, 0, 0, 256, 128, (long)(D_J_0015F05C << 24 | 0x808080), GetEffectTex_v(6));
    }
    DoGifPaging();
    if (gFade > 0.0f) {
        if (gFade > 1.0f) {
            gFade = 1.0f;
        }
        emit_rgba_draw_packet(0, 0, 0, truncate_float_to_s32(gFade * 128.0f));
    }
    VU0_loadMicroProgram(frame_vu0_micro_program);
    flush_cache(0);
    if (g_game_mode == GAME_MODE_MESSAGE) {
        draw_freeze_message_box();
    }
    /* Each kind of object waits until it is drawn, and is then lit for the next frame. */
    VU1_syncChain(2);
    LightTfrags(tfrag_dma_block);
    PatchTfragGifs();
    VU1_syncChain(4);
    LightTies(tie_light_data);
    PatchTieGifs();
    VU1_syncChain(8);
    LightShrubs(shrub_scratchpad_copy);
    patch_shrub_gifs();
    VU1_syncChain(16);
    PatchMobyGifs();
    UpdateFog();
}
