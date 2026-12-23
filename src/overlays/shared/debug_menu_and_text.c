/* Shared code following draw: the debug menu and its camera, the queue of debug texts, what is drawn in each game mode,
   and the texts of the slideshow. Starts at 0x001F3A78 (was draw_001F3A78.c).

   In this file, in order:
     Debug texts: flush_debug_text_queue
     Debug camera: update_debug_camera
     Debug menu: update_debug_menu
     Counters, the occlusion grid, and the reset for a new level: frame_roll_counter
     What each game mode draws: draw_play_frame
     Texts of the slideshow: print_text_with_texture_3 */
#include "common.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/camera.h"
#include "structs/debug_menu.h"
#include "structs/display.h"
#include "structs/item_def.h"
#include "structs/draw.h"
#include "structs/moby.h"
#include "structs/slideshow.h"
#include "structs/view.h"
#include "enums/file_flags.h"
#include "enums/game_mode.h"
#include "enums/item_id.h"
#include "enums/level.h"
#include "structs/pad.h"
#include "structs/hero.h"
#include "game/render/draw.h"
#include "game/render/vuchain.h"
#include "asm_functions/shared_levels.h"
#include "core/kernel/kprintf.h"
#include "game/render/framebuf.h"
#include "game/ui/hud.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/follow_camera.h"
#include "game/ui/help.h"
#include "core/libc/sprintf.h"
#include "core/gs/put_draw_env.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/draw_buffers_and_walker_gait.h"
#include "overlays/shared/pause_menu.h"
#include "game/gameplay/freeze.h"
#include "overlays/shared/global_state_pointer.h"
#include "structs/gs_packet.h"
#include "structs/debug_text.h"
extern char gold_weapon_purchased[];

extern Hero g_hero;
extern PadState g_controller_state;
/* The held buttons, and the pressed ones 32 bits higher. */
#define PAD_KEYS (((PadDwords *)&g_controller_state)->held_pressed)
extern DebugMenu gDebugFreeCamLvl;
extern int frame_size;
extern char weapon_ammo_counts[];

extern s32 debug_text_queue_count SDATA(debug_text_queue_count);
extern void *debug_text_queue_cursor SDATA(debug_text_queue_cursor);
extern DebugText l00_debug_text_queue_entries[];
extern u8 debug_text_queue_buffer[];
void draw_debug_text(s32, s32, s32, s32);

/* ---- Debug texts ---- */

/* Draws the texts that print_debug_text queued, and empties the queue.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_debug_001f36f8.c, FUN_L00_001f36f8. */
void flush_debug_text_queue(void) {
    s32 i;

    for (i = 0; i < debug_text_queue_count; i++) {
        draw_debug_text(l00_debug_text_queue_entries[i].x, l00_debug_text_queue_entries[i].y,
                        l00_debug_text_queue_entries[i].color, (s32)l00_debug_text_queue_entries[i].text);
    }
    debug_text_queue_count = 0;
    debug_text_queue_cursor = debug_text_queue_buffer;
}

extern int *dma_packet_cursor MACRO_ADDR;
extern long debug_font_tex0 MACRO_ADDR; /* the TEX0 of the font */
extern int debug_font_glyph_texture_coordinates[]; /* -1 for a letter without a picture, like the space and "@" */
extern int debug_font_glyph_advances[]; /* how wide each letter is */
extern ScreenExtent g_screen_extent;

#define DEBUG_FONT_LETTERS 96
#define DEBUG_LETTER_WIDTH 10
#define DEBUG_LETTER_HEIGHT 12
#define DEBUG_TEXT_DEPTH 0xFFFFF300000000UL /* before nearly all else; the upper half of XYZ2 */
#define GS_REGS_COLOUR_AND_TEXTURE 0x61 /* RGBAQ, TEX0_1 */
#define GS_UV_32(u, v) ((v) << 16 | (u))

/* Draws a line of debug text, each letter as a sprite of 10 by 12 pixels. What is not in the font (it has 96 letters,
   from the space on) counts as "@", which has no picture: a gap. The sizes in the tags are filled in at the end. */
void draw_debug_text(int x, int y, int colour, int text_address) {
    const unsigned char *text = (const unsigned char *)text_address;
    int glyph_count = 0;
    unsigned int quadwords;
    unsigned int glyph;
    int texture_coordinates;
    u64 *packet;
    u64 *glyph_tag;
    u64 *cursor;

    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    packet = (u64 *)dma_packet_cursor;
    dma_packet_cursor = (int *)(packet + 2);
    packet[2] = GIF_AD_PRIM(1, GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV);
    cursor = packet + 2;
    cursor[1] = GIF_REGS_AD;
    cursor[2] = 1; /* no filter, no smaller copies */
    cursor[3] = GS_REG_TEX1;
    cursor[4] = GIF_REGLIST(2);
    cursor[5] = GS_REGS_COLOUR_AND_TEXTURE;
    cursor[6] = colour & 0xFFFFFFFFUL;
    cursor[7] = debug_font_tex0;
    cursor[8] = GIF_REGLIST_END_TIMES(4, 3); /* the number of letters comes below */
    cursor[9] = GS_REGS_TEXTURED_CORNERS;
    glyph_tag = packet + 10;
    dma_packet_cursor = (int *)((u64 *)dma_packet_cursor + 10);
    quadwords = 5;
    while (*text != 0) {
        cursor = (u64 *)dma_packet_cursor;
        glyph = (u8)(*text - ' ');
        if (glyph >= DEBUG_FONT_LETTERS)
            glyph = '@' - ' ';
        texture_coordinates = debug_font_glyph_texture_coordinates[glyph];
        text++;
        if (texture_coordinates != -1) {
            cursor[0] = (s64)texture_coordinates;
            cursor[1] = (s64)((x * 16) + g_screen_extent.left - 8) |
                        ((u64)(s64)((y * 16) + g_screen_extent.top - 8) << 16) | DEBUG_TEXT_DEPTH;
            cursor[2] = (s64)(texture_coordinates + GS_UV_32(DEBUG_LETTER_WIDTH * 16, DEBUG_LETTER_HEIGHT * 16));
            glyph_count++;
            quadwords += 2;
            cursor[3] = (s64)(((x + DEBUG_LETTER_WIDTH) * 16) + g_screen_extent.left - 8) |
                        ((u64)(s64)(((y + DEBUG_LETTER_HEIGHT) * 16) + g_screen_extent.top - 8) << 16) |
                        DEBUG_TEXT_DEPTH;
            dma_packet_cursor = (int *)((u64 *)dma_packet_cursor + 4);
        }
        x += debug_font_glyph_advances[glyph];
    }
    ((u32 *)packet)[0] = DMA_CNT(quadwords);
    ((u32 *)packet)[1] = 0;
    ((u32 *)packet)[2] = 0;
    ((u32 *)packet)[3] = VIF_DIRECT(quadwords);
    *glyph_tag = (s64)(glyph_count | GIF_LAST) | GIF_REGLIST_NO_TIMES(4);
}
LINKER_REMNANT("asm/overlays", func_L00_001F3DF0);

/* ---- Debug camera ---- */

extern CameraSystem gCameraLvl;
/* gCameraLvl.matrix and rot: the bytes need the names of their own. */
extern char level_camera_matrix[];
extern char camera_lateral_axis[];
extern char player_camera_up_axis[];
extern char level_camera_rot[];

extern void multiply_matrix(void *, void *, void *);

/* The speeds of the debug camera, for each frame. */
#define DEBUG_MOVE_ACCEL 0.004f
#define DEBUG_MOVE_MAX 0.3f
#define DEBUG_TURN_ACCEL 0.002f
#define DEBUG_TURN_MAX 0.04f

/* How far &camera.pos is before each row of camera.matrix. */
#define POS_BEFORE_FORWARD 0x210
#define POS_BEFORE_SIDE 0x220
#define POS_BEFORE_UP 0x230

/* The debug camera: up, down, L2 and R2 move it, left and right turn it, L2 and R2 together with up and down tilt it,
   R1 lifts it and L1 lowers it. All speeds grow and fade. While Start is held or the left stick is pushed it waits. In
   the second mode of the Magneboots, which the game never sets, it moves along its own axes and can also roll; else it
   moves over the ground. */
void update_debug_camera(void) {
    float m[52] __attribute__((aligned(16))); /* matrices, one after the other */
    int moved = 0;
    int free_axes;
    float a;
    float b;

    if (PAD_KEYS.i & PAD_START) {
        return;
    }
    if (gDebugFreeCamLvl.run_flags & DEBUG_RUN_CAMERA) {
        UpdateAllCamerasLvl();
    }
    if (g_controller_state.stick_moved != 0) {
        return;
    }
    free_axes = g_hero.magnet_mode == 2;
    if ((PAD_KEYS.l & (PAD_L2 | PAD_R2)) != (PAD_L2 | PAD_R2)) {
        if (PAD_KEYS.i & PAD_UP) {
            if (free_axes) {
                vec_scale_to_length(m, level_camera_matrix, gDebugFreeCamLvl.move_speed);
                FastVecAdd(level_camera_matrix - POS_BEFORE_FORWARD, level_camera_matrix - POS_BEFORE_FORWARD, m);
            } else {
                gCameraLvl.pos.f[0] += FastCos(gCameraLvl.rot.f[2]) * gDebugFreeCamLvl.move_speed;
                gCameraLvl.pos.f[1] += FastSin(gCameraLvl.rot.f[2]) * gDebugFreeCamLvl.move_speed;
            }
            moved = 1;
        }
        if (PAD_KEYS.i & PAD_DOWN) {
            if (free_axes) {
                vec_scale_to_length(m, level_camera_matrix, gDebugFreeCamLvl.move_speed);
                FastVecSub(level_camera_matrix - POS_BEFORE_FORWARD, level_camera_matrix - POS_BEFORE_FORWARD, m);
            } else {
                gCameraLvl.pos.f[0] -= FastCos(gCameraLvl.rot.f[2]) * gDebugFreeCamLvl.move_speed;
                gCameraLvl.pos.f[1] -= FastSin(gCameraLvl.rot.f[2]) * gDebugFreeCamLvl.move_speed;
            }
            moved = 1;
        }
        if (PAD_KEYS.i & PAD_L2) {
            if (free_axes) {
                vec_scale_to_length(m, camera_lateral_axis, gDebugFreeCamLvl.move_speed);
                FastVecAdd(camera_lateral_axis - POS_BEFORE_SIDE, camera_lateral_axis - POS_BEFORE_SIDE, m);
            } else {
                gCameraLvl.pos.f[0] -= FastSin(gCameraLvl.rot.f[2]) * gDebugFreeCamLvl.move_speed;
                gCameraLvl.pos.f[1] += FastCos(gCameraLvl.rot.f[2]) * gDebugFreeCamLvl.move_speed;
            }
            moved = 1;
        }
        if (PAD_KEYS.i & PAD_R2) {
            if (free_axes) {
                vec_scale_to_length(m, camera_lateral_axis, gDebugFreeCamLvl.move_speed);
                FastVecSub(camera_lateral_axis - POS_BEFORE_SIDE, camera_lateral_axis - POS_BEFORE_SIDE, m);
            } else {
                gCameraLvl.pos.f[0] += FastSin(gCameraLvl.rot.f[2]) * gDebugFreeCamLvl.move_speed;
                gCameraLvl.pos.f[1] -= FastCos(gCameraLvl.rot.f[2]) * gDebugFreeCamLvl.move_speed;
            }
            moved = 1;
        }
    }
    if (moved) {
        float speed = gDebugFreeCamLvl.move_speed + DEBUG_MOVE_ACCEL;

        gDebugFreeCamLvl.move_speed = speed;
        if (speed > DEBUG_MOVE_MAX) {
            gDebugFreeCamLvl.move_speed = DEBUG_MOVE_MAX;
        }
    } else {
        float speed = gDebugFreeCamLvl.move_speed * 0.5f;

        gDebugFreeCamLvl.move_speed = speed;
        if (speed < DEBUG_MOVE_ACCEL) {
            gDebugFreeCamLvl.move_speed = 0.0f;
        }
    }
    /* left and right: turn */
    if (!(free_axes && (PAD_KEYS.l & (PAD_L2 | PAD_R2)) == (PAD_L2 | PAD_R2)) &&
        (PAD_KEYS.i & (PAD_LEFT | PAD_RIGHT))) {
        if (PAD_KEYS.i & PAD_LEFT) {
            gDebugFreeCamLvl.yaw_speed = gDebugFreeCamLvl.yaw_speed - DEBUG_TURN_ACCEL;
        } else {
            gDebugFreeCamLvl.yaw_speed = gDebugFreeCamLvl.yaw_speed + DEBUG_TURN_ACCEL;
        }
        if (gDebugFreeCamLvl.yaw_speed > DEBUG_TURN_MAX) {
            gDebugFreeCamLvl.yaw_speed = DEBUG_TURN_MAX;
        } else if (gDebugFreeCamLvl.yaw_speed < -DEBUG_TURN_MAX) {
            gDebugFreeCamLvl.yaw_speed = -DEBUG_TURN_MAX;
        }
        if (free_axes) {
            a = FastSin(gDebugFreeCamLvl.yaw_speed);
            b = FastCos(gDebugFreeCamLvl.yaw_speed);
            set_identity_matrix(m + 4);
            m[5] = -a;
            m[8] = a;
            m[4] = b;
            m[9] = b;
            copy_matrix_rotation(m + 20, level_camera_matrix);
            multiply_matrix(m + 20, m + 20, m + 4);
            copy_matrix3x4(level_camera_matrix, m + 20);
        } else {
            gCameraLvl.rot.f[2] = FastSubRots(gCameraLvl.rot.f[2], gDebugFreeCamLvl.yaw_speed);
        }
    } else {
        float speed = gDebugFreeCamLvl.yaw_speed / 1.5f;

        gDebugFreeCamLvl.yaw_speed = speed;
        if (absolute_float(speed) < DEBUG_TURN_ACCEL) {
            gDebugFreeCamLvl.yaw_speed = 0.0f;
        }
    }
    /* L2 and R2 with up and down: tilt */
    if ((PAD_KEYS.l & (PAD_L2 | PAD_R2)) == (PAD_L2 | PAD_R2) && (PAD_KEYS.l & (PAD_UP | PAD_DOWN))) {
        if (PAD_KEYS.i & PAD_UP) {
            gDebugFreeCamLvl.pitch_speed = gDebugFreeCamLvl.pitch_speed - DEBUG_TURN_ACCEL;
        } else {
            gDebugFreeCamLvl.pitch_speed = gDebugFreeCamLvl.pitch_speed + DEBUG_TURN_ACCEL;
        }
        if (gDebugFreeCamLvl.pitch_speed > DEBUG_TURN_MAX) {
            gDebugFreeCamLvl.pitch_speed = DEBUG_TURN_MAX;
        } else if (gDebugFreeCamLvl.pitch_speed < -DEBUG_TURN_MAX) {
            gDebugFreeCamLvl.pitch_speed = -DEBUG_TURN_MAX;
        }
        if (free_axes) {
            b = FastSin(gDebugFreeCamLvl.pitch_speed);
            a = FastCos(gDebugFreeCamLvl.pitch_speed);
            set_identity_matrix(m);
            m[0] = a;
            m[2] = b;
            m[8] = -b;
            m[10] = a;
            copy_matrix_rotation(m + 16, level_camera_matrix);
            multiply_matrix(m + 16, m + 16, m);
            copy_matrix3x4(level_camera_matrix, m + 16);
        } else {
            gCameraLvl.rot.f[1] = FastSubRots(gCameraLvl.rot.f[1], gDebugFreeCamLvl.pitch_speed);
        }
    } else {
        float speed = gDebugFreeCamLvl.pitch_speed / 1.5f;

        gDebugFreeCamLvl.pitch_speed = speed;
        if (absolute_float(speed) < DEBUG_TURN_ACCEL) {
            gDebugFreeCamLvl.pitch_speed = 0.0f;
        }
    }
    /* L2 and R2 with left and right: roll */
    if (free_axes && (PAD_KEYS.l & (PAD_L2 | PAD_R2)) == (PAD_L2 | PAD_R2) && (PAD_KEYS.l & (PAD_LEFT | PAD_RIGHT))) {
        if (PAD_KEYS.i & PAD_LEFT) {
            gDebugFreeCamLvl.roll_speed = gDebugFreeCamLvl.roll_speed - DEBUG_TURN_ACCEL;
        } else {
            gDebugFreeCamLvl.roll_speed = gDebugFreeCamLvl.roll_speed + DEBUG_TURN_ACCEL;
        }
        if (gDebugFreeCamLvl.roll_speed > DEBUG_TURN_MAX) {
            gDebugFreeCamLvl.roll_speed = DEBUG_TURN_MAX;
        } else if (gDebugFreeCamLvl.roll_speed < -DEBUG_TURN_MAX) {
            gDebugFreeCamLvl.roll_speed = -DEBUG_TURN_MAX;
        }
        a = FastSin(gDebugFreeCamLvl.roll_speed);
        b = FastCos(gDebugFreeCamLvl.roll_speed);
        set_identity_matrix(m);
        m[6] = -a;
        m[9] = a;
        m[5] = b;
        m[10] = b;
        copy_matrix_rotation(m + 16, level_camera_matrix);
        multiply_matrix(m + 36, m + 16, m);
        copy_matrix3x4(level_camera_matrix, m + 36);
    } else {
        float speed = gDebugFreeCamLvl.roll_speed / 1.5f;

        gDebugFreeCamLvl.roll_speed = speed;
        if (absolute_float(speed) < DEBUG_TURN_ACCEL) {
            gDebugFreeCamLvl.roll_speed = 0.0f;
        }
    }
    /* L1 and R1: down and up. Going down stops at once when the button is let go: the test has no absolute value. */
    if (PAD_KEYS.l & (PAD_L1 | PAD_R1)) {
        if (PAD_KEYS.i & PAD_R1) {
            float speed = gDebugFreeCamLvl.lift_speed + DEBUG_MOVE_ACCEL;

            gDebugFreeCamLvl.lift_speed = speed;
            if (speed > DEBUG_MOVE_MAX) {
                gDebugFreeCamLvl.lift_speed = DEBUG_MOVE_MAX;
            }
        } else {
            float speed = gDebugFreeCamLvl.lift_speed - DEBUG_MOVE_ACCEL;

            gDebugFreeCamLvl.lift_speed = speed;
            if (speed < -DEBUG_MOVE_MAX) {
                gDebugFreeCamLvl.lift_speed = -DEBUG_MOVE_MAX;
            }
        }
    } else {
        float speed = gDebugFreeCamLvl.lift_speed * 0.5f;

        gDebugFreeCamLvl.lift_speed = speed;
        if (speed < DEBUG_MOVE_ACCEL) {
            gDebugFreeCamLvl.lift_speed = 0.0f;
        }
    }
    if (free_axes) {
        vec_scale_to_length(m, player_camera_up_axis, gDebugFreeCamLvl.lift_speed);
        FastVecAdd(player_camera_up_axis - POS_BEFORE_UP, player_camera_up_axis - POS_BEFORE_UP, m);
    } else {
        gCameraLvl.pos.f[2] += gDebugFreeCamLvl.lift_speed;
    }
    if (!free_axes) {
        euler_to_matrix(m, level_camera_rot);
        vec_scale_to_length(m, m, 1.0f);
        vec_scale_to_length(m + 4, m + 4, 1.0f);
        vec_scale_to_length(m + 8, m + 8, 1.0f);
        copy_matrix3x4(level_camera_rot + 512, m); /* gCameraLvl.matrix */
    }
    if (gDebugFreeCamLvl.control == DEBUG_CONTROL_CAMERA_WITH_HERO) {
        if (gCameraLvl.current != 0) {
            Camera *cam = gCameraLvl.current;
            float *eye = &gCameraLvl.pos.f[0];
            float *prev_pos;

            qcopy(&cam->pos, eye);
            qcopy(&cam->basis[0], &gCameraLvl.matrix[0]);
            qcopy(&cam->basis[1], &gCameraLvl.matrix[1]);
            qcopy(&cam->basis[2], &gCameraLvl.matrix[2]);
            qcopy(cam->type_data, &gCameraLvl.matrix[0]);
            prev_pos = (float *)&cam->prev_pos;
            prev_pos[0] = eye[0];
            prev_pos[1] = eye[1];
            prev_pos[2] = eye[2];
            reset_follow_camera_state_from_position(gCameraLvl.current);
        }
    }
}

/* Puts the hero where they are seen from the debug camera (DEBUG_CONTROL_CAMERA_WITH_HERO). */
void update_hero_from_debug_camera(void) {
    CameraSystem *camera = &gCameraLvl;
    DebugMenu *debug = &gDebugFreeCamLvl;
    Hero *hero;
    float angle = FastAddRots(camera->rot.f[2], debug->hero_angle);
    Moby *moby;
    float x = camera->pos.f[0] + FastCos(angle) * debug->hero_distance;
    hero = &g_hero;
    hero->motion.pos.f[0] = x;
    hero->motion.pos.f[1] = camera->pos.f[1] + FastSin(angle) * debug->hero_distance;
    hero->motion.pos.f[2] = camera->pos.f[2] + debug->hero_height;
    hero->motion.rot.f[2] = FastAddRots(camera->rot.f[2], debug->hero_yaw);
    euler_to_matrix(hero, &hero->motion.rot);
    moby = hero->moby;
    qcopy(&moby->pos, &hero->motion.pos);
    qcopy(&moby->rot, &hero->motion.rot);
    copy_memory_by_alignment(&moby->rot_row0, hero, 48);
    moby_build_matrix(hero->moby);
}

/* ---- Debug menu ---- */

/* How many rows each column has. */
typedef struct {
    s32 rows[DEBUG_COLUMN_COUNT];
} __attribute__((packed)) DebugRowCounts;

extern DebugRowCounts l00_debug_menu_column_row_counts;
extern ViewParams render_view_params;
/* The bases that VIA_BASE needs. */
extern int screen_globals_base[];
extern u8 help_stats_base[];
extern char special_item_veldin2_red_lock_down[];
extern u8 level_fog_color_red[] MACRO_ADDR;
extern u8 level_fog_color_green[] MACRO_ADDR;
extern u8 level_fog_color_blue[] MACRO_ADDR;
extern u8 saved_mission_state[][16];
extern DisplayBuffers fs_aa_buffer;
extern VendorItemPrice item_price_table[];
extern ItemDef item_defs[];
extern unsigned char debug_menu_item_ids[16]
    SDATA(debug_menu_item_ids); /* a byte for each row of the column with the ammo */
extern char iso_version_suffix[];
extern char occlusion_samples_file_name[];
extern char level_directory[];
extern char occlusion_deltas_file_name[], add_sample_format[], start_point_format[];
extern u8 mission_state[] MACRO_ADDR;
extern s32 g_current_level_index MACRO_ADDR;
extern s32 gBolts MACRO_ADDR;
extern s32 occlusion_sample_count MACRO_ADDR;
extern float *g_occlusion_samples NOT_SDA;
extern float level_tfrag_draw_distance MACRO_ADDR;
extern float level_tie_draw_distance MACRO_ADDR;
extern float shrub_draw_distance MACRO_ADDR;
extern s32 moby_draw_distance MACRO_ADDR;
extern s32 level_particle_clip_dist MACRO_ADDR;
extern float level_fog_near_distance MACRO_ADDR;
extern float level_fog_far_distance MACRO_ADDR;
extern float level_fog_near_intensity MACRO_ADDR;
extern float level_fog_far_intensity MACRO_ADDR;
extern char *occlusion_grid MACRO_ADDR;
extern s32 level_game_mode MACRO_ADDR;
extern s32 sound_update(void);

extern double float_to_double(float);
extern s32 sceOpen(char *, s32, ...);

extern s32 sceClose(s32);

/* The fog rows change while Cross or Triangle is held, and once for each press of R1 or L1. */
#define KEYS_MORE (PAD_CROSS | ((s64)PAD_R1 << 32))
#define KEYS_LESS (PAD_TRIANGLE | ((s64)PAD_L1 << 32))

#define DEBUG_SCENE_COUNT 36
#define DEBUG_SEGMENT_COUNT 16 /* the missions of a level */
#define DEBUG_AMMO_ROW_BOLTS 13 /* the row behind the weapons */
#define DEBUG_BOLTS_MAX 999999
#define SAMPLES_FILE_MAX (1024 * 1024)
#define SAMPLE_BYTES 12 /* x, y and z */

/* The fog: distances in 1024ths, strengths from 0 (all fog) to 255 (none), so 2.55 is one of the percents that the
   menu shows. */
#define FOG_DISTANCE_STEP 1024.0f
#define FOG_DISTANCE_MAX (512 * 1024.0f)
#define FOG_STRENGTH_STEP 2.55f

/* The debug menu (game mode -1; nothing in the game is known to open it). Left and right choose a column, up and down a
   row, the other buttons change it. Select or R3 closes it, and then the chosen scene starts if there is one. The two
   rows that save write to files on the PC of a developer. */
void update_debug_menu(void) {
    DebugRowCounts counts;
    union {
        struct {
            float to_hero[4];
            char path[64], text[32];
        } sample;
        struct {
            char path[64], text[64];
        } start;
    } buf;
    s32 buttons;

    sound_update();
    buttons = g_controller_state.pressed;
    if (buttons & (PAD_SELECT | PAD_R3)) {
        level_game_mode = gDebugFreeCamLvl.next_mode;
        SetBackgroundColor(render_view_params.background[0], render_view_params.background[1],
                           render_view_params.background[2]);
        /* the menu closes */
        gDebugFreeCamLvl.start_saved = 'n';
        gDebugFreeCamLvl.sample_saved = 'n';
        gDebugFreeCamLvl.camera_cell[0] = (s32)gCameraLvl.pos.f[0] >> 2;
        gDebugFreeCamLvl.camera_cell[1] = (s32)gCameraLvl.pos.f[1] >> 2;
        gDebugFreeCamLvl.camera_cell[2] = (s32)gCameraLvl.pos.f[2] >> 2;
        return;
    }
    /* Three columns are above the other three. Left and right stay in their row of columns; up and down go on in the
       column above or below at the end of one. */
    counts = l00_debug_menu_column_row_counts;
    if (buttons & PAD_RIGHT) {
        if (++gDebugFreeCamLvl.column == 3)
            gDebugFreeCamLvl.column = 0;
        else if (gDebugFreeCamLvl.column == 6)
            gDebugFreeCamLvl.column = 3;
    } else if (buttons & PAD_LEFT) {
        if (--gDebugFreeCamLvl.column < 0)
            gDebugFreeCamLvl.column = 2;
        else if (gDebugFreeCamLvl.column == 2)
            gDebugFreeCamLvl.column = 5;
    }
    if ((g_controller_state.pressed & PAD_UP) && --gDebugFreeCamLvl.row < 0) {
        if (gDebugFreeCamLvl.column >= 3)
            gDebugFreeCamLvl.column = (gDebugFreeCamLvl.column + 3) % 6;
        gDebugFreeCamLvl.row = counts.rows[gDebugFreeCamLvl.column] - 1;
    } else if (g_controller_state.pressed & PAD_DOWN) {
        if (++gDebugFreeCamLvl.row >= counts.rows[gDebugFreeCamLvl.column]) {
            if (gDebugFreeCamLvl.column < 3)
                gDebugFreeCamLvl.column = (gDebugFreeCamLvl.column + 9) % 6;
            gDebugFreeCamLvl.row = 0;
        }
    }
    if (gDebugFreeCamLvl.row >= counts.rows[gDebugFreeCamLvl.column])
        gDebugFreeCamLvl.row = counts.rows[gDebugFreeCamLvl.column] - 1;
    switch (gDebugFreeCamLvl.column) {
        /* Cross turns one part of the update on or off. The row that runs single steps turns all others off, and on
           again. */
        case DEBUG_COLUMN_UPDATE:
            if (g_controller_state.pressed & PAD_CROSS) {
                s32 bit = 1 << gDebugFreeCamLvl.row;
                gDebugFreeCamLvl.run_flags ^= bit;
                if (bit == DEBUG_RUN_STEPS) {
                    if (gDebugFreeCamLvl.run_flags & DEBUG_RUN_STEPS)
                        gDebugFreeCamLvl.run_flags = bit;
                    else
                        gDebugFreeCamLvl.run_flags = DEBUG_RUN_ALL;
                }
            }
            break;
        /* Cross and Triangle go through the values of the row. */
        case DEBUG_COLUMN_MODE:
            switch (gDebugFreeCamLvl.row) {
                case DEBUG_MODE_CONTROL:
                    if (g_controller_state.pressed & (PAD_CROSS | PAD_TRIANGLE)) {
                        if (g_controller_state.pressed & PAD_CROSS) {
                            if (++gDebugFreeCamLvl.control >= DEBUG_CONTROL_COUNT)
                                gDebugFreeCamLvl.control = 0;
                        }
                        if (g_controller_state.pressed & PAD_TRIANGLE) {
                            if (--gDebugFreeCamLvl.control < 0)
                                gDebugFreeCamLvl.control = DEBUG_CONTROL_COUNT - 1;
                        }
                        /* Who the controller moves decides what else goes on. */
                        switch (gDebugFreeCamLvl.control) {
                            case DEBUG_CONTROL_HERO:
                                gDebugFreeCamLvl.run_flags = DEBUG_RUN_ALL;
                                break;
                            case DEBUG_CONTROL_CAMERA:
                                gDebugFreeCamLvl.run_flags = 0;
                                break;
                            case DEBUG_CONTROL_CAMERA_WITH_HERO:
                                gDebugFreeCamLvl.run_flags = 0;
                                FastVecSub(buf.sample.to_hero, &g_hero.motion.pos.f[0], &gCameraLvl.pos.f[0]);
                                gDebugFreeCamLvl.hero_distance = vector_length_xy(buf.sample.to_hero);
                                gDebugFreeCamLvl.hero_angle = FastSubRots(
                                    fast_atan2(buf.sample.to_hero[0], buf.sample.to_hero[1]), gCameraLvl.rot.f[2]);
                                gDebugFreeCamLvl.hero_height = g_hero.motion.pos.f[2] - gCameraLvl.pos.f[2];
                                gDebugFreeCamLvl.hero_yaw = FastSubRots(g_hero.motion.rot.f[2], gCameraLvl.rot.f[2]);
                                break;
                            case DEBUG_CONTROL_CAMERA_LIVE:
                                gDebugFreeCamLvl.run_flags = DEBUG_RUN_MOBYS | DEBUG_RUN_PARTS;
                                break;
                        }
                    }
                    break;
                case DEBUG_MODE_PROFILER:
                    if (g_controller_state.pressed & PAD_CROSS) {
                        if (++gDebugFreeCamLvl.profiler_mode >= DEBUG_PROFILER_MODES)
                            gDebugFreeCamLvl.profiler_mode = 0;
                    }
                    if (g_controller_state.pressed & PAD_TRIANGLE) {
                        if (--gDebugFreeCamLvl.profiler_mode < 0)
                            gDebugFreeCamLvl.profiler_mode = DEBUG_PROFILER_MODES - 1;
                    }
                    break;
                case DEBUG_MODE_OCCLUSION:
                    if (!occlusion_grid) {
                        gDebugFreeCamLvl.occlusion_mode = 0;
                        break;
                    }
                    if (g_controller_state.pressed & PAD_CROSS) {
                        if (++gDebugFreeCamLvl.occlusion_mode >= DEBUG_OCCLUSION_MODES)
                            gDebugFreeCamLvl.occlusion_mode = 0;
                    }
                    if (g_controller_state.pressed & PAD_TRIANGLE) {
                        if (--gDebugFreeCamLvl.occlusion_mode < 0)
                            gDebugFreeCamLvl.occlusion_mode = DEBUG_OCCLUSION_MODES - 1;
                    }
                    break;
                case DEBUG_MODE_BOOKMARK:
                    if (g_controller_state.pressed & (PAD_CROSS | PAD_TRIANGLE))
                        gDebugFreeCamLvl.no_bookmark = !gDebugFreeCamLvl.no_bookmark;
                    break;
                case DEBUG_MODE_INVINCIBLE:
                    if (g_controller_state.pressed & (PAD_CROSS | PAD_TRIANGLE))
                        gDebugFreeCamLvl.invincible = !gDebugFreeCamLvl.invincible;
                    break;
                /* Draws only what is near, or as far as usual. */
                case DEBUG_MODE_DRAW_DISTANCE:
                    if (g_controller_state.pressed & (PAD_CROSS | PAD_TRIANGLE)) {
                        gDebugFreeCamLvl.draw_near = !gDebugFreeCamLvl.draw_near;
                        if (gDebugFreeCamLvl.draw_near) {
                            level_tfrag_draw_distance = 65536.0f;
                            level_tie_draw_distance = 64.0f;
                            shrub_draw_distance = 40.0f;
                            moby_draw_distance = 64;
                            level_particle_clip_dist = 262144;
                        } else {
                            level_tfrag_draw_distance = 512000.0f;
                            level_tie_draw_distance = 720.0f;
                            shrub_draw_distance = 500.0f;
                            moby_draw_distance = 500;
                            level_particle_clip_dist = 2048000;
                        }
                    }
                    break;
                case DEBUG_MODE_COLLISION:
                    if (g_controller_state.pressed & PAD_CROSS) {
                        if (++gDebugFreeCamLvl.collision_mode >= DEBUG_COLLISION_MODES)
                            gDebugFreeCamLvl.collision_mode = 0;
                    }
                    if (g_controller_state.pressed & PAD_TRIANGLE) {
                        if (--gDebugFreeCamLvl.collision_mode < 0)
                            gDebugFreeCamLvl.collision_mode = DEBUG_COLLISION_MODES - 1;
                    }
                    break;
                case DEBUG_MODE_TELEVISION:
                    if (g_controller_state.pressed & (PAD_CROSS | PAD_TRIANGLE))
                        gDebugFreeCamLvl.television_mode = !gDebugFreeCamLvl.television_mode;
                    break;
                /* A picture of a quarter of the width and the height, or the whole one. */
                case DEBUG_MODE_SCREEN:
                    if (g_controller_state.pressed & (PAD_CROSS | PAD_TRIANGLE)) {
                        gDebugFreeCamLvl.small_screen = !gDebugFreeCamLvl.small_screen;
                        if (gDebugFreeCamLvl.small_screen) {
                            render_view_params.half_width = IntToFloat(fs_aa_buffer.display_width) * 0.125f;
                            render_view_params.half_height = IntToFloat(fs_aa_buffer.display_height) * 0.125f;
                        } else {
                            render_view_params.half_width = IntToFloat(fs_aa_buffer.display_width) * 0.5f;
                            render_view_params.half_height = IntToFloat(fs_aa_buffer.display_height) * 0.5f;
                        }
                        {
                            float half_width = render_view_params.half_width;
                            float half_height = render_view_params.half_height;
                            render_view_params.half_width_4 = half_width * 4.0f;
                            render_view_params.half_height_4 = half_height * 4.0f;
                        }
                        UpdateViewContext();
                    }
                    break;
                /* The scene that starts when the menu closes, or none. */
                case DEBUG_MODE_SCENE:
                    if (g_controller_state.pressed & (PAD_CROSS | PAD_TRIANGLE)) {
                        if (g_controller_state.pressed & PAD_CROSS) {
                            gDebugFreeCamLvl.scene++;
                            while (gDebugFreeCamLvl.scene == DEBUG_SCENE_COUNT)
                                gDebugFreeCamLvl.scene = -1;
                        } else {
                            gDebugFreeCamLvl.scene--;
                            while (gDebugFreeCamLvl.scene < -1)
                                gDebugFreeCamLvl.scene = DEBUG_SCENE_COUNT - 1;
                        }
                    }
                    if (gDebugFreeCamLvl.scene >= 0)
                        gDebugFreeCamLvl.next_mode = GAME_MODE_CUTSCENE;
                    else
                        gDebugFreeCamLvl.next_mode = GAME_MODE_PLAY;
                    break;
                /* Chooses a mission. Circle marks it as done, or as not done. */
                case DEBUG_MODE_SEGMENT:
                    if (g_controller_state.pressed & (PAD_CROSS | PAD_TRIANGLE)) {
                        if (g_controller_state.pressed & PAD_CROSS) {
                            gDebugFreeCamLvl.segment++;
                            while (gDebugFreeCamLvl.segment == DEBUG_SEGMENT_COUNT)
                                gDebugFreeCamLvl.segment = 0;
                        } else {
                            gDebugFreeCamLvl.segment--;
                            while (gDebugFreeCamLvl.segment < 0)
                                gDebugFreeCamLvl.segment = DEBUG_SEGMENT_COUNT - 1;
                        }
                    } else if (g_controller_state.pressed & PAD_CIRCLE) {
                        s32 mission = gDebugFreeCamLvl.segment;
                        s32 offset = mission + (g_current_level_index << 4);
                        u8 *state = (u8 *)saved_mission_state + offset;
                        *state = *state ? 0 : 255;
                        mission_state[mission] = *state;
                    }
                    break;
            }
            break;
        /* Cross turns one part of the picture on or off. */
        case DEBUG_COLUMN_DRAW:
            if (g_controller_state.pressed & PAD_CROSS)
                gDebugFreeCamLvl.draw_flags ^= 1 << gDebugFreeCamLvl.row;
            break;
        /* The ammo of the weapon in this row, or the bolts below them. Cross adds and Circle takes away: 1, 60 with
           R1, 600 with R2. */
        case DEBUG_COLUMN_AMMO: {
            s32 *value;
            s32 limit = DEBUG_BOLTS_MAX;
            if (gDebugFreeCamLvl.row < DEBUG_AMMO_ROW_BOLTS) {
                s32 id = debug_menu_item_ids[gDebugFreeCamLvl.row];
                value = (s32 *)weapon_ammo_counts + id;
                limit = item_price_table[id].max_ammo;
            } else
                value = &gBolts;
            if (g_controller_state.held & PAD_R1) {
                if (g_controller_state.pressed & PAD_CROSS)
                    *value += 60;
                if (g_controller_state.pressed & PAD_CIRCLE) {
                    if (*value > 60)
                        *value -= 60;
                    else
                        *value = 0;
                }
            } else if (g_controller_state.held & PAD_R2) {
                if (g_controller_state.pressed & PAD_CROSS)
                    *value += 600;
                if (g_controller_state.pressed & PAD_CIRCLE) {
                    if (*value > 600)
                        *value -= 600;
                    else
                        *value = 0;
                }
            } else {
                if (g_controller_state.pressed & PAD_CROSS)
                    *value += 1;
                if (g_controller_state.pressed & PAD_CIRCLE) {
                    if (*value > 0)
                        *value -= 1;
                }
            }
            if (*value > limit)
                *value = limit;
            /* Triangle and Square: the number of gold weapons. In the row of the bolts, that has no weapon, this takes
               the byte behind the list of the item ids. */
            if (g_controller_state.pressed & PAD_TRIANGLE)
                ((u8 *)gold_weapon_purchased)[debug_menu_item_ids[gDebugFreeCamLvl.row]]++;
            if (g_controller_state.pressed & PAD_SQUARE)
                ((u8 *)gold_weapon_purchased)[debug_menu_item_ids[gDebugFreeCamLvl.row]]--;
            {
                s32 id = debug_menu_item_ids[gDebugFreeCamLvl.row];
                ItemDef *def = item_defs + id;
                u8 *gold = (u8 *)gold_weapon_purchased + id;
                if (*gold > def->max_gold)
                    *gold = def->max_gold;
            }
            break;
        }
        case DEBUG_COLUMN_FOG:
            if (gDebugFreeCamLvl.row == DEBUG_FOG_NEAR_DISTANCE) {
                s64 keys = PAD_KEYS.l;
                if (keys & KEYS_MORE)
                    level_fog_near_distance += FOG_DISTANCE_STEP;
                if (keys & KEYS_LESS)
                    level_fog_near_distance -= FOG_DISTANCE_STEP;
                if (level_fog_near_distance > level_fog_far_distance)
                    level_fog_near_distance = level_fog_far_distance;
                else if (level_fog_near_distance < 0.0f)
                    level_fog_near_distance = 0.0f;
            }
            if (gDebugFreeCamLvl.row == DEBUG_FOG_FAR_DISTANCE) {
                s64 keys = PAD_KEYS.l;
                if (keys & KEYS_MORE)
                    level_fog_far_distance += FOG_DISTANCE_STEP;
                if (keys & KEYS_LESS)
                    level_fog_far_distance -= FOG_DISTANCE_STEP;
                if (level_fog_far_distance > FOG_DISTANCE_MAX)
                    level_fog_far_distance = FOG_DISTANCE_MAX;
                else if (level_fog_far_distance < level_fog_near_distance)
                    level_fog_far_distance = level_fog_near_distance;
            }
            if (gDebugFreeCamLvl.row == DEBUG_FOG_NEAR_INTENSITY) {
                s64 keys = PAD_KEYS.l;
                if (keys & KEYS_MORE)
                    level_fog_near_intensity -= FOG_STRENGTH_STEP;
                if (keys & KEYS_LESS)
                    level_fog_near_intensity += FOG_STRENGTH_STEP;
                if (level_fog_near_intensity > 255.0f)
                    level_fog_near_intensity = 255.0f;
                else if (level_fog_near_intensity < 0.0f)
                    level_fog_near_intensity = 0.0f;
            }
            if (gDebugFreeCamLvl.row == DEBUG_FOG_FAR_INTENSITY) {
                s64 keys = PAD_KEYS.l;
                if (keys & KEYS_MORE)
                    level_fog_far_intensity -= FOG_STRENGTH_STEP;
                if (keys & KEYS_LESS)
                    level_fog_far_intensity += FOG_STRENGTH_STEP;
                if (level_fog_far_intensity > 255.0f)
                    level_fog_far_intensity = 255.0f;
                else if (level_fog_far_intensity < 0.0f)
                    level_fog_far_intensity = 0.0f;
            }
            if (gDebugFreeCamLvl.row == DEBUG_FOG_RED) {
                if (level_fog_color_red[0] < 255 && (PAD_KEYS.l & KEYS_MORE))
                    ++level_fog_color_red[0];
                if (level_fog_color_red[0] > 0 && (PAD_KEYS.l & KEYS_LESS))
                    --level_fog_color_red[0];
            }
            if (gDebugFreeCamLvl.row == DEBUG_FOG_GREEN) {
                if (level_fog_color_green[0] < 255 && (PAD_KEYS.l & KEYS_MORE))
                    ++level_fog_color_green[0];
                if (level_fog_color_green[0] > 0 && (PAD_KEYS.l & KEYS_LESS))
                    --level_fog_color_green[0];
            }
            if (gDebugFreeCamLvl.row == DEBUG_FOG_BLUE) {
                if (level_fog_color_blue[0] < 255 && (PAD_KEYS.l & KEYS_MORE))
                    ++level_fog_color_blue[0];
                if (level_fog_color_blue[0] > 0 && (PAD_KEYS.l & KEYS_LESS))
                    --level_fog_color_blue[0];
            }
            UpdateFog();
            break;
        /* Two switches, and two rows that write where the camera is to files on the host: a new occlusion sample, or
           a start point. */
        case DEBUG_COLUMN_MISC:
            if (gDebugFreeCamLvl.row == DEBUG_MISC_BATTLE_CAMERA &&
                (g_controller_state.pressed & (PAD_CROSS | PAD_TRIANGLE)))
                gDebugFreeCamLvl.no_battle_camera = !gDebugFreeCamLvl.no_battle_camera;
            if (gDebugFreeCamLvl.row == DEBUG_MISC_ACTUATOR &&
                (g_controller_state.pressed & (PAD_CROSS | PAD_TRIANGLE)))
                gDebugFreeCamLvl.actuator = !gDebugFreeCamLvl.actuator;
            if (gDebugFreeCamLvl.row == DEBUG_MISC_SAVE_SAMPLE &&
                (g_controller_state.pressed & (PAD_CROSS | PAD_CIRCLE | PAD_SQUARE | PAD_TRIANGLE))) {
                extern char level_file_path_format;
                char *fmt = level_directory;
                char *dev = &level_file_path_format;
                s32 i = 0, found, fd, size;
                {
                    float *p;
                    s32 count = occlusion_sample_count;
                    found = 0;
                    if (count > 0) {
                        p = g_occlusion_samples;
                        do {
                            if (p[0] < gCameraLvl.pos.f[0] + 0.5f && p[0] > gCameraLvl.pos.f[0] - 0.5f &&
                                p[1] < gCameraLvl.pos.f[1] + 0.5f && p[1] > gCameraLvl.pos.f[1] - 0.5f &&
                                p[2] < gCameraLvl.pos.f[2] + 0.5f && p[2] > gCameraLvl.pos.f[2] - 0.5f) {
                                found = 1;
                                break;
                            }
                            /* BUG: a sample is three numbers, but this goes on by one: it compares numbers of two
                               samples, and only reaches the first third of them. */
                            p++;
                        } while (++i < count);
                    }
                }
                if (found)
                    break;
                sprintf(buf.sample.path, dev, fmt, g_current_level_index, occlusion_deltas_file_name,
                        iso_version_suffix);
                sprintf(buf.sample.text, add_sample_format, float_to_double(gCameraLvl.pos.f[0]),
                        float_to_double(gCameraLvl.pos.f[1]), float_to_double(gCameraLvl.pos.f[2]));
                fd = sceOpen(buf.sample.path, FILE_READ | FILE_WRITE | FILE_APPEND | FILE_CREATE);
                if (fd >= 0) {
                    sceLseek(fd, 0, FILE_FROM_END);
                    sceWrite(fd, buf.sample.text, libc_strlen(buf.sample.text));
                    sceClose(fd);
                    gDebugFreeCamLvl.sample_saved = 'y';
                }
                {
                    float *samples = g_occlusion_samples;
                    sprintf(buf.sample.path, dev, fmt, g_current_level_index, occlusion_samples_file_name,
                            iso_version_suffix);
                    fd = sceOpen(buf.sample.path, FILE_READ | FILE_WRITE | FILE_APPEND | FILE_CREATE);
                    if (fd >= 0) {
                        sceLseek(fd, 0, FILE_FROM_END);
                        sceWrite(fd, &gCameraLvl.pos.f[0], 4);
                        sceWrite(fd, &gCameraLvl.pos.f[1], 4);
                        sceWrite(fd, &gCameraLvl.pos.f[2], 4);
                        sceLseek(fd, 0, FILE_FROM_START);
                        size = sceLseek(fd, 0, FILE_FROM_END);
                        if (size <= SAMPLES_FILE_MAX) {
                            sceLseek(fd, 0, FILE_FROM_START);
                            sceRead(fd, samples, size);
                            occlusion_sample_count = size / SAMPLE_BYTES;
                        } else
                            occlusion_sample_count = 0;
                        sceClose(fd);
                    }
                }
            }
            if (gDebugFreeCamLvl.row == DEBUG_MISC_SAVE_START &&
                (g_controller_state.pressed & (PAD_CROSS | PAD_CIRCLE | PAD_SQUARE | PAD_TRIANGLE))) {
                /* KEPT: char and char[] are addressed differently at -G2. */
                extern char level_file_path_format[];
                s32 fd;
                sprintf(buf.start.path, level_file_path_format, level_directory, g_current_level_index,
                        occlusion_deltas_file_name, iso_version_suffix);
                sprintf(buf.start.text, start_point_format, float_to_double(gCameraLvl.pos.f[0]),
                        float_to_double(gCameraLvl.pos.f[1]), float_to_double(gCameraLvl.pos.f[2]));
                fd = sceOpen(buf.start.path, FILE_READ | FILE_WRITE | FILE_APPEND | FILE_CREATE);
                if (fd >= 0) {
                    sceLseek(fd, 0, FILE_FROM_END);
                    sceWrite(fd, buf.start.text, libc_strlen(buf.start.text));
                    sceClose(fd);
                    gDebugFreeCamLvl.start_saved = 'y';
                }
            }
            break;
    }
}
extern s32 skip_frame MACRO_ADDR;
extern volatile s32 debug_text_flush_wait_flag MACRO_ADDR;

extern void flush_debug_text_queue(void);

extern double float_to_double(float);
extern char debug_menu_title_text[];
extern char debug_menu_title_underline[];
extern char debug_menu_update_heading[];
extern char debug_menu_update_heading_underline[];
extern char debug_menu_ratchet_update_label[];
extern char debug_menu_mobys_update_label[];
extern char debug_menu_parts_update_label[];
extern char debug_menu_camera_update_label[];
extern char debug_menu_step_update_label[];
extern char debug_menu_selection_marker[];
extern char debug_menu_mode_heading[];
extern char debug_menu_section_heading_underline[];
extern char debug_menu_control_mode_label[];
extern char debug_menu_profiler_mode_label[];
extern char debug_menu_occlusion_mode_label[];
extern char debug_menu_bookmark_label[];
extern char debug_menu_invincibility_label[];
extern char debug_menu_draw_distance_override_label[];
extern char debug_menu_collision_mode_label[];
extern char debug_menu_television_mode_label[];
extern char debug_menu_screen_mode_label[];
extern char debug_menu_scene_label[];
extern char debug_menu_integer_format[];
extern char debug_menu_no_scene_text[];
extern char debug_menu_segment_label[];
extern char debug_menu_segment_visited_format[];
extern char debug_menu_draw_heading[];
extern char debug_menu_darken_draw_label[];
extern char debug_menu_environment_collision_draw_label[];
extern char debug_menu_moby_collision_draw_label[];
extern char debug_menu_hero_collision_draw_label[];
extern char debug_menu_bounding_spheres_draw_label[];
extern char debug_menu_cameras_draw_label[];
extern char debug_menu_cuboids_draw_label[];
extern char debug_menu_samples_draw_label[];
extern char debug_menu_text_draw_label[];
extern char debug_menu_ammo_heading[];
extern char debug_menu_suck_cannon_label[];
extern char debug_menu_morph_ray_label[];
extern char debug_menu_inflato_r_label[];
extern char debug_menu_ryno_label[];
extern char debug_menu_droids_label[];
extern char debug_menu_bomb_label[];
extern char debug_menu_devastator_label[];
extern char debug_menu_visibomb_label[];
extern char debug_menu_agents_label[];
extern char debug_menu_pyrocitor_label[];
extern char debug_menu_tesla_label[];
extern char debug_menu_mine_glove_label[];
extern char debug_menu_blaster_label[];
extern char debug_menu_bolts_label[];
extern char debug_menu_fog_heading[];
extern char debug_menu_fog_heading_underline[];
extern char debug_menu_fog_near_distance_label[];
extern char debug_menu_fog_float_format[];
extern char debug_menu_fog_near_intensity_label[];
extern char debug_menu_fog_far_distance_label[];
extern char debug_menu_fog_far_intensity_label[];
extern char debug_menu_fog_red_label[];
extern char debug_menu_fog_green_label[];
extern char debug_menu_fog_blue_label[];
extern char debug_menu_misc_heading[];
extern char debug_menu_battle_camera_label[];
extern char debug_menu_actuator_label[];
extern char debug_menu_sample_capture_label[];
extern char debug_menu_start_capture_label[];
extern char *debug_menu_toggle_value_texts[];
extern char *debug_menu_control_mode_texts[];
extern char *debug_menu_draw_distance_override_texts[];
extern char *debug_menu_collision_mode_texts[];
extern char *debug_menu_television_mode_texts[];
extern char *debug_menu_screen_mode_texts[];
extern char *debug_menu_occlusion_mode_texts[];
extern char *debug_menu_profiler_mode_texts[];

#define DEBUG_TITLE_COLOUR 0x80C0C000
#define DEBUG_HEADING_COLOUR 0x8000C000
#define DEBUG_LABEL_COLOUR 0x8000C0C0
#define DEBUG_VALUE_COLOUR 0x80F0F0F0
#define DEBUG_MARKER_COLOUR 0x800000C0
#define DEBUG_GOLD_COLOUR 0x80406080

/* Where the text for a flag is in debug_menu_toggle_value_texts: "off" comes first, then "on". */
static __inline__ int toggle_text_offset(int flag) {
    if (!flag)
        return 0;
    return sizeof(char *);
}
#define TOGGLE_TEXT(flag) (*(char **)((char *)debug_menu_toggle_value_texts + toggle_text_offset(flag)))

#define TEXT_ROW 15 /* pixels from one row to the next */

/* Draws the debug menu: six columns, each with a heading, its rows, and a mark at the chosen row. */
void draw_debug_menu(void) {
    char buf[16];
    int missions;
    char *fmt;
    s32 *ammo;
    u8 *gold;

    clear_large_picture();
    if (skip_frame == 0) {
        print_debug_text_centered(256, 16, DEBUG_TITLE_COLOUR, debug_menu_title_text);
        print_debug_text_centered(256, 24, DEBUG_TITLE_COLOUR, debug_menu_title_underline);
        print_debug_text(12, 44, DEBUG_HEADING_COLOUR, debug_menu_update_heading);
        print_debug_text(12, 50, DEBUG_HEADING_COLOUR, debug_menu_update_heading_underline);
        print_debug_text(20, 64, DEBUG_LABEL_COLOUR, debug_menu_ratchet_update_label);
        print_debug_text(108, 64, DEBUG_VALUE_COLOUR, TOGGLE_TEXT(gDebugFreeCamLvl.run_flags & DEBUG_RUN_HERO));
        print_debug_text(20, 79, DEBUG_LABEL_COLOUR, debug_menu_mobys_update_label);
        print_debug_text(108, 79, DEBUG_VALUE_COLOUR, TOGGLE_TEXT(gDebugFreeCamLvl.run_flags & DEBUG_RUN_MOBYS));
        print_debug_text(20, 94, DEBUG_LABEL_COLOUR, debug_menu_parts_update_label);
        print_debug_text(108, 94, DEBUG_VALUE_COLOUR, TOGGLE_TEXT(gDebugFreeCamLvl.run_flags & DEBUG_RUN_PARTS));
        print_debug_text(20, 109, DEBUG_LABEL_COLOUR, debug_menu_camera_update_label);
        print_debug_text(108, 109, DEBUG_VALUE_COLOUR, TOGGLE_TEXT(gDebugFreeCamLvl.run_flags & DEBUG_RUN_CAMERA));
        print_debug_text(20, 124, DEBUG_LABEL_COLOUR, debug_menu_step_update_label);
        print_debug_text(108, 124, DEBUG_VALUE_COLOUR, TOGGLE_TEXT(gDebugFreeCamLvl.run_flags & DEBUG_RUN_STEPS));
        if (gDebugFreeCamLvl.column == DEBUG_COLUMN_UPDATE) {
            print_debug_text(9, gDebugFreeCamLvl.row * TEXT_ROW + 64, DEBUG_MARKER_COLOUR, debug_menu_selection_marker);
        }
        print_debug_text(168, 44, DEBUG_HEADING_COLOUR, debug_menu_mode_heading);
        print_debug_text(168, 50, DEBUG_HEADING_COLOUR, debug_menu_section_heading_underline);
        print_debug_text(176, 64, DEBUG_LABEL_COLOUR, debug_menu_control_mode_label);
        print_debug_text(264, 64, DEBUG_VALUE_COLOUR, debug_menu_control_mode_texts[gDebugFreeCamLvl.control]);
        print_debug_text(176, 79, DEBUG_LABEL_COLOUR, debug_menu_profiler_mode_label);
        print_debug_text(264, 79, DEBUG_VALUE_COLOUR, debug_menu_profiler_mode_texts[gDebugFreeCamLvl.profiler_mode]);
        print_debug_text(176, 94, DEBUG_LABEL_COLOUR, debug_menu_occlusion_mode_label);
        print_debug_text(264, 94, DEBUG_VALUE_COLOUR, debug_menu_occlusion_mode_texts[gDebugFreeCamLvl.occlusion_mode]);
        print_debug_text(176, 109, DEBUG_LABEL_COLOUR, debug_menu_bookmark_label);
        print_debug_text(264, 109, DEBUG_VALUE_COLOUR,
                         debug_menu_toggle_value_texts[(gDebugFreeCamLvl.no_bookmark != 0) ? 0 : 1]);
        print_debug_text(176, 124, DEBUG_LABEL_COLOUR, debug_menu_invincibility_label);
        print_debug_text(264, 124, DEBUG_VALUE_COLOUR, debug_menu_toggle_value_texts[gDebugFreeCamLvl.invincible]);
        print_debug_text(176, 139, DEBUG_LABEL_COLOUR, debug_menu_draw_distance_override_label);
        print_debug_text(264, 139, DEBUG_VALUE_COLOUR,
                         debug_menu_draw_distance_override_texts[gDebugFreeCamLvl.draw_near]);
        print_debug_text(176, 154, DEBUG_LABEL_COLOUR, debug_menu_collision_mode_label);
        print_debug_text(264, 154, DEBUG_VALUE_COLOUR,
                         debug_menu_collision_mode_texts[gDebugFreeCamLvl.collision_mode]);
        print_debug_text(176, 169, DEBUG_LABEL_COLOUR, debug_menu_television_mode_label);
        print_debug_text(264, 169, DEBUG_VALUE_COLOUR,
                         debug_menu_television_mode_texts[gDebugFreeCamLvl.television_mode]);
        print_debug_text(176, 184, DEBUG_LABEL_COLOUR, debug_menu_screen_mode_label);
        print_debug_text(264, 184, DEBUG_VALUE_COLOUR, debug_menu_screen_mode_texts[gDebugFreeCamLvl.small_screen]);
        print_debug_text(176, 199, DEBUG_LABEL_COLOUR, debug_menu_scene_label);
        if (gDebugFreeCamLvl.scene >= 0) {
            sprintf(buf, debug_menu_integer_format, gDebugFreeCamLvl.scene);
            print_debug_text(264, 199, DEBUG_VALUE_COLOUR, buf);
        } else {
            print_debug_text(264, 199, DEBUG_VALUE_COLOUR, debug_menu_no_scene_text);
        }
        missions = DEBUG_SEGMENT_COUNT;
        print_debug_text(176, 214, DEBUG_LABEL_COLOUR, debug_menu_segment_label);
        {
            int mission = gDebugFreeCamLvl.segment;
            sprintf(buf, debug_menu_segment_visited_format, mission,
                    (VIA_BASE(saved_mission_state))[mission + g_current_level_index * missions]);
        }
        print_debug_text(264, 214, DEBUG_VALUE_COLOUR, buf);
        if (gDebugFreeCamLvl.column == DEBUG_COLUMN_MODE) {
            print_debug_text(165, gDebugFreeCamLvl.row * TEXT_ROW + 64, DEBUG_MARKER_COLOUR,
                             debug_menu_selection_marker);
        }
        print_debug_text(344, 44, DEBUG_HEADING_COLOUR, debug_menu_draw_heading);
        print_debug_text(344, 50, DEBUG_HEADING_COLOUR, debug_menu_section_heading_underline);
        print_debug_text(352, 64, DEBUG_LABEL_COLOUR, debug_menu_darken_draw_label);
        print_debug_text(460, 64, DEBUG_VALUE_COLOUR, TOGGLE_TEXT(gDebugFreeCamLvl.draw_flags & DEBUG_DRAW_DARKEN));
        print_debug_text(352, 79, DEBUG_LABEL_COLOUR, debug_menu_environment_collision_draw_label);
        print_debug_text(460, 79, DEBUG_VALUE_COLOUR,
                         TOGGLE_TEXT(gDebugFreeCamLvl.draw_flags & DEBUG_DRAW_LEVEL_COLLISION));
        print_debug_text(352, 94, DEBUG_LABEL_COLOUR, debug_menu_moby_collision_draw_label);
        print_debug_text(460, 94, DEBUG_VALUE_COLOUR,
                         TOGGLE_TEXT(gDebugFreeCamLvl.draw_flags & DEBUG_DRAW_MOBY_COLLISION));
        print_debug_text(352, 109, DEBUG_LABEL_COLOUR, debug_menu_hero_collision_draw_label);
        print_debug_text(460, 109, DEBUG_VALUE_COLOUR,
                         TOGGLE_TEXT(gDebugFreeCamLvl.draw_flags & DEBUG_DRAW_HERO_COLLISION));
        print_debug_text(352, 124, DEBUG_LABEL_COLOUR, debug_menu_bounding_spheres_draw_label);
        print_debug_text(460, 124, DEBUG_VALUE_COLOUR, TOGGLE_TEXT(gDebugFreeCamLvl.draw_flags & DEBUG_DRAW_SPHERES));
        print_debug_text(352, 139, DEBUG_LABEL_COLOUR, debug_menu_cameras_draw_label);
        print_debug_text(460, 139, DEBUG_VALUE_COLOUR, TOGGLE_TEXT(gDebugFreeCamLvl.draw_flags & DEBUG_DRAW_CAMERAS));
        print_debug_text(352, 154, DEBUG_LABEL_COLOUR, debug_menu_cuboids_draw_label);
        print_debug_text(460, 154, DEBUG_VALUE_COLOUR, TOGGLE_TEXT(gDebugFreeCamLvl.draw_flags & DEBUG_DRAW_CUBOIDS));
        print_debug_text(352, 169, DEBUG_LABEL_COLOUR, debug_menu_samples_draw_label);
        print_debug_text(460, 169, DEBUG_VALUE_COLOUR, TOGGLE_TEXT(gDebugFreeCamLvl.draw_flags & DEBUG_DRAW_SAMPLES));
        print_debug_text(352, 184, DEBUG_LABEL_COLOUR, debug_menu_text_draw_label);
        print_debug_text(460, 184, DEBUG_VALUE_COLOUR, TOGGLE_TEXT(gDebugFreeCamLvl.draw_flags & DEBUG_DRAW_TEXT));
        if (gDebugFreeCamLvl.column == DEBUG_COLUMN_DRAW) {
            print_debug_text(341, gDebugFreeCamLvl.row * TEXT_ROW + 62, DEBUG_MARKER_COLOUR,
                             debug_menu_selection_marker);
        }
        print_debug_text(12, 166, DEBUG_HEADING_COLOUR, debug_menu_ammo_heading);
        print_debug_text(12, 172, DEBUG_HEADING_COLOUR, debug_menu_section_heading_underline);
        if (gDebugFreeCamLvl.column == DEBUG_COLUMN_AMMO) {
            print_debug_text(9, gDebugFreeCamLvl.row * TEXT_ROW + 184, DEBUG_MARKER_COLOUR,
                             debug_menu_selection_marker);
        }
        print_debug_text(20, 186, DEBUG_LABEL_COLOUR, debug_menu_suck_cannon_label);
        /* KEPT: &gold_weapon_purchased. VIA_BASE gives other registers. */
        gold = gold_weapon_purchased;
        sprintf(buf, debug_menu_integer_format, (s32)gold[ITEM_SUCK_CANNON]);
        print_debug_text(122, 186, DEBUG_GOLD_COLOUR, buf);
        print_debug_text(20, 201, DEBUG_LABEL_COLOUR, debug_menu_morph_ray_label);
        sprintf(buf, debug_menu_integer_format, (s32)gold[ITEM_MORPH_O_RAY]);
        print_debug_text(122, 201, DEBUG_GOLD_COLOUR, buf);
        print_debug_text(20, 216, DEBUG_LABEL_COLOUR, debug_menu_inflato_r_label);
        sprintf(buf, debug_menu_integer_format, (s32)gold[ITEM_DECOY_GLOVE]);
        print_debug_text(122, 216, DEBUG_GOLD_COLOUR, buf);
        print_debug_text(20, 231, DEBUG_LABEL_COLOUR, debug_menu_ryno_label);
        ammo = (s32 *)VIA_BASE(weapon_ammo_counts);
        sprintf(buf, debug_menu_integer_format, ammo[ITEM_RYNO]);
        print_debug_text(140, 231, DEBUG_VALUE_COLOUR, buf);
        print_debug_text(20, 246, DEBUG_LABEL_COLOUR, debug_menu_droids_label);
        sprintf(buf, debug_menu_integer_format, ammo[ITEM_DRONE_DEVICE]);
        print_debug_text(140, 246, DEBUG_VALUE_COLOUR, buf);
        print_debug_text(20, 261, DEBUG_LABEL_COLOUR, debug_menu_bomb_label);
        sprintf(buf, debug_menu_integer_format, ammo[ITEM_BOMB_GLOVE]);
        print_debug_text(140, 261, DEBUG_VALUE_COLOUR, buf);
        sprintf(buf, debug_menu_integer_format, (s32)gold[ITEM_BOMB_GLOVE]);
        print_debug_text(122, 261, DEBUG_GOLD_COLOUR, buf);
        print_debug_text(20, 276, DEBUG_LABEL_COLOUR, debug_menu_devastator_label);
        sprintf(buf, debug_menu_integer_format, ammo[ITEM_DEVASTATOR]);
        print_debug_text(140, 276, DEBUG_VALUE_COLOUR, buf);
        sprintf(buf, debug_menu_integer_format, (s32)gold[ITEM_DEVASTATOR]);
        print_debug_text(122, 276, DEBUG_GOLD_COLOUR, buf);
        print_debug_text(20, 291, DEBUG_LABEL_COLOUR, debug_menu_visibomb_label);
        sprintf(buf, debug_menu_integer_format, ammo[ITEM_VISIBOMB]);
        print_debug_text(140, 291, DEBUG_VALUE_COLOUR, buf);
        print_debug_text(20, 306, DEBUG_LABEL_COLOUR, debug_menu_agents_label);
        sprintf(buf, debug_menu_integer_format, ammo[ITEM_GLOVE_OF_DOOM]);
        print_debug_text(140, 306, DEBUG_VALUE_COLOUR, buf);
        sprintf(buf, debug_menu_integer_format, (s32)gold[ITEM_GLOVE_OF_DOOM]);
        print_debug_text(122, 306, DEBUG_GOLD_COLOUR, buf);
        print_debug_text(20, 321, DEBUG_LABEL_COLOUR, debug_menu_pyrocitor_label);
        sprintf(buf, debug_menu_integer_format, ammo[ITEM_PYROCITOR]);
        print_debug_text(140, 321, DEBUG_VALUE_COLOUR, buf);
        sprintf(buf, debug_menu_integer_format, (s32)gold[ITEM_PYROCITOR]);
        print_debug_text(122, 321, DEBUG_GOLD_COLOUR, buf);
        print_debug_text(20, 336, DEBUG_LABEL_COLOUR, debug_menu_tesla_label);
        sprintf(buf, debug_menu_integer_format, ammo[ITEM_TESLA_CLAW]);
        print_debug_text(140, 336, DEBUG_VALUE_COLOUR, buf);
        sprintf(buf, debug_menu_integer_format, (s32)gold[ITEM_TESLA_CLAW]);
        print_debug_text(122, 336, DEBUG_GOLD_COLOUR, buf);
        print_debug_text(20, 351, DEBUG_LABEL_COLOUR, debug_menu_mine_glove_label);
        sprintf(buf, fmt = debug_menu_integer_format, ammo[ITEM_MINE_GLOVE]);
        print_debug_text(140, 351, DEBUG_VALUE_COLOUR, buf);
        sprintf(buf, fmt, (s32)gold[ITEM_MINE_GLOVE]);
        print_debug_text(122, 351, DEBUG_GOLD_COLOUR, buf);
        print_debug_text(20, 366, DEBUG_LABEL_COLOUR, debug_menu_blaster_label);
        sprintf(buf, fmt, ammo[ITEM_BLASTER]);
        print_debug_text(140, 366, DEBUG_VALUE_COLOUR, buf);
        sprintf(buf, fmt, (s32)gold[ITEM_BLASTER]);
        print_debug_text(122, 366, DEBUG_GOLD_COLOUR, buf);
        print_debug_text(20, 381, DEBUG_LABEL_COLOUR, debug_menu_bolts_label);
        sprintf(buf, fmt, gBolts);
        print_debug_text(140, 381, DEBUG_VALUE_COLOUR, buf);
        print_debug_text(188, 256, DEBUG_HEADING_COLOUR, debug_menu_fog_heading);
        print_debug_text(188, 262, DEBUG_HEADING_COLOUR, debug_menu_fog_heading_underline);
        if (gDebugFreeCamLvl.column == DEBUG_COLUMN_FOG) {
            print_debug_text(185, gDebugFreeCamLvl.row * TEXT_ROW + 274, DEBUG_MARKER_COLOUR,
                             debug_menu_selection_marker);
        }
        print_debug_text(196, 276, DEBUG_LABEL_COLOUR, debug_menu_fog_near_distance_label);
        sprintf(buf, debug_menu_fog_float_format, float_to_double(level_fog_near_distance * (1.0f / 1024)));
        print_debug_text(284, 276, DEBUG_VALUE_COLOUR, buf);
        print_debug_text(196, 291, DEBUG_LABEL_COLOUR, debug_menu_fog_near_intensity_label);
        sprintf(buf, debug_menu_fog_float_format, float_to_double(100.0f - (level_fog_near_intensity / 2.55f)));
        print_debug_text(284, 291, DEBUG_VALUE_COLOUR, buf);
        print_debug_text(196, 306, DEBUG_LABEL_COLOUR, debug_menu_fog_far_distance_label);
        sprintf(buf, debug_menu_fog_float_format, float_to_double(level_fog_far_distance * (1.0f / 1024)));
        print_debug_text(284, 306, DEBUG_VALUE_COLOUR, buf);
        print_debug_text(196, 321, DEBUG_LABEL_COLOUR, debug_menu_fog_far_intensity_label);
        sprintf(buf, debug_menu_fog_float_format, float_to_double(100.0f - (level_fog_far_intensity / 2.55f)));
        print_debug_text(284, 321, DEBUG_VALUE_COLOUR, buf);
        print_debug_text(196, 336, DEBUG_LABEL_COLOUR, debug_menu_fog_red_label);
        sprintf(buf, fmt, (s32)level_fog_color_red[0]);
        print_debug_text(284, 336, DEBUG_VALUE_COLOUR, buf);
        print_debug_text(196, 351, DEBUG_LABEL_COLOUR, debug_menu_fog_green_label);
        sprintf(buf, fmt, (s32)level_fog_color_green[0]);
        print_debug_text(284, 351, DEBUG_VALUE_COLOUR, buf);
        print_debug_text(196, 366, DEBUG_LABEL_COLOUR, debug_menu_fog_blue_label);
        sprintf(buf, fmt, (s32)level_fog_color_blue[0]);
        print_debug_text(284, 366, DEBUG_VALUE_COLOUR, buf);
        print_debug_text(352, 256, DEBUG_HEADING_COLOUR, debug_menu_misc_heading);
        print_debug_text(352, 262, DEBUG_HEADING_COLOUR, debug_menu_section_heading_underline);
        if (gDebugFreeCamLvl.column == DEBUG_COLUMN_MISC) {
            print_debug_text(349, gDebugFreeCamLvl.row * TEXT_ROW + 274, DEBUG_MARKER_COLOUR,
                             debug_menu_selection_marker);
        }
        print_debug_text(360, 276, DEBUG_LABEL_COLOUR, debug_menu_battle_camera_label);
        print_debug_text(458, 276, DEBUG_VALUE_COLOUR,
                         debug_menu_toggle_value_texts[(gDebugFreeCamLvl.no_battle_camera != 0) ? 0 : 1]);
        print_debug_text(360, 291, DEBUG_LABEL_COLOUR, debug_menu_actuator_label);
        print_debug_text(458, 291, DEBUG_VALUE_COLOUR, debug_menu_toggle_value_texts[gDebugFreeCamLvl.actuator]);
        print_debug_text(360, 306, DEBUG_LABEL_COLOUR, debug_menu_sample_capture_label);
        buf[1] = 0;
        buf[0] = gDebugFreeCamLvl.sample_saved;
        print_debug_text(458, 306, DEBUG_VALUE_COLOUR, buf);
        print_debug_text(360, 321, DEBUG_LABEL_COLOUR, debug_menu_start_capture_label);
        buf[1] = 0;
        buf[0] = gDebugFreeCamLvl.start_saved;
        print_debug_text(458, 321, DEBUG_VALUE_COLOUR, buf);
        flush_debug_text_queue();
        while (debug_text_flush_wait_flag & 1) {
            /* an empty loop, and nothing in the game sets the flag: only a debugger can hold a frame here */
        }
    }
}

/* ---- Counters, the occlusion grid, and the reset for a new level ---- */

/* Two counters of the frame, far apart in the data (frame_roll_counters_base). */
typedef struct FrameCounters {
    u8 pad0[0x1B0];
    s32 cleared; /* 0x1B0 */
    u8 pad1B4[0x1B0];
    s32 count; /* 0x364 */
    s32 last_count; /* 0x368: of the frame before */
} FrameCounters;

extern FrameCounters frame_roll_counters_base;

/* Starts a new frame for two counters: one is kept in the word behind it and starts again, the other only starts
   again. What they count is not known. */
void frame_roll_counter(void) {
    FrameCounters *counters = &frame_roll_counters_base;
    int last = counters->count;
    counters->count = 0;
    counters->cleared = 0;
    counters->last_count = last;
}

/* A list of the occlusion grid: the first cell it has, how many, and one entry for each: in the first list the place of
   the list for that z, in the second of the list for that y, both in words from the start of the grid (0 none), in the
   third the number of the record (OCCLUSION_NONE none). */
#define LIST_START 0
#define LIST_COUNT 1
#define LIST_ENTRIES 2
#define OCCLUSION_NONE 65535
#define OCCLUSION_RECORD_BYTES 128

/* Looks cell (x, y, z) up in the occlusion grid: 0 when it is outside or empty, else the address of its 128 bytes with
   a bit for each piece of the level that can be seen from there. */
int OcclGrid_Lookup(int x, int y, int z) {
    char *grid = occlusion_grid;
    char *records = grid + *(int *)grid;
    unsigned short *list = (unsigned short *)(grid + 4);
    int row_z, row_y, row_x;

    row_z = z - list[LIST_START];
    if (row_z < 0)
        return 0;
    if (row_z >= list[LIST_COUNT])
        return 0;
    if (list[row_z + LIST_ENTRIES] == 0)
        return 0;
    list = (unsigned short *)(grid + list[row_z + LIST_ENTRIES] * 4);
    row_y = y - list[LIST_START];
    if (row_y < 0)
        return 0;
    if (row_y >= list[LIST_COUNT])
        return 0;
    if (list[row_y + LIST_ENTRIES] == 0)
        return 0;
    list = (unsigned short *)(grid + list[row_y + LIST_ENTRIES] * 4);
    row_x = x - list[LIST_START];
    if (row_x < 0 || row_x >= list[LIST_COUNT])
        return 0;
    if (list[row_x + LIST_ENTRIES] == OCCLUSION_NONE)
        return 0;
    return (int)(records + list[row_x + LIST_ENTRIES] * OCCLUSION_RECORD_BYTES);
}
/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L00_001F767C);

extern int level_reset_counter_524 MACRO_ADDR;
extern int level_reset_counter_52c MACRO_ADDR;
extern int level_reset_counter_530 MACRO_ADDR;
extern int level_reset_counter_528 MACRO_ADDR;
extern int ground_shadow_count MACRO_ADDR;
extern int level_reset_counter_3f0 MACRO_ADDR;
extern int level_reset_counter_3f4 MACRO_ADDR;
extern int level_letterbox_enabled MACRO_ADDR;
extern int level_letterbox_bar_height MACRO_ADDR;
extern int level_occl_fallback_mode MACRO_ADDR;
extern int level_pool_draw_tiles MACRO_ADDR;
extern int level_pool_draw_places MACRO_ADDR;
extern int level_pool_draw_count MACRO_ADDR;
extern int water_patches_field_c MACRO_ADDR;
extern int visibomb_render_override_active SDATA(visibomb_render_override_active);
extern int level_screen_fade_on SDATA(level_screen_fade_on);
extern int level_screen_overlay_on SDATA(level_screen_overlay_on);

/* Clears what the last level left behind: counters, effects of the screen and the water patches. */
void Level_ResetGameplayGlobals(void) {
    level_reset_counter_524 = 0;
    level_reset_counter_52c = 0;
    level_reset_counter_530 = 0;
    level_reset_counter_528 = 0;
    ground_shadow_count = 0;
    level_reset_counter_3f0 = 0;
    level_reset_counter_3f4 = 0;
    level_letterbox_enabled = 0;
    level_letterbox_bar_height = 0;
    visibomb_render_override_active = 0;
    level_screen_fade_on = 0;
    level_screen_overlay_on = 0;
    level_occl_fallback_mode = 0;
    level_pool_draw_tiles = 0;
    level_pool_draw_places = 0;
    level_pool_draw_count = 0;
    water_patches_field_c = 0;
}

/* ---- What each game mode draws ---- */

extern int skip_frame MACRO_ADDR;
extern int level_game_mode MACRO_ADDR;
extern int level_draw_enable_mask MACRO_ADDR;
extern unsigned char hero_hidden[] NOT_SDA; /* &g_hero.hide_hero */

/* g_hero.fall_fade_pending: the screen is black and the level starts again, as after a death (count_hero_death).
   KEPT: the bytes need the name of an earlier field. */
#define HERO_FALL_FADE_PENDING (hero_hidden[12])

/* level_draw_enable_mask: all there is, and the world without the HUD behind the menu. */
#define SHOW_ALL (DRAW_GAME_SCENE | DRAW_HUD | DRAW_EMPTY_HOOK)

/* GAME_MODE_PLAY: draws the whole frame of the game, but not when the level is about to start again. The frame itself
   is in draw_whole_frame (src/game/render/draw.c). */
void draw_play_frame(void) {
    if (skip_frame == 0 && HERO_FALL_FADE_PENDING == 0) {
        level_draw_enable_mask = SHOW_ALL;
        if (level_game_mode == GAME_MODE_MENU)
            level_draw_enable_mask = DRAW_GAME_SCENE;
        draw_whole_frame();
    }
}

/* GAME_MODE_MESSAGE: the message over the game, or over the menu when it was open. get_mode_before_message gives the
   mode from before the message. */
void draw_message_frame(void) {
    if (skip_frame == 0) {
        if (get_mode_before_message() == GAME_MODE_PLAY) {
            clear_large_picture();
            level_draw_enable_mask = SHOW_ALL;
            draw_whole_frame();
        } else {
            if (get_mode_before_message() == GAME_MODE_MENU)
                draw_pause_menu_pages(1);
        }
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
        emit_rgba_draw_packet(0, 0, 0, 64); /* makes what is behind the message darker */
#endif
        draw_freeze_message_box();
    }
}

/* GAME_MODE_MENU: the pause menu. */
void draw_pause_menu_mode(void) {
    if (skip_frame == 0)
        draw_pause_menu_pages(0);
}

extern Slideshow slideshow MACRO_ADDR;
extern float gFadeLvl MACRO_ADDR;
extern TimedText timed_text_records[];

extern int truncate_float_to_s32(float);

extern void draw_timed_text(void *, int);

#if defined(VERSION_US) || defined(VERSION_PAL_V1)
#define TIMED_TEXT_COUNT 183
#endif

/* GAME_MODE_SLIDESHOW: the picture, the fade over it and the texts. */
void draw_framebuffer_with_timed_text(void) {
    TimedText *entry;
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
    int left;
#else
    TimedText *drawn; /* the same as entry */
#endif

    if (skip_frame == 0) {
        queue_framebuffer_upload(slideshow.shown);
        if (0.0f < gFadeLvl) {
            if (1.0f < gFadeLvl) {
                gFadeLvl = 1.0f;
            }
            emit_rgba_draw_packet(0, 0, 0, truncate_float_to_s32(gFadeLvl * 128.0f));
        }
        ResetGsRegisters();
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
        ((void (*)(int))SetupGifPaging)(0);
        entry = timed_text_records;
        /* a fixed number of texts, not a list with an end */
        left = TIMED_TEXT_COUNT - 1;
        do {
            draw_timed_text(entry, slideshow.time);
            entry++;
        } while (--left >= 0);
#else
        ((int (*)(int))SetupGifPaging)(0);
        entry = timed_text_records;
        if (entry->text >= 0) {
            drawn = entry;
            do {
                draw_timed_text(drawn, slideshow.time);
                entry++;
                drawn++;
            } while (entry->text >= 0);
        }
#endif
        DoGifPaging();
    }
}
extern int rendered_frame_count MACRO_ADDR;
extern int draw_buffer_address MACRO_ADDR;

/* Copies the picture that was drawn last to dst. It takes a frame of its own. */
void capture_draw_buffer(void *dst) {
    VU1_syncChain(1);
    sce_gs_sync_v(0);
    rendered_frame_count = rendered_frame_count + 1;
    VU1_initChain();
    save_screen_picture(dst, draw_buffer_address, frame_size << 11);
}

/* ---- Texts of the slideshow ---- */

extern unsigned char effect3_font_metrics[];

/* Draws a text in the font of effect texture 3, which only the levels have. */
void print_text_with_texture_3(void *x, void *y, void *colour, void *text, void *length) {
    int texture = GetEffectTex(3);

    FontPrint((int)x, (int)y, (long)colour, text, (int)length, (int)texture, effect3_font_metrics);
}

/* Draws one line of a slideshow text: a box that opens with `opened` (0 to 1), and the text with a shadow. */
void draw_timed_text_line(int x, int y, int align, unsigned char *text, float opened, float alpha) {
    int width, left, right, shadow, colour;
    width = (int)((float)measure_text_width_regular(text, -1) * opened);
    left = x;
    right = left;
    switch (align) {
        case TEXT_LEFT:
            right = left + width;
            break;
        case TEXT_RIGHT:
            left = left - width;
            break;
        case TEXT_CENTER:
            left = left - (width >> 1);
            right = x + (width >> 1);
            break;
    }
    draw_stretchable_ui_frame(left - 32, y - 14, right - left + 64, 28, truncate_float_to_s32(opened * 112.0f));
    disable_font_color_codes();
    shadow = (int)(alpha * 128.0f) << 24;
    colour = shadow + 0xE0E0E0;
    FontPrintNormal(left + 1, y - 7, (unsigned int)shadow, text, -1);
    FontPrintNormal(left, y - 8, colour, text, -1);
    enable_font_color_codes();
}

/* KEPT: the calls below pass the floats before the text. The registers are the same. */
typedef void (*DrawLine)(int, int, int, float, float, unsigned char *);

#define TEXT_NEW_LINE 1 /* the code in a text */

#define BOX_OPENS 16 /* frames in which the box opens; then the text comes in as many */
#define BOX_CLOSES 8 /* frames in which the text goes, and then the box */
#define TIMED_TEXT_LINE 26 /* pixels from one line to the next */

/* Draws a text of the slideshow when its time has come. The box opens over 16 frames, and the text comes in after it;
   at the end the text fades out first. */
void draw_timed_text(void *entry_address, int time) {
    TimedText *entry = (TimedText *)entry_address;
    int start = entry->start;
    int end = start + entry->length;
    float opened, alpha;
    unsigned char *text;
    char line[256];
    char *out;
    int y;
    int shifted;

    if (time < start)
        return;
    if (end < time)
        return;
    opened = 1.0f;
    if (time < start + BOX_OPENS)
        opened = (float)(time - start) * (1.0f / BOX_OPENS);
    if (end - BOX_CLOSES < time)
        opened = (float)(end - time) * (1.0f / BOX_CLOSES);
    alpha = 1.0f;
    if (time < start + 2 * BOX_OPENS) {
        shifted = time - BOX_OPENS;
        alpha = (float)(shifted - start) * (1.0f / BOX_OPENS);
        if (alpha < 0.0f)
            alpha = 0.0f;
    }
    if (end - 2 * BOX_CLOSES < time) {
        shifted = time + BOX_CLOSES;
        alpha = (float)(end - shifted) * (1.0f / BOX_CLOSES);
        if (alpha < 0.0f)
            alpha = 0.0f;
    }
    text = msg_string(entry->text);
    if (entry->one_line == 1) {
        out = line;
    again:
        while (*text != 0) {
            if (*text == TEXT_NEW_LINE) {
                *out++ = ' ';
                *out++ = '-';
                *out++ = ' ';
                while (*text == TEXT_NEW_LINE)
                    text++;
                if (*text != 0)
                    goto again;
                out -= 3; /* nothing comes after it */
            } else {
                *out++ = *text++;
            }
        }
        {
            int line_x = entry->x;
            int line_y = entry->y;
            int align = entry->align;
            *out = 0;
            ((DrawLine)draw_timed_text_line)(line_x, line_y, align, opened, alpha, (unsigned char *)line);
        }
    } else {
        out = line;
        y = entry->y;
        while (*text != 0) {
            if (*text == TEXT_NEW_LINE) {
                *out = 0;
                ((DrawLine)draw_timed_text_line)(entry->x, y, entry->align, opened, alpha, (unsigned char *)line);
                y += TIMED_TEXT_LINE;
                out = line;
                while (*text == TEXT_NEW_LINE)
                    text++;
                if (*text == 0)
                    break;
            } else {
                *out++ = *text++;
            }
        }
        if (out > line) {
            *out = 0;
            ((DrawLine)draw_timed_text_line)(entry->x, y, entry->align, opened, alpha, (unsigned char *)line);
        }
    }
}
