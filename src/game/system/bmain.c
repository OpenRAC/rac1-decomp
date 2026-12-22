/*
 * The start of the game. startlevel is what main (src/core/startup/boot.c) runs first: it sets everything up, warns
 * about the memory card, plays the intro and shows the title screen. After it, main runs the program of a level,
 * and each level brings the next one. See docs/game/system.md.
 *
 * bmain.cpp in the original source; text 0x1E9808-0x1E9E70. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/voice.h"
#include "enums/game_mode.h"
#include "structs/draw.h"
#include "structs/memcard.h"
#include "structs/movie.h"
#include "structs/disc.h"
#include "structs/pad.h"
#include "structs/misc.h"
#include "core/startup/permcb.h"
#include "game/system/memcard.h"
#include "game/audio/music.h"
#include "game/audio/sound.h"
#include "asm_functions/executable.h"
#include "game/render/draw.h"
#include "game/render/vuchain.h"
#include "game/ui/hud.h"
#include "game/system/stub.h"
#include "core/sound/989snd.h"
#include "game/render/framebuf.h"
#include "core/gs/put_draw_env.h"
#include "core/cdvd/callbacks.h"
#include "core/gs/vif1_gif_reset.h"
#include "game/system/space.h"
#include "core/gs/dma_and_sync_v.h"
#include "core/gs/gparam.h"
#include "game/movie/movie.h"
#include "game/ui/transition.h"
#include "game/system/initonce.h"
#include "game/gameplay/actuator.h"
#include "game/system/pad.h"
#include "structs/gs_packet.h"
#include "structs/level_memory.h"
#include "structs/space_flight.h"

extern int pal_mode MACRO_ADDR;
extern int decode_mode MACRO_ADDR;
extern int g_game_mode MACRO_ADDR;
extern int depth_buffer_address MACRO_ADDR;
extern DiscTable disc_table;
extern char voice_pool[];
extern char memory_card_state[];
extern char level_resource_buffers[];

/* Plays a film: the title screen shows films 1 to 3 in turn when nobody presses a button for 25 seconds. The name
   is wrong, no level starts here. There is a version for 50 Hz and one for 60 Hz. It lets a job on the memory card
   end first, and the film uses the memory behind the title's own. */
void play_title_movie(int level) {
    int size;
    int sector;
    int memory;

    if (level < 0) {
        return;
    }
    if (pal_mode != 0) {
        sector = disc_table.start_movies_alt[level].sector;
        size = disc_table.start_movies_alt[level].size;
    } else {
        sector = disc_table.start_movies[level].sector;
        size = disc_table.start_movies[level].size;
    }
    decode_mode = MOVIE_ANY_BUTTON;
    ((SoundVoices *)voice_pool)->reverb_commands |= REVERB_OFF;
    flush_cache(0);
    sound_StopAllSounds();
    music_Stop();
    FadeToBlack(scale_game_frame_count(12));
    g_game_mode = GAME_MODE_MOVIE;
    flush_cache(0);
    sound_StopAllSounds();
    music_Stop();
    snd_StreamSafeCdSync(0);
    for (;;) {
        struct MemoryCardState *card = (struct MemoryCardState *)memory_card_state;
        if (card->state < CARD_FORMAT && card->job < 0) {
            break;
        }
        memcard_update_state();
    }
    {
        LevelMemory *g = (LevelMemory *)level_resource_buffers;
        memory = g->end;
    }
    play_mpeg_movie(sector, size, memory + 0x100000, memory + 0x400000, 0);
    sce_cd_sync(0);
    sce_gs_sync_v(0);
    wait_for_graphics_pipeline_idle(0, 0);
    sceGsSyncVCallback(vsync_callback);
    Hud_sendTexture(0x1000000, depth_buffer_address, GS_PIXELS_8H, 6, 6, 1);
    decode_mode = MOVIE_START_BUTTON;
    FadeToBlack(4);
    g_game_mode = GAME_MODE_PLAY;
    ((SoundVoices *)voice_pool)->reverb_commands |= REVERB_ON;
}

extern s32 g_game_language MACRO_ADDR;

extern s32 boot_level_active MACRO_ADDR;
extern u8 menu_state_frame_count[];
extern u8 startlevel_clear_end[];
extern s32 game_frame_counter MACRO_ADDR;
extern s32 g_game_mode_r __asm__("D_0015F6E8") MACRO_ADDR;
extern s32 startlevel_code_addr MACRO_ADDR;
extern s32 decode_mode_r __asm__("D_0015EFD8") MACRO_ADDR;
extern s32 pal_mode_r __asm__("D_0015EE80") MACRO_ADDR;
extern s32 g_current_level_index MACRO_ADDR;
extern u8 image_end_round_16k[];
extern struct PadState g_controller_state;
extern DiscFile intro_movie_disc_entry_ntsc; /* DiscTable.intro_movie */
extern DiscFile intro_movie_disc_entry_pal;
extern char str_loading_sound_bank[];
extern VoiceDefinition startlevel_sound_defs[];
extern VoiceDefinition menu_panel_sound_defs[];
extern VoiceDefinition *level_sound_defs MACRO_ADDR;
extern s32 level_sound_def_count MACRO_ADDR;
extern u8 requested_video_mode[] MACRO_ADDR;
extern s32 space_load_level MACRO_ADDR;
extern u8 level_render_state[];

extern void SetBackgroundColor_r(s32, u64, u64) __asm__("func_001FB448");

extern void Movie_Play_r(s32, s32, s32, s32, s32) __asm__("func_0023B670");

extern s32 sceGsResetPath_r(void) __asm__("func_001207B8");
extern void sceGsResetGraph_r(s16, s16, s16, s16) __asm__("func_00121B78");

#define ALIGN64(address) (((address) + 63) & ~63)
#define MOVIE_PICTURES_SIZE 0x2C0000 /* room for the pictures of a movie; its MovieState comes behind them */

/* The whole start of the game: sets everything up, plays the intro film, loads the sounds of the menus, runs the title
   screen (transition_do_transition), and flies to the level that was chosen there. When there is no memory card, or not
   enough room on it, a picture says so until the card is right or a button is pressed. Then it returns to main.
   The order in which the sounds get their bank matters for the match.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/textbin/world/startlevel.c, startlevel. */
void startlevel(void) {
    BootArchive *archive;
    FilePart *pictures;
    s32 i;
    s32 check;
    s32 last_check;
    s32 frames;
    s32 memory;
    s32 bank;
    s32 fade;
    u8 *p;

    boot_level_active = 1;
    InitOnce();
    reset_gs_texture_allocation();
    for (i = 0; i < startlevel_clear_end - menu_state_frame_count; i++) {
        menu_state_frame_count[i] = 0;
    }
    last_check = CARD_CHECK_OK;
    frames = 0;
    fade = 128;
    VU1_initChain();
    DMAC_VIF1_Enable();
    reset_draw_config();
    game_frame_counter = 0;
    sce_gs_sync_v(0);
    g_game_mode_r = GAME_MODE_PLAY;
    ResetGsRegisters();
    ResetGsRegistersPr();
    PutDispBuffer();
    SetBackgroundColor_r(0, 0, 0);
    archive = (BootArchive *)(MEMORY_START(image_end_round_16k) + BOOT_ARCHIVE_OFFSET);
    VU1_initChain();
    while ((check = check_memory_card_at_start()) != CARD_CHECK_OK &&
           (frames < 11 || g_controller_state.pressed == 0)) {
        if (check != last_check) {
            if (check == CARD_CHECK_NO_CARD) {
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
        VU1_syncChain(CHAIN_END);
        sce_gs_sync_v(0);
        last_check = check;
        fade -= 16;
        UpdatePad();
        frames++;
    }
    if (last_check != CARD_CHECK_OK) {
        FadeToBlack(8);
    }
    decode_mode_r = MOVIE_NO_SKIP;
    memory = archive->iop_modules[0].offset + (s32)archive;
    startlevel_code_addr = memory;
    if (pal_mode_r == 0) {
        Movie_Play_r(intro_movie_disc_entry_ntsc.sector, intro_movie_disc_entry_ntsc.size, ALIGN64(memory),
                     ALIGN64(memory + MOVIE_PICTURES_SIZE), 0);
    } else {
        Movie_Play_r(intro_movie_disc_entry_pal.sector, intro_movie_disc_entry_pal.size, ALIGN64(memory),
                     ALIGN64(memory + MOVIE_PICTURES_SIZE), 0);
    }
    decode_mode_r = MOVIE_START_BUTTON;
    FadeToBlack(scale_game_frame_count(12));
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
    VU1_syncChain(CHAIN_END);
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
    /* The title set g_current_level_index to the level to start in. */
    p = level_render_state;
    space_load_level = g_current_level_index;
    ((SpaceFlight *)p)->from_title = 1;
    g_current_level_index = -1;
    DoSpaceTransition();
}
