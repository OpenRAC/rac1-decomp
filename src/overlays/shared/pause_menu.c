/* The pause menu of a level: 14 panels in front of the camera, with a picture of the game behind them. It is the
   same menu as the one of the title screen in src/game/ui/pause.c, which says more about it; docs/game/ui.md
   describes both. In this order:
   - the menu itself: it opens (initialize_pause_menu), closes, and has one update and one draw in each frame
   - the buttons of a page and of the questions with yes and no
   - the secret codes
   - the memory for the pictures and the animations that a screen reads from the disc
   - what is kept when the hero dies: the checkpoint, the mobys that are gone, and which moby gave how many bolts */
#include "common.h"
#include "structs/freeze_screen.h"
#include "enums/text_id.h"
#include "structs/memcard.h"
#include "structs/moby.h"
#include "include_asm.h"
#include "structs/pad.h"
#include "structs/vector.h"
#include "structs/menu.h"
#include "structs/data/game_ui_pause.h"
#include "structs/hero.h"
#include "core/sound/989snd.h"
#include "game/render/draw.h"
#include "game/gameplay/freeze.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/music.h"
#include "game/ui/pause.h"
#include "game/render/vuchain.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "data/shared_levels.h"
#include "game/system/loaders.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_animation_slots.h"
#include "game/audio/sound.h"
#include "game/ui/hud.h"
#include "game/system/stub.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "game/render/framebuf.h"
#include "core/gs/put_draw_env.h"
#include "overlays/shared/draw_buffers_and_walker_gait.h"
#include "game/system/update.h"
#include "game/gameplay/missionfunc.h"
#include "overlays/shared/ship_mode_and_level_entry.h"
#include "overlays/shared/level_runtime_and_menus.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/gs_packet.h"
#include "enums/card_menu.h"
#include "enums/moby_class.h"
#include "enums/game_mode.h"
#include "structs/voice.h"
#include "structs/view.h"
#include "structs/music.h"
#include "structs/map.h"
#include "structs/level_memory.h"
#include "structs/checkpoint.h"
#include "structs/camera.h"
#include "structs/collision.h"
#include "structs/draw.h"
#include "structs/records.h"
#include "structs/bolt_source.h"
#include "structs/movie.h"
extern int frame_size;
extern u8 gSkillPoints[];
extern u8 gSpecialItems[];
extern u8 item_available[];
extern u8 items_acquired[];
extern int chosen_items[];
extern struct PadState g_controller_state;
extern Hero g_hero;
extern MenuSystem level_menu_system;
extern MapState map_menu_state;
extern SoundVoices voice_pool;
extern struct MusicStreamState cd_read_state;
extern unsigned char help_stats_base[] NOT_SDA;
extern CollisionHit coll_hit_result;

/* The pages that the menu can open with, and five others that the panels do not turn back from. Page 1 of those is a
   planet to fly to, page 2 the goodies, and the other three are behind the goodies. */
extern struct MenuPage pause_menu_map_page;
extern struct MenuPage pause_menu_planets_page;
extern struct MenuPage pause_menu_game_won_page;
extern struct MenuPage pause_menu_credits_page;
extern struct MenuPage pause_menu_title_page;
extern struct MenuPage pause_menu_default_page;
extern struct MenuPage pause_menu_planet_chosen_page;
extern struct MenuPage pause_menu_goodies_page;
extern struct MenuPage pause_menu_no_toggle_page_3;
extern struct MenuPage pause_menu_no_toggle_page_4;
extern struct MenuPage pause_menu_no_toggle_page_5;

extern Moby *pause_menu_panel_mobys[];
extern MobyClass *moby_class_headers[] NOT_SDA;
extern int pause_menu_game_won_opened MACRO_ADDR;
extern int decode_mode MACRO_ADDR;
extern Vec4 level_moby_lights_14_direction[];
extern short pause_menu_light_direction;
extern short pause_menu_light_color;
extern Vec4 level_camera_pos[];
extern ViewParams render_view_params;
extern int rendered_frame_count MACRO_ADDR;
extern LevelMemory lvl_resource_buffers;
extern int lvl_vu_chain_buffer_size MACRO_ADDR;
extern int level_vu1_chain_reserved_bytes SDATA(level_vu1_chain_reserved_bytes);
extern int draw_buffer_address MACRO_ADDR;
extern int g_gs_texture_allocation_start MACRO_ADDR;
extern CameraSystem gCameraLvl;

extern void initialize_menu_stream_buffers(int);

/* The two draw lists of the level get this much memory; the menu uses what is left. The first piece has a part that
   is not used, then the first four of the stream buffers, and the second the background and one more of them. With a
   map or the planets open there is only one stream buffer, and the draw lists get less, as the pictures need it. */
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
#define MENU_DRAW_LIST_SIZE 0x60000
#define BEFORE_STREAM_BUFFERS 0x3C000
#else
#define MENU_DRAW_LIST_SIZE 0x60000
#define MORE_FOR_DRAW_LISTS 0xC000 /* added in a step of its own */
#define BEFORE_STREAM_BUFFERS 0x30000
#endif
#define MAP_DRAW_LIST_SIZE 0x30000
#define BEFORE_MAP_STREAM_BUFFER 0x3C000

/* What stays free at the end of a draw list. */
#define MENU_CHAIN_RESERVE (8 * 1024)
#define LEVEL_CHAIN_RESERVE (120 * 1024)

/* CollisionHit.flags: set while the menu is open; then no collision test hits anything. */
#define HIT_FLAG_MENU_OPEN 0x80000000

/* The view of the menu: tan of half the angle, and fog so far away that there is none. */
#define MENU_TAN_HALF_FOV 0.63f
#define NO_FOG_DISTANCE 524288.0f

/* In updates of the menu, one in each frame. */
#define MENU_SHORTEST 10
#define MENU_TURN_TIME 12 /* from one page to the next */
#define MENU_CLOSE_TIME 2
#define COUNT_MAX 32000 /* where the counters of updates stop */
#define CARD_WARNING_DELAY 8 /* frames of the menu before the message that the card is gone */

#define FADE_BEFORE_MOVIE 16
#define COUNTERS_SHOWN 180 /* health and bolts after the menu, in ticks */
#define MAX_BOLTS_SHOWN 9999999

/* Hero.pending_item when the hands, the feet, the head or the back must become free: ITEM_TAKE_OFF. */
#define PENDING_NO_ITEM 38

/* The room that the animations of the panels take in the class header of Ratchet, behind their own. */
#define MENU_HERO_ANIMS 28

/* Sets up the menu: picks the page, keeps the camera of the game, divides the memory, copies the screen for the
   background, and makes the 14 panels. */
void initialize_pause_menu(void) {
    MenuSystem *menu = &level_menu_system;
    MenuPage *page;
    int map_open = 0;
    int state, i, j, place, anim, texture, palette;
    int *slot;

    coll_hit_result.flags |= HIT_FLAG_MENU_OPEN;
    state = menu->state;
    menu->close_locked = 0;
    menu->previous = 0;
    if (state == MENU_OPEN_MAP) {
        level_menu_system.state = MENU_MAP;
        page = &pause_menu_map_page;
        menu->current = page;
        menu->next = page;
        map_open = 1;
    } else if (state == MENU_OPEN_PLANETS) {
        level_menu_system.state = MENU_PLANETS;
        page = &pause_menu_planets_page;
        menu->current = page;
        menu->next = page;
        map_open = 1;
    } else if (state == MENU_OPEN_GAME_WON) {
        level_menu_system.state = MENU_GAME_WON;
        page = &pause_menu_game_won_page;
        menu->current = page;
        menu->next = page;
        menu->close_locked = 1;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
        pause_menu_game_won_opened = 1;
#endif
    } else if (state == MENU_CREDITS) {
        page = &pause_menu_credits_page;
        menu->current = page;
        menu->next = page;
    } else if (state == MENU_OPEN_TITLE) {
        page = &pause_menu_title_page;
        level_menu_system.state = MENU_MAIN;
        menu->current = page;
        menu->next = page;
    } else {
        page = &pause_menu_default_page;
        level_menu_system.state = MENU_MAIN;
        menu->current = page;
        menu->next = page;
    }

    if (level_menu_system.return_page != 0) {
        int return_state;
        decode_mode = level_menu_system.saved_decode_mode;
        level_menu_system.current = level_menu_system.return_page;
        level_menu_system.next = level_menu_system.return_page;
        return_state = level_menu_system.return_state;
        level_menu_system.state = return_state;
        if (return_state == MENU_MAP || return_state == MENU_PLANETS) {
            map_open = 1;
            map_menu_state.level = level_menu_system.action_value;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1) && !defined(VERSION_JP)
            update_mission_list();
#endif
        }
        level_menu_system.return_page = 0;
        level_menu_system.return_state = 0;
    }

    /* The panels have one light of their own; its colour is the vector before its direction. */
    {
        Vec4 *light = level_moby_lights_14_direction;
        FastVecScale(light, &pause_menu_light_direction, 1.0f);
        qcopy(light - 1, &pause_menu_light_color);
        light += 2;
        qzero(light);
    }
    qzero(&level_moby_lights_14_direction[1]);
    qcopy(&level_menu_system.saved_camera_pos, &level_camera_pos[0]);
    qcopy(&level_menu_system.saved_camera_rot, &level_camera_pos[1]);
    {
        float fog_far = NO_FOG_DISTANCE;
        float no_fog = 255.0f;
        float tan_half_fov = MENU_TAN_HALF_FOV;
        level_menu_system.saved_tan_half_fov = render_view_params.tan_half_fov;
        render_view_params.tan_half_fov = tan_half_fov;
        render_view_params.fog_far = fog_far;
        render_view_params.fog_near_intensity = no_fog;
        render_view_params.fog_far_intensity = 0;
        render_view_params.fog_near = 0;
    }
    UpdateViewContext();
    reset_active_camera_position_and_basis();
    update_camera_view_matrices();
    VU1_syncChain(CHAIN_END);
    sce_gs_sync_v(0);
    rendered_frame_count = rendered_frame_count + 1;

    if (map_open) {
        int buffer, background, help_text, packed_picture;
        buffer = lvl_resource_buffers.draw_lists[0] + MAP_DRAW_LIST_SIZE;
        background = lvl_resource_buffers.draw_lists[1] + MAP_DRAW_LIST_SIZE;
        help_text = buffer + BEFORE_MAP_STREAM_BUFFER;
        packed_picture = background + MENU_BACKGROUND_SIZE;
        level_menu_system.free_memory = help_text + STREAMED_PICTURE_SIZE;
        lvl_vu_chain_buffer_size = MAP_DRAW_LIST_SIZE;
        level_menu_system.memory = buffer;
        level_menu_system.background = background;
        level_menu_system.help_text_buffer = help_text;
        level_menu_system.picture_buffer = packed_picture;
        level_menu_system.free_memory_2 = packed_picture;
        initialize_menu_stream_buffers(0);
    } else {
        int buffer, background, help_text, packed_picture, picture, picture_end;
        buffer = lvl_resource_buffers.draw_lists[0] + MENU_DRAW_LIST_SIZE;
        background = lvl_resource_buffers.draw_lists[1] + MENU_DRAW_LIST_SIZE;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
        background = background + MORE_FOR_DRAW_LISTS;
        buffer = buffer + MORE_FOR_DRAW_LISTS;
#endif
        help_text = buffer + BEFORE_STREAM_BUFFERS;
        packed_picture = background + MENU_BACKGROUND_SIZE;
        picture = help_text + STREAM_BUFFERS_SIZE;
        picture_end = packed_picture + STREAMED_PICTURE_SIZE;
        level_menu_system.free_memory = picture;
        lvl_vu_chain_buffer_size = MENU_DRAW_LIST_SIZE;
        level_menu_system.memory = buffer;
        level_menu_system.background = background;
        level_menu_system.help_text_buffer = help_text;
        level_menu_system.picture_buffer = packed_picture;
        level_menu_system.free_memory_2 = picture_end;
        initialize_menu_stream_buffers(1);
    }
    level_vu1_chain_reserved_bytes = MENU_CHAIN_RESERVE;
    VU1_initChain();

    if (level_menu_system.state == MENU_MAP || level_menu_system.state == MENU_PLANETS) {
        open_map_memory();
    }
    unlink_hud_bank(0);
    if (level_menu_system.state == MENU_MAP || level_menu_system.state == MENU_PLANETS ||
        level_menu_system.state == MENU_STATE_18) {
        unpack_hud_banks(1);
    } else {
        unpack_hud_banks(0);
    }
    save_screen_picture(level_menu_system.background, draw_buffer_address, frame_size << 11);
    /* The map: a picture of 512 x 512 points, its colours, and four more of 128 x 128. */
    texture = g_gs_texture_allocation_start;
    level_menu_system.saved_texture_start = texture;
    if (level_menu_system.state == MENU_MAP || level_menu_system.state == MENU_PLANETS) {
        map_menu_state.map_image_vram = texture;
        palette = texture + 512 * 512;
        map_menu_state.tex_clut_vram = palette;
        g_gs_texture_allocation_start = palette + 1024;
        for (j = 0; j < 4; j++) {
            int picture = g_gs_texture_allocation_start;
            (&map_menu_state.tex0_vram)[j] = picture;
            g_gs_texture_allocation_start = picture + 128 * 128;
        }
    } else {
        int k;
        map_menu_state.map_image_vram = 0;
        map_menu_state.tex_clut_vram = 0;
        slot = &(&map_menu_state.tex0_vram)[3];
        for (k = 0; k < 4; k++) {
            *slot = 0;
            slot--;
        }
    }
    select_moby_context(1);
    level_menu_system.streamed_animation_base = moby_class_headers[0]->seq_count;
    moby_class_headers[0]->seq_count += MENU_HERO_ANIMS;
    for (place = 0; place < 4; place++) {
        level_menu_system.equipped[place] = chosen_items[place];
    }

    if (level_menu_system.current != 0) {
        for (i = 0; i < MENU_PANELS; i++) {
            Moby *panel = create_menu_preview_moby(MOBY_CLASS_MENU_PANEL);
            pause_menu_panel_mobys[i] = panel;
            if (panel != 0) {
                CameraSystem *camera;
                panel->flags &= ~MOBY_NO_UPDATE;
                pause_menu_panel_mobys[i]->update = (void *)quad_moby_update;
                camera = &gCameraLvl;
                pause_menu_panel_mobys[i]->pos.x = camera->pos.f[0];
                pause_menu_panel_mobys[i]->pos.y = camera->pos.f[1];
                pause_menu_panel_mobys[i]->pos.z = camera->pos.f[2];
                pause_menu_panel_mobys[i]->rot.x = 0;
                pause_menu_panel_mobys[i]->rot.y = 0;
                pause_menu_panel_mobys[i]->rot.z = 0;
                anim = level_menu_system.current->moby_anims[i];
                MobySetAnimation(pause_menu_panel_mobys[i], anim,
                                 pause_menu_panel_mobys[i]->pclass->seqs[anim]->nframes - 1);
            }
        }
    }
}

extern int skip_frame MACRO_ADDR;
extern int gBolts MACRO_ADDR;
extern HudState hud_state_lvl;

/* Closes the menu, but not in its first 10 updates: removes the panels, gives the hero the items that were chosen,
   loads the textures of the HUD again and shows its counters for a while. The menu then runs two frames more in state
   MENU_CLOSING. */
void close_pause_menu(void) {
    int i;
    int anim;
    int handle;
    HudState *hud;
    MenuSystem *menu = &level_menu_system;

    if (menu->update_count >= MENU_SHORTEST) {
        VU1_syncChain(CHAIN_END);
        VU1_initChain();
        /* KEPT: one pointer per block; with one for the whole function the code is different. */
        if (menu->current != 0) {
            {
                for (i = 0; i < MENU_PANELS; i++) {
                    MenuSystem *menu = &level_menu_system;
                    MenuScreen *screen = menu->current->screens[i];
                    if (screen != 0) {
                        if (screen->leave != 0) {
                            screen->leave(screen, 0);
                        }
                    }
                }
            }
            {
                MenuSystem *menu = &level_menu_system;
                menu->current = 0;
            }
        }
        {
            int i;
            int no_item = PENDING_NO_ITEM;
            for (i = 3; i >= 0; i--) {
                MenuSystem *menu = &level_menu_system;
                Hero *hero = &g_hero;
                if (chosen_items[3 - i] != menu->equipped[3 - i]) {
                    hero->pending_item[3 - i] = menu->equipped[3 - i] != 0 ? menu->equipped[3 - i] : no_item;
                }
            }
        }
        {
            MenuSystem *menu = &level_menu_system;
            int bank;
            hud = &hud_state_lvl;
            bank = hud->header->bank_address[0];
            *(int *)&g_gs_texture_allocation_start = menu->saved_texture_start;
            Hud_SendResidentBank(0, bank, 0);
        }
        unlink_hud_bank(2);
        if (hud->header->bank_address[3] != 0) {
            unlink_hud_bank(3);
        }
        if (hud->header->bank_address[4] != 0) {
            unlink_hud_bank(4);
        }
        {
            int k;
            for (k = 0; k < MENU_PANELS; k++) {
                pause_menu_panel_mobys[k] = delete_moby(pause_menu_panel_mobys[k]);
            }
        }
        handle = show_health_hud();
        hud_keep_visible(handle, scale_ticks(COUNTERS_SHOWN));
        handle = show_hud_element(HUD_SLOT_BOLTS, HUD_ICON_BOLTS, init_bolt_hud, update_bolt_hud, draw_bolt_hud,
                                  &gBolts, MAX_BOLTS_SHOWN);
        hud_keep_visible(handle, scale_ticks(COUNTERS_SHOWN));
        /* The class of Ratchet loses the animations of the menu again. */
        {
            MenuSystem *menu = &level_menu_system;
            menu->state = MENU_CLOSING;
            menu->timer = MENU_CLOSE_TIME;
            anim = menu->streamed_animation_base;
            while (anim < moby_class_headers[0]->seq_count) {
                moby_class_headers[0]->seqs[anim] = 0;
                anim++;
            }
        }
        {
            MenuSystem *menu = &level_menu_system;
            moby_class_headers[0]->seq_count = *(unsigned char *)&menu->streamed_animation_base;
        }
        skip_frame = 1;
        {
            CollisionHit *hit = &coll_hit_result;
            hit->flags &= ~HIT_FLAG_MENU_OPEN;
        }
        VU1_sendChain();
        VU1_syncChain(CHAIN_END);
    }
}

extern struct MemoryCardState memory_card_state;
extern int mode_freeze_flags MACRO_ADDR;
extern int level_game_clock_paused MACRO_ADDR;
extern int loaded_swap_moby_class_set SDATA(loaded_swap_moby_class_set);
extern int level_game_mode_frames SDATA(level_game_mode_frames);
extern int level_game_mode MACRO_ADDR;
extern float render_view_tan_half_fov;
extern unsigned char level_transition_target_fmt[];

extern int sound_update(void);
extern void process_unlock_code_input(void);

/* One frame of the menu. While it closes it waits for the disc, puts the camera back, and starts what comes next: a
   level, a movie, a scene or the game. While it is open the panels turn when the page changes, and after that every
   screen of the page gets its update.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/audio_voices_00276368.c, FUN_L00_00276bd0. */
void update_pause_menu(void) {
    MenuPage *next;
    MenuScreen *focus;
    MenuScreen *screen;
    int state;
    int i, mode;
    int turn_back;
    int k;
    int j;
    MenuScreen **screens;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
    struct MemoryCardState *card;
#endif

    level_menu_system.update_count = level_menu_system.update_count + 1;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
    if (level_menu_system.update_count > COUNT_MAX) {
        level_menu_system.update_count = COUNT_MAX;
    }
    if (level_menu_system.select_cooldown != 0) {
        level_menu_system.select_cooldown = level_menu_system.select_cooldown - 1;
    }
    card = &memory_card_state;
    if (card->state <= CARD_IDLE && card->job < 0) {
        level_menu_system.card_idle_frames = level_menu_system.card_idle_frames + 1;
    } else {
        level_menu_system.card_idle_frames = 0;
    }
#endif
    /* The clock that counts how long the player plays stands still on the main page and the pages that save. */
    switch (level_menu_system.state) {
        case MENU_MAIN:
        case MENU_CARD_QUESTION:
        case MENU_SAVE:
        case MENU_LOAD:
            level_game_clock_paused = 1;
            break;
    }
    if (level_menu_system.state == MENU_CLOSING) {
        if (level_menu_system.timer != 0) {
            level_menu_system.timer = level_menu_system.timer - 1;
            if (level_menu_system.timer != 0) {
                return;
            }
        }
        if (cd_read_state.read_state != 0) {
            return;
        }
        level_vu1_chain_reserved_bytes = LEVEL_CHAIN_RESERVE;
        select_level_vu_chain();
        qcopy(&level_camera_pos[0], &level_menu_system.saved_camera_pos);
        qcopy(&level_camera_pos[1], &level_menu_system.saved_camera_rot);
        render_view_tan_half_fov = level_menu_system.saved_tan_half_fov;
        select_moby_context(0);
        if (level_menu_system.loaded_class != 0) {
            loaded_swap_moby_class_set = -1;
            select_world_object_resource_tables(level_menu_system.loaded_class,
                                                level_menu_system.last_resource_table_toggle);
        }
        UpdateFog();
        skip_frame = 1;
        level_menu_system.help_text_buffer = 0;
        level_menu_system.picture_buffer = 0;
        level_menu_system.memory = 0;
        level_menu_system.background = 0;
        if (level_menu_system.close_request == MENU_CLOSE_TRAVEL) {
            MapState *map = &map_menu_state;
            STUB_printf(level_transition_target_fmt, map->level);
            prepare_target_level_transition(map->level);
        } else if (level_menu_system.close_request == MENU_CLOSE_MOVIE) {
            mode = decode_mode;
            decode_mode = MOVIE_ANY_BUTTON;
            level_menu_system.saved_decode_mode = mode;
            FadeToBlack(scale_ticks(16));
            level_game_mode = GAME_MODE_PLAY;
            PlayMovieEntryIfIdle(level_menu_system.action_value);
        } else if (level_menu_system.close_request == MENU_CLOSE_MOVIE_IN_LANGUAGE) {
            mode = decode_mode;
            decode_mode = MOVIE_START_ALWAYS;
            level_menu_system.saved_decode_mode = mode;
            FadeToBlack(scale_ticks(16));
            level_game_mode = GAME_MODE_PLAY;
            queue_movie_with_game_language(level_menu_system.action_value);
        } else if (level_menu_system.close_request == MENU_CLOSE_MOVIE_LANGUAGE_0) {
            mode = decode_mode;
            decode_mode = MOVIE_START_ALWAYS;
            level_menu_system.saved_decode_mode = mode;
            FadeToBlack(scale_ticks(16));
            level_game_mode = GAME_MODE_PLAY;
            queue_language_zero_movie(level_menu_system.action_value);
        } else if (level_menu_system.close_request == MENU_CLOSE_SCENE) {
            mode = decode_mode;
            decode_mode = MOVIE_START_ALWAYS;
            level_menu_system.saved_decode_mode = mode;
            FadeToBlack(scale_ticks(16));
            level_game_mode = GAME_MODE_PLAY;
            start_scene(level_menu_system.action_value);
        } else if (level_menu_system.close_request == MENU_CLOSE_SLIDESHOW) {
            mode = decode_mode;
            level_menu_system.saved_decode_mode = mode;
            FadeToBlack(scale_ticks(16));
            level_game_mode = GAME_MODE_PLAY;
            start_slideshow();
        } else {
            level_game_mode = GAME_MODE_PLAY;
        }
        snd_ContinueAllSoundsInGroup(29);
        if (level_menu_system.close_request != MENU_CLOSE_TRAVEL) {
            music_Unpause();
        }
        snd_FlushSoundCommands();
        sound_update();
        return;
    }
    state = level_menu_system.state;
    if (state == MENU_OPEN || state == MENU_OPEN_MAP || state == MENU_OPEN_PLANETS || state == MENU_STATE_17 ||
        state == MENU_OPEN_GAME_WON || state == MENU_OPEN_TITLE || state == MENU_CREDITS) {
        initialize_pause_menu();
    }
    if ((mode_freeze_flags & CARD_FLAG_REMOVED) && !(level_game_mode_frames < CARD_WARNING_DELAY)) {
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
        ((void (*)(int, MenuPage *))mode_freeze_init)(FREEZE_CARD, level_menu_system.current);
#else
        mode_freeze_init(FREEZE_CARD, level_menu_system.current, 0);
#endif
        return;
    }
    process_unlock_code_input();
    if (level_menu_system.state == MENU_SWITCHING) {
        level_menu_system.timer = (level_menu_system.timer < 1) ? 0 : level_menu_system.timer - 1;
        if (level_menu_system.timer == 0) {
            next = level_menu_system.next;
            level_menu_system.next = 0;
            level_menu_system.current = next;
            level_menu_system.state = next->state;
            for (i = 0; i < MENU_PANELS; i++) {
                screen = level_menu_system.current->screens[i];
                if (screen != 0 && screen->enter != 0) {
                    screen->enter(screen, 0);
                }
            }
            goto update_screens;
        }
    } else if (level_menu_system.next != 0) {
        if (level_menu_system.current == level_menu_system.next) {
            Moby_PlaySound(MENU_SOUND_SAME_PAGE, MENU_SOUND_FLAGS, pause_menu_panel_mobys[0]);
        } else {
            Moby_PlaySound(MENU_SOUND_PAGE, MENU_SOUND_FLAGS, pause_menu_panel_mobys[0]);
        }
        for (i = 0; i < MENU_PANELS; i++) {
            screen = level_menu_system.current->screens[i];
            if (screen != 0 && screen->leave != 0) {
                screen->leave(screen, 0);
            }
        }
        /* The panels turn backward to the page before, and when a page comes again, but not for a few pages. */
        turn_back = (level_menu_system.next == level_menu_system.current->back);
        if (level_menu_system.current == level_menu_system.next &&
            level_menu_system.current != &pause_menu_game_won_page &&
            level_menu_system.current != &pause_menu_no_toggle_page_4 &&
            level_menu_system.current != &pause_menu_no_toggle_page_5 &&
            level_menu_system.current != &pause_menu_planet_chosen_page &&
            level_menu_system.current != &pause_menu_no_toggle_page_3 &&
            level_menu_system.current != &pause_menu_goodies_page) {
            if (level_menu_system.state != MENU_CREDITS) {
                turn_back = turn_back ^ 1;
            }
        }
        for (j = 0; j < MENU_PANELS; j++) {
            if (level_menu_system.next->screens[j] != 0) {
                level_menu_system.next->screens[j]->moby = (s32)pause_menu_panel_mobys[j];
            }
            if (turn_back) {
                int anim = level_menu_system.current->moby_anims[j];
                Moby *panel = pause_menu_panel_mobys[j];
                MobySetAnimation(panel, anim, panel->pclass->seqs[anim]->nframes - 1);
                pause_menu_panel_mobys[j]->anim_speed = -1.0f;
            } else {
                MobySetAnimation(pause_menu_panel_mobys[j], level_menu_system.next->moby_anims[j], 0);
                pause_menu_panel_mobys[j]->anim_speed = 1.0f;
            }
        }
        level_menu_system.state = MENU_SWITCHING;
        level_menu_system.timer = MENU_TURN_TIME;
        level_menu_system.previous = level_menu_system.current;
        level_menu_system.current = 0;
    }
update_screens:
    if (level_menu_system.current != 0) {
        screens = level_menu_system.current->screens;
        for (k = 0; k < MENU_PANELS; k++) {
            if (screens != 0 && screens[k] != 0 && screens[k]->update != 0) {
                if (screens[k]->update(screens[k]) != 0) {
                    /* MENU_PLANETS or MENU_PLANET_CHOSEN */
                    level_menu_system.close_request =
                        ((unsigned int)(level_menu_system.state - MENU_PLANETS) < 2) ? MENU_CLOSE_TRAVEL : MENU_CLOSE;
                }
            }
        }
        if (level_menu_system.current != 0 && level_menu_system.current->pending_focus != 0) {
            focus = level_menu_system.current->focus;
            if (focus->leave != 0) {
                focus->leave(focus, 1);
            }
            level_menu_system.current->focus = level_menu_system.current->pending_focus;
            level_menu_system.current->pending_focus = 0;
            focus = level_menu_system.current->focus;
            if (focus->enter != 0) {
                focus->enter(focus, 1);
            }
        }
    }
    update_visible_resident_objects();
    sound_update();
    if (level_menu_system.close_request != MENU_STAYS_OPEN) {
        close_pause_menu();
    }
}

extern void draw_menu_panel_glass(int);

extern int pause_menu_page_render_enabled[];
extern long capture_texture_tex0 MACRO_ADDR;
extern int pause_menu_panel_bg_color SDATA(pause_menu_panel_bg_color);

/* Draws the menu: the copy of the screen, darker, then the panels, and on each panel its screen. Most screens are drawn
   to a texture first, which is then put on the panel. background_only: no more than the copy of the screen. */
void draw_pause_menu_pages(int background_only) {
    VecQuad corners[4];
    /* KEPT: nothing uses these 80 bytes, but the stack of the game has them. */
    VecQuad unused[5];
    VecQuad box[2];
    struct {
        int w;
        int h;
        int x;
        int y;
    } rect;
    MenuScreen **screens;
    int i;
    int k;
    int j;
    int flashing_panel_index;
    int pass;
    /* KEPT: the width in the first loop and the flags in the second; with two variables the registers are different. */
    int value;

    clear_large_picture();
    screens = 0;
    append_restore_screen_picture(level_menu_system.background, draw_buffer_address, frame_size << 11);
    if (background_only != 0) {
        return;
    }
    ResetGsRegisters();
    emit_rgba_draw_packet(0, 0, 0, 48); /* makes the picture darker */
    if (level_menu_system.state == MENU_CLOSING) {
        return;
    }
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    DrawMobysSetup();
    InitMobyClassDists();
    StashMobyClassDists();
    for (i = 0; i < MENU_PANELS; i++) {
        if (pause_menu_page_render_enabled[i] != 0 && pause_menu_panel_mobys[i] != 0 &&
            (i != MENU_PANEL_GOODIES || level_menu_system.has_goodies != 0)) {
            DrawMobyList((int)pause_menu_panel_mobys[i], 1);
        }
    }
    if (level_menu_system.current != 0) {
        screens = level_menu_system.current->screens;
    }
    for (k = 0; k < MENU_PANELS; k++) {
        PanelMobyPvars *panel;
        if (pause_menu_panel_mobys[k] == 0 || pause_menu_page_render_enabled[k] == 0) {
            continue;
        }
        if (k == MENU_PANEL_GOODIES && level_menu_system.has_goodies == 0) {
            continue;
        }
        panel = (PanelMobyPvars *)pause_menu_panel_mobys[k]->pvars;
        qcopy(&corners[0], panel);
        qcopy(&corners[1], &panel->frame_vectors[1]);
        qcopy(&corners[2], &panel->frame_vectors[2]);
        qcopy(&corners[3], &panel->frame_vectors[3]);
        box[0] = corners[0];
        box[1] = corners[3];
        project_graphics_bounds(&box[0], &box[1], &rect.w, &rect.h, &rect.x, &rect.y);
        value = rect.w;
        rect.x++;
        rect.y++;
        if (screens != 0 && screens[k] != 0) {
            screens[k]->width = value;
            screens[k]->height = rect.h;
            screens[k]->x = rect.x;
            screens[k]->y = rect.y;
        }
        panel->screen_x = rect.x;
        panel->screen_y = rect.y;
        panel->projected_width = rect.w;
        panel->projected_height = rect.h;
        append_screen_rect_packet(rect.x + 1, rect.y + 1, rect.x + rect.w - 1, rect.y + rect.h - 1,
                                  pause_menu_panel_bg_color, 0);
    }
    for (pass = 0; pass < 2; pass++) {
        Moby **mobys = pause_menu_panel_mobys;
        for (j = 0; j < MENU_PANELS; j++) {
            Moby *moby = mobys[j];
            PanelMobyPvars *vars;
            int width, height, x, y;
            int width_log2, height_log2, target_width, target_height;
            int draw_result, u_start, v_start, u_end, v_end;
            if (moby == 0 || screens == 0 || screens[j] == 0) {
                continue;
            }
            value = screens[j]->flags;
            if (value & MENU_SCREEN_HIDDEN) {
                continue;
            }
            if (pause_menu_page_render_enabled[j] == 0 || screens[j]->draw == 0) {
                continue;
            }
            if (j == MENU_PANEL_GOODIES && level_menu_system.has_goodies == 0) {
                continue;
            }
            if (pass == 0 && !(value & MENU_SCREEN_FIRST)) {
                continue;
            }
            if (pass == 1 && (value & MENU_SCREEN_FIRST)) {
                continue;
            }
            if (value & MENU_SCREEN_DRAWS_DIRECTLY) {
                screens[j]->draw(screens[j]);
                continue;
            }
            vars = (PanelMobyPvars *)moby->pvars;
            x = vars->screen_x;
            y = vars->screen_y;
            width = vars->projected_width;
            height = vars->projected_height;
            /* The smallest texture that fits, from 128 x 128 to 131072 points. */
            width_log2 = 7;
            while ((1 << width_log2) < width) {
                width_log2++;
            }
            height_log2 = 7;
            while ((1 << height_log2) < height) {
                height_log2++;
            }
            while (width_log2 + height_log2 >= 18) {
                height_log2--;
            }
            configure_graphics_render_target_and_projection(width_log2, height_log2, pass != 0, 1.0f);
            target_width = 1 << width_log2;
            target_height = 1 << height_log2;
            draw_hud_rect_depth(0, 0, target_width, target_height, pause_menu_panel_bg_color, 0, 0);
            draw_result = screens[j]->draw(screens[j]);
            begin_draw_frame();
            VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED | GS_BLEND_FIXED(128));
            VU1_addGSregister(GS_REG_TEST, 67);
            if (draw_result & MENU_DRAW_NOTHING) {
                continue;
            }
            u_start = 0;
            u_end = target_width;
            v_start = 0;
            v_end = target_height;
            if (draw_result & MENU_DRAW_CORNER) {
                u_end = width;
                v_end = height;
            } else if (draw_result & MENU_DRAW_MIDDLE) {
                u_start = (u_end - width) / 2;
                v_start = (v_end - height) / 2;
                u_end -= u_start;
                v_end -= v_start;
                if (u_start < 0) {
                    u_start = 0;
                }
                if (v_start < 0) {
                    v_start = 0;
                }
                if (u_end > target_width) {
                    u_end = target_width;
                }
                if (v_end > target_height) {
                    v_end = target_height;
                }
            } else if (draw_result & MENU_DRAW_KEEP_SHAPE) {
                if (width < height) {
                    u_start = u_end / 2 - (width * u_end) / (height * 2);
                    u_end -= u_start;
                } else {
                    v_start = v_end / 2 - (height * v_end) / (width * 2);
                    v_end -= v_start;
                }
            } else if (!(draw_result & MENU_DRAW_ALL)) {
                continue;
            }
            DrawTexturedQuad(x, y, width, height, u_start, v_start, u_end - u_start, v_end - v_start, 0x80808080L,
                             capture_texture_tex0);
        }
        if (pass == 0) {
            RestoreMobyClassDists();
            DrawMobysCleanUp();
            VU1_syncChain(CHAIN_MOBYS);
            PatchMobyGifs();
        }
    }
    SetupGifPaging(0);
    for (flashing_panel_index = 0; flashing_panel_index < MENU_PANELS; flashing_panel_index++) {
        if (pause_menu_page_render_enabled[flashing_panel_index] != 0 &&
            (flashing_panel_index != MENU_PANEL_GOODIES || level_menu_system.has_goodies != 0)) {
            draw_menu_panel_glass((int)pause_menu_panel_mobys[flashing_panel_index]);
        }
    }
    DoGifPaging();
}
LINKER_REMNANT("asm/overlays", func_L00_002788C8);

/* The buttons that every screen with the focus knows: Start, Select or R3 closes the menu, and Triangle goes to the
   page before. Returns 1 or -1 to close, 0 to stay. */
int Menu_CheckPageInput(MenuScreen *screen) {
    if (level_menu_system.current->focus != screen) {
        return 0;
    }
    if ((g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) && level_menu_system.close_locked == 0) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        MenuPage *back = level_menu_system.current->back;
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
        if (back != 0) {
            level_menu_system.next = back;
        } else if (level_menu_system.close_locked == 0) {
            return -1;
        }
#else
        if (back != 0) {
            level_menu_system.next = back;
            return 0;
        }
        if (level_menu_system.close_locked == 0) {
            return -1;
        }
#endif
    }
    return 0;
}
/* Not functions: the end of the one before them. */
INCLUDE_ASM("asm/overlays", func_L00_00278904);
INCLUDE_ASM("asm/overlays", func_L00_00278930);
INCLUDE_ASM("asm/overlays", func_L00_0027895C);

/* A page with this grid of items opens. If the grid is hidden now, the focus goes to the first grid above it that is
   not. */
int Menu_SkipFilteredEntries(MenuScreen *screen, int focus_only) {
    int hidden = 0;
    int moved = 0;

    if (focus_only != 0) {
        return 0;
    }
    {
        MenuSystem *menu = &level_menu_system;
        if (menu->head_is_locked != 0 && (screen->data.grid.flags & GRID_OF_HEAD)) {
            hidden = 1;
        }
        if (menu->clank_is_away != 0 && (screen->data.grid.flags & GRID_NEEDS_CLANK)) {
            hidden = 1;
        }
    }
    while (hidden) {
        MenuSystem *menu = &level_menu_system;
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
        MenuSystem *menu = &level_menu_system;
        menu->current->pending_focus = screen;
    }
    return 0;
}
/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L00_0027A3AC);
extern int memory_card_save_requests;
extern int map_menu_state_target_level;
extern int g_current_level_index MACRO_ADDR;
extern int memcard_last_save_level MACRO_ADDR;
extern int level_loop_exit_requested MACRO_ADDR;

/* The answers to a question with yes and no: Circle is yes. In Japan Cross is yes as well. */
#ifdef VERSION_JP
#define PAD_YES (PAD_CIRCLE | PAD_CROSS)
#else
#define PAD_YES PAD_CIRCLE
#endif

/* The buttons of the question to quit the game: Circle quits to the title screen, Triangle goes to the page before.
   Start, Select and R3 always close the menu, also where Menu_CheckPageInput does not (close_locked), and it does not
   look whether the screen has the focus. In the US and in PAL v1.00 Circle also counts in the frame in which Triangle
   goes back. */
int answer_quit_question(MenuScreen *screen) {
    unsigned int pressed = g_controller_state.pressed_unmasked;
    if (pressed & PAD_MENU_CLOSE) {
        if (screen->data.list.flags & LIST_CHOOSES_PLANET)
            map_menu_state_target_level = g_current_level_index;
        return -1;
    }
    if (pressed & PAD_TRIANGLE) {
        MenuPage *back;
        if (screen->data.list.flags & LIST_CHOOSES_PLANET)
            map_menu_state_target_level = g_current_level_index;
        back = level_menu_system.current->back;
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
        if (back) {
            level_menu_system.next = back;
        } else if (!level_menu_system.close_locked)
            return -1;
#else
        if (back) {
            level_menu_system.next = back;
            return 0;
        }
        if (!level_menu_system.close_locked)
            return -1;
#endif
    }
    if (g_controller_state.pressed_unmasked & PAD_YES) {
        memory_card_save_requests = 0;
        memcard_last_save_level = -1;
        level_loop_exit_requested = 1;
        skip_frame = 1;
    }
    return 0;
}
/* Not functions: the end of the one before them. */
INCLUDE_ASM("asm/overlays", func_L00_0027D454);
INCLUDE_ASM("asm/overlays", func_L00_0027D464);
extern int mode_freeze_state MACRO_ADDR;

/* The buttons of a question about the memory card: Circle is yes, Triangle no. Both go to the page before. Without a
   save on the card it goes back at once. */
int answer_card_question(void) {
    int state = mode_freeze_state;
    unsigned int pressed;

    if (state != CARD_MENU_HAS_SAVE && state != CARD_MENU_READY) {
        level_menu_system.next = level_menu_system.current->back;
        return 0;
    }
    pressed = (unsigned int)g_controller_state.pressed;
    if (pressed & PAD_YES) {
        level_menu_system.question = MENU_ASK_OVERWRITE;
        level_menu_system.next = level_menu_system.current->back;
        level_menu_system.current->confirmed = 1;
    } else if (pressed & PAD_TRIANGLE) {
        level_menu_system.next = level_menu_system.current->back;
        level_menu_system.current->confirmed = 0;
    }
    return 0;
}

/* As answer_card_question, for a question that does not depend on the memory card. */
int answer_menu_question(void) {
    int pressed = g_controller_state.pressed;
    if (pressed & PAD_YES) {
        MenuSystem *menu = &level_menu_system;
        MenuPage *page;
        menu->question = MENU_ASK_OVERWRITE;
        page = menu->current;
        menu->next = page->back;
        page->confirmed = 1;
    } else if (pressed & PAD_TRIANGLE) {
        MenuSystem *menu = &level_menu_system;
        MenuPage *page = menu->current;
        menu->next = page->back;
        page->confirmed = 0;
    }
    return 0;
}

extern short unlock_code_input[];
extern unsigned char unlock_code_key_table[];
extern int unlock_code_input_count SDATA(unlock_code_input_count);

#define UNLOCK_CODE_LENGTH 20

/* What a code gives, by its number. The table of keys is read from the third row on, so row n is code n - 2. */
#define FIRST_CODE_ROW 2
#define CODE_ROWS_END 147 /* 145 codes are tried, but only 91 of them do something */
#define CODE_ITEMS 37 /* 0 to 36: ITEM_... */
#define CODE_PLANETS 18 /* 37 to 54: the planets 1 to 18 */
#define FIRST_SPECIAL_ITEM_CODE (CODE_ITEMS + CODE_PLANETS)
#define CODE_SPECIAL_ITEMS 6
#define FIRST_SKILL_POINT_CODE (FIRST_SPECIAL_ITEM_CODE + CODE_SPECIAL_ITEMS)
#define CODE_SKILL_POINTS 30

/* The keys as they are in unlock_code_key_table. */
enum CodeKey { KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_SQUARE, KEY_CIRCLE };

/* The secret codes: hold exactly L1 and R2 and press 20 directions, Squares or Circles. The codes are not in the game
   as a list; each is worked out from a table of 256 keys. Letting go of L1 or R2 starts again. */
void process_unlock_code_input(void) {
    PadDwords *pad = (PadDwords *)&g_controller_state;
    int rows_end_on_stack, rows_end;
    int planet, special, skill_point;
    int pressed, key, count, j, code, row, matched;
    if ((pad->unmasked.l & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1)) == (PAD_R2 | PAD_L1)) {
        pressed = pad->unmasked.w.hi;
        if (!(pressed & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT | PAD_SQUARE | PAD_CIRCLE)))
            return;

        if (unlock_code_input_count >= UNLOCK_CODE_LENGTH)
            return;
        if (pressed & PAD_UP)
            key = KEY_UP;
        else if (pressed & PAD_DOWN)
            key = KEY_DOWN;
        else if (pressed & PAD_LEFT)
            key = KEY_LEFT;
        else if (pressed & PAD_RIGHT)
            key = KEY_RIGHT;
        else
            key = (pressed & PAD_SQUARE) ? KEY_SQUARE : KEY_CIRCLE;
        count = unlock_code_input_count;
        unlock_code_input[count++] = key;
        unlock_code_input_count = count;
        if (count != UNLOCK_CODE_LENGTH)
            return;
        code = -1;
        row = FIRST_CODE_ROW;
        /* FAKEMATCH: the number through memory; as a plain constant it is not kept in a register. */
        rows_end_on_stack = CODE_ROWS_END;
        rows_end = *(int *)&rows_end_on_stack;
        for (; row < rows_end; row++) {
            matched = 1;
            for (j = 0; j < UNLOCK_CODE_LENGTH; j++) {
                if (unlock_code_input[j] != unlock_code_key_table[(j * row + row) & 255]) {
                    matched = 0;
                    break;
                }
            }
            if (matched) {
                code = row - FIRST_CODE_ROW;
                break;
            }
        }
        if (code == -1)
            return;
        planet = code - CODE_ITEMS + 1;
        special = code - FIRST_SPECIAL_ITEM_CODE;
        skill_point = code - FIRST_SKILL_POINT_CODE;
        if (code < CODE_ITEMS) {
            item_available[code] = 1;
            items_acquired[code] = 1;
        } else if ((unsigned)(code - CODE_ITEMS) < CODE_PLANETS) {
            unlock_planet(planet);
        } else if ((unsigned)special < CODE_SPECIAL_ITEMS) {
            u8 *items = gSpecialItems;
            items[special] = 1;
        } else if ((unsigned)skill_point < CODE_SKILL_POINTS) {
            u8 *done = gSkillPoints + skill_point;
            if (!*done) {
                *done = 1;
                Moby_PlayCommonSound(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
    } else {
        unlock_code_input_count = 0;
    }
}

/* The variables of the moby that shows an item, or Ratchet, on a screen of the menu. */
typedef struct {
    MenuScreen *screen;
    int unk_04; /* 0x04 only set to 0, as the next one */
    int unk_08; /* 0x08 only set to 0 */
} PreviewMobyVars;

/* MenuItemPreviewData.state when there is no moby or no memory for it. */
#define PREVIEW_FAILED 3

/* Where the moby stands, from the camera: this far in front of it, and lower. */
#define PREVIEW_DISTANCE 2.2f
#define PREVIEW_HEIGHT -1.6f

/* A screen that shows a moby opens: makes the moby in front of the camera, and gets the memory for its animations. */
int enter_streamed_moby_screen(MenuScreen *screen) {
    Moby *moby;
    int buffer;
    moby = create_menu_preview_moby(MOBY_CLASS_MENU_PREVIEW);
    screen->data.preview.state = 0;
    if (moby != 0) {
        PreviewMobyVars *vars;
        CameraSystem *camera = &gCameraLvl;
        screen->data.preview.moby = moby;
        moby->flags = 0;
        moby->pos.x = camera->pos.f[0] + PREVIEW_DISTANCE;
        moby->pos.y = camera->pos.f[1] + 0.0f;
        moby->pos.z = camera->pos.f[2] + PREVIEW_HEIGHT;
        vars = (PreviewMobyVars *)moby->pvars;
        moby->update = (void *)Profile_Mark; /* an empty function */
        moby->rot.z = DEG(180); /* it looks at the player */
        vars->screen = screen;
        vars->unk_04 = 0;
        vars->unk_08 = 0;
    } else {
        screen->data.preview.state = PREVIEW_FAILED;
    }
    buffer = acquire_menu_stream_buffer(1);
    screen->data.raw.stream_buffer = buffer;
    if (buffer == 0) {
        screen->data.preview.state = PREVIEW_FAILED;
    }
    return 0;
}

extern MenuStreamBuffer stream_slots[];

/* Gives the size of one of the five buffers, -1 if this address is not one of them. */
int StreamSlot_GetSize(int address) {
    MenuStreamBuffer *slot = stream_slots;
    int i;
    for (i = 0; i < MENU_BUFFERS; i++, slot++) {
        if (slot->address == address) {
            int size = STREAMED_PICTURE_SIZE;
            if (slot->flags & MENU_BUFFER_BIG)
                size = STREAMED_ANIMATION_SIZE;
            return size;
        }
    }
    return -1;
}
/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L00_00284E5C);

/* Marks that the disc reads into one of the five buffers. Returns 1 if this address is not one of them. */
int StreamSlot_SetFlag4(int address) {
    int i;
    for (i = 0; i < MENU_BUFFERS; i++) {
        if (stream_slots[i].address == address) {
            stream_slots[i].flags |= MENU_BUFFER_READING;
            return 0;
        }
    }
    return 1;
}
/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L00_00284EA0);

/* Marks that the disc is done with one of the five buffers. Returns 1 if this address is not one of them. */
int StreamSlot_ClearFlag4(int address) {
    int i;
    for (i = 0; i < MENU_BUFFERS; i++) {
        if (stream_slots[i].address == address) {
            stream_slots[i].flags &= ~MENU_BUFFER_READING;
            return 0;
        }
    }
    return 1;
}

/* The copy of preview_animation_requests in the level: the animations that Ratchet plays next in the menu. */
extern int level_preview_animation_request_count MACRO_ADDR;
extern PreviewAnimationRequest level_preview_animation_requests[];

/* Adds an animation to the queue. -1 when it is full. The copy of queue_preview_animation (src/game/ui/pause.c) in the
   level: the level's copy of LoadHandGadget calls it. */
int queue_preview_animation_level(int animation, int start, int delay, int item, int item_animation,
                                  int attachment0_class, int attachment0_animation, int attachment1_class,
                                  int attachment1_animation, int attachment2_class, int attachment2_animation,
                                  int first_binding, int binding_count) {
    int count = level_preview_animation_request_count;
    PreviewAnimationRequest *request;
    if (count >= PREVIEW_REQUESTS) {
        return -1;
    }
    level_preview_animation_request_count = count + 1;
    request = &level_preview_animation_requests[count];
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
    request->state = 0; /* it waits */
    request->first_binding = first_binding;
    request->binding_count = binding_count;
    return 0;
}

extern BoltSource bolt_source_stats[][BOLT_SOURCES];

/* Which row counts the bolts that came out of this moby? A moby without one gets a free row, from the last to the
   first. -1 when all 64 rows of the level are taken, or for a moby without a save id. */
int find_or_assign_bolt_source_slot(int level, int save_id) {
    int row = -1;

    if (save_id >= 0) {
        save_id++;
        row = BOLT_SOURCES - 1;
        while (row >= 0 && bolt_source_stats[level][row].save_id != save_id &&
               bolt_source_stats[level][row].save_id != 0) {
            row--;
        }
        if (row >= 0) {
            bolt_source_stats[level][row].save_id = save_id;
        }
    }
    return row;
}

extern MobyStates current_moby_states;
/* The same memory as checkpoint_level_state.mobys. */
#if defined(VERSION_PAL_V1)
extern MobyStates checkpoint_moby_states __asm__("D_E1_L00_001BB280");
#elif defined(VERSION_JP)
extern MobyStates checkpoint_moby_states __asm__("D_J_L00_001BB410");
#else
extern MobyStates checkpoint_moby_states;
#endif
extern unsigned char saved_mission_state[][16] NOT_SDA;
extern int level_moby_killed[][64] NOT_SDA;
extern CheckpointState checkpoint_level_state;

#define SAVE_IDS 2047 /* the bytes of MobyStates.killed */

/* Makes this the place where the hero comes back after they die. Everything that was killed or collected until now
   stays gone, except what belongs to a mission that is not done; the save gets it too. The sound and the music are kept
   as well.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_state_00284e50.c, FUN_L00_00284e50. */
void set_checkpoint(void *pos, void *rot) {
    unsigned char *killed;
    int i;
    int level;
    CheckpointState *state;

    /* The kept bytes of the mobys: the count and 64 entries of 16 bytes. */
    copy_memory_by_alignment((int)&checkpoint_moby_states, &current_moby_states, 1028);
    level = g_current_level_index;
    for (killed = current_moby_states.killed, i = 0; i < SAVE_IDS; i++, killed++) {
        int how = *killed;
        if ((unsigned char)how == 0)
            continue;
        if ((unsigned char)how != 1 && saved_mission_state[level][(unsigned char)how - 2] != MISSION_DONE)
            continue;
        checkpoint_moby_states.killed[i] = how;
        level_moby_killed[level][i >> 5] |= 1 << (i & 31);
        session_moby_killed[i >> 5] |= 1 << (i & 31);
    }
    state = &checkpoint_level_state;
    state->valid = 1;
    qcopy(&state->hero_position, pos);
    qcopy(&state->hero_rot, rot);
    {
        Hero *hero = &g_hero;
        SoundVoices *voices = &voice_pool;
        struct MusicStreamState *music = &cd_read_state;
        Moby *moby = hero->moby;
        signed char requested_track = music->requested_track;

        state->hero_light[0] = ((int *)&moby->light)[0];
        state->hero_light[1] = ((int *)&moby->light)[1];
        state->hero_ambient_color = moby->ambient_color;
        state->vehicle_mode = hero->vehicle_mode;
        state->hero_moby = (int)moby;
        state->vehicle_start_state = hero->vehicle_start_state;
        state->reverb_depth = voices->reverb_depth;
        state->reverb_type = voices->reverb_type;
        state->reverb_delay = voices->reverb_delay;
        state->reverb_feedback = voices->reverb_feedback;
        if (requested_track != -1) {
            state->music_track = requested_track;
        } else {
            state->music_track = music->primary.track;
        }
    }
}
extern CheckpointState current_level_state NOT_SDA;
extern Moby *moby_array_start MACRO_ADDR;
extern Moby *level_mobys_end MACRO_ADDR;

extern void raise_kernel_trap(void);

#define CHECKPOINT_SIZE ((sizeof(CheckpointState) + 15) & ~15)

extern void euler_rotation_basis(void *, void *);

/* Calls restore_moby_state_entries with checkpoint_moby_states. In the list of functions it is one with
   register_audio_stream_callback of the main program, which has the same bytes but for the addresses. */
#define restore_checkpoint_mobys register_audio_stream_callback

/* Starts the level at the checkpoint: puts the hero there, with the same light, sound and music, and lets them be Clank
   or giant Clank again. The mobys get back what they keep after a death. Without a checkpoint it forgets the state of
   the mobys. */
void restore_or_clear_level_state(void) {
    CheckpointState *state = &checkpoint_level_state;
    Hero *hero;
    SoundVoices *voices;
    Moby *moby;
    int mode, wanted, i;
    if (checkpoint_level_state.valid == 0) {
        FastMemSet(&current_level_state, 0, CHECKPOINT_SIZE);
        return;
    }
    copy_memory_by_alignment((int)&current_level_state, state, CHECKPOINT_SIZE);
    qcopy(&g_hero.motion.pos, &state->hero_position);
    qcopy(&g_hero.motion.rot, &state->hero_rot);
    hero = &g_hero;
    ((int *)&hero->moby->light)[0] = state->hero_light[0];
    ((int *)&hero->moby->light)[1] = state->hero_light[1];
    hero->moby->ambient_color = state->hero_ambient_color;
    voices = &voice_pool;
    voices->reverb_depth = state->reverb_depth;
    voices->reverb_type = state->reverb_type;
    voices->reverb_delay = state->reverb_delay;
    voices->reverb_feedback = state->reverb_feedback;
    ((struct MusicStreamState *)VIA_BASE(cd_read_state))->primary.track = *(unsigned short *)&state->music_track;
    voices->reverb_commands |= REVERB_SET | REVERB_AUTO;
    mode = state->vehicle_mode;
    if (mode == HERO_AS_RATCHET || mode == HERO_AS_HOLOGUISE)
        goto done;
    wanted = 0;
    switch (mode) {
        case HERO_AS_CLANK:
            wanted = MOBY_CLASS_CLANK;
            break;
        case HERO_AS_GIANT_CLANK:
            wanted = MOBY_CLASS_GIANT_CLANK;
            break;
        default:
            raise_kernel_trap();
    }
    for (i = 0; (moby = &moby_array_start[i]) < level_mobys_end; i++) {
        if (moby->oclass == wanted) {
            CheckpointState *from = &checkpoint_level_state;
            enter_hero_vehicle_mode(from->vehicle_mode, from->vehicle_start_state, moby);
            break;
        }
    }
done: {
    Hero *hero = &g_hero;
    moby_build_matrix(hero->moby);
    euler_rotation_basis(&hero->moby->rot_row0, &hero->motion.rot);
}
    init_camera_system();
    restore_checkpoint_mobys();
}

/* Gives the moby with this save id, 0 if there is none. The first argument is not used. */
Moby *find_moby_by_id(int unused, int save_id) {
    Moby *moby;
    for (moby = moby_array_start; moby != level_mobys_end; moby++) {
        if ((s16)moby->save_id == save_id)
            return moby;
    }
    return 0;
}
/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L00_002864CC);

/* KEPT: states->entries[i]; by its name the 4 bytes before the entries are added later. */
#define STATE_ENTRY(i) (((MobyStateEntry *)((int *)states + 1))[i])

/* Puts the kept bytes back in the mobys, after the level was loaded again. */
void restore_moby_state_entries(MobyStates *states) {
    int i;

    for (i = 0; i < states->count; i++) {
        Moby *moby = find_moby_by_id(STATE_ENTRY(i).oclass, STATE_ENTRY(i).save_id);
        if (moby != 0) {
            int to;
            if (STATE_ENTRY(i).in_moby == 1) {
                to = STATE_ENTRY(i).offset + (int)moby;
            } else {
                to = STATE_ENTRY(i).offset + (int)moby->pvars;
            }
            copy_memory_by_alignment(to, &STATE_ENTRY(i).value, STATE_ENTRY(i).size);
        }
    }
}
