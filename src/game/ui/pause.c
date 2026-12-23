/*
 * The menu: its pages, the screens on them, and what each screen shows and does. The executable uses this file for
 * the menu of the title screen. In a level the frame of the menu is in src/overlays/shared/pause_menu.c, but it
 * runs the same screens.
 *
 * A page (MenuPage) has up to 14 panels that hang in front of the camera, and a screen (MenuScreen) on each. A
 * screen has a function each to open, update, draw and close it; most of this file is those functions, in groups:
 * lists of texts, grids of items, the map and the missions, sound and options, pictures from the disc, the credits,
 * the memory card, Ratchet and his gear, and the helper who talks to the player.
 *
 * After the menu come a few functions that start a new game or save one, and the drawing of the shadows as volumes.
 * See docs/game/ui.md.
 *
 * pause.cpp in the original source; text 0x219C08-0x228A58. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 *
 * In this file, in order:
 *   Opening, closing and updating the menu: reset_active_camera_position_and_basis
 *   Lists of texts and icons: update_menu_icon_list
 *   Grids of items: choosing: enter_menu_item_grid
 *   Map and missions: buttons: leave_map_screen
 *   Quick select: buttons, and what some other screens do when they open: update_menu_item_slots
 *   Sound: set_pause_sound_volume
 *   Help messages: build_help_history_list
 *   Lists and grids: drawing: draw_menu_text_list
 *   The main page: enter_menu_main_page
 *   Items that turn round, and their ammo: enter_item_preview
 *   The question to quit: update_quit_question
 *   Gold bolts: create_rotating_preview_moby
 *   Ammo, map and missions: drawing: draw_selected_item_ammo
 *   Pictures from the disc: update_menu_stream_image
 *   Quick select: drawing: draw_menu_item_slots
 *   Options and cheats: update_menu_option_list
 *   Help about weapons and gadgets: build_weapon_help_list
 *   Planets: enter_menu_planet_list
 *   Questions about the memory card: enter_menu_prompt
 *   Movies and skill points: enter_menu_movie_list
 *   The end of the game, and the credits: update_menu_game_won
 *   Lists of saves: draw_selected_save_place
 *   Glass over a panel: draw_menu_panel_glass
 *   Ratchet and his gear: enter_menu_ratchet
 *   The one who talks to the player: HelperMobyMenu_Init
 *   Buffers for data from the disc: initialize_menu_stream_buffers
 *   Animations of Ratchet: update_preview_animation_and_attachments
 *   Saving, new game and challenge mode: prepare_save_game
 *   Shadows: set_shadow_light_direction
 */
#include "common.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/data/game_ui_pause.h"
#include "structs/disc.h"
#include "structs/camera.h"
#include "structs/hero.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/pad.h"
#include "structs/moby.h"
#include "structs/moby_anim.h"
#include "structs/misc.h"
#include "structs/freeze_screen.h"
#include "structs/menu.h"
#include "structs/memcard.h"
#include "core/cdvd/read.h"
#include "core/mpeg/ipu.h"
#include "game/render/draw.h"
#include "game/gameplay/freeze.h"
#include "game/system/memcard.h"
#include "game/ui/menu.h"
#include "game/moby/mobyfunc.h"
#include "game/moby/mobyutil.h"
#include "game/ui/pause.h"
#include "game/audio/stream.h"
#include "core/sound/989snd.h"
#include "data/executable.h"
#include "game/ui/hud.h"
#include "game/system/loaders.h"
#include "game/audio/music.h"
#include "game/system/space.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "game/audio/sound.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "game/ui/help.h"
#include "core/libc/sprintf.h"
#include "core/gs/put_draw_env.h"
#include "game/system/update.h"
#include "game/system/stash.h"
#include "game/gameplay/missionfunc.h"
#include "structs/hud.h"
#include "structs/item_info.h"
#include "structs/font_window.h"
#include "structs/music.h"
#include "structs/voice.h"
#include "structs/display.h"
#include "enums/special_item.h"
#include "structs/usage_stats.h"
#include "enums/game_mode.h"
#include "structs/level_memory.h"
#include "enums/hud_icon.h"
#include "structs/map.h"
#include "structs/draw.h"
#include "structs/gs.h"
#include "structs/gs_packet.h"
#include "structs/world_quad.h"
#include "enums/card_menu.h"

/* The menu uses the memory card only when it had nothing to do for so many updates. */
#define CARD_QUIET_TIME 11

extern SoundVoices voice_pool;
extern DiscTable disc_table;
extern int g_game_language MACRO_ADDR;
extern int pal_mode MACRO_ADDR;
extern int selected_level_index;
extern Moby *panel_slots[];
extern struct MusicStreamState cd_read_state;
extern PadState g_controller_state;
extern MemoryCardState memory_card_state;
extern short screen_globals_base[];
extern int challenge_mode_count MACRO_ADDR;
extern int requested_video_mode MACRO_ADDR;
extern int quick_select_items[];
extern int gBolts MACRO_ADDR;
extern u8 small_font_metrics[];
extern u8 normal_font_metrics[];
extern char fmt_save_date[];
extern char fmt_save_bolt_count[];
extern char fmt_save_play_time[];
extern char fmt_number_thousands[];
extern char fmt_decimal[];
extern int playback_mode MACRO_ADDR;
extern int music_volume MACRO_ADDR;
extern int sound_volume MACRO_ADDR;
extern int map_point_mobys[];
extern u8 gCheats[] MACRO_ADDR;
extern u8 selector_available[] MACRO_ADDR;
extern int menu_system_close_locked;
extern int frame_drawing_stops MACRO_ADDR;
extern short cd_read_active[];
extern int mode_freeze_flags MACRO_ADDR;
extern int game_frame_counter MACRO_ADDR;
extern int g_gs_texture_allocation_start MACRO_ADDR;
extern int g_game_mode MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern int weapon_ammo_counts[];
extern u8 gold_weapon_purchased[];
extern u8 gold_bolts_collected[];
extern u8 gSkillPoints[];
extern u8 gSpecialItems[];
extern u8 item_available[];
extern CameraSystem gCamera;
extern MenuSystem menu_system;
extern MobyClass *moby_class_resources[];
extern MenuStreamBuffer menu_stream_buffers[];
extern ItemInfo item_info_table[];
extern void *libc_memset(void *, int, unsigned int);
extern Hero g_hero;
extern int panel_clear_color SDATA(panel_clear_color);
extern MenuPage *current_menu_page NOT_SDA;

extern MapState level_map_selection;

extern unsigned char gHaveHeliPack NOT_SDA;

extern s32 active_camera_basis_column1_x;
extern s32 active_camera_basis_column2_x;

/* ---- Opening, closing and updating the menu ---- */

/* Puts the camera where the menu needs it: in the middle of the level, level and without a turn.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/rendering/fun_00218d10.c, FUN_00218d10. */
void reset_active_camera_position_and_basis(void) {
    gCamera.pos.f[0] = 256.0f;
    gCamera.pos.f[2] = 64.0f;
    gCamera.pos.f[1] = 256.0f;
    qzero(&gCamera.matrix[0].f[0]);
    qzero(&active_camera_basis_column1_x);
    qzero(&active_camera_basis_column2_x);
    gCamera.matrix[0].f[0] = 1.0f;
    gCamera.matrix[1].f[1] = 1.0f;
    gCamera.matrix[2].f[2] = 1.0f;
    gCamera.matrix[2].f[3] = 1.0f;
}

extern int pause_blocked_by_camera MACRO_ADDR;

extern unsigned char help_stats_base NOT_SDA;
extern int challenge_mode MACRO_ADDR;
extern MenuScreen pause_menu_chain_head;
extern MenuScreen pause_menu_chain_tail;
extern MenuScreen pause_goodies_tab;
extern int help_history_selected_index;
/* KEPT: its result is used here. */
extern int update_mission_list_i(void) __asm__("func_0020C7A0");

extern void update_goodies_list(void);

/* Opens the menu, in the state that it should start with (MENU_OPEN, MENU_OPEN_MAP and so on), and stops the
   sounds and the music. When the camera belongs to something else it stops the sound too, but does not open: it notes
   that the menu was asked for. The page with the goodies is only in the list when there are goodies to see. */
void open_pause_menu(int state) {
    snd_PauseAllSoundsInGroup(29);
    music_Pause(0);
    snd_FlushSoundCommands();
    if (camera_position_publication_suppressed != 0) {
        pause_blocked_by_camera = 1;
        return;
    }
    if (chosen_items == ITEM_DEVASTATOR_36) {
        chosen_items = 0;
    }
    /* KEPT: one pointer per group; with one for the whole function the code is different. */
    {
        MenuSystem *menu = &menu_system;
        menu->head_is_locked = g_current_level_index == LEVEL_GEMLIK || help_stats_base != 0;
    }
    {
        MenuSystem *menu = &menu_system;
        menu->clank_is_away = g_current_level_index == LEVEL_VELDIN1 || g_current_level_index == LEVEL_OLTANIS;
    }
    {
        MenuSystem *menu = &menu_system;
        menu->has_goodies = challenge_mode != 0 || challenge_mode_count != 0 || menu->goodies_always != 0;
    }
    {
        MenuSystem *menu = &menu_system;
        MenuScreen *first = &pause_menu_chain_head;
        menu->credits_only = state == MENU_CREDITS;
        first->data.list.up = menu->has_goodies ? &pause_goodies_tab : &pause_menu_chain_tail;
    }
    {
        MenuSystem *menu = &menu_system;
        MenuScreen *last = &pause_menu_chain_tail;
        last->data.list.down = menu->has_goodies ? &pause_goodies_tab : &pause_menu_chain_head;
    }
    {
        MenuSystem *menu = &menu_system;
        g_game_mode = GAME_MODE_MENU;
        menu->state = state;
        menu->close_request = MENU_STAYS_OPEN;
        menu->background = 0;
        menu->update_count = 0;
    }
    if (g_current_level_index < LEVEL_COUNT) {
        selected_level_index = g_current_level_index;
    } else {
        selected_level_index = 0;
    }
    update_mission_list_i();
    help_history_selected_index = 0;
    update_goodies_list();
    {
        MenuSystem *menu = &menu_system;
        menu->card_icon_hidden = 1;
        menu->loaded_class = 0;
    }
}

LINKER_REMNANT("asm/remnants/text", func_00219E48);

/* Opens the menu of the title screen. */
void open_title_menu(void) {
    MenuSystem *menu = &menu_system;
    g_game_mode = GAME_MODE_MENU;
    menu->state = MENU_OPEN_TITLE;
    menu->close_request = MENU_STAYS_OPEN;
    menu->background = 0;
    menu->update_count = 0;
}

extern MenuPage pause_menu_start_page; /* page made current and next at init */
extern u8 menu_light_direction[];
extern u8 menu_second_light_direction[] __asm__("D_0019C260"); /* menu_light_direction + 16 */
extern LevelMemory level_resource_buffers;
extern s32 current_vu_chain MACRO_ADDR;
extern void settle_attachment_weight_and_update(Moby *moby);
extern u8 menu_light_direction_init MACRO_ADDR;
extern u8 menu_light_color_init MACRO_ADDR;

extern void initialize_menu_stream_buffers(int);

/* The two draw lists of the level get this much memory; the menu uses what is left. The first piece has a part that
   is not used, then the first four of the stream buffers, and the second the background and one more of them. */
#define MENU_DRAW_LIST_SIZE 0xA0000
#define BEFORE_STREAM_BUFFERS 0x30000

/* Sets up the menu of the title screen: the start page, the light, the memory and the 14 panels, each at the end of
   its animation.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/rendering/fun_00218f98.c, FUN_00218f98. */
void initialize_title_menu(void) {
    int i;
    int buffer, background, help_text, packed_picture;

    menu_system.state = MENU_MAIN;
    menu_system.current = &pause_menu_start_page;
    menu_system.next = &pause_menu_start_page;
    menu_system.close_locked = 0;
    /* The panels have one light of their own; its colour is the vector before its direction. */
    FastVecScale((s32)menu_light_direction, (s32)&menu_light_direction_init, 1.0f);
    qcopy(menu_light_direction - 16, &menu_light_color_init);
    qzero(menu_light_direction + 32);
    qzero(menu_second_light_direction);
    VU1_syncChain(CHAIN_END);
    sce_gs_sync_v(0);
    buffer = level_resource_buffers.draw_lists[0] + MENU_DRAW_LIST_SIZE;
    background = level_resource_buffers.draw_lists[1] + MENU_DRAW_LIST_SIZE;
    help_text = buffer + BEFORE_STREAM_BUFFERS;
    packed_picture = background + MENU_BACKGROUND_SIZE;
    menu_system.free_memory = help_text + STREAM_BUFFERS_SIZE;
    game_frame_counter++;
    menu_system.free_memory_2 = packed_picture + STREAMED_PICTURE_SIZE;
    current_vu_chain = MENU_DRAW_LIST_SIZE;
    menu_system.memory = buffer;
    menu_system.background = background;
    menu_system.help_text_buffer = help_text;
    menu_system.picture_buffer = packed_picture;
    initialize_menu_stream_buffers(1);
    VU1_initChain();
    menu_system.saved_texture_start = g_gs_texture_allocation_start;
    if (menu_system.current != 0) {
        for (i = 0; i < MENU_PANELS; i++) {
            Moby *panel = create_menu_preview_moby(MOBY_CLASS_MENU_PANEL);
            panel_slots[i] = panel;
            if (panel != 0) {
                int anim;
                panel->flags &= ~MOBY_NO_UPDATE;
                panel_slots[i]->update = (void *)settle_attachment_weight_and_update;
                panel_slots[i]->pos.x = gCamera.pos.f[0];
                panel_slots[i]->pos.y = gCamera.pos.f[1];
                panel_slots[i]->pos.z = gCamera.pos.f[2];
                panel_slots[i]->rot.x = 0;
                panel_slots[i]->rot.y = 0;
                panel_slots[i]->rot.z = 0;
                anim = menu_system.current->moby_anims[i];
                MobySetAnimation(panel_slots[i], anim, panel_slots[i]->pclass->seqs[anim]->nframes - 1);
            }
        }
    }
}

/* In updates of the menu, one in each frame. */
#define MENU_SHORTEST 10
#define MENU_TURN_TIME 12 /* from one page to the next */
#define MENU_CLOSE_TIME 2
#define COUNT_MAX 32000 /* where the counters of updates stop */

/* Closes the menu, but not in its first 10 updates: tells every screen, removes the panels, and lets the menu run two
   frames more in state MENU_CLOSING. */
void close_menu_system(void) {
    MenuSystem *menu = &menu_system;

    if (menu->update_count < MENU_SHORTEST) {
        return;
    }
    /* KEPT: one pointer per block; with one for the whole function the code is different. */
    if (menu->current != 0) {
        int i;
        for (i = 0; i < MENU_PANELS; i++) {
            MenuSystem *menu = &menu_system;
            MenuScreen *screen = menu->current->screens[i];
            if (screen != 0) {
                void (*leave)(MenuScreen *, s32) = screen->leave;
                if (leave != 0) {
                    leave(screen, 0);
                }
            }
        }
        {
            MenuSystem *menu = &menu_system;
            menu->current = 0;
        }
    }
    {
        MenuSystem *menu = &menu_system;
        int i;
        g_gs_texture_allocation_start = menu->saved_texture_start;
        for (i = 0; i < MENU_PANELS; i++) {
            panel_slots[i] = (Moby *)delete_moby((int)panel_slots[i]);
        }
    }
    {
        MenuSystem *menu = &menu_system;
        menu->state = MENU_CLOSING;
        menu->timer = MENU_CLOSE_TIME;
    }
}

extern s32 vu1_chain_reserved_bytes MACRO_ADDR;

/* One frame of the menu of the title screen. While it closes it waits for the disc, gives the memory back and
   returns to the title screen. While it is open the panels turn when the page changes, and after that every screen of
   the page gets its update.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/ui/menus/fun_002192a8.c, FUN_002192a8. */
void update_title_menu(void) {
    s32 i;
    s32 j;
    s32 k;
    s32 turn_back;
    MenuScreen *screen;
    MenuScreen **screens;
    MenuScreen *focus;

    menu_system.update_count = menu_system.update_count + 1;
    if (menu_system.update_count > COUNT_MAX) {
        menu_system.update_count = COUNT_MAX;
    }
    reset_active_camera_position_and_basis();
    if (menu_system.select_cooldown != 0) {
        menu_system.select_cooldown = menu_system.select_cooldown - 1;
    }
    if (memory_card_state.state <= CARD_IDLE && memory_card_state.job < 0) {
        menu_system.card_idle_frames = menu_system.card_idle_frames + 1;
    } else {
        menu_system.card_idle_frames = 0;
    }
    if (menu_system.state == MENU_CLOSING) {
        if (menu_system.timer != 0) {
            menu_system.timer = menu_system.timer - 1;
            if (menu_system.timer != 0) {
                return;
            }
        }
        if (cd_read_active[0] != 0) {
            return;
        }
        vu1_chain_reserved_bytes = 120 * 1024; /* so much of a draw list stays free at its end */
        select_level_vu_chain();
        UpdateFog();
        frame_drawing_stops = 1;
        menu_system.help_text_buffer = 0;
        menu_system.picture_buffer = 0;
        menu_system.memory = 0;
        menu_system.background = 0;
        g_game_mode = GAME_MODE_PLAY;
        return;
    }
    if (menu_system.state == MENU_OPEN || menu_system.state == MENU_OPEN_TITLE) {
        initialize_title_menu();
    }
    if (mode_freeze_flags & CARD_FLAG_REMOVED) {
        mode_freeze_init(FREEZE_CARD, menu_system.current, 0);
        return;
    }
    if (menu_system.state == MENU_SWITCHING) {
        menu_system.timer = (menu_system.timer < 1) ? 0 : menu_system.timer - 1;
        if (menu_system.timer == 0) {
            MenuPage *next = menu_system.next;
            menu_system.next = 0;
            menu_system.current = next;
            menu_system.state = next->state;
            for (i = 0; i < MENU_PANELS; i++) {
                screen = menu_system.current->screens[i];
                if (screen != 0 && screen->enter != 0) {
                    screen->enter(screen, 0);
                }
            }
        }
    } else if (menu_system.next != 0) {
        if (menu_system.current == menu_system.next) {
            Moby_PlaySound(MENU_SOUND_SAME_PAGE, MENU_SOUND_FLAGS, panel_slots[0]);
        } else {
            Moby_PlaySound(MENU_SOUND_PAGE, MENU_SOUND_FLAGS, panel_slots[0]);
        }
        for (i = 0; i < MENU_PANELS; i++) {
            screen = menu_system.current->screens[i];
            if (screen != 0 && screen->leave != 0) {
                screen->leave(screen, 0);
            }
        }
        turn_back = (menu_system.next == menu_system.current->back);
        if (menu_system.current == menu_system.next) {
            turn_back = turn_back ^ 1;
        }
        for (j = 0; j < MENU_PANELS; j++) {
            if (menu_system.next->screens[j] != 0) {
                menu_system.next->screens[j]->moby = (s32)panel_slots[j];
            }
            if (turn_back) {
                s32 anim = menu_system.current->moby_anims[j];
                MobySetAnimation(panel_slots[j], anim, panel_slots[j]->pclass->seqs[anim]->nframes - 1);
                panel_slots[j]->anim_speed = -1.0f;
            } else {
                MobySetAnimation(panel_slots[j], menu_system.next->moby_anims[j], 0);
                panel_slots[j]->anim_speed = 1.0f;
            }
        }
        menu_system.state = MENU_SWITCHING;
        menu_system.timer = MENU_TURN_TIME;
        menu_system.previous = menu_system.current;
        menu_system.current = 0;
    }
    if (menu_system.current != 0) {
        screens = menu_system.current->screens;
        for (k = 0; k < MENU_PANELS; k++) {
            if (screens != 0 && screens[k] != 0 && screens[k]->update != 0) {
                if (screens[k]->update(screens[k]) != 0) {
                    menu_system.close_request = MENU_CLOSE;
                }
            }
        }
        if (menu_system.current != 0 && menu_system.current->pending_focus != 0) {
            focus = menu_system.current->focus;
            if (focus->leave != 0) {
                focus->leave(focus, 1);
            }
            menu_system.current->focus = menu_system.current->pending_focus;
            menu_system.current->pending_focus = 0;
            focus = menu_system.current->focus;
            if (focus->enter != 0) {
                focus->enter(focus, 1);
            }
        }
    }
    update_visible_resident_objects();
    if (menu_system.close_request != MENU_STAYS_OPEN) {
        close_menu_system();
    }
}

extern s64 capture_texture_tex0 MACRO_ADDR;
extern void *moby_instances MACRO_ADDR;
extern s32 panel_slot_enabled[];

extern void draw_menu_panel_glass();

/* Draws the menu of the title screen: what flies behind it, then the panels, and on each panel its screen. Most
   screens are drawn to a texture first, which is then put on the panel. It is the same code as draw_pause_menu_pages
   of the levels. */
void draw_title_menu_pages(void) {
    WorldQuad quad; /* only the corners are used */
    Vec4 first_corner;
    Vec4 opposite_corner;
    s32 projected_width;
    s32 projected_height;
    s32 screen_x;
    s32 screen_y;
    MenuScreen **panels;
    Moby *slot;
    Moby *projected_slot;
    MenuScreen *panel;
    PanelMobyPvars *projected_frame;
    PanelMobyPvars *panel_frame;
    s32 effect_slot_index;
    s32 projection_slot_index;
    s32 pass;
    s32 draw_slot_index;
    s32 final_slot_index;
    /* KEPT: the width in the first loop and the flags in the second; with two variables the registers are different. */
    s32 value;
    s32 clr;
    s32 frame_width;
    s32 slot_count;
    s32 frame_height;
    s32 texture_width_log2;
    s32 texture_height_log2;
    s32 texture_width;
    s32 texture_height;
    s32 draw_result;
    s32 texture_left;
    s32 texture_top;
    s32 texture_right;
    s32 texture_bottom;
    s32 frame_x;
    s32 frame_y;

    slot_count = MENU_PANELS;
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    DrawMobysSetup();
    InitMobyClassDists();
    StashMobyClassDists();
    DrawMobyList(moby_instances, 4);
    reset_active_camera_position_and_basis();
    update_camera_view_matrices();
    for (effect_slot_index = 0; effect_slot_index < slot_count; effect_slot_index++) {
        if (panel_slot_enabled[effect_slot_index] != 0 && ((Moby **)panel_slots)[effect_slot_index] != 0 &&
            (effect_slot_index != MENU_PANEL_GOODIES || menu_system.has_goodies != 0)) {
            DrawMobyList(((Moby **)panel_slots)[effect_slot_index], 1);
        }
    }

    panels = menu_system.current != 0 ? menu_system.current->screens : 0;
    for (projection_slot_index = 0; projection_slot_index < slot_count; projection_slot_index++) {
        projected_slot = ((Moby **)panel_slots)[projection_slot_index];
        if (projected_slot == 0 || panel_slot_enabled[projection_slot_index] == 0 ||
            (projection_slot_index == MENU_PANEL_GOODIES && menu_system.has_goodies == 0)) {
            continue;
        }
        projected_frame = (PanelMobyPvars *)projected_slot->pvars;
        qcopy(quad.corner[0], (Vec4 *)projected_frame + 0);
        qcopy(quad.corner[1], (Vec4 *)projected_frame + 1);
        qcopy(quad.corner[2], (Vec4 *)projected_frame + 2);
        qcopy(quad.corner[3], (Vec4 *)projected_frame + 3);
        first_corner = *(Vec4 *)quad.corner[0];
        opposite_corner = *(Vec4 *)quad.corner[3];
        project_graphics_bounds(first_corner, opposite_corner, &projected_width, &projected_height, &screen_x,
                                &screen_y);
        screen_x++;
        screen_y++;
        value = projected_width;
        if (panels != 0 && panels[projection_slot_index] != 0) {
            panels[projection_slot_index]->width = value;
            panels[projection_slot_index]->height = projected_height;
            panels[projection_slot_index]->x = screen_x;
            panels[projection_slot_index]->y = screen_y;
        }
        projected_frame->screen_x = screen_x;
        projected_frame->screen_y = screen_y;
        projected_frame->projected_width = projected_width;
        projected_frame->projected_height = projected_height;
        {
            s32 *clr_src = &panel_clear_color;
            __builtin_memcpy(&clr, clr_src, 4);
        }
        append_screen_rect_packet(screen_x + 1, screen_y + 1, screen_x + projected_width - 1,
                                  screen_y + projected_height - 1, (u64)clr, 0);
    }

    for (pass = 0; pass < 2; pass++) {
        for (draw_slot_index = 0; draw_slot_index < slot_count; draw_slot_index++) {
            slot = ((Moby **)panel_slots)[draw_slot_index];
            if (slot == 0 || panels == 0) {
                continue;
            }
            panel = panels[draw_slot_index];
            if (panel == 0) {
                continue;
            }
            value = panel->flags;
            if (value & MENU_SCREEN_HIDDEN) {
                continue;
            }
            if (panel_slot_enabled[draw_slot_index] == 0 || panel->draw == 0) {
                continue;
            }
            if (draw_slot_index == MENU_PANEL_GOODIES && menu_system.has_goodies == 0) {
                continue;
            }
            if (pass == 0 && !(value & MENU_SCREEN_FIRST)) {
                continue;
            }
            if (pass == 1 && (value & MENU_SCREEN_FIRST)) {
                continue;
            }
            if (value & MENU_SCREEN_DRAWS_DIRECTLY) {
                panel->draw(panel);
                continue;
            }
            panel_frame = (PanelMobyPvars *)slot->pvars;
            frame_x = panel_frame->screen_x;
            frame_y = panel_frame->screen_y;
            frame_width = panel_frame->projected_width;
            frame_height = panel_frame->projected_height;
            /* The smallest texture that fits, from 128 x 128 to 131072 points. */
            texture_width_log2 = 7;
            while ((1 << texture_width_log2) < frame_width) {
                texture_width_log2++;
            }
            texture_height_log2 = 7;
            while ((1 << texture_height_log2) < frame_height) {
                texture_height_log2++;
            }
            while (texture_width_log2 + texture_height_log2 >= 18) {
                texture_height_log2--;
            }
            configure_graphics_render_target_and_projection(texture_width_log2, texture_height_log2, pass != 0, 1.0f);
            texture_width = 1 << texture_width_log2;
            texture_height = 1 << texture_height_log2;
            draw_hud_rect_depth(0, 0, texture_width, texture_height, panel_clear_color, 0, 0);
            draw_result = panels[draw_slot_index]->draw(panels[draw_slot_index]);
            begin_draw_frame();
            if (draw_result & MENU_DRAW_NOTHING) {
                continue;
            }
            texture_left = 0;
            texture_right = texture_width;
            texture_top = 0;
            texture_bottom = texture_height;
            if (draw_result & MENU_DRAW_CORNER) {
                texture_right = frame_width;
                texture_bottom = frame_height;
            } else if (draw_result & MENU_DRAW_MIDDLE) {
                texture_left = (texture_right - frame_width) / 2;
                texture_top = (texture_bottom - frame_height) / 2;
                texture_right -= texture_left;
                texture_left = texture_left > -1 ? texture_left : 0;
                texture_bottom -= texture_top;
                texture_top = texture_top > -1 ? texture_top : 0;
                if (texture_width < texture_right) {
                    texture_right = texture_width;
                }
                if (texture_height < texture_bottom) {
                    texture_bottom = texture_height;
                }
            } else if (draw_result & MENU_DRAW_KEEP_SHAPE) {
                if (frame_width < frame_height) {
                    texture_left = texture_right / 2 - frame_width * texture_right / (frame_height * 2);
                    texture_right -= texture_left;
                } else {
                    texture_top = texture_bottom / 2 - frame_height * texture_bottom / (frame_width * 2);
                    texture_bottom -= texture_top;
                }
            } else if (!(draw_result & MENU_DRAW_ALL)) {
                continue;
            }
            VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED | GS_BLEND_FIXED(128));
            VU1_addGSregister(GS_REG_TEST, 0x43);
            DrawTexturedQuad(frame_x, frame_y, frame_width, frame_height, texture_left, texture_top,
                             texture_right - texture_left, texture_bottom - texture_top, 0x80808080L,
                             capture_texture_tex0);
        }
        if (pass == 0) {
            RestoreMobyClassDists();
            DrawMobysCleanUp();
        }
    }

    SetupGifPaging(0);
    for (final_slot_index = 0; final_slot_index < slot_count; final_slot_index++) {
        if (panel_slot_enabled[final_slot_index] != 0 &&
            (final_slot_index != MENU_PANEL_GOODIES || menu_system.has_goodies != 0)) {
            draw_menu_panel_glass(((Moby **)panel_slots)[final_slot_index]);
        }
    }
    DoGifPaging();
}

/* The buttons that every screen with the focus knows: Start, Select or R3 closes the menu, and Triangle goes to the
   page before. Returns 1 or -1 to close, 0 to stay. */
int Pause_PageInput(MenuScreen *screen) {
    MenuSystem *menu = &menu_system;

    if (menu->current->focus != screen) {
        return 0;
    }
    if ((g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) && menu->close_locked == 0) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        MenuSystem *menu = &menu_system;
        MenuPage *back = menu->current->back;
        if (back != 0) {
            menu->next = back;
            return 0;
        }
        if (menu->close_locked == 0) {
            return -1;
        }
    }
    return 0;
}

/* ---- Lists of texts and icons ---- */

/* From one icon to the next, in 1/16 of a pixel. */
#if defined(VERSION_PAL_V1) || defined(VERSION_US)
#define ICON_ROW_HEIGHT 608
#else
#define ICON_ROW_HEIGHT 594
#endif

#define ICON_SIZE (32 * 16)
#define ICON_FRAME 48 /* how far the frame of the chosen one goes out */
#define ICON_FRAME_INSIDE 16
#define ICONS_TOP 82 /* the first icon when all of them fit */
#define ICONS_TOP_OF_MANY 386 /* and when they do not */

/* A list of icons, one above the other: Up and Down choose one, and the list moves so that the one before and the one
   after it can be seen too. Places are in 1/16 of a pixel. */
int update_menu_icon_list(MenuScreen *screen) {
    if ((g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) && menu_system_close_locked == 0) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        MenuSystem *menu = &menu_system;
        MenuPage *back = menu->current->back;
        if (back != 0) {
            menu->next = back;
            return 0;
        }
        if (menu->close_locked == 0) {
            return -1;
        }
    }
    {
        PadState *pad = &g_controller_state;
        int pressed = pad->pressed_unmasked;
        int old = screen->data.icons.cursor;
        if ((pressed & PAD_UP) && old != 0) {
            screen->data.icons.cursor = old - 1;
        }
        if (pressed & PAD_DOWN) {
            int next = screen->data.icons.cursor + 1;
            if (next < screen->data.icons.count) {
                screen->data.icons.cursor = next;
            }
        }
        if (screen->data.icons.cursor != old) {
            Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
        }
    }
    {
        int height = screen->height * 16;
        if (height / ICON_ROW_HEIGHT >= screen->data.icons.count) {
            screen->data.icons.first_y = ICONS_TOP;
        } else {
            int rows = (height - 40) / ICON_ROW_HEIGHT;
            int before_last;
            if (screen->data.icons.first_row >= screen->data.icons.cursor) {
                screen->data.icons.first_row = screen->data.icons.cursor - 1;
                if (screen->data.icons.first_row < 0) {
                    screen->data.icons.first_row = 0;
                }
            }
            before_last = rows - 2;
            if (screen->data.icons.first_row < screen->data.icons.cursor - before_last) {
                screen->data.icons.first_row = screen->data.icons.cursor - before_last;
            }
            screen->data.icons.first_y = ICONS_TOP_OF_MANY - screen->data.icons.first_row * ICON_ROW_HEIGHT;
        }
    }
    return 0;
}

/* The frame of a chosen icon: a yellow that gets lighter and darker, once in 64 frames. */
#define PULSE_COLOUR ((absolute_int((game_frame_counter & 63) - 32) + 64) * 0x10202 | 0x80000000)

/* Draws the list of icons. The chosen one has a frame that gets lighter and darker, and an arrow shows that there is
   more above or below. */
int draw_menu_icon_list(MenuScreen *screen) {
    int x = (screen->width * 16 - ICON_SIZE) >> 1;
    int y = screen->data.icons.first_y;
    int top = y;
    int i;

    SetupGifPaging(0);
    for (i = 0; i < screen->data.icons.count; i++) {
        struct MenuIconRow *row = &screen->data.icons.list[i];

        if (screen->data.icons.cursor == i) {
            append_screen_rect_packet(x - ICON_FRAME, y - ICON_FRAME, x + (ICON_SIZE + ICON_FRAME),
                                      y + (ICON_SIZE + ICON_FRAME), (unsigned int)PULSE_COLOUR, 1);
            append_screen_rect_packet(x - ICON_FRAME_INSIDE, y - ICON_FRAME_INSIDE, x + (ICON_SIZE + ICON_FRAME_INSIDE),
                                      y + (ICON_SIZE + ICON_FRAME_INSIDE), panel_clear_color, 1);
        }
        draw_hud_sprite_subpixel(GetIconFrame(row->icon, row->frame), x, y, ICON_SIZE, ICON_SIZE, 128);
        y += ICON_ROW_HEIGHT;
    }
    if (top < 0) {
        append_screen_rect_packet(0, 0, screen->width, 20, panel_clear_color, 0);
        draw_hud_sprite(GetIconFrame(HUD_ICON_MENU_PARTS, 6), x >> 4, 2, 32, 16, 128);
    }
    if (screen->height * 16 < y) {
        append_screen_rect_packet(0, screen->height - 20, screen->width, screen->height, panel_clear_color, 0);
        draw_hud_sprite_flipped(GetIconFrame(HUD_ICON_MENU_PARTS, 6), x >> 4, screen->height - 18, 32, 16, 128);
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

extern struct MenuTextItem title_options_items_with_video[];
extern struct MenuTextItem pause_action_list_short[];

extern int pause_action_list_mode MACRO_ADDR;

/* The options of the title screen: with the entry for the video mode, or without it. */
int set_pause_action_list(MenuScreen *screen) {
    screen->data.list.items = (pause_action_list_mode != 0) ? title_options_items_with_video : pause_action_list_short;
    return 0;
}

/* The first values of the two tables on the stack. */
typedef struct {
    int w[7];
} Blk28;
extern Blk32 cheat_menu_ids_init;
extern Blk28 cheat_menu_text_ids_init;
extern MenuOption cheat_toggle_menu_items[];

/* Fills the list of the cheats with the ones that the player has found. The order of the list is in
   cheat_menu_ids_init, which ends with -1. */
int build_cheat_list(void) {
    int cheats[8];
    int texts[7];
    int i, count;

    *(Blk32 *)cheats = cheat_menu_ids_init;
    *(Blk28 *)texts = cheat_menu_text_ids_init;
    count = 0;
    for (i = 0; i < 12 && cheats[i] != -1; i++) {
        if (selector_available[cheats[i]] != 0) {
            cheat_toggle_menu_items[count].text = texts[i];
            cheat_toggle_menu_items[count].flag = &gCheats[cheats[i]];
            cheat_toggle_menu_items[count].on_text = TEXT_ON;
            cheat_toggle_menu_items[count].off_text = TEXT_OFF;
            cheat_toggle_menu_items[count].flags = 0;
            count++;
        }
    }
    cheat_toggle_menu_items[count].text = 0;
    return 0;
}

/* A list of choices opens: nothing to do. */
int enter_menu_choice_list(void) {
    return 0;
}

/* A list of choices closes: nothing to do. */
int leave_menu_choice_list(void) {
    return 0;
}

/* A label opens: it shows its text at once, without a fade. */
int enter_menu_label(MenuScreen *screen) {
    screen->data.label.fade_timer = -1;
    return 0;
}

extern char str_default[];
extern char str_empty_menu_label[];
extern char fmt_two_strings[];
extern char str_null_text[];
extern int pad_held[];
extern int menu_fade_duration SDATA(menu_fade_duration);
extern int text_shadow_x SDATA(text_shadow_x);
extern int text_shadow_y SDATA(text_shadow_y);
extern short menu_label_text_inset;
extern int menu_label_marquee_gap SDATA(menu_label_marquee_gap);

extern int fade_menu_color(int, int, int);
#define DRAW_LABEL(colour, text)                                                                                       \
    ((void (*)(void *, long, char *, long, long, unsigned char *))FontPrintWindow)(&window, colour, text, -1, texture, \
                                                                                   glyphs)

/* Moves a text window to where its shadow goes. KEPT: the sizes read as u16; as int the code reads 32 bits. */
static inline void move_to_shadow(FontWindow *window) {
    int down = *(unsigned short *)&text_shadow_y;
    int right = *(unsigned short *)&text_shadow_x;
    window->top += down;
    window->bottom += down;
    window->left += right;
    window->right += right;
    window->x += right;
    window->y += down;
}

/* Moves it back. */
static inline void move_from_shadow(FontWindow *window) {
    int down = *(unsigned short *)&text_shadow_y;
    int right = *(unsigned short *)&text_shadow_x;
    window->top -= down;
    window->bottom -= down;
    window->left -= right;
    window->right -= right;
    window->x -= right;
    window->y -= down;
}

/* MenuLabelData.text_id when there is no help for the entry. */
#define NO_TEXT 0xFFFF

/* All that a row of the table can be, other than the number of an item. */
#define LABEL_NOT_AN_ITEM \
    (LABEL_TEXT | LABEL_OF_THIS_LEVEL | LABEL_OF_SELECTED_LEVEL | LABEL_OF_LIST_ENTRY | LABEL_OF_GRID_CELL | LABEL_HELP)

/* Draws a label: finds its text (one text, the help of an entry, or a row of a table), fades to the new text when it
   changes, and draws it with a shadow. A text that is too high for the panel scrolls, for ever, and is then drawn
   twice. */
int draw_menu_label(MenuScreen *screen) {
    extern void disable_font_color_codes(void);
    extern void enable_font_color_codes(void);
    char buf[64];
    int id;
    FontWindow window;
    FontWindow first;
    char *text = str_default;
    unsigned char *glyphs = normal_font_metrics;
    int font = EFFECT_TEXTURE_FONT;
    int font_flags, flags, source, draw_flags, content, variant = 0, y, x, colour, timer, window_flags;
    /* All 64 bits of the TEX0 of the font: with an int the console still has them, a PC does not. */
    long texture;

    font_flags = screen->data.label.flags;
    if (font_flags & LABEL_LARGE_FONT) {
        font = EFFECT_TEXTURE_FONT_LARGE;
        glyphs = large_font_metrics;
    }
    if (font_flags & LABEL_SMALL_FONT) {
        font = EFFECT_TEXTURE_FONT_SMALL;
        glyphs = small_font_metrics;
    }
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);

    flags = screen->data.label.flags;
    if (flags & LABEL_OF_THIS_LEVEL) {
        content = g_current_level_index - 1;
        if ((unsigned int)content >= 18) {
            content = -1;
        }
    } else if (flags & LABEL_OF_SELECTED_LEVEL) {
        content = selected_level_index - 1;
    } else if (flags & LABEL_TEXT) {
        timer = scale_game_frame_count(menu_fade_duration);
        if (screen->data.label.fade_timer < timer) {
            screen->data.label.fade_timer = scale_game_frame_count(menu_fade_duration);
        }
        content = 0;
        screen->data.label.cached_value = 0;
        screen->data.label.value_variant = 0;
    } else if (flags & LABEL_OF_LIST_ENTRY) {
        content = current_menu_page->focus->data.list.selected;
        if (flags & LABEL_BY_VIDEO_MODE) {
            variant = pal_mode != 0;
        }
    } else if (flags & LABEL_OF_GRID_CELL) {
        MenuGridCell *cell;
        u8 *owned;
        content = current_menu_page->focus->data.grid.selected_cell;
        cell = &current_menu_page->focus->data.grid.cells[content];
        if (cell->kind == 0) {
            owned = item_available;
            id = owned[cell->id];
        } else {
            owned = gSpecialItems;
            id = owned[cell->id];
        }
        if (id == 0) {
            content = -1;
            timer = 0;
        }
    } else if (flags & LABEL_HELP) {
        MenuScreen *focus = current_menu_page->focus;
        content = focus->data.list.selected;
        id = focus->data.list.items[content].text;
        screen->data.label.text_id = NO_TEXT;
        find_help_entry(id, 1, &screen->data.label.text_id);
    } else {
        int item = current_menu_page->focus->data.grid.cells[current_menu_page->focus->data.grid.selected_cell].id;
        variant = gold_weapon_purchased[item] != 0;
        content = item;
    }

    if (screen->data.label.fade_timer == -1) {
        screen->data.label.fade_timer = scale_game_frame_count(menu_fade_duration);
        screen->data.label.cached_value = content;
        screen->data.label.value_variant = variant;
    }
    if (content != screen->data.label.cached_value) {
        timer = scale_game_frame_count(menu_fade_duration);
        if (timer < screen->data.label.fade_timer) {
            screen->data.label.fade_timer = scale_game_frame_count(menu_fade_duration);
        }
        timer = screen->data.label.fade_timer;
        timer = timer < 1 ? 0 : timer - 1;
        timer = timer < 1 ? 0 : timer - 1;
        timer = timer < 1 ? 0 : timer - 1;
        screen->data.label.fade_timer = timer;
        if (timer != 0) {
            content = screen->data.label.cached_value;
            variant = screen->data.label.value_variant;
        } else {
            screen->data.label.cached_value = content;
            screen->data.label.value_variant = variant;
            screen->data.label.flags &= ~LABEL_SCROLLS;
            screen->data.label.scroll_offset = 0;
        }
    } else {
        screen->data.label.fade_timer += 3;
    }

    source = screen->data.label.flags;
    if (source & LABEL_TEXT) {
        if (screen->data.label.text_id == 0) {
            return MENU_DRAW_NOTHING;
        }
        text = msg_string(screen->data.label.text_id);
    } else if (source & LABEL_HELP) {
        if (screen->data.label.text_id == NO_TEXT) {
            return MENU_DRAW_NOTHING;
        }
        text = msg_string(screen->data.label.text_id);
    } else if ((source & LABEL_OF_GRID_CELL) && content == -1) {
        text = str_empty_menu_label;
    } else if (screen->data.label.text_id != 0) {
        unsigned int at = (unsigned int)(content * *(int *)&screen->data.label.text_stride) >> 2 << 2;
        char *table = *(char **)&screen->data.label.text_id;
        text = msg_string(*(int *)(at + (unsigned int)(table + variant * 4)));
    }
    if ((screen->data.label.flags & LABEL_NOT_AN_ITEM) == 0 && item_available[content] == 0) {
        text = str_empty_menu_label;
    }
    if (screen->data.label.flags & LABEL_PLANET) {
        unsigned int at = (unsigned int)(content * *(int *)&screen->data.label.text_stride) >> 2 << 2;
        char *table = *(char **)&screen->data.label.text_id;
        int id = *(int *)(at + (unsigned int)table);
        if (id != TEXT_NEBULA_G34 && id != TEXT_OLTANIS_ORBIT && id != TEXT_VELDIN_ORBIT) {
            sprintf(buf, fmt_two_strings, msg_string(TEXT_PLANET), text);
            text = buf;
        }
    }
    draw_flags = screen->data.label.flags;
    x = 4;
    y = 4;
    if ((draw_flags & (LABEL_CENTER_WHEN_DONE | LABEL_TEXT)) == (LABEL_CENTER_WHEN_DONE | LABEL_TEXT) &&
        screen->data.label.text_id == TEXT_MISSION_COMPLETED) {
        draw_flags |= LABEL_CENTER_X;
        y = 12;
    }
    if ((screen->data.label.flags & LABEL_SKILL_POINT) && gSkillPoints[content] == 0) {
        text = msg_string(TEXT_UNKNOWN_NAME);
        draw_flags |= LABEL_CENTER_X | LABEL_CENTER_Y;
    }
    if (text == 0) {
        text = str_null_text;
    }
    window_flags = FONT_WINDOW_SUBPIXEL;
    if (draw_flags & LABEL_CENTER_X) {
        window_flags = FONT_WINDOW_SUBPIXEL | FONT_WINDOW_CENTER_X;
        x = screen->width / 2;
    }
    if (draw_flags & LABEL_CENTER_Y) {
        window_flags |= FONT_WINDOW_CENTER_Y;
        y = screen->height / 2;
    }

    SetupGifPaging(0);
    texture = GetEffectTex(font);
    libc_memset(&first, 0, 24);
    first.top = menu_label_text_inset;
    first.bottom = *(unsigned short *)&screen->height - menu_label_text_inset;
    first.left = 1;
    first.right = *(unsigned short *)&screen->width - 4;
    first.x = x;
    first.y = y - (screen->data.label.scroll_offset >> 4);
    first.line_height = menu_label_marquee_gap;
    first.flags = window_flags;
    first.y_part = -(*(unsigned short *)&screen->data.label.scroll_offset & 0xF);
    window = first;
    if (screen->data.label.flags & LABEL_FULL_HEIGHT) {
        window.bottom = *(unsigned short *)&screen->height - 1;
    }
    colour = fade_menu_color(screen->data.label.fade_timer, FastTweenColor(panel_clear_color, MENU_TEXT_COLOUR, 0.5f),
                             MENU_TEXT_COLOUR);
    window.flags |= FONT_WINDOW_MEASURE;
    DRAW_LABEL(colour, text);
    window.flags ^= FONT_WINDOW_MEASURE;
    if (!(screen->data.label.flags & LABEL_NEVER_SCROLLS) && !(window.text_height + 4 < window.bottom - window.top)) {
        if (!(screen->data.label.flags & LABEL_SCROLLS)) {
            screen->data.label.flags |= LABEL_SCROLLS;
            screen->data.label.scroll_offset = -(screen->height << 3);
        }
    } else if (screen->data.label.flags & LABEL_SCROLLS) {
        screen->data.label.scroll_offset = 0;
        screen->data.label.flags ^= LABEL_SCROLLS;
    }

    window.y = y - (screen->data.label.scroll_offset >> 4);
    move_to_shadow(&window);
    disable_font_color_codes();
    DRAW_LABEL(MENU_SHADOW_COLOUR, text);
    enable_font_color_codes();
    move_from_shadow(&window);
    if (screen->data.label.flags & LABEL_PLAIN) {
        disable_font_color_codes();
    }
    DRAW_LABEL(colour, text);
    if (screen->data.label.flags & LABEL_PLAIN) {
        enable_font_color_codes();
    }
    if (screen->data.label.flags & LABEL_SCROLLS) {
        window.y = window.y + (window.text_height + menu_label_marquee_gap * 3);
        move_to_shadow(&window);
        disable_font_color_codes();
        DRAW_LABEL(MENU_SHADOW_COLOUR, text);
        enable_font_color_codes();
        move_from_shadow(&window);
        DRAW_LABEL(colour, text);
        if (screen->data.label.flags & LABEL_SCROLLS) {
            int span = (window.text_height + menu_label_marquee_gap * 3) << 4;
            screen->data.label.scroll_offset += (pad_held[0] & PAD_L2) ? 10 : 3;
            screen->data.label.scroll_offset %= span;
        }
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

extern s32 *menu_level_indices SDATA(menu_level_indices);

/* A list of texts: lets the colour of the chosen entry fade in and the others out, and when the list has the focus,
   reads the buttons. Cross does the action of the entry (MenuListAction), Up and Down choose another one or give the
   focus to the list above or below.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/ui/menus/fun_0021abf8.c, update_menu_entry_actions. */
s32 update_menu_entry_actions(MenuScreen *menu) {
    s32 focused;
    s32 entry_index;
    s32 entry_count;
    s32 previous_selection;
    s32 flags;
    s32 buttons;
    s16 fade_timer;
    s16 message_index;

    focused = menu_system.current->focus == menu;
    for (entry_index = 0; menu->data.list.items[entry_index].text != 0; entry_index++) {
        if (focused && menu->data.list.selected == entry_index) {
            menu->data.list.items[entry_index].fade_timer = menu->data.list.items[entry_index].fade_timer + 1;
            if (menu->data.list.items[entry_index].fade_timer > COUNT_MAX) {
                menu->data.list.items[entry_index].fade_timer = COUNT_MAX;
            }
        } else {
            fade_timer = menu->data.list.items[entry_index].fade_timer;
            if (scale_game_frame_count(menu_fade_duration) < fade_timer) {
                menu->data.list.items[entry_index].fade_timer = scale_game_frame_count(menu_fade_duration);
            }
            menu->data.list.items[entry_index].fade_timer = menu->data.list.items[entry_index].fade_timer > 0
                                                                ? menu->data.list.items[entry_index].fade_timer - 1
                                                                : 0;
        }
    }
    if (!focused) {
        return 0;
    }
    if (g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) {
        if (menu->data.list.flags & LIST_CHOOSES_PLANET) {
            selected_level_index = g_current_level_index;
        }
        return -1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        if (menu->data.list.flags & LIST_CHOOSES_PLANET) {
            selected_level_index = g_current_level_index;
        }
        if (menu_system.current->back != 0) {
            menu_system.next = menu_system.current->back;
            return 0;
        } else if (menu_system.close_locked == 0) {
            return -1;
        }
    }
    if ((g_controller_state.pressed_unmasked & PAD_CROSS) &&
        ((mode_freeze_flags ^ CARD_FLAG_REMOVED) & CARD_FLAG_REMOVED)) {
        switch (menu->data.list.items[menu->data.list.selected].action) {
            case LIST_DOES_NOTHING:
                break;
            case LIST_OPENS_PAGE:
                menu_system.next = (MenuPage *)menu->data.list.items[menu->data.list.selected].param.value;
                break;
            case LIST_SAVES:
                Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, menu->moby);
                menu_system.card_loads = 0;
                mode_freeze_flags = (mode_freeze_flags | CARD_FLAG_SAVE) & ~CARD_FLAG_LOAD;
                mode_freeze_init(FREEZE_CARD, menu->data.list.items[menu->data.list.selected].param.value, 0);
                break;
            case LIST_LOADS:
                Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, menu->moby);
                mode_freeze_flags = (mode_freeze_flags | CARD_FLAG_LOAD) & ~CARD_FLAG_SAVE;
                mode_freeze_init(FREEZE_CARD, menu->data.list.items[menu->data.list.selected].param.value, 0);
                menu_system.card_loads = 1;
                break;
            case LIST_PLAYS_SCENE:
                message_index = menu->data.list.items[menu->data.list.selected].param.half.hi;
                if (message_index != 0) {
                    menu_system.scene_moby = map_point_mobys[message_index];
                }
                menu_system.close_request = MENU_CLOSE_SCENE;
                menu_system.return_page = menu_system.current;
                menu_system.return_state = MENU_OPEN;
                menu_system.action_value = menu->data.list.items[menu->data.list.selected].param.half.lo;
                Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, menu->moby);
                return 0;
            case LIST_PLAYS_MOVIE:
                menu_system.return_state = MENU_MAIN;
                menu_system.return_page = menu_system.current;
                menu_system.close_request = MENU_CLOSE_MOVIE;
                menu_system.action_value = menu->data.list.items[menu->data.list.selected].param.value;
                Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, menu->moby);
                return 0;
            case LIST_PLAYS_MOVIE_IN_LANGUAGE:
                menu_system.return_state = MENU_MAIN;
                menu_system.return_page = menu_system.current;
                menu_system.close_request = MENU_CLOSE_MOVIE_IN_LANGUAGE;
                menu_system.action_value = menu->data.list.items[menu->data.list.selected].param.value;
                Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, menu->moby);
                return 0;
            case LIST_PLAYS_MOVIE_LANGUAGE_0:
                menu_system.return_state = MENU_MAIN;
                menu_system.return_page = menu_system.current;
                menu_system.close_request = MENU_CLOSE_MOVIE_LANGUAGE_0;
                menu_system.action_value = menu->data.list.items[menu->data.list.selected].param.value;
                Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, menu->moby);
                return 0;
            case LIST_PLAYS_SLIDESHOW:
                menu_system.return_page = menu_system.current;
                menu_system.return_state = MENU_MAIN;
                menu_system.close_request = MENU_CLOSE_SLIDESHOW;
                Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, menu->moby);
                return 0;
            case LIST_SETS_LANGUAGE:
                g_game_language = menu->data.list.items[menu->data.list.selected].param.value;
                return 0;
            case LIST_REFUSES:
                Moby_PlaySound(MENU_SOUND_REFUSE, MENU_SOUND_FLAGS, menu->moby);
                break;
        }
    }
    for (entry_count = 0; menu->data.list.items[entry_count].text != 0; entry_count++) {
    }
    previous_selection = menu->data.list.selected;
    flags = menu->data.list.flags;
    if (flags & LIST_ONLY_BUTTONS) {
        buttons = g_controller_state.raw_pressed;
    } else {
        buttons = g_controller_state.pressed_unmasked;
    }
    if ((buttons & PAD_UP) || ((flags & LIST_L1_R1) && (buttons & PAD_L1))) {
        if (menu->data.list.selected != 0) {
            menu->data.list.selected--;
        } else if (flags & LIST_WRAPS) {
            menu->data.list.selected = entry_count - 1;
        } else {
            menu_system.current->pending_focus = menu->data.list.up;
        }
    }
    if ((buttons & PAD_DOWN) || ((menu->data.list.flags & LIST_L1_R1) && (buttons & PAD_R1))) {
        if (menu->data.list.items[menu->data.list.selected + 1].text != 0 &&
            menu->data.list.items[menu->data.list.selected + 1].action != 0) {
            menu->data.list.selected++;
        } else if (menu->data.list.flags & LIST_WRAPS) {
            menu->data.list.selected = 0;
        } else {
            menu_system.current->pending_focus = menu->data.list.down;
        }
    }
    if (menu->data.list.selected != previous_selection || menu_system.current->pending_focus != 0) {
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, menu->moby);
        if (menu->data.list.flags & LIST_CHOOSES_PLANET) {
            selected_level_index = menu_level_indices[menu->data.list.selected];
        }
    }
    return 0;
}

extern s32 fade_menu_color(s32, s32, s32);

/* Draws a list of texts, each with a shadow. An entry that does nothing is grey, and one that refuses is drawn as
   "???". Returns 1 to not draw this frame: the list then starts again with the small font, as a row was too wide.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/render_localized_ui_entry_list.c, render_localized_ui_entry_list. */
s32 render_localized_ui_entry_list(MenuScreen *menu) {
    s32 focused;
    u8 *glyphs;
    s32 font_texture_index;
    s32 row_height;
    s32 half_width;
    s32 maximum_text_width;
    s32 selection_index;
    s32 font_height;
    s32 entry_count;
    struct MenuTextItem *entry;
    struct MenuTextItem *scan_entry;
    s32 entry_index;
    s32 selected_entry;
    s32 enabled;
    s32 color;
    char *text;
    char *secondary_text;
    s32 x;
    s32 y;
    s32 text_width;
    s32 flags;
    s32 menu_width;
    struct MenuTextItem *selected_item;
    s32 shadow_y;
    s32 shadow_x;
    font_height = 12;
    font_texture_index = EFFECT_TEXTURE_FONT;
    glyphs = normal_font_metrics;
    focused = current_menu_page->focus == menu;
    if (menu->data.list.flags & LIST_LARGE_FONT) {
        font_height = 14;
        font_texture_index = EFFECT_TEXTURE_FONT_LARGE;
        glyphs = large_font_metrics;
    }
    if (menu->data.list.flags & LIST_SMALL_FONT) {
        font_height = 10;
        font_texture_index = EFFECT_TEXTURE_FONT_SMALL;
        glyphs = small_font_metrics;
    }
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    SetupGifPaging(0);
    entry_count = 0;
    entry = menu->data.list.items;
    while (entry->text != 0) {
        entry++;
        entry_count++;
    }

    if (menu->data.list.flags & LIST_FIXED_ROWS) {
        row_height = font_height + 3;
    } else {
        row_height = menu->height / (entry_count + 1);
    }
    half_width = menu->width >> 1;
    maximum_text_width = 0;
    y = (row_height - (font_height / 2)) - 1;
    if (menu->data.list.flags & LIST_LEFT_IN_MIDDLE) {
        scan_entry = menu->data.list.items;
        if (scan_entry[0].text != 0) {
            entry_index = 0;
            selection_index = 0;
            do {
                text_width = measure_text_width(msg_string(scan_entry[entry_index].text), -1, glyphs);
                entry_index++;
                selection_index++;
                maximum_text_width = (maximum_text_width < text_width) ? (text_width) : (maximum_text_width);
                scan_entry = menu->data.list.items;
            } while (menu->data.list.items[selection_index].text != 0);
        }
    }
    flags = menu->data.list.flags;
    menu_width = menu->width;
    if (flags & LIST_SMALL_IF_WIDE) {
        if (menu_width < (maximum_text_width + 6)) {
            if (!(flags & LIST_SMALL_FONT)) {
                menu->data.list.flags = flags | LIST_SMALL_FONT;
                return MENU_DRAW_NOTHING;
            }
        }
    }
    entry_index = selection_index = 0;
    maximum_text_width = (menu_width < maximum_text_width) ? (menu_width) : (maximum_text_width);
    if (menu->data.list.items[0].text != 0) {
        do {
            selected_entry = 0;
            if (focused) {
                selected_entry = menu->data.list.selected == selection_index;
            }
            selected_item =
                (struct MenuTextItem *)((u32)(entry_index * sizeof(struct MenuTextItem)) + (u32)menu->data.list.items);
            enabled = selected_item->action != 0;
            if (menu->data.list.flags & LIST_NO_HIGHLIGHT) {
                color = MENU_TEXT_COLOUR;
            } else if (selected_entry) {
                if (enabled) {
                    goto fade_timer;
                }
                color = MENU_OFF_SELECTED_COLOUR;
            } else if (enabled) {
            fade_timer:
                color = fade_menu_color(selected_item->fade_timer, -1, -1);

            } else {
                color = MENU_OFF_COLOUR;
            }
            text = msg_string(menu->data.list.items[entry_index].text);
            if (menu->data.list.items[entry_index].action == LIST_REFUSES) {
                text = msg_string(TEXT_UNKNOWN_NAME);
            }
            x = half_width - (measure_text_width(text, -1, glyphs) >> 1);
            if (menu->data.list.flags & LIST_LEFT) {
                x = 4;
            } else if (menu->data.list.flags & LIST_LEFT_IN_MIDDLE) {
                x = half_width - (maximum_text_width >> 1);
            }
            disable_font_color_codes();
            FontPrint(x + text_shadow_x, y + text_shadow_y, MENU_SHADOW_COLOUR, text, -1,
                      (s32)GetEffectTex(font_texture_index), glyphs);
            enable_font_color_codes();
            if (menu->data.list.flags & LIST_PLAIN) {
                disable_font_color_codes();
            }
            FontPrint(x, y, (long)color, text, -1, (s32)GetEffectTex(font_texture_index), glyphs);
            y += row_height;
            if (menu->data.list.items[entry_index].subtext != 0) {
                disable_font_color_codes();
                shadow_x = x + text_shadow_x;
                shadow_y = y + text_shadow_y;
                secondary_text = msg_string(menu->data.list.items[entry_index].subtext);
                FontPrint(shadow_x, shadow_y, MENU_SHADOW_COLOUR, secondary_text, -1,
                          (s32)GetEffectTex(font_texture_index), glyphs);
                if (!(menu->data.list.flags & LIST_PLAIN)) {
                    enable_font_color_codes();
                }
                FontPrint(x, y, (long)color, msg_string(menu->data.list.items[entry_index].subtext), -1,
                          (s32)GetEffectTex(font_texture_index), glyphs);
                y += row_height;
            }
            if (menu->data.list.flags & LIST_PLAIN) {
                enable_font_color_codes();
            }
            entry_index++;
            selection_index++;
        } while (menu->data.list.items[entry_index].text != 0);
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

extern int menu_fade_duration SDATA(menu_fade_duration);

/* The colour of an entry: for the first frames from col1 to col2, then col2. start: how long it is chosen already. -1
   gives the usual colours of a text and of the chosen text. */
int fade_menu_color(int start, int col1, int col2) {
    float t;

    if (start < 0) {
        start = 0;
    }
    if (col1 == -1) {
        col1 = MENU_TEXT_COLOUR;
    }
    if (col2 == -1) {
        col2 = MENU_SELECTED_COLOUR;
    }
    if (scale_game_frame_count(menu_fade_duration) >= start) {
        int a = scale_game_frame_count(menu_fade_duration);
        t = 1.0f - (float)(a - start) / (float)scale_game_frame_count(menu_fade_duration);
    } else {
        t = 1.0f;
    }
    return FastTweenColor(col1, col2, t);
}

/* ---- Grids of items: choosing ---- */

/* The page of a grid of items opens. If the grid is hidden now, the focus goes to the first grid above it that is not.
   focus_only is set when only the focus moves; then it does nothing. */
int enter_menu_item_grid(MenuScreen *screen, int focus_only) {
    int hidden = 0;
    int moved = 0;

    if (focus_only != 0) {
        return 0;
    }
    /* KEPT: one pointer per block; with one for the whole function the code is different. */
    {
        MenuSystem *menu = &menu_system;
        if (menu->head_is_locked != 0 && (screen->data.grid.flags & GRID_OF_HEAD)) {
            hidden = 1;
        }
        if (menu->clank_is_away != 0 && (screen->data.grid.flags & GRID_NEEDS_CLANK)) {
            hidden = 1;
        }
    }
    while (hidden) {
        MenuSystem *menu = &menu_system;
        moved = 1;
        screen = screen->data.grid.up;
        hidden = 0;
        if (menu->head_is_locked != 0 && (screen->data.grid.flags & GRID_OF_HEAD)) {
            hidden = 1;
        }
        if (menu->clank_is_away != 0 && (screen->data.grid.flags & GRID_NEEDS_CLANK)) {
            hidden = 1;
        }
    }
    if (moved) {
        MenuSystem *menu = &menu_system;
        menu->current->pending_focus = screen;
    }
    return 0;
}

#define SELECT_COOLDOWN 10 /* updates in which Cross does nothing after it has worked */
#define MAX_DRONES 6 /* Hero.drones */

/* A grid of items: the stick or the arrows choose a cell, and past the edge the focus goes to the grid next to it, or
   to the other side of this one. Between a grid of 3 columns and one of 5 the column is put right. Cross puts
   the item to use. If it is in use already Cross takes it off, but only from the head or the feet: something is always
   in the hand and on the back.
   Adapted from Lombyte's project (GPL-3.0): src/ui/menus/update_menu_grid_selection.c, update_menu_grid_selection. */
s32 update_menu_grid_selection(MenuScreen *grid) {
    s32 column_count;
    s32 row_count;
    s32 cursor;
    s32 row;
    s32 column_index;
    s32 column;
    s32 hidden;
    s32 next_rows;
    MenuPage *back_page;
    s32 total;
    s32 next_column_count;
    s32 next_columns;
    MenuScreen *next;
    MenuGridCell *entry;
    s32 slot;

    if (menu_system.current->focus != grid) {
        return 0;
    }
    if ((g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) && menu_system.close_locked == 0) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        back_page = menu_system.current->back;
        if (back_page != 0) {
            menu_system.next = back_page;
            return 0;
        } else if (menu_system.close_locked == 0) {
            return -1;
        }
    }

    column_count = grid->data.grid.cols;
    cursor = grid->data.grid.selected_cell;
    row_count = grid->data.grid.rows;
    row = cursor / column_count;
    column_index = cursor % column_count;
    column = column_index;

    /* Process every pressed direction in order; a page change can also adjust
       column before the following direction checks. */
    if (g_controller_state.pressed_unmasked & PAD_UP) {
        if (row != 0) {
            grid->data.grid.selected_cell -= column_count;
        } else if (grid->data.grid.up != 0) {
            next = grid;
            do {
                next = next->data.grid.up;
                next_rows = next->data.grid.rows;
                next_columns = next->data.grid.cols;
                hidden = 0;
                if (menu_system.head_is_locked != 0 && (next->data.grid.flags & GRID_OF_HEAD)) {
                    hidden = 1;
                }
                if (menu_system.clank_is_away != 0 && (next->data.grid.flags & GRID_NEEDS_CLANK)) {
                    hidden = 1;
                }
            } while (hidden);
            menu_system.current->pending_focus = next;
            if (next_columns == 5 && grid->data.grid.cols == 3) {
                column++;
            }
            if (next_columns == 3 && grid->data.grid.cols == 5) {
                column--;
                if (column > 2) {
                    column = 2;
                } else if (column < 0) {
                    column = 0;
                }
            }
            next->data.grid.selected_cell =
                (next_rows - 1) * next_columns + (column < next_columns - 1 ? column : next_columns - 1);
        } else if (!(grid->data.grid.flags & GRID_NO_WRAP)) {
            grid->data.grid.selected_cell = column_count * (row_count - 1) + cursor;
        }
    }

    if (g_controller_state.pressed_unmasked & PAD_DOWN) {
        if (row + 1 < row_count) {
            grid->data.grid.selected_cell = grid->data.grid.selected_cell + column_count;
        } else if (grid->data.grid.down != 0) {
            next = grid;
            do {
                next = next->data.grid.down;
                next_column_count = next->data.grid.cols;
                hidden = 0;
                if (menu_system.head_is_locked != 0 && (next->data.grid.flags & GRID_OF_HEAD)) {
                    hidden = 1;
                }
                if (menu_system.clank_is_away != 0 && (next->data.grid.flags & GRID_NEEDS_CLANK)) {
                    hidden = 1;
                }
            } while (hidden);
            menu_system.current->pending_focus = next;
            if (next_column_count == 5 && grid->data.grid.cols == 3) {
                column++;
            }
            if (next_column_count == 3 && grid->data.grid.cols == 5) {
                column--;
                if (column > 2) {
                    column = 2;
                } else if (column < 0) {
                    column = 0;
                }
            }
            next->data.grid.selected_cell = column < next_column_count - 1 ? column : next_column_count - 1;
        } else if (!(grid->data.grid.flags & GRID_NO_WRAP)) {
            grid->data.grid.selected_cell =
                grid->data.grid.selected_cell - grid->data.grid.cols * (grid->data.grid.rows - 1);
        }
    }

    if (g_controller_state.pressed_unmasked & PAD_LEFT) {
        if (column != 0) {
            grid->data.grid.selected_cell = grid->data.grid.selected_cell - 1;
        } else if (grid->data.grid.left != 0) {
            menu_system.current->pending_focus = grid->data.grid.left;
        } else if (!(grid->data.grid.flags & GRID_NO_WRAP)) {
            grid->data.grid.selected_cell += grid->data.grid.cols - 1;
        }
    }

    if (g_controller_state.pressed_unmasked & PAD_RIGHT) {
        if (column + 1 < column_count) {
            grid->data.grid.selected_cell = grid->data.grid.selected_cell + 1;
        } else if (grid->data.grid.right != 0) {
            menu_system.current->pending_focus = grid->data.grid.right;
        } else if (!(grid->data.grid.flags & GRID_NO_WRAP)) {
            grid->data.grid.selected_cell -= grid->data.grid.cols - 1;
        }
    }

    if (grid->data.grid.selected_cell != cursor || menu_system.current->pending_focus != 0) {
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, grid->moby);
    }

    if ((g_controller_state.pressed_unmasked & PAD_CROSS) &&
        ((grid->data.grid.flags ^ GRID_ONLY_SHOWS) & GRID_ONLY_SHOWS)) {
        if (menu_system.select_cooldown != 0) {
            return 0;
        }
        entry = &grid->data.grid.cells[grid->data.grid.selected_cell];
        if (entry->id != 0 && item_available[entry->id] != 0) {
            slot = item_info_table[entry->id].slot;
            Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, grid->moby);
            menu_system.select_cooldown = SELECT_COOLDOWN;
            if (menu_system.equipped[slot] == entry->id && slot != ITEM_IN_HAND && slot != ITEM_ON_BACK) {
                menu_system.equipped[slot] = 0;
            } else if (entry->id == ITEM_DRONE_DEVICE) {
                /* Never: noop_callback_p gives 0. It was the refill of the drones from the menu. */
                if (noop_callback_p(ITEM_DRONE_DEVICE) != 0 && menu_system.state == MENU_STATE_3) {
                    next_columns = noop_callback_p(ITEM_DRONE_DEVICE);
                    g_hero.refill_drones = 1;
                    total = g_hero.drones_ready + next_columns;
                    if (total > MAX_DRONES) {
                        total = MAX_DRONES;
                    }
                    g_hero.drones_ready = total;
                }
            } else {
                menu_system.equipped[slot] = entry->id;
            }
        } else {
            Moby_PlaySound(MENU_SOUND_REFUSE, MENU_SOUND_FLAGS, grid->moby);
        }
    }
    return 0;
}

/* A screen with nothing to do. */
int menu_update_noop(void) {
    return 0;
}

/* ---- Map and missions: buttons ---- */

/* MenuSystem.pending_buffer, by a name of its own: the game has the address of this byte in two ways. */
extern char animation_asset_read_active[];

/* The map closes: a map that was read in the meantime is marked as there, and one that is still being read is given
   up. */
int leave_map_screen(void) {
    int slot;

    if (cd_read_state.read_state == 0) {
        slot = level_map_selection.filling_slot;
        if (slot != -1) {
            animation_asset_read_active[0] = 0;
            level_map_selection.slot_id[slot] ^= MAP_SLOT_LOADING;
            level_map_selection.filling_slot = -1;
        }
    }
    if (cd_read_state.read_state != 0) {
        MenuSystem *menu = &menu_system;
        if (menu->pending_buffer != 0) {
            request_audio_stream_break();
            menu->pending_buffer = 0;
            level_map_selection.slot_id[level_map_selection.filling_slot] = -1;
            level_map_selection.filling_slot = -1;
        }
    }
    return 0;
}

extern u8 mission_menu_page[];
extern u8 map_menu_page[];
extern u8 gHaveMapOMatic[];
extern u8 level_visit_state[];
extern struct DiscFile map_screen_disc_entries[];
extern struct DiscFile map_screen_disc_entries_alt[];

extern s32 update_map_zoom_and_pan();
extern s32 find_level_in_map_order(s32 id);
extern s32 find_map_entry_slot();
extern s32 pick_map_slot_to_evict();
extern void move_map_entry_slot();
extern s32 get_free_map_slot();
extern s32 pick_next_map();
extern void compose_bitmap_from_mask();
extern void decode_map_mask();
extern void draw_menu_selection_marker(int x, int y, int done);
/* KEPT: its result is used here. */
extern s32 update_mission_list_r() __asm__("func_0020C7A0");

/* Where these are in a PictureFile. */
#define PICTURE_PALETTE 32
#define PICTURE_PIXELS (PICTURE_PALETTE + GS_PALETTE_SIZE)

/* MenuScreenWords.map_flags of the map screen. */
#define MAP_SCREEN_NO_BUTTONS 0x40
#define MAP_SCREEN_NO_TEXTURES 0x80

/* The map: Triangle goes back, Cross opens the missions, Circle shows the movie of the planet, and L1 and R1 go to the
   next planet. When the planet changes its map is unpacked and mixed with what the player has seen of it. While there
   is time it reads the maps that the player may look at next from the disc.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/ui/map/draw_map_screen.c, draw_map_screen. */
s32 DrawMapScreen(MenuScreen *screen) {
    s32 old_level;
    s32 place;
    s32 level;
    s32 id;
    s32 slot;
    s32 free_slot;
    MapHdr *hdr;
    u8 *map_image;
    u8 *unseen;
    s32 buffer;
    u8 *map_data;
    u8 *codes;
    u8 *picture0;
    u8 *pictures;
    u8 *picture1_pixels;
    u8 *picture2_pixels;
    s32 pick;
    s32 next;
    s32 stashed;
    struct DiscFile *map;

    update_map_zoom_and_pan();
    if (!(screen->data.raw.map_flags & MAP_SCREEN_NO_BUTTONS)) {
        old_level = level_map_selection.level;
        if (g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) {
            if (menu_system.close_locked == 0) {
                return 1;
            }
        }
        if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
            if (menu_system.current->back != 0) {
                menu_system.next = menu_system.current->back;
                return 0;
            } else if (menu_system.close_locked == 0) {
                return -1;
            }
        }
        if (g_controller_state.pressed_unmasked & PAD_CROSS) {
            menu_system.next = (MenuPage *)mission_menu_page;
        }
        if ((g_controller_state.pressed_unmasked & PAD_CIRCLE) && level_map_selection.level != 0) {
            menu_system.return_page = (MenuPage *)map_menu_page;
            menu_system.return_state = MENU_MAP;
            menu_system.close_request = MENU_CLOSE_MOVIE;
            menu_system.action_value = level_map_selection.level;
            Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, screen->moby);
            return 0;
        }
        place = find_level_in_map_order(level_map_selection.level);
        if (place >= 0) {
            if (g_controller_state.pressed_unmasked & PAD_R1) {
                if (place < LEVEL_COUNT) {
                    level = menu_level_indices[place + 1];
                    if (level != 0) {
                        level_map_selection.level = level;
                    }
                }
            }
            if ((g_controller_state.pressed_unmasked & PAD_L1) && place != 0) {
                if (menu_level_indices[place - 1] != 0) {
                    level_map_selection.level = menu_level_indices[place - 1];
                }
            }
        }
        if (level_map_selection.level != old_level) {
            Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
            update_mission_list_r();
        }
    }

    id = level_map_selection.level;
    if (gHaveMapOMatic[0] != 0) {
        id += MAP_WITH_SECRETS;
    }
    slot = find_map_entry_slot(id);
    if (level_map_selection.level != level_map_selection.loaded && slot != -1) {
        free_slot = pick_map_slot_to_evict();
        if (level_map_selection.slot[0] != 0 && free_slot > 0) {
            move_map_entry_slot(free_slot, 0);
            if (slot == 0) {
                slot = free_slot;
            }
        }
        fast_decompress(level_map_selection.slot[slot], level_map_selection.hdr);
        hdr = level_map_selection.hdr;
        unseen = (u8 *)hdr + hdr->unseen_offset;
        map_image = (u8 *)hdr + hdr->map_offset;
        buffer = acquire_menu_stream_buffer(0);
        if (buffer != 0) {
            map_data = (u8 *)level_map_selection.hdr;
            codes = map_data + hdr->codes_offset + 8;
            if (level_map_selection.level == g_current_level_index) {
                compose_bitmap_from_mask(map_image, unseen, map_image, level_map_selection.hidden);
            } else {
                if (level_visit_state[level_map_selection.level] != 0) {
                    load_map_chunk(buffer, map_coverage_pages + (level_map_selection.level << 11),
                                   map_data + hdr->mask_offset);
                } else {
                    decode_map_mask(buffer, codes, codes, map_data);
                }
                compose_bitmap_from_mask(map_image, unseen, map_image, buffer);
            }
        }
        if (!(screen->data.raw.map_flags & MAP_SCREEN_NO_TEXTURES)) {
            pictures = (u8 *)level_map_selection.hdr;
            /* Three PictureFiles that use the palette of the first. */
            picture0 = pictures + hdr->picture_offset[0];
            picture1_pixels = pictures + hdr->picture_offset[1] + PICTURE_PIXELS;
            picture2_pixels = pictures + hdr->picture_offset[2] + PICTURE_PIXELS;
            level_map_selection.tex0 =
                register_8bit_texture(7, 7, picture0 + PICTURE_PALETTE, picture0 + PICTURE_PIXELS,
                                      level_map_selection.tex_clut_vram, level_map_selection.tex0_vram);
            level_map_selection.tex1 =
                register_8bit_texture(7, 7, picture0 + PICTURE_PALETTE, picture1_pixels,
                                      level_map_selection.tex_clut_vram, level_map_selection.tex1_vram);
            level_map_selection.tex2 =
                register_8bit_texture(7, 7, picture0 + PICTURE_PALETTE, picture2_pixels,
                                      level_map_selection.tex_clut_vram, level_map_selection.tex2_vram);
            if (buffer != 0) {
                register_8bit_texture(9, 9, map_image, map_image, 0x3FF000, level_map_selection.map_image_vram);
            }
            flush_pending_texture_uploads();
        }
        if (buffer != 0) {
            release_menu_stream_buffer(buffer);
        }
        level_map_selection.slot[0] = (s32)unseen;
        level_map_selection.loaded = level_map_selection.level;
        update_map_icons(level_map_selection.level, 0);
    }

    if (cd_read_state.read_state == 0) {
        if (level_map_selection.filling_slot != -1) {
            menu_system.pending_buffer = 0;
            level_map_selection.slot_id[level_map_selection.filling_slot] ^= MAP_SLOT_LOADING;
            level_map_selection.filling_slot = -1;
        }
    }
    pick = -1;
    if (cd_read_state.read_state == 0) {
        pick = get_free_map_slot();
        if (pick != -1) {
            next = pick_next_map();
            if (next != -1) {
                stashed = (g_current_level_index + level_map_selection.stash_has_secrets == 0) ? 0 : MAP_WITH_SECRETS;
                if (stashed == next) {
                    stash_receive_data(level_map_selection.slot[pick], level_map_selection.stash_address, 0,
                                       level_map_selection.stash_size, 0);
                    level_map_selection.slot_size[pick] = level_map_selection.stash_size;
                } else {
                    if (next & MAP_WITH_SECRETS) {
                        map = &map_screen_disc_entries_alt[next ^ MAP_WITH_SECRETS];
                    } else {
                        map = &map_screen_disc_entries[next];
                    }
                    start_audio_stream_read(level_map_selection.slot[pick], map->sector, map->size);
                    menu_system.pending_buffer = 1;
                    level_map_selection.slot_size[pick] = (map->size << SECTOR_LOG2) >> 4;
                }
                level_map_selection.slot_id[pick] = next | MAP_SLOT_LOADING;
                level_map_selection.filling_slot = pick;
            }
        }
    }
    slot = find_map_entry_slot(id);
    if (level_map_selection.level != level_map_selection.loaded) {
        if (cd_read_state.read_state == 0 && slot == -1 && pick == slot) {
            pick_map_slot_to_evict(level_map_selection.loaded);
        }
    }
    return 0;
}

extern int selected_mission_id;
extern int selected_mission_index;
/* KEPT: called with one argument here. */
extern void update_mission_list_v(void *) __asm__("func_0020C7A0");

/* Where the list of the missions is made. */
#define MISSION_IDS ((int *)SCRATCHPAD)
#define MISSION_NUMBERS ((int *)(SCRATCHPAD + 256))

/* The list of missions opens: collects the missions of the planet (their ids go to the scratchpad) and takes the one
   that was chosen before. */
int enter_menu_mission_list(MenuScreen *screen) {
    int *count = &screen->data.missions.count; /* KEPT: with the field itself the code is different. */
    int *choice;

    update_mission_list_v(screen);
    *count = collect_mission_ids(MISSION_IDS, (void *)0, MISSION_NUMBERS, 1);
    choice = screen->data.missions.choice;
    choice += selected_level_index;
    if (*choice != -1) {
        selected_mission_id = MISSION_IDS[*choice];
        selected_mission_index = MISSION_NUMBERS[*choice];
    }
    return 0;
}

extern unsigned char level_available[];

/* The list of missions next to the map: L1 and R1 go to the next planet that is open, Up and Down choose a mission.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/ui/menus/fun_0021c4c0.c, FUN_0021c4c0. */
int update_menu_mission_list(MenuScreen *screen) {
    int old;
    int i;
    int old_choice;
    unsigned int pressed;
    int *choice;
    int *choices;

    {
        MenuScreen *focus = menu_system.current->focus;
        old = level_map_selection.level;
        if (focus != screen) {
            if (old < 20) {
                screen->data.missions.choice[old] = -1;
            }
            return 0;
        }
    }
    if ((g_controller_state.pressed_unmasked & (PAD_SELECT | PAD_R3 | PAD_START)) && menu_system.close_locked == 0) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_R1) {
        for (i = level_map_selection.level + 1; i < 20; i++) {
            if (level_available[i] != 0 || g_current_level_index == i) {
                level_map_selection.level = i;
                break;
            }
        }
    }
    if (g_controller_state.pressed_unmasked & PAD_L1) {
        for (i = level_map_selection.level - 1; i >= 0; i--) {
            if (level_available[i] != 0 || g_current_level_index == i) {
                level_map_selection.level = i;
                break;
            }
        }
    }
    if (level_map_selection.level != old) {
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
        update_mission_list_i();
    }
    if (screen->data.missions.count != 0) {
        pressed = g_controller_state.pressed_unmasked;
        choices = screen->data.missions.choice;
        old_choice = screen->data.missions.choice[level_map_selection.level];
        if (pressed & PAD_UP) {
            screen->data.missions.choice[level_map_selection.level] =
                (old_choice + screen->data.missions.count - 1) % screen->data.missions.count;
        }
        if (pressed & PAD_DOWN) {
            screen->data.missions.choice[level_map_selection.level] =
                (screen->data.missions.choice[level_map_selection.level] + 1) % screen->data.missions.count;
        }
        if (screen->data.missions.choice[level_map_selection.level] != old_choice) {
            Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
        }
        if ((pressed & (PAD_UP | PAD_DOWN)) || level_map_selection.level != old) {
            screen->data.missions.count = collect_mission_ids(MISSION_IDS, (void *)0, MISSION_NUMBERS, 1);
            choice = &choices[level_map_selection.level];
            selected_mission_id = MISSION_IDS[*choice];
            selected_mission_index = MISSION_NUMBERS[*choice];
        }
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        if (menu_system.current->back != 0) {
            menu_system.next = menu_system.current->back;
        } else if (menu_system.close_locked == 0) {
            return -1;
        }
    }
    return 0;
}

/* ---- Quick select: buttons, and what some other screens do when they open ---- */

extern int gameplay_event_frame_count MACRO_ADDR;

extern MoveUsage usage_stats[];

#define QUICK_SELECT_SLOTS 8

/* The eight places of the quick select: L1 and R1 choose a place, and Cross puts the item of the grid there, after
   taking it out of the place that it had. */
int update_menu_item_slots(MenuScreen *screen) {
    MenuScreen *grid = current_menu_page->focus;
    int item = grid->data.grid.cells[grid->data.grid.selected_cell].id;
    int old = screen->data.slots.cursor;
    PadState *pad = &g_controller_state;
    int i;

    if (pad->pressed_unmasked & PAD_R1) {
        screen->data.slots.cursor = (old + 1) % QUICK_SELECT_SLOTS;
    }
    if (pad->pressed_unmasked & PAD_L1) {
        screen->data.slots.cursor = (screen->data.slots.cursor + QUICK_SELECT_SLOTS - 1) % QUICK_SELECT_SLOTS;
    }
    if (screen->data.slots.cursor != old) {
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
    }
    if (item != 0 && item_available[item] != 0 && (pad->pressed_unmasked & PAD_CROSS)) {
        /* KEPT: the whole table; with a pointer to the row the code is different. */
        MoveUsage *usage = usage_stats;

        /* COUNT_USE, but with scale_game_frame_count. */
        if (usage[USAGE_QUICK_SELECT_SET].count < 0xFFFF) {
            usage[USAGE_QUICK_SELECT_SET].count++;
        }
        if (scale_game_frame_count(gameplay_event_frame_count) / USAGE_TIME_UNIT >
            usage[USAGE_QUICK_SELECT_SET].last_time) {
            usage[USAGE_QUICK_SELECT_SET].last_time =
                scale_game_frame_count(gameplay_event_frame_count) / USAGE_TIME_UNIT;
        }
        usage[USAGE_QUICK_SELECT_SET].level_mask =
            usage[USAGE_QUICK_SELECT_SET].level_mask | (1 << g_current_level_index) | USAGE_ANYWHERE;
        for (i = 0; i < QUICK_SELECT_SLOTS; i++) {
            if (screen->data.slots.items[i] == item) {
                break;
            }
        }
        if (i < QUICK_SELECT_SLOTS) {
            screen->data.slots.items[i] = 0;
        }
        screen->data.slots.items[screen->data.slots.cursor] = item;
        screen->data.slots.cursor = (screen->data.slots.cursor + 1) % QUICK_SELECT_SLOTS;
    }
    return 0;
}

/* The quick select screen opens: copies the eight items, and starts at the first free place. */
int enter_menu_item_slots(MenuScreen *screen) {
    int i;
    for (i = 0; i < QUICK_SELECT_SLOTS; i++) {
        screen->data.slots.items[i] = quick_select_items[i];
    }
    screen->data.slots.cursor = 0;
    if (screen->data.slots.items[0] != 0) {
        do {
            screen->data.slots.cursor++;
        } while (screen->data.slots.items[screen->data.slots.cursor] != 0 &&
                 screen->data.slots.cursor < QUICK_SELECT_SLOTS);
    }
    screen->data.slots.cursor %= QUICK_SELECT_SLOTS;
    return 0;
}

/* The quick select screen closes: the eight items are now the ones of the game. */
int leave_menu_item_slots(MenuScreen *screen) {
    int *from = screen->data.slots.items;
    int *to = quick_select_items;
    int i = QUICK_SELECT_SLOTS - 1;
    do {
        *to++ = *from++;
    } while (--i >= 0);
    return 0;
}

extern char heli_pack_label_text_ids[];
extern char no_helipack_menu_table[];

/* The table of the texts for the moves: with the Heli-Pack, or without it. */
int SelectHeliPackMenuTable(MenuScreen *screen) {
    screen->data.label.text_id = (gHaveHeliPack != 0) ? (int)heli_pack_label_text_ids : (int)no_helipack_menu_table;
    return 0;
}

extern int pause_memory_card_state NOT_SDA;

/* The memory card screen opens: no state was seen yet. */
int reset_pause_memory_card_state(void) {
    pause_memory_card_state = -1;
    return 0;
}

/* Gives the memory for pictures back: five buffers, all free. */
int reset_menu_graphics_buffers(void) {
    initialize_menu_stream_buffers(1);
    return 0;
}

/* ---- Sound ---- */

/* voice_pool.group_volume[VOLUME_SPEECH] */
extern int speech_volume __asm__("D_0013E6A0");

/* The sound screen closes (MenuScreen.leave): the speech gets as loud as the player has set the sounds. While the
   screen is open a change of a volume makes it as loud as the music. */
int set_pause_sound_volume(void) {
    speech_volume = (sound_volume * 8) / 10;
    return 0;
}

#define VOLUME_STEP 3

/* The sound screen: Up and Down choose a row, Left and Right change the volume of the sounds or of the music (0 to
   1024), and Cross on the third row changes between mono and stereo.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/textbin/ui/menus/audio/sound_options_menu.c,
   sound_options_menu. */
s32 sound_options_menu(MenuScreen *menu) {
    s32 previous_selection;
    s32 *sound_volume_ptr;
    s32 previous_music_volume;
    s32 previous_sound_volume;
    s32 scaled_sound_volume;

    if ((g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) && (menu_system_close_locked == 0)) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        MenuPage *back_page = menu_system.current->back;

        if (back_page != 0) {
            menu_system.next = back_page;
            return 0;
        } else if (menu_system.close_locked == 0) {
            return -1;
        }
    }
    previous_selection = menu->data.list.selected;
    if (g_controller_state.pressed_unmasked & PAD_UP) {
        menu->data.list.selected = (previous_selection + 2) % 3;
    }
    if (g_controller_state.pressed_unmasked & PAD_DOWN) {
        menu->data.list.selected = (menu->data.list.selected + 1) % 3;
    }
    if ((menu->data.list.selected != previous_selection) || (menu_system.current->pending_focus != 0)) {
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, menu->moby);
        if (menu->data.list.flags & LIST_CHOOSES_PLANET) {
            selected_level_index = menu_level_indices[menu->data.list.selected];
        }
    }
    previous_music_volume = music_volume;
    previous_sound_volume = sound_volume;
    sound_volume_ptr = &sound_volume;
    if (g_controller_state.held_unmasked & PAD_RIGHT) {
        if (menu->data.list.selected == 0) {
            sound_volume = (previous_sound_volume + VOLUME_STEP < VOICE_MAX_VOLUME + 1)
                               ? previous_sound_volume + VOLUME_STEP
                               : VOICE_MAX_VOLUME;
        }
        if (menu->data.list.selected == 1) {
            music_volume = (previous_music_volume + VOLUME_STEP < VOICE_MAX_VOLUME + 1)
                               ? previous_music_volume + VOLUME_STEP
                               : VOICE_MAX_VOLUME;
        }
    }
    if (g_controller_state.held_unmasked & PAD_LEFT) {
        if (menu->data.list.selected == 0) {
            sound_volume = (sound_volume - VOLUME_STEP <= 0) ? 0 : sound_volume - VOLUME_STEP;
        }
        if (menu->data.list.selected == 1) {
            music_volume = (music_volume - VOLUME_STEP <= 0) ? 0 : music_volume - VOLUME_STEP;
        }
    }
    if ((previous_music_volume != music_volume) || (previous_sound_volume != *sound_volume_ptr)) {
        voice_pool.group_volume[VOLUME_SOUNDS] = *sound_volume_ptr * 8 / 10;
        voice_pool.group_volume[VOLUME_SPEECH] = voice_pool.group_volume[VOLUME_MUSIC] = music_volume;
        voice_pool.group_volume[VOLUME_GROUP_3] = *sound_volume_ptr * 7 / 10;
        scaled_sound_volume = *sound_volume_ptr * 7 / 10;
        voice_pool.group_volume[VOLUME_GROUP_4] = scaled_sound_volume;
        voice_pool.group_volume[VOLUME_GROUP_5] = *sound_volume_ptr;
    }
    if (g_controller_state.pressed_unmasked & PAD_CROSS) {
        if (menu->data.list.selected == 2) {
            playback_mode = !playback_mode;
        }
        snd_SetPlaybackMode(!playback_mode);
        Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, menu->moby);
    }
    return 0;
}

#define BAR_FRAME_COLOUR 0x80696969
#define BAR_COLOUR 0x80383838

/* Draws the sound screen: two rows with a bar for the volume, and one with mono or stereo.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/textbin/ui/menus/audio/draw_sound_menu.c, draw_sound_menu. */
s32 DrawSoundMenu(MenuScreen *menu) {
    s32 center_x;
    s32 row_height;
    s32 label_right;
    s32 border_left;
    s32 slider_left;
    s32 slider_padding;
    s32 slider_length;
    s32 second_row;

    row_height = menu->height >> 2;
    center_x = menu->width >> 1;
    SetupGifPaging(0);
    label_right = center_x - 8;
    border_left = center_x + 7;
    slider_left = center_x + 9;
    slider_padding = center_x + 74;

    font_print_right(label_right, row_height - 8,
                     menu->data.list.selected == 0 ? MENU_SELECTED_COLOUR : MENU_TEXT_COLOUR,
                     msg_string(TEXT_SOUND_VOLUME), -1);
    append_screen_rect_packet(border_left, row_height - 8, menu->width - 63, row_height + 8, BAR_FRAME_COLOUR, 0);
    append_screen_rect_packet(slider_left, row_height - 6, menu->width - 65, row_height + 6, BAR_COLOUR, 0);
    slider_length = (menu->width - slider_padding) * sound_volume / VOICE_MAX_VOLUME;
    draw_hud_sprite_rect(GetIconFrame(HUD_ICON_MENU_PARTS, 8), slider_left << 4, (row_height - 6) << 4,
                         (center_x + 8 + slider_length) << 4, (row_height + 5) << 4, 0, 160, 496, 336, 128);

    second_row = row_height + row_height;
    font_print_right(label_right, second_row - 8,
                     menu->data.list.selected == 1 ? MENU_SELECTED_COLOUR : MENU_TEXT_COLOUR,
                     msg_string(TEXT_MUSIC_VOLUME), -1);
    append_screen_rect_packet(border_left, second_row - 8, menu->width - 63, second_row + 8, BAR_FRAME_COLOUR, 0);
    append_screen_rect_packet(slider_left, second_row - 6, menu->width - 65, second_row + 6, BAR_COLOUR, 0);
    slider_length = (menu->width - slider_padding) * music_volume / VOICE_MAX_VOLUME;
    draw_hud_sprite_rect(GetIconFrame(HUD_ICON_MENU_PARTS, 9), slider_left << 4, (second_row - 6) << 4,
                         (center_x + 8 + slider_length) << 4, (second_row + 5) << 4, 0, 160, 496, 336, 128);

    second_row += row_height;
    font_print_right(label_right, second_row - 8,
                     menu->data.list.selected == 2 ? MENU_SELECTED_COLOUR : MENU_TEXT_COLOUR,
                     msg_string(TEXT_TOGGLE_STEREO), -1);
    FontPrintNormal(center_x + 8, second_row - 8, MENU_TEXT_COLOUR,
                    msg_string(playback_mode != 0 ? TEXT_STEREO : TEXT_MONO), -1);
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* ---- Help messages ---- */

extern int help_history_count MACRO_ADDR;
extern struct MenuTextItem help_history_menu_items[];

extern u16 message_id_code_table_b[][2];

/* Makes the list of the help messages that the player has had, the newest first. */
int build_help_history_list(void) {
    int i;
    for (i = 0; i < help_history_count;) {
        int next = i + 1;
        unsigned char message;
        help_history_menu_items[i].action = 1;
        message = help_history[help_history_count - next];
        help_history_menu_items[i].text = message_id_code_table_b[message][0];
        i = next;
    }
    help_history_menu_items[help_history_count].text = 0;
    return 0;
}

/* A screen closes: nothing to do. */
int menu_leave_noop(void) {
    return 0;
}

extern int help_text_read_destination;

/* MenuScreenWords.load_state of the help screen. */
enum HelpTextLoad {
    HELP_TEXT_WAITS = 0, /* for the disc */
    HELP_TEXT_LOADING = 1,
    HELP_TEXT_READY = 2,
    HELP_TEXT_FAILED = 3
};

/* The help screen of the title opens. The texts of the help are not in the memory then, so it reads them from the
   disc, to the place of some of the buffers, and stays hidden until they are there. */
int enter_menu_help_text(MenuScreen *screen) {
    int i;
    MenuSystem *menu;
    initialize_menu_stream_buffers(1);
    screen->data.raw.saved_text_table = 0;
    screen->data.raw.saved_text_count = 0;
    menu = &menu_system;
    for (i = 0; i < MENU_BUFFERS; i++) {
        if (menu_stream_buffers[i].address != 0 &&
            (unsigned int)menu_stream_buffers[i].address < (unsigned int)menu->picture_buffer) {
            menu_stream_buffers[i].flags |= MENU_BUFFER_TAKEN;
        }
    }
    screen->data.raw.load_state = HELP_TEXT_WAITS;
    if (cd_read_state.read_state == 0) {
        if (start_audio_stream_read(help_text_read_destination, disc_table.help_text.sector,
                                    disc_table.help_text.size) != 0) {
            screen->data.raw.load_state = HELP_TEXT_LOADING;
        } else {
            screen->data.raw.load_state = HELP_TEXT_FAILED;
        }
    }
    screen->flags |= MENU_SCREEN_HIDDEN;
    return 0;
}

extern int help_msgs MACRO_ADDR;
extern int help_msg_count;

/* The help screen closes: gives the memory back, and puts back the texts that were there before. */
int restore_menu_help_text(MenuScreen *screen) {
    if (cd_read_state.read_state != 0 && screen->data.raw.load_state == HELP_TEXT_LOADING) {
        request_audio_stream_break();
    }
    initialize_menu_stream_buffers(1);
    {
        int texts = screen->data.raw.saved_text_table;
        if (texts != 0) {
            int count = screen->data.raw.saved_text_count;
            help_msgs = texts;
            help_msg_count = count;
        }
    }
    return 0;
}

/* KEPT: the number of texts, read through a pointer of its own; the loop of the game has a second copy of the
   address. */
static inline int help_text_count(void) {
    HelpState *help = (HelpState *)g_help_state;
    return help->count;
}

/* Waits for the texts of the help: takes the part for the language of the game, uses it in place of the texts that
   were there, and shows the screen. */
int update_menu_help_text_load(MenuScreen *screen) {
    switch (screen->data.raw.load_state) {
        case HELP_TEXT_WAITS:
            if (cd_read_state.read_state == 0) {
                if (start_audio_stream_read(help_text_read_destination, disc_table.help_text.sector,
                                            disc_table.help_text.size) != 0) {
                    screen->data.raw.load_state = HELP_TEXT_LOADING;
                } else {
                    screen->data.raw.load_state = HELP_TEXT_FAILED;
                }
            }
            break;
        case HELP_TEXT_LOADING:
            if (cd_read_state.read_state == 0) {
                MenuSystem *menu = &menu_system;
                /* The file starts with the place of the part for each language. */
                int *file = (int *)menu->help_text_buffer;
                int *part = (int *)((char *)file + file[g_game_language]);
                int count = *part++;
                int size = *part++;
                HelpState *help;
                HelpText *texts;
                int i;

                copy_memory_aligned(file, part, ((size + 3) & ~3) - 8);
                help = (HelpState *)g_help_state;
                screen->data.raw.saved_text_table = help_msgs;
                screen->data.raw.saved_text_count = help->count;
                help->count = count;
                texts = (HelpText *)menu->help_text_buffer;
                help_msgs = (int)texts;
                for (i = 0; i < help_text_count(); i++) {
                    int start = (int)texts - 8;
                    texts[i].text += start;
                }
                screen->flags &= ~MENU_SCREEN_HIDDEN;
                screen->data.raw.load_state = HELP_TEXT_READY;
            }
            break;
        case HELP_TEXT_READY:
        case HELP_TEXT_FAILED:
            break;
    }
    return 0;
}

/* ---- Lists and grids: drawing ---- */

/* KEPT: other argument types. */
extern void FontPrintWindow_a(void *, long, char *, int, int, unsigned char *) __asm__("func_001F7070");

/* Draws a list of texts that can be longer than the panel, with a second line under some, and a mark before each for
   skill points and languages. It scrolls so that the chosen entry can be seen. Returns 1 to not draw the frame in
   which it jumped there.
   Adapted from Lombyte's project (GPL-3.0) for PAL: ui/menus/fun_0021d4a8.c, FUN_0021d4a8. */
int draw_menu_text_list(MenuScreen *menu) {
    int size;
    int font_number;
    int focused;
    unsigned char *metrics;
    int count;
    struct MenuTextItem *entry;
    int row_height;
    int texture;
    int i;
    int selected;
    int enabled;
    int color;
    char *text;
    int end;
    int y;

    size = 12;
    font_number = EFFECT_TEXTURE_FONT;
    metrics = normal_font_metrics;
    focused = current_menu_page->focus == menu;
    if (menu->data.list.flags & LIST_LARGE_FONT) {
        size = 14;
        font_number = EFFECT_TEXTURE_FONT_LARGE;
        metrics = large_font_metrics;
    }
    if (menu->data.list.flags & LIST_SMALL_FONT) {
        size = 10;
        font_number = EFFECT_TEXTURE_FONT_SMALL;
        metrics = small_font_metrics;
    }
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    SetupGifPaging(0);

    count = 0;
    entry = menu->data.list.items;
    while (entry->text != 0) {
        entry++;
        count++;
    }
    if (menu->data.list.flags & LIST_FIXED_ROWS) {
        row_height = size + 3;
    } else {
        row_height = menu->height / (count + 1);
    }
    y = row_height - size / 2;
    {
        FontWindow box = {4, menu->height - 4, 0, menu->width - 2, 0, y - menu->data.list.scroll, 0, 0, size + 2};

        texture = GetEffectTex(font_number);
        for (i = 0; menu->data.list.items[i].text != 0; i++) {
            selected = 0;
            if (focused && menu->data.list.selected == i) {
                selected = 1;
            }
            enabled = menu->data.list.items[i].action != 0;
            if (menu->data.list.flags & LIST_NO_HIGHLIGHT) {
                color = MENU_TEXT_COLOUR;
            } else if (selected) {
                color = enabled ? MENU_SELECTED_COLOUR : MENU_OFF_SELECTED_COLOUR;
            } else {
                color = enabled ? MENU_TEXT_COLOUR : MENU_OFF_COLOUR;
            }
            if (!(menu->data.list.flags & LIST_NEVER_SCROLLS) && selected && box.y < 4) {
                menu->data.list.scroll -= 4;
            }
            text = msg_string(menu->data.list.items[i].text);
            box.x = (menu->data.list.flags & (LIST_SKILL_POINTS | LIST_LANGUAGES)) ? 32 : 4;
            if (menu->data.list.flags & LIST_CENTER) {
                box.flags = FONT_WINDOW_CENTER_X;
                box.x = menu->width >> 1;
            }
            if (selected) {
                disable_font_color_codes();
            }
            FontPrintWindow_a(&box, color, text, -1, texture, metrics);
            if (selected) {
                enable_font_color_codes();
            }
            if (menu->data.list.flags & LIST_SKILL_POINTS) {
                draw_menu_selection_marker(15, box.y + 9, gSkillPoints[i] != 0);
            }
            if (menu->data.list.flags & LIST_LANGUAGES) {
                draw_menu_selection_marker(15, box.y + 9, g_game_language == menu->data.list.items[i].param.value);
            }
            box.y += box.text_height;
            if (menu->data.list.items[i].subtext != 0) {
                text = msg_string(menu->data.list.items[i].subtext);
                box.x = 20;
                FontPrintWindow_a(&box, color, text, -1, texture, metrics);
                box.y += row_height;
            }
            box.y += 8;
            if (!(menu->data.list.flags & LIST_NEVER_SCROLLS) && selected) {
                end = box.y + box.text_height;
                if (box.bottom < end) {
                    if (menu->data.list.flags & LIST_SCROLLS_AT_ONCE) {
                        menu->data.list.scroll += end - box.bottom;
                    } else {
                        menu->data.list.scroll += 4;
                    }
                }
            }
        }
    }
    DoGifPaging();
    if (menu->data.list.flags & LIST_SCROLLS_AT_ONCE) {
        menu->data.list.flags ^= LIST_SCROLLS_AT_ONCE;
        return MENU_DRAW_NOTHING;
    }
    return MENU_DRAW_CORNER;
}

extern f32 menu_grid_icon_width SDATA(menu_grid_icon_width);
extern f32 menu_grid_icon_height SDATA(menu_grid_icon_height);

s32 draw_menu_item_grid(MenuScreen *grid);

/* Added to the frame of the icon of an item. */
enum ItemIconFrame { ICON_IN_USE = 1, ICON_LOCKED = 2, ICON_GOLD = 4 };

/* Draws a grid of items: the icon of each one that the player has, and a frame round the chosen cell that gets
   lighter and darker. An item in use, a gold weapon and an item that cannot be used now have other pictures.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/ui/menus/fun_0021d948.c,
   draw_menu_item_grid. */
s32 draw_menu_item_grid(MenuScreen *grid) {
    PanelMobyPvars *pvars;
    MenuGridCell *cell;
    s32 focused;
    f32 start_x, column_step, start_y, y, row_step, x;
    f32 scale;
    s32 largest_dimension;
    s32 icon_width, icon_height;
    s32 i, j;
    s32 left, top, right, bottom;
    s32 id, frame_offset;
    u32 color;

    pvars = (PanelMobyPvars *)((Moby *)grid->moby)->pvars;
    focused = menu_system.current->focus == grid;
    cell = grid->data.grid.cells;
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(0));
    SetupGifPaging(0);

    if (grid->data.grid.cols >= 2) {
        start_x = grid->data.grid.margin_x;
        column_step = (menu_grid_icon_width) +
                      (pvars->width - (start_x + start_x) - (menu_grid_icon_width)*grid->data.grid.cols) /
                          (grid->data.grid.cols - 1);
    } else {
        column_step = 0.0f;
        start_x = (pvars->width - (menu_grid_icon_width)) * 0.5f;
    }

    if (grid->data.grid.flags & GRID_FIXED_ROWS) {
        row_step = (menu_grid_icon_height) + 0.15f;
        start_y = grid->data.grid.margin_y;
    } else if (grid->data.grid.rows >= 2) {
        start_y = grid->data.grid.margin_y;
        row_step = (menu_grid_icon_height) +
                   (pvars->height - (start_y + start_y) - (menu_grid_icon_height)*grid->data.grid.rows) /
                       (grid->data.grid.rows - 1);
    } else {
        row_step = 0.0f;
        start_y = (pvars->height - (menu_grid_icon_height)) * 0.5f;
    }

    largest_dimension = grid->height;
    if (largest_dimension < grid->width) {
        largest_dimension = grid->width;
    }
    scale = (f32)(largest_dimension << 4) / (pvars->height < pvars->width ? pvars->width : pvars->height);
    icon_width = scale * (menu_grid_icon_width);
    icon_height = scale * (menu_grid_icon_height);

    y = start_y;
    for (i = 0; i < grid->data.grid.rows; i++) {
        x = start_x;
        for (j = 0; j < grid->data.grid.cols; j++) {
            top = scale * y;
            bottom = top + icon_height;
            left = scale * x;
            right = left + icon_width;
            if (focused && grid->data.grid.selected_cell == cell - grid->data.grid.cells) {
                color = PULSE_COLOUR;
                append_screen_rect_packet(left - ICON_FRAME, top - ICON_FRAME, right + ICON_FRAME, bottom + ICON_FRAME,
                                          color, 1);
                append_screen_rect_packet(left - ICON_FRAME_INSIDE, top - ICON_FRAME_INSIDE, right + ICON_FRAME_INSIDE,
                                          bottom + ICON_FRAME_INSIDE, panel_clear_color, 1);
            }
            if (cell->kind == 0 ? item_available[cell->id] : gSpecialItems[cell->id]) {
                frame_offset = 0;
                if ((u16)cell->kind == 0) {
                    id = cell->id;
                    if (menu_system.equipped[item_info_table[id].slot] == id &&
                        !(grid->data.grid.flags & GRID_NO_FRAME)) {
                        frame_offset = ICON_IN_USE;
                    }
                    if (frame_offset == 0) {
                        frame_offset = gold_weapon_purchased[id] ? ICON_GOLD : 0;
                    }
                    if (menu_system.head_is_locked != 0 && (grid->data.grid.flags & GRID_OF_HEAD)) {
                        frame_offset = ICON_LOCKED;
                    }
                    if (menu_system.clank_is_away != 0 && (grid->data.grid.flags & GRID_NEEDS_CLANK)) {
                        frame_offset = ICON_LOCKED;
                    }
                }
                draw_hud_sprite_subpixel(GetIconFrame(cell->icon, cell->frame + frame_offset), left, top, icon_width,
                                         icon_height, 128);
            }
            cell++;
            x += column_step;
        }
        y += row_step;
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

extern unsigned char hero_vehicle_mode NOT_SDA;

/* KEPT: a function of its own that gives a short; written in place the code has no branch. */
static inline short save_entry_action(void) {
    if (hero_vehicle_mode != HERO_AS_CLANK) {
        return LIST_OPENS_PAGE;
    }
    return LIST_DOES_NOTHING;
}

/* ---- The main page ---- */

/* The main page of the menu opens: its first entry does nothing while Clank is on his own. */
int enter_menu_main_page(MenuScreen *screen) {
    struct MenuTextItem *first = screen->data.raw.entries;
    first->action = save_entry_action();
    return 0;
}

extern int menu_preview_slot_draw_enabled[];

/* MenuPreviewSceneData.attachments[0], as a number in the row of mobys. */
#define PREVIEW_ATTACHMENT 7

/* Draws Ratchet and what he wears. Some things are left out in the frames 77 to 145 of one animation. */
int draw_menu_preview_objects(MenuScreen *screen) {
    int i;

    for (i = 0; i < MENU_PREVIEW_MOBYS; i++) {
        /* KEPT: slots[i]; by its index the sum is the other way round, here and at the end. */
        int offset = i * 4;
        char *slots = (char *)screen->data.raw.slots;
        if (*(int *)(slots + offset) == 0) {
            continue;
        }
        if (screen->data.scene.hidden_frames[i] != 0) {
            continue;
        }
        if (menu_preview_slot_draw_enabled[i] == 0) {
            continue;
        }
        if (i == PREVIEW_ATTACHMENT &&
            ((Moby **)screen->data.raw.slots)[PREVIEW_ATTACHMENT]->oclass == MOBY_CLASS_MINE_74) {
            Moby *hero = ((Moby **)screen->data.raw.slots)[0];
            if (hero->seq != hero->next_seq) {
                continue;
            }
        }
        switch (i) {
            case 1:
            case 2:
            case 3:
            case 5:
            case 6:
            case 10:
            case 11:
            case 12: {
                Moby *hero = ((Moby **)screen->data.raw.slots)[0];
                if ((*(long *)&hero->frame & 0xFFFF0000L) == 0x99990000L && hero->frame >= 77 && hero->frame < 146) {
                    continue;
                }
                break;
            }
        }
        {
            char *slots = (char *)screen->data.raw.slots;
            int offset = i * 4;
            DrawMobyList(*(int *)(slots + offset), 1);
        }
    }
    return MENU_DRAW_KEEP_SHAPE;
}

/* A screen with nothing to draw. */
int menu_draw_noop(void) {
    return 0;
}

/* ---- Items that turn round, and their ammo ---- */

/* MenuItemPreviewData.state */
enum ItemPreviewState {
    PREVIEW_START = 0,
    PREVIEW_EMPTY = 1, /* no moby for this item */
    PREVIEW_CREATE = 2,
    PREVIEW_SHOWN = 3
};

/* A screen with an item that turns round opens. */
int enter_item_preview(MenuScreen *screen) {
    screen->data.preview.rotation_angle = DEG(180);
    screen->data.preview.state = PREVIEW_START;
    screen->data.preview.moby = 0;
    screen->data.preview.second_moby = 0;
    return 0;
}

/* The screen with the item closes: removes its mobys. */
int clear_menu_preview_pair(MenuScreen *screen) {
    screen->data.preview.moby = (Moby *)delete_moby((int)screen->data.preview.moby);
    screen->data.preview.second_moby = (Moby *)delete_moby((int)screen->data.preview.second_moby);
    return 0;
}

extern void rotate_item_preview_moby(struct Moby *);

/* Shows the ammo of the chosen item in front of the camera. When another item is chosen its ammo takes the place and
   the turn of the one before; an item without ammo shows none. */
int update_ammo_preview_moby(MenuScreen *screen) {
    MenuScreen *grid = current_menu_page->focus;
    int item = grid->data.grid.cells[grid->data.grid.selected_cell].id;
    short old;
    ItemInfo *info;
    short want;

    old = screen->data.preview.moby != 0 ? screen->data.preview.moby->oclass : -1;
    info = item_info_table + item;
    want = info->ammo_class;
    if (want != -1 && old == -1) {
        Moby *moby = create_menu_preview_moby(want);

        if (moby != 0) {
            CameraSystem *camera = &gCamera;

            screen->data.preview.moby = moby;
            moby->flags = 0;
            moby->pos.x = camera->pos.f[0] + 6.0f;
            moby->pos.y = camera->pos.f[1];
            moby->pos.z = camera->pos.f[2] - 0.3f;
            moby->rot.z = DEG(180);
            moby->update = rotate_item_preview_moby;
            *(void **)moby->pvars = screen;
        }
    } else if (want == -1) {
        screen->data.preview.moby = (Moby *)delete_moby((int)screen->data.preview.moby);
    } else if (old != want) {
        Moby *moby = create_menu_preview_moby(want);

        if (moby != 0) {
            Moby *before;

            moby->flags = 0;
            before = screen->data.preview.moby;
            qcopy(&moby->pos, &before->pos);
            qcopy(&moby->rot, &before->rot);
            moby->update = before->update;
            *(void **)moby->pvars = screen;
        }
        delete_moby((int)screen->data.preview.moby);
        screen->data.preview.moby = moby;
    }
    return 0;
}

extern void set_menu_text_window(void *, MenuScreen *);

/* Draws the ammo of the chosen item, or the text that it uses none. Nothing for an item that the player does not
   have. */
int draw_ammo_preview_screen(MenuScreen *screen) {
    FontWindow window;
    MenuScreen *grid = current_menu_page->focus;

    if (item_available[grid->data.grid.cells[grid->data.grid.selected_cell].id] == 0) {
        return 0;
    }
    if (screen->data.preview.moby != 0) {
        DrawMobyList((int)screen->data.preview.moby, 1);
        if (screen->data.preview.second_moby != 0) {
            DrawMobyList((int)screen->data.preview.second_moby, 1);
        }
        return MENU_DRAW_MIDDLE;
    }
    SetupGifPaging(0);
    set_menu_text_window(&window, screen);
    window.line_height = 16;
    window.flags = FONT_WINDOW_CENTER_X | FONT_WINDOW_CENTER_Y;
    font_print_window_regular(&window, MENU_TEXT_COLOUR, msg_string(TEXT_USES_NO_AMMO), -1);
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* The update of the moby of the ammo: it turns round. */
void rotate_item_preview_moby(struct Moby *moby) {
    moby->rot.z = FastAddRots(moby->rot.z, 0.01f);
}

/* The variables of a moby that shows an item. */
typedef struct {
    MenuScreen *screen;
    u8 pad4[8];
    s32 item;
} ItemPreviewVars;

/* Where the moby of an item stands, from the camera. */
typedef struct {
    f32 side_x; /* for a screen with PREVIEW_AT_SIDE */
    f32 x;
    f32 y;
    f32 z;
    f32 rotation_x;
    f32 rotation_y;
    f32 side_offset; /* the place that it turns round, 0 for its own middle */
    f32 forward_offset;
} ItemPreviewPlacement;
extern ItemPreviewPlacement preview_placements[];

/* MenuItemPreviewData.flags */
#define PREVIEW_AT_SIDE 1

extern s32 g_hero_equipped_item_id[];
extern s32 active_decode_buffer MACRO_ADDR;
extern u8 resident_class_slot_by_id[];
extern void update_item_preview_transform();

/* The animation of the Heli-Pack in which its blades turn; the others are still in animation 1. */
#define HELIPACK_BLADES 6
#define HELIPACK_TURNS 8 /* how often a new one turns its blades */

/* Shows the moby of the chosen item and lets it turn. For an item for the hand the class is loaded first.
   A pack is shown together with the plain pack.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/fun_0021e230.c, update_item_preview_binding. */
s32 update_item_preview_binding(MenuScreen *preview) {
    MenuScreen *grid;
    Moby *moby;
    Moby *secondary_moby;
    s32 item_index;
    s32 previous_class;
    s32 oclass;
    s32 slot;
    s32 on_back;
    s32 load_class;
    s32 at_side;
    s32 animation_index;
    s32 last_animation;
    Moby *source_moby;
    s32 on_head;
    ItemPreviewVars *preview_vars;
    s32 on_feet;
    s32 not_heli_pack;
    f32 camera_x;
    ItemPreviewVars *secondary_vars;
    f32 position_x;

    grid = menu_system.current->focus;
    item_index = grid->data.grid.cells[grid->data.grid.selected_cell].id;
    if (preview->data.preview.moby != 0) {
        previous_class = preview->data.preview.moby->oclass;
    } else {
        previous_class = -1;
    }
    load_class = 0;
    oclass = item_info_table[item_index].oclass;
    if (item_index == ITEM_DRONE_DEVICE) {
        oclass = MOBY_CLASS_DRONE;
    }
    preview->data.preview.rotation_angle = FastAddRots(preview->data.preview.rotation_angle, 0.01f);
    slot = item_info_table[item_index].slot;
    on_head = slot == ITEM_ON_HEAD;
    on_back = slot == ITEM_ON_BACK;
    on_feet = slot == ITEM_ON_FEET;
    if (!on_head && !on_back && !on_feet) {
        load_class = 1;
    }
    if (item_index == ITEM_DRONE_DEVICE) {
        load_class = 0;
    }
    at_side = preview->data.preview.flags & PREVIEW_AT_SIDE;
    switch (preview->data.preview.state) {
        case PREVIEW_START:
            preview->data.preview.state = PREVIEW_EMPTY;
            break;
        case PREVIEW_EMPTY:
            if (oclass != -1) {
                preview->data.preview.state = PREVIEW_CREATE;
            }
            break;
        case PREVIEW_CREATE:
            if (oclass == -1) {
                preview->data.preview.state = PREVIEW_EMPTY;
                break;
            }
            if (load_class) {
                if (g_hero_equipped_item_id[0] != 0 && oclass != g_hero_equipped_item_id[0]) {
                    noop_callback_q(0, 0);
                }
                if (oclass != menu_system.hand_class) {
                    select_world_object_resource_tables(oclass, menu_system.resource_table_toggle == 0);
                    menu_system.last_resource_table_toggle = active_decode_buffer;
                    menu_system.loaded_class = oclass;
                    menu_system.preview_class = oclass;
                    moby_class_resources[resident_class_slot_by_id[oclass]]->sound_count = 0;
                }
            }
            moby = create_menu_preview_moby(oclass);
            not_heli_pack = item_index ^ ITEM_HELI_PACK;
            if (not_heli_pack == 0) {
                animation_index = HELIPACK_BLADES;
            } else {
                animation_index = 1;
            }
            if (moby != 0) {
                if (load_class && gold_weapon_purchased[item_index] != 0) {
                    noop_callback_r(moby, preview->moby);
                }
                preview->data.preview.moby = moby;
                moby->flags = 0;
                camera_x = gCamera.pos.f[0];
                if (at_side) {
                    position_x = camera_x + preview_placements[item_index].side_x;
                } else {
                    position_x = camera_x + preview_placements[item_index].x;
                }
                moby->pos.x = position_x;
                moby->pos.y = gCamera.pos.f[1] + preview_placements[item_index].y;
                moby->pos.z = gCamera.pos.f[2] + preview_placements[item_index].z;
                moby->rot.x = preview_placements[item_index].rotation_x;
                moby->rot.y = preview_placements[item_index].rotation_y;
                moby->rot.z = DEG(180);
                moby->update = update_item_preview_transform;
                preview_vars = (ItemPreviewVars *)moby->pvars;
                preview_vars->screen = preview;
                preview_vars->item = item_index;
                last_animation = moby->pclass->seq_count - 1;
                if (animation_index < last_animation) {
                    last_animation = animation_index;
                }
                MobySetAnimation(moby, last_animation, 0);
            }
            if (on_back && moby != 0) {
                moby = create_menu_preview_moby(item_info_table[ITEM_PLAIN_PACK].oclass);
                if (moby != 0) {
                    moby->flags = 0;
                    source_moby = preview->data.preview.moby;
                    qcopy(&moby->pos, &source_moby->pos);
                    qcopy(&moby->rot, &source_moby->rot);
                    preview->data.preview.second_moby = moby;
                    moby->update = update_item_preview_transform;
                    secondary_vars = (ItemPreviewVars *)moby->pvars;
                    secondary_vars->item = item_index;
                    secondary_vars->screen = preview;
                    MobySetAnimation(moby,
                                     (animation_index < moby->pclass->seq_count - 1) ? animation_index
                                                                                     : moby->pclass->seq_count - 1,
                                     0);
                }
            }
            preview->data.preview.state = PREVIEW_SHOWN;
            break;
        case PREVIEW_SHOWN:
            if (previous_class != oclass) {
                preview->data.preview.moby = (Moby *)delete_moby((int)preview->data.preview.moby);
                preview->data.preview.second_moby = (Moby *)delete_moby((int)preview->data.preview.second_moby);
                preview->data.preview.state = PREVIEW_CREATE;
            }
            break;
    }
    return 0;
}

/* Draws the mobys of the chosen item, if the player has it. */
int draw_available_item_preview_mobys(MenuScreen *screen) {
    MenuScreen *grid = current_menu_page->focus;
    Moby *moby;

    if (item_available[grid->data.grid.cells[grid->data.grid.selected_cell].id] == 0) {
        return 0;
    }
    moby = screen->data.preview.moby;
    if (moby != 0) {
        DrawMobyList((int)moby, 1);
    }
    moby = screen->data.preview.second_moby;
    if (moby != 0) {
        DrawMobyList((int)moby, 1);
    }
    return MENU_DRAW_MIDDLE;
}

/* The update of the moby of an item: turns it round, round the place that is given for this item.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/update_item_preview_transform.c, update_item_preview_transform. */
void update_item_preview_transform(Moby *moby) {
    MenuScreen *screen = ((ItemPreviewVars *)moby->pvars)->screen;
    s32 item = ((ItemPreviewVars *)moby->pvars)->item;
    f32 side_offset;
    f32 forward_offset;
    f32 cosine;
    f32 sine;
    f32 back_offset;
    s32 flags = screen->data.preview.flags;
    f32 camera_x;
    f32 x;

    moby->rot.z = screen->data.preview.rotation_angle;
    camera_x = gCamera.pos.f[0];
    x = (flags & PREVIEW_AT_SIDE) ? camera_x + preview_placements[item].side_x : camera_x + preview_placements[item].x;
    moby->pos.x = x;
    moby->pos.y = gCamera.pos.f[1] + preview_placements[item].y;
    moby->pos.z = gCamera.pos.f[2] + preview_placements[item].z;
    forward_offset = preview_placements[item].forward_offset;
    side_offset = preview_placements[item].side_offset;
    cosine = FastCos(moby->rot.z);
    back_offset = -forward_offset;
    sine = FastSin(moby->rot.z);
    moby->pos.x += back_offset * sine + side_offset * cosine;
    moby->pos.y += forward_offset * cosine + side_offset * sine;
}

/* ---- The question to quit ---- */

extern int memory_card_save_requests;
extern int space_load_level MACRO_ADDR;
extern int space_load_pending MACRO_ADDR;

/* The buttons of the question to quit the game: Circle quits to the title screen, the others as in Pause_PageInput. */
int update_quit_question(MenuScreen *screen) {
    int pressed = g_controller_state.pressed_unmasked;

    if (pressed & PAD_MENU_CLOSE) {
        if (screen->data.list.flags & LIST_CHOOSES_PLANET) {
            selected_level_index = g_current_level_index;
        }
        return -1;
    }
    if (pressed & PAD_TRIANGLE) {
        MenuPage *back;
        if (screen->data.list.flags & LIST_CHOOSES_PLANET) {
            selected_level_index = g_current_level_index;
        }
        back = menu_system.current->back;
        if (back != 0) {
            menu_system.next = back;
            return 0;
        }
        if (menu_system.close_locked == 0) {
            return -1;
        }
    }
    if (g_controller_state.pressed_unmasked & PAD_CIRCLE) {
        memory_card_save_requests = 0;
        space_load_level = -1;
        space_load_pending = 1;
        frame_drawing_stops = 1;
    }
    return 0;
}

/* Draws the question to quit the game, with the two answers under each other. */
int DrawQuitGameMenu(MenuScreen *screen) {
    FontWindow window;
    int width = screen->width;
    int height = screen->height;
    int middle;
    int title_y, no_y, yes_y;
    int answer_width, yes_width, x;

    libc_memset(&window, 0, sizeof(window));
    middle = width / 2;
    title_y = height - 64;
    no_y = height - 40;
    yes_y = height - 20;
    window.left = 4;
    window.right = width - 4;
    window.x = middle;
    window.y = 6;
    window.text_width = width;
    window.text_height = height;
    window.line_height = 16;
    window.flags = FONT_WINDOW_CENTER_X;
    window.bottom = height;
    SetupGifPaging(0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    font_print_window_regular(&window, MENU_TEXT_COLOUR, msg_string(TEXT_CONFIRM_QUIT_GAME), -1);
    FontPrintCenter(middle, title_y, MENU_TEXT_COLOUR, msg_string(TEXT_QUIT_GAME), -1);
    answer_width = measure_text_width_regular(msg_string(TEXT_NO_TRIANGLE), -1);
    yes_width = measure_text_width_regular(msg_string(TEXT_YES_CIRCLE), -1);
    if (yes_width >= answer_width) {
        answer_width = yes_width;
    }
    x = (screen->width - answer_width) >> 1;
    FontPrintNormal(x, no_y, MENU_TEXT_COLOUR, msg_string(TEXT_NO_TRIANGLE), -1);
    FontPrintNormal(x, yes_y, MENU_TEXT_COLOUR, msg_string(TEXT_YES_CIRCLE), -1);
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* ---- Gold bolts ---- */

extern void rotate_preview_moby_x(Moby *);

/* A screen about the gold bolts opens: makes a gold bolt that turns round. */
int create_rotating_preview_moby(MenuScreen *screen) {
    Moby *bolt = create_menu_preview_moby(MOBY_CLASS_GOLD_BOLT);
    CameraSystem *camera;

    if (bolt != 0) {
        camera = &gCamera;
        screen->data.preview.moby = bolt;
        bolt->flags = 0;
        bolt->pos.x = camera->pos.f[0] + 8.0f;
        bolt->pos.y = camera->pos.f[1] + 0.5f;
        bolt->pos.z = camera->pos.f[2] - 0.1f;
        bolt->rot.y = -1.9f;
        bolt->update = rotate_preview_moby_x;
        *(void **)bolt->pvars = screen;
    }
    return 0;
}

/* The screen about the gold bolts closes: removes the bolt. */
int release_item_preview_moby(MenuScreen *screen) {
    screen->data.preview.moby = (Moby *)delete_moby((int)screen->data.preview.moby);
    return 0;
}

extern ScreenExtent g_screen_extent;

/* KEPT: libc_strcpy with its result. The header has it as void. */
extern char *libc_strcpy_r(char *, const char *) __asm__("func_001166FC");
/* KEPT: these two are functions in the game too; a plain + or / gives other code. */
static inline int add_offset(s32 a, int b) {
    return a + b;
}
/* A / N, as an inline so the division stays where retail has it. */
static inline int divide_coordinate(s32 a, int n) {
    return a / n;
}

#define GOLD_TEXT_COLOUR 0x8000C0C0L

/* Draws the screen about the gold bolts: the bolt, its name, and how many were found, used and are left.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/ui/menus/inventory/draw_items_menu.c, draw_items_menu. */
s32 DrawItemsMenu(MenuScreen *menu) {
    char text_buffer[128];
    char *hyphen;
    char *source_end;
    char *destination_end;
    s32 text_length;
    s32 column_divisor;
    s32 x;
    s32 y;
    s32 collected_count;
    if (menu->data.preview.moby != 0) {
        DrawMobyList((int)menu->data.preview.moby, 1);
    }
    SetupGifPaging(0);
    column_divisor = 3;
    {
        /* First measures the text, then draws it with its middle in the middle of the screen. */
        FontWindow text_window;
        FontWindow window_fields;

        libc_memset(&window_fields, 0, sizeof(window_fields));
        window_fields.bottom = *(u16 *)&menu->height;
        window_fields.left = 8;
        window_fields.right = divide_coordinate(menu->width, column_divisor);
        window_fields.line_height = 16;
        window_fields.flags = FONT_WINDOW_CENTER_X | FONT_WINDOW_MEASURE;
        text_window = window_fields;
        text_window.x = add_offset(text_window.left, text_window.right) >> 1;
        libc_strcpy_r(text_buffer, msg_string(TEXT_GOLD_BOLTS));
        /* In language 3 the text has a hyphen, where it may be broken: puts a space after it. */
        if (g_game_language == column_divisor) {
            hyphen = libc_strchr(text_buffer, '-');
            if (hyphen != 0) {
                text_length = libc_strlen(text_buffer);
                source_end = text_buffer + text_length;
                if (hyphen < source_end) {
                    destination_end = source_end;
                    do {
                        destination_end[1] = *source_end;
                        destination_end--;
                        text_length--;
                        source_end = destination_end;
                    } while (hyphen < source_end);
                }
                text_buffer[add_offset(text_length, 1)] = ' ';
            }
        }
        font_print_window_regular(&text_window, GOLD_TEXT_COLOUR, text_buffer, -1);
        text_window.flags ^= FONT_WINDOW_MEASURE;
        text_window.y = (g_screen_extent.height - text_window.text_height) >> 1;
        font_print_window_regular(&text_window, GOLD_TEXT_COLOUR, text_buffer, -1);
    }
    x = add_offset(text_shadow_x, 200);
    y = add_offset(text_shadow_y, 29);
    font_print_right(x, y, MENU_SHADOW_COLOUR, msg_string(TEXT_BOLTS_FOUND), -1);
    x = add_offset(text_shadow_x, 200);
    y = add_offset(text_shadow_y, 54);
    font_print_right(x, y, MENU_SHADOW_COLOUR, msg_string(TEXT_BOLTS_USED), -1);
    x = add_offset(text_shadow_x, 200);
    y = add_offset(text_shadow_y, 84);
    font_print_right(x, y, MENU_SHADOW_COLOUR, msg_string(TEXT_BOLTS_REMAIN), -1);
    font_print_right(200, 29, MENU_TEXT_COLOUR, msg_string(TEXT_BOLTS_FOUND), -1);
    font_print_right(200, 54, MENU_TEXT_COLOUR, msg_string(TEXT_BOLTS_USED), -1);
    font_print_right(200, 84, MENU_TEXT_COLOUR, msg_string(TEXT_BOLTS_REMAIN), -1);
    collected_count = count_gold_bolts();
    sprintf(text_buffer, fmt_decimal, collected_count);
    font_print_right_large(add_offset(text_shadow_x, 240), add_offset(text_shadow_y, 29), MENU_SHADOW_COLOUR,
                           text_buffer, -1);
    font_print_right_large(240, 29, MENU_TEXT_COLOUR, text_buffer, -1);
    sprintf(text_buffer, fmt_decimal, count_gold_weapons() * 4);
    font_print_right_large(add_offset(text_shadow_x, 240), add_offset(text_shadow_y, 54), MENU_SHADOW_COLOUR,
                           text_buffer, -1);
    font_print_right_large(240, 54, MENU_TEXT_COLOUR, text_buffer, -1);
    sprintf(text_buffer, fmt_decimal, count_unspent_gold_bolts());
    font_print_right_large(add_offset(text_shadow_x, 240), add_offset(text_shadow_y, 84), MENU_SHADOW_COLOUR,
                           text_buffer, -1);
    font_print_right_large(240, 84, MENU_TEXT_COLOUR, text_buffer, -1);
    append_screen_rect_packet(add_offset(text_shadow_x, 208), add_offset(text_shadow_y, 77),
                              add_offset(text_shadow_x, 242), add_offset(text_shadow_y, 80), MENU_SHADOW_COLOUR, 0);
    append_screen_rect_packet(208, 77, 242, 80, MENU_TEXT_COLOUR, 0);
    DoGifPaging();
    return MENU_DRAW_MIDDLE;
}

extern const float gold_bolt_marker_y_offset_f SDATA(D_001603A4);
extern char setup_menu_text_format[];
extern int gold_bolt_count_by_level[];

/* Draws the gold bolts of the planet on the map: a bolt, and how many of them were found. */
int DrawGBsShipMenu__maybe(MenuScreen *screen) {
    char text[256];
    CameraSystem *camera = &gCamera;
    Moby *bolt = screen->data.preview.moby;
    int count;

    bolt->pos.x = camera->pos.f[0] + 8.0f;
    bolt->pos.y = camera->pos.f[1] + gold_bolt_marker_y_offset_f;
    bolt->pos.z = camera->pos.f[2] - 0.1f;
    if (screen->data.preview.moby != 0) {
        DrawMobyList((int)screen->data.preview.moby, 1);
    }
    SetupGifPaging(0);
    count = 0;
    {
        int i;
        for (i = 0; i < 4; i++) {
            if (gold_bolts_collected[level_map_selection.level * 4 + i] != 0) {
                count = count + 1;
            }
        }
    }
    sprintf(text, setup_menu_text_format, msg_string(TEXT_BOLTS_FOUND), count, msg_string(TEXT_OF),
            gold_bolt_count_by_level[level_map_selection.level]);
    font_print_right(screen->width - 16, (g_screen_extent.height >> 1) - 8, MENU_SHADOW_COLOUR, text, -1);
    font_print_right(screen->width - 17, (g_screen_extent.height >> 1) - 9, MENU_TEXT_COLOUR, text, -1);
    DoGifPaging();
    return MENU_DRAW_MIDDLE;
}

/* The update of the gold bolt: it turns round. */
void rotate_preview_moby_x(Moby *moby) {
    moby->rot.x = FastAddRots(moby->rot.x, 0.02f);
}

/* ---- Ammo, map and missions: drawing ---- */

extern VendorItemPrice vendor_item_prices[];
extern char ammo_count_decimal_format[]; /* "%d/" */
extern char ammo_count_grouped_decimal_format[];

/* Draws the ammo of the chosen item, as "what there is/what fits", or that it uses none. */
int draw_selected_item_ammo(MenuScreen *screen) {
    char text[80];
    FontWindow window;
    MenuScreen *grid = current_menu_page->focus;
    int item = grid->data.grid.cells[grid->data.grid.selected_cell].id;
    int have, most;
    VendorItemPrice *price;

    if (item_available[item] == 0) {
        return 0;
    }
    have = weapon_ammo_counts[item];
    price = &vendor_item_prices[item];
    most = price->max_ammo;
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(0));
    if (price->ammo_price == 0) {
        sprintf(text, msg_string(TEXT_NO_AMMO));
    } else {
        char *end;
        if (have < 1000) {
            end = text + sprintf(text, ammo_count_decimal_format, have);
        } else {
            end = text + sprintf(text, ammo_count_grouped_decimal_format, have / 1000, have % 1000);
        }
        if (most < 1000) {
            sprintf(end, fmt_decimal, most);
        } else {
            sprintf(end, fmt_number_thousands, most / 1000, most % 1000);
        }
    }
    SetupGifPaging(0);
    set_menu_text_window(&window, screen);
    window.line_height = 16;
    window.flags = FONT_WINDOW_CENTER_X | FONT_WINDOW_CENTER_Y;
    font_print_window_regular(&window, MENU_TEXT_COLOUR, text, -1);
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

extern void draw_map_overlay(void);

/* Draws the map. */
int draw_map_screen_overlay(void) {
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(0));
    draw_map_overlay();
    return MENU_DRAW_MIDDLE;
}

/* Draws what the buttons do on the map, all texts under each other with the widest in the middle. The movie of the
   planet is not there for Veldin 1. */
int draw_map_button_hints(MenuScreen *screen) {
    int widest;
    int text_width;
    int x;
    int y;
    int row_height;

    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(0));
    SetupGifPaging(0);
    widest = measure_text_width_small(msg_string(TEXT_VIEW_MISSIONS), -1);
    text_width = measure_text_width_small(msg_string(TEXT_PREVIOUS_MAP), -1);
    if (text_width >= widest) {
        widest = text_width;
    }
    if (g_current_level_index != LEVEL_VELDIN1) {
        text_width = measure_text_width_small(msg_string(TEXT_PLAY_INFOBOT), -1);
        if (text_width >= widest) {
            widest = text_width;
        }
    }
    text_width = measure_text_width_small(msg_string(TEXT_NEXT_MAP), -1);
    if (text_width >= widest) {
        widest = text_width;
    }
    text_width = measure_text_width_small(msg_string(TEXT_TRACK_ZOOM), -1);
    if (text_width >= widest) {
        widest = text_width;
    }
    text_width = measure_text_width_small(msg_string(TEXT_EXIT), -1);
    if (text_width >= widest) {
        widest = text_width;
    }
    x = (screen->width - widest) >> 1;
    if (x < 2) {
        x = 2;
    }
    row_height = screen->height / (g_current_level_index != LEVEL_VELDIN1 ? 7 : 6);
    disable_font_color_codes();
    y = row_height - 6;
    FontPrintSmall(x, y, MENU_TEXT_COLOUR, msg_string(TEXT_VIEW_MISSIONS), -1);
    if (g_current_level_index != LEVEL_VELDIN1) {
        y += row_height;
        FontPrintSmall(x, y, MENU_TEXT_COLOUR, msg_string(TEXT_PLAY_INFOBOT), -1);
    }
    y += row_height;
    FontPrintSmall(x, y, MENU_TEXT_COLOUR, msg_string(TEXT_PREVIOUS_MAP), -1);
    y += row_height;
    FontPrintSmall(x, y, MENU_TEXT_COLOUR, msg_string(TEXT_NEXT_MAP), -1);
    y += row_height;
    FontPrintSmall(x, y, MENU_TEXT_COLOUR, msg_string(TEXT_TRACK_ZOOM), -1);
    y += row_height;
    FontPrintSmall(x, y, MENU_TEXT_COLOUR, msg_string(TEXT_EXIT), -1);
    enable_font_color_codes();
    DoGifPaging();
    return MENU_DRAW_CORNER;
}
__asm__(".section .text\n\tnop\n");

/* Draws what two buttons do on the list of missions. */
int draw_mission_menu_labels(void) {
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(0));
    SetupGifPaging(0);
    FontPrintNormal(4, 7, MENU_TEXT_COLOUR, msg_string(TEXT_EXIT), -1);
    FontPrintNormal(4, 23, MENU_TEXT_COLOUR, msg_string(TEXT_SELECT), -1);
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* Draws the missions of the planet, each with a mark that shows if it is done. */
int MissionMenu_DrawObjectives(MenuScreen *screen) {
    FontWindow window;
    FontWindow first;
    int done;
    int count;
    int i;
    int y;
    int *choice;
    int *missions;

    y = 24;
    i = 0;
    done = 0;
    SetupGifPaging(0);
    count = collect_mission_ids(MISSION_IDS, &done, (void *)0, 0);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(16));
    FontPrintNormal(4, 4, MENU_TEXT_COLOUR, msg_string(TEXT_MISSIONS), -1);
    libc_memset(&first, 0, sizeof(first));
    first.bottom = *(unsigned short *)&screen->height;
    first.right = *(unsigned short *)&screen->width;
    first.line_height = 16;
    window = first;
    if (i < count) {
        choice = screen->data.missions.choice;
        missions = MISSION_IDS;
        do {
            int chosen = /* KEPT: choice[level]; by its index the sum is the other way round. */
                *(int *)((char *)choice + (level_map_selection.level << 2)) == i;
            int colour = MENU_TEXT_COLOUR;
            int lines;
            int middle = y + 10;
            if (chosen)
                colour = MENU_SELECTED_COLOUR;
            if (chosen)
                disable_font_color_codes();
            window.y = y;
            window.x = 16;
            font_print_window_small(&window, colour, msg_string(*missions), -1);
            if (chosen)
                enable_font_color_codes();
            lines = window.text_height;
            lines = lines / window.line_height;
            missions++;
            draw_menu_selection_marker(9, (lines == 2) ? y + 16 : middle, (done >> i) & 1);
            y += lines * 16;
            i++;
        } while (i < count);
    }
    /* The highest bit is set when all of them are done. */
    if (done < 0) {
        window.flags = FONT_WINDOW_CENTER_X;
        window.y = y + 8;
        window.x = screen->height >> 1;
        font_print_window_small(&window, MENU_SELECTED_COLOUR, msg_string(TEXT_ALL_MISSIONS_COMPLETE), -1);
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* Draws a little box with its middle at x, y, with a tick in it if this is done. */
void draw_menu_selection_marker(int x, int y, int done) {
    append_screen_rect_packet(x - 5, y - 5, x + 5, y + 5, MENU_TEXT_COLOUR, 0);
    append_screen_rect_packet(x - 4, y - 4, x + 4, y + 4, panel_clear_color, 0);
    if (done != 0) {
        int tick = GetIconFrame(HUD_ICON_MENU_PARTS, 1);
        draw_hud_sprite(tick, x - 13, y - 18, 30, 30, 128);
    }
}

/* ---- Pictures from the disc ---- */

/* Reads the picture that the flags choose from the disc into one buffer, and makes it the first texture of the map.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/ui/menus/fun_0021f990.c, FUN_0021f990. */
s32 update_menu_stream_image(MenuScreen *screen) {
    s32 flags;
    s32 index;
    s32 started;
    s32 width;
    s32 height;
    u8 *address;
    PictureFile *image;
    u8 *clut;
    u8 *pixels;

    flags = screen->data.stream.flags;
    if (flags & STREAM_FIXED) {
        index = screen->data.stream.fixed_entry;
        if (index == -1) {
            return 0;
        }
    } else if (flags & STREAM_OF_PLANET) {
        index = selected_level_index;
    } else if (flags & STREAM_OF_CELL) {
        index = menu_system.current->focus->data.grid.selected_cell;
    } else if (flags & STREAM_OF_SAVE) {
        index = menu_system.current->focus->data.save.slot;
        if (index < 0) {
            index = 0;
        }
        if (index >= MEMORY_CARD_SLOTS) {
            index = MEMORY_CARD_SLOTS - 1;
        }
        if (memory_card_state.state <= CARD_IDLE && memory_card_state.job < 0 &&
            menu_system.card_idle_frames >= CARD_QUIET_TIME) {
            if (screen->data.stream.state == STREAM_FAILED) {
                screen->data.stream.state = STREAM_START;
            }
            index = memory_card_state.card[0].slots[index].level;
        } else {
            screen->data.stream.state = STREAM_FAILED;
        }
    } else {
        index = menu_system.current->focus->data.list.selected;
        if (index < 0) {
            index = 0;
        }
    }

    switch (screen->data.stream.state) {
        case STREAM_START:
        case STREAM_FIRST_READY:
            if (index == screen->data.stream.loaded_entry[0]) {
                break;
            }
            if (screen->data.stream.buffer[0] == 0) {
                break;
            }
            if (cd_read_active[0] != 0) {
                break;
            }
            if (screen->data.stream.entries[index].sector_count == 0) {
                break;
            }
            address = (u8 *)screen->data.stream.buffer[0];
            if (screen->data.stream.flags & STREAM_PACKED) {
                started = get_menu_stream_buffer_size(screen->data.stream.buffer[0]) -
                          (screen->data.stream.entries[index].sector_count << SECTOR_LOG2);
                screen->data.stream.read_offset = started;
                address += started;
            }
            /* KEPT: both are the same in the game too. */
            if (screen->data.stream.flags & STREAM_FLAG_10) {
                started = start_audio_stream_read(address, screen->data.stream.entries[index].sector,
                                                  screen->data.stream.entries[index].sector_count);
            } else {
                started = start_audio_stream_read(address, screen->data.stream.entries[index].sector,
                                                  screen->data.stream.entries[index].sector_count);
            }
            if (started != 0) {
                mark_menu_stream_buffer_read_active(screen->data.stream.buffer[0]);
                screen->data.stream.loaded_entry[0] = index;
                screen->data.stream.state++;
            } else {
                screen->data.stream.state = STREAM_FAILED;
            }
            break;
        case STREAM_FIRST_READS:
        case STREAM_SECOND_READS:
            if (cd_read_active[0] != 0) {
                break;
            }
            clear_menu_stream_buffer_read_active(screen->data.stream.buffer[0]);
            if (screen->data.stream.flags & STREAM_PACKED) {
                fast_decompress((u8 *)screen->data.stream.buffer[0] + screen->data.stream.read_offset,
                                screen->data.stream.buffer[0]);
                screen->data.stream.read_offset = 0;
            }
            image = (PictureFile *)screen->data.stream.buffer[0];
            clut = image->palette;
            pixels = image->pixels;
            width = log2dim(image->width);
            height = log2dim(image->height);
            level_map_selection.tex0 = register_8bit_texture(
                width, height, clut, pixels, level_map_selection.tex_clut_vram, level_map_selection.tex0_vram);
            flush_pending_texture_uploads();
            screen->data.stream.state = STREAM_FIRST_READY;
            break;
    }
    return 0;
}

extern DisplayBuffers fs_aa_buffer;
extern long transition_overlay_tex0;

/* Draws the picture of update_menu_stream_image over the whole screen. */
int draw_menu_stream_background(MenuScreen *screen) {
    if (screen->data.stream.state < STREAM_FIRST_READY) {
        return 0;
    }
    DrawTexturedQuad(0, 0, fs_aa_buffer.target_width, fs_aa_buffer.target_height, 0, 0,
                     screen->data.stream.texture_width, screen->data.stream.texture_height, 0x80808080L,
                     transition_overlay_tex0);
    return MENU_DRAW_ALL;
}

/* A screen with a picture from the disc opens: takes two buffers for it, big ones when no small one is free. */
int enter_menu_stream_image(MenuScreen *screen) {
    screen->data.stream.state = STREAM_START;
    screen->data.stream.buffer[0] = acquire_menu_stream_buffer(screen->data.stream.flags & STREAM_BIG_BUFFER);
    screen->data.stream.buffer[1] = acquire_menu_stream_buffer(screen->data.stream.flags & STREAM_BIG_BUFFER);
    if (!(screen->data.stream.flags & STREAM_BIG_BUFFER)) {
        if (screen->data.stream.buffer[0] == 0) {
            screen->data.stream.buffer[0] = acquire_menu_stream_buffer(1);
        }
        if (screen->data.stream.buffer[1] == 0) {
            screen->data.stream.buffer[1] = acquire_menu_stream_buffer(1);
        }
    }
    screen->data.stream.elapsed_frames = 0;
    screen->data.stream.loaded_entry[0] = -1;
    screen->data.stream.loaded_entry[1] = -1;
    return 0;
}

/* A screen with a picture from the disc closes: gives the buffers back. */
int leave_menu_stream_image(MenuScreen *screen) {
    screen->data.stream.buffer[0] = release_menu_stream_buffer(screen->data.stream.buffer[0]);
    screen->data.stream.buffer[1] = release_menu_stream_buffer(screen->data.stream.buffer[1]);
    screen->data.stream.loaded_entry[0] = -1;
    screen->data.stream.loaded_entry[1] = -1;
    screen->data.stream.state = STREAM_FAILED;
    return 0;
}

typedef struct {
    s32 values[6];
} LanguageResourceOffsets;
extern LanguageResourceOffsets language_resource_offsets;

#define SKILL_POINTS 30 /* also the number of the picture for one that is not done */
#define CHEAT_UNKNOWN_PICTURE 9

/* Reads the picture that the flags choose from the disc. There are two buffers: the new picture is read into the
   one that is not shown, so that the old one stays on the screen until the new one is there.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/textbin/fun_0021fdc8.c, update_menu_resource_stream. */
s32 update_menu_resource_stream(MenuScreen *screen) {
    LanguageResourceOffsets language_offsets;
    s32 index;
    s32 flags;

    flags = screen->data.stream.flags;
    screen->data.stream.elapsed_frames = screen->data.stream.elapsed_frames + 1;
    if (flags & STREAM_FIXED) {
        index = screen->data.stream.fixed_entry;
        if (index == -1) {
            return 0;
        }
    } else if (flags & STREAM_OF_PLANET) {
        index = selected_level_index;
    } else if (flags & STREAM_OF_CELL) {
        index = menu_system.current->focus->data.grid.selected_cell;
    } else if (flags & STREAM_OF_SAVE) {
        index = menu_system.current->focus->data.save.slot;
        if (index < 0) {
            index = 0;
        }
        if (index >= MEMORY_CARD_SLOTS) {
            index = MEMORY_CARD_SLOTS - 1;
        }
        if (memory_card_state.state <= CARD_IDLE && memory_card_state.job < 0 &&
            menu_system.card_idle_frames >= CARD_QUIET_TIME) {
            if (screen->data.stream.state == STREAM_FAILED) {
                screen->data.stream.state = STREAM_START;
            }
            index = memory_card_state.card[0].slots[index].level;
            if (index == -1) {
                screen->data.stream.state = index;
            }
            if (memory_card_state.card[0].type != CARD_TYPE_PS2) {
                screen->data.stream.state = STREAM_FAILED;
            }
        } else {
            screen->data.stream.state = STREAM_FAILED;
        }
    } else if (flags & STREAM_OF_CELL_ENTRY) {
        MenuScreen *focus = menu_system.current->focus;
        index = focus->data.grid.cells[focus->data.grid.selected_cell].stream_entry;
        if (focus->data.grid.rows == 0) {
            screen->data.stream.state = STREAM_FAILED;
        }
    } else if (flags & STREAM_CYCLES) {
        index = screen->data.stream.elapsed_frames / scale_game_frame_count(300) % LEVEL_COUNT;
    } else if (flags & STREAM_OF_LANGUAGE) {
        language_offsets = language_resource_offsets;
        index = *screen->data.stream.language_base + language_offsets.values[g_game_language];
    } else {
        MenuScreen *focus = menu_system.current->focus;
        index = focus->data.list.selected;
        if (index < 0) {
            index = 0;
        }
        if (flags & STREAM_OF_CHEAT) {
            struct MenuTextItem *item = focus->data.list.items;
            item += index;
            index = item->action == LIST_REFUSES ? CHEAT_UNKNOWN_PICTURE : index;
        }
    }
    if (screen->data.stream.flags & STREAM_OF_SKILL_POINT) {
        index = gSkillPoints[index] == 0 ? SKILL_POINTS : index;
    }
    switch (screen->data.stream.state) {
        case STREAM_START: {
            s32 buffer = screen->data.stream.buffer[0];
            if (buffer != 0 && cd_read_active[0] == 0 && screen->data.stream.entries[index].sector_count != 0) {
                s32 address = buffer;
                s32 started;
                if (screen->data.stream.flags & STREAM_PACKED) {
                    /* At the end of the buffer, so that it can be unpacked to the start. */
                    s32 offset = get_menu_stream_buffer_size(buffer) -
                                 (screen->data.stream.entries[index].sector_count << SECTOR_LOG2);
                    screen->data.stream.read_offset = offset;
                    address += offset;
                }
                /* KEPT: both are the same in the game too. */
                if (screen->data.stream.flags & STREAM_FLAG_10) {
                    started = start_audio_stream_read(address, screen->data.stream.entries[index].sector,
                                                      screen->data.stream.entries[index].sector_count);
                } else {
                    started = start_audio_stream_read(address, screen->data.stream.entries[index].sector,
                                                      screen->data.stream.entries[index].sector_count);
                }
                if (started != 0) {
                    mark_menu_stream_buffer_read_active(screen->data.stream.buffer[0]);
                    screen->data.stream.loaded_entry[0] = index;
                    screen->data.stream.state = screen->data.stream.state + 1;
                } else {
                    screen->data.stream.state = STREAM_FAILED;
                }
            }
            break;
        }
        case STREAM_FIRST_READS:
        case STREAM_SECOND_READS:
        case STREAM_FIRST_READS_AGAIN:
            if (cd_read_active[0] == 0) {
                if (screen->data.stream.flags & STREAM_PACKED) {
                    s32 *slot = &screen->data.stream.buffer[0];
                    s32 buffer;
                    s32 second = screen->data.stream.state == STREAM_SECOND_READS;
                    slot += second;
                    clear_menu_stream_buffer_read_active(*slot);
                    buffer = *slot;
                    fast_decompress(buffer + screen->data.stream.read_offset, buffer);
                    screen->data.stream.read_offset = 0;
                }
                screen->data.stream.state = screen->data.stream.state + 1;
            }
            break;
        case STREAM_FIRST_READY_AGAIN:
            screen->data.stream.state = STREAM_FIRST_READY;
            /* fallthrough */
        case STREAM_FIRST_READY:
            if (index != screen->data.stream.loaded_entry[0]) {
                if (index == screen->data.stream.loaded_entry[1]) {
                    screen->data.stream.state = STREAM_SECOND_READY;
                } else {
                    s32 buffer = screen->data.stream.buffer[1];
                    if (buffer == 0) {
                        screen->data.stream.state = STREAM_START;
                    } else if (cd_read_active[0] == 0 && screen->data.stream.entries[index].sector_count != 0) {
                        s32 address = buffer;
                        s32 started;
                        if (screen->data.stream.flags & STREAM_PACKED) {
                            /* At the end of the buffer, so that it can be unpacked to the start. */
                            s32 offset = get_menu_stream_buffer_size(buffer) -
                                         (screen->data.stream.entries[index].sector_count << SECTOR_LOG2);
                            screen->data.stream.read_offset = offset;
                            address += offset;
                        }
                        /* KEPT: both are the same in the game too. */
                        if (screen->data.stream.flags & STREAM_FLAG_10) {
                            started = start_audio_stream_read(address, screen->data.stream.entries[index].sector,
                                                              screen->data.stream.entries[index].sector_count);
                        } else {
                            started = start_audio_stream_read(address, screen->data.stream.entries[index].sector,
                                                              screen->data.stream.entries[index].sector_count);
                        }
                        if (started != 0) {
                            mark_menu_stream_buffer_read_active(screen->data.stream.buffer[1]);
                            screen->data.stream.loaded_entry[1] = index;
                            screen->data.stream.state = screen->data.stream.state + 1;
                        } else {
                            screen->data.stream.state = STREAM_FAILED;
                        }
                    }
                }
            }
            break;
        case STREAM_SECOND_READY:
            if (index != screen->data.stream.loaded_entry[1]) {
                if (index == screen->data.stream.loaded_entry[0]) {
                    screen->data.stream.state = STREAM_FIRST_READY;
                } else {
                    s32 buffer = screen->data.stream.buffer[0];
                    if (buffer == 0) {
                        screen->data.stream.state = STREAM_FAILED;
                    } else if (cd_read_active[0] == 0 && screen->data.stream.entries[index].sector_count != 0) {
                        s32 address = buffer;
                        s32 started;
                        if (screen->data.stream.flags & STREAM_PACKED) {
                            /* At the end of the buffer, so that it can be unpacked to the start. */
                            s32 offset = get_menu_stream_buffer_size(buffer) -
                                         (screen->data.stream.entries[index].sector_count << SECTOR_LOG2);
                            screen->data.stream.read_offset = offset;
                            address += offset;
                        }
                        /* KEPT: both are the same in the game too. */
                        if (screen->data.stream.flags & STREAM_FLAG_10) {
                            started = start_audio_stream_read(address, screen->data.stream.entries[index].sector,
                                                              screen->data.stream.entries[index].sector_count);
                        } else {
                            started = start_audio_stream_read(address, screen->data.stream.entries[index].sector,
                                                              screen->data.stream.entries[index].sector_count);
                        }
                        if (started != 0) {
                            mark_menu_stream_buffer_read_active(screen->data.stream.buffer[0]);
                            screen->data.stream.loaded_entry[0] = index;
                            screen->data.stream.state = screen->data.stream.state + 1;
                        } else {
                            screen->data.stream.state = STREAM_FAILED;
                        }
                    }
                }
            }
            break;
        default:
            break;
    }
    return 0;
}

/* KEPT: other argument types. */
extern long load_texture_file_v(int) __asm__("func_00205520");

/* Draws the picture of update_menu_resource_stream over the whole screen. Nothing for an item that the player does not
   have. While the memory card is busy it draws a text with what is done to it. */
int draw_menu_resource_stream(MenuScreen *screen) {
    FontWindow window;
    FontWindow first_window;
    MenuGridCell *entry;
    char *text;
    int state = screen->data.stream.state;
    long texture;
    int first;

    if (state < STREAM_FIRST_READY) {
        if (!(screen->data.stream.flags & STREAM_OF_SAVE)) {
            return MENU_DRAW_NOTHING;
        }
        if (memory_card_state.card[0].type != CARD_TYPE_PS2) {
            goto done;
        }
        if (memory_card_state.state <= CARD_IDLE && memory_card_state.job < 0 &&
            menu_system.card_idle_frames >= CARD_QUIET_TIME) {
            goto done;
        }
        SetupGifPaging(0);
        text = msg_string(menu_system.card_op_pending ? menu_system.card_op_text : TEXT_CARD_CHECKING);
        libc_memset(&first_window, 0, sizeof(first_window));
        first_window.bottom = screen->height + 1;
        first_window.top = 1;
        first_window.left = 1;
        first_window.right = screen->width + 1;
        first_window.x = screen->width >> 1;
        first_window.y = 5;
        first_window.line_height = 16;
        first_window.flags = FONT_WINDOW_CENTER_X | FONT_WINDOW_MEASURE;
        window = first_window;
        font_print_window_small(&window, MENU_SHADOW_COLOUR, text, -1);
        window.y = (screen->height - window.text_height) >> 1;
        window.flags ^= FONT_WINDOW_MEASURE;
        font_print_window_small(&window, MENU_SHADOW_COLOUR, text, -1);
        window.top--;
        window.bottom--;
        window.left--;
        window.right--;
        window.x--;
        window.y--;
        font_print_window_small(&window, MENU_TEXT_COLOUR, text, -1);
        DoGifPaging();
        goto done;
    }
    if (screen->data.stream.flags & STREAM_OF_CELL) {
        first = state < STREAM_SECOND_READY;
        entry = &menu_system.current->focus->data.grid.cells[screen->data.stream.loaded_entry[first ^ 1]];
        if (entry->kind == 0 && item_available[entry->id] == 0) {
            return MENU_DRAW_NOTHING;
        }
        if (entry->kind == 1 && gSpecialItems[entry->id] == 0) {
            return MENU_DRAW_NOTHING;
        }
    }
    SetupGifPaging(0);
    if (screen->data.stream.state < STREAM_SECOND_READY) {
        texture = load_texture_file_v(screen->data.stream.buffer[0]);
    } else {
        texture = load_texture_file_v(screen->data.stream.buffer[1]);
    }
    DrawTexturedQuad(0, 0, fs_aa_buffer.target_width, fs_aa_buffer.target_height, 0, 0,
                     screen->data.stream.texture_width, screen->data.stream.texture_height, 0x80808080L, texture);
    DoGifPaging();
    return MENU_DRAW_ALL;
done:
    return MENU_DRAW_CORNER;
}

/* Reads the two halves of a picture of this language, one after the other, into the two buffers. */
int update_menu_split_picture(MenuScreen *screen) {
    switch (screen->data.stream.state) {
        case STREAM_START:
            if (screen->data.stream.buffer[0] != 0 && cd_read_state.read_state == 0) {
                if (start_audio_stream_read(screen->data.stream.buffer[0],
                                            disc_table.split_picture_left[g_game_language].sector,
                                            disc_table.split_picture_left[g_game_language].size) != 0) {
                    screen->data.stream.state++;
                } else {
                    screen->data.stream.state = STREAM_FAILED;
                }
            }
            break;
        case STREAM_FIRST_READS:
            if (cd_read_state.read_state == 0) {
                screen->data.stream.state = STREAM_FIRST_READY;
            }
            break;
        case STREAM_FIRST_READY:
            if (screen->data.stream.buffer[1] != 0 && cd_read_state.read_state == 0) {
                if (start_audio_stream_read(screen->data.stream.buffer[1],
                                            disc_table.split_picture_right[g_game_language].sector,
                                            disc_table.split_picture_right[g_game_language].size) != 0) {
                    screen->data.stream.state++;
                } else {
                    screen->data.stream.state = STREAM_FAILED;
                }
            }
            break;
        case STREAM_SECOND_READS:
            if (cd_read_state.read_state == 0) {
                screen->data.stream.state = STREAM_SECOND_READY;
            }
            break;
    }
    return 0;
}

/* Draws the two halves of the picture of update_menu_split_picture next to each other. */
int draw_menu_split_picture(MenuScreen *screen) {
    long colour;

    if (screen->data.stream.state < STREAM_SECOND_READY) {
        return 0;
    }
    colour = 0x80808080L;
    SetupGifPaging(0);
    DrawTexturedQuad(0, 0, 256, 256, 0, 0, 256, 256, colour, load_texture_file_v(screen->data.stream.buffer[0]));
    DrawTexturedQuad(256, 0, 256, 256, 0, 0, 256, 256, colour, load_texture_file_v(screen->data.stream.buffer[1]));
    DoGifPaging();
    return MENU_DRAW_MIDDLE;
}

extern int map_layer_screen_insets[];

/* Draws the three pictures that come with a map (MapState.tex0 to tex2) over each other. On the three stations and
   ships (Blarg, Gemlik, the fleet) the upper two blink, on the others the lowest one moves on sideways. */
int draw_map_screen_layers(void) {
    MapState *map = &level_map_selection;
    s32 loaded = map->loaded;
    s32 inset;
    s32 smaller;
    s32 time;
    s32 scroll;

    if (loaded < 0) {
        return 0;
    }
    if (loaded == LEVEL_BLARG || loaded == LEVEL_GEMLIK || loaded == LEVEL_FLEET) {
        MapState *state;
        DisplayBuffers *buffers;

        VU1_addGSregister(GS_REG_TEST, 0);
        VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_EDGE);
        state = &level_map_selection;
        buffers = &fs_aa_buffer;
        append_power_of_two_textured_screen_sprite(state->tex0, 0, 0, 7, 7, buffers->target_width << 4,
                                                   buffers->target_height << 4, 0, 0, 128);
        VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR);
        if (game_frame_counter % 60 < 40) {
            append_power_of_two_textured_screen_sprite(state->tex1, 0, 0, 7, 7, buffers->target_width << 4,
                                                       buffers->target_height << 4, 0, 0, 128);
        }
        if (game_frame_counter % 150 < 90) {
            append_power_of_two_textured_screen_sprite(state->tex2, 0, 0, 7, 7, buffers->target_width << 4,
                                                       buffers->target_height << 4, 0, 0, 128);
        }
    } else {
        DisplayBuffers *buffers;

        time = game_frame_counter + loaded * 683;
        inset = map_layer_screen_insets[loaded];
        smaller = inset * 2;
        scroll = time % 2048;
        VU1_addGSregister(GS_REG_TEST, 0);
        VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
        buffers = &fs_aa_buffer;
        append_power_of_two_textured_screen_sprite(map->tex0, inset, inset, 7, 7,
                                                   (buffers->target_width << 4) - smaller,
                                                   (buffers->target_height << 4) - smaller, scroll, 0, 128);
        VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR);
        VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_EDGE);
        append_power_of_two_textured_screen_sprite(map->tex1, inset, inset, 7, 7,
                                                   (buffers->target_width << 4) - smaller,
                                                   (buffers->target_height << 4) - smaller, 0, 0, 128);
        append_power_of_two_textured_screen_sprite(map->tex2, inset, inset, 7, 7,
                                                   (buffers->target_width << 4) - smaller,
                                                   (buffers->target_height << 4) - smaller, 0, 0, 128);
    }
    return MENU_DRAW_KEEP_SHAPE;
}

/* ---- Quick select: drawing ---- */

extern char pause_ring_left_label_text[];
extern char pause_ring_right_label_text[];

/* Draws the eight places of the quick select in a ring, with a frame that blinks round the chosen one. */
int draw_menu_item_slots(MenuScreen *screen) {
    s32 i;
    f32 center_x, center_y, radius;
    ItemInfo *items;
    s32 size, height;

    SetupGifPaging(0);
    size = screen->width;
    items = item_info_table;
    height = screen->height;
    center_x = (f32)size * 0.5f;
    center_y = (f32)height * 0.5f;
    radius = (f32)(size < height ? size : height) * 0.5f - 40.0f;
    for (i = 0; i < QUICK_SELECT_SLOTS; i++) {
        f32 angle, x, y;
        s32 item;

        angle = FastNormalizeAngle((f32)i * DEG(45) + -DEG(90));
        x = center_x + FastCos(angle) * radius;
        y = center_y + FastSin(angle) * radius;
        if (i == screen->data.slots.cursor) {
            unsigned int color = PULSE_COLOUR;

            append_screen_rect_packet((int)x - 19, (int)y - 19, (int)x + 19, (int)y + 19, color, 0);
            append_screen_rect_packet((int)x - 18, (int)y - 18, (int)x + 18, (int)y + 18, panel_clear_color, 0);
        }
        item = screen->data.slots.items[i];
        if (item == 0) {
            append_screen_rect_packet((int)x - 15, (int)y - 15, (int)x + 15, (int)y + 15, 0x40404040L, 0);
        } else {
            int icon = GetIconFrame(items[item].icon, gold_weapon_purchased[item] == 0 ? 0 : ICON_GOLD);

            draw_hud_sprite(icon, (int)x - 17, (int)y - 17, 32, 32, 128);
        }
    }
    draw_hud_sprite(GetIconFrame(HUD_ICON_MENU_PARTS, 0), 8, 39, 32, -32, 128);
    draw_hud_sprite(GetIconFrame(HUD_ICON_MENU_PARTS, 0), screen->width - 10, 39, -32, -32, 128);
    FontPrintNormal(40, 15, MENU_TEXT_COLOUR, pause_ring_left_label_text, -1);
    FontPrintNormal(screen->width - 60, 15, MENU_TEXT_COLOUR, pause_ring_right_label_text, -1);
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* ---- Options and cheats ---- */

extern float gFade MACRO_ADDR;
/* The buttons of a list of things that are on or off. The video mode changes while the screen is black; from 50 to
   60 Hz a question comes first. */
int update_menu_option_list(MenuScreen *screen) {
    MenuSystem *menu = &menu_system;
    int has_focus = menu->current->focus == screen;

    if (screen->data.options.fade_timer != 0) {
        int left = screen->data.options.fade_timer - 1;
        screen->data.options.fade_timer = left;
        gFade = (float)(left < 5 ? left : 4) * 0.25f;
        return 0;
    }
    if (!has_focus) {
        return 0;
    }
    /* KEPT: the pointers to the pad and the menu in each block; with one for the function other registers are used. */
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
            if (menu->close_locked == 0) {
                return 1;
            }
        }
    }
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_TRIANGLE) {
            MenuSystem *menu = &menu_system;
            MenuPage *back = menu->current->back;
            if (back != 0) {
                menu->next = back;
                return 0;
            }
            if (menu->close_locked == 0) {
                return -1;
            }
        }
    }
    {
        PadState *pad = &g_controller_state;
        int before = screen->data.options.selection;
        if ((pad->pressed_unmasked & PAD_UP) && before != 0) {
            screen->data.options.selection = before - 1;
        }
        {
            PadState *pad = &g_controller_state;
            if (pad->pressed_unmasked & PAD_DOWN) {
                int selection = screen->data.options.selection;
                if (screen->data.options.list[selection + 1].text != 0) {
                    screen->data.options.selection = selection + 1;
                }
            }
        }
        {
            PadState *pad = &g_controller_state;
            if (pad->pressed_unmasked & PAD_CROSS) {
                Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, screen->moby);
                if (screen->data.options.list[screen->data.options.selection].flags & MENU_OPTION_VIDEO_MODE) {
                    if (*(u8 *)&requested_video_mode) {
                        MenuSystem *menu = &menu_system;
                        mode_freeze_init(FREEZE_VIDEO_MODE, menu->current, 0);
                    } else {
                        FadeToBlack(4);
                        screen->data.options.fade_timer = scale_game_frame_count(16);
                        *(u8 *)&requested_video_mode = !*(u8 *)&requested_video_mode;
                    }
                } else {
                    u8 *flag = screen->data.options.list[screen->data.options.selection].flag;
                    if (flag != 0) {
                        *flag = !*flag;
                    }
                }
            }
        }
        if (screen->data.options.selection != before) {
            Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
        }
    }
    return 0;
}
__asm__(".section .text\n\tnop\n");

/* Draws a list of things that are on or off, such as the cheats, with that at the right.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/ui/menus/draw_cheats_menu.c, draw_cheats_menu. */
s32 DrawCheatsMenu(MenuScreen *menu) {
    FontWindow window;
    FontWindow first_window;
    MenuOption *entry;
    s32 entry_count;
    s32 entry_index;
    s32 draw_index;
    s32 draw_y;
    s32 line_spacing;
    s32 color;
    s32 enabled;

    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    SetupGifPaging(0);
    if ((menu->data.options.flags & 1) && menu->data.options.list->text == 0) {
        libc_memset(&first_window, 0, sizeof(first_window));
        first_window.bottom = menu->height + 1;
        first_window.right = menu->width + 1;
        first_window.x = menu->width >> 1;
        first_window.top = 1;
        first_window.left = 1;
        first_window.y = menu->height / 3;
        first_window.line_height = 16;
        first_window.flags = FONT_WINDOW_CENTER_X;

        window = first_window;
        font_print_window_regular(&window, MENU_TEXT_COLOUR, msg_string(TEXT_NO_CHEATS), -1);
    }
    entry_count = 0;
    while (menu->data.options.list[entry_count].text != 0) {
        entry_count++;
    }
    line_spacing = menu->height / (entry_count + 1);
    draw_y = menu->height / (entry_count + 1) - 8;
    entry_index = 0;
    draw_index = 0;
    if (menu->data.options.list[0].text != 0) {
        do {
            entry = &menu->data.options.list[draw_index];
            color = entry_index == menu->data.options.selection ? MENU_SELECTED_COLOUR : MENU_TEXT_COLOUR;
            enabled = 0;
            if (entry->flag != 0) {
                enabled = *entry->flag;
            }
            FontPrintNormal(12, draw_y, color, msg_string(entry->text), -1);
            font_print_right(menu->width - 12, draw_y, MENU_TEXT_COLOUR,
                             msg_string(enabled ? entry->on_text : entry->off_text), -1);
            draw_y += line_spacing;
            draw_index++;
            entry_index++;
        } while (menu->data.options.list[entry_index].text != 0);
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* The buttons of a list of settings with up to four values each: Cross goes to the next value. */
int update_menu_choice_list(MenuScreen *screen) {
    MenuSystem *menu = &menu_system;

    if (menu->current->focus != screen) {
        return 0;
    }
    /* KEPT: the pointers in each block, as in update_menu_option_list. */
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
            if (menu->close_locked == 0) {
                return 1;
            }
        }
    }
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_TRIANGLE) {
            MenuSystem *menu = &menu_system;
            MenuPage *back = menu->current->back;
            if (back != 0) {
                menu->next = back;
                return 0;
            }
            if (menu->close_locked == 0) {
                return -1;
            }
        }
    }
    {
        PadState *pad = &g_controller_state;
        int before = screen->data.choices.selection;
        if ((pad->pressed_unmasked & PAD_UP) && before != 0) {
            screen->data.choices.selection = before - 1;
        }
        {
            PadState *pad = &g_controller_state;
            if (pad->pressed_unmasked & PAD_DOWN) {
                int selection = screen->data.choices.selection;
                if (screen->data.choices.list[selection + 1].text != 0) {
                    screen->data.choices.selection = selection + 1;
                }
            }
        }
        if (before != screen->data.choices.selection) {
            Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
        }
    }
    {
        MenuChoice *choice = &screen->data.choices.list[screen->data.choices.selection];
        int count = 0;
        PadState *pad;
        int *option;

        option = choice->option;
        if (option[0] != 0) {
            do {
                count++;
            } while (option[count] != 0 && count < 4);
        }
        pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_CROSS) {
            u8 *value = choice->value;
            if (value != 0) {
                *value = (*value + 1) % count;
                Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, screen->moby);
            }
        }
    }
    return 0;
}

/* Draws a list of settings, with the value of each at the right.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/ui/menus/fun_00221460.c, FUN_00221460. */
int draw_menu_choice_list(MenuScreen *screen) {
    MenuChoice *list;
    MenuChoice *choice;
    int count;
    int i;
    int row_height;
    int y;
    int colour;

    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    SetupGifPaging(0);
    count = 0;
    for (list = screen->data.choices.list; list->text != 0; list++) {
        count++;
    }
    row_height = screen->height / (count + 1);
    list = screen->data.choices.list;
    y = row_height - 8;
    for (i = 0; screen->data.choices.list[i].text != 0; i++) {
        choice = &screen->data.choices.list[i];
        if (i == screen->data.choices.selection) {
            colour = MENU_SELECTED_COLOUR;
        } else {
            colour = MENU_TEXT_COLOUR;
        }
        FontPrintNormal(12, y, colour, msg_string(choice->text), -1);
        font_print_right(screen->width - 12, y, MENU_TEXT_COLOUR, msg_string(choice->option[*choice->value]), -1);
        y += row_height;
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* ---- Help about weapons and gadgets ---- */

extern MenuGridCell pause_item_candidate_entries[];
extern MenuGridCell pause_item_list_entries[];
extern int pause_item_variant_values[];
extern MenuScreen weapon_help_icon_list;

#define HELP_WEAPONS 15

/* The help about the weapons opens: makes the list of the weapons that the player has. */
int build_weapon_help_list(void) {
    int i;
    int count = 0;
    MenuScreen *list;

    for (i = 0; i < HELP_WEAPONS; i++) {
        int id = pause_item_candidate_entries[i].id;
        if (item_available[id] != 0) {
            MenuGridCell *cell = &pause_item_list_entries[count];
            ItemInfo *info = &item_info_table[id];
            u8 gold = gold_weapon_purchased[id];
            int is_gold = gold != 0; /* KEPT: (gold != 0) << 2 in one line has a branch. */
            cell->icon = info->icon;
            cell->frame = is_gold << 2;
            cell->kind = 0;
            cell->id = id;
            cell->stream_entry = i;
            pause_item_variant_values[count] = gold ? info->gold_name_text : info->name_text;
            count++;
        }
    }
    list = &weapon_help_icon_list;
    list->data.icons.count = count;
    return 0;
}

extern MenuGridCell pause_hand_gadget_cells[];
extern MenuGridCell pause_pack_gadget_cells[];
extern MenuGridCell pause_head_gadget_cells[];
extern MenuGridCell pause_foot_gadget_cells[];
extern MenuGridCell filtered_menu_item_records[];
extern int gadget_help_name_text_ids[];
extern int gadget_help_text_ids[];
extern MenuScreen gadget_help_icon_list;

/* 6 gadgets for the hand, 3 packs, 3 for the head and 2 for the feet, in a row. */
enum GadgetRow { HAND_GADGETS_END = 6, PACK_GADGETS_END = 9, HEAD_GADGETS_END = 12, FOOT_GADGETS_END = 14 };

/* As build_weapon_help_list, for the help about the gadgets, from the four lists of where they are worn. */
int build_gadget_help_list(void) {
    int count;
    int i;
    int id;
    ItemInfo *info;

    count = 0;
    for (i = 0; i < FOOT_GADGETS_END; i++) {
        if (i < HAND_GADGETS_END) {
            id = pause_hand_gadget_cells[i].id;
        } else if (i < PACK_GADGETS_END) {
            id = pause_pack_gadget_cells[i - HAND_GADGETS_END].id;
        } else if (i < HEAD_GADGETS_END) {
            id = pause_head_gadget_cells[i - PACK_GADGETS_END].id;
        } else {
            id = pause_foot_gadget_cells[i - HEAD_GADGETS_END].id;
        }
        if (item_available[id] != 0) {
            info = &item_info_table[id];
            filtered_menu_item_records[count].icon = info->icon;
            filtered_menu_item_records[count].frame = 0;
            filtered_menu_item_records[count].kind = 0;
            filtered_menu_item_records[count].id = id;
            filtered_menu_item_records[count].stream_entry = i;
            gadget_help_name_text_ids[count] = info->name_text;
            gadget_help_text_ids[count] = info->help_text;
            count++;
        }
    }
    gadget_help_icon_list.data.icons.count = count;
    return 0;
}

/* A page opens that needs nothing. */
int pause_page_enter_noop(void) {
    return 0;
}

/* ---- Planets ---- */

extern PlanetTexts level_select_texts[];
extern MenuTextItem planet_select_items[];

/* The list of the planets opens: makes it from the planets that the player can go to, and chooses the one of the
   map. */
int enter_menu_planet_list(MenuScreen *screen) {
    int i;

    for (i = 0; i < MAP_COUNT && gGalaxyList[i] != 0; i++) {
        planet_select_items[i].text = level_select_texts[gGalaxyList[i]].planet;
        planet_select_items[i].action = 1; /* can be chosen: with 0 it would be grey, and Down would stop before it */
        planet_select_items[i].param.value = 0;
        planet_select_items[i].subtext = level_select_texts[gGalaxyList[i]].place;
    }
    planet_select_items[i].text = 0;
    screen->data.list.selected = 0;
    screen->data.list.flags |= LIST_SCROLLS_AT_ONCE;
    for (i = 0; menu_level_indices[i] != 0; i++) {
        MapState *map = &level_map_selection;
        if (map->level == menu_level_indices[i]) {
            screen->data.list.selected = i;
            break;
        }
    }
    return 0;
}

extern char planet_list_page[];
extern char *menu_system_next_page NOT_SDA;

/* The big map: Cross goes back to the first page with the planets. */
int update_level_selection_map_screen(void) {
    if (g_controller_state.pressed_unmasked & PAD_CROSS) {
        menu_system_next_page = planet_list_page;
    }
    return 0;
}

/* Draws the map of the planets in the area of the screen. */
int draw_level_selection_map_screen(MenuScreen *screen) {
    draw_level_selection_map(screen->x, screen->x + screen->width, screen->y, screen->y + screen->height);
    return MENU_DRAW_CORNER;
}

/* The buttons of a chosen planet: Cross flies there, Circle shows its movie, Triangle goes back, Start closes the
   menu. */
int update_menu_chosen_planet(MenuScreen *screen) {
    int pressed = g_controller_state.pressed_unmasked;

    if (pressed & PAD_TRIANGLE) {
        MenuSystem *menu = &menu_system;
        MenuPage *back = menu->current->back;
        if (back != 0) {
            menu->next = back;
        } else if (menu->close_locked == 0) {
            return -1;
        }
    } else if (pressed & PAD_START) {
        selected_level_index = g_current_level_index;
        return 1;
    } else if (pressed & PAD_CROSS) {
        Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, screen->moby);
        return 1;
    } else if (pressed & PAD_CIRCLE) {
        MenuSystem *menu = &menu_system;
        menu->action_value = selected_level_index;
        menu->return_page = menu->current;
        menu->close_request = MENU_CLOSE_MOVIE;
        menu->return_state = MENU_PLANETS;
        Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, screen->moby);
    }
    return 0;
}

/* ---- Questions about the memory card ---- */

/* A question opens: the answer is no until the player says yes. Takes a buffer. */
int enter_menu_prompt(MenuScreen *screen) {
    current_menu_page->confirmed = 0;
    screen->data.prompt.buffer = acquire_menu_stream_buffer(0);
    return 0;
}

/* A question closes: gives the buffer back. */
int leave_menu_prompt(MenuScreen *screen) {
    screen->data.prompt.buffer = release_menu_stream_buffer(screen->data.prompt.buffer);
    return 0;
}

extern int mode_freeze_state MACRO_ADDR;

/* The buttons of a question about the memory card: Circle is yes, Triangle no. Both go to the page before. Without a
   card that can be used it goes there by itself. */
int Menu_ConfirmPromptInput(void) {
    if (mode_freeze_state != CARD_MENU_HAS_SAVE && mode_freeze_state != CARD_MENU_READY) {
        MenuSystem *menu = &menu_system;
        menu->next = menu->current->back;
        return 0;
    }
    {
        int pressed = g_controller_state.pressed;
        if (pressed & PAD_CIRCLE) {
            MenuSystem *menu = &menu_system;
            menu->question = MENU_ASK_OVERWRITE;
            menu->next = menu->current->back;
            menu->current->confirmed = 1;
        } else if (pressed & PAD_TRIANGLE) {
            MenuSystem *menu = &menu_system;
            menu->next = menu->current->back;
            menu->current->confirmed = 0;
        }
    }
    return 0;
}

extern char fallback_prompt_text[];

/* Draws the question or message of the menu (MenuSystem.question) in the middle of the screen, with a shadow. */
int draw_prompt_box(MenuScreen *screen) {
    char *text;

    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_OFF);
    SetupGifPaging(0);
    text = fallback_prompt_text;
    switch (menu_system.question) {
        case MENU_ASK_OVERWRITE:
        case MENU_ASK_OVERWRITE_AT_END:
        case MENU_ASK_OVERWRITE_FOR_CHALLENGE:
            text = msg_string(TEXT_CARD_OVERWRITE);
            break;
        case MENU_SAYS_SAVING:
            text = msg_string(TEXT_CARD_SAVING);
            break;
    }
    {
        FontWindow window = {1,
                             screen->height + 1,
                             1,
                             screen->width + 1,
                             screen->width >> 1,
                             5,
                             0,
                             0,
                             16,
                             FONT_WINDOW_CENTER_X | FONT_WINDOW_MEASURE};

        font_print_window_small(&window, MENU_SHADOW_COLOUR, text, -1);
        window.y = (screen->height - window.text_height) >> 1;
        window.flags ^= FONT_WINDOW_MEASURE;
        font_print_window_small(&window, MENU_SHADOW_COLOUR, text, -1);
        window.top--;
        window.bottom--;
        window.left--;
        window.right--;
        window.x--;
        window.y--;
        font_print_window_small(&window, MENU_TEXT_COLOUR, text, -1);
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* ---- Movies and skill points ---- */

extern MenuTextItem *in_level_movie_lists[];

/* The list of the movies opens: takes the list of this level. */
int enter_menu_movie_list(MenuScreen *screen) {
    screen->data.list.items = in_level_movie_lists[(unsigned int)g_current_level_index % LEVEL_COUNT];
    return 0;
}

/* The buttons of a screen that shows the picture of one of the 30 skill points: Cross goes to the next, Circle to the
   one before. */
int handle_cyclic_menu_selection_input(MenuScreen *screen) {
    PadState *pad = &g_controller_state; /* KEPT: one in each block, as in update_menu_option_list. */
    int pressed, before;

    if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
        if (menu_system.close_locked == 0) {
            return 1;
        }
    }
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_TRIANGLE) {
            MenuSystem *menu = &menu_system;
            MenuPage *back = menu->current->back;
            if (back != 0) {
                menu->next = back;
                return 0;
            }
            if (menu->close_locked == 0) {
                return -1;
            }
        }
    }
    {
        PadState *pad = &g_controller_state;
        pressed = pad->pressed;
    }
    before = screen->data.list.selected;
    if (pressed & PAD_CROSS) {
        screen->data.list.selected = (before + 1) % SKILL_POINTS;
    } else if (pressed & PAD_CIRCLE) {
        screen->data.list.selected = (before + SKILL_POINTS - 1) % SKILL_POINTS;
    }
    if (screen->data.list.selected != before) {
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
    }
    return 0;
}

#define CYCLE_PICTURES 12

/* As handle_cyclic_menu_selection_input, for one of 12 pictures, also with left and right. */
int update_menu_cycle_selection(MenuScreen *screen) {
    PadState *pad = &g_controller_state; /* KEPT: one in each block, as in update_menu_option_list. */
    int pressed;

    if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
        if (menu_system.close_locked == 0) {
            return 1;
        }
    }
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_TRIANGLE) {
            MenuSystem *menu = &menu_system;
            MenuPage *back = menu->current->back;
            if (back != 0) {
                menu->next = back;
                return 0;
            }
            if (menu->close_locked == 0) {
                return -1;
            }
        }
    }
    {
        PadState *pad = &g_controller_state;
        pressed = pad->pressed;
    }
    if (pressed & (PAD_CROSS | PAD_RIGHT)) {
        screen->data.cycle.selection = (screen->data.cycle.selection + 1) % CYCLE_PICTURES;
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
    } else if (pressed & (PAD_CIRCLE | PAD_LEFT)) {
        screen->data.cycle.selection = (screen->data.cycle.selection + CYCLE_PICTURES - 1) % CYCLE_PICTURES;
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
    }
    return 0;
}

typedef struct {
    char c[2];
} Glyph2;
extern char menu_side_indicator_set_glyph_string[];
extern char menu_side_indicator_clear_glyph_string[];
/* KEPT: another type of result. */
extern int GetFrameTex_v(int) __asm__("func_00200248");
/* KEPT: other argument types. */
extern void draw_rotated_sprite_v(float, float, int, int, int, float, float, float) __asm__("func_00200E38");

/* Draws a button and an arrow: to the left when the screen is set so, else to the right. */
int draw_menu_side_indicator(MenuScreen *screen) {
    Glyph2 text;

    SetupGifPaging(0);
    if (screen->data.options.selection != 0) {
        text = *(Glyph2 *)menu_side_indicator_set_glyph_string;
        FontPrintNormal(4, screen->height / 2 - 8, MENU_TEXT_COLOUR, &text, -1);
        draw_rotated_sprite_v(640.0f, (float)(screen->height * 8), 32, 16,
                              GetFrameTex_v(GetIconFrame(HUD_ICON_MENU_PARTS, 6)), 128.0f, 256.0f, 0.0f);
    } else {
        text = *(Glyph2 *)menu_side_indicator_clear_glyph_string;
        FontPrintNormal(screen->width - 24, screen->height / 2 - 8, MENU_TEXT_COLOUR, &text, -1);
        draw_rotated_sprite_v(192.0f, (float)(screen->height * 8), 32, 16,
                              GetFrameTex_v(GetIconFrame(HUD_ICON_MENU_PARTS, 6)), 128.0f, 256.0f, DEG(180));
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* Draws the names of the planet and the place of the chosen entry. */
int draw_selected_menu_item_text(MenuScreen *screen) {
    MenuScreen *list = current_menu_page->focus;
    int planet = list->data.list.items[list->data.list.selected].param.value;

    SetupGifPaging(0);
    if (planet == -1) {
        FontPrintCenter(screen->width / 2, screen->height / 2 - 8, MENU_TEXT_COLOUR, msg_string(TEXT_ALL_LEVELS), -1);
    } else {
        FontPrintCenter(screen->width / 2, screen->height / 3 - 8, MENU_TEXT_COLOUR,
                        msg_string(level_select_texts[planet].planet), -1);
        FontPrintCenter(screen->width / 2, screen->height * 2 / 3 - 8, MENU_TEXT_COLOUR,
                        msg_string(level_select_texts[planet].place), -1);
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* ---- The end of the game, and the credits ---- */

extern int pause_restart_reset_flag MACRO_ADDR;
extern MenuPage restart_confirm_page;

extern unsigned char gold_bolts_collected_18[];
#define LAST_SKILL_POINT 29

/* The buttons after the game was won. Circle saves the game first. Cross goes back to the last level: the game as
   keep_game_in_buffer_once kept it at the start of the level comes back, but the cheats, the goodies, the gold bolts of
   the last level and the last skill point stay. */
int update_menu_game_won(void) {
    int pressed = g_controller_state.pressed;

    if (pressed & PAD_CIRCLE) {
        mode_freeze_flags |= CARD_FLAG_SAVE;
        mode_freeze_init(FREEZE_CARD, &restart_confirm_page, 0);
        return 0;
    }
    if (pressed & PAD_CROSS) {
        /* What was found after the save stays found. */
        u8 gold_bolts[4];
        u8 cheats[12];
        u8 goodies[12];
        u8 skill_point;
        int i;

        {
            u8 *done = gSkillPoints;
            skill_point = done[LAST_SKILL_POINT];
        }
        for (i = 0; i < 4; i++) {
            gold_bolts[i] = gold_bolts_collected_18[i];
        }
        copy_memory_aligned(cheats, gCheats, sizeof(cheats));
        copy_memory_aligned(goodies, selector_available, sizeof(goodies));
        {
            MenuSystem *menu = &menu_system;
            memcard_RestoreGame(menu->kept_save);
        }
        {
            u8 *done = gSkillPoints;
            done[LAST_SKILL_POINT] = skill_point;
        }
        for (i = 0; i < 4; i++) {
            gold_bolts_collected_18[i] = gold_bolts[i];
        }
        copy_memory_aligned(gCheats, cheats, sizeof(cheats));
        copy_memory_aligned(selector_available, goodies, sizeof(goodies));
        challenge_mode = 1;
        pause_restart_reset_flag = 0;
        memcard_Save(0, -1);
        clear_level_moby_states();
        FadeToBlack(scale_game_frame_count(16));
        g_hero.fall_fade_pending = 1;
        return -1;
    }
    return 0;
}

/* MenuTextBoxData.step: the parts of the credits. A list first waits, then moves up, then waits again when all of it
   was shown; one text only waits. */
enum CreditsStep {
    CREDITS_START = 0,
    CREDITS_INSOMNIAC = 1,
    CREDITS_INSOMNIAC_MOVES = 2,
    CREDITS_INSOMNIAC_ENDS = 3,
    CREDITS_MARK_CERNY = 4,
    CREDITS_SONY_AMERICA = 5,
    CREDITS_SONY_AMERICA_MOVES = 6,
    CREDITS_SONY_AMERICA_ENDS = 7,
    CREDITS_SONY_EUROPE = 8,
    CREDITS_SONY_EUROPE_MOVES = 9,
    CREDITS_SONY_EUROPE_ENDS = 10,
    CREDITS_COMPOSER = 11,
    CREDITS_VOICE_ACTORS = 12,
    CREDITS_VOICE_ACTORS_MOVES = 13,
    CREDITS_VOICE_ACTORS_ENDS = 14,
    CREDITS_NAUGHTY_DOG = 15,
    CREDITS_THANKS = 16,
    CREDITS_THANKS_MOVES = 17,
    CREDITS_THANKS_ENDS = 18,
    CREDITS_LAST = 19
};

/* The credits start. */
int enter_menu_credits(MenuScreen *screen) {
    screen->data.textbox.countdown = 0;
    screen->data.textbox.step = CREDITS_START;
    screen->data.textbox.scroll = 0;
    return 0;
}

extern int timed_sequence_title_id;
extern s32 timed_sequence_page1[];
extern s32 timed_sequence_page2[];
extern s32 timed_sequence_page3[];
extern s32 timed_sequence_page4[];
extern s32 timed_sequence_page5[];

/* The credits. Holding all four shoulder buttons makes them twice as fast; when the menu was opened with MENU_CREDITS
   they can only be left with Triangle and these four. */
int update_menu_credits(MenuScreen *screen) {
    PadState *pad = &g_controller_state;
    MenuSystem *menu = &menu_system;
    int fast = (*(long *)&pad->held & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1)) == (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1);
    int before;

    if (menu->credits_only == 0 || (fast && (pad->held & PAD_TRIANGLE))) {
        if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
            if (menu->close_locked == 0) {
                return 1;
            }
        }
        {
            PadState *pad = &g_controller_state;
            if (pad->pressed_unmasked & PAD_TRIANGLE) {
                MenuSystem *menu = &menu_system;
                MenuPage *back = menu->current->back;
                if (back != 0) {
                    menu->next = back;
                    return 0;
                }
                if (menu->close_locked == 0) {
                    return -1;
                }
            }
        }
    }
    before = screen->data.textbox.countdown;
    screen->data.textbox.countdown = before - 1;
    if (fast) {
        screen->data.textbox.countdown = before - 2;
    }
    if (screen->data.textbox.countdown < 0) {
        screen->data.textbox.countdown = 0;
    }
    switch (screen->data.textbox.step) {
        case CREDITS_START:
            screen->data.textbox.step++;
            screen->data.textbox.countdown = scale_game_frame_count(180);
            screen->data.textbox.scroll = 0;
            timed_sequence_title_id = TEXT_CREDITS_INSOMNIAC;
            screen->data.textbox.text_list = timed_sequence_page1;
            break;
        case CREDITS_INSOMNIAC:
        case CREDITS_SONY_AMERICA:
        case CREDITS_SONY_EUROPE:
        case CREDITS_VOICE_ACTORS:
        case CREDITS_THANKS:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            screen->data.textbox.scroll_done = 0;
            screen->data.textbox.step++;
            break;
        case CREDITS_INSOMNIAC_MOVES:
        case CREDITS_SONY_AMERICA_MOVES:
        case CREDITS_SONY_EUROPE_MOVES:
        case CREDITS_VOICE_ACTORS_MOVES:
        case CREDITS_THANKS_MOVES:
            before = screen->data.textbox.scroll;
            screen->data.textbox.scroll = before + 10;
            if (fast) {
                screen->data.textbox.scroll = before + 20;
            }
            if (screen->data.textbox.scroll_done == 0) {
                return 0;
            }
            screen->data.textbox.countdown = scale_game_frame_count(180);
            screen->data.textbox.step++;
            break;
        case CREDITS_MARK_CERNY:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            screen->data.textbox.step = CREDITS_SONY_AMERICA;
            screen->data.textbox.countdown = scale_game_frame_count(180);
            screen->data.textbox.scroll = 0;
            timed_sequence_title_id = TEXT_CREDITS_SONY_AMERICA;
            screen->data.textbox.text_list = timed_sequence_page2;
            break;
        case CREDITS_INSOMNIAC_ENDS:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            timed_sequence_title_id = TEXT_CREDITS_CERNY_GAMES;
            screen->data.textbox.text_id = TEXT_CREDITS_MARK_CERNY;
            screen->data.textbox.countdown = scale_game_frame_count(240);
            screen->data.textbox.scroll = 0;
            screen->data.textbox.step++;
            break;
        case CREDITS_SONY_AMERICA_ENDS:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            timed_sequence_title_id = TEXT_CREDITS_SONY_EUROPE;
            screen->data.textbox.text_list = timed_sequence_page3;
            screen->data.textbox.countdown = scale_game_frame_count(240);
            screen->data.textbox.scroll = 0;
            screen->data.textbox.step++;
            break;
        case CREDITS_SONY_EUROPE_ENDS:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            timed_sequence_title_id = TEXT_CREDITS_MUSIC_BY;
            screen->data.textbox.text_id = TEXT_CREDITS_COMPOSER;
            screen->data.textbox.countdown = scale_game_frame_count(240);
            screen->data.textbox.scroll = 0;
            screen->data.textbox.step++;
            break;
        case CREDITS_COMPOSER:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            screen->data.textbox.countdown = scale_game_frame_count(180);
            screen->data.textbox.scroll = 0;
            timed_sequence_title_id = TEXT_CREDITS_VOICE_ACTORS;
            screen->data.textbox.text_list = timed_sequence_page4;
            screen->data.textbox.step = CREDITS_VOICE_ACTORS;
            break;
        case CREDITS_VOICE_ACTORS_ENDS:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            timed_sequence_title_id = 0;
            screen->data.textbox.text_id = TEXT_CREDITS_NAUGHTY_DOG;
            screen->data.textbox.countdown = scale_game_frame_count(240);
            screen->data.textbox.scroll = 0;
            screen->data.textbox.step++;
            break;
        case CREDITS_NAUGHTY_DOG:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            screen->data.textbox.countdown = scale_game_frame_count(180);
            screen->data.textbox.scroll = 0;
            timed_sequence_title_id = TEXT_CREDITS_SPECIAL_THANKS;
            screen->data.textbox.text_list = timed_sequence_page5;
            screen->data.textbox.step = CREDITS_THANKS;
            break;
        case CREDITS_THANKS_ENDS:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            timed_sequence_title_id = 0;
            screen->data.textbox.text_id = TEXT_CREDITS_NO_CHICKENS_HARMED;
            {
                /* KEPT: a pointer; with the field itself the step is read before the title is set. */
                s32 *step = &screen->data.textbox.step;
                *step = *step + 1;
            }
            screen->data.textbox.countdown = scale_game_frame_count(300);
            break;
        case CREDITS_LAST:
            if (screen->data.textbox.countdown != 0) {
                return 0;
            }
            {
                MenuSystem *menu = &menu_system;
                if (menu->credits_only != 0) {
                    return 1;
                }
            }
            break;
    }
    return 0;
}

/* Draws the part of the credits that is on: a list of texts that moves up, or one text at the top. */
int draw_menu_credits(MenuScreen *screen) {
    FontWindow window;
    int y;
    int scrolled;
    int i;

    VU1_addGSregister(GS_REG_TEST, GS_DEPTH_ALWAYS);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    SetupGifPaging(0);
    set_menu_text_window(&window, screen);
    window.flags = FONT_WINDOW_CENTER_X | FONT_WINDOW_SUBPIXEL;
    window.right = screen->x + screen->width;
    window.top = screen->y + 4;
    window.bottom = screen->y + screen->height - 4;
    window.left = screen->x;
    window.x = screen->x + (screen->width >> 1);
    window.x_part = 0;
    window.y_part = 0;
    switch (screen->data.textbox.step) {
        case CREDITS_INSOMNIAC:
        case CREDITS_INSOMNIAC_MOVES:
        case CREDITS_INSOMNIAC_ENDS:
        case CREDITS_SONY_AMERICA:
        case CREDITS_SONY_AMERICA_MOVES:
        case CREDITS_SONY_AMERICA_ENDS:
        case CREDITS_SONY_EUROPE:
        case CREDITS_SONY_EUROPE_MOVES:
        case CREDITS_SONY_EUROPE_ENDS:
        case CREDITS_VOICE_ACTORS:
        case CREDITS_VOICE_ACTORS_MOVES:
        case CREDITS_VOICE_ACTORS_ENDS:
        case CREDITS_THANKS:
        case CREDITS_THANKS_MOVES:
        case CREDITS_THANKS_ENDS:
            scrolled = (screen->data.textbox.scroll >> 4) - 4;
            y = screen->y - scrolled;
            for (i = 0; screen->data.textbox.text_list[i] != -1; i++) {
                window.y = y;
                window.y_part = (screen->data.textbox.scroll >> 4) & 15;
                font_print_window_regular(&window, MENU_TEXT_COLOUR, msg_string(screen->data.textbox.text_list[i]), -1);
                y += window.text_height;
                y += 10;
            }
            if (y + 24 < screen->y + screen->height) {
                screen->data.textbox.scroll_done = 1;
            }
            break;
        case CREDITS_MARK_CERNY:
        case CREDITS_COMPOSER:
        case CREDITS_NAUGHTY_DOG:
        case CREDITS_LAST:
            window.y = screen->y + 32;
            font_print_window_regular(&window, MENU_TEXT_COLOUR, msg_string(screen->data.textbox.text_id), -1);
            break;
        case CREDITS_START:
            break;
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* Draws two hints: gold weapons can be bought now, and what all of them are good for. */
int ObtainAllGoldWeaponsMenu(MenuScreen *screen) {
    FontWindow window;
    FontWindow first;
    int x, y;

    libc_memset(&first, 0, sizeof(first));
    first.bottom = *(unsigned short *)&screen->height;
    first.right = *(unsigned short *)&screen->width;
    first.line_height = 16;
    window = first;
    x = 24;
    y = 4;
    SetupGifPaging(0);
    draw_hud_sprite(GetIconFrame(HUD_ICON_MAP_PARTS, 6), 4, y + 8, 16, 16, 128);
    window.x = x;
    window.y = y;
    font_print_window_regular(&window, MENU_TEXT_COLOUR, msg_string(TEXT_BUY_GOLD_WEAPONS), -1);
    y = window.text_height + 16;
    window.y = y;
    draw_hud_sprite(GetIconFrame(HUD_ICON_MAP_PARTS, 6), 4, y + 8, 16, 16, 128);
    font_print_window_regular(&window, MENU_TEXT_COLOUR, msg_string(TEXT_OBTAIN_ALL_FOR_GOODIES), -1);
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* All there are. */
#define GOLD_BOLTS 40
#define GOLD_WEAPONS 10

/* Draws how many gold bolts, gold weapons and skill points the player has, with a tick when that is all. With the small
   font when the widest text does not fit.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/textbin/ui/menus/draw_localized_three_option_menu.c,
   draw_localized_three_option_menu. */
s32 draw_completion_counts(MenuScreen *menu) {
    char text_buffer[80];
    s32 font_texture_index;
    u8 *glyphs;
    s32 maximum_text_width;
    s32 measured_width;
    s32 line_spacing;
    s32 draw_y;

    font_texture_index = EFFECT_TEXTURE_FONT;
    SetupGifPaging(0);
    line_spacing = menu->height / 5;
    draw_y = menu->height / 5 - 8;
    maximum_text_width = 0;
    sprintf(text_buffer, msg_string(TEXT_COUNT_GOLD_BOLTS), count_gold_bolts(), GOLD_BOLTS);
    measured_width = measure_text_width_regular(text_buffer, -1);
    if (maximum_text_width < measured_width) {
        maximum_text_width = measured_width;
    }
    sprintf(text_buffer, msg_string(TEXT_COUNT_GOLD_WEAPONS), count_gold_weapons(), GOLD_WEAPONS);
    measured_width = measure_text_width_regular(text_buffer, -1);
    if (maximum_text_width < measured_width) {
        maximum_text_width = measured_width;
    }
    sprintf(text_buffer, msg_string(TEXT_COUNT_SKILL_POINTS), count_skill_points(), SKILL_POINTS);
    measured_width = measure_text_width_regular(text_buffer, -1);
    if (maximum_text_width < measured_width) {
        maximum_text_width = measured_width;
    }
    glyphs = normal_font_metrics;
    if (menu->width < maximum_text_width + 24) {
        font_texture_index = EFFECT_TEXTURE_FONT_SMALL;
        glyphs = small_font_metrics;
    }
    disable_font_color_codes();
    FontPrintCenter(menu->width >> 1, draw_y, MENU_TEXT_COLOUR, msg_string(TEXT_YOU_HAVE), -1);
    draw_y += line_spacing;
    draw_menu_selection_marker(11, draw_y + 9, count_gold_bolts() == GOLD_BOLTS);
    sprintf(text_buffer, msg_string(TEXT_COUNT_GOLD_BOLTS), count_gold_bolts(), GOLD_BOLTS);
    FontPrint(20, draw_y, MENU_TEXT_COLOUR, text_buffer, -1, GetEffectTex64(font_texture_index), glyphs);
    draw_y += line_spacing;
    draw_menu_selection_marker(11, draw_y + 9, count_gold_weapons() == GOLD_WEAPONS);
    sprintf(text_buffer, msg_string(TEXT_COUNT_GOLD_WEAPONS), count_gold_weapons(), GOLD_WEAPONS);
    FontPrint(20, draw_y, MENU_TEXT_COLOUR, text_buffer, -1, GetEffectTex64(font_texture_index), glyphs);
    draw_y += line_spacing;
    draw_menu_selection_marker(11, draw_y + 9, count_skill_points() == SKILL_POINTS);
    sprintf(text_buffer, msg_string(TEXT_COUNT_SKILL_POINTS), count_skill_points(), SKILL_POINTS);
    FontPrint(20, draw_y, MENU_TEXT_COLOUR, text_buffer, -1, GetEffectTex64(font_texture_index), glyphs);
    enable_font_color_codes();
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* ---- Lists of saves ---- */

/* Draws the names of the planet and the place of the chosen save. */
int draw_selected_save_place(MenuScreen *screen) {
    MenuSystem *menu = &menu_system;
    MemoryCardState *card = &memory_card_state;
    int planet = card->card[0].slots[menu->current->focus->data.save.slot].level;

    SetupGifPaging(0);
    if (card->state <= CARD_IDLE && card->job < 0 && menu->card_idle_frames >= CARD_QUIET_TIME &&
        card->card[0].type == CARD_TYPE_PS2) {
        if (planet == -1) {
            FontPrintCenter(screen->width / 2, screen->height / 2 - 8, MENU_TEXT_COLOUR, msg_string(TEXT_EMPTY), -1);
        } else {
            FontPrintCenter(screen->width / 2, 4, MENU_TEXT_COLOUR, msg_string(level_select_texts[planet].planet), -1);
            FontPrintCenter(screen->width / 2, 20, MENU_TEXT_COLOUR, msg_string(level_select_texts[planet].place), -1);
        }
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* The list of the saves opens: takes a buffer for the save. */
int enter_save_slot_screen(MenuScreen *screen) {
    initialize_menu_stream_buffers(1);
    screen->data.save.save_data = acquire_menu_stream_buffer(0);
    screen->data.save.step = SAVE_IDLE;
    return 0;
}

/* The list of the saves closes: gives the buffer back. */
int leave_save_slot_screen(MenuScreen *screen) {
    screen->data.save.save_data = release_menu_stream_buffer(screen->data.save.save_data);
    return 0;
}

extern int memcard_selected_slot MACRO_ADDR;
extern int memory_card_error_latch MACRO_ADDR;
extern int game_clock_ticks MACRO_ADDR;
/* The date of a save. KEPT: copied as 8 bytes; as the struct in McSaveSlot it would be copied by words. */
typedef struct {
    char b[8];
} SaveDate;
extern SaveDate save_clock_time MACRO_ADDR;
extern MenuPage save_overwrite_confirm_page;
extern int save_confirm_slot;
extern void prepare_save_game(int, int);

/* The list to save the game. A save that is already there is only written over after a question. While the card works
   the buttons do nothing; when it is done the list shows the new save at once. */
int saving_data_menu(MenuScreen *screen) {
    MenuSystem *menu = &menu_system;
    int step;
    int before;

    if (menu->current->focus != screen) {
        return 0;
    }
    step = screen->data.save.step;
    if (step == SAVE_IDLE) {
        MenuPage *previous = menu->previous;
        if (previous == &save_overwrite_confirm_page) {
            if (previous->confirmed != 0) {
                screen->data.save.step = SAVE_START;
            }
        }
        step = screen->data.save.step;
    }
    if (step == SAVE_START) {
        MenuSystem *menu;

        prepare_save_game(screen->data.save.save_data, screen->data.save.slot);
        menu = &menu_system;
        menu->card_op_text = TEXT_CARD_SAVING;
        menu->card_op_pending = 1;
        memory_card_error_latch = 0;
    }
    screen->data.save.step = SAVE_STARTED;
    before = screen->data.save.slot;
    {
        MenuSystem *menu = &menu_system;

        if (menu->card_op_pending != 0) {
            char *dates;
            MemoryCardState *card = &memory_card_state;

            if (card->state > CARD_IDLE) {
                return 0;
            }
            if (card->job >= 0) {
                return 0;
            }
            if (menu->card_idle_frames < CARD_QUIET_TIME) {
                return 0;
            }
            menu->card_op_pending = 0;
            if (card->error != 0 || card->card[0].result != 0 || memory_card_error_latch != 0) {
                MemoryCardState *card = &memory_card_state;
                MenuSystem *menu = &menu_system;

                mode_freeze_flags |= CARD_FLAG_SAVE_FAILED;
                card->save_requests = 0;
                mode_freeze_init(FREEZE_CARD, menu->current, 0);
                return 0;
            }
            dates = (char *)&card->card[0].slots[0].name; /* KEPT: the first date; with the index the sum is another. */
            card->save_requests = 1;
            card->card[0].slots[card->card[0].save_index].bolts = gBolts;
            card->card[0].slots[card->card[0].save_index].level = g_current_level_index;
            card->card[0].slots[card->card[0].save_index].time = game_clock_ticks;
            *(SaveDate *)(dates + card->card[0].save_index * sizeof(McSaveSlot)) = save_clock_time;
            card->card[0].slots[card->card[0].save_index].challenge_mode_count = challenge_mode_count;
        }
    }
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
            MenuSystem *menu = &menu_system;
            if (menu->close_locked == 0) {
                return 1;
            }
        }
    }
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_TRIANGLE) {
            MenuSystem *menu = &menu_system;
            MenuPage *back = menu->current->back;
            if (back != 0) {
                menu->next = back;
                return 0;
            }
            if (menu->close_locked == 0) {
                return -1;
            }
        }
    }
    if (mode_freeze_state != CARD_MENU_HAS_SAVE && mode_freeze_state != CARD_MENU_READY) {
        MenuSystem *menu = &menu_system;
        menu->next = menu->current->back;
        return 0;
    }
    {
        MemoryCardState *card = &memory_card_state;
        int pressed;
        int slot;

        if (card->state > CARD_IDLE) {
            return 0;
        }
        if (card->job >= 0) {
            return 0;
        }
        {
            MenuSystem *menu = &menu_system;
            if (menu->card_idle_frames < CARD_QUIET_TIME) {
                return 0;
            }
        }
        if (card->card[0].type != CARD_TYPE_PS2) {
            return 0;
        }
        if (screen->data.save.flags & SAVE_ONLY_BUTTONS) {
            PadState *pad = &g_controller_state;
            pressed = pad->raw_pressed;
        } else {
            PadState *pad = &g_controller_state;
            pressed = pad->pressed;
        }
        slot = memcard_selected_slot;
        screen->data.save.slot = slot;
        if ((pressed & PAD_UP) && slot != 0) {
            screen->data.save.slot = slot - 1;
        }
        if ((pressed & PAD_DOWN) && screen->data.save.slot < MEMORY_CARD_SLOTS - 1) {
            screen->data.save.slot = screen->data.save.slot + 1;
        }
        memcard_selected_slot = screen->data.save.slot;
        if (pressed & PAD_CROSS) {
            MemoryCardState *card = &memory_card_state;

            if (card->card[0].type == CARD_TYPE_PS2) {
                if (card->card[0].slots[memcard_selected_slot].level != -1) {
                    MenuSystem *menu = &menu_system;

                    menu->question = MENU_ASK_OVERWRITE;
                    menu->next = &save_overwrite_confirm_page;
                    save_confirm_slot = screen->data.save.slot;
                } else {
                    screen->data.save.step = SAVE_START;
                }
            }
        }
    }
    if (screen->data.save.slot != before) {
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
    }
    return 0;
}

/* The list to load a game. When the save was read, the sound is set as the save says and its level is loaded. */
int loading_data_menu(MenuScreen *screen) {
    MenuSystem *menu = &menu_system;
    int before = screen->data.save.slot;

    if (menu->card_op_pending != 0) {
        MemoryCardState *card = &memory_card_state;

        if (card->state > CARD_IDLE) {
            return 0;
        }
        if (card->job >= 0) {
            return 0;
        }
        if (menu->card_idle_frames < CARD_QUIET_TIME) {
            return 0;
        }
        menu->card_op_pending = 0;
        if (card->error != 0 || card->card[0].result != 0 || memory_card_error_latch != 0) {
            MemoryCardState *card = &memory_card_state;
            MenuSystem *menu = &menu_system;

            mode_freeze_flags |= CARD_FLAG_LOAD_FAILED;
            card->save_requests = 0;
            mode_freeze_init(FREEZE_CARD, menu->current, 0);
            return 0;
        }
        {
            int volume = sound_volume;
            SoundVoices *voices = &voice_pool;

            card->save_requests = 1;
            voices->group_volume[VOLUME_SOUNDS] = volume * 8 / 10;
            voices->group_volume[VOLUME_MUSIC] = music_volume;
            voices->group_volume[VOLUME_SPEECH] = volume * 8 / 10;
            voices->group_volume[VOLUME_GROUP_3] = volume * 7 / 10;
            voices->group_volume[VOLUME_GROUP_4] = volume * 7 / 10;
            voices->group_volume[VOLUME_GROUP_5] = volume;
            snd_SetPlaybackMode(playback_mode == 0);
            request_space_load(g_current_level_index);
            screen_globals_base[0] = 0;
            return 0;
        }
    }
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_MENU_CLOSE) {
            if (menu->close_locked == 0) {
                return 1;
            }
        }
    }
    {
        PadState *pad = &g_controller_state;
        if (pad->pressed_unmasked & PAD_TRIANGLE) {
            MenuSystem *menu = &menu_system;
            MenuPage *back = menu->current->back;
            if (back != 0) {
                menu->next = back;
                return 0;
            }
            if (menu->close_locked == 0) {
                return -1;
            }
        }
    }
    if (mode_freeze_state != CARD_MENU_HAS_SAVE && mode_freeze_state != CARD_MENU_READY) {
        MenuSystem *menu = &menu_system;
        menu->next = menu->current->back;
        return 0;
    }
    {
        MemoryCardState *card = &memory_card_state;
        int pressed;
        int slot;

        if (card->state > CARD_IDLE) {
            return 0;
        }
        if (card->job >= 0) {
            return 0;
        }
        {
            MenuSystem *menu = &menu_system;
            if (menu->card_idle_frames < CARD_QUIET_TIME) {
                return 0;
            }
        }
        if (card->card[0].type != CARD_TYPE_PS2) {
            return 0;
        }
        if (screen->data.save.flags & SAVE_ONLY_BUTTONS) {
            PadState *pad = &g_controller_state;
            pressed = pad->raw_pressed;
        } else {
            PadState *pad = &g_controller_state;
            pressed = pad->pressed_unmasked;
        }
        slot = memcard_selected_slot;
        screen->data.save.slot = slot;
        if ((pressed & PAD_UP) && slot != 0) {
            screen->data.save.slot = slot - 1;
        }
        if ((pressed & PAD_DOWN) && screen->data.save.slot < MEMORY_CARD_SLOTS - 1) {
            screen->data.save.slot = screen->data.save.slot + 1;
        }
        memcard_selected_slot = screen->data.save.slot;
        if (pressed & PAD_CROSS) {
            MemoryCardState *card = &memory_card_state;

            if (card->card[0].type == CARD_TYPE_PS2) {
                if (card->card[0].slots[memcard_selected_slot].level >= 0) {
                    MenuSystem *menu;

                    Moby_PlaySound(MENU_SOUND_CHOOSE, MENU_SOUND_FLAGS, screen->moby);
                    card->chosen_card = 0;
                    card->card[0].save_index = screen->data.save.slot;
                    if (card->job < 0) {
                        card->job_card = 0;
                        card->job = CARD_JOB_LOAD;
                    }
                    menu = &menu_system;
                    menu->card_op_pending = 1;
                    menu->card_op_text = TEXT_CARD_LOADING;
                    memory_card_error_latch = 0;
                }
            }
        }
    }
    if (screen->data.save.slot != before) {
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
    }
    return 0;
}

extern MenuPage save_menu_overwrite_confirm_page;
extern MenuPage save_menu_load_confirm_page;

extern void save_new_game(int, int);

/* The list to save at the end of the game, and before it starts again in challenge mode. Circle goes on without a
   save. */
s32 update_menu_save_at_end(MenuScreen *screen) {
    s32 before;
    s32 pressed;
    s32 cursor;
    s32 slot;
    s32 flags;
    MenuPage *back;

    if (menu_system.current->focus != screen) {
        return 0;
    }
    before = screen->data.save.slot;
    if (screen->data.save.step == SAVE_IDLE && menu_system.previous == &save_menu_overwrite_confirm_page &&
        menu_system.previous->confirmed != 0) {
        screen->data.save.step = SAVE_START;
    }
    if (screen->data.save.step == SAVE_IDLE && menu_system.previous == &save_menu_load_confirm_page &&
        menu_system.previous->confirmed != 0) {
        screen->data.save.step = SAVE_START;
    }
    if (screen->data.save.step == SAVE_START) {
        if (screen->data.save.flags & SAVE_FOR_CHALLENGE) {
            start_challenge_mode(screen->data.save.slot);
        } else {
            save_new_game(screen->data.save.save_data, screen->data.save.slot);
        }
        menu_system.card_op_pending = 1;
        menu_system.card_op_text = TEXT_CARD_SAVING;
        memory_card_error_latch = 0;
    }
    screen->data.save.step = SAVE_STARTED;

    if (menu_system.card_op_pending != 0) {
        if (memory_card_state.state > CARD_IDLE || memory_card_state.job >= 0 ||
            menu_system.card_idle_frames < CARD_QUIET_TIME) {
            return 0;
        }
        menu_system.card_op_pending = 0;
        if (memory_card_state.error != 0 || memory_card_state.card[0].result != 0 || memory_card_error_latch != 0) {
            if (pause_restart_reset_flag != 0) {
                mode_freeze_flags |= CARD_FLAG_SAVE_FAILED;
                mode_freeze_init(FREEZE_SAVE_FAILED, menu_system.current, memory_card_state.save_requests);
                memory_card_state.save_requests = 0;
                return 0;
            } else {
                mode_freeze_flags |= CARD_FLAG_SAVE_FAILED;
                memory_card_state.save_requests = 0;
                mode_freeze_init(FREEZE_CARD, menu_system.current, 0);
                return 0;
            }
        }
        memory_card_state.save_requests = 1;
        memory_card_state.card[0].slots[memory_card_state.card[0].save_index].bolts = gBolts;
        memory_card_state.card[0].slots[memory_card_state.card[0].save_index].level = g_current_level_index;
        memory_card_state.card[0].slots[memory_card_state.card[0].save_index].time = game_clock_ticks;
        *(SaveDate *)&memory_card_state.card[0].slots[memory_card_state.card[0].save_index].name = save_clock_time;
        memory_card_state.card[0].slots[memory_card_state.card[0].save_index].challenge_mode_count =
            challenge_mode_count;
        request_space_load(0);
        screen_globals_base[0] = 1;
        return 0;
    }

    if ((g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) && menu_system.close_locked == 0) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        back = menu_system.current->back;
        if (back != 0) {
            menu_system.next = back;
            return 0;
        } else if (menu_system.close_locked == 0) {
            return -1;
        }
    }
    if (mode_freeze_state != CARD_MENU_HAS_SAVE && mode_freeze_state != CARD_MENU_READY) {
        menu_system.next = menu_system.current->back;
        return 0;
    }
    if (memory_card_state.state > CARD_IDLE || memory_card_state.job >= 0 ||
        menu_system.card_idle_frames < CARD_QUIET_TIME || memory_card_state.card[0].type != CARD_TYPE_PS2) {
        return 0;
    }

    if (screen->data.save.flags & SAVE_ONLY_BUTTONS) {
        pressed = g_controller_state.raw_pressed;
    } else {
        pressed = g_controller_state.pressed;
    }
    screen->data.save.slot = memcard_selected_slot;
    if ((pressed & PAD_UP) && memcard_selected_slot != 0) {
        screen->data.save.slot = memcard_selected_slot - 1;
    }
    if (pressed & PAD_DOWN) {
        slot = screen->data.save.slot;
        if (slot < MEMORY_CARD_SLOTS - 1) {
            screen->data.save.slot = slot + 1;
        }
    }
    cursor = screen->data.save.slot;
    memcard_selected_slot = cursor;
    if ((pressed & PAD_CROSS) && memory_card_state.card[0].type == CARD_TYPE_PS2) {
        if (memory_card_state.card[0].slots[cursor].level != -1) {
            menu_system.next = (screen->data.save.flags & SAVE_FOR_CHALLENGE) ? &save_menu_load_confirm_page
                                                                              : &save_menu_overwrite_confirm_page;
            menu_system.question = (screen->data.save.flags & SAVE_FOR_CHALLENGE) ? MENU_ASK_OVERWRITE_FOR_CHALLENGE
                                                                                  : MENU_ASK_OVERWRITE_AT_END;
            save_confirm_slot = screen->data.save.slot;
        } else {
            screen->data.save.step = SAVE_START;
        }
    } else if (pressed & PAD_CIRCLE) {
        if (screen->data.save.flags & SAVE_FOR_CHALLENGE) {
            if (memory_card_state.save_requests != 0) {
                mode_freeze_init(FREEZE_CARD_REMOVED, 0, 0);
                goto sound;
            }
            memory_card_state.save_requests = 0;
            start_challenge_mode(-1);
        } else {
            goto no_save;
        }
    load:
        request_space_load(0);
        screen_globals_base[0] = 1;
        return 0;
    no_save:
        memory_card_state.save_requests = 0;
        flags = mode_freeze_flags & ~CARD_FLAG_SAVE;
        mode_freeze_flags = flags & ~CARD_FLAG_LOAD;
        memcard_restore_new_game();
        goto load;
    }
sound:
    if (screen->data.save.slot != before) {
        Moby_PlaySound(MENU_SOUND_MOVE, MENU_SOUND_FLAGS, screen->moby);
    }
    return 0;
}

#define MOST_BOLTS_SHOWN 9999999

/* Draws the five saves of the memory card, with a frame round the chosen one: the time played, how often it was started
   again in challenge mode, the bolts and the date, or that it is empty.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/ui/menus/draw_save_slot_list.c, draw_save_slot_list. */
s32 draw_save_slot_list(MenuScreen *menu) {
    char text[80];
    McSaveSlot *slot;
    s32 color;
    s32 width;
    s32 inner_right;
    s32 highlight_top;
    s32 highlight_bottom;
    s32 inner_top;
    s32 inner_bottom;
    s32 i;
    s32 y;
    s32 play_ticks;
    s32 hours;
    s32 bolts;
    s32 minutes;

    y = 4;
    SetupGifPaging(0);
    for (i = 0; i < MEMORY_CARD_SLOTS; i++) {
        width = menu->width;
        highlight_top = y - 4;
        highlight_bottom = y + 52;
        inner_right = width - 3;
        inner_top = y - 1;
        inner_bottom = y + 49;
        if (memory_card_state.state <= CARD_IDLE && memory_card_state.job < 0 &&
            menu_system.card_idle_frames >= CARD_QUIET_TIME && menu->data.save.slot == i) {
            append_screen_rect_packet(0, highlight_top, width, highlight_bottom, MENU_SELECTED_COLOUR, 0);
            append_screen_rect_packet(3, inner_top, inner_right, inner_bottom, panel_clear_color, 0);
        }
        append_screen_rect_packet(3, inner_top, inner_right, inner_bottom, 0x80303030, 0);
        slot = &memory_card_state.card[0].slots[i];
        if (memory_card_state.state > CARD_IDLE || memory_card_state.job >= 0 ||
            menu_system.card_idle_frames < CARD_QUIET_TIME || memory_card_state.card[0].type != CARD_TYPE_PS2) {
            y += 48;
        } else {
            if (slot->level == -1) {
                y += 16;
                FontPrintCenterSmall(menu->width / 2, y, MENU_TEXT_COLOUR, msg_string(TEXT_EMPTY), -1);
                y += 32;
            } else {
                play_ticks = slot->time;
                hours = play_ticks / (60 * 3600);
                minutes = play_ticks / 3600 - hours * 60;
                color = menu->data.save.slot == i ? (s32)MENU_SELECTED_COLOUR : (s32)MENU_TEXT_COLOUR;
                if (hours > 99) {
                    hours = 99;
                    minutes = 59;
                }
                sprintf(text, fmt_save_play_time, hours, minutes);
                draw_hud_sprite(GetIconFrame(HUD_ICON_MENU_PARTS, 3), 4, y, 16, 16, 128);
                FontPrintSmall(22, y, color, text, -1);
                if (slot->challenge_mode_count != 0) {
                    draw_hud_sprite(GetIconFrame(HUD_ICON_MENU_PARTS, 4), 78, y, 16, 16, 128);
                    sprintf(text, fmt_decimal, slot->challenge_mode_count < 100 ? slot->challenge_mode_count : 99);
                    FontPrintSmall(96, y, color, text, -1);
                }
                bolts = slot->bolts;
                if (bolts > MOST_BOLTS_SHOWN) {
                    bolts = MOST_BOLTS_SHOWN;
                }
                y += 16;
                if (bolts < 1000) {
                    sprintf(text, fmt_decimal, bolts);
                } else if (bolts < 1000000) {
                    sprintf(text, fmt_number_thousands, bolts / 1000, bolts % 1000);
                } else {
                    sprintf(text, fmt_save_bolt_count, bolts / 1000000, bolts % 1000000 / 1000, bolts % 1000);
                }
                draw_hud_sprite(GetIconFrame(HUD_ICON_BOLT_SPIN, 15), 4, y, 16, 16, 128);
                FontPrintSmall(22, y, color, text, -1);
                y += 16;
                sprintf(text, fmt_save_date, slot->name.date.b16, slot->name.date.b15, slot->name.date.b17);
                draw_hud_sprite(GetIconFrame(HUD_ICON_MENU_PARTS, 2), 4, y, 16, 16, 128);
                FontPrintSmall(22, y, color, text, -1);
                y += 16;
            }
        }
        if (pal_mode != 0) {
            y += 36;
        } else {
            y += 27;
        }
    }
    DoGifPaging();
    return MENU_DRAW_CORNER;
}

/* ---- Glass over a panel ---- */

/* The variables of a panel (PanelMobyPvars), with the noise that shows on it now and then. */
struct MenuFlashingPanel {
    u8 pad0[72];
    s32 active;
    s32 time;
    s32 x;
    s32 y;
    s32 width;
    s32 height;
};
/* The moby of a panel; flash is its Moby.pvars. */
struct MenuPanelOwner {
    u8 pad0[120];
    struct MenuFlashingPanel *flash;
};

void draw_menu_panel_glass(struct MenuPanelOwner *owner);

/* Draws what lies over the screen on a panel: a frame, a band, glass, and now and then noise that fades in and out
   (what the pictures show is assumed).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/ui/menus/fun_00223e28.c, draw_menu_flashing_panel. */
void draw_menu_panel_glass(struct MenuPanelOwner *owner) {
    struct MenuFlashingPanel *panel;
    s32 x;
    s32 y;
    s32 width;
    s32 height;
    s32 u;
    s32 v;
    s32 alpha;
    s32 width_adjustment;
    s32 height_adjustment;

    if (owner == 0) {
        return;
    }
    panel = owner->flash;
    if (panel == 0) {
        return;
    }
    x = panel->x;
    y = panel->y;
    width = panel->width;
    height = panel->height;
    if (x >= 512 || x + width < 0) {
        return;
    }
    if (!(pal_mode != 0 ? y < 449 : y < 417) || y + height < 0) {
        return;
    }
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    draw_hud_sprite_subpixel(GetIconFrame(HUD_ICON_MENU_PARTS, 7), x << 4, y << 4, width << 4, height << 4, 128);
    if (panel->active) {
        panel->time += 2;
        u = random_integer_below(200);
        v = random_integer_below(200);
        alpha = 128 - absolute_int(panel->time - 128);
        VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
        alpha = alpha * 2;
        VU1_addGSregister(GS_REG_ALPHA, ((u64)(alpha > 128 ? 128 : alpha) << 32) | GS_BLEND_ADD_FIXED);
        DrawTexturedQuad(x, y, width, height, u, v, width, height, 0x808080,
                         GetEffectTex64(EFFECT_TEXTURE_VENDOR_NOISE));
        if (panel->time >= 256) {
            panel->active = 0;
        }
    } else if (random_integer_below(2000) == 0) {
        panel->time = 0;
        panel->active = 1;
    }
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    width_adjustment = -2;
    height_adjustment = -2;
    DrawTexturedQuad(x, y, width, height, 0, 0, width, (height * 3) >> 1, 0x50606060,
                     GetEffectTex64(EFFECT_TEXTURE_VENDOR_BAND));
    if (width >= 76) {
        width_adjustment = -1;
    }
    if (height >= 76) {
        height_adjustment = -1;
    }
    if (width >= 151) {
        width_adjustment = 0;
    }
    if (height >= 151) {
        height_adjustment = 0;
    }
    DrawTexturedQuad(x + 1, y + 1, width + width_adjustment, height + height_adjustment, 1, 1, 62, 62, 0x80808080,
                     GetEffectTex64(EFFECT_TEXTURE_VENDOR_GLASS));
}

/* ---- Ratchet and his gear ---- */

extern int clear_preview_animation_queue(void);
extern int active_class_resource_index MACRO_ADDR;
extern Manip class_pose_manipulator;
extern Manip first_attachment_manipulator;
extern Manip second_attachment_manipulator;
extern char level_init_cleared_block[];

extern void gadget_moby_update_noop(void);
extern void update_menu_pack(Moby *);

#define NO_ANIMATION 255 /* MenuSystem.loaded_animation */
#define CLASS_NOT_LOADED 255 /* resident_class_slot_by_id */

/* The page with Ratchet opens: takes the buffers for his animations and the items, and makes him in front of the
   camera, with the plain pack on his back. */
int enter_menu_ratchet(MenuScreen *screen) {
    Moby *moby;
    int *buffer;
    int *vars;
    u8 *hidden;
    int i, j;

    initialize_menu_stream_buffers(1);
    clear_preview_animation_queue();
    {
        MenuSystem *menu = &menu_system;

        active_class_resource_index = -1;
        menu->hand_class = -1;
        menu->preview_class = -1;
        menu->stream_buffer[0] = acquire_menu_stream_buffer(MENU_BUFFER_BIG);
        menu->stream_buffer[1] = acquire_menu_stream_buffer(MENU_BUFFER_BIG);
        menu->loaded_animation[0] = NO_ANIMATION;
        menu->loaded_animation[1] = NO_ANIMATION;
        menu->read_buffer_index = 0;
        buffer = menu->binding_buffer;
        for (i = 2; i >= 0; i--) {
            *buffer = acquire_menu_stream_buffer(0);
            buffer++;
        }
    }
    {
        MenuSystem *menu = &menu_system;

        class_pose_manipulator.attached = 0;
        menu->current_gadget = -1;
        first_attachment_manipulator.attached = 0;
        second_attachment_manipulator.attached = 0;
    }
    moby = create_menu_preview_moby(MOBY_CLASS_RATCHET);
    hidden = &screen->data.scene.hidden_frames[MENU_PREVIEW_MOBYS - 1];
    for (j = MENU_PREVIEW_MOBYS - 1; j >= 0; j--) {
        *hidden = 0;
        hidden--;
    }
    if (moby != 0) {
        CameraSystem *camera = &gCamera;
        MenuSystem *menu;

        screen->data.scene.ratchet = moby;
        moby->flags = 0;
        moby->pos.x = camera->pos.f[0] + 4.0f;
        moby->pos.y = camera->pos.f[1];
        moby->pos.z = camera->pos.f[2] - 0.6f;
        moby->rot.z = DEG(180);
        moby->update = (void (*)(Moby *))gadget_moby_update_noop;
        vars = (int *)moby->pvars;
        vars[0] = (int)screen;
        vars[1] = 0;
        vars[2] = 0;
        menu = &menu_system;
        menu->unk_C0 = -1;
        FastMemSet(level_init_cleared_block, 0, 64);
        noop_callback_e(moby);
    }
    moby = create_menu_preview_moby(MOBY_CLASS_PLAIN_PACK);
    if (moby != 0) {
        *(int *)moby->pvars = (int)screen;
        moby->update = (void (*)(Moby *))update_menu_pack;
        moby->flags = MOBY_NO_BOUNDS;
    }
    screen->data.scene.plain_pack = moby;
    return 0;
}
__asm__(".section .text\n\tnop\n");

extern void clear_preview_resource_bindings(void);

/* The page with Ratchet closes: removes his mobys and gives the buffers back. */
int leave_menu_ratchet(MenuScreen *screen) {
    int *moby;
    int *buffer;
    int i;
    int j;
    MenuSystem *menu;

    moby = (int *)&screen->data.scene.ratchet;
    for (i = MENU_PREVIEW_MOBYS - 1; i >= 0; i--) {
        *moby = delete_moby(*moby);
        moby++;
    }
    menu = &menu_system;
    menu->stream_buffer[0] = release_menu_stream_buffer(menu->stream_buffer[0]);
    menu->stream_buffer[1] = release_menu_stream_buffer(menu->stream_buffer[1]);
    menu->loaded_animation[0] = NO_ANIMATION;
    menu->loaded_animation[1] = NO_ANIMATION;
    menu->read_buffer_index = 0;
    clear_preview_resource_bindings();
    buffer = &menu->binding_buffer[0];
    for (j = 2; j >= 0; j--) {
        *buffer = release_menu_stream_buffer(*buffer);
        buffer++;
    }
    return 0;
}

extern u8 resident_class_slot_by_id[];
extern HandGadgetAnimation gadget_animations[];
extern f32 drone_start_heights[];
extern f32 drone_height_velocities[];

extern int update_preview_animation_and_attachments(Moby *, Moby *, Moby *, Moby **, Moby **, Moby **);
extern s32 queue_preview_animation(s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32);
extern s32 clear_preview_animation_queue(void);
extern void update_menu_hand_item(Moby *);
extern void update_menu_helmet(Moby *);
extern void update_menu_boot(Moby *);
extern void update_menu_pack(Moby *);
extern void update_menu_body_item(Moby *);
extern void update_menu_drone(Moby *);

#define PREVIEW_DRONES 8 /* MenuPreviewSceneData.drones */
#define DRONE_START_HEIGHT 3.0f

/* The joints of Ratchet, by what the menu puts on them (assumed). */
enum MenuRatchetJoint {
    RATCHET_LEFT_LEG = 2, /* the boots are drawn here ... */
    RATCHET_RIGHT_LEG = 3,
    RATCHET_HEAD = 4,
    RATCHET_BACK = 5,
    RATCHET_LEFT_FOOT = 22, /* ... and these are made small */
    RATCHET_RIGHT_FOOT = 23,
    RATCHET_BELT = 29,
    RATCHET_PERSUADER = 30
};

/* Puts on Ratchet what is in use now: when an item has changed its old moby is removed and a new one is made. A new
   item for the hand, the head or the feet also starts the animation in which he takes it; a pack does not.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/gameplay/gadgets/load_hand_gadget.c, load_hand_gadget. */
s32 LoadHandGadget(MenuScreen *screen) {
    Moby *moby;
    s32 old_class;
    s32 old_helmet;
    s32 old_boots;
    s32 old_pack;
    s32 old_persuader;
    s32 old_map_o_matic;
    s32 old_other;
    s32 new_class;
    s32 hand_class;
    s32 hand_item;
    s32 new_item;
    s32 i;
    s32 offset;
    float *height;
    s32 is_loaded;
    Moby **drone;
    new_item = 0;
    /* The item in his hand: only when its class was read. */
    moby = screen->data.scene.hand_item;
    old_class = moby != 0 ? moby->oclass : -1;
    hand_item = menu_system.equipped[ITEM_IN_HAND];
    hand_class = item_info_table[hand_item].oclass;
    is_loaded = hand_class == menu_system.preview_class;
    if (old_class != hand_class && is_loaded) {
        delete_moby(moby);
        if (class_pose_manipulator.attached) {
            DetachManipulator((s32)screen->data.scene.ratchet, &class_pose_manipulator);
        }
        if ((g_hero.items[0].item_id != 0) && (hand_item != g_hero.items[0].item_id)) {
            noop_callback_q(0, 0);
        }
        active_decode_buffer = menu_system.resource_table_toggle == 0;
        select_world_object_resource_tables(hand_class, -1);
        menu_system.hand_class = hand_class;
        menu_system.resource_table_toggle = active_decode_buffer;
        menu_system.loaded_class = hand_class;
        menu_system.last_resource_table_toggle = active_decode_buffer;
        moby_class_resources[resident_class_slot_by_id[hand_class]]->sound_count = 0;
        moby = create_menu_preview_moby(hand_class);
        if (moby != 0) {
            new_item = hand_item;
            if (gold_weapon_purchased[new_item]) {
                noop_callback_r(moby, (s32)screen->data.scene.ratchet);
            }
            *(void **)moby->pvars = screen;
            *(void **)&moby->update = update_menu_hand_item;
            moby->flags = MOBY_NO_BOUNDS;
            if (new_item == ITEM_WALLOPER) {
                AttachManipulator((s32)screen->data.scene.ratchet, 0, &class_pose_manipulator);
                class_pose_manipulator.scale.f[0] = 0;
                class_pose_manipulator.scale.f[1] = 0;
                class_pose_manipulator.scale.f[2] = 0;
            }
        }
        screen->data.scene.hand_item = moby;
    }
    moby = screen->data.scene.helmet;
    old_helmet = moby != 0 ? moby->oclass : -1;
    new_class = item_info_table[menu_system.equipped[ITEM_ON_HEAD]].oclass;
    if (old_helmet != new_class) {
        moby = delete_moby(moby);
        if (new_class != -1) {
            moby = create_menu_preview_moby(new_class);
            if (moby != 0) {
                new_item = menu_system.equipped[ITEM_ON_HEAD];
                *(void **)moby->pvars = screen;
                *(void **)&moby->update = update_menu_helmet;
                moby->flags = MOBY_NO_BOUNDS;
            }
        }
        screen->data.scene.helmet = moby;
    }
    moby = screen->data.scene.left_boot;
    old_boots = moby != 0 ? moby->oclass : -1;
    new_class = item_info_table[menu_system.equipped[ITEM_ON_FEET]].oclass;
    if (old_boots != new_class) {
        moby = delete_moby(moby);
        if (first_attachment_manipulator.attached) {
            DetachManipulator((s32)screen->data.scene.ratchet, &first_attachment_manipulator);
        }
        if (second_attachment_manipulator.attached) {
            DetachManipulator((s32)screen->data.scene.ratchet, &second_attachment_manipulator);
        }
        if (new_class != -1) {
            moby = create_menu_preview_moby(new_class);
            if (moby != 0) {
                new_item = menu_system.equipped[ITEM_ON_FEET];
                *(void **)moby->pvars = screen;
                *(void **)&moby->update = update_menu_boot;
                moby->flags = MOBY_NO_BOUNDS;
                AttachManipulator((s32)screen->data.scene.ratchet, RATCHET_LEFT_FOOT, &first_attachment_manipulator);
                AttachManipulator((s32)screen->data.scene.ratchet, RATCHET_RIGHT_FOOT, &second_attachment_manipulator);
                /* KEPT: in one line; apart the values are stored in another order. */
                second_attachment_manipulator.scale.f[2] = first_attachment_manipulator.scale.f[2] =
                    second_attachment_manipulator.scale.f[1] = second_attachment_manipulator.scale.f[0] =
                        first_attachment_manipulator.scale.f[1] = first_attachment_manipulator.scale.f[0] = 0.01f;
            }
        }
        screen->data.scene.left_boot = moby;
        moby = delete_moby(screen->data.scene.right_boot);
        if (new_class != -1) {
            moby = create_menu_preview_moby(new_class);
            if (moby != 0) {
                *(void **)moby->pvars = screen;
                *(void **)&moby->update = update_menu_boot;
                moby->flags = MOBY_NO_BOUNDS;
            }
        }
        screen->data.scene.right_boot = moby;
    }
    moby = screen->data.scene.pack;
    old_pack = moby != 0 ? moby->oclass : -1;
    new_class = item_info_table[menu_system.equipped[ITEM_ON_BACK]].oclass;
    if (old_pack != new_class) {
        moby = delete_moby(moby);
        if (new_class != -1) {
            moby = create_menu_preview_moby(new_class);
            if (moby != 0) {
                *(void **)moby->pvars = screen;
                *(void **)&moby->update = update_menu_pack;
                moby->flags = MOBY_NO_BOUNDS;
                if (moby->oclass == MOBY_CLASS_HELIPACK) {
                    if (moby->next_seq != HELIPACK_BLADES) {
                        MobyBlendAnimation(moby, HELIPACK_BLADES, 0, 10);
                    }
                    moby->state = HELIPACK_TURNS;
                }
            }
        }
        screen->data.scene.pack = moby;
    }
    moby = screen->data.scene.persuader;
    old_persuader = moby != 0 ? moby->oclass : -1;
    new_class = item_available[ITEM_PERSUADER] ? MOBY_CLASS_PERSUADER : -1;
    if (old_persuader != new_class) {
        moby = delete_moby(moby);
        if (new_class != -1) {
            moby = create_menu_preview_moby(new_class);
            if (moby != 0) {
                *(void **)moby->pvars = screen;
                *(void **)&moby->update = update_menu_body_item;
                moby->flags = MOBY_NO_BOUNDS;
            }
        }
        screen->data.scene.persuader = moby;
    }
    moby = screen->data.scene.map_o_matic;
    old_map_o_matic = moby != 0 ? moby->oclass : -1;
    new_class = item_available[ITEM_MAP_O_MATIC] ? MOBY_CLASS_MAP_O_MATIC : -1;
    if (old_map_o_matic != new_class) {
        moby = delete_moby(moby);
        if (new_class != -1) {
            moby = create_menu_preview_moby(new_class);
            if (moby != 0) {
                *(void **)moby->pvars = screen;
                *(void **)&moby->update = update_menu_body_item;
                moby->flags = MOBY_NO_BOUNDS;
            }
        }
        screen->data.scene.map_o_matic = moby;
    }
    moby = screen->data.scene.bolt_grabber;
    old_other = moby != 0 ? moby->oclass : -1;
    new_class = item_available[ITEM_BOLT_GRABBER] ? MOBY_CLASS_ARMOR_MAGNETIZER : -1;
    if (old_other != new_class) {
        moby = delete_moby(moby);
        if (new_class != -1) {
            moby = create_menu_preview_moby(new_class);
            if (moby != 0) {
                *(void **)moby->pvars = screen;
                *(void **)&moby->update = update_menu_body_item;
                moby->flags = MOBY_NO_BOUNDS;
            }
        }
        screen->data.scene.bolt_grabber = moby;
    }
    /* The drones that fly round him. One that was not out yet in the game starts higher, and all come down
       to the same height (update_menu_drone). */
    i = 0;
    height = drone_start_heights;
    drone = screen->data.scene.drones;
    do {
        moby = *drone;
        old_other = moby != 0 ? moby->oclass : -1;
        new_class = i < g_hero.drones_ready ? MOBY_CLASS_DRONE : -1;
        if (old_other != new_class) {
            moby = delete_moby(moby);
            if (new_class != -1) {
                moby = create_menu_preview_moby(new_class);
                offset = i * 4;
                *height = i < g_hero.drone_count ? 0.0f : DRONE_START_HEIGHT;
                *(f32 *)((u8 *)drone_height_velocities + offset) = 0; /* KEPT: [i]; by its index the sum comes later. */
                if (moby != 0) {
                    *(void **)moby->pvars = screen;
                    *(void **)&moby->update = update_menu_drone;
                    moby->flags = MOBY_NO_BOUNDS;
                    moby->command = i;
                }
            }
            *drone = moby;
        }
        i++;
        drone++;
        height++;
    } while (i < PREVIEW_DRONES);
    if (new_item != menu_system.current_gadget && new_item > 0 && new_item < ITEM_DEVASTATOR_36) {
        menu_system.current_gadget = new_item;
        clear_preview_animation_queue();
        queue_preview_animation(
            gadget_animations[new_item].primary_animation + (s32)menu_system.streamed_animation_base, 0,
            gadget_animations[new_item].delay_loops, new_item, gadget_animations[new_item].item_animation,
            gadget_animations[new_item].attachment0_class, gadget_animations[new_item].attachment0_animation,
            gadget_animations[new_item].attachment1_class, gadget_animations[new_item].attachment1_animation,
            gadget_animations[new_item].attachment2_class, gadget_animations[new_item].attachment2_animation,
            gadget_animations[new_item].resource_first, gadget_animations[new_item].resource_count);
        if (gadget_animations[new_item].delay_loops != 0) {
            queue_preview_animation(gadget_animations[new_item].secondary_animation +
                                        (s32)menu_system.streamed_animation_base,
                                    2, 0, new_item, 1, -1, 0, -1, 0, -1, 0, 0, 0);
        }
    }
    for (i = 0; i < MENU_PREVIEW_MOBYS; i++) {
        if (screen->data.scene.hidden_frames[i] != 0) {
            screen->data.scene.hidden_frames[i]--;
        }
    }

    update_preview_animation_and_attachments(screen->data.scene.ratchet, screen->data.scene.hand_item,
                                             screen->data.scene.helmet, &screen->data.scene.attachments[0],
                                             &screen->data.scene.attachments[1], &screen->data.scene.attachments[2]);
    return 0;
}

/* The update of Ratchet: nothing. */
void gadget_moby_update_noop(void) {
}

/* The update of the mobys that belong to an animation: nothing. */
void attachment_update_callback(void) {
}

/* KEPT: more names for item_info_table. The three updates below need the address once for each argument. */
/* The three updates set the frame data of their moby to item_info_table, which holds no animation. noop_callback_s
   does nothing in this build; it may once have written a pose to a buffer whose size is now 0, so that its address is
   that of the table behind it (assumed). */
extern char item_info_table_a[] __asm__("D_001864D0");
extern char item_info_table_b[] __asm__("D_001864D0");

/* The moby of Ratchet that a moby of his gear belongs to. */
#define PREVIEW_RATCHET(moby) ((int)(*(MenuScreen **)(moby)->pvars)->data.scene.ratchet)

/* The update of the item in his hand: it stays at his hand, or where the item hangs. */
void update_menu_hand_item(Moby *moby) {
    float matrix[16];
    int ratchet = PREVIEW_RATCHET(moby);
    int i;
    int still;
    int was_attached;
    Manip *arm;

    if ((moby->anim_flags & MOBY_ANIM_LOOPED) && moby->next_seq != 1) {
        MobyBlendAnimation(moby, 1, 0, 0);
    }
    for (i = 0; i <= ITEM_DEVASTATOR_36; i++) {
        if (item_info_table[i].oclass == moby->oclass) {
            break;
        }
    }
    get_moby_joint_matrix_in_level(ratchet, item_info_table[i].joint, matrix);
    qcopy(&moby->pos, &matrix[12]);
    refresh_moby_spatial_bounds(moby);
    still = item_info_table[i].hands == 0;
    copy_matrix3x4(&moby->rot_row0, matrix);
    if (!still) {
        normalize_vector_triplet(&moby->rot_row0);
    }
    refresh_moby_spatial_bounds_from_basis(moby);
    was_attached = 0;
    arm = &class_pose_manipulator;
    if (arm->attached != 0) {
        was_attached = 1;
        DetachManipulator(ratchet, arm);
    }
    if (still) {
        noop_callback_s(item_info_table_a, item_info_table_b, moby->pclass, 0, ratchet);
        moby->cur_frame_data = item_info_table_b;
        moby->anim_time = 0;
        moby->next_frame_data = item_info_table_b;
        moby->anim_speed = 0;
        *(int *)&moby->frame = 0;
    }
    if (was_attached) {
        AttachManipulator(ratchet, 0, arm);
        arm->scale.f[0] = 0;
        arm->scale.f[1] = 0;
        arm->scale.f[2] = 0;
    }
}

/* The update of the helmet: it stays on his head. */
void update_menu_helmet(Moby *moby) {
    float matrix[16];
    int ratchet = PREVIEW_RATCHET(moby);

    advance_moby_animation(moby);
    refresh_moby_spatial_bounds(moby);
    get_moby_joint_matrix_in_level(ratchet, RATCHET_HEAD, matrix);
    qcopy(&moby->pos, &matrix[12]);
    copy_matrix3x4(&moby->rot_row0, matrix);
    normalize_vector_triplet(&moby->rot_row0);
    refresh_moby_spatial_bounds_from_basis(moby);
    if (moby->oclass == MOBY_CLASS_SONIC_SUMMONER) {
        noop_callback_s(item_info_table_a, item_info_table, moby->pclass, 6, ratchet);
    } else {
        noop_callback_s(item_info_table_a, item_info_table, moby->pclass, 0, ratchet);
    }
    *(int *)&moby->frame = 0;
    moby->cur_frame_data = item_info_table;
    moby->anim_time = 0;
    moby->next_frame_data = item_info_table;
}

/* The update of a boot: it stays on his foot, and his own foot gets the scale 0, so it cannot be seen.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/fun_00224e18.c, update_menu_preview_pose_and_attachments. */
void update_menu_boot(Moby *moby) {
    MenuScreen **vars = (MenuScreen **)moby->pvars;
    f32 matrix[16];
    s32 ratchet = (s32)(*vars)->data.scene.ratchet;
    s32 is_right;
    s32 right_was_attached;
    s32 left_was_attached;

    advance_moby_animation(moby);
    refresh_moby_spatial_bounds(moby);
    is_right = moby == (*vars)->data.scene.right_boot;
    get_moby_joint_matrix_in_level(ratchet, is_right ? RATCHET_RIGHT_LEG : RATCHET_LEFT_LEG, matrix);
    qcopy(&moby->pos, &matrix[12]);
    copy_matrix3x4(&moby->rot_row0, matrix);
    normalize_vector_triplet(&moby->rot_row0);
    refresh_moby_spatial_bounds_from_basis(moby);
    right_was_attached = 0;
    left_was_attached = 0;
    if (second_attachment_manipulator.attached != 0) {
        right_was_attached = 1;
        DetachManipulator(ratchet, &second_attachment_manipulator);
    }
    if (first_attachment_manipulator.attached != 0) {
        left_was_attached = 1;
        DetachManipulator(ratchet, &first_attachment_manipulator);
    }
    if (!is_right) {
        noop_callback_s(item_info_table_a, item_info_table, moby->pclass, 0, ratchet);
        moby->cur_frame_data = item_info_table;
        moby->next_frame_data = item_info_table;
    } else {
        noop_callback_s(item_info_table, item_info_table_a, moby->pclass, 0, ratchet);
        moby->cur_frame_data = item_info_table_a;
        moby->next_frame_data = item_info_table_a;
    }
    if (right_was_attached) {
        AttachManipulator(ratchet, RATCHET_RIGHT_FOOT, &second_attachment_manipulator);
        second_attachment_manipulator.scale.f[0] = 0;
        second_attachment_manipulator.scale.f[1] = 0;
        second_attachment_manipulator.scale.f[2] = 0;
    }
    if (left_was_attached) {
        AttachManipulator(ratchet, RATCHET_LEFT_FOOT, &first_attachment_manipulator);
        first_attachment_manipulator.scale.f[0] = 0;
        first_attachment_manipulator.scale.f[1] = 0;
        first_attachment_manipulator.scale.f[2] = 0;
    }
    moby->anim_time = 0;
    *(int *)&moby->frame = 0;
}

/* The update of a pack: it stays on his back. A new Heli-Pack first turns its blades eight times;
   Moby.state counts them down. */
void update_menu_pack(Moby *moby) {
    float matrix[16];
    int ratchet = PREVIEW_RATCHET(moby);

    if (moby->anim_flags & MOBY_ANIM_LOOPED) {
        if (moby->oclass == MOBY_CLASS_HELIPACK) {
            if (moby->seq == HELIPACK_BLADES) {
                if (--moby->state == 0) {
                    if (moby->next_seq != 1) {
                        MobyBlendAnimation(moby, 1, 0, 10);
                    }
                } else if (moby->next_seq != HELIPACK_BLADES) {
                    MobyBlendAnimation(moby, HELIPACK_BLADES, 0, 0);
                }
            } else if (moby->next_seq != 1) {
                MobyBlendAnimation(moby, 1, 0, 0);
            }
        } else if (moby->next_seq != 1) {
            MobyBlendAnimation(moby, 1, 0, 0);
        }
    }
    get_moby_joint_matrix_in_level(ratchet, RATCHET_BACK, matrix);
    qcopy(&moby->pos, &matrix[12]);
    copy_matrix3x4(&moby->rot_row0, matrix);
    normalize_vector_triplet(&moby->rot_row0);
    refresh_moby_spatial_bounds_from_basis(moby);
}

/* The update of the Persuader, the Map-O-Matic and the Bolt Grabber: they stay on his body. */
void update_menu_body_item(Moby *moby) {
    float matrix[16];
    int ratchet = PREVIEW_RATCHET(moby);

    advance_moby_animation(moby);
    refresh_moby_spatial_bounds(moby);
    get_moby_joint_matrix_in_level(ratchet, moby->oclass == MOBY_CLASS_PERSUADER ? RATCHET_PERSUADER : RATCHET_BELT,
                                   matrix);
    qcopy(&moby->pos, &matrix[12]);
    copy_matrix3x4(&moby->rot_row0, matrix);
    normalize_vector_triplet(&moby->rot_row0);
    refresh_moby_spatial_bounds_from_basis(moby);
}

extern f32 g_frame_time MACRO_ADDR;
extern f32 g_frame_time_sq SDATA(g_frame_time_sq);
/* The update of a drone: it flies round Ratchet, up and down. The drones share the circle in six parts.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/ui/menus/item_preview/update_ammo_preview_transform.c, update_ammo_preview_transform. */
void update_menu_drone(Moby *moby) {
    f32 offset[4];
    f32 rotation_basis[12];
    f32 angles[4];
    Moby *ratchet;
    Vec4f *basis;
    s32 phase_index;
    f32 phase;
    f32 orbit_angle;
    f32 phase_angle;
    f32 bob_angle;
    f32 double_phase;
    f32 zero;

    ratchet = (*(MenuScreen **)moby->pvars)->data.scene.ratchet;
    advance_moby_animation(moby);
    refresh_moby_spatial_bounds(moby);
    qcopy(&moby->pos, &ratchet->pos);
    basis = &moby->rot_row0;
    copy_matrix3x4(basis, &ratchet->rot_row0);
    normalize_vector_triplet(basis);
    moby->scale = moby->pclass->scale;
    if (moby->command < 3) {
        phase_index = (moby->command * 2) % 6;
    } else {
        phase_index = (moby->command * 2 + 1) % 6;
    }
    /* KEPT: not DEG(360) and DEG(180); these have fewer digits. */
    orbit_angle = (((f32)(game_frame_counter % 200) / IntToFloat(200)) * 6.28318f) - 3.14159f;
    phase = (f32)phase_index;
    phase_angle = ((phase * 6.28318f) / IntToFloat(6)) - 3.14159f;
    bob_angle = (((f32)(game_frame_counter % 170) / IntToFloat(170)) * 6.28318f) - 3.14159f;
    double_phase = (phase * 12.56636f) / IntToFloat(6);
    FastNormalizeAngle(double_phase);
    zero = 0.0f;
    orbit_angle = FastAddRots(orbit_angle, phase_angle);
    bob_angle = FastAddRots(bob_angle, double_phase);
    if (drone_start_heights[moby->command] != zero) {
        ApproachWithVelocity(&drone_start_heights[moby->command], zero, &drone_height_velocities[moby->command], 1.0f,
                             (g_frame_time_sq) * 6.0f, g_frame_time * 6.0f);
    }
    offset[0] = FastCos(orbit_angle);
    offset[1] = FastSin(orbit_angle);
    offset[2] = zero;
    offset[2] = FastSin(bob_angle) * 0.25f + 0.5f + drone_start_heights[moby->command];
    transform_vector_by_basis(offset, offset, &ratchet->rot_row0);
    FastVecAdd(&moby->pos, &moby->pos, offset);
    clear_vector(angles);
    angles[2] = FastAddRots(orbit_angle, DEG(90));
    euler_rotation_basis(rotation_basis, angles);
    multiply_matrix3x3(&moby->rot_row0, rotation_basis, &moby->rot_row0);
    refresh_moby_spatial_bounds_from_basis(moby);
}

extern unsigned char resident_class_slot_by_id[] NOT_SDA;

/* Makes a moby for the menu, with the light of the menu. 0 when its class is not loaded. */
void *create_menu_preview_moby(int oclass) {
    Moby *moby;

    if (resident_class_slot_by_id[oclass] == CLASS_NOT_LOADED) {
        return 0;
    }
    moby = (Moby *)CreateMoby(oclass);
    if (moby != 0) {
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->state = 0;
        moby->visible = 1;
        refresh_moby_spatial_bounds(moby);
        set_moby_light(moby, 0x202020, 14, 14, 0);
        if (*((u8 *)moby->pclass + 6) != 0) {
            moby->metal_dist = 24;
        }
    }
    return moby;
}

extern int world_update_time MACRO_ADDR;

/* Removes a moby, if there is one. Gives 0, for the pointer to it. */
int delete_moby(int handle) {
    Moby *moby = (Moby *)handle;

    if (moby == 0) {
        return 0;
    }
    DeleteMoby(moby);
    *(long *)&moby->free_until = world_update_time;
    return 0;
}

LINKER_REMNANT("asm/remnants/text", func_00226808);

/* ---- The one who talks to the player ---- */

void helper_moby_update_noop(void);

/* The screen with the one who talks to the player opens: makes him in front of the camera, and takes a buffer for his
   animations. */
int HelperMobyMenu_Init(MenuScreen *screen) {
    Moby *helper;
    int *vars;
    int buffer;

    helper = (Moby *)create_menu_preview_moby(MOBY_CLASS_MENU_PREVIEW);
    screen->data.scene.step = HELPER_START;
    if (helper != 0) {
        screen->data.scene.ratchet = helper;
        helper->flags = 0;
        vars = (int *)helper->pvars;
        helper->pos.x = gCamera.pos.f[0] + 2.2f;
        helper->pos.y = gCamera.pos.f[1] + 0.0f;
        helper->pos.z = gCamera.pos.f[2] + -1.6f;
        helper->update = (void (*)(Moby *))helper_moby_update_noop;
        helper->rot.z = DEG(180);
        vars[0] = (int)screen;
        vars[1] = 0;
        vars[2] = 0;
    } else {
        screen->data.scene.step = HELPER_FAILED;
    }
    buffer = acquire_menu_stream_buffer(MENU_BUFFER_BIG);
    screen->data.scene.buffer = buffer;
    if (buffer == 0) {
        screen->data.scene.step = HELPER_FAILED;
    }
    return 0;
}

/* The same screen closes: removes the mobys, gives the buffer back and stops the speech. */
int leave_streamed_moby_screen(MenuScreen *screen) {
    s32 *moby = (s32 *)&screen->data.scene.ratchet;
    struct MusicStreamState *music;
    s32 i;

    for (i = MENU_PREVIEW_MOBYS - 1; i >= 0; i--) {
        *moby = delete_moby(*moby);
        moby++;
    }
    screen->data.scene.buffer = release_menu_stream_buffer(screen->data.scene.buffer);
    music = &cd_read_state;
    if ((u32)((u16)music->secondary.state - STREAM_STOPPING) >= 2) {
        music->secondary.state = STREAM_STOP;
    }
    return 0;
}

/* The packed file with the animations of the helper starts with where each of them is. */
typedef struct {
    s32 offset;
    s32 reserved4;
} AnimationTableHeader;
extern s32 queued_dialogue_id[];
extern s16 dialogue_playback_phase[];

#define HELPER_SPEECH 60000 /* the first of his speeches: three, each in six languages */
#define HELPER_ANIMATIONS 3

/* Moby.state of the helper while he talks (HELPER_TALKS): waits until a speech is loaded, then plays it with its
   animation. After the first speech comes the second, then he waits and starts again. In challenge mode he only says
   the third. Moby.command counts the frames. */
enum HelperState {
    HELPER_LOADS_1 = 0,
    HELPER_SAYS_1 = 1,
    HELPER_LOADS_2 = 2,
    HELPER_SAYS_2 = 3,
    HELPER_LOADS_3 = 4,
    HELPER_SAYS_3 = 5,
    HELPER_WAITS = 6
};

/* The one who talks to the player: reads his animations, then he speaks and moves at the same time.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/assembly/textbin/fun_002256e8.c, update_streamed_moby_animation. */
s32 update_streamed_moby_animation(MenuScreen *screen) {
    Moby *moby;
    AnimationTableHeader *header;
    MobyClass **moby_class;
    MobyClass **classes;
    s32 table_index;
    s32 k;
    s32 dialogue_column;
    u8 *animation_table;
    s32 animation_index;
    u16 class_slot;

    switch (screen->data.scene.step) {
        case HELPER_START:
            if (cd_read_active[0] != 0) {
                break;
            }
            table_index = STREAMED_ANIMATION_SIZE - (disc_table.animation_table.size << SECTOR_LOG2);
            if (start_audio_stream_read((int)((u8 *)screen->data.scene.buffer + table_index),
                                        disc_table.animation_table.sector, disc_table.animation_table.size) != 0) {
                screen->data.scene.read_offset = table_index;
                screen->data.scene.step = HELPER_READS;
                animation_asset_read_active[0] = 1;
                mark_menu_stream_buffer_read_active((s32)(u8 *)screen->data.scene.buffer);
                return 0;
            }
            screen->data.scene.step = HELPER_FAILED;
            break;
        case HELPER_READS:
            /* Unpacks the file, and puts its three animations into the class. */
            if (cd_read_active[0] != 0) {
                break;
            }
            animation_asset_read_active[0] = 0;
            fast_decompress((int)((u8 *)screen->data.scene.buffer + screen->data.scene.read_offset),
                            (int)(u8 *)screen->data.scene.buffer);
            class_slot = resident_class_slot_by_id[MOBY_CLASS_MENU_PREVIEW];
            classes = moby_class_resources;
            header = (AnimationTableHeader *)(u8 *)screen->data.scene.buffer;
            moby_class = &classes[class_slot];
            for (k = 0; k < HELPER_ANIMATIONS; k++) {
                animation_table =
                    (u8 *)screen->data.scene.buffer + ((AnimationTableHeader *)((u8 *)header + (k << 3)))->offset;
                (*moby_class)->seqs[k + 1] = (struct AnimSeq *)animation_table;
                relocate_moby_sequence((char *)*moby_class, k + 1);
            }
            screen->data.scene.step = HELPER_TALKS;
            if (challenge_mode_count == 0) {
                screen->data.scene.ratchet->state = HELPER_LOADS_1;
            } else {
                screen->data.scene.ratchet->state = HELPER_LOADS_3;
            }
            screen->data.scene.ratchet->command = 0;
            break;
        case HELPER_TALKS:
            moby = screen->data.scene.ratchet;
            switch (moby->state) {
                case HELPER_LOADS_1:
                case HELPER_LOADS_2:
                case HELPER_LOADS_3:
                    dialogue_column = g_game_language - 1;
                    if (dialogue_column < 0) {
                        dialogue_column = 0;
                    }
                    animation_index = moby->state >> 1;
                    if (moby->command == 0) {
                        queued_dialogue_id[0] = animation_index * 6 + dialogue_column + HELPER_SPEECH;
                    }
                    moby->command++;
                    if (moby->command > scale_game_frame_count(120)) {
                        moby->command = scale_game_frame_count(120);
                    }
                    if (moby->command < scale_game_frame_count(120)) {
                        return 0;
                    }
                    if (dialogue_playback_phase[0] != STREAM_READY) {
                        return 0;
                    }
                    moby->command = 0;
                    moby->state++;
                    MobyBlendAnimation(moby, animation_index + 1, 0, scale_game_frame_count(24));
                    break;
                case HELPER_SAYS_1:
                case HELPER_SAYS_2:
                case HELPER_SAYS_3:
                    if (moby->command == 0 && moby->seq == moby->next_seq) {
                        continue_audio_stream_if_ready();
                        moby->command = 1;
                    }
                    if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                        if (moby->state == HELPER_SAYS_1) {
                            moby->state = moby->state + 1;
                        } else {
                            moby->state = HELPER_WAITS;
                        }
                        moby->command = 0;
                        MobyBlendAnimation(moby, 0, 0, scale_game_frame_count(24));
                        break;
                    }
                    break;
                case HELPER_WAITS:
                    moby->command++;
                    if (moby->command > scale_game_frame_count(240)) {
                        moby->command = scale_game_frame_count(240);
                    }
                    if (moby->command < scale_game_frame_count(240)) {
                        return 0;
                    }
                    if (challenge_mode_count == 0) {
                        moby->state = HELPER_LOADS_1;
                    } else {
                        moby->state = HELPER_LOADS_3;
                    }
                    moby->command = 0;
                    break;
            }
            break;
    }
    return 0;
}

/* Draws the mobys of the same screen. */
int draw_moby_entries_from_object(MenuScreen *screen) {
    int *moby = (int *)&screen->data.scene.ratchet;
    int i = MENU_PREVIEW_MOBYS - 1;

    do {
        if (*moby != 0) {
            DrawMobyList(*moby, 1);
        }
        i--;
        moby++;
    } while (i >= 0);
    return MENU_DRAW_KEEP_SHAPE;
}

/* Their update: nothing. */
void helper_moby_update_noop(void) {
}

/* ---- Buffers for data from the disc ---- */

/* Cuts the memory of the menu into buffers: one small one, or three small and two big ones. */
void initialize_menu_stream_buffers(int with_big) {
    MenuSystem *menu = &menu_system;
    int address = menu->help_text_buffer;
    int second_address = menu->picture_buffer;
    int second, big;
    int i, end;

    if (with_big == 0) {
        with_big = 1;
        second = 0;
        big = 0;
    } else {
        with_big = 2;
        second = 1;
        big = 2;
    }
    end = with_big;
    for (i = 0; i < end; i++) {
        menu_stream_buffers[i].address = address;
        menu_stream_buffers[i].flags = 0;
        address += STREAMED_PICTURE_SIZE;
    }
    end += second;
    for (; i < end; i++) {
        menu_stream_buffers[i].address = second_address;
        menu_stream_buffers[i].flags = 0;
        second_address += STREAMED_PICTURE_SIZE;
    }
    end += big;
    for (; i < end; i++) {
        menu_stream_buffers[i].address = address;
        menu_stream_buffers[i].flags = MENU_BUFFER_BIG;
        address += STREAMED_ANIMATION_SIZE;
    }
    for (; i < end; i++) {
        menu_stream_buffers[i].address = 0;
        menu_stream_buffers[i].flags = 0;
    }
    for (; i < MENU_BUFFERS; i++) {
        menu_stream_buffers[i].flags = 0;
        menu_stream_buffers[i].address = 0;
    }
}

/* Takes a free buffer of the menu, a small or a big one, and fills it with 0xDEADBEEF. 0 when there is none. */
int acquire_menu_stream_buffer(int big) {
    int i;
    int flags;
    int size;

    for (i = 0; i < MENU_BUFFERS; i++) {
        if (big != 0) {
            flags = menu_stream_buffers[i].flags ^ MENU_BUFFER_BIG;
        } else {
            flags = menu_stream_buffers[i].flags;
        }
        if ((flags & MENU_BUFFER_BIG) == 0 && menu_stream_buffers[i].address != 0 &&
            (menu_stream_buffers[i].flags & MENU_BUFFER_TAKEN) == 0) {
            menu_stream_buffers[i].flags |= MENU_BUFFER_TAKEN;
            size = get_menu_stream_buffer_size(menu_stream_buffers[i].address);
            FastMemSet(menu_stream_buffers[i].address, 0xDEADBEEF, size);
            return menu_stream_buffers[i].address;
        }
    }
    return 0;
}

/* Gives a buffer back. When the disc reads into it, and MenuSystem.pending_buffer says that this read is still on, the
   read is stopped. Gives 0, for the variable that held it. */
int release_menu_stream_buffer(int address) {
    int i;
    MenuSystem *menu;

    for (i = 0; i < MENU_BUFFERS; i++) {
        if (menu_stream_buffers[i].address == address) {
            if ((menu_stream_buffers[i].flags & MENU_BUFFER_TAKEN) != 0) {
                if ((menu_stream_buffers[i].flags & MENU_BUFFER_READING) != 0) {
                    menu = &menu_system;
                    menu_stream_buffers[i].flags ^= MENU_BUFFER_READING;
                    if (menu->pending_buffer != 0) {
                        request_audio_stream_break();
                        menu->pending_buffer = 0;
                    }
                }
                menu_stream_buffers[i].flags &= ~MENU_BUFFER_TAKEN;
                return 0;
            }
        }
    }
    return 0;
}

/* The size of a buffer, -1 when it is none of these. */
int get_menu_stream_buffer_size(int address) {
    MenuStreamBuffer *buffer = menu_stream_buffers;
    int i = 0;

    do {
        if (buffer->address == address) {
            return (buffer->flags & MENU_BUFFER_BIG) ? STREAMED_ANIMATION_SIZE : STREAMED_PICTURE_SIZE;
        }
        i++;
        buffer++;
    } while (i < MENU_BUFFERS);
    return -1;
}

/* Notes that the disc reads into this buffer. */
int mark_menu_stream_buffer_read_active(int address) {
    int i = 0;
    /* KEPT: two pointers to the flags; with the struct the address is made in one step. */
    int *buffers = (int *)menu_stream_buffers;
    int *flags = buffers + 1;

    do {
        i++;
        if (flags[-1] != address) {
            flags += 2;
            continue;
        }
        flags[0] |= MENU_BUFFER_READING;
        return 0;
    } while (i < MENU_BUFFERS);
    return 1;
}

/* Notes that the read into this buffer is done. */
int clear_menu_stream_buffer_read_active(int address) {
    int i = 0;
    /* KEPT: two pointers to the flags; with the struct the address is made in one step. */
    int *buffers = (int *)menu_stream_buffers;
    int *flags = buffers + 1;

    do {
        i++;
        if (flags[-1] != address) {
            flags += 2;
            continue;
        }
        flags[0] &= ~MENU_BUFFER_READING;
        return 0;
    } while (i < MENU_BUFFERS);
    return 1;
}

/* ---- Animations of Ratchet ---- */

extern PreviewAnimationRequest preview_animation_requests[];
extern PreviewAnimationRequest current_preview_animation_request[];
extern int preview_animation_request_count MACRO_ADDR;

extern int advance_preview_animation_queue(void);
extern void load_preview_resource_bindings(s32, s32);

extern void attachment_update_callback(void);

/* PreviewAnimationRequest.start */
enum PreviewRequestStart {
    START_NOW = 0,
    START_AFTER_LAST = 1, /* when the one before has ended */
    START_AFTER_DELAY = 2, /* when that one has played PreviewAnimationRequest.delay times */
    START_NEVER = 3
};

/* PreviewAnimationRequest.state */
enum PreviewRequestState {
    REQUEST_WAITS = 0,
    REQUEST_READS = 1,
    REQUEST_LOADED = 2,
    REQUEST_ALWAYS_THERE = 3 /* not read from the disc */
};

/* The animations of Ratchet in the menu. Their data is read from the disc into one of two buffers, while the
   animation in the other one may still be on. When the first of the queue is there it starts, with the animation of
   the item and the mobys that belong to it. */
int update_preview_animation_and_attachments(Moby *ratchet, Moby *hand_item, Moby *helmet, Moby **attachment0,
                                             Moby **attachment1, Moby **attachment2) {
    int ended = 0;
    int next_may_start = 0;
    int result = 0;
    Moby *moby;

    if (preview_animation_request_count == 0) {
        return 0;
    }
    {
        if (ratchet->anim_flags & MOBY_ANIM_LOOPED) {
            ended = 1;
            if (current_preview_animation_request[0].delay == 0 || --current_preview_animation_request[0].delay == 0) {
                next_may_start = 1;
            }
        }
        {
            /* The read has ended. */
            if (menu_system.pending_buffer != 0) {
                if (cd_read_state.read_state == 0) {
                    int index = menu_system.pending_buffer - 1;
                    int *slot = menu_system.stream_buffer + index;
                    int buffer = *slot;
                    fast_decompress(buffer + menu_system.read_offset, buffer);
                    menu_system.read_offset = 0;
                    clear_menu_stream_buffer_read_active(buffer);
                    menu_system.loaded_animation[index] = menu_system.loading_animation;
                    if (preview_animation_requests[0].animation == menu_system.loading_animation) {
                        preview_animation_requests[0].state = REQUEST_LOADED;
                    }
                    moby_class_resources[0]->seqs[menu_system.loading_animation] = (struct AnimSeq *)*slot;
                    relocate_moby_sequence(moby_class_resources[0], menu_system.loading_animation);
                    menu_system.pending_buffer = 0;
                }
            }
        }
        /* Starts the read of the first of the queue, if it is not there yet. */
        if (menu_system.pending_buffer == 0 && cd_read_state.read_state == 0 && preview_animation_request_count > 0 &&
            preview_animation_requests[0].state == REQUEST_WAITS) {
            int index = menu_system.read_buffer_index;
            u8 *loaded = menu_system.loaded_animation;
            u32 animation = preview_animation_requests[0].animation;
            if (loaded[index] == animation || loaded[index == 0] == animation) {
                preview_animation_requests[0].state = REQUEST_LOADED;
            } else if (animation < menu_system.streamed_animation_base) {
                preview_animation_requests[0].state = REQUEST_ALWAYS_THERE;
            } else {
                int stream = animation - menu_system.streamed_animation_base;
                int buffer = menu_system.stream_buffer[index];
                int size = disc_table.animation_streams[stream].size << SECTOR_LOG2;
                int address = buffer + get_menu_stream_buffer_size(buffer) - size;
                menu_system.read_offset = address - buffer;
                if (start_audio_stream_read(address, disc_table.animation_streams[stream].sector,
                                            disc_table.animation_streams[stream].size) == 0) {
                    raise_kernel_trap();
                }
                mark_menu_stream_buffer_read_active(buffer);
                menu_system.pending_buffer = menu_system.read_buffer_index + 1;
                loaded[menu_system.read_buffer_index] = NO_ANIMATION;
                preview_animation_requests[0].state = REQUEST_READS;
                menu_system.loading_animation = preview_animation_requests[0].animation;
            }
        }
        if (preview_animation_request_count > 0 && (u32)(preview_animation_requests[0].state - REQUEST_LOADED) < 2) {
            /* Drops the animation of an item that is not in use any more. */
            int item = preview_animation_requests[0].item;
            if (item != 0 && menu_system.equipped[ITEM_IN_HAND] != item && menu_system.equipped[ITEM_ON_HEAD] != item &&
                menu_system.equipped[ITEM_ON_FEET] != item) {
                result = 0;
                advance_preview_animation_queue();
            } else if (preview_animation_requests[0].start == START_NOW) {
                result = 1;
            } else if (preview_animation_requests[0].start == START_AFTER_LAST && ended != 0) {
                result = 1;
            } else if (preview_animation_requests[0].start == START_AFTER_DELAY && next_may_start != 0) {
                result = 1;
            } else if (preview_animation_requests[0].start == START_NEVER) {
                result = 0;
                advance_preview_animation_queue();
            }
        }
        if (result != 0) {
            current_preview_animation_request[0] = preview_animation_requests[0];
            advance_preview_animation_queue();
            clear_preview_resource_bindings();
            load_preview_resource_bindings(current_preview_animation_request[0].first_binding,
                                           current_preview_animation_request[0].binding_count);
            blend_moby_animation_ex(ratchet, current_preview_animation_request[0].animation, 0, 10, 5);
            if (current_preview_animation_request[0].animation == menu_system.loaded_animation[0]) {
                menu_system.read_buffer_index = 1;
            } else if (current_preview_animation_request[0].animation == menu_system.loaded_animation[1]) {
                menu_system.read_buffer_index = 0;
            }
            if (item_info_table[current_preview_animation_request[0].item].slot == ITEM_ON_HEAD) {
                if (helmet != 0) {
                    blend_moby_animation_ex(helmet, current_preview_animation_request[0].item_animation, 0, 10, 5);
                }
                if (hand_item != 0) {
                    MobySetAnimation(hand_item, 1, 0);
                }
            } else if (hand_item != 0) {
                blend_moby_animation_ex(hand_item, current_preview_animation_request[0].item_animation, 0, 10, 5);
            }
            *attachment0 = (Moby *)delete_moby((int)*attachment0);
            *attachment1 = (Moby *)delete_moby((int)*attachment1);
            *attachment2 = (Moby *)delete_moby((int)*attachment2);
            if (current_preview_animation_request[0].attachment0_class != -1) {
                if ((*attachment0 = create_menu_preview_moby(current_preview_animation_request[0].attachment0_class)) !=
                    0) {
                    MobySetAnimation(*attachment0, current_preview_animation_request[0].attachment0_animation, 0);
                    MobyBlendAnimation(*attachment0, current_preview_animation_request[0].attachment0_animation, 0, 10);
                    (*attachment0)->flags = 0;
                    moby = *attachment0;
                    qcopy(&moby->pos, &ratchet->pos);
                    qcopy(&moby->rot, &ratchet->rot);
                    if (moby->oclass == MOBY_CLASS_MINE_74) {
                        moby->scale = moby->scale * 3.0f;
                    }
                    refresh_moby_spatial_bounds(*attachment0);
                    (*attachment0)->update = (void (*)(Moby *))attachment_update_callback;
                }
            }
            if (current_preview_animation_request[0].attachment1_class != -1) {
                if ((*attachment1 = create_menu_preview_moby(current_preview_animation_request[0].attachment1_class)) !=
                    0) {
                    MobySetAnimation(*attachment1, current_preview_animation_request[0].attachment1_animation, 0);
                    MobyBlendAnimation(*attachment1, current_preview_animation_request[0].attachment1_animation, 0, 10);
                    (*attachment1)->flags = 0;
                    moby = *attachment1;
                    qcopy(&moby->pos, &ratchet->pos);
                    qcopy(&moby->rot, &ratchet->rot);
                    if (moby->oclass == MOBY_CLASS_MINE_74) {
                        moby->scale = moby->scale * 3.0f;
                    }
                    refresh_moby_spatial_bounds(*attachment1);
                    (*attachment1)->update = (void (*)(Moby *))attachment_update_callback;
                }
            }
            if (current_preview_animation_request[0].attachment2_class != -1) {
                if ((*attachment2 = create_menu_preview_moby(current_preview_animation_request[0].attachment2_class)) !=
                    0) {
                    MobySetAnimation(*attachment2, current_preview_animation_request[0].attachment2_animation, 0);
                    MobyBlendAnimation(*attachment2, current_preview_animation_request[0].attachment2_animation, 0, 10);
                    (*attachment2)->flags = 0;
                    moby = *attachment2;
                    qcopy(&moby->pos, &ratchet->pos);
                    qcopy(&moby->rot, &ratchet->rot);
                    if (moby->oclass == MOBY_CLASS_MINE_74) {
                        moby->scale = moby->scale * 3.0f;
                    }
                    refresh_moby_spatial_bounds(*attachment2);
                    (*attachment2)->update = (void (*)(Moby *))attachment_update_callback;
                }
            }
        }
    }
    return 0;
}

/* Adds an animation to the queue. -1 when it is full. */
int queue_preview_animation(int animation, int start, int delay, int item, int item_animation, int attachment0_class,
                            int attachment0_animation, int attachment1_class, int attachment1_animation,
                            int attachment2_class, int attachment2_animation, int first_binding, int binding_count) {
    int count = preview_animation_request_count;
    PreviewAnimationRequest *request;

    if (count >= PREVIEW_REQUESTS) {
        return -1;
    }
    preview_animation_request_count = count + 1;
    request = &preview_animation_requests[count];
    request->animation = animation;
    request->start = start;
    request->delay = delay;
    request->item = item;
    request->item_animation = item_animation;
    request->attachment0_class = attachment0_class;
    request->attachment0_animation = attachment0_animation;
    request->attachment1_class = attachment1_class;
    request->attachment1_animation = attachment1_animation;
    request->attachment2_class = attachment2_class;
    request->attachment2_animation = attachment2_animation;
    request->state = REQUEST_WAITS;
    request->first_binding = first_binding;
    request->binding_count = binding_count;
    return 0;
}

/* Takes the first animation from the queue. */
int advance_preview_animation_queue(void) {
    int i;

    for (i = 1; i < PREVIEW_REQUESTS; i++) {
        PreviewAnimationRequest *request = &preview_animation_requests[i - 1];
        *request = request[1];
    }
    preview_animation_request_count--;
    return 0;
}

/* Makes the queue empty, and stops the read for it. */
int clear_preview_animation_queue(void) {
    if (cd_read_state.read_state != 0) {
        MenuSystem *menu = &menu_system;
        if (menu->pending_buffer != 0) {
            request_audio_stream_break();
            menu->pending_buffer = 0;
        }
    }
    current_preview_animation_request[0].delay = 0;
    preview_animation_request_count = 0;
    return 0;
}

/* Makes a text window as big as the screen, with the text from its middle. */
void set_menu_text_window(void *window, MenuScreen *screen) {
    FontWindow *box = window;
    unsigned short height, width;
    int x, y;

    box->top = 0;
    height = screen->height;
    box->left = 0;
    box->bottom = height;
    width = screen->width;
    box->right = width;
    x = screen->width;
    x >>= 1;
    box->x = x;
    y = screen->height;
    box->line_height = 16;
    y >>= 1;
    box->flags = 0;
    box->y = y;
}

/* An extra animation of the moby of an item. */
typedef struct {
    s32 class_id;
    s32 animation_index;
} PreviewResourceBinding;
extern PreviewResourceBinding preview_resource_bindings[];
void clear_preview_resource_bindings(void);

/* Takes the extra animations out of their classes again.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/ui/menus/item_preview/clear_preview_resource_bindings.c, clear_preview_resource_bindings. */
void clear_preview_resource_bindings(void) {
    s32 index = menu_system.first_binding;

    if (index < index + menu_system.binding_count) {
        /* KEPT: the three tables in locals of this block; used by their names they are loaded in another order.
           The first is a number, for the order of its sum. */
        int class_slots = (int)resident_class_slot_by_id;
        MobyClass **classes = moby_class_resources;
        PreviewResourceBinding *binding = &preview_resource_bindings[index];

        do {
            index += 1;
            classes[*(u8 *)(binding->class_id + class_slots)]->seqs[binding->animation_index] = 0;
            binding += 1;
        } while (index < menu_system.first_binding + menu_system.binding_count);
    }
    menu_system.binding_count = 0;
}

extern s32 preview_resource_ids[];
/* KEPT: its address is made in another way here. */
extern u8 resident_class_slot_by_id_r[] __asm__("D_001B3E40") MACRO_ADDR;

/* Loads the extra animations of an item from the sound memory, where they are kept packed, and puts them into their
   classes. KEPT: resident_class_slot_by_id has a second name with MACRO_ADDR here, the test is on the index and not
   on the count, the body is a do-while, and the offset into preview_resource_ids is counted; else the loads are in
   another order.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/ui/menus/fun_00226848.c, load_preview_resource_bindings. */
void load_preview_resource_bindings(s32 first, s32 binding_count) {
    s32 count;
    MobyClass **moby_class;
    s32 address;
    s32 buffer;
    s32 packed_size;
    s32 resource;
    s32 animation;
    s32 skipped;
    s32 resource_offset;
    u8 class_slot;
    PreviewResourceBinding *binding;
    s32 i;

    count = binding_count;
    i = 0;
    menu_system.first_binding = first;
    menu_system.binding_count = count;
    if (i < count) {
        resource_offset = first * 4;
        binding = preview_resource_bindings + first;
        do {
            /* With two of them the second goes into the last buffer. */
            skipped = 0;
            class_slot = resident_class_slot_by_id_r[binding->class_id];
            animation = binding->animation_index;
            if (count == 2) {
                if (i == 1) {
                    skipped = 1;
                } else {
                    skipped = 0;
                }
            }
            binding += 1;
            resource = *(s32 *)((u8 *)preview_resource_ids + resource_offset);
            resource_offset += 4;
            packed_size = stash_get_reserved_qwords(resource) * 16;
            buffer = menu_system.binding_buffer[i + skipped];
            i += 1;
            address = buffer + get_menu_stream_buffer_size(buffer) - packed_size;
            stash_receive_data(address, resource, 0, -1, 0);
            fast_decompress(address, buffer);
            moby_class = &moby_class_resources[class_slot];
            (*moby_class)->seqs[animation] = (struct AnimSeq *)buffer;
            relocate_moby_sequence(*moby_class, animation);
        } while (i < count);
    }
}

/* ---- Saving, new game and challenge mode ---- */

/* Saves the game in this slot: gathers the save and asks for it to be written. */
void prepare_save_game(int save_data, int slot) {
    MemoryCardState *card = &memory_card_state;

    sce_cd_read_clock(&save_clock_time);
    sce_scf_get_local_time_from_rtc(&save_clock_time);
    copy_level_object_positions();
    save_map_coverage(map_coverage_pages + g_current_level_index * 2048);
    memcard_MakeWholeSave((char *)save_data);
    card->buf = save_data;
    card->card[0].save_index = slot;
    card->chosen_card = 0;
    if (card->job < 0) {
        card->job_card = 0;
        card->job = CARD_JOB_SAVE;
    }
}

/* As prepare_save_game, for a new game. */
void save_new_game(int save_data, int slot) {
    memcard_restore_new_game();
    sce_cd_read_clock(&save_clock_time);
    sce_scf_get_local_time_from_rtc(&save_clock_time);
    memcard_MakeWholeSave((char *)save_data);
    {
        MemoryCardState *card = &memory_card_state;
        card->chosen_card = 0;
        card->card[0].save_index = slot;
        card->card[0].slots[slot].level = 0;
        card->buf = save_data;
        if (card->job < 0) {
            card->job_card = 0;
            card->job = CARD_JOB_SAVE;
        }
    }
}

extern u8 vendor_stock[] MACRO_ADDR;
extern s32 hero_max_health MACRO_ADDR;
extern u8 gHelpDeskVoice[] MACRO_ADDR;
extern u8 gHelpDeskText[] MACRO_ADDR;
extern s32 preserved_item_available_indices[];

/* What start_challenge_mode keeps, in the scratchpad. */
typedef struct {
    u8 gold_weapons[48];
    u8 items[48];
    u8 ammo[160];
    u8 gold_bolts[80];
    s32 quick_select[8];
    u8 vendor_stock[16];
    u8 skill_points[32];
    u8 cheats[16];
    u8 goodies[16];
} KeptProgress;
#define KEPT_PROGRESS ((KeptProgress *)SCRATCHPAD)

/* Starts the game again in challenge mode: a new game, but with the weapons, the ammo, the bolts, the gold bolts, the
   skill points, the cheats, the goodies and the health that the player has. With a slot of 0 or more it is saved there.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/textbin/fun_00226b08.c, FUN_00226b08. */
void start_challenge_mode(s32 slot) {
    s32 bolts;
    u32 count;
    u8 has_premium_nanotech;
    u8 has_ultra_nanotech;
    s32 *quick_select = KEPT_PROGRESS->quick_select;
    u8 *items;
    s32 i;
    s32 j;

    copy_memory_aligned(KEPT_PROGRESS->gold_weapons, gold_weapon_purchased, 40);
    copy_memory_aligned(KEPT_PROGRESS->items, item_available, 37);
    copy_memory_aligned(KEPT_PROGRESS->ammo, weapon_ammo_counts, 148);
    copy_memory_aligned(KEPT_PROGRESS->gold_bolts, gold_bolts_collected, 80);
    copy_memory_aligned(KEPT_PROGRESS->quick_select, quick_select_items, 32);
    copy_memory_aligned(KEPT_PROGRESS->vendor_stock, vendor_stock, 12);
    copy_memory_aligned(KEPT_PROGRESS->skill_points, gSkillPoints, 32);
    copy_memory_aligned(KEPT_PROGRESS->cheats, gCheats, 12);
    copy_memory_aligned(KEPT_PROGRESS->goodies, selector_available, 12);
    bolts = gBolts;
    count = challenge_mode_count;
    has_premium_nanotech = gSpecialItems[SPECIAL_ITEM_PREMIUM_NANOTECH] != 0;
    has_ultra_nanotech = gSpecialItems[SPECIAL_ITEM_ULTRA_NANOTECH] != 0;
    items = KEPT_PROGRESS->items;
    memcard_restore_new_game();
    copy_memory_aligned(gold_weapon_purchased, KEPT_PROGRESS->gold_weapons, 40);
    for (j = 0; preserved_item_available_indices[j] != -1; j++) {
        item_available[preserved_item_available_indices[j]] = items[preserved_item_available_indices[j]];
    }
    copy_memory_aligned(weapon_ammo_counts, KEPT_PROGRESS->ammo, 148);
    copy_memory_aligned(gold_bolts_collected, KEPT_PROGRESS->gold_bolts, 80);
    for (i = 0; i < QUICK_SELECT_SLOTS; i++) {
        s32 item = quick_select[i];
        quick_select_items[i] = item_available[item] ? item : 0;
    }
    copy_memory_aligned(vendor_stock, KEPT_PROGRESS->vendor_stock, 12);
    copy_memory_aligned(gSkillPoints, KEPT_PROGRESS->skill_points, 32);
    copy_memory_aligned(gCheats, KEPT_PROGRESS->cheats, 12);
    copy_memory_aligned(selector_available, KEPT_PROGRESS->goodies, 12);
    gBolts = bolts;
    if (has_premium_nanotech) {
        gSpecialItems[SPECIAL_ITEM_PREMIUM_NANOTECH] = 1;
        hero_max_health = 5;
    }
    if (has_ultra_nanotech) {
        gSpecialItems[SPECIAL_ITEM_ULTRA_NANOTECH] = 1;
        hero_max_health = 8;
    }
    challenge_mode_count = count + 1;
    gHelpDeskVoice[0] = 0;
    gHelpDeskText[0] = 0;
    sce_cd_read_clock(&save_clock_time);
    sce_scf_get_local_time_from_rtc(&save_clock_time);
    if (slot >= 0) {
        memory_card_state.card[0].save_index = slot;
        memory_card_state.card[0].slots[slot].level = 0;
        memcard_MakeWholeSave(menu_system.kept_save);
        memory_card_state.buf = menu_system.kept_save;
        memory_card_state.chosen_card = 0;
        if (memory_card_state.job < 0) {
            memory_card_state.job_card = 0;
            memory_card_state.job = CARD_JOB_SAVE;
        }
    }
}

extern int counter_advance_disabled MACRO_ADDR;

/* The clock of the time played, once in each frame. It counts in 1/60 of a second, so at 50 frames it goes 10 further
   at each multiple of 50. BUG: that is every 40 frames and not every 50, as the 10 count too: at 50 Hz the clock is
   four percent fast. */
void count_play_time(void) {
    int ticks;

    if (counter_advance_disabled != 0) {
        return;
    }
    ticks = game_clock_ticks;
    game_clock_ticks = ticks + 1;
    if ((ticks + 1) % 50 == 0 && pal_mode != 0) {
        game_clock_ticks = ticks + 11;
    }
}

extern MenuTextItem reward_menu_items[];
extern s32 reward_menu_page[];

/* The list of the goodies: the last four can only be chosen with enough skill points or with all gold weapons, and say
   so until then. */
void update_goodies_list(void) {
    int some_skill_points = count_skill_points() >= 15;
    int all_skill_points = count_skill_points() >= SKILL_POINTS;
    int all_gold_weapons = count_gold_weapons() >= GOLD_WEAPONS;

    /* KEPT: a pointer to the list in each block; by the name itself the address is made in another way. */
    {
        MenuTextItem *items = reward_menu_items;
        items[5].action = some_skill_points ? LIST_OPENS_PAGE : LIST_REFUSES;
    }
    {
        MenuTextItem *items = reward_menu_items;
        items[6].action = all_skill_points ? LIST_OPENS_PAGE : LIST_REFUSES;
    }
    {
        MenuTextItem *items = reward_menu_items;
        items[7].action = all_gold_weapons ? LIST_PLAYS_MOVIE_LANGUAGE_0 : LIST_REFUSES;
    }
    {
        MenuTextItem *items = reward_menu_items;
        items[8].action = all_gold_weapons ? LIST_OPENS_PAGE : LIST_REFUSES;
    }
    {
        s32 *help = reward_menu_page;
        help[5] = some_skill_points ? TEXT_GOODIE_ART : TEXT_NEED_15_SKILL_POINTS;
        help[6] = all_skill_points ? TEXT_GOODIE_EPILOGUE : TEXT_NEED_ALL_SKILL_POINTS;
        help[7] = all_gold_weapons ? TEXT_GOODIE_BEHIND_THE_SCENES : TEXT_NEED_ALL_GOLD_WEAPONS;
        help[8] = all_gold_weapons ? TEXT_GOODIE_COMMERCIALS : TEXT_NEED_ALL_GOLD_WEAPONS;
    }
#if !defined(VERSION_US) /* the US version always has the commercials in the list */
    if (pause_action_list_mode != 0) {
        MenuTextItem *items = reward_menu_items;
        items[8].text = 0;
    }
#endif
}
__asm__(".section .text\n\tnop\n\tnop\n");

extern int boot_current_level_state[];
extern int boot_checkpoint_level_state[];
extern int boot_session_moby_killed[];

/* Forgets where the hero comes back, which mobys were killed, and session_moby_killed: in the level programs the same
   function clears current_level_state, checkpoint_level_state and that one. */
void clear_level_moby_states(void) {
    FastMemSet(boot_current_level_state, 0, 3168);
    FastMemSet(boot_checkpoint_level_state, 0, 3168);
    FastMemSet(boot_session_moby_killed, 0, 256);
}

LINKER_REMNANT("asm/remnants/text", func_002282B8);

/* ---- Shadows ---- */

/* The rest of the file draws the shadows as volumes in the frame buffer. */

typedef u32 u128_282D0 __attribute__((mode(TI), aligned(16)));
extern f32 direction_unit[] MACRO_ADDR;
extern f32 direction_perpendicular[] MACRO_ADDR;
extern f32 direction_scaled[] MACRO_ADDR;

typedef union {
    u128_282D0 q;
    f32 v[4];
} PauseVec;

/* Sets the direction of the light, the same with a length of scale, and a direction across it, made from the three
   parts in another order.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/ui/menus/fun_00226fb8.c, FUN_00226fb8. */
void set_shadow_light_direction(PauseVec *dir, f32 scale) {
    PauseVec d;
    f32 *v = d.v;

    d.q = dir->q;
    fast_vec_normalize(direction_unit, v, 1.0f);
    direction_scaled[0] = direction_unit[0] * scale;
    direction_scaled[1] = direction_unit[1] * scale;
    direction_scaled[2] = direction_unit[2] * scale;
    if (v[0] < v[1]) {
        if (v[0] < v[2]) {
            direction_perpendicular[0] = v[0];
            direction_perpendicular[1] = v[2];
            direction_perpendicular[2] = v[1];
        } else {
            direction_perpendicular[0] = v[1];
            direction_perpendicular[1] = v[0];
            direction_perpendicular[2] = v[2];
        }
    } else if (v[1] < v[2]) {
        direction_perpendicular[0] = v[2];
        direction_perpendicular[1] = v[1];
        direction_perpendicular[2] = v[0];
    } else {
        direction_perpendicular[0] = v[1];
        direction_perpendicular[1] = v[0];
        direction_perpendicular[2] = v[2];
    }
    FastVecCross(direction_perpendicular, direction_perpendicular, direction_unit);
    fast_vec_normalize(direction_perpendicular, direction_perpendicular, 1.0f);
}

/* Makes the outline of one part of a shadow, a ball or a capsule. Gives the next part. */
void *build_shadow_part_outline(char *record) {
    short kind = *(short *)record;

    /* KEPT: one return at the end; a return in each branch is one instruction shorter. */
    if (kind == 0) {
        build_shadow_sphere_outline(record);
        record += 32;
    } else if (kind == 1) {
        build_shadow_capsule_outline(record);
        record += 48;
    }
    return record;
}

extern int *g_render_packet_cursor MACRO_ADDR;
extern char graphics_dma_reference_records[];
/* The colours of the strips, as an array of int: 0x7F8080FF for the kind 1 and 0x8280FF80 for the kind 2.
   KEPT: declared as one short, so that GCC takes its address from the gp register. */
extern int graphics_packet_payload_words_by_slot[4] SDATA(graphics_packet_payload_words_by_slot);

/* The strips multiply the alpha on the screen by their own: the setup packet makes the screen its own texture. The
   kind 2 has 130/128 and the kind 1 127/128, so the start value of 127 becomes 128 behind the one, and 127 again behind
   the other. Where only one side of a volume passes the depth test 128 stays: that point is inside, and
   darken_shadowed_pixels takes those with 128 and more. */
enum VolumeStrips { VOLUME_COUNT_DOWN = 1, VOLUME_COUNT_UP = 2 };
#define VOLUME_TEST_CLOSER 2 /* the record that draws only what is in front, and leaves the depth alone */

/* Sends one of the records with GS registers, then the strips of one kind of the shadow volume. */
void emit_selected_graphics_dma_packets(int kind, int payload, int record) {
    g_render_packet_cursor[0] = DMA_REF(3);
    g_render_packet_cursor[1] = (int)(graphics_dma_reference_records + record * 48);
    g_render_packet_cursor[2] = VIF_FLUSHA;
    g_render_packet_cursor[3] = VIF_DIRECT(3);
    g_render_packet_cursor += 4;
    emit_shadow_volume_side(kind, graphics_packet_payload_words_by_slot[payload]);
}

#define STRIP_WIDTH (32 * 16)

/* Sets the alpha of the whole screen to 127, the start value for the shadow volumes, in strips of 32 pixels. The
   colours stay as they are: the blend takes 0 of the new one. */
void clear_shadow_buffer(void) {
    s32 *base;
    s64 *commands;
    s64 *vertices;
    DisplayBuffers *buffers;
    s32 strip_count;
    s32 display_height;
    s32 display_width;
    s32 strip_index;
    s32 left_x;
    s32 top_y;
    s32 right_x;
    s32 bottom_y;
    s32 negative_half_width;
    s32 dividend;
    s64 packed_top_y;
    s64 packed_bottom_y;
    s64 first;
    s64 second;

    buffers = &fs_aa_buffer;
    display_width = buffers->display_width;
    display_height = buffers->display_height;
    dividend = (display_width > -1) ? display_width : (display_width + 31);
    strip_count = dividend >> 5;
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED);
    strip_index = 0;
    g_render_packet_cursor[0] = DMA_CNT(strip_count + 5);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(strip_count + 5);
    base = g_render_packet_cursor;
    commands = (s64 *)(base + 4);
    g_render_packet_cursor = (s32 *)commands;
    ((s64 *)base)[2] = GIF_AD(1);
    commands[1] = GIF_REGS_AD;
    commands[2] = GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_ALWAYS;
    commands[3] = GS_REG_TEST;
    commands[4] = GIF_REGLIST_END(2);
    commands[5] = GS_REGS_COLOUR;
    commands[6] = GS_PRIM_SPRITE | GS_PRIM_BLEND | GS_PRIM_UV;
    commands[7] = 0x7F808080; /* the 7F is the alpha */
    commands[8] = (s64)(strip_count | GIF_LAST) | GIF_REGLIST_NO_TIMES(2);
    commands[9] = GS_REGS_CORNERS;
    if (strip_index < strip_count) {
        bottom_y = display_height * 8 + (GS_CENTRE - 16);
        top_y = GS_CENTRE - display_height * 8;
        negative_half_width = -(display_width * 8);
        packed_top_y = (s64)top_y << 16;
        left_x = negative_half_width + GS_CENTRE;
        right_x = negative_half_width + (GS_CENTRE + STRIP_WIDTH);
        packed_bottom_y = (s64)bottom_y << 16;
        vertices = (s64 *)(base + 24);
        do {
            first = (s64)left_x | packed_top_y;
            second = (s64)right_x | packed_bottom_y;
            *vertices = first;
            strip_index++;
            vertices++;
            right_x += STRIP_WIDTH;
            *vertices = second;
            left_x += STRIP_WIDTH;
            vertices++;
        } while (strip_index < strip_count);
    }
    g_render_packet_cursor = (s32 *)((u8 *)g_render_packet_cursor + (strip_count * 16 + 80));
}

/* Covers the screen with a colour where the shadow volumes have left a shadow (the highest bit of the alpha), in strips
   of 32 pixels.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/fun_00227378.c, append_fullscreen_clear_strips. */
void darken_shadowed_pixels(s64 color) {
    s32 *base;
    s64 *commands;
    s64 *vertices;
    DisplayBuffers *buffers;
    s32 strip_count;
    s32 display_height;
    s32 display_width;
    s32 strip_index;
    s32 left_x;
    s32 top_y;
    s32 right_x;
    s32 bottom_y;
    s32 negative_half_width;
    s32 dividend;
    s64 packed_top_y;
    s64 packed_bottom_y;
    s64 first;
    s64 second;

    buffers = &fs_aa_buffer;
    display_width = buffers->display_width;
    display_height = buffers->display_height;
    dividend = (display_width > -1) ? display_width : (display_width + 31);
    strip_count = dividend >> 5;
    strip_index = 0;
    g_render_packet_cursor[0] = DMA_CNT(strip_count + 5);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(strip_count + 5);
    base = g_render_packet_cursor;
    commands = (s64 *)(base + 4);
    g_render_packet_cursor = (s32 *)commands;
    ((s64 *)base)[2] = GIF_AD(1);
    commands[1] = GIF_REGS_AD;
    commands[2] = GS_TEST_NO_ALPHA(128) | GS_FAIL_COLOUR_AND_ALPHA | GS_WHERE_ALPHA_IS_HIGH | GS_DEPTH_ALWAYS;
    commands[3] = GS_REG_TEST;
    commands[4] = GIF_REGLIST(2);
    commands[5] = GS_REGS_COLOUR;
    commands[6] = GS_PRIM_SPRITE | GS_PRIM_BLEND | GS_PRIM_UV;
    commands[7] = color;
    commands[8] = (s64)(strip_count | GIF_LAST) | GIF_REGLIST_NO_TIMES(2);
    commands[9] = GS_REGS_CORNERS;
    if (strip_index < strip_count) {
        bottom_y = display_height * 8 + (GS_CENTRE - 16);
        top_y = GS_CENTRE - display_height * 8;
        negative_half_width = -(display_width * 8);
        packed_top_y = (s64)top_y << 16;
        left_x = negative_half_width + GS_CENTRE;
        right_x = negative_half_width + (GS_CENTRE + STRIP_WIDTH);
        packed_bottom_y = (s64)bottom_y << 16;
        vertices = (s64 *)(base + 24);
        do {
            first = (s64)left_x | packed_top_y;
            second = (s64)right_x | packed_bottom_y;
            *vertices = first;
            strip_index++;
            vertices++;
            right_x += STRIP_WIDTH;
            *vertices = second;
            left_x += STRIP_WIDTH;
            vertices++;
        } while (strip_index < strip_count);
    }
    g_render_packet_cursor = (s32 *)((u8 *)g_render_packet_cursor + (strip_count * 16 + 80));
    g_render_packet_cursor[0] = DMA_CNT(0);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = VIF_FLUSHA;
    g_render_packet_cursor[3] = 0;
    g_render_packet_cursor += 4;
}
__asm__(".section .text\n\tnop\n");

typedef u32 u128 __attribute__((mode(TI), aligned(16)));
#define LIGHT_LENGTH 1000.0f /* of the direction along which the outlines are stretched */

/* A shadow: the parts that make it come after this. */
struct GraphicsSetupRecord {
    s32 command_count;
    s32 command_flags;
    f32 second_depth; /* it reaches from this height ... */
    f32 first_depth; /* ... to this one */
    u128 direction; /* of the light */
};
extern u8 pal_shadow_setup_packet[];
extern u8 ntsc_shadow_setup_packet[];
extern s32 shadow_outline_line_count MACRO_ADDR;
/* Draws all shadows: the outline of each part is stretched along the light into a volume, its back and front are
   counted in the frame buffer, and at the end the places inside a volume are made dark.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/fun_00227548.c, submit_graphics_setup_command_stream. */
void draw_shadow_volumes(u8 *command_stream) {
    f32 first_vector[4];
    f32 second_vector[4];
    f32 direction[4];
    struct GraphicsSetupRecord *record;
    s32 command_index;

    clear_shadow_buffer();
    record = (struct GraphicsSetupRecord *)command_stream;
    g_render_packet_cursor[0] = DMA_REF(7);
    g_render_packet_cursor[1] = (int)(pal_mode != 0 ? pal_shadow_setup_packet : ntsc_shadow_setup_packet);
    g_render_packet_cursor[2] = VIF_FLUSHA;
    g_render_packet_cursor[3] = VIF_DIRECT(7);
    second_vector[1] = first_vector[1] = second_vector[0] = first_vector[0] = 0.0f;
    g_render_packet_cursor += 4;
    while (record->command_count != 0) {
        command_stream += 32;
        *(u128 *)direction = record->direction;
        set_shadow_light_direction(direction, LIGHT_LENGTH);
        first_vector[2] = record->first_depth;
        second_vector[2] = record->second_depth;
        for (command_index = 0; command_index < record->command_count; command_index++) {
            command_stream = build_shadow_part_outline(command_stream);
            stretch_shadow_lines_to_heights(first_vector, second_vector);
            project_shadow_lines_to_screen(SCRATCHPAD, shadow_outline_line_count, record->command_flags);
            emit_selected_graphics_dma_packets(VOLUME_COUNT_UP, 1, VOLUME_TEST_CLOSER);
            emit_selected_graphics_dma_packets(VOLUME_COUNT_DOWN, 0, VOLUME_TEST_CLOSER);
        }
        record = (struct GraphicsSetupRecord *)command_stream;
    }
    if (pal_mode) {
        VU1_addGSregister(GS_REG_FRAME, GS_FRAME_512(0x100000));
    } else {
        VU1_addGSregister(GS_REG_FRAME, GS_FRAME_512(0xE0000));
    }
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED | GS_BLEND_FIXED(32));
    darken_shadowed_pixels(0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
}
