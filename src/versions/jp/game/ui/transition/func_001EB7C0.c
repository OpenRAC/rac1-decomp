#include "versions/jp.h"
extern s32 intro_overlay_alpha_jp MACRO_ADDR;
extern s32 language_intro_overlay_alpha_jp MACRO_ADDR;
extern s32 intro_lower_pictures_alpha_jp MACRO_ADDR;
extern s64 intro_overlay_tex0_jp SDATA(D_J_0015F048);
/* The JP version. The shared one, in src/game/ui/transition.c, says what it does. */
void Transition_DefaultDraw(void) {
    s32 language;

    if (level_sky_effect_data == 0 || level_sky_effect_data->is_new != 0) {
        clear_large_picture();
    }
    FastMemSet(occl_visibility, -1, 128);
    Transition_UpdateMovieCamera();
    update_camera_view_matrices();
    free_moby_blend_slots();
    ResetGsRegisters();
    loaded_vu1_program = -1;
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
        draw_title_menu_pages();
    } else {
        DrawMobys();
    }
    append_dma_tag(0x02080000);
    SetupGifPaging(0);
    vu1_gs_regs_alt();
    if (draw_callback_count != 0) {
        run_draw_callbacks();
    }
    vu1_gs_regs_alt();
    if (transition_draw_particles[0] != 0) {
        VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_EDGE);
        vu1_gs_regs_alt();
        flush_cache(0);
        PartProc();
        loaded_vu1_program = 8;
    }
    AA_BlurPass();
    ResetGsRegisters();
    if (intro_overlay_alpha_jp != 0) {
        DrawTexturedQuad(236, 16, 256, 128, 0, 0, 256, 128, (long)(intro_overlay_alpha_jp << 24 | 0x808080),
                         intro_overlay_tex0_jp);
    }
    if (language_intro_overlay_alpha_jp != 0) {
        language = g_game_language - 1;
        if (language < 0) {
            language = 0;
        }
        DrawTexturedQuad(234, 100, 256, 128, 0, 0, 256, 128, (long)(language_intro_overlay_alpha_jp << 24 | 0x808080),
                         GetEffectTex64(language + 4));
    }
    if (intro_lower_pictures_alpha_jp != 0) {
        DrawTexturedQuad(96, 308, 256, 128, 0, 0, 256, 128, (long)(intro_lower_pictures_alpha_jp << 24 | 0x808080),
                         GetEffectTex64(5));
        DrawTexturedQuad(352, 308, 256, 128, 0, 0, 256, 128, (long)(intro_lower_pictures_alpha_jp << 24 | 0x808080),
                         GetEffectTex64(6));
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
