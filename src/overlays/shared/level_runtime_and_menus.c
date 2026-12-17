/* Shared code following map: the main loop of the levels, and their map: reading it and uncovering it where the hero
   goes. Starts at 0x002465F8 (was map_002465F8.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/vector.h"
#include "structs/cutscene.h"
#include "structs/debug_menu.h"
#include "structs/map.h"
#include "structs/memcard.h"
#include "structs/moby.h"
#include "structs/menu.h"
#include "structs/music.h"
#include "structs/usage_stats.h"
#include "enums/game_mode.h"
#include "enums/item_id.h"
#include "ee_timer.h"
#include "structs/disc.h"
#include "overlays/shared/map_menu_filters.h"
#include "enums/level.h"
#include "asm_functions/executable.h"
#include "game/ui/map.h"
#include "game/ui/menu.h"
#include "game/system/stash.h"
#include "game/gameplay/missionfunc.h"
#include "overlays/shared/stash_slots.h"
#include "game/math/fastfunc.h"
#include "game/render/draw.h"
#include "callees.h"
#include "game/render/vuchain.h"
#include "game/audio/sound.h"
#include "game/ui/hud.h"
#include "core/sound/989snd.h"
#include "game/render/framebuf.h"
#include "game/system/memcard.h"
#include "game/audio/music.h"
#include "core/gs/put_draw_env.h"
#include "game/ui/pause.h"
#include "game/system/space.h"
#include "asm_functions/shared_levels.h"
#include "overlays/shared/debug_menu_and_text.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "game/gameplay/freeze.h"
#include "overlays/shared/level_gameplay_loading.h"
#include "overlays/shared/ship_mode_and_level_entry.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/vendor_screen_drawing.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/gs_packet.h"
extern char item_available[];
extern char map_coverage_pages[];

/* KEPT: the names that end in _r, with the symbol given apart. The compiler sorts the addresses by the spelling of the
   symbol, and the plain names give other registers in run_level_main_loop. */
extern char level_bss_end_r[] __asm__("D_L00_001660B0");
extern char level_bss_start_r[] __asm__("D_L00_00161F00");
extern char level_bss_unaligned_msg_r[] __asm__("D_L00_0015FD70");
extern char level_main_loop_profile_label_r[] __asm__("D_L00_0015FD78");
extern struct MusicStreamState cd_read_state_r __asm__("D_001517D0");
extern DebugMenu gDebugFreeCamLvl_r __asm__("D_L00_0016C158");
extern MenuSystem level_menu_system;
extern Hero g_hero;
extern unsigned char level_available_base_r[] __asm__("D_0013DE4B"); /* level_available + 3 */
extern unsigned char special_item_8[] __asm__("D_0013D498"); /* gSpecialItems + 8, set means what is not clear */
#define VELDIN_MUSIC_FLAG special_item_8[0]
extern unsigned char level_visit_state_r[] __asm__("D_0013DE60");
extern MoveUsage item_usage_r[] __asm__("D_00141780");
extern short cutscene_unk50 __asm__("D_L00_0016C9B0") NOT_SDA; /* cutscene_state.unk50 */
extern int memory_card_op_status MACRO_ADDR; /* memory_card_state.state */
extern int pal_mode_r __asm__("D_0015EE80") MACRO_ADDR;
extern int g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;
extern int gameplay_event_frame_count_r __asm__("D_0015EFA4") MACRO_ADDR;
extern long frm_clock_time_r __asm__("D_0015EE40") MACRO_ADDR;
extern int rendered_frame_count_r __asm__("D_L00_0015F4F8") MACRO_ADDR;
extern int level_loop_exit_requested_r __asm__("D_L00_0015F650") MACRO_ADDR;
extern int level_game_clock_paused_r __asm__("D_L00_0015F690") MACRO_ADDR;
extern float level_game_clock_paused_f __asm__("D_L00_0015F690") MACRO_ADDR;
extern int cinematic_mode_r __asm__("D_L00_0015F6A8") MACRO_ADDR;
extern int cinematic_mode_frames_r __asm__("D_L00_0015F6AC") MACRO_ADDR;
extern float cpu_frame_load_r __asm__("D_L00_0015F6B4") MACRO_ADDR;
extern int skip_frame_r __asm__("D_L00_0015F6BC") MACRO_ADDR;

extern int STUB_printf_r() __asm__("func_001E9730");

extern void initialize_level_map_archive_r(void) __asm__("func_L00_00246EC0");

/* The empty function (`jr $31; nop`) and register_audio_stream_callback have several identical copies in level 00. The
   catalogue
   names every copy after one of them, and overlay_check resolves such a name to the copy nearest the call, which
   is not the one retail calls: these aliases name the copies retail calls by their level-00 addresses. */

extern void Profile_MarkL00_end() __asm__("func_L00_001F7110");

extern void Menu_RunStateHandler_r(void) __asm__("func_00209070");

extern void draw_rotated_sprite_r(float, float, int, int, long, float, float, float) __asm__("func_00200E38");

/* The main loop of every level. Sets the level up, then runs a frame each time round, with the functions of the game
   mode, until the player flies to another planet. When the hero falls out of the level, it is set up again. */
void run_level_main_loop(void) {
    int i;
    int game_mode;
    int reload;
    int respawn;
    int one;
    int per;
    int card_state;

    /* Clears the memory of the level: 16 bytes at a time when it is aligned. */
    if (((level_bss_end_r - level_bss_start_r) & 0xF) == 0 && ((unsigned int)level_bss_start_r & 0xF) == 0) {
        FastMemZero16(level_bss_start_r, level_bss_end_r - level_bss_start_r);
    } else {
        STUB_printf_r(level_bss_unaligned_msg_r);
        for (i = 0; i < level_bss_end_r - level_bss_start_r; i++) {
            level_bss_start_r[i] = 0;
        }
    }
    init_stash();
    cinematic_mode_frames_r = 0;
    cinematic_mode_r = GAME_MODE_SPACE;
    one = 1;
    init_level_runtime_state();
    cd_read_state_r.primary.track = 0;
    load_level_archive_resources(1, 0);
    gDebugFreeCamLvl_r.run_flags = DEBUG_RUN_ALL;
    gDebugFreeCamLvl_r.television_mode = pal_mode_r;
    gDebugFreeCamLvl_r.scene = -1;
    gDebugFreeCamLvl_r.column = one;
    gDebugFreeCamLvl_r.actuator = one;
    reset_draw_config();
    initialize_level_map_archive_r();
    init_hud();
    load_misc_animations_into_stash();
    prepare_level_entry_transition();
    rendered_frame_count_r = 0;
    sce_gs_sync_v(0);
    PutDispBuffer();
    music_StartTrack(cd_read_state_r.primary.track, 1, 1024);
    /* The music waits for the end of the flight, but not on Novalis until Kerwan is open. */
    if ((g_current_level_index_r == one && level_available_base_r[0] == 0) ||
        (g_current_level_index_r == LEVEL_VELDIN1 && VELDIN_MUSIC_FLAG != 0)) {
        music_Unpause();
    } else {
        music_Pause(0);
    }
    if (level_visit_state_r[g_current_level_index_r] == 0) {
        level_visit_state_r[g_current_level_index_r] = 1;
    }
    /* The visits are counted in the table of the items: the row of the item with the number of this level. */
    if (item_usage_r[g_current_level_index_r].count < 0xFFFF) {
        item_usage_r[g_current_level_index_r].count++;
    }
    per = 600;
    if (scale_ticks(gameplay_event_frame_count_r) / per > item_usage_r[g_current_level_index_r].last_time) {
        item_usage_r[g_current_level_index_r].last_time = scale_ticks(gameplay_event_frame_count_r) / 600;
    }
    item_usage_r[g_current_level_index_r].level_mask =
        item_usage_r[g_current_level_index_r].level_mask | (1 << g_current_level_index_r) | 0x80000000;
    snd_reenable_command_flush();

    while (level_loop_exit_requested_r == 0) {
        reload = 0;
        respawn = 0;
        frm_clock_time_r += (unsigned int)EE_TIMER0_COUNT;
        EE_TIMER0_COUNT = 0;
        frame_roll_counter();
        skip_frame_r = 0;
        VU1_sendChain();
        VU1_swapChain();
        PutDrawBufferSmall();
        AA_BlurPass();
        PutDrawBufferLarge();
        snd_FlushSoundCommands();
        game_mode = cinematic_mode_r;
        switch (game_mode) {
            case GAME_MODE_DEBUG_MENU:
                UpdatePadL00();
                update_debug_menu();
                draw_debug_menu();
                break;
            case GAME_MODE_PLAY:
                UpdatePadL00();
                handle_pause_input();
                draw_debug_profiler_if_enabled();
                break;
            case GAME_MODE_MOVIE:
                play_queued_movie();
                break;
            case GAME_MODE_CUTSCENE:
                UpdatePadL00();
                update_cutscene_playback();
                prepare_debug_profiler_render();
                break;
            case GAME_MODE_MENU:
                UpdatePadL00();
                update_pause_menu();
                draw_page_contents();
                break;
            case GAME_MODE_MESSAGE:
                UpdatePadL00();
                update_mode_freeze();
                draw_dialog_background_and_text();
                break;
            case GAME_MODE_VENDOR:
                UpdatePadL00();
                update_vendor_menu();
                draw_vendor_screen();
                break;
            case GAME_MODE_SPACE:
                UpdatePadL00();
                update_resident_gameplay_state();
                dispatch_game_state_update();
                break;
            case GAME_MODE_SLIDESHOW:
                UpdatePadL00();
                update_slideshow();
                draw_framebuffer_with_timed_text();
                break;
        }
        if (cinematic_mode_r != game_mode) {
            cinematic_mode_frames_r = 0;
        } else {
            cinematic_mode_frames_r = cinematic_mode_frames_r + 1;
        }
        if (skip_frame_r != 0) {
            VU1_syncChain(1);
            VU1_initChain();
            continue;
        }
        memcard_update_state();
        Menu_RunStateHandler_r();
        /* The states of a running job on the card: shows an icon that turns. */
        card_state = memory_card_op_status;
        if ((unsigned int)(card_state - 3) < 4 || card_state == 9 || card_state == 10 || card_state == 11 ||
            card_state == 12 || card_state == 15 || card_state == 16 || card_state == 17 || card_state == 18 ||
            card_state == 19 || card_state == 20) {
            if (level_menu_system.card_icon_hidden == 0) {
                int turn_frames = 55;
                float size;
                float angle;
                int frame;

                SetupGifPaging(0);
                size = 272.0f;
                VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_ALWAYS);
                frame = GetIconFrame(HUD_ICON_CONTINUE, 0);
                draw_hud_sprite(frame, 50, 300, 64, 64, 128);
                angle = (float)(rendered_frame_count_r % turn_frames) * -DEG(360) / (float)turn_frames;
                draw_rotated_sprite_r(1312.0f, 5312.0f, 64, 64, GetFrameTex(GetIconFrame(HUD_ICON_CONTINUE, 1)), size,
                                      size, angle);
                DoGifPaging();
            }
        }
        level_menu_system.card_icon_hidden = 0;
        flush_debug_text_queue();
        Profile_MarkL00_b(level_main_loop_profile_label_r, 16);
        Profile_MarkL00_c(level_main_loop_profile_label_r, 16);
        VU1_syncChain(1);
        {
            cpu_frame_load_r =
                IntToFloat(EE_TIMER0_COUNT) / (pal_mode_r != 0 ? (float)FRAME_TICKS_50HZ : (float)FRAME_TICKS_60HZ);
        }
        if (cinematic_mode_r == GAME_MODE_PLAY && gDebugFreeCamLvl_r.profiler_mode != 0) {
            Profile_MarkL00_end();
        }
        if (g_hero.fall_fade_pending == 0) {
            int now = cinematic_mode_r;

            if (now == GAME_MODE_PLAY || now == GAME_MODE_CUTSCENE) {
                int frame_ticks = FRAME_TICKS_60HZ;

                if (pal_mode_r != 0) {
                    frame_ticks = FRAME_TICKS_50HZ;
                }
                /* The frame took too long: runs the game once more without drawing, to keep its speed. */
                if (frame_ticks < EE_TIMER0_COUNT) {
                    if (now == GAME_MODE_PLAY) {
                        UpdatePadL00();
                        handle_pause_input();
                    } else if (now == GAME_MODE_CUTSCENE && cutscene_unk50 == 0) {
                        UpdatePadL00();
                        update_cutscene_playback();
                    }
                }
                sce_gs_sync_v(0);
                rendered_frame_count_r = rendered_frame_count_r + 1;
                tick_space_transition();
                level_game_clock_paused_r = 0;
            } else {
                sce_gs_sync_v(0);
                rendered_frame_count_r = rendered_frame_count_r + 1;
                tick_space_transition();
                level_game_clock_paused_f = 0.0f;
            }
        }
        ResetGsRegistersPr();
        if (cinematic_mode_r == GAME_MODE_PLAY && g_hero.fall_fade_pending != 0) {
            reload = 1;
            respawn = 1;
        }
        if (reload != 0) {
            VU1_initChain();
            snd_reset_state_and_flush_commands();
            snd_FlushSoundCommands();
            sound_StopAllSounds();
            music_Stop();
            load_level_archive_resources(0, respawn);
            cinematic_mode_r = GAME_MODE_PLAY;
            music_StartTrack(cd_read_state_r.primary.track, 1, 1024);
            init_hud();
        }
        per = 600;
        if (scale_ticks(gameplay_event_frame_count_r) / per > item_usage_r[g_current_level_index_r].last_time) {
            item_usage_r[g_current_level_index_r].last_time = scale_ticks(gameplay_event_frame_count_r) / 600;
        }
    }
    DoSpaceTransition();
}
extern struct DiscTable disc_table;

extern MapState map_menu_state;
extern int map_parameter_pair_defaults[]; /* pan_x and pan_y of each map */
extern MapPoints map_points[];
extern MapScale map_coefficients[];
extern char render_archive_source_file[];
extern int *lvl_load_scratch_buffer[];
extern char map_archive_stash_tag[];
extern unsigned char l00_map_outside_circle_mask[]; /* map_menu_state.outside_circle */

/* A packed map is read to this place behind the memory that it is unpacked to. */
#define UNPACKED_MAP_SIZE 0x9A800
#define PACKED_MAP_SIZE 0x48000
/* The packed map of the current level stays in IOP memory, with this much room. */
#define STASHED_MAP_SIZE 0x4800

/* Starts the maps of a level: where each map is on the screen, how to get from a place to the map, and from the disc
   the map of this level: the parts that tell which points it shows, and what the save knows of them. */
void initialize_level_map_archive(void) {
    int i, j;
    MapState *maps;
    int *q;
    int level;
    DiscFile *file;
    int *data;
    int n, len;
    int heap_tag, codes_size, mask_size, packed_size;
    int *archive, *archive_base;
    unsigned char *mask, *saved;
    int x, y, memory;
    float radius_squared;
    unsigned char *items;

    map_menu_state.unk10 = 1;
    {
        int i;
        for (i = 0; i < MAP_COUNT; i++) {
            map_menu_state.pan_x[i] = map_parameter_pair_defaults[i * 2];
            map_menu_state.zoom[i] = 0.65f;
            map_menu_state.pan_y[i] = map_parameter_pair_defaults[i * 2 + 1];
        }
    }
    level = g_current_level_index_r;
    map_menu_state.stash_address = -1;
    map_menu_state.level = level >= LEVEL_COUNT ? 0 : level;
    {
        int i;
        for (i = 0; i < LEVEL_COUNT; i++) {
            float x0 = map_points[i].x0, y0 = map_points[i].y0, x1 = map_points[i].x1, y1 = map_points[i].y1;
            float u0 = map_points[i].u0, v0 = map_points[i].v0, u1 = map_points[i].u1, v1 = map_points[i].v1;
            float x_scale = (u0 - u1) / (x0 - x1);
            float y_scale = (v0 - v1) / (y0 - y1);
            map_coefficients[i].x_scale = x_scale;
            map_coefficients[i].y_scale = y_scale;
            map_coefficients[i].x_start = u0 - x_scale * x0;
            map_coefficients[i].y_start = v0 - y_scale * y0;
        }
    }
    items = item_available;
    if (items[ITEM_MAP_O_MATIC] != 0) {
        map_menu_state.stash_has_secrets = 1;
        file = &disc_table.level_maps_with_secrets[map_menu_state.level];
    } else {
        map_menu_state.stash_has_secrets = 0;
        file = &disc_table.level_maps[map_menu_state.level];
    }
    if (file->size != 0) {
        maps = &map_menu_state;
        maps->has_map = 1;
        heap_tag = (int)render_archive_source_file;
        archive_base = lvl_load_scratch_buffer[0];
        archive = (int *)((int)archive_base + UNPACKED_MAP_SIZE);
        packed_size = file->size << 7;
        Load(archive, file->sector, file->size);
        maps->stash_address = Stash_SendData((int)archive, packed_size, STASHED_MAP_SIZE, (int)map_archive_stash_tag);
        maps->stash_size = packed_size;
        fast_decompress((int)archive, (int)archive_base);
        /* a MapHdr: the first two parts of it are kept */
        archive = archive_base;
        codes_size = archive[1] - archive[0];
        maps->mask_codes = Hud_HeapAlloc(codes_size, 0, (char *)heap_tag, 731);
        FastMemCopy(maps->mask_codes, (char *)archive + archive[0], codes_size);
        maps->mask_codes += 8;
        maps->mask_ends = (s16 *)maps->mask_codes;
        mask_size = archive[2] - archive[1];
        maps->shown_mask = (s32)Hud_HeapAlloc(mask_size, 0, (char *)heap_tag, 748);
        FastMemCopy((void *)maps->shown_mask, (char *)archive + archive[1], mask_size);
        maps->square_points = Hud_HeapAlloc(MAP_SQUARE_COUNT * 512, 0, (char *)heap_tag, 755);
        for (i = 0; i < MAP_SQUARE_COUNT; i++) {
            map_menu_state.squares[i].cell = -1;
            map_menu_state.squares[i].last_used = -1;
            map_menu_state.squares[i].points = map_menu_state.square_points + i * 512;
        }
        memory = Hud_HeapAlloc(512 * 512 / 8, 0, render_archive_source_file, 764);
        saved = map_coverage_pages + map_menu_state.level * 2048;
        map_menu_state.hidden = memory;
        if (saved[0] != 0) {
            load_map_chunk(map_menu_state.hidden, saved, map_menu_state.shown_mask);
        } else {
            decode_map_mask((int *)map_menu_state.hidden, map_menu_state.mask_codes, map_menu_state.mask_ends);
        }
        radius_squared = 256.0f;
        for (y = 0; y < 32; y++) {
            for (x = 0; x < 32; x++) {
                if ((15.5f - (float)x) * (15.5f - (float)x) + (15.5f - (float)y) * (15.5f - (float)y) >
                    radius_squared) {
                    l00_map_outside_circle_mask[x / 8 + y * 4] |= 1 << (x - (x / 8) * 8);
                }
            }
        }
    } else {
        map_menu_state.mask_codes = 0;
        map_menu_state.square_points = 0;
        map_menu_state.hidden = 0;
        map_menu_state.mask_ends = 0;
        map_menu_state.has_map = 0;
    }
}

extern s32 g_current_level_index MACRO_ADDR;
extern u8 gHaveMapOMatic NOT_SDA;
void Profile_Mark_v(void) __asm__("func_001E9768");

void start_audio_stream_read(s32, s32, s32);
void update_audio_stream_until_idle(s32);

/* Gives the map its memory when the pause menu opens, and puts the packed map of this level in the second slot. It
   comes from IOP memory, or from the disc when the hero got the Map-O-Matic on this visit.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/rendering/00245c28.c, FUN_L00_002468b8. */
void initialize_render_archive_transfer(void) {
    s32 memory;
    s32 memory2;
    s32 packed_map;
    s32 bytes;
    s32 level;
    MapState *maps = &map_menu_state;

    Profile_Mark_v();
    update_map_icons(maps->level, 1);
    memory = level_menu_system.unkFC;
    memory2 = level_menu_system.unk100;
    packed_map = memory + UNPACKED_MAP_SIZE;
    level_menu_system.unkFC = packed_map + PACKED_MAP_SIZE;
    map_menu_state.hdr = (MapHdr *)memory;
    map_menu_state.slot[0] = 0;
    map_menu_state.slot[1] = packed_map;
    map_menu_state.slot[2] = memory2;
    level_menu_system.unk100 = memory2 + PACKED_MAP_SIZE;
    maps->slot[3] = 0;
    maps->slot[4] = 0;
    maps->slot_id[0] = -1;
    maps->slot_id[1] = -1;
    maps->slot_id[2] = -1;
    maps->slot_id[3] = -1;
    maps->slot_id[4] = -1;
    maps->filling_slot = -1;
    if (maps->stash_address != -1) {
        if (maps->stash_has_secrets == 0 && gHaveMapOMatic != 0) {
            level = maps->level;
            bytes = disc_table.level_maps_with_secrets[level].size << 7;
            start_audio_stream_read(packed_map, disc_table.level_maps_with_secrets[level].sector,
                                    disc_table.level_maps_with_secrets[level].size);
            update_audio_stream_until_idle(1);
            maps->stash_has_secrets = 1;
            maps->stash_size = bytes;
            send_dma_to_stash_slot(maps->slot[1], maps->stash_address, 0, bytes);
            maps->slot_id[1] = g_current_level_index + MAP_WITH_SECRETS;
            maps->slot_size[1] = bytes;
            maps->available = 1;
            maps->loaded = -2;
            return;
        }
        if (map_menu_state.stash_address != -1) {
            map_menu_state.slot_size[1] = map_menu_state.stash_size;
            stash_receive_data(map_menu_state.slot[1], map_menu_state.stash_address, 0, map_menu_state.stash_size, 0);
            map_menu_state.slot_id[1] =
                gHaveMapOMatic != 0 ? g_current_level_index + MAP_WITH_SECRETS : g_current_level_index;
            map_menu_state.available = 1;
            map_menu_state.loaded = -2;
            return;
        }
    }
    map_menu_state.available = 0;
}

extern int map_menu_state_key_slots[]; /* map_menu_state.slot */

/* Returns the first map slot with memory but no map in it, or the last one when from_end is set; -1 when there is
   none. */
int Map_FindUnsetKeySlot(int from_end) {
    int i = 0;
    int *slots = map_menu_state_key_slots;
    int *ids = slots + MAP_SLOT_COUNT;
    do {
        int slot = from_end ? MAP_SLOT_COUNT - 1 - i : i;
        if (slots[slot] && ids[slot] == -1)
            return slot;
        ++i;
    } while (i < MAP_SLOT_COUNT);
    return -1;
}
INCLUDE_ASM("asm/overlays", func_L00_002474C4);

/* Returns the used map slot that holds map id, or -1. */
int FindMapSlotById(int id) {
    int i;
    for (i = 0; i < MAP_SLOT_COUNT; i++) {
        if (map_menu_state.slot[i] != 0 && map_menu_state.slot_id[i] == id) {
            return i;
        }
    }
    return -1;
}
INCLUDE_ASM("asm/overlays", func_L00_00247650);

extern int *selection_values MACRO_ADDR; /* the planets that the hero can go to; 0 ends the list */

/* Returns where a planet is in the list of the planets, or -1. */
int FindIdInList(int planet) {
    int *list = selection_values;
    int *entry = list;
    int i;

    for (i = 0; *entry != 0 && i < 20; i++, entry++) {
        if (list[i] == planet) {
            return i;
        }
    }
    return -1;
}
INCLUDE_ASM("asm/overlays", func_L00_002477D0);

/* The arguments come in this order in retail's calls; the filters themselves take px and py first. */
typedef s32 (*MapFilterCallback)(f32 x, f32 y, f32 z, s32 px, s32 py);

extern s32 map_menu_cache_active NOT_SDA; /* map_menu_state.has_map */
extern s32 rotated_map_transform_enabled SDATA(rotated_map_transform_enabled);
extern MapFilter map_filter_range_table[LEVEL_COUNT][MAP_FILTER_COUNT] NOT_SDA;
extern MapFilterCallback map_filter_callback_table[LEVEL_COUNT][8] NOT_SDA;
extern s32 map_filter_unlocked_flags[] NOT_SDA; /* map_menu_state.filter_flags */

/* Uncovers the map in a circle of 16 points round a place. First it finds out which kinds of points may be uncovered
   now; kind 0 always. */
void reveal_map_around_position(f32 *position) {
    s32 allowed[MAP_FILTER_COUNT];
    f32 u;
    f32 v;
    s32 px;
    s32 py;
    s32 in_water;
    s32 level;
    s32 grinding;
    s32 in_mode_16;
    s32 i;
    s32 flag;
    u32 flags;
    MapFilterCallback callback;
    s32 y_min;
    s32 column;
    s32 row_start;
    s32 row_end;
    s32 column_start;
    s32 column_end;
    s32 row;

    if (map_menu_cache_active == 0) {
        return;
    }
    if (rotated_map_transform_enabled != 0) {
        map_world_to_uv(position[0], position[1], &u, &v, g_current_level_index + 100);
    } else {
        map_world_to_uv(position[0], position[1], &u, &v, g_current_level_index);
    }
    px = (s32)(u * 512.0f) + 1;
    py = (s32)(v * 512.0f) + 1;
    if (px < 0 || py < 0 || px >= 512 || py >= 512) {
        return;
    }

    level = g_current_level_index;
    if (level < 0) {
        level = 0;
    }
    if (level >= LEVEL_COUNT) {
        level = 0;
    }
    in_water = 0;
    if (g_hero.state.control_mode == HERO_MODE_SWIM || g_hero.state.control_mode == HERO_MODE_WATER_SURFACE ||
        g_hero.base_condition == 1) {
        in_water = 1;
    }
    in_mode_16 = g_hero.state.control_mode == 16;
    grinding = g_hero.state.control_mode == HERO_MODE_GRIND;
    y_min = py - 16;

    for (i = 0; i < MAP_FILTER_COUNT; i++) {
        allowed[i] = 1;
        if (i <= 0) {
            continue;
        }
        if (map_filter_range_table[level][i].lower != map_filter_range_table[level][i].upper) {
            f32 height = ((Moby *)g_hero.moby)->pos.z;
            if (map_filter_range_table[level][i].lower > height || height > map_filter_range_table[level][i].upper) {
                allowed[i] = 0;
                continue;
            }
        }
        flag = map_filter_range_table[level][i].flag;
        flags = map_filter_range_table[level][i].flags;
        if (flags == 0) {
            continue;
        }
        if ((flags & MAP_FILTER_IN_WATER) && !in_water) {
            allowed[i] = 0;
            continue;
        }
        if ((flags & MAP_FILTER_NOT_IN_WATER) && in_water) {
            allowed[i] = 0;
            continue;
        }
        if ((flags & MAP_FILTER_MODE_16) && !in_mode_16) {
            allowed[i] = 0;
            continue;
        }
        if ((flags & MAP_FILTER_NOT_MODE_16) && in_mode_16) {
            allowed[i] = 0;
            continue;
        }
        if ((flags & MAP_FILTER_GRIND) && !grinding) {
            allowed[i] = 0;
            continue;
        }
        if ((flags & MAP_FILTER_NOT_GRIND) && grinding) {
            allowed[i] = 0;
            continue;
        }
        if ((flags & MAP_FILTER_MAGNET) && !g_hero.magnet_mode) {
            allowed[i] = 0;
            continue;
        }
        if ((flags & MAP_FILTER_FLAG) && !map_filter_unlocked_flags[flag]) {
            allowed[i] = 0;
            continue;
        }
        if (flags & MAP_FILTER_CALLBACK_0) {
            callback = map_filter_callback_table[g_current_level_index][0];
            if (callback != 0 && !callback(position[0], position[1], position[2], px, py)) {
                allowed[i] = 0;
                continue;
            }
        }
        if (flags & MAP_FILTER_CALLBACK_1) {
            callback = map_filter_callback_table[g_current_level_index][1];
            if (callback != 0 && !callback(position[0], position[1], position[2], px, py)) {
                allowed[i] = 0;
                continue;
            }
        }
        if (flags & MAP_FILTER_CALLBACK_2) {
            callback = map_filter_callback_table[g_current_level_index][2];
            if (callback != 0 && !callback(position[0], position[1], position[2], px, py)) {
                allowed[i] = 0;
                continue;
            }
        }
        if (flags & MAP_FILTER_CALLBACK_3) {
            callback = map_filter_callback_table[g_current_level_index][3];
            if (callback != 0 && !callback(position[0], position[1], position[2], px, py)) {
                allowed[i] = 0;
                continue;
            }
        }
        if (flags & MAP_FILTER_CALLBACK_4) {
            callback = map_filter_callback_table[g_current_level_index][4];
            if (callback != 0 && !callback(position[0], position[1], position[2], px, py)) {
                allowed[i] = 0;
                continue;
            }
        }
        if (flags & MAP_FILTER_CALLBACK_5) {
            callback = map_filter_callback_table[g_current_level_index][5];
            if (callback != 0 && !callback(position[0], position[1], position[2], px, py)) {
                allowed[i] = 0;
                continue;
            }
        }
        if (flags & MAP_FILTER_CALLBACK_6) {
            callback = map_filter_callback_table[g_current_level_index][6];
            if (callback != 0 && !callback(position[0], position[1], position[2], px, py)) {
                allowed[i] = 0;
                continue;
            }
        }
        if (flags & MAP_FILTER_CALLBACK_7) {
            callback = map_filter_callback_table[g_current_level_index][7];
            if (callback != 0 && !callback(position[0], position[1], position[2], px, py)) {
                allowed[i] = 0;
                continue;
            }
        }
    }

    row_start = y_min < 0 ? 0 : y_min;
    row_end = py + 16 > 511 ? 511 : py + 16;
    column_start = px - 16 < 0 ? 0 : px - 16;
    column_end = px + 16 > 511 ? 511 : px + 16;
    for (row = row_start; row < row_end; row++) {
        s32 circle_row = row - py + 16;
        s32 cell_row = (row >> 5) * 16;
        s32 points_row = row & 31;

        points_row *= 16;

        for (column = column_start; column < column_end; column++) {
            u8 *hidden = map_menu_state.hidden + row * 64 + column / 8;
            s32 bit;
            s32 circle_column;

            if (*hidden == 0) {
                continue;
            }
            bit = 1 << (column & 7);
            if (!(*hidden & bit)) {
                continue;
            }
            circle_column = column - px + 16;
            if ((map_menu_state.outside_circle[circle_row][circle_column / 8] >> (circle_column % 8)) & 1) {
                continue;
            }
            {
                u8 points;
                u8 kind;
                ensure_menu_cache_entry((column >> 5) + cell_row);
                /* ensure_menu_cache_entry moves the square to the front; two points in each byte */
                points = *(map_menu_state.squares[0].points + ((column & 31) >> 1) + points_row);
                kind = (column & 1) ? points >> 4 : points & 15;
                if (allowed[kind] != 0) {
                    *hidden &= ~bit;
                }
            }
        }
    }
}
