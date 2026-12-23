/*
 * Draws a frame (draw_whole_frame), and everything around that: the view, the fog, what the camera can see, the
 * memory of the GS, the fonts, and rectangles on the screen. See docs/game/render.md.
 *
 * draw.cpp in the original source; text 0x1F0F30-0x1F7C60. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 *
 * In this file, in order:
 *   Debug texts and the debug menu: reset_draw_config
 *   Places on the screen, and what is left of the profiler: project_to_screen
 *   Starting the GS, the matrices of the view, and fog: reset_graphics
 *   What the camera can see: ParseOcclGrid
 *   The view, and the memory of the GS: InitViewContext
 *   The whole frame: draw_whole_frame
 *   Textures of the effects: get_hud_state
 *   Lists of draw callbacks: AddDrawCallback
 *   Spots of light: draw_light_quads
 *   Fades, subtitles and colours over the whole screen: FadeToBlack
 *   Rectangles and pictures: DrawRectOverlay_FiiiiUl
 *   Fonts: enable_font_color_codes
 *   Getting ready to draw: queue_framebuffer_upload
 */
#include "common.h"
#include "ee_timer.h"
#include "structs/data/game_render_draw.h"
#include "structs/camera.h"
#include "structs/hero.h"
#include "structs/vector.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "core/gs/vif1_gif_reset.h"
#include "core/cdvd/read.h"
#include "core/gs/dma_and_sync_v.h"
#include "game/render/framebuf.h"
#include "game/render/tfragfunc.h"
#include "game/render/vuchain.h"
#include "core/kernel/kprintf.h"
#include "data/executable.h"
#include "structs/level_records.h"
#include "structs/pad.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/math/fastfunc.h"
#include "game/ui/hud.h"
#include "game/ui/help.h"
#include "core/libc/sprintf.h"
#include "core/gs/put_draw_env.h"
#include "core/gs/def_load_image.h"
#include "core/gs/load_image.h"
#include "core/gs/gparam.h"
#include "game/render/tiefunc.h"
#include "game/system/update.h"
#include "game/render/shrubfunc.h"
#include "game/ui/transition.h"
#include "game/render/effects.h"
#include "game/render/drawquad.h"
#include "structs/hud.h"
#include "structs/gs.h"
#include "structs/gs_packet.h"
#include "structs/sky.h"
#include "enums/file_flags.h"
#include "enums/game_mode.h"
#include "structs/cutscene.h"
#include "structs/debug_menu.h"
#include "structs/display.h"
#include "structs/draw.h"
#include "structs/font_window.h"
#include "structs/item_def.h"
#include "structs/view.h"
#include "structs/world_quad.h"
#include "enums/occlusion.h"
#include "structs/screen_tint.h"
#include "structs/debug_text.h"

/* ---- Debug texts and the debug menu ---- */

/* Turns on all switches of draw_config. */
void reset_draw_config(void) {
    int *p = draw_config;
    int val = 1;
    int i = DRAW_CONFIG_COUNT - 1;
    p = (int *)((char *)p + (DRAW_CONFIG_COUNT - 1) * sizeof(int)); /* KEPT: &draw_config[19] */
    for (; i >= 0; i--, p--) {
        *p = val;
    }
}

LINKER_REMNANT("asm/remnants/text", func_001F0F70);

extern DebugText font_text_slots[];
extern char *font_text_cursor SDATA(font_text_cursor);
extern int font_text_slot_index SDATA(font_text_slot_index);
extern char font_text_format[];

/* Keeps a copy of a text to draw it at the end of the frame. KEPT: font_text_slots[n] each time; a pointer to the row
   changes the code. */
void print_debug_text(int x, int y, int color, char *str) {
    int n = font_text_slot_index;

    font_text_slots[n].x = x;
    font_text_slots[n].y = y;
    font_text_slots[n].color = color;
    font_text_slots[n].text = font_text_cursor;
    font_text_slot_index = n + 1;
    font_text_cursor += sprintf(font_text_cursor, font_text_format, str) + 1;
}

LINKER_REMNANT("asm/remnants/text", func_001F0FF0);

extern int font_char_widths[];

/* As print_debug_text, with the middle of the text at x. Returns where it starts. Characters that the font does not
   have count as an '@': its number here is 32, the code of a space (assumed: a mistake). */
int print_debug_text_centered(int x, int y, int color, char *str) {
    int w = 0;
    unsigned char *p = (unsigned char *)str;

    while (*p != 0) {
        unsigned char ch = *p++ - ' ';
        int idx = ch;
        if (ch >= 96) {
            idx = 32;
        }
        w += font_char_widths[idx];
    }
    x -= w >> 1;
    print_debug_text(x, y, color, str);
    return x;
}

__asm__(".section .text\n\tnop\n");

LINKER_REMNANT("asm/remnants/text", func_001F1088);

LINKER_REMNANT("asm/remnants/text", func_001F10A0);

extern PadState g_controller_state;
extern DebugMenu debug_menu_state;
extern CameraSystem gCamera;

extern Hero g_hero;

extern FogPreset level_fog MACRO_ADDR;
extern unsigned char fog_color_green[] MACRO_ADDR;
extern unsigned char fog_color_blue[] MACRO_ADDR;
extern float fog_near_distance MACRO_ADDR;
extern float fog_far_distance MACRO_ADDR;
extern float fog_near_intensity MACRO_ADDR;
extern float fog_far_intensity MACRO_ADDR;

extern VendorItemPrice vendor_item_prices[];

extern ItemDef item_info_table[];
extern DebugRows render_debug_menu_row_counts;

extern ViewParams view_context;
extern int g_game_mode MACRO_ADDR;
extern int part_clip_dist MACRO_ADDR;
extern char *camera_visibility_grid MACRO_ADDR;
extern DisplayBuffers fs_aa_buffer;
extern float tfrag_draw_distance MACRO_ADDR;
extern float tie_draw_distance MACRO_ADDR;
extern float occl_fog_density_set MACRO_ADDR;
extern int occl_fog_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern unsigned char saved_mission_state[];
extern unsigned char debug_mission_state_mirror[] MACRO_ADDR;
extern unsigned char debug_weapon_item_ids[16] SDATA(debug_weapon_item_ids);
extern int weapon_ammo_counts[];
extern int gBolts MACRO_ADDR;
extern unsigned char gold_weapon_purchased[];
extern int camera_sample_point_count MACRO_ADDR;
extern float *camera_sample_points;
extern char camera_sample_path_suffix[];
extern char camera_sample_bin_name[];
extern char camera_sample_dir[];
extern char camera_sample_text_name[];
extern char camera_sample_line_format[];
extern char camera_sample_start_format[];

#define DEBUG_SCENE_COUNT 36
#define DEBUG_SEGMENT_COUNT 16

extern void UpdateViewContext(void);
extern void UpdateFog(void);

extern int sceOpen(char *, int);

extern int sceClose(int);

/* The debug menu of the main program: up, down, left and right choose a row, the other buttons change it. Select or
   R3 closes it. The levels have their own copy (update_debug_menu). */
void update_render_debug_menu(void) {
    DebugRows counts;

    ((int (*)(void))sound_update)();
    if (g_controller_state.pressed & (PAD_SELECT | PAD_R3)) {
        g_game_mode = debug_menu_state.next_mode;
        SetBackgroundColor(view_context.background[0], view_context.background[1], view_context.background[2]);
        debug_menu_state.start_saved = 'n';
        debug_menu_state.sample_saved = 'n';
        debug_menu_state.camera_cell[0] = (int)gCamera.pos.f[0] >> 2;
        debug_menu_state.camera_cell[1] = (int)gCamera.pos.f[1] >> 2;
        debug_menu_state.camera_cell[2] = (int)gCamera.pos.f[2] >> 2;
        return;
    } else {
        /* Moves the choice. Three columns are above the other three: left and right stay in their row of columns, up
           and down go on in the column above or below at the end of one. */
        counts = render_debug_menu_row_counts;

        if (g_controller_state.pressed & PAD_RIGHT) {
            int p = ++debug_menu_state.column;
            if (p == 3) {
                debug_menu_state.column = 0;
            } else if (p == 6) {
                debug_menu_state.column = 3;
            }
        } else if (g_controller_state.pressed & PAD_LEFT) {
            int p = --debug_menu_state.column;
            if (p < 0) {
                debug_menu_state.column = 2;
            } else if (p == 2) {
                debug_menu_state.column = 5;
            }
        }

        if ((g_controller_state.pressed & PAD_UP) && --debug_menu_state.row < 0) {
            if (debug_menu_state.column >= 3) {
                debug_menu_state.column = (debug_menu_state.column + 3) % 6;
            }
            debug_menu_state.row = counts.rows[debug_menu_state.column] - 1;
        } else if (g_controller_state.pressed & PAD_DOWN) {
            if (++debug_menu_state.row >= counts.rows[debug_menu_state.column]) {
                if (debug_menu_state.column < 3) {
                    debug_menu_state.column = (debug_menu_state.column + 9) % 6;
                }
                debug_menu_state.row = 0;
            }
        }

        if (debug_menu_state.row >= counts.rows[debug_menu_state.column]) {
            debug_menu_state.row = counts.rows[debug_menu_state.column] - 1;
        }
    }

    switch (debug_menu_state.column) {
        /* Cross turns one part of the update on or off. The row that runs single steps turns all others off, and on
           again. */
        case DEBUG_COLUMN_UPDATE:
            if (g_controller_state.pressed & PAD_CROSS) {
                int bit = 1 << debug_menu_state.row;
                debug_menu_state.run_flags ^= bit;
                if (bit == DEBUG_RUN_STEPS) {
                    if (debug_menu_state.run_flags & DEBUG_RUN_STEPS) {
                        debug_menu_state.run_flags = bit;
                    } else {
                        debug_menu_state.run_flags = DEBUG_RUN_ALL;
                    }
                }
            }
            break;
        /* Cross and Triangle go through the values of the row. */
        case DEBUG_COLUMN_MODE:
            switch (debug_menu_state.row) {
                case DEBUG_MODE_CONTROL:
                    if (g_controller_state.pressed & (PAD_TRIANGLE | PAD_CROSS)) {
                        if (g_controller_state.pressed & PAD_CROSS) {
                            if (++debug_menu_state.control >= DEBUG_CONTROL_COUNT) {
                                debug_menu_state.control = 0;
                            }
                        }
                        if (g_controller_state.pressed & PAD_TRIANGLE) {
                            if (--debug_menu_state.control < 0) {
                                debug_menu_state.control = DEBUG_CONTROL_COUNT - 1;
                            }
                        }
                        /* Who the controller moves decides what else goes on. */
                        switch (debug_menu_state.control) {
                            case DEBUG_CONTROL_HERO:
                                debug_menu_state.run_flags = DEBUG_RUN_ALL;
                                break;
                            case DEBUG_CONTROL_CAMERA:
                                debug_menu_state.run_flags = 0;
                                break;
                            case DEBUG_CONTROL_CAMERA_WITH_HERO: {
                                float v[4];
                                debug_menu_state.run_flags = 0;
                                FastVecSub(v, g_hero.motion.pos.f, gCamera.pos.f);
                                debug_menu_state.hero_distance = vector_length_xy(v);
                                debug_menu_state.hero_angle = FastSubRots(fast_arc_tan(v[0], v[1]), gCamera.rot.f[2]);
                                debug_menu_state.hero_height = g_hero.motion.pos.f[2] - gCamera.pos.f[2];
                                debug_menu_state.hero_yaw = FastSubRots(g_hero.motion.rot.f[2], gCamera.rot.f[2]);
                                break;
                            }
                            case DEBUG_CONTROL_CAMERA_LIVE:
                                debug_menu_state.run_flags = DEBUG_RUN_MOBYS | DEBUG_RUN_PARTS;
                                break;
                        }
                    }
                    break;
                case DEBUG_MODE_PROFILER:
                    if (g_controller_state.pressed & PAD_CROSS) {
                        if (++debug_menu_state.profiler_mode >= DEBUG_PROFILER_MODES) {
                            debug_menu_state.profiler_mode = 0;
                        }
                    }
                    if (g_controller_state.pressed & PAD_TRIANGLE) {
                        if (--debug_menu_state.profiler_mode < 0) {
                            debug_menu_state.profiler_mode = DEBUG_PROFILER_MODES - 1;
                        }
                    }
                    break;
                case DEBUG_MODE_OCCLUSION:
                    if (camera_visibility_grid == 0) {
                        debug_menu_state.occlusion_mode = 0;
                        break;
                    }
                    if (g_controller_state.pressed & PAD_CROSS) {
                        if (++debug_menu_state.occlusion_mode >= DEBUG_OCCLUSION_MODES) {
                            debug_menu_state.occlusion_mode = 0;
                        }
                    }
                    if (g_controller_state.pressed & PAD_TRIANGLE) {
                        if (--debug_menu_state.occlusion_mode < 0) {
                            debug_menu_state.occlusion_mode = DEBUG_OCCLUSION_MODES - 1;
                        }
                    }
                    break;
                case DEBUG_MODE_BOOKMARK:
                    if (g_controller_state.pressed & (PAD_TRIANGLE | PAD_CROSS)) {
                        debug_menu_state.no_bookmark = !debug_menu_state.no_bookmark;
                    }
                    break;
                case DEBUG_MODE_INVINCIBLE:
                    if (g_controller_state.pressed & (PAD_TRIANGLE | PAD_CROSS)) {
                        debug_menu_state.invincible = !debug_menu_state.invincible;
                    }
                    break;
                /* Draws only what is near, or as far as usual. */
                case DEBUG_MODE_DRAW_DISTANCE:
                    if (g_controller_state.pressed & (PAD_TRIANGLE | PAD_CROSS)) {
                        if ((debug_menu_state.draw_near = !debug_menu_state.draw_near) != 0) {
                            tfrag_draw_distance = 65536.0f;
                            tie_draw_distance = 64.0f;
                            occl_fog_density_set = 40.0f;
                            occl_fog_count = 64;
                            part_clip_dist = 262144;
                        } else {
                            tfrag_draw_distance = 512000.0f;
                            tie_draw_distance = 720.0f;
                            occl_fog_density_set = 500.0f;
                            occl_fog_count = 500;
                            part_clip_dist = 2048000;
                        }
                    }
                    break;
                case DEBUG_MODE_COLLISION:
                    if (g_controller_state.pressed & PAD_CROSS) {
                        if (++debug_menu_state.collision_mode >= DEBUG_COLLISION_MODES) {
                            debug_menu_state.collision_mode = 0;
                        }
                    }
                    if (g_controller_state.pressed & PAD_TRIANGLE) {
                        if (--debug_menu_state.collision_mode < 0) {
                            debug_menu_state.collision_mode = DEBUG_COLLISION_MODES - 1;
                        }
                    }
                    break;
                case DEBUG_MODE_TELEVISION:
                    if (g_controller_state.pressed & (PAD_TRIANGLE | PAD_CROSS)) {
                        debug_menu_state.television_mode = !debug_menu_state.television_mode;
                    }
                    break;
                /* A picture of a quarter of the width and the height, or the whole one. */
                case DEBUG_MODE_SCREEN:
                    if (g_controller_state.pressed & (PAD_TRIANGLE | PAD_CROSS)) {
                        if ((debug_menu_state.small_screen = !debug_menu_state.small_screen) != 0) {
                            ViewParams *view = &view_context;
                            view->half_width = IntToFloat(fs_aa_buffer.display_width) * 0.125f;
                            view->half_height = IntToFloat(fs_aa_buffer.display_height) * 0.125f;
                        } else {
                            ViewParams *view = &view_context;
                            view->half_width = IntToFloat(fs_aa_buffer.display_width) * 0.5f;
                            view->half_height = IntToFloat(fs_aa_buffer.display_height) * 0.5f;
                        }
                        {
                            ViewParams *view = &view_context;
                            view->half_width_4 = view->half_width * 4.0f;
                            view->half_height_4 = view->half_height * 4.0f;
                        }
                        UpdateViewContext();
                    }
                    break;
                /* The scene that starts when the menu closes, or none. */
                case DEBUG_MODE_SCENE:
                    if (g_controller_state.pressed & (PAD_TRIANGLE | PAD_CROSS)) {
                        if (g_controller_state.pressed & PAD_CROSS) {
                            debug_menu_state.scene++;
                            while (debug_menu_state.scene == DEBUG_SCENE_COUNT) {
                                debug_menu_state.scene = -1;
                            }
                        } else {
                            debug_menu_state.scene--;
                            while (debug_menu_state.scene < -1) {
                                debug_menu_state.scene = DEBUG_SCENE_COUNT - 1;
                            }
                        }
                    }
                    if (debug_menu_state.scene >= 0) {
                        debug_menu_state.next_mode = GAME_MODE_CUTSCENE;
                    } else {
                        debug_menu_state.next_mode = GAME_MODE_PLAY;
                    }
                    break;
                /* Chooses a mission. Circle marks it as done, or as not done. */
                case DEBUG_MODE_SEGMENT:
                    if (g_controller_state.pressed & (PAD_TRIANGLE | PAD_CROSS)) {
                        if (g_controller_state.pressed & PAD_CROSS) {
                            debug_menu_state.segment++;
                            while (debug_menu_state.segment == DEBUG_SEGMENT_COUNT) {
                                debug_menu_state.segment = 0;
                            }
                        } else {
                            debug_menu_state.segment--;
                            while (debug_menu_state.segment < 0) {
                                debug_menu_state.segment = DEBUG_SEGMENT_COUNT - 1;
                            }
                        }
                    } else if (g_controller_state.pressed & PAD_CIRCLE) {
                        int i = debug_menu_state.segment;
                        unsigned char *e = &saved_mission_state[i + g_current_level_index * DEBUG_SEGMENT_COUNT];
                        *e = (*e == 0) ? 255 : 0;
                        debug_mission_state_mirror[i] = *e;
                    }
                    break;
            }
            break;
        /* Cross turns one part of the picture on or off. */
        case DEBUG_COLUMN_DRAW:
            if (g_controller_state.pressed & PAD_CROSS) {
                debug_menu_state.draw_flags ^= 1 << debug_menu_state.row;
            }
            break;
        /* The ammo of the weapon in this row, or the bolts below them. Cross adds and Circle takes away: 1, 60 with
           R1, 600 with R2. */
        case DEBUG_COLUMN_AMMO: {
            int limit = 999999;
            int *value;
            if (debug_menu_state.row < 13) {
                unsigned char k = debug_weapon_item_ids[debug_menu_state.row];
                limit = vendor_item_prices[k].max_ammo;
                value = &weapon_ammo_counts[k];
            } else {
                value = &gBolts;
            }
            if (g_controller_state.held & PAD_R1) {
                if (g_controller_state.pressed & PAD_CROSS) {
                    *value += 60;
                }
                if (g_controller_state.pressed & PAD_CIRCLE) {
                    if (*value > 60) {
                        *value -= 60;
                    } else {
                        *value = 0;
                    }
                }
            } else if (g_controller_state.held & PAD_R2) {
                if (g_controller_state.pressed & PAD_CROSS) {
                    *value += 600;
                }
                if (g_controller_state.pressed & PAD_CIRCLE) {
                    if (*value > 600) {
                        *value -= 600;
                    } else {
                        *value = 0;
                    }
                }
            } else {
                if (g_controller_state.pressed & PAD_CROSS) {
                    *value += 1;
                }
                if (g_controller_state.pressed & PAD_CIRCLE) {
                    if (*value > 0) {
                        *value -= 1;
                    }
                }
            }
            if (*value > limit) {
                *value = limit;
            }
            /* Triangle and Square change how many gold ones of the weapon there are. */
            if (g_controller_state.pressed & PAD_TRIANGLE) {
                gold_weapon_purchased[debug_weapon_item_ids[debug_menu_state.row]]++;
            }
            if (g_controller_state.pressed & PAD_SQUARE) {
                gold_weapon_purchased[debug_weapon_item_ids[debug_menu_state.row]]--;
            }
            {
                unsigned char k = debug_weapon_item_ids[debug_menu_state.row];
                unsigned char *c = &gold_weapon_purchased[k];
                ItemDef *g = &item_info_table[k];
                if (g->max_gold < *c) {
                    *c = g->max_gold;
                }
            }
            return;
        }
        /* Cross and Triangle change the value while they are held, R1 and L1 once each time. */
        case DEBUG_COLUMN_FOG:
            if (debug_menu_state.row == DEBUG_FOG_NEAR_DISTANCE) {
                if ((g_controller_state.held & PAD_CROSS) || (g_controller_state.pressed & PAD_R1)) {
                    fog_near_distance += 1024.0f;
                }
                if ((g_controller_state.held & PAD_TRIANGLE) || (g_controller_state.pressed & PAD_L1)) {
                    fog_near_distance -= 1024.0f;
                }
                if (fog_near_distance > fog_far_distance) {
                    fog_near_distance = fog_far_distance;
                } else if (fog_near_distance < 0.0f) {
                    fog_near_distance = 0.0f;
                }
            }
            if (debug_menu_state.row == DEBUG_FOG_FAR_DISTANCE) {
                if ((g_controller_state.held & PAD_CROSS) || (g_controller_state.pressed & PAD_R1)) {
                    fog_far_distance += 1024.0f;
                }
                if ((g_controller_state.held & PAD_TRIANGLE) || (g_controller_state.pressed & PAD_L1)) {
                    fog_far_distance -= 1024.0f;
                }
                if (524288.0f < fog_far_distance) {
                    fog_far_distance = 524288.0f;
                } else if (fog_far_distance < fog_near_distance) {
                    fog_far_distance = fog_near_distance;
                }
            }
            if (debug_menu_state.row == DEBUG_FOG_NEAR_INTENSITY) {
                if ((g_controller_state.held & PAD_CROSS) || (g_controller_state.pressed & PAD_R1)) {
                    fog_near_intensity -= 2.55f;
                }
                if ((g_controller_state.held & PAD_TRIANGLE) || (g_controller_state.pressed & PAD_L1)) {
                    fog_near_intensity += 2.55f;
                }
                if (255.0f < fog_near_intensity) {
                    fog_near_intensity = 255.0f;
                } else if (fog_near_intensity < 0.0f) {
                    fog_near_intensity = 0.0f;
                }
            }
            if (debug_menu_state.row == DEBUG_FOG_FAR_INTENSITY) {
                if ((g_controller_state.held & PAD_CROSS) || (g_controller_state.pressed & PAD_R1)) {
                    fog_far_intensity -= 2.55f;
                }
                if ((g_controller_state.held & PAD_TRIANGLE) || (g_controller_state.pressed & PAD_L1)) {
                    fog_far_intensity += 2.55f;
                }
                if (255.0f < fog_far_intensity) {
                    fog_far_intensity = 255.0f;
                } else if (fog_far_intensity < 0.0f) {
                    fog_far_intensity = 0.0f;
                }
            }
            if (debug_menu_state.row == DEBUG_FOG_RED) {
                if (level_fog.r < 255 &&
                    ((g_controller_state.held & PAD_CROSS) || (g_controller_state.pressed & PAD_R1))) {
                    level_fog.r++;
                }
                if (level_fog.r != 0 &&
                    ((g_controller_state.held & PAD_TRIANGLE) || (g_controller_state.pressed & PAD_L1))) {
                    level_fog.r--;
                }
            }
            if (debug_menu_state.row == DEBUG_FOG_GREEN) {
                if (fog_color_green[0] < 255 &&
                    ((g_controller_state.held & PAD_CROSS) || (g_controller_state.pressed & PAD_R1))) {
                    fog_color_green[0]++;
                }
                if (fog_color_green[0] != 0 &&
                    ((g_controller_state.held & PAD_TRIANGLE) || (g_controller_state.pressed & PAD_L1))) {
                    fog_color_green[0]--;
                }
            }
            if (debug_menu_state.row == DEBUG_FOG_BLUE) {
                if (fog_color_blue[0] < 255 &&
                    ((g_controller_state.held & PAD_CROSS) || (g_controller_state.pressed & PAD_R1))) {
                    fog_color_blue[0]++;
                }
                if (fog_color_blue[0] != 0 &&
                    ((g_controller_state.held & PAD_TRIANGLE) || (g_controller_state.pressed & PAD_L1))) {
                    fog_color_blue[0]--;
                }
            }
            ((void (*)(void))UpdateFog)();
            return;
        /* Two switches and two rows that save the place of the camera to a file. */
        case DEBUG_COLUMN_MISC:
            if (debug_menu_state.row == DEBUG_MISC_BATTLE_CAMERA &&
                (g_controller_state.pressed & (PAD_TRIANGLE | PAD_CROSS))) {
                debug_menu_state.no_battle_camera = !debug_menu_state.no_battle_camera;
            }
            if (debug_menu_state.row == DEBUG_MISC_ACTUATOR &&
                (g_controller_state.pressed & (PAD_TRIANGLE | PAD_CROSS))) {
                debug_menu_state.actuator = !debug_menu_state.actuator;
            }
            /* Saves the place to a text file and to a binary one, but not when a place within 0.5 is saved already.
               Then it reads the binary one again. */
            if (debug_menu_state.row == DEBUG_MISC_SAVE_SAMPLE &&
                (g_controller_state.pressed & (PAD_TRIANGLE | PAD_CIRCLE | PAD_CROSS | PAD_SQUARE))) {
                extern char camera_sample_path_format;
                char *dir = camera_sample_dir;
                char *path_format = &camera_sample_path_format;
                int i, found;

                found = 0;
                for (i = 0; i < camera_sample_point_count; i++) {
                    float *p = camera_sample_points + i;
                    if (p[0] < gCamera.pos.f[0] + 0.5f && gCamera.pos.f[0] - 0.5f < p[0] &&
                        p[1] < gCamera.pos.f[1] + 0.5f && gCamera.pos.f[1] - 0.5f < p[1] &&
                        p[2] < gCamera.pos.f[2] + 0.5f && gCamera.pos.f[2] - 0.5f < p[2]) {
                        found = 1;
                        break;
                    }
                }
                if (found) {
                    return;
                }
                {
                    char path[64];
                    char line[48];
                    float *samples;
                    int fd, size;

                    sprintf(path, path_format, dir, g_current_level_index, camera_sample_text_name,
                            camera_sample_path_suffix);
                    sprintf(line, camera_sample_line_format, float_to_double(gCamera.pos.f[0]),
                            float_to_double(gCamera.pos.f[1]), float_to_double(gCamera.pos.f[2]));
                    fd = sceOpen(path, FILE_READ | FILE_WRITE | FILE_APPEND | FILE_CREATE);
                    if (fd >= 0) {
                        sceLseek(fd, 0, FILE_FROM_END);
                        sceWrite(fd, line, libc_strlen(line));
                        sceClose(fd);
                        debug_menu_state.sample_saved = 'y';
                    }
                    samples = camera_sample_points;
                    sprintf(path, path_format, dir, g_current_level_index, camera_sample_bin_name,
                            camera_sample_path_suffix);
                    fd = sceOpen(path, FILE_READ | FILE_WRITE | FILE_APPEND | FILE_CREATE);
                    if (fd >= 0) {
                        sceLseek(fd, 0, FILE_FROM_END);
                        sceWrite(fd, &gCamera.pos.f[0], 4);
                        sceWrite(fd, &gCamera.pos.f[1], 4);
                        sceWrite(fd, &gCamera.pos.f[2], 4);
                        sceLseek(fd, 0, FILE_FROM_START);
                        size = sceLseek(fd, 0, FILE_FROM_END);
                        if (size <= 1048576) {
                            sceLseek(fd, 0, FILE_FROM_START);
                            sceRead(fd, samples, size);
                            camera_sample_point_count = size / 12;
                        } else {
                            camera_sample_point_count = 0;
                        }
                        sceClose(fd);
                    }
                }
            }
            /* Saves the place as the start. */
            if (debug_menu_state.row == DEBUG_MISC_SAVE_START &&
                (g_controller_state.pressed & (PAD_TRIANGLE | PAD_CIRCLE | PAD_CROSS | PAD_SQUARE))) {
                /* KEPT: char and char[] are addressed differently at -G2. */
                extern char camera_sample_path_format[];
                char path[64];
                char line[64];
                int fd;

                sprintf(path, camera_sample_path_format, camera_sample_dir, g_current_level_index,
                        camera_sample_text_name, camera_sample_path_suffix);
                sprintf(line, camera_sample_start_format, float_to_double(gCamera.pos.f[0]),
                        float_to_double(gCamera.pos.f[1]), float_to_double(gCamera.pos.f[2]));
                fd = sceOpen(path, FILE_READ | FILE_WRITE | FILE_APPEND | FILE_CREATE);
                if (fd >= 0) {
                    sceLseek(fd, 0, FILE_FROM_END);
                    sceWrite(fd, line, libc_strlen(line));
                    sceClose(fd);
                    debug_menu_state.start_saved = 'y';
                }
            }
            break;
    }
}

LINKER_REMNANT("asm/remnants/text", func_001F2410);

/* ---- Places on the screen, and what is left of the profiler ---- */

extern float screen_projection_focal;

/* Where a place in the level is on the screen: x and y in 1/16 of a pixel, z how far it is. */
void project_to_screen(Vec3f *screen, float *place) {
    float translation[4][4];
    float view[4][4];
    float scaled[4];
    float result[4];
    float scale;

    set_identity_matrix(translation);
    translation[3][0] = -gCamera.pos.f[0] * 1024.0f;
    translation[3][1] = -gCamera.pos.f[1] * 1024.0f;
    translation[3][2] = -gCamera.pos.f[2] * 1024.0f;
    multiply_matrix(view, gCamera.view_matrix, translation);

    FastVecScale(scaled, place, 1024.0f);
    scaled[3] = 1.0f;
    transform_vector(result, scaled, view);

    scale = screen_projection_focal / result[3];
    screen->z = result[2] * (1.0f / 1024.0f);
    result[0] = result[0] * scale + 2048.0f;
    screen->x = result[0] * 16.0f;
    result[1] = result[1] * scale + 2048.0f;
    screen->y = result[1] * 16.0f;
}

LINKER_REMNANT("asm/remnants/text", func_001F2550);

/* Does nothing: what is left of the profiler. */
void profile_draw_end(void) {
}

/* Does nothing, too. */
void profile_draw_begin(void) {
}

/* ---- Starting the GS, the matrices of the view, and fog ---- */

extern int frame_drawing_stops MACRO_ADDR;
extern int pal_mode MACRO_ADDR;
extern int g_gs_texture_allocation_start MACRO_ADDR;
extern int *g_render_packet_cursor MACRO_ADDR;

extern void SetPalMode(void);

extern volatile int vif_chain_flags MACRO_ADDR;

/* Starts the GS, VIF1 and VU1 again, for the television of the country. KEPT: vif_chain_flags is volatile, so its
   store stays before the next call. */
void reset_graphics(void) {
    int flag;
    int texture_start;

    frame_drawing_stops = 1;
    vif_chain_flags = 0;
    DMAC_VIF1_Disable();
    sceDmaReset(1);
    InitDma();
    flag = pal_mode;
    sceGsResetGraph(GS_RESET_ALL, 1, flag ? GS_MODE_PAL : GS_MODE_NTSC, 0);
    sceGsResetPath();
    VU1_initChain();
    texture_start = g_gs_texture_allocation_start;
    g_render_packet_cursor = 0;
    SetPalMode();
    g_gs_texture_allocation_start = texture_start;
    VU1_initChain();
    DMAC_VIF1_Enable();
}

__asm__(".section .text\n\tnop\n");

/* What the GIF tags of the VU1 programs draw. */
#define VU_PRIM (GS_PRIM_TRIANGLE_STRIP | GS_PRIM_SMOOTH | GS_PRIM_BLEND)
#define VU_PRIM_FAN (GS_PRIM_TRIANGLE_FAN | GS_PRIM_SMOOTH | GS_PRIM_BLEND)

extern char view_context_projection[];
extern float sky_view_mtx[4][4];

/* Works out the matrices of the camera: from the level to the view, to the screen and to the edges of the picture. The
   sky has its own copy. Adapted from Lombyte's project (GPL-3.0) for PAL: src/rendering/update_camera_view_matrices.c.
   KEPT: the zeros are stored as integers, and the projections are found from the first one. */
void update_camera_view_matrices(void) {
    float m[4][4];
    CameraSystem *camera;
    char *projection;
    ViewParams *view;
    float x;
    float y;
    float z;

    if (camera_position_publication_suppressed == 0) {
        qcopy(m[0], camera_rows);
        qcopy(m[1], camera_rows + 16);
        qcopy(m[2], camera_rows + 32);
    } else {
        sceVu0UnitMatrix(m[0]);
        sceVu0RotMatrixX(m[0], m[0], gCamera.rot.f[0]);
        sceVu0RotMatrixY(m[0], m[0], gCamera.rot.f[1]);
        sceVu0RotMatrixZ(m[0], m[0], gCamera.rot.f[2]);
    }
    camera = &gCamera;
    projection = view_context_projection;
    view = (ViewParams *)(projection - (int)&((ViewParams *)0)->projection);
    camera->to_view[0][0] = -m[1][0];
    camera->to_view[3][3] = 1.0f;
    *(int *)&camera->to_view[3][0] = 0;
    camera->to_view[1][0] = -m[1][1];
    camera->to_view[2][0] = -m[1][2];
    camera->to_view[0][1] = -m[2][0];
    camera->to_view[1][1] = -m[2][1];
    camera->to_view[2][1] = -m[2][2];
    camera->to_view[0][2] = m[0][0];
    camera->to_view[1][2] = m[0][1];
    camera->to_view[2][2] = m[0][2];
    *(int *)&camera->to_view[3][1] = 0;
    *(int *)&camera->to_view[3][2] = 0;
    *(int *)&camera->to_view[0][3] = 0;
    *(int *)&camera->to_view[1][3] = 0;
    *(int *)&camera->to_view[2][3] = 0;
    multiply_matrix(camera->view_matrix, projection, camera);
    multiply_matrix(camera->offset_matrix, projection + 64, camera);
    x = view->offset[0];
    y = view->offset[1];
    z = view->offset[2];
    camera->offset_matrix[0][0] += camera->offset_matrix[0][3] * x;
    camera->offset_matrix[0][1] += camera->offset_matrix[0][3] * y;
    camera->offset_matrix[0][2] += camera->offset_matrix[0][3] * z;
    camera->offset_matrix[1][0] += camera->offset_matrix[1][3] * x;
    camera->offset_matrix[1][1] += camera->offset_matrix[1][3] * y;
    camera->offset_matrix[1][2] += camera->offset_matrix[1][3] * z;
    camera->offset_matrix[2][0] += camera->offset_matrix[2][3] * x;
    camera->offset_matrix[2][1] += camera->offset_matrix[2][3] * y;
    camera->offset_matrix[2][2] += camera->offset_matrix[2][3] * z;
    camera->offset_matrix[3][0] += camera->offset_matrix[3][3] * x;
    camera->offset_matrix[3][1] += camera->offset_matrix[3][3] * y;
    camera->offset_matrix[3][2] += camera->offset_matrix[3][3] * z;
    multiply_matrix(camera->clip_matrix, projection + 128, camera);
    scale_vector(camera->screen_matrix[0], projection + 128, view->viewport_guard[0]);
    scale_vector(camera->screen_matrix[1], projection + 144, view->viewport_guard[0]);
    qcopy(camera->screen_matrix[2], projection + 160);
    qcopy(camera->screen_matrix[3], projection + 176);
    multiply_matrix(camera->screen_matrix, camera->screen_matrix, camera);
    qcopy(sky_view_mtx, camera);
    qcopy(sky_view_mtx[1], camera->to_view[1]);
    qcopy(sky_view_mtx[2], camera->to_view[2]);
    FastVecScale(sky_view_mtx[3], &camera->pos, 1024.0f);
    sky_view_mtx[3][3] = 1024.0f;
}

extern int camera_is_underwater;
extern FogPreset water_fog MACRO_ADDR;
extern int level_fog_mode MACRO_ADDR;
extern void UpdateViewContext(void);

/* Gives the fog of the level to the view, or the one for under water, where particles also end sooner. */
void UpdateFog(void) {
    if (camera_is_underwater != 0) {
        view_context.fog_color[0] = water_fog.r;
        view_context.fog_color[1] = water_fog.g;
        view_context.fog_color[2] = water_fog.b;
        view_context.fog_near = water_fog.near;
        view_context.fog_far = water_fog.far;
        view_context.fog_near_intensity = water_fog.near_intensity;
        view_context.fog_far_intensity = water_fog.far_intensity;
        part_clip_dist = 262144;
    } else {
        view_context.fog_color[0] = level_fog.r;
        view_context.fog_color[1] = level_fog.g;
        view_context.fog_color[2] = level_fog.b;
        view_context.fog_near = level_fog.near;
        view_context.fog_far = level_fog.far;
        view_context.fog_near_intensity = level_fog.near_intensity;
        view_context.fog_far_intensity = level_fog.far_intensity;
        part_clip_dist = 2048000;
    }
    UpdateViewContext();
    level_fog_mode = 0;
}

/* ---- What the camera can see ---- */

__asm__(".section .text\n\tnop\n");

#define OCCLUSION_BYTES 128

/* Looks cell (x, y, z) up in the occlusion grid: 0 when it is outside or empty, else the address of its 128 bytes
   with a bit for each piece of the level that can be seen from there. The grid has three layers, z, y and x. Each row
   starts with its first number and its length; then come the places of the next rows, or the numbers of the cells. */
int ParseOcclGrid(int x, int y, int z) {
    char *grid = camera_visibility_grid;
    char *cells = grid + *(int *)grid;
    unsigned short *row = (unsigned short *)(grid + 4);
    int dz, dy, dx;

    dz = z - row[0];
    if (dz < 0)
        return 0;
    if (dz >= row[1])
        return 0;
    if (row[dz + 2] == 0)
        return 0;
    row = (unsigned short *)(grid + row[dz + 2] * 4);
    dy = y - row[0];
    if (dy < 0)
        return 0;
    if (dy >= row[1])
        return 0;
    if (row[dy + 2] == 0)
        return 0;
    row = (unsigned short *)(grid + row[dy + 2] * 4);
    dx = x - row[0];
    if (dx < 0 || dx >= row[1])
        return 0;
    if (row[dx + 2] == 0xFFFF)
        return 0;
    return (int)(cells + row[dx + 2] * OCCLUSION_BYTES);
}

__asm__(".section .text\n\tnop\n");

extern int ParseOcclGrid(int, int, int);

/* One of two cells: the second one when t is at least a half, and the other one when that is empty. */
int GetOcclGridFromPair(int x0, int y0, int z0, int x1, int y1, int z1, float t) {
    int cell;
    int other_x;
    int other_y;
    int other_z;

    if (t < 0.5f) {
        cell = ParseOcclGrid(x0, y0, z0);
        if (cell != 0) {
            return cell;
        }
        other_x = x1;
        other_y = y1;
        other_z = z1;
    } else {
        cell = ParseOcclGrid(x1, y1, z1);
        if (cell != 0) {
            return cell;
        }
        other_x = x0;
        other_y = y0;
        other_z = z0;
    }
    return ParseOcclGrid(other_x, other_y, other_z);
}

extern int truncate_float_to_s32(float);

extern int GetOcclGridFromPair(int, int, int, int, int, int, float);

extern char occl_visibility[];
extern char occl_visibility_merged[];
extern int occl_invalid_grid MACRO_ADDR;
extern int occl_fallback_mode MACRO_ADDR;
extern char *occl_previous_grid MACRO_ADDR;
extern float *occl_oct MACRO_ADDR;

/* Finds which pieces of the level can be seen from where the camera is (occl_visibility). In a cell with no data it
   takes the cells around it; or the last good one, or all of it, or what the level gives for one of the eight sides
   of a point: occl_fallback_mode says which.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/rendering/build_occlusion_visibility.c,
   build_occlusion_visibility. */
void BuildOcclVisibility(void) {
    float scale = 0.25f;
    int x, y, z;
    char *vis;
    char *gx, *gy, *gz;
    float *octants;
    int bx, by, bz;

    x = truncate_float_to_s32(gCamera.pos.f[0] * scale);
    y = truncate_float_to_s32(gCamera.pos.f[1] * scale);
    z = truncate_float_to_s32(gCamera.pos.f[2] * scale);
    vis = (char *)ParseOcclGrid(x, y, z);
    if (vis != 0) {
        occl_invalid_grid = 0;
        FastMemCopy(occl_visibility, vis, OCCLUSION_BYTES);
        occl_previous_grid = vis;
    } else {
        occl_invalid_grid = 1;
        if (occl_fallback_mode == 0) {
            gx = (char *)GetOcclGridFromPair(x - 1, y, z, x + 1, y, z, gCamera.pos.f[0] * scale - IntToFloat(x));
            gy = (char *)GetOcclGridFromPair(x, y - 1, z, x, y + 1, z, gCamera.pos.f[1] * scale - IntToFloat(y));
            gz = (char *)GetOcclGridFromPair(x, y, z - 1, x, y, z + 1, gCamera.pos.f[2] * scale - IntToFloat(z));
            if (gx != 0 || gy != 0 || gz != 0) {
                FastMemZero16(occl_visibility_merged, OCCLUSION_BYTES);
                if (gx != 0) {
                    fast_mem_or16(occl_visibility_merged, occl_visibility_merged, gx, OCCLUSION_BYTES);
                }
                if (gy != 0) {
                    fast_mem_or16(occl_visibility_merged, occl_visibility_merged, gy, OCCLUSION_BYTES);
                }
                if (gz != 0) {
                    fast_mem_or16(occl_visibility_merged, occl_visibility_merged, gz, OCCLUSION_BYTES);
                }
                vis = occl_visibility_merged;
                occl_previous_grid = vis;
                FastMemCopy(occl_visibility, vis, OCCLUSION_BYTES);
            }
        }
        if (vis == 0) {
            switch (occl_fallback_mode) {
                case OCCL_FALLBACK_LAST:
                    if (camera_position_publication_suppressed == 0 && occl_previous_grid != 0) {
                        FastMemCopy(occl_visibility, occl_previous_grid, OCCLUSION_BYTES);
                    } else {
                        FastMemSet(occl_visibility, -1, OCCLUSION_BYTES);
                    }
                    break;
                case OCCL_FALLBACK_ALL:
                    FastMemSet(occl_visibility, -1, OCCLUSION_BYTES);
                    break;
                case OCCL_FALLBACK_OCTANT:
                    octants = occl_oct;
                    if (octants != 0) {
                        bx = 0.0f < gCamera.pos.f[0] - octants[0];
                        by = 0.0f < gCamera.pos.f[1] - octants[1];
                        bz = 0.0f < gCamera.pos.f[2] - octants[2];
                        FastMemCopy(occl_visibility, (char *)octants + ((bz + by * 2 + bx * 4) * OCCLUSION_BYTES + 16),
                                    OCCLUSION_BYTES);
                    } else if (camera_position_publication_suppressed == 0 && occl_previous_grid != 0) {
                        FastMemCopy(occl_visibility, occl_previous_grid, OCCLUSION_BYTES);
                    } else {
                        FastMemSet(occl_visibility, -1, OCCLUSION_BYTES);
                    }
                    break;
            }
        }
    }
    {
        unsigned char *vb = (unsigned char *)occl_visibility;
        vb[OCCLUSION_BYTES - 1] |= 0x80;
    }
}

extern void BuildOcclVisibility(void);
extern int occl_update NOT_SDA;

/* Finds what the camera can see (occl_update 2). With 0 everything counts as seen, with 1 it stays what it was. */
void UpdateOcclusion(void) {
    int state = occl_update;
    if (state == 0) {
        FastMemSet(occl_visibility, -1, 128);
    } else if (state == 2) {
        BuildOcclVisibility();
    }
}

/* ---- The view, and the memory of the GS ---- */

extern int g_screen_extent[]; /* ScreenExtent; SCREEN_X and SCREEN_Y need it as an array */
#define SCREEN (*(ScreenExtent *)g_screen_extent)

/* Sets the view for the whole screen. UpdateViewContext has to follow. KEPT: a pointer to the buffers, and the height
   is read two times. */
void InitViewContext(void) {
    DisplayBuffers *buffers = &fs_aa_buffer;
    ViewParams *view = &view_context;
    short w = buffers->display_width;
    short h = buffers->display_height;
    int half_width = w >> 1;
    int half_height = h >> 1;
    float view_half_height;

    SCREEN.width = w;
    SCREEN.height = h;
    SCREEN.half_width = half_width;
    SCREEN.half_height = half_height;
    SCREEN.left = (2048 - half_width) << 4;
    SCREEN.top = (2048 - half_height) << 4;
    SCREEN.right = (half_width + 2048) << 4;
    SCREEN.bottom = (half_height + 2048) << 4;
    view->near_clip = 32.0f;
    view->far_clip = 728.0f * 1024.0f;
    view->tan_half_fov = 0.63f;
    view->half_width = IntToFloat(w) * 0.5f;
    view_half_height = IntToFloat(buffers->display_height) * 0.5f;
    view->half_height = view_half_height;
    view->half_width_4 = view->half_width * 4.0f;
    view->half_height_4 = view_half_height * 4.0f;
    view->fog_near = 0.0f;
    view->fog_far = 512.0f * 1024.0f;
    view->fog_near_intensity = 255.0f;
    view->fog_far_intensity = 0.0f;
}

__asm__(".section .text\n\tnop\n");

/* The fog in the constants of a VU1 program. KEPT: the values are copied as integers. */
typedef struct FogConstants {
    u8 pad00[40];
    s32 scale; /* 0x28 */
    s32 max; /* 0x2C */
    s32 far_intensity; /* 0x30 */
    s32 near_intensity; /* 0x34 */
} FogConstants;
extern Vec4 view_clip_constants[4];
extern f32 view_projection_scale_bias_constants[4];
extern f32 view_fog_multiplier MACRO_ADDR;
extern f32 view_fog_multiplier_copy[];
extern f32 view_fog_multiplier_copy2[];
extern FogConstants shrub_vu1_constants;
extern FogConstants view_fog_register_constants;
extern Vec4 view_screen_scale_bias_constants[2];
extern Vec4 view_screen_offset_scale_guard_constants[3];
extern struct {
    u8 pad00[16];
    s32 fog_scale; /* 0x10 */
    s32 fog_far_intensity;
    s32 fog_near_intensity;
    u8 pad1C[68];
    Vec4 constants[3]; /* 0x60 offset, 1 / scale, scale */
    u8 pad90[16];
    s32 guard_x; /* 0xA0 */
    s32 guard_y;
} tfrag_vu_const_block;
#define ALMOST_255 0x437EFFFF /* 254.99998f as an integer */
/* Works out all of the view that follows from its angle, the size of the picture and the fog, and gives it to the
   programs of the VU1. */
void UpdateViewContext(void) {
    ViewParams *view;
    ViewParams *packet_view;
    f32 depth_scale;
    f32 depth_bias;
    f32 guard_length_x;
    f32 guard_length_y;
    f32 fog_distance_range;
    f32 fog_intensity_range;
    f32 fog_distance_slope;
    f32 near_clip;
    f32 projection_near_clip;
    f32 far_clip;
    f32 fog_scale;
    f32 projection_fog_scale;
    f32 tan_x;
    f32 tan_y;
    f32 half_width;
    f32 half_height;
    s32 near_bits;
    s32 far_bits;
    s32 scale_bits;

    depth_scale = -8388080.0f;
    depth_bias = 8388112.0f;
    if (pal_mode != 0) {
        view_context.tan_half_fov_y = view_context.tan_half_fov * 0.756f;
    } else {
        view_context.tan_half_fov_y = view_context.tan_half_fov * 0.775f;
    }
    view = &view_context;
    view->guard_x = view->half_width_4 / view->half_width;
    view->guard_y = view->half_height_4 / view->half_height;
    view->edge_length_x = 1.0f / FastCos(fast_arc_tan(1.0f, view->tan_half_fov));
    view->edge_length_y = 1.0f / FastCos(fast_arc_tan(1.0f, view->tan_half_fov_y));
    guard_length_x = 1.0f / FastCos(fast_arc_tan(1.0f, view->tan_half_fov * view->guard_x));
    guard_length_y = 1.0f / FastCos(fast_arc_tan(1.0f, view->tan_half_fov_y * view->guard_y));
    guard_length_x /= view->edge_length_x;
    guard_length_y /= view->edge_length_y;
    view->guard[2] = 1.0f / view->guard_x;
    view->guard[3] = 1.0f / view->guard_y;
    view->sphere_scale[0] = view->edge_length_x;
    view->sphere_scale[1] = view->edge_length_y;
    view->clip_distances[0] = view->far_clip;
    view->guard[0] = view->guard_x;
    view->guard[1] = view->guard_y;
    near_clip = view->near_clip;
    view->clip_distances[1] = near_clip;
    view->sphere_scale[2] = (guard_length_x + guard_length_y) * 0.5f;
    qcopy(&view_clip_constants[0], &view->tan_half_fov);
    qcopy(&view_clip_constants[1], view->guard);
    qcopy(&view_clip_constants[2], view->sphere_scale);
    qcopy(&view_clip_constants[3], view->clip_distances);

    far_bits = *(s32 *)&view->fog_far_intensity;
    near_bits = *(s32 *)&view->fog_near_intensity;
    fog_distance_range = view->fog_far - view->fog_near;
    fog_intensity_range = view->fog_far_intensity - view->fog_near_intensity;
    fog_scale = fog_intensity_range * near_clip / fog_distance_range;
    fog_distance_slope = fog_intensity_range / (fog_distance_range / 1024.0f);
    view->fog_offset =
        (view->fog_near_intensity * view->fog_far - view->fog_far_intensity * view->fog_near) / fog_distance_range;
    view->fog_slope = fog_distance_slope;
    view->fog_base = view->fog_near_intensity - view->fog_near / 1024.0f * fog_distance_slope;
    view->fog_scale = fog_scale;
    view_fog_multiplier = fog_scale;
    view_fog_multiplier_copy[0] = fog_scale;
    view_fog_multiplier_copy2[0] = fog_scale;
    scale_bits = *(s32 *)&view->fog_scale;
    tfrag_vu_const_block.fog_scale = scale_bits;
    tfrag_vu_const_block.fog_far_intensity = far_bits;
    tfrag_vu_const_block.fog_near_intensity = near_bits;
    shrub_vu1_constants.scale = scale_bits;
    view_fog_register_constants.scale = scale_bits;
    shrub_vu1_constants.far_intensity = far_bits;
    shrub_vu1_constants.near_intensity = near_bits;
    view_fog_register_constants.far_intensity = far_bits;
    view_fog_register_constants.near_intensity = near_bits;
    shrub_vu1_constants.max = ALMOST_255;
    view_fog_register_constants.max = ALMOST_255;
    SetTfragDists();

    projection_near_clip = view->near_clip;
    far_clip = view->far_clip;
    tan_x = view->tan_half_fov;
    tan_y = view->tan_half_fov_y;
    half_width = view->half_width;
    half_height = view->half_height;
    projection_fog_scale = view->fog_scale;
    view_projection_scale_bias_constants[0] = 0.5f / 210000.0f;
    view_projection_scale_bias_constants[1] = -0.5f / 210000.0f;
    view_projection_scale_bias_constants[2] = 0.5f;
    view_projection_scale_bias_constants[3] = half_width / (tan_x * 210000.0f);
    view->projection[0][0] = half_width / (tan_x * projection_near_clip);
    view->projection[0][1] = 0;
    view->projection[0][2] = 0;
    view->projection[0][3] = 0;
    view->projection[1][0] = 0;
    view->projection[1][1] = half_height / (tan_y * projection_near_clip);
    view->projection[1][2] = 0;
    view->projection[1][3] = 0;
    view->projection[2][0] = 0;
    view->projection[2][1] = 0;
    view->projection[2][2] =
        (far_clip + projection_near_clip) / (projection_near_clip * (far_clip - projection_near_clip)) * depth_scale;
    view->projection[2][3] = 1.0f / projection_near_clip * projection_fog_scale;
    view->projection[3][0] = 0;
    view->projection[3][1] = 0;
    view->projection[3][2] = -2.0f * projection_near_clip * far_clip /
                             (projection_near_clip * (far_clip - projection_near_clip)) * depth_scale;
    view->projection[3][3] = 0;
    copy_memory_aligned(view->projection_no_fog, view->projection, 64);
    view->projection_no_fog[2][3] = 1.0f / view->near_clip;
    copy_memory_aligned(view->clip_projection, view->projection_no_fog, 64);
    view->clip_projection[0][0] /= view->half_width_4;
    view->clip_projection[1][1] /= view->half_height_4;
    view->clip_projection[2][2] /= depth_scale;
    view->clip_projection[3][2] /= depth_scale;
    view->inverse_scale[0] = 1.0f / view->half_width_4;
    view->inverse_scale[1] = 1.0f / view->half_height_4;
    view->inverse_scale[2] = 1.0f / depth_scale;
    view->inverse_scale[3] = 1.0f / view->fog_scale;
    view->scale[0] = view->half_width_4;
    view->scale[1] = view->half_height_4;
    view->scale[2] = depth_scale;
    view->scale[3] = view->fog_scale;
    view->inverse_projection[0] = view->half_width_4 / view->projection[0][0];
    view->inverse_projection[1] = view->half_height_4 / view->projection[1][1];
    view->inverse_projection[2] = depth_scale / view->projection[2][2];
    view->inverse_projection[3] = view->fog_scale;
    view->offset[0] = 2048.0f;
    view->offset[1] = 2048.0f;
    view->offset[2] = depth_bias;
    view->offset[3] = view->fog_offset;
    view->viewport_guard[0] = view->half_width_4 / view->half_width;
    view->viewport_guard[1] = view->half_height_4 / view->half_height;
    view->viewport_guard[2] = 1.0f;
    view->viewport_guard[3] = 1.0f;
    view->packet[0] = *(s32 *)&view->fog_far_intensity;
    view->packet[1] = GIF_PRIM_WORD(1, VU_PRIM | GS_PRIM_TEXTURE | GS_PRIM_FOG);
    view->packet[2] = GIF_REGS_AD;
    view->packet[3] = 0;
    qzero(view->packets[0]);

    packet_view = &view_context;
    packet_view->packets[5][0] = *(s32 *)&packet_view->fog_scale;
    packet_view->packets[5][1] = GIF_PRIM_WORD(3, VU_PRIM | GS_PRIM_TEXTURE | GS_PRIM_FOG);
    packet_view->packets[5][2] = GS_REGS_TEXTURED_CORNER;
    packet_view->packets[5][3] = GIF_PRIM_WORD(3, VU_PRIM_FAN | GS_PRIM_TEXTURE | GS_PRIM_FOG);
    packet_view->packets[6][0] = *(s32 *)&packet_view->fog_scale;
    packet_view->packets[6][1] = GIF_PRIM_WORD(3, VU_PRIM | GS_PRIM_TEXTURE);
    packet_view->packets[6][2] = GS_REGS_TEXTURED_CORNER;
    packet_view->packets[6][3] = GIF_PRIM_WORD(3, VU_PRIM_FAN | GS_PRIM_TEXTURE);
    packet_view->packets[7][0] = *(s32 *)&packet_view->fog_scale;
    packet_view->packets[7][1] = GIF_PRIM_WORD(2, VU_PRIM | GS_PRIM_FOG);
    packet_view->packets[7][2] = GS_REGS_COLOURED_CORNER;
    packet_view->packets[7][3] = 0;
    packet_view->packets[8][0] = *(s32 *)&packet_view->fog_scale;
    packet_view->packets[8][1] = GIF_PRIM_WORD(2, VU_PRIM);
    packet_view->packets[8][2] = GS_REGS_COLOURED_CORNER;
    packet_view->packets[8][3] = 0;
    qcopy(packet_view->packets[0], packet_view->packets[5]);
    qcopy(packet_view->packets[1], packet_view->viewport_guard);
    qcopy(packet_view->packets[2], packet_view->inverse_scale);
    qcopy(packet_view->packets[3], packet_view->scale);
    qcopy(packet_view->packets[4], packet_view->offset);
    qcopy(&view_screen_offset_scale_guard_constants[0], packet_view->offset);
    qcopy(&view_screen_offset_scale_guard_constants[1], packet_view->scale);
    qcopy(&view_screen_offset_scale_guard_constants[2], packet_view->viewport_guard);
    qcopy(&tfrag_vu_const_block.constants[0], packet_view->offset);
    qcopy(&tfrag_vu_const_block.constants[1], packet_view->inverse_scale);
    qcopy(&tfrag_vu_const_block.constants[2], packet_view->scale);
    tfrag_vu_const_block.guard_x = *(s32 *)&packet_view->viewport_guard[0];
    tfrag_vu_const_block.guard_y = *(s32 *)&packet_view->viewport_guard[1];
    qcopy(&view_screen_scale_bias_constants[0], packet_view->scale);
    qcopy(&view_screen_scale_bias_constants[1], packet_view->offset);
}

/* Sets the view for a picture of another size, for example one that is drawn into a texture. */
void configure_graphics_projection(int width, int height, float tan_half_fov, float fog_near, float fog_far,
                                   float fog_near_intensity, float fog_far_intensity) {
    ViewParams *view = &view_context;
    int half_width = width >> 1;
    int half_height = height >> 1;
    float view_half_height;

    SCREEN.width = width;
    SCREEN.height = height;
    SCREEN.half_width = half_width;
    SCREEN.half_height = half_height;
    SCREEN.left = (2048 - half_width) << 4;
    SCREEN.top = (2048 - half_height) << 4;
    SCREEN.right = (half_width + 2048) << 4;
    SCREEN.bottom = (half_height + 2048) << 4;
    view->tan_half_fov = tan_half_fov;
    view->near_clip = 32.0f;
    view->far_clip = 512.0f * 1024.0f;
    view->half_width = IntToFloat(width) * 0.5f;
    view_half_height = IntToFloat(height) * 0.5f;
    view->half_height = view_half_height;
    view->half_width_4 = view->half_width * 4.0f;
    view->half_height_4 = view_half_height * 4.0f;
    view->fog_near = fog_near;
    view->fog_far = fog_far;
    view->fog_near_intensity = fog_near_intensity;
    view->fog_far_intensity = fog_far_intensity;
    UpdateViewContext();
}

/* Part of the registers for a frame (draw_environment): each has a value and a number. */
typedef struct {
    u64 pad0[2];
    u64 frame1;
    u64 pad18;
    u64 frame2;
    u64 pad28;
    u64 zbuf1;
    u64 pad38;
    u64 zbuf2;
    u64 pad48;
    u64 xyoffset1;
    u64 pad58;
    u64 xyoffset2;
    u64 pad68;
    u64 scissor1;
    u64 pad78;
    u64 scissor2;
} GsDrawEnvRegs;

/* KEPT: as another type here. */
extern GsDrawEnvRegs draw_environment_r __asm__("D_0013D010");
extern u64 depth_buffer_register;
extern u64 masked_depth_buffer_register;
extern unsigned char image_clear_buffer[];
extern int g_gs_texture_allocation_cursor MACRO_ADDR;
extern int display_buffer_address MACRO_ADDR;
extern int draw_buffer_address MACRO_ADDR;
extern int depth_buffer_address MACRO_ADDR;
extern int g_gs_texture_allocation_base MACRO_ADDR;

/* Shares out the memory of the GS for a 50 Hz or a 60 Hz television: the picture that is shown, the one that is
   drawn, the depths, and the rest for textures. Then it clears the one that is shown, and
   the large one when there is a packet.
   Adapted from Lombyte's project (GPL-3.0): src/video/display/set_pal_mode.c, set_pal_mode. */
void SetPalMode(void) {
    GsLoadImage image;
    int blocks;
    int i;
    u64 zbuf;
    u64 frame;
    u64 scissor;
    s16 width;

    flush_cache(0);
    if (pal_mode != 0) {
        draw_buffer_address = 0x100000;
        depth_buffer_address = 0x1E0000;
        display_buffer_address = 0;
        g_gs_texture_allocation_base = 0x2C0000;
        SetupFS_AA_buffer(512, 448, 512, 512, 4, 0);
    } else {
        draw_buffer_address = 0xE0000;
        depth_buffer_address = 0x1B0000;
        display_buffer_address = 0;
        g_gs_texture_allocation_base = 0x280000;
        SetupFS_AA_buffer(512, 416, 512, 448, 0, 0);
    }
    width = fs_aa_buffer.display_width;
    SCREEN.width = width;
    SCREEN.half_width = width >> 1;
    SCREEN.half_height = (SCREEN.height = fs_aa_buffer.display_height) >> 1;
    SCREEN.left = (2048 - SCREEN.half_width) << 4;
    SCREEN.top = (2048 - SCREEN.half_height) << 4;
    SCREEN.right = (SCREEN.half_width + 2048) << 4;
    SCREEN.bottom = (SCREEN.half_height + 2048) << 4;
    flush_cache(0);
    wait_for_graphics_pipeline_idle(0, 0);
    frame = (draw_buffer_address >> 13) | ((u64)(SCREEN.width >> 6) << 16);
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_base;
    draw_environment_r.frame1 = frame;
    g_gs_texture_allocation_start = g_gs_texture_allocation_base;
    zbuf = (depth_buffer_address >> 13) | GS_DEPTH_24_BITS;
    draw_environment_r.frame2 = frame;
    draw_environment_r.xyoffset1 = SCREEN.left | ((u64)SCREEN.top << 32);
    draw_environment_r.zbuf1 = zbuf;
    draw_environment_r.zbuf2 = zbuf;
    draw_environment_r.xyoffset2 = SCREEN.left | ((u64)SCREEN.top << 32);
    scissor = ((u64)(SCREEN.width - 1) << 16) | ((u64)(SCREEN.height - 1) << 48);
    depth_buffer_register = zbuf;
    draw_environment_r.scissor1 = scissor;
    draw_environment_r.scissor2 = scissor;
    masked_depth_buffer_register = zbuf | GS_DEPTH_NOT_WRITTEN;
    flush_cache(0);
    PutDrawBufferLarge();
    clear_large_picture();
    flush_cache(0);
    wait_for_graphics_pipeline_idle(0, 0);
    PutDispBuffer();
    FastMemSet(image_clear_buffer, 0, 4096);
    blocks = (fs_aa_buffer.storage_width * fs_aa_buffer.storage_height) >> 10;
    for (i = 0; i < blocks; i++) {
        sceGsSetDefLoadImage(&image, i << 4, 1, 0, 0, 0, 32, 32);
        flush_cache(0);
        sceGsExecLoadImage(&image, image_clear_buffer);
        wait_for_graphics_pipeline_idle(0, 0);
    }
}

extern int screen_tint_quad_enabled MACRO_ADDR;
extern int screen_tint_quad_rgba MACRO_ADDR;
extern int screen_overlay_enabled SDATA(screen_overlay_enabled);
extern int draw_unused_reset_flag SDATA(draw_unused_reset_flag);
extern short occl_debug_overlay_enabled; /* SDA, gp -0x7890 */
extern int letterbox_enabled MACRO_ADDR;
extern int letterbox_bar_height MACRO_ADDR;
extern int draw_callback_count MACRO_ADDR;
extern int draw_callback2_count MACRO_ADDR;
extern int draw_callback3_count MACRO_ADDR;
extern int draw_callback4_count MACRO_ADDR;
extern int effect_quad_count MACRO_ADDR;
extern int surface_height_tiles MACRO_ADDR;
extern int water_height_boxes MACRO_ADDR;
extern int water_box_count MACRO_ADDR;
extern int local_surface_region_enabled MACRO_ADDR;

/* Forgets what was waiting to be drawn, and turns the effects over the whole screen off. */
void ResetDrawGlobals(void) {
    draw_callback_count = 0;
    draw_callback3_count = 0;
    draw_callback4_count = 0;
    draw_callback2_count = 0;
    effect_quad_count = 0;
    screen_tint_quad_enabled = 0;
    screen_tint_quad_rgba = 0;
    letterbox_enabled = 0;
    letterbox_bar_height = 0;
    screen_overlay_enabled = 0;
    draw_unused_reset_flag = 0;
    *(int *)&occl_debug_overlay_enabled = 0;
    occl_fallback_mode = OCCL_FALLBACK_LAST;
    surface_height_tiles = 0;
    water_height_boxes = 0;
    water_box_count = 0;
    local_surface_region_enabled = 0;
}

extern char reset_gs_regs_fixed[];

/* Puts the start values of the GS registers for a frame in the packet: where to draw, and the colour of the fog. */
void ResetGsRegisters(void) {
    g_render_packet_cursor[0] = DMA_REF(19);
    g_render_packet_cursor[1] = (int)reset_gs_regs_fixed;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(19);
    g_render_packet_cursor += 4;
    g_render_packet_cursor[0] = DMA_REF(11);
    g_render_packet_cursor[1] = (int)draw_environment;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(11);
    g_render_packet_cursor += 4;
    VU1_addGSregister(GS_REG_FOGCOL, (long)view_context.fog_color[0] | ((long)view_context.fog_color[1] << 8) |
                                         ((long)view_context.fog_color[2] << 16));
}

extern long gs_display_settings[3];

/* The registers of the GS that the EE can write to directly. */
#define GS_SHOW(reg) (*(volatile long *)(0x12000000 + (reg)))

/* Sets what the GS shows on the television. Both pictures it can mix are the same one. */
void ResetGsRegistersPr(void) {
    GS_SHOW(0xE0) = 0; /* BGCOLOR */
    GS_SHOW(0x00) = 0xFFA1; /* PMODE */
    GS_SHOW(0x20) = gs_display_settings[0]; /* SMODE2 */
    GS_SHOW(0x70) = gs_display_settings[1]; /* DISPFB1 */
    GS_SHOW(0x90) = gs_display_settings[1]; /* DISPFB2 */
    GS_SHOW(0x80) = gs_display_settings[2]; /* DISPLAY1 */
    GS_SHOW(0xA0) = gs_display_settings[2]; /* DISPLAY2 */
    GS_SHOW(0xD0) = 0; /* EXTWRITE */
}

/* ---- The whole frame ---- */

extern int screen_color_effect_now SDATA(screen_color_effect_now); /* Stripes * */
extern char *level_sky_effect_data MACRO_ADDR;
extern int draw_force_gif_transfer[];
/* KEPT: as another type here. */
extern int draw_enable_mask_f __asm__("D_0015F534") MACRO_ADDR;
extern int loaded_vu1_program MACRO_ADDR;
extern unsigned char subtitles_enabled[] MACRO_ADDR;
extern float gFade MACRO_ADDR;
extern float white_fade_level MACRO_ADDR;
extern float draw_frame_time_ratio MACRO_ADDR;
extern unsigned char underwater_screen_tint_r[] MACRO_ADDR;
extern unsigned char underwater_screen_tint_g[] MACRO_ADDR;
extern unsigned char underwater_screen_tint_b[] MACRO_ADDR;
extern unsigned char underwater_screen_tint_a[] MACRO_ADDR;
extern unsigned short moby_vu1_data_qwc NOT_SDA;

extern char render_setup_label[];
extern char sky_draw_label[];
extern char pre_effects_label[];
extern char vu_effects_label[];
extern char moby_effects_label[];
extern char part_draw_label[];
extern char post_effects_label[];
extern char aa_blur_label[];
extern char hud_label[];
extern char screen_overlays_label[];
extern char dma_sync_empty_label[];
extern char tie_patch_light_label[];
extern char moby_patch_label[];
extern char tfrag_patch_light_label[];
extern char shrub_patch_light_label[];
extern char frame_vu0_micro_program[];
extern char tfrag_dma_block[];
extern char tie_light_data[];
extern char shrub_scratchpad_copy[];

/* KEPT: called with 2 arguments here. */
extern void profile_draw_end_a(void *, int) __asm__("func_001F2558");
extern void profile_draw_begin_a(void *, int) __asm__("func_001F2560");

extern void update_camera_view_matrices(void);

extern void SetupGifPaging(int);
extern void dispatch_callback_list_2(void);
extern void DoGifPaging(void);

extern void draw_fogged_fullscreen_sprite(char *);
extern void draw_level_fading_pieces(void);
extern void dispatch_callback_list_3(void);

extern void run_draw_callbacks(void);

extern void draw_light_quads(void);

extern void dispatch_callback_list_4(void);

extern void draw_letterbox_bars(void);
extern void draw_subtitles(void);
extern void emit_rgba_draw_packet(int, int, int, int);
extern void draw_screen_effect(void);

/* Draws the whole frame: the sky and the level, the mobys, the effects, the HUD, and the colours over the screen.
   The profiler calls between the parts are for debugging.
   At the end it waits for each part of the frame before to be drawn, and then works out the light and the textures of
   that part for this frame: both use the same data.
   Adapted from Lombyte's project (GPL-3.0) for PAL: rendering/draw_debug_profiler.c, draw_debug_profiler. */
void draw_whole_frame(void) {
    float ticks;
    float div;

    if (level_sky_effect_data == 0 || ((Sky *)level_sky_effect_data)->is_new != 0 ||
        ((draw_enable_mask_f ^ DRAW_SKY) & DRAW_SKY) || draw_config[DRAW_CONFIG_SKY] == 0 ||
        draw_force_gif_transfer[0] != 0) {
        clear_large_picture();
    }
    update_camera_view_matrices();
    free_moby_blend_slots();
    UpdateOcclusion();
    ResetGsRegisters();
    loaded_vu1_program = VU_PROGRAM_NONE;
    profile_draw_end_a(render_setup_label, 15);
    profile_draw_begin_a(render_setup_label, 15);
    if (level_sky_effect_data != 0 && (draw_enable_mask_f & DRAW_SKY)) {
        if (draw_config[DRAW_CONFIG_SKY] != 0) {
            Transition_DrawSky();
        }
        profile_draw_begin_a(sky_draw_label, 14);
        profile_draw_end_a(sky_draw_label, 14);
    }
    if (draw_enable_mask_f & DRAW_TFRAGS) {
        DrawTfrag();
    }
    append_dma_tag(CHAIN_PART_DONE(CHAIN_TFRAGS));
    if (draw_enable_mask_f & DRAW_TIES) {
        if (pal_mode != 0) {
            DrawTies_2();
        } else {
            DrawTies_1();
        }
    }
    append_dma_tag(CHAIN_PART_DONE(CHAIN_TIES));
    if (draw_config[DRAW_CONFIG_CALLBACKS] != 0 && draw_callback3_count != 0) {
        vu1_gs_regs_alt();
        SetupGifPaging(1);
        dispatch_callback_list_2();
        DoGifPaging();
        VU1_gsRegsNormal();
    }
    profile_draw_end_a(pre_effects_label, 6);
    profile_draw_begin_a(pre_effects_label, 6);
    if (draw_enable_mask_f & DRAW_SHRUBS) {
        DrawShrubs();
    }
    append_dma_tag(CHAIN_PART_DONE(CHAIN_SHRUBS));
    if (draw_config[DRAW_CONFIG_OVERLAYS] != 0 && *(int *)&occl_debug_overlay_enabled != 0) {
        draw_fogged_fullscreen_sprite((char *)&occl_debug_overlay_enabled);
    }
    if (draw_enable_mask_f & DRAW_EFFECTS) {
        SetupGifPaging(1);
        draw_level_fading_pieces();
        DoGifPaging();
    }
    if (draw_config[DRAW_CONFIG_CALLBACKS] != 0 && draw_callback4_count != 0) {
        vu1_gs_regs_alt();
        SetupGifPaging(1);
        dispatch_callback_list_3();
        DoGifPaging();
        VU1_gsRegsNormal();
    }
    if (draw_enable_mask_f & DRAW_MOBYS) {
        DrawMobys();
    }
    append_dma_tag(CHAIN_PART_DONE(CHAIN_MOBYS));
    SetupGifPaging(0);
    if ((draw_enable_mask_f & DRAW_EFFECTS) && draw_config[DRAW_CONFIG_MOBY_PROGRAM] != 0 &&
        loaded_vu1_program != VU_PROGRAM_MOBYS) {
        VU1_addDataRef(moby_vu1_data, moby_vu1_data_qwc);
        loaded_vu1_program = VU_PROGRAM_MOBYS;
    }
    profile_draw_begin_a(vu_effects_label, 4);
    profile_draw_end_a(vu_effects_label, 4);
    if (draw_enable_mask_f & DRAW_EFFECTS) {
        vu1_gs_regs_alt();
        if (draw_config[DRAW_CONFIG_CALLBACKS] != 0) {
            if (draw_callback_count != 0) {
                run_draw_callbacks();
            }
            VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_ADD | GS_BLEND_FIXED(128));
            draw_lens_flare();
            vu1_gs_regs_alt();
            draw_light_quads();
        }
        profile_draw_end_a(moby_effects_label, 6);
        profile_draw_begin_a(moby_effects_label, 6);
        if (draw_config[DRAW_CONFIG_PARTS] != 0) {
            VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_EDGE);
            vu1_gs_regs_alt();
            flush_cache(0);
            PartProc();
            loaded_vu1_program = VU_PROGRAM_PARTS;
        }
        profile_draw_end_a(part_draw_label, 8);
        profile_draw_begin_a(part_draw_label, 8);
        if (draw_config[DRAW_CONFIG_SPRITES] != 0) {
            if (draw_callback2_count != 0) {
                vu1_gs_regs_alt();
                dispatch_callback_list_4();
            }
            if (g_game_mode == GAME_MODE_PLAY) {
                draw_glow_billboards();
            }
            VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
            render_queued_rotated_sprites();
        }
        profile_draw_end_a(post_effects_label, 6);
        profile_draw_begin_a(post_effects_label, 6);
    }
    if (draw_config[DRAW_CONFIG_BLUR] != 0) {
        AA_BlurPass();
    }
    profile_draw_begin_a(aa_blur_label, 15);
    vu1_gs_regs_alt();
    if (draw_enable_mask_f & DRAW_EMPTY_HOOK) {
        noop_graphics_callback();
    }
    if ((draw_enable_mask_f & DRAW_HUD) && draw_config[DRAW_CONFIG_HUD] != 0) {
        update_hud();
        draw_help();
        draw_letterbox_bars();
    }
    if (g_game_mode == GAME_MODE_CUTSCENE && subtitles_enabled[0] != 0) {
        draw_subtitles();
    }
    profile_draw_begin_a(hud_label, 14);
    profile_draw_end_a(hud_label, 14);
    DoGifPaging();
    if (draw_enable_mask_f & DRAW_OVERLAYS) {
        if (draw_config[DRAW_CONFIG_OVERLAYS] != 0) {
            VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
            if (camera_is_underwater != 0) {
                emit_rgba_draw_packet(underwater_screen_tint_r[0], underwater_screen_tint_g[0],
                                      underwater_screen_tint_b[0], underwater_screen_tint_a[0]);
            }
            if (gFade > 0.0f) {
                if (gFade > 1.0f) {
                    gFade = 1.0f;
                }
                emit_rgba_draw_packet(0, 0, 0, truncate_float_to_s32(gFade * 128.0f));
            }
            if (white_fade_level > 0.0f) {
                if (white_fade_level > 1.0f) {
                    white_fade_level = 1.0f;
                }
                emit_rgba_draw_packet(255, 255, 255, truncate_float_to_s32(white_fade_level * 128.0f));
            }
            if (screen_overlay_enabled != 0 && screen_color_effect_now != 0) {
                draw_screen_effect();
            }
        }
        profile_draw_begin_a(screen_overlays_label, 10);
    }
    VU0_loadMicroProgram(frame_vu0_micro_program);
    flush_cache(0);
    ticks = IntToFloat(EE_TIMER1_COUNT);
    draw_frame_time_ratio = ticks / (pal_mode != 0 ? (float)FRAME_TICKS_50HZ : (float)FRAME_TICKS_60HZ);
    VU1_syncChain(CHAIN_TFRAGS);
    profile_draw_end_a(dma_sync_empty_label, 17);
    if (draw_enable_mask_f & DRAW_TFRAGS) {
        if (draw_config[DRAW_CONFIG_TFRAG_LIGHT] != 0) {
            LightTfrags(tfrag_dma_block);
            PatchTfragGifs();
        }
        profile_draw_end_a(tfrag_patch_light_label, 2);
    }
    VU1_syncChain(CHAIN_TIES);
    profile_draw_end_a(dma_sync_empty_label, 17);
    if (draw_enable_mask_f & DRAW_TIES) {
        if (draw_config[DRAW_CONFIG_TIE_LIGHT] != 0) {
            if (pal_mode != 0) {
                light_ties_both_halves();
                patch_tie_gifs_both_halves();
            } else {
                LightTies(tie_light_data);
                PatchTieGifs();
            }
        }
        profile_draw_end_a(tie_patch_light_label, 5);
    }
    VU1_syncChain(CHAIN_SHRUBS);
    profile_draw_end_a(dma_sync_empty_label, 17);
    if (draw_enable_mask_f & DRAW_SHRUBS) {
        if (draw_config[DRAW_CONFIG_SHRUB_LIGHT] != 0) {
            LightShrubs(shrub_scratchpad_copy);
            patch_shrub_gifs();
        }
        profile_draw_end_a(shrub_patch_light_label, 7);
    }
    VU1_syncChain(CHAIN_MOBYS);
    profile_draw_end_a(dma_sync_empty_label, 17);
    if (draw_enable_mask_f & DRAW_MOBYS) {
        if (draw_config[DRAW_CONFIG_MOBY_LIGHT] != 0) {
            PatchMobyGifs();
        }
        profile_draw_end_a(moby_patch_label, 3);
    }
    UpdateFog();
    occl_fallback_mode = OCCL_FALLBACK_LAST;
}

extern void draw_whole_frame(void);

/* Draws a frame without the HUD, unless frame_drawing_stops is set: a flight was asked for, or a scene, a flight or
   a menu just ended. */
void draw_frame_without_hud(void) {
    if (frame_drawing_stops == 0) {
        clear_large_picture();
        *(int *)&draw_enable_mask = DRAW_GAME_SCENE;
        draw_whole_frame();
    }
}

LINKER_REMNANT("asm/remnants/text", func_001F4628);

/* ---- Textures of the effects ---- */

extern int *gif_page_marker MACRO_ADDR;
extern int effect_tex_cnt MACRO_ADDR;
extern int pending_texture_upload_count MACRO_ADDR;
extern HudState hud_state;

extern EffectTexture effect_texture_definitions[];

/* KEPT: read through a function, so the first loop below loads the address again each time. */
static inline HudState *get_hud_state(void) {
    return &hud_state;
}

/* Starts the draw packet of a frame: keeps room for a tag (gif_page_marker) that DoGifPaging fills in, and forgets
   which effect textures are in GS memory. Without keep_hud the HUD pictures there are forgotten too. */
void SetupGifPaging(int keep_hud) {
    int *p = g_render_packet_cursor;
    int i;

    gif_page_marker = p;
    p += 4;
    g_render_packet_cursor = p;
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_start;
    pending_texture_upload_count = 0;
    {
        int k;

        for (k = 0; k < effect_tex_cnt; k++) {
            effect_texture_definitions[k].tex0 = 0;
        }
    }
    if (keep_hud == 0) {
        /* The last bank ends where the pictures end. Images below the base stay: they were put there by
           Hud_SendResidentBank. */
        for (i = 0; i < get_hud_state()->header->image_ends[4]; i++) {
            /* KEPT: &images[i].gs_block as numbers; a pointer sum swaps the operands of the addition. */
            u16 *gs_block = (u16 *)(i * sizeof(HudTexture) + (int)get_hud_state()->images + 4);

            if (*gs_block >= (g_gs_texture_allocation_base >> 8)) {
                *gs_block = 0;
            }
        }
        {
            HudState *hud = &hud_state;
            int j;

            for (j = 0; j < hud->header->palette_ends[4]; j++) {
                hud->palettes[j].gs_block = 0;
            }
        }
    }
}

__asm__(".section .text\n\tnop\n");

extern int *gif_paging_tail_tag MACRO_ADDR;
extern int gif_paging_texture_flush_enabled;

/* Ends what SetupGifPaging started. All textures of this part have a place now, so their upload comes here: the tag
   at the start of the packet jumps to it, and it jumps back. */
void DoGifPaging(void) {
    int *p = g_render_packet_cursor;

    gif_paging_tail_tag = p;
    p += 4;
    g_render_packet_cursor = p;
    gif_page_marker[0] = DMA_NEXT;
    gif_page_marker[1] = (int)g_render_packet_cursor;
    gif_page_marker[2] = 0;
    gif_page_marker[3] = 0;
    if (gif_paging_texture_flush_enabled != 0) {
        flush_pending_texture_uploads();
        VU1_texFlush();
    }
    g_render_packet_cursor[0] = DMA_NEXT;
    g_render_packet_cursor[1] = (int)(gif_page_marker + 4);
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = 0;
    g_render_packet_cursor += 4;
    gif_paging_tail_tag[0] = DMA_NEXT;
    gif_paging_tail_tag[1] = (int)g_render_packet_cursor;
    gif_paging_tail_tag[2] = 0;
    gif_paging_tail_tag[3] = 0;
}

__asm__(".section .text\n\tnop\n");

extern TextureUpload pending_texture_uploads[MAX_TEXTURE_UPLOADS];
extern s32 level_texture_payload_address MACRO_ADDR;

/* KEPT: another type of result. */
u64 GetEffectTex_r(s32 index) __asm__("func_001F4868");

/* The value of the TEX0 register for a texture of the effects. The first time in a frame it gives the texture and its
   palette a place in the memory of the GS and queues their upload.
   Adapted from Lombyte's project (GPL-3.0): src/rendering/effects/get_effect_texture.c, get_effect_texture. */
u64 GetEffectTex_r(s32 index) {
    EffectTexture *texture;
    TextureUpload *upload;
    s32 width_log2;
    s32 buffer_width_log2;
    s32 palette_block;
    s32 image_address;
    s32 image_block;
    u64 tex0;
    s64 width_bits;
    s64 palette_bits;
    s32 uploads;

    if (effect_texture_definitions[index].tex0 == 0) {
        texture = &effect_texture_definitions[index];
        width_log2 = texture->width_log2;
        buffer_width_log2 = width_log2 - 6;
        palette_block = g_gs_texture_allocation_cursor >> 8;
        image_address = g_gs_texture_allocation_cursor + GS_PALETTE_SIZE;
        image_block = image_address >> 8;
        uploads = pending_texture_upload_count;
        tex0 = GS_TEX0_BUFFER_WIDTH(1 << ((buffer_width_log2 <= -1) ? 0 : buffer_width_log2));
        tex0 |= image_block;
        width_bits = ((s64)((u64)(u16)texture->width_log2 << 48) >> 22) | (s64)GS_TEX0_PIXELS(GS_PIXELS_8);
        tex0 |= width_bits;
        tex0 |= (s64)((u64)(u16)texture->height_log2 << 48) >> 18;
        palette_bits = GS_TEX0_PALETTE_BLOCK(palette_block);
        palette_bits |= GS_TEX0_HAS_ALPHA;
        width_log2 += texture->height_log2;
        tex0 |= palette_bits;
        tex0 |= GS_TEX0_LOAD_PALETTE;
        g_gs_texture_allocation_cursor = image_address + (1 << width_log2);
        texture->tex0 = tex0;
        if (uploads < MAX_TEXTURE_UPLOADS) {
            upload = &pending_texture_uploads[uploads];
            upload->clut_data = level_texture_payload_address + texture->palette * 16;
            upload->cbp = palette_block;
            upload->unk_04 = 0;
            *(s32 *)((u8 *)pending_texture_uploads + uploads * 16 + 8) = /* KEPT: image_data */
                level_texture_payload_address + texture->image * 16;
            upload->tw = (u8)texture->width_log2;
            upload->th = (u8)texture->height_log2;
            upload->tbp = image_block;
            pending_texture_upload_count = uploads + 1;
        }
    }
    return effect_texture_definitions[index].tex0;
}

/* ---- Lists of draw callbacks ---- */

#define DRAW_CALLBACKS 64 /* in each list */

/* Functions that draw something in this frame, in four lists for four moments of it. */
typedef void (*DrawCallback)(void *);
extern DrawCallback draw_callback_funcs[];
extern void *draw_callback_args[];
extern DrawCallback draw_callback2_funcs[];
extern void *draw_callback2_args[];
extern DrawCallback draw_callback3_funcs[];
extern void *draw_callback3_args[];
extern DrawCallback draw_callback4_funcs[];
extern void *draw_callback4_args[];

/* Calls fn(arg) with the effects of this frame. */
void AddDrawCallback(DrawCallback fn, void *arg) {
    int count = draw_callback_count;
    if (count < DRAW_CALLBACKS) {
        draw_callback_funcs[count] = fn;
        draw_callback_args[count] = arg;
        draw_callback_count = count + 1;
    }
}

/* Draws the effects of the first list. */
void run_draw_callbacks(void) {
    int i;
    for (i = 0; i < draw_callback_count; i++) {
        draw_callback_funcs[i](draw_callback_args[i]);
    }
}

/* Draws what comes between the ties and the shrubs. */
void dispatch_callback_list_2(void) {
    int i;
    for (i = 0; i < draw_callback3_count; i++) {
        draw_callback3_funcs[i](draw_callback3_args[i]);
    }
}

/* Draws what comes before the mobys. */
void dispatch_callback_list_3(void) {
    int i;
    for (i = 0; i < draw_callback4_count; i++) {
        draw_callback4_funcs[i](draw_callback4_args[i]);
    }
}

/* Calls fn(arg) after the parts of this frame. */
void add_draw_callback_after_particles(DrawCallback fn, void *arg) {
    int count = draw_callback2_count;
    if (count < DRAW_CALLBACKS) {
        draw_callback2_funcs[count] = fn;
        draw_callback2_args[count] = arg;
        draw_callback2_count = count + 1;
    }
}

/* Draws what comes after the parts. */
void dispatch_callback_list_4(void) {
    int i;
    for (i = 0; i < draw_callback2_count; i++) {
        draw_callback2_funcs[i](draw_callback2_args[i]);
    }
}

/* ---- Spots of light ---- */

/* A spot of light on the ground or a wall. */
typedef struct LightSpot {
    QuadCorner pos; /* w is how large it is */
    QuadCorner normal;
} LightSpot;
extern QuadCorner light_quad_vertex_template[4]; /* x, y, then the place in the texture */
extern LightSpot effect_quad_entries[];

/* GetEffectTex with the 64 bits that it returns. Other files have it with 32. */

/* Draws the spots of light. Each corner is moved along the normal so that the quad lies flat on it. */
void draw_light_quads(void) {
    CornerQuad quad;
    QuadCorner normal;
    int i;
    int j;

    quad.tex0 = GetEffectTex(EFFECT_TEXTURE_LIGHT);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_EDGE;
    quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_MIX;
    for (j = 0; j < 4; j++) {
        quad.uv[j][0] = light_quad_vertex_template[j].f[2];
        quad.uv[j][1] = light_quad_vertex_template[j].f[3];
        quad.color[j] = 0x40808080;
    }
    for (i = 0; i < effect_quad_count; i++) {
        float size;
        int k;

        qcopy(&normal, &effect_quad_entries[i].normal);
        fast_vec_normalize(&normal, &normal, 1.0f);
        size = effect_quad_entries[i].pos.f[3];
        for (k = 0; k < 4; k++) {
            float x = light_quad_vertex_template[k].f[0];
            float normal_x = normal.f[0];
            float y = light_quad_vertex_template[k].f[1];
            float along = x * normal_x + y * normal.f[1];

            qcopy(&quad.corner[k], &effect_quad_entries[i].pos);
            quad.corner[k].f[0] += (x - normal_x * along) * size;
            quad.corner[k].f[1] += (y - normal.f[1] * along) * size;
            quad.corner[k].f[2] -= normal.f[2] * along * size;
        }
        draw_world_quad_packet(&quad, 0, 0);
    }
}

/* ---- Fades, subtitles and colours over the whole screen ---- */

extern int game_frame_counter MACRO_ADDR;
extern char second_clear_packet[];

/* Takes some frames to make the picture black, and waits for them. */
void FadeToBlack(int frames) {
    int frames_left;
    int brightness;

    VU1_syncChain(CHAIN_END);
    sce_gs_sync_v(0);
    game_frame_counter = game_frame_counter + 1;
    VU1_initChain();
    frames_left = frames - 1;

    if (frames_left >= 0) {
        do {
            PutDrawBufferLarge();
            clear_large_picture();
            emit_rgba_draw_packet(0, 0, 0, 128);
            PutDrawBufferSmall();

            brightness = (frames_left << 7) / (frames_left + 1);
            frames_left--;

            VU1_addGSregister(GS_REG_RGBAQ, (long)(128 - brightness) << 24);

            g_render_packet_cursor[0] = DMA_REF(20);
            g_render_packet_cursor[1] = (int)second_clear_packet;
            g_render_packet_cursor[2] = 0;
            g_render_packet_cursor[3] = VIF_DIRECT(20);
            g_render_packet_cursor += 4;

            VU1_syncChain(CHAIN_END);
            sce_gs_sync_v(0);
            game_frame_counter = game_frame_counter + 1;
            VU1_sendChain();
            VU1_swapChain();
        } while (frames_left >= 0);
    }

    VU1_syncChain(CHAIN_END);
    sce_gs_sync_v(0);
    game_frame_counter = game_frame_counter + 1;
    VU1_initChain();
    PutDrawBufferLarge();
    clear_large_picture();
}

extern CutsceneState render_sequence;
#define SUBTITLE_COLOR 0x80B0B0B0
extern int g_game_language MACRO_ADDR;
extern void FontSetWindow(void *, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8);
/* KEPT: other argument types. */
extern void font_print_window_regular_l(void *, long, char *, int) __asm__("func_001F7560");
extern void DrawUIFrame(int, int, int, int, int);

/* Draws the subtitle for this moment of the cutscene. The text is measured first, then comes the frame, then the
   text. The bottom of the frame stays 20 lines above the end of the screen. */
void draw_subtitles(void) {
    Subtitle *subtitle;
    int language;
    int text;

    if (render_sequence.subtitles == 0) {
        return;
    }
    language = g_game_language;
    text = (language >= 2 && language <= 5) ? language - 1 : 0;
    for (subtitle = render_sequence.subtitles; subtitle->start >= 0; subtitle++) {
        if (render_sequence.frame < subtitle->start) {
            continue;
        }
        if (subtitle->end < render_sequence.frame) {
            continue;
        }
        {
            FontWindow win;
            short width, height;
            int half_width, half_height;

            FontSetWindow(&win, 200, 520, 40, 472, 256, SCREEN.height - 56, 18,
                          FONT_WINDOW_CENTER_X | FONT_WINDOW_CENTER_Y | FONT_WINDOW_MEASURE);
            font_print_window_regular_l(&win, SUBTITLE_COLOR, (char *)render_sequence.subtitles + subtitle->text[text],
                                        -1);
            win.y = SCREEN.height - 60;
            width = win.text_width;
            height = win.text_height;
            half_height = (height >> 1) + 5;
            half_width = (width >> 1) + 10;
            if (win.y + half_height > SCREEN.height - 20) {
                win.y = SCREEN.height - 20 - half_height;
            }
            DrawUIFrame(win.y - half_height, win.y + half_height, 256 - half_width, 256 + half_width, 96);
            win.flags &= ~FONT_WINDOW_MEASURE;
            font_print_window_regular_l(&win, SUBTITLE_COLOR, (char *)render_sequence.subtitles + subtitle->text[text],
                                        -1);
            return;
        }
    }
}

#define SCREEN_FRONT 0xFFFFF0 /* a depth in front of the whole level */

extern char rect_overlay_gif_regs_a[];
extern char rect_overlay_gif_regs_b[];

#define LETTERBOX_LINES 24
#define LETTERBOX_DEPTH ((long)0xFFFFF3 << 32)

/* Draws the black bars of the cutscenes at the top and the bottom of the screen. They move in and out one line in
   each frame. */
void draw_letterbox_bars(void) {
    int height;

    if (letterbox_enabled != 0) {
        if (letterbox_bar_height < LETTERBOX_LINES) {
            letterbox_bar_height++;
        }
    } else {
        if (letterbox_bar_height == 0) {
            return;
        }
        letterbox_bar_height--;
    }
    height = letterbox_bar_height;
    if (height == 0) {
        return;
    }
    height <<= 4;
    g_render_packet_cursor[0] = DMA_CNT(7);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(7);
    {
        int *base = g_render_packet_cursor;
        g_render_packet_cursor = base + 4;
        qcopy(g_render_packet_cursor, rect_overlay_gif_regs_a);
        SET_LAST_GIF_COUNT(base + 4, 1);
    }
    {
        int *base = g_render_packet_cursor;
        long *p;
        g_render_packet_cursor = base + 4;
        p = (long *)g_render_packet_cursor;
        p[0] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_UV;
        p[1] = 0x80000000;
    }
    {
        int *base = g_render_packet_cursor;
        g_render_packet_cursor = base + 4;
        qcopy(g_render_packet_cursor, rect_overlay_gif_regs_b);
        SET_LAST_GIF_COUNT(base + 4, 8);
    }
    {
        int *base = g_render_packet_cursor;
        long *p;
        g_render_packet_cursor = base + 4;
        p = (long *)g_render_packet_cursor;
        p[0] = SCREEN.left | ((long)SCREEN.top << 16) | LETTERBOX_DEPTH;
        p[1] = SCREEN.left | ((long)(SCREEN.top + height) << 16) | LETTERBOX_DEPTH;
        p[2] = SCREEN.right | ((long)SCREEN.top << 16) | LETTERBOX_DEPTH;
        p[3] = SCREEN.right | ((long)(SCREEN.top + height) << 16) | LETTERBOX_DEPTH;
        p[4] = SCREEN.right | ((long)SCREEN.bottom << 16) | LETTERBOX_DEPTH;
        p[5] = SCREEN.right | ((long)(SCREEN.bottom - height) << 16) | LETTERBOX_DEPTH;
        p[6] = SCREEN.left | ((long)SCREEN.bottom << 16) | LETTERBOX_DEPTH;
        p[7] = SCREEN.left | ((long)(SCREEN.bottom - height) << 16) | LETTERBOX_DEPTH;
    }
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 64);
}

/* A colour over the whole screen, and stripes of two other colours in turn. */
typedef struct ScreenStripes {
    ScreenTint all; /* 0x00 */
    int height_a; /* 0x10 */
    int color_a;
    long blend_a;
    int height_b; /* 0x20 */
    int color_b;
    long blend_b;
} ScreenStripes;
extern int screen_color_effect_now SDATA(screen_color_effect_now); /* Stripes * */
extern void DrawRectOverlay_FiiiiUl(int, int, int, int, unsigned long);

#define STRIPES (*(ScreenStripes **)&screen_color_effect_now)
#define GS_BLEND_BITS 0xFF000000FFL /* all that ALPHA has */
#define HAS_ALPHA(color) ((color) & 0xFF000000)

/* Draws a colour over the whole screen, then stripes of two other colours. A colour with no alpha is left out.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
void draw_screen_effect(void) {
    int y;
    short height;
    long mask;
    int color;
    long blend;
    int color_a;
    long blend_a;
    int color_b;
    long blend_b;

    y = 0;
    height = fs_aa_buffer.display_height;
    blend = STRIPES->all.blend;
    if (blend != 0) {
        VU1_addGSregister(GS_REG_ALPHA, blend & GS_BLEND_BITS);
    }
    color = STRIPES->all.color.rgba;
    if (HAS_ALPHA(color)) {
        DrawRectOverlay_FiiiiUl(0, height, 0, fs_aa_buffer.display_width, (unsigned long)((long)color << 32) >> 32);
    }
    if (height > 0) {
        mask = GS_BLEND_BITS;
        do {
            blend_a = STRIPES->blend_a;
            if (blend_a != 0) {
                VU1_addGSregister(GS_REG_ALPHA, blend_a & mask);
            }
            color_a = STRIPES->color_a;
            if (HAS_ALPHA(color_a)) {
                DrawRectOverlay_FiiiiUl(y, (y + STRIPES->height_a < height - 1) ? y + STRIPES->height_a : height - 1, 0,
                                        fs_aa_buffer.display_width, (unsigned long)((long)color_a << 32) >> 32);
            }
            y = y + STRIPES->height_a;
            blend_b = STRIPES->blend_b;
            if (blend_b != 0) {
                VU1_addGSregister(GS_REG_ALPHA, blend_b & mask);
            }
            color_b = STRIPES->color_b;
            if (HAS_ALPHA(color_b)) {
                DrawRectOverlay_FiiiiUl(y, (y + STRIPES->height_b < height - 1) ? y + STRIPES->height_b : height - 1, 0,
                                        fs_aa_buffer.display_width, (unsigned long)((long)color_b << 32) >> 32);
            }
            y = y + STRIPES->height_b;
        } while (y < height);
    }
}

#undef STRIPES

/* Draws a colour over all that has been drawn so far, without a change to the depths. */
void draw_fogged_fullscreen_sprite(char *tint_data) {
    ScreenTint *tint = (ScreenTint *)tint_data;
    long blend = tint->blend;

    if (blend != 0) {
        VU1_addGSregister(GS_REG_ALPHA, blend & GS_BLEND_BITS);
    }
    if (HAS_ALPHA(tint->color.rgba) != 0) {
        VU1_addGSregister(GS_REG_ZBUF, (depth_buffer_address >> 13) | GS_DEPTH_24_BITS | GS_DEPTH_NOT_WRITTEN);
        DrawRectOverlay_FiiiiUl(0, fs_aa_buffer.display_height, 0, fs_aa_buffer.display_width, tint->color.rgba);
        VU1_addGSregister(GS_REG_ZBUF, GS_ZBUF_24(depth_buffer_address));
    }
    if (tint->blend != 0) {
        VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    }
}

/* Draws a colour over the whole screen. */
void emit_rgba_draw_packet(int red, int green, int blue, int alpha) {
    VU1_addGSregister(GS_REG_RGBAQ, (long)red | ((long)green << 8) | ((long)blue << 16) | ((long)alpha << 24));
    g_render_packet_cursor[0] = DMA_REF(20);
    g_render_packet_cursor[1] = (int)first_clear_packet;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(20);
    g_render_packet_cursor += 4;
}

/* ---- Rectangles and pictures ---- */

/* Draws a rectangle of one colour on the screen. */
void DrawRectOverlay_FiiiiUl(int y0, int y1, int x0, int x1, unsigned long color) {
    g_render_packet_cursor[0] = DMA_CNT(5);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(5);
    {
        int *base = g_render_packet_cursor;
        g_render_packet_cursor = base + 4;
        qcopy(g_render_packet_cursor, rect_overlay_gif_regs_a);
        SET_LAST_GIF_COUNT(base + 4, 1);
    }
    {
        int *base = g_render_packet_cursor;
        long *p;
        g_render_packet_cursor = base + 4;
        p = (long *)g_render_packet_cursor;
        p[0] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_BLEND | GS_PRIM_UV;
        p[1] = color;
    }
    {
        int *base = g_render_packet_cursor;
        g_render_packet_cursor = base + 4;
        qcopy(g_render_packet_cursor, rect_overlay_gif_regs_b);
        SET_LAST_GIF_COUNT(base + 4, 4);
    }
    {
        int *base = g_render_packet_cursor;
        long *p;
        g_render_packet_cursor = base + 4;
        p = (long *)g_render_packet_cursor;
        p[0] = GS_XYZ(SCREEN_X(x0 * 16), SCREEN_Y(y0 * 16), SCREEN_FRONT);
        p[1] = GS_XYZ(SCREEN_X(x1 * 16), SCREEN_Y(y0 * 16), SCREEN_FRONT);
        p[2] = GS_XYZ(SCREEN_X(x0 * 16), SCREEN_Y(y1 * 16), SCREEN_FRONT);
        p[3] = GS_XYZ(SCREEN_X(x1 * 16), SCREEN_Y(y1 * 16), SCREEN_FRONT);
    }
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 32);
}

LINKER_REMNANT("asm/remnants/text", func_001F57F8);

extern char textured_quad_header[];

/* Draws a part of a texture on the screen: from (u, v) to (u + uw, v + vh). */
void DrawTexturedQuad(int x, int y, int width, int height, int u, int v, int u_width, int v_height, unsigned long color,
                      unsigned long tex0) {
    int x0 = x * 16 + g_screen_extent[4] - 8;
    int x1 = (x + width) * 16 + g_screen_extent[4] - 8;
    int y0 = y * 16 + g_screen_extent[5] - 8;
    int y1 = (y + height) * 16 + g_screen_extent[5] - 8;
    int u_right = (u + u_width) * 16;
    int u_left = u * 16;
    int v_bottom = v + v_height;
    long *p;
    int *base;

    g_render_packet_cursor[0] = DMA_CNT(7);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(7);
    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    qcopy(base + 4, textured_quad_header);
    p = (long *)(base + 8);
    g_render_packet_cursor = base + 8;
    p[0] = tex0;
    p[1] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    p[2] = color;
    p[3] = (v << 20) + u_left;
    p[4] = GS_XYZ(x0, y0, SCREEN_FRONT);
    p[5] = (v << 20) + u_right;
    p[6] = GS_XYZ(x1, y0, SCREEN_FRONT);
    p[7] = (v_bottom << 20) + u_left;
    p[8] = GS_XYZ(x0, y1, SCREEN_FRONT);
    p[9] = (v_bottom << 20) + u_right;
    p[10] = GS_XYZ(x1, y1, SCREEN_FRONT);
    p[11] = 0;
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 96);
}

/* As DrawTexturedQuad, but the place on the screen may be a part of a pixel. */
void append_subpixel_textured_screen_quad(float x, float y, float width, float height, int u, int v, int u_width,
                                          int v_height, unsigned long color, unsigned long tex0) {
    int x0 = truncate_float_to_s32(x * 16.0f) + g_screen_extent[4] - 8;
    int x1 = truncate_float_to_s32((x + width) * 16.0f) + g_screen_extent[4] - 8;
    int y0 = truncate_float_to_s32(y * 16.0f) + g_screen_extent[5] - 8;
    int y1 = truncate_float_to_s32((y + height) * 16.0f) + g_screen_extent[5] - 8;
    int u_right = (u + u_width) * 16;
    int u_left = u * 16;
    int v_bottom = v + v_height;
    long *p;
    int *base;

    g_render_packet_cursor[0] = DMA_CNT(7);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(7);
    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    qcopy(base + 4, textured_quad_header);
    p = (long *)(base + 8);
    g_render_packet_cursor = base + 8;
    p[0] = tex0;
    p[1] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    p[2] = color;
    p[3] = (v << 20) + u_left;
    p[4] = GS_XYZ(x0, y0, SCREEN_FRONT);
    p[5] = (v << 20) + u_right;
    p[6] = GS_XYZ(x1, y0, SCREEN_FRONT);
    p[7] = (v_bottom << 20) + u_left;
    p[8] = GS_XYZ(x0, y1, SCREEN_FRONT);
    p[9] = (v_bottom << 20) + u_right;
    p[10] = GS_XYZ(x1, y1, SCREEN_FRONT);
    p[11] = 0;
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 96);
}

extern char textured_rectangle_packet_header_template[];

/* About what can be on the screen, in 1/16 of a pixel. */
#define GS_XY_START 28672
#define GS_XY_END 36864

/* As append_subpixel_textured_screen_quad, but nothing is drawn when it is not on the screen, and the pixels next to
   this part of the texture never show. */
void emit_textured_rectangle(float x, float y, float width, float height, int u, int v, int u_width, int v_height,
                             unsigned long color, unsigned long tex0) {
    int x0 = truncate_float_to_s32(x * 16.0f) + g_screen_extent[4] - 8;
    int x1 = truncate_float_to_s32((x + width) * 16.0f) + g_screen_extent[4] - 8;
    int y0 = truncate_float_to_s32(y * 16.0f) + g_screen_extent[5] - 8;
    int y1 = truncate_float_to_s32((y + height) * 16.0f) + g_screen_extent[5] - 8;
    int u_right;
    int u_left;
    int v_bottom;
    int u_end;
    long *p;
    int *base;

    if (x0 > GS_XY_END || x1 < GS_XY_START || y0 > GS_XY_END || y1 < GS_XY_START) {
        return;
    }
    g_render_packet_cursor[0] = DMA_CNT(8);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(8);
    u_end = u + u_width;
    v_bottom = v + v_height;
    u_left = u * 16;
    u_right = u_end * 16;
    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    qcopy(base + 4, textured_rectangle_packet_header_template);
    p = (long *)(base + 8);
    g_render_packet_cursor = base + 8;
    p[0] = tex0;
    p[1] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    p[2] = GS_CLAMP_REGION(u, u_end, v, v_bottom);
    p[3] = color;
    p[4] = (v << 20) + u_left;
    p[5] = GS_XYZ(x0, y0, SCREEN_FRONT);
    p[6] = (v << 20) + u_right;
    p[7] = GS_XYZ(x1, y0, SCREEN_FRONT);
    p[8] = (v_bottom << 20) + u_left;
    p[9] = GS_XYZ(x0, y1, SCREEN_FRONT);
    p[10] = (v_bottom << 20) + u_right;
    p[11] = GS_XYZ(x1, y1, SCREEN_FRONT);
    p[12] = GS_CLAMP_EDGE;
    p[13] = 0;
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 112);
}

/* KEPT: as another type here. */
extern ScreenExtent g_screen_extent_r __asm__("D_0013E600");
extern union PacketCursor g_render_packet_cursor_r __asm__("D_00161000") MACRO_ADDR;

/* Draws a texture on the screen, turned by `angle` around a point of it (pivot_u and pivot_v, 0 to 1, as a part
   of the size from the right edge and from the edge where the texture ends). It can be mirrored.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/rendering/append_rotated_sprite_quad.c, append_rotated_sprite_quad. */
void append_rotated_sprite_quad(f32 center_x, f32 center_y, f32 quad_width, f32 quad_height, f32 angle,
                                s32 texture_width, s32 texture_height, s64 texture_tex0, s64 z_and_fog, s32 color,
                                u8 flip_u, u8 flip_v, f32 pivot_u, f32 pivot_v) {
    Vec4f vertical_edge;
    Vec4f horizontal_edge;
    Vec4f center;
    Vec4f temporary;
    Vec4f top_left;
    Vec4f top_right;
    Vec4f bottom_left;
    Vec4f bottom_right;
    struct DmaTag *tag;
    u64 *packet_words;
    s32 texture_left;
    s32 texture_right;
    s32 texture_top;
    s32 texture_bottom;
    f32 inverse_pivot_u;
    f32 inverse_pivot_v;

    if (flip_u != 0) {
        texture_left = ((u32)texture_width << 4);
        texture_right = 16;
    } else {
        texture_right = ((u32)texture_width << 4);
        texture_left = 16;
    }
    if (flip_v != 0) {
        texture_top = ((u32)texture_height << 20);
        texture_bottom = 0x100000;
    } else {
        texture_bottom = ((u32)texture_height << 20);
        texture_top = 0x100000;
    }
    center.x = center_x;
    center.y = center_y;
    inverse_pivot_v = 1.0f - pivot_v;
    vertical_edge.x = quad_height * FastSin(angle);
    vertical_edge.y = quad_height * FastCos(angle);
    horizontal_edge.x = quad_width * FastCos(angle);
    horizontal_edge.y = -quad_width * FastSin(angle);
    inverse_pivot_u = 1.0f - pivot_u;
    FastVecScale(&temporary, &vertical_edge, inverse_pivot_v);
    FastVecAdd(&top_left, &center, &temporary);
    FastVecScale(&temporary, &horizontal_edge, inverse_pivot_u);
    FastVecSub(&top_left, &top_left, &temporary);
    FastVecScale(&temporary, &vertical_edge, inverse_pivot_v);
    FastVecAdd(&top_right, &center, &temporary);
    FastVecScale(&temporary, &horizontal_edge, pivot_u);
    FastVecAdd(&top_right, &top_right, &temporary);
    FastVecScale(&temporary, &vertical_edge, pivot_v);
    FastVecSub(&bottom_left, &center, &temporary);
    FastVecScale(&temporary, &horizontal_edge, inverse_pivot_u);
    FastVecSub(&bottom_left, &bottom_left, &temporary);
    FastVecScale(&temporary, &vertical_edge, pivot_v);
    FastVecSub(&bottom_right, &center, &temporary);
    FastVecScale(&temporary, &horizontal_edge, pivot_u);
    FastVecAdd(&bottom_right, &bottom_right, &temporary);
    g_render_packet_cursor_r.tag->tag = DMA_CNT(7);
    g_render_packet_cursor_r.tag->addr = 0;
    g_render_packet_cursor_r.tag->vif0 = 0;
    g_render_packet_cursor_r.tag->vif1 = VIF_DIRECT(7);
    tag = g_render_packet_cursor_r.tag;
    packet_words = (u64 *)(tag + 1);
    g_render_packet_cursor_r.tag = tag + 1;
    packet_words[0] = GIF_REGLIST_END(11);
    packet_words[1] = GS_REGS_QUAD;
    packet_words[2] = texture_tex0;
    packet_words[3] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    packet_words[4] = color;
    packet_words[5] = texture_left | texture_top;
    packet_words[6] = (truncate_float_to_s32(top_left.x * 16.0f) + g_screen_extent_r.left - 8) |
                      ((u64)(truncate_float_to_s32(top_left.y * 16.0f) + g_screen_extent_r.top - 8) << 16) |
                      ((u64)z_and_fog << 32);
    packet_words[7] = texture_right | texture_top;
    packet_words[8] = (truncate_float_to_s32(top_right.x * 16.0f) + g_screen_extent_r.left - 8) |
                      ((u64)(truncate_float_to_s32(top_right.y * 16.0f) + g_screen_extent_r.top - 8) << 16) |
                      ((u64)z_and_fog << 32);
    packet_words[9] = texture_left | texture_bottom;
    packet_words[10] = (truncate_float_to_s32(bottom_left.x * 16.0f) + g_screen_extent_r.left - 8) |
                       ((u64)(truncate_float_to_s32(bottom_left.y * 16.0f) + g_screen_extent_r.top - 8) << 16) |
                       ((u64)z_and_fog << 32);
    packet_words[11] = texture_right | texture_bottom;
    packet_words[12] = (truncate_float_to_s32(bottom_right.x * 16.0f) + g_screen_extent_r.left - 8) |
                       ((u64)(truncate_float_to_s32(bottom_right.y * 16.0f) + g_screen_extent_r.top - 8) << 16) |
                       ((u64)z_and_fog << 32);
    packet_words[13] = 0;
    g_render_packet_cursor_r.tag = (struct DmaTag *)((u8 *)g_render_packet_cursor_r.tag + 112);
}

LINKER_REMNANT("asm/remnants/text", func_001F62C0);

/* Draws the dark box behind a text, with round corners. The first two are top and bottom. */
void DrawUIFrame(int top, int bottom, int left, int right, int alpha) {
    int color = (alpha << 24) | 0x40404;

    DrawRectOverlay_FiiiiUl(top, bottom, left, right, color);
    DrawRectOverlay_FiiiiUl(top + 1, bottom - 1, left - 2, left, color);
    DrawRectOverlay_FiiiiUl(top + 2, bottom - 2, left - 3, left - 2, color);
    DrawRectOverlay_FiiiiUl(top + 4, bottom - 4, left - 4, left - 3, color);
    DrawRectOverlay_FiiiiUl(top + 1, bottom - 1, right, right + 2, color);
    DrawRectOverlay_FiiiiUl(top + 2, bottom - 2, right + 2, right + 3, color);
    DrawRectOverlay_FiiiiUl(top + 4, bottom - 4, right + 3, right + 4, color);
}

/* Draws a dark box and eight pieces of an outline around it. */
void draw_outlined_rect(int top, int bottom, int left, int right, int color) {
    int dark;
    int t0, t1, t2;
    int t_a0m5, t4, t5;
    int t_a0p3, t6, t_a2m3;
    int t_a1p3, t3, t_a3p1;

    dark = (color & (int)0xFF000000) | 4;
    DrawRectOverlay_FiiiiUl(top, bottom, left, right, dark);

    t0 = top + 1;
    t1 = left + 3;
    t2 = right + 5;
    DrawRectOverlay_FiiiiUl(top - 1, t0, t1, t2, color);

    t_a0m5 = top - 5;
    t4 = left - 1;
    t5 = right - 3;
    DrawRectOverlay_FiiiiUl(top - 3, t_a0m5, t4, t5, color);

    t3 = bottom - 3;
    DrawRectOverlay_FiiiiUl(t_a0m5, t3, t4, left + 1, color);

    t_a0p3 = top + 3;
    t6 = bottom + 1;
    t_a2m3 = left - 3;
    DrawRectOverlay_FiiiiUl(t_a0p3, t6, t_a2m3, left - 5, color);

    DrawRectOverlay_FiiiiUl(bottom - 1, t6, t_a2m3, t5, color);

    t_a1p3 = bottom + 3;
    t_a3p1 = right + 1;
    DrawRectOverlay_FiiiiUl(t_a1p3, bottom + 5, t1, t_a3p1, color);

    DrawRectOverlay_FiiiiUl(t_a0p3, t_a1p3, right - 1, t_a3p1, color);

    DrawRectOverlay_FiiiiUl(t0, t3, right + 3, t2, color);
}

/* ---- Fonts ---- */

extern int font_color_codes_enabled MACRO_ADDR;

/* Characters 8 to 15 in a text change the colour from now on. */
void enable_font_color_codes(void) {
    *(int *)&font_color_codes_enabled = 1;
}

/* They are ignored from now on. */
void disable_font_color_codes(void) {
    *(int *)&font_color_codes_enabled = 0;
}

#define CHAR_COLOR 8 /* 8 to 15: the next characters have colour 0 to 7 of font_palette_colors */
#define CHAR_COLORS 8
#define CHAR_ACCENTED 128 /* 128 to 167: a letter with an accent, which is the character 64 further on */
#define CHAR_ACCENTS 40
#define CHAR_VOICED 189 /* Japanese marks behind a letter */
#define CHAR_HALF_VOICED 190
#define RGB_BITS 0xFFFFFF
#define ALPHA_BITS 0xFF000000

/* Second names that only the text functions of the US and JP version use (src/versions). */
extern void DrawTexturedQuad_r(s32, s32, s32, s32, s32, s32, s32, s32, s64, s64) __asm__("func_001F5800");
extern void emit_textured_rectangle_r(f32, f32, f32, f32, s32, s32, s32, s32, u64, s64) __asm__("func_001F5BB8");

/* A character of a font, and where it is in the texture. The table starts with character 0. */
struct Glyph {
    u8 u;
    u8 v;
    s8 top;
    s8 width; /* 0: the font does not have it */
};

/* How wide a text is, for at most `count` characters. */
int measure_text_width(unsigned char *str, int count, void *glyphs) {
    int width = 0;
    int i = 0;
    unsigned char *p;

    if (count != 0 && *str != 0) {
        p = str;
        do {
            int character = *p;
            int glyph_width;

            i++;
            p++;
            glyph_width = ((struct Glyph *)glyphs)[character].width;
            if (glyph_width != 0) {
                width += glyph_width;
            }
        } while (i != count && *p != 0);
    }
    return width;
}

extern int measure_text_width(unsigned char *, int, void *);

/* How wide a text is in the normal font. */
int measure_text_width_regular(unsigned char *text, int count) {
    return measure_text_width(text, count, normal_font_metrics);
}

/* How wide a text is in the small font. */
int measure_text_width_small(unsigned char *text, int count) {
    return measure_text_width(text, count, small_font_metrics);
}

/* How wide a text is in the large font. */
int measure_text_width_large(unsigned char *text, int count) {
    return measure_text_width(text, count, large_font_metrics);
}

__asm__(".section .text\n\tnop\n\tnop\n");

/* KEPT: the text functions of the US and JP version (src/versions) use these two. */
extern s32 font_window_active_r __asm__("D_0015F5A0") MACRO_ADDR;
extern s32 font_color_codes_gp SDATA(D_0015F59C);
extern s32 font_palette_colors_r[] __asm__("D_0018CBF8");

/* Draws a text on one line. Characters below a space are the buttons of the pad, which are 24 pixels wide and always
   grey.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/ui/text/font_print.c, font_print. */
void FontPrint(s32 x, s32 y, u64 color, u8 *text, s32 character_limit, s64 texture, struct Glyph *glyphs) {
    s32 character_count;
    u8 *cursor;
    u8 character;
    struct Glyph *accent;
    s32 grey;
    s32 grey_color;

    if (font_window_active_r == 0) {
        font_palette_colors_r[0] = color;
    }
    character_count = 0;
    if (character_limit == 0 || *text == 0) {
        return;
    }
    cursor = text;
    do {
        /* The alpha stays the same. */
        if ((u8)(*cursor - CHAR_COLOR) < CHAR_COLORS) {
            if (font_color_codes_gp != 0) {
                color &= ALPHA_BITS;
                color |= font_palette_colors_r[*cursor - CHAR_COLOR] & RGB_BITS;
            }
        } else {
            character = *cursor;
            if (glyphs[character].width != 0) {
                if ((u8)(character + CHAR_ACCENTED) < CHAR_ACCENTS) {
                    accent = (struct Glyph *)(((character + 64) << 2) + (s32)glyphs);
                    DrawTexturedQuad(x + accent->width, y + accent->top, 16, 16, accent->u, accent->v, 16, 16, color,
                                     texture);
                }
                if (*cursor < ' ') {
                    grey = (s32)((color & 0xFF) + ((color >> 8) & 0xFF) + ((color >> 16) & 0xFF)) / 3;
                    grey_color = (s32)(color & ALPHA_BITS);
                    grey_color += grey << 16;
                    grey_color += grey << 8;
                    grey += grey_color;
                    DrawTexturedQuad(x, y + glyphs[*cursor].top, 24, 16, glyphs[*cursor].u, glyphs[*cursor].v, 24, 16,
                                     grey, texture);
                } else if (*cursor > ' ') {
                    DrawTexturedQuad(x, y + glyphs[*cursor].top, 16, 16, glyphs[*cursor].u, glyphs[*cursor].v, 16, 16,
                                     color, texture);
                }
                x += glyphs[*cursor].width;
            }
        }
        character_count++;
        if (character_count == character_limit) {
            break;
        }
        cursor++;
    } while (*cursor != 0);
}

/* Draws a text in the normal font. */
void FontPrintNormal(void *x, void *y, void *color, void *text, void *count) {
    long tex0 = GetEffectTex64(EFFECT_TEXTURE_FONT);

    FontPrint(x, y, color, text, count, tex0, normal_font_metrics);
}

/* Draws a text in the small font. */
void FontPrintSmall(void *x, void *y, void *color, void *text, void *count) {
    long tex0 = GetEffectTex64(EFFECT_TEXTURE_FONT_SMALL);

    FontPrint(x, y, color, text, count, tex0, small_font_metrics);
}

LINKER_REMNANT("asm/remnants/text", func_001F69E8);

extern s32 font_window_active MACRO_ADDR;
extern s32 font_palette_colors[];

void draw_text_scaled(u64 color, u8 *s, f32 x, s32 n, s64 tex, struct Glyph *g, f32 y, f32 scale);

/* Draws a text on one line, in any size and at any part of a pixel.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/audio/music/process_bgm_display_text_event.c, process_bgm_display_text_event. */
void draw_text_scaled(u64 color, u8 *str, f32 x, s32 count, s64 tex0, struct Glyph *glyphs, f32 y, f32 scale) {
    u8 *cursor;
    s32 i;
    f32 size;
    f32 top;
    f32 dx;
    f32 dy;
    struct Glyph *accent;
    s32 grey;
    s32 grey_color;

    if (font_window_active == 0) {
        font_palette_colors[0] = color;
    }
    size = scale * 16.0f;
    i = 0;
    if (count == 0 || *str == 0) {
        return;
    }
    cursor = str;
    do {
        if ((u8)(*cursor - CHAR_COLOR) < CHAR_COLORS) {
            if ((*(s32 *)&font_color_codes_enabled) != 0) {
                color &= ALPHA_BITS;
                color |= font_palette_colors[*cursor - CHAR_COLOR] & RGB_BITS;
            }
        } else if (glyphs[*cursor].width != 0) {
            top = IntToFloat(glyphs[*cursor].top) * scale;
            if ((u8)(*cursor + CHAR_ACCENTED) < CHAR_ACCENTS) {
                accent = (struct Glyph *)(((*cursor + 64) << 2) + (s32)glyphs);
                dx = IntToFloat(accent->width) * scale;
                dy = IntToFloat(accent->top) * scale;
                emit_textured_rectangle(x + dx, y + dy, size, size, accent->u, accent->v, 16, 16, color, (s64)tex0);
            }
            if (*cursor < ' ') {
                grey = (s32)((color & 0xFF) + ((color >> 8) & 0xFF) + ((color >> 16) & 0xFF)) / 3;
                grey_color = (s32)(color & ALPHA_BITS);
                grey_color += grey << 16;
                grey_color += grey << 8;
                grey += grey_color;
                emit_textured_rectangle(x, y + top, scale * 24.0f, scale * 16.0f, glyphs[*cursor].u, glyphs[*cursor].v,
                                        24, 16, grey, (s64)tex0);
            } else if (*cursor > ' ') {
                emit_textured_rectangle(x, y + top, size, size, glyphs[*cursor].u, glyphs[*cursor].v, 16, 16, color,
                                        (s64)tex0);
            }
            x += IntToFloat(glyphs[*cursor].width) * scale;
        }
        i++;
        if (i == count) {
            break;
        }
        cursor++;
    } while (*cursor != 0);
}

LINKER_REMNANT("asm/remnants/text", func_001F6CE0);

extern int measure_text_width_regular(unsigned char *, int);
extern int measure_text_width_small(unsigned char *, int);

/* Draws a text in the normal font that ends at x. */
void font_print_right(char *x, void *y, void *color, unsigned char *text, int count) {
    char *left = x - measure_text_width_regular(text, count);
    long tex0 = GetEffectTex64(EFFECT_TEXTURE_FONT);

    FontPrint(left, y, color, text, count, tex0, normal_font_metrics);
}

/* Draws a text in the small font that ends at x. */
void font_print_right_small(char *x, void *y, void *color, unsigned char *text, int count) {
    char *left = x - measure_text_width_small(text, count);
    long tex0 = GetEffectTex64(EFFECT_TEXTURE_FONT_SMALL);

    FontPrint(left, y, color, text, count, tex0, small_font_metrics);
}

/* Draws a text in the large font that ends at x. */
void font_print_right_large(char *x, void *y, void *color, unsigned char *text, int count) {
    char *left = x - measure_text_width_large(text, count);
    long tex0 = GetEffectTex64(EFFECT_TEXTURE_FONT_LARGE);

    FontPrint(left, y, color, text, count, tex0, large_font_metrics);
}

/* Draws a text in the normal font with its middle at x. Returns where it starts. */
int FontPrintCenter(int x, int y, int color, int text, int count) {
    int left = x - (measure_text_width_regular((unsigned char *)text, count) >> 1);
    long tex0 = GetEffectTex64(EFFECT_TEXTURE_FONT);

    FontPrint(left, y, color, (void *)text, count, tex0, normal_font_metrics);
    return left;
}

/* Draws a text in the small font with its middle at x. */
int FontPrintCenterSmall(int x, int y, int color, int text, int count) {
    int left = x - (measure_text_width_small((unsigned char *)text, count) >> 1);
    long tex0 = GetEffectTex64(EFFECT_TEXTURE_FONT_SMALL);

    FontPrint(left, y, color, (void *)text, count, tex0, small_font_metrics);
    return left;
}

/* Draws a text in the large font with its middle at x. */
int FontPrintCenterLarge(int x, int y, int color, int text, int count) {
    int left = x - (measure_text_width_large((unsigned char *)text, count) >> 1);
    long tex0 = GetEffectTex64(EFFECT_TEXTURE_FONT_LARGE);

    FontPrint(left, y, color, (void *)text, count, tex0, large_font_metrics);
    return left;
}

#define FONT_WINDOW_LINES 32

/* Draws a text in a box, with as many lines as it needs. When the last line would be much shorter than the others, it
   makes all lines shorter, as long as no new line comes. */
void FontPrintWindow(void *window_data, long color, void *text_data, int count, long tex0, unsigned char *glyphs) {
    FontWindow *window = (FontWindow *)window_data;
    unsigned char *text = (unsigned char *)text_data;
    short line_start[FONT_WINDOW_LINES];
    short line_end[FONT_WINDOW_LINES];
    short line_color[FONT_WINDOW_LINES];
    int max_width, full_width, lines, i, line_break, width, color_code, first_lines, last_width, balanced;
    int line, y, flags, glyph_width, c;

    VU1_setScissor(window->left, window->right - 1, window->top, window->bottom - 1);
    font_window_active = 1;
    if ((window->flags ^ FONT_WINDOW_CENTER_X) & FONT_WINDOW_CENTER_X) {
        max_width = window->right - window->x;
    } else {
        int l = window->x;
        int a = window->right - l;
        max_width = l - window->left;
        if (a < max_width)
            max_width = a;
        max_width = max_width * 2;
    }
    full_width = max_width;
    color_code = 0;
    balanced = 0;
    first_lines = 0;
    last_width = 0;

    for (;;) {
        lines = 0;
        i = 0;
        if (count != 0 && text[0] != 0) {
            for (;;) {
                line_start[lines] = i;
                line_color[lines] = color_code;
                width = 0;
                line_break = i;
                {
                    while (width < max_width) {
                        if (text[i] == ' ' || text[i] < 16)
                            line_break = i;
                        if (*(int *)&font_color_codes_enabled != 0 &&
                            (unsigned char)(text[i] - CHAR_COLOR) < CHAR_COLORS)
                            color_code = text[i] - CHAR_COLOR;
                        if (text[i] < 2)
                            break;
                        glyph_width = ((struct Glyph *)glyphs)[text[i]].width;
                        i++;
                        if (glyph_width != 0)
                            width += glyph_width;
                    }
                }
                line_end[lines] = line_break;
                if ((short)line_break == line_start[lines])
                    line_end[lines] = i;
                i = line_end[lines];
                if (text[i] == ' ' || text[i] < 16)
                    line_end[lines] = line_end[lines] - 1;
                lines++;
                if (text[i] == 0) {
                    last_width = width;
                    break;
                }
                i++;
                if (i == count || text[i] == 0)
                    break;
            }
        }
        if (balanced || lines < 2)
            break;
        if (first_lines == 0)
            first_lines = lines;
        if (first_lines < lines) {
            max_width = full_width;
            balanced = 1;
            continue;
        }
        if (last_width < max_width / 3) {
            max_width -= 16;
            continue;
        }
        break;
    }

    {
        FontWindow *win = window;
        int length, width;
        win->text_width = 0;
        y = win->y;
        win->text_height = lines * win->line_height;
        if (win->flags & FONT_WINDOW_CENTER_Y)
            y -= (lines * win->line_height) >> 1;
        for (line = 0; line < lines; line++, y += win->line_height) {
            if (y + win->line_height < win->top)
                continue;
            if (win->bottom < y)
                continue;
            length = line_end[line] - line_start[line] + 1;
            width = measure_text_width(text + line_start[line], length, glyphs);
            if (win->text_width < width)
                win->text_width = width;
            if (win->flags & FONT_WINDOW_MEASURE)
                continue;
            font_palette_colors[0] = color;
            if (win->flags & FONT_WINDOW_SUBPIXEL) {
                float x;
                if (win->flags & FONT_WINDOW_CENTER_X)
                    x = (win->x - (width >> 1)) + win->x_part * (1.0f / 16.0f);
                else
                    x = win->x + win->x_part * (1.0f / 16.0f);
                draw_text_scaled(font_palette_colors[line_color[line]], text + line_start[line], x, length, tex0,
                                 (struct Glyph *)glyphs, y + win->y_part * (1.0f / 16.0f), 1.0f);
            } else if (win->flags & FONT_WINDOW_CENTER_X) {
                FontPrint(win->x - (width >> 1), y, font_palette_colors[line_color[line]], text + line_start[line],
                          length, tex0, glyphs);
            } else {
                FontPrint(win->x, y, font_palette_colors[line_color[line]], text + line_start[line], length, tex0,
                          glyphs);
            }
        }
    }
    font_window_active = 0;
    VU1_setScissor(0, SCREEN.width - 1, 0, SCREEN.height - 1);
}

/* Draws a text in a box, in the normal font. */
void font_print_window_regular(void *window, void *color, void *text, void *count) {
    int tex0 = GetEffectTex(EFFECT_TEXTURE_FONT);

    FontPrintWindow(window, color, text, count, tex0, normal_font_metrics);
}

/* Draws a text in a box, in the small font. */
void font_print_window_small(void *window, void *color, void *text, void *count) {
    int tex0 = GetEffectTex(EFFECT_TEXTURE_FONT_SMALL);

    FontPrintWindow(window, color, text, count, tex0, small_font_metrics);
}

LINKER_REMNANT("asm/remnants/text", func_001F7640);

/* Sets the box for a text of more than one line. */
void FontSetWindow(void *window_data, int top, int bottom, int left, int right, int x, int y, int line_height,
                   int flags) {
    FontWindow *window = (FontWindow *)window_data;
    window->top = top;
    window->bottom = bottom;
    window->left = left;
    window->right = right;
    window->x = x;
    window->y = y;
    window->line_height = line_height;
    window->flags = flags;
    window->text_width = 0;
    window->text_height = 0;
    window->x_part = 0;
    window->y_part = 0;
}

/* ---- Getting ready to draw ---- */

extern int frame_size[];
#define FRAME_ROW_SIZE 2048 /* 512 pixels of 32 bits */
#define UPLOAD_ROWS 128 /* at a time */

/* The packet cursor and VU1_texFlush as this function uses them. The old versions have them at places that the tools do
   not find from here. */
#if defined(VERSION_US)
extern union PacketCursor upload_packet_cursor __asm__("D_U_001611C0") MACRO_ADDR;
extern void upload_flush_textures(void) __asm__("func_U_002A0D90");
#elif defined(VERSION_PAL_V1)
extern union PacketCursor upload_packet_cursor __asm__("D_E1_00161180") MACRO_ADDR;
extern void upload_flush_textures(void) __asm__("func_E1_002A0738");
#else
extern union PacketCursor upload_packet_cursor __asm__("D_00161000") MACRO_ADDR;
extern void upload_flush_textures(void) __asm__("func_00234E80");
#endif

/* Sends a picture from the main memory to the one that is drawn, in pieces of UPLOAD_ROWS rows. */
void queue_framebuffer_upload(unsigned int source) {
    int remaining = frame_size[0];
    int destination = draw_buffer_address >> 8;
    unsigned long rows;
    unsigned long quadwords;
    unsigned char *packet;
    unsigned long *words;

    do {
        rows = (long)remaining;
        if (rows > UPLOAD_ROWS)
            rows = UPLOAD_ROWS;
        upload_packet_cursor.tag->tag = DMA_CNT(6);
        remaining -= UPLOAD_ROWS;
        upload_packet_cursor.tag->addr = 0;
        upload_packet_cursor.tag->vif0 = 0;
        upload_packet_cursor.tag->vif1 = VIF_DIRECT(6);
        packet = upload_packet_cursor.bytes;
        upload_packet_cursor.bytes = packet + sizeof(struct DmaTag);
        quadwords = (unsigned long)rows << 7;
        words = (unsigned long *)(packet + sizeof(struct DmaTag));
        words[0] = GIF_AD_FOUR;
        words[1] = GIF_REGS_AD_ALL;
        words[2] = GS_COPY_TO((unsigned int)destination, 512 / 64);
        words[3] = GS_REG_BITBLTBUF;
        words[4] = 0;
        words[5] = GS_REG_TRXPOS;
        words[6] = GS_COPY_SIZE(512, rows);
        words[7] = GS_REG_TRXREG;
        words[8] = 0;
        words[9] = GS_REG_TRXDIR;
        words[10] = quadwords | (GIF_IMAGE | GIF_LAST);
        words[11] = 0;
        upload_packet_cursor.bytes = packet + 112;
        ((struct DmaTag *)(packet + 112))->tag = (unsigned int)(long)(int)(quadwords | DMA_REF(0));
        upload_packet_cursor.tag->addr = source;
        source += (int)(rows * FRAME_ROW_SIZE);
        destination += (int)(rows * (FRAME_ROW_SIZE / 256));
        upload_packet_cursor.tag->vif0 = 0;
        upload_packet_cursor.tag->vif1 = (unsigned int)quadwords | VIF_DIRECT(0);
        upload_packet_cursor.tag++;
    } while (remaining > 0);
    upload_flush_textures();
}

extern short strip_depth_bias; /* SDA, gp -0x78B8 */
extern unsigned short strip_vu_program_rows NOT_SDA;
extern char strip_vu_program[];
extern char camera_position[];

/* The packet with the constants of the VU1 program for strips. */
struct StripConstants {
    struct DmaTag tag; /* 0x00 */
    int unpack[4]; /* 0x10 VIF codes; what follows goes to STRIP_CONSTANTS_AT */
    float screen_matrix[16]; /* 0x20 from the units of the strip to the view */
    float clip_matrix[16]; /* 0x60 -1 to 1 is the area that may be drawn */
    int gif_tag[3]; /* 0xA0 */
    float fog_scale; /* 0xAC */
    float scale[4]; /* 0xB0 */
    float offset[4]; /* 0xC0 */
    float fog_far_intensity; /* 0xD0 */
    float fog_near_intensity;
    int padD8[2];
    int start[4]; /* 0xE0 VIF codes: where the two buffers are, and where the program starts */
};
#define STRIP_CONSTANTS_AT 932
#define STRIP_BUFFER 466 /* the second one; the first is at 0 */

/* Gets VU1 ready for strips of the world: sends their program when another one is there, then its matrices, the
   place on the screen and the fog. The depth moves by strip_depth_bias, so that a flat piece is in front of what it
   lies on. */
void queue_strip_vu_state(void) {
    float to_view[16];
    char *eye;
    ViewParams *view;
    struct StripConstants *packet;
    void *p;

    set_scale_matrix(to_view, 1024.0f);
    eye = camera_position;
    FastVecScale(&to_view[12], eye, -1024.0f);
    to_view[15] = 1.0f;
    if (loaded_vu1_program != VU_PROGRAM_STRIPS) {
        VU1_addDataRef(strip_vu_program, strip_vu_program_rows);
        loaded_vu1_program = VU_PROGRAM_STRIPS;
    }
    g_render_packet_cursor_r.tag->tag = DMA_CNT(0);
    g_render_packet_cursor_r.tag->addr = 0;
    g_render_packet_cursor_r.tag->vif0 = VIF_FLUSH;
    g_render_packet_cursor_r.tag->vif1 = VIF_STCYCL(4, 4);
    packet = (struct StripConstants *)g_render_packet_cursor_r.tag;
    packet->unpack[0] = 0;
    packet->unpack[1] = 0;
    packet->unpack[2] = 0;
    packet->unpack[3] = VIF_UNPACK_V4_32(12, STRIP_CONSTANTS_AT);
    p = packet->screen_matrix;
    multiply_matrix(p, CAMERA_FROM(eye, pos, view_matrix), to_view);
    ((float *)p)[14] += *(float *)&strip_depth_bias;
    p = packet->clip_matrix;
    multiply_matrix(p, CAMERA_FROM(eye, pos, clip_matrix), to_view);
    ((float *)p)[14] += *(float *)&strip_depth_bias;
    view = &view_context;
    packet->gif_tag[0] = GIF_LAST;
    packet->gif_tag[1] = GIF_PRIM_WORD(3, VU_PRIM_FAN | GS_PRIM_TEXTURE | GS_PRIM_FOG);
    packet->gif_tag[2] = GS_REGS_TEXTURED_CORNER;
    packet->fog_scale = view->fog_scale;
    p = packet->scale;
    qcopy(p, view->scale);
    p = packet->offset;
    qcopy(p, view->offset);
    packet->fog_far_intensity = view->fog_far_intensity;
    packet->fog_near_intensity = view->fog_near_intensity;
    packet->padD8[0] = 0;
    packet->padD8[1] = 0;
    packet->start[0] = VIF_BASE(0);
    packet->start[1] = VIF_OFFSET(STRIP_BUFFER);
    packet->start[2] = VIF_MSCALF(0);
    packet->start[3] = 0;
    p = packet + 1;
    g_render_packet_cursor_r.tag->tag |= ((char *)p - (char *)g_render_packet_cursor_r.tag >> 4) - 1;
    g_render_packet_cursor_r.tag = p;
    VU1_gsRegsDrawEnvironment();
}

extern short fixed_render_target_framebuffer_page NOT_SDA;

/* Draws into a texture from now on, (1 << width_log2) by (1 << height_log2) pixels. It is at a fixed place, or right
   before the memory for textures. */
void configure_graphics_render_target_and_projection(int width_log2, int height_log2, int is_fixed,
                                                     float tan_half_fov) {
    int address;

    if (is_fixed != 0) {
        address = fixed_render_target_framebuffer_page << 13;
    } else {
        int size_log2 = width_log2 + height_log2;

        if (size_log2 > 16) {
            size_log2 = 16;
        }
        address = g_gs_texture_allocation_base - (4 << size_log2);
        address = (address >> 13) << 13;
    }
    setup_render_target(width_log2, height_log2, address);
    configure_graphics_projection(1 << width_log2, 1 << height_log2, tan_half_fov, 0.0f, 512.0f * 1024.0f, 255.0f,
                                  0.0f);
    if (is_fixed != 0) {
        VU1_addGSregister(GS_REG_TEST, 0);
    } else {
        VU1_addGSregister(GS_REG_TEST, GS_DEPTH_ALWAYS);
    }
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
}

__asm__(".section .text\n\tnop\n");

extern void InitViewContext(void);

/* Starts a frame with the view of the whole screen. */
void begin_draw_frame(void) {
    PutDrawBufferLarge();
    InitViewContext();
    UpdateViewContext();
}

extern int fading_piece_count MACRO_ADDR;
extern short strip_depth_bias; /* SDA, gp -0x78B8 */

extern void queue_strip_vu_state(void);

/* Draws the pieces of the level that fade out far away (TexturedSphere in src/overlays/shared/light_header_loading.c),
   if there are any. They are not texts. */
void draw_level_fading_pieces(void) {
    if (fading_piece_count != 0) {
        VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_EDGE);
        VU1_addGSregister(GS_REG_TEX1, 0x61);
        VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(63) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
        VU1_addGSregister(GS_REG_FBA, 1);
        prepare_fading_pieces();
        *(float *)&strip_depth_bias = -0.04f;
        queue_strip_vu_state();
        draw_fading_piece_packets();
        *(int *)&strip_depth_bias = 0;
        VU1_addGSregister(GS_REG_FBA, 0);
    }
}

extern int bit_swap_lut[];

/* Fills a table for palettes: each alpha is halved, and the colours are in the order of the GS, with bits 3 and 4
   swapped. */
void initialize_alpha_lookup_table(void) {
    int i;
    for (i = 0; i < 256; i++) {
        int swapped = i & 0xE7;
        if (i & 0x8)
            swapped |= 0x10;
        if (i & 0x10)
            swapped |= 0x8;
        bit_swap_lut[swapped] = (i >> 1) << 24;
    }
}

LINKER_REMNANT("asm/remnants/text", func_001F7C50);
