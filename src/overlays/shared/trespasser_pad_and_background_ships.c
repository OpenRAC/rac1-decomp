/*
 * Many things that Aridia has, most of them also in other levels: grids with a moving texture, the pads where the
 * Trespasser opens a lock, escalators, the targets of the Swingshot, two gadgets to pick up, ships in the distance,
 * white flowers, and two parts of the camera behind the hero: it looks higher for a Swingshot target, and can turn to a
 * moby while the hero is in some place. Starts at 0x002A5218.
 */
#include "common.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/pad.h"
#include "structs/hero.h"
#include "structs/moby_anim.h"
#include "enums/game_mode.h"
#include "enums/hero_anim.h"
#include "structs/moby.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "asm_functions/shared_levels.h"
#include "data/level_02.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "game/render/draw.h"
#include "enums/part_type.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "game/system/memcard.h"
#include "game/render/partupd.h"
#include "game/render/framebuf.h"
#include "overlays/l02_aridia/hero_idle_and_item_input.h"
#include "asm_functions/level_02.h"
#include "overlays/shared/geometry_quad_packet.h"
#include "overlays/shared/camera_update_callbacks.h"
#include "overlays/shared/hero_update_ground_material.h"
#include "enums/cheat.h"
#include "structs/gs_packet.h"
#include "structs/camera.h"
#include "structs/checkpoint.h"
#include "structs/color_fade.h"
#include "structs/cuboid.h"
#include "structs/cutscene.h"
#include "structs/manipulator.h"
#include "structs/help.h"
#include "structs/moby_ride.h"
#include "structs/particle.h"
#include "structs/target_info.h"
#include "structs/textured_grid.h"
#include "structs/view.h"
#include "enums/skill_point.h"
#include "enums/help_record.h"
#include "enums/ground_type.h"
extern Hero g_hero;
extern char hero_pos[];
extern char gSkillPoints[];
extern char hero_current_state[];
extern char hero_vehicle_mode[];

#define PUZZLE_SLOTS 12 /* in each ring */

/* A ring of the puzzle: what is in each slot, 0 nothing (enum PuzzleSlot; the targets around the rings use
   enum PuzzleTarget). */
typedef struct PuzzleRing {
    s32 slot[PUZZLE_SLOTS];
} PuzzleRing;

enum PuzzleSlot {
    PUZZLE_SLOT_DARK = 1, /* an arrow that gives no light */
    PUZZLE_SLOT_LIT = 2,
    PUZZLE_SLOT_HITS = 3 /* in this frame its light reaches a target */
};

enum PuzzleTarget { PUZZLE_TARGET_DARK = 1, PUZZLE_TARGET_HIT = 2 };

/* TrespasserPuzzleVars.turning_ring */
enum PuzzleRingNumber { PUZZLE_RING_OUTER = 1, PUZZLE_RING_MIDDLE = 2, PUZZLE_RING_INNER = 3 };

/* Moby.state of the pad */
enum PuzzleState {
    PUZZLE_STARTS = 0,
    PUZZLE_WAITS = 1, /* for a hero with the Trespasser on it */
    PUZZLE_PLAYS = 2,
    PUZZLE_SOLVED = 3, /* until the animation of the hero ends */
    PUZZLE_DONE = 4
};

/* A pad where the Trespasser opens a lock: the player turns three rings of arrows until light reaches each target. */
struct TrespasserPuzzleVars {
    ColorFade light; /* 0x00 */
    s16 timer; /* 0x10 */
    s16 hero_on_pad; /* 0x12 */
    s32 outer_shift; /* 0x14 the slot that is at the first place now */
    s32 middle_shift; /* 0x18 */
    s32 inner_shift; /* 0x1C */
    PuzzleRing outer; /* 0x20 */
    PuzzleRing middle; /* 0x50 */
    PuzzleRing inner; /* 0x80 */
    PuzzleRing targets; /* 0xB0 */
    s32 turning_ring; /* 0xE0 enum PuzzleRingNumber, the one the player has chosen */
    f32 turn_angle; /* 0xE4 how far it is on its way to the next place */
    s32 camera_cuboid; /* 0xE8 the camera is there, -1: beside the hero */
    s32 texture_offset; /* 0xEC */
    Vec4A camera_pos; /* 0xF0 where the camera started */
    Vec4A camera_rot; /* 0x100 */
    f32 camera_progress; /* 0x110 from there to its place, 0 to 1 */
    f32 camera_velocity; /* 0x114 */
    u8 pad_118[4];
    s16 unk_11C; /* 0x11C only cleared */
    u16 tried; /* 0x11E PUZZLE_TRIED_*, for the help (assumed) */
};

#define PUZZLE_TRIED_TURNING 1
#define PUZZLE_TRIED_CHOOSING 2

/* Moby.state of an escalator */
enum EscalatorState {
    ESCALATOR_STARTS = 0,
    ESCALATOR_GOES_BACK = 1, /* against the way it looks */
    ESCALATOR_GOES_FORWARD = 2,
    ESCALATOR_ONE_WAY = 3 /* against the way it looks, or along it where escalator_max_speed is below 0 (Aridia) */
};

struct EscalatorVars {
    u8 pad_00[64];
    Vec4A velocity; /* 0x40 of what stands on it, per frame */
    u8 pad_50[16];
    MobyRide ride; /* 0x60 */
    s32 timer; /* 0xA0 until it slows down to turn round */
    s32 one_way; /* 0xA4 */
};

/* Moby.state of the background ships */
enum BackgroundShipState { BACKGROUND_SHIP_STARTS = 0, BACKGROUND_SHIP_FLIES = 1, BACKGROUND_SHIP_EXPLODES = 2 };

/* The pieces that the ships break into (moby classes). */
#define SHIP_1_PIECE_1522 1522
#define SHIP_1_PIECE_1525 1525
#define SHIP_1_PIECE_1936 1936
#define SHIP_2_PIECE_1526 1526
#define SHIP_2_PIECE_1528 1528
#define SHIP_2_PIECE_1529 1529

/* The ships that fly in the distance. The second sort has three more lights. */
struct BackgroundShip1Vars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    s32 path; /* 0x60 number of a camera path, -1 none */
    f32 path_pos; /* 0x64 in points */
    f32 blink_angle; /* 0x68 */
    s32 voice; /* 0x6C of its engine, -1 none */
    f32 first_leg; /* 0x70 length of the first piece of the path, taken for all of them */
    f32 start_part; /* 0x74 how much of the path is behind it at the start */
    u8 pad_78[8];
    Vec4A lights[3]; /* 0x80 */
    s32 color; /* 0xB0 of the lights */
    s32 *drawn_frame; /* 0xB4 the frame in which a ship of this group was last put on the draw list */
};

struct BackgroundShip2Vars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    s32 path; /* 0x60 */
    f32 path_pos; /* 0x64 */
    f32 blink_angle; /* 0x68 */
    s32 voice; /* 0x6C */
    f32 first_leg; /* 0x70 */
    f32 start_part; /* 0x74 */
    u8 pad_78[8];
    Vec4A lights[6]; /* 0x80 */
    s32 color; /* 0xE0 */
    s32 *drawn_frame; /* 0xE4 */
};

/* A path of the level. */
#define PATH(number) ((LevelPath *)aridia_paths[number])

LINKER_REMNANT("asm/overlays", func_L02_002A5218);

#define VIEW_TO_SCREEN (aridia_camera_pos - 256)
#define VIEW_TO_FAR_CLIP (aridia_camera_pos - 128)
#define GRID_TEXTURE_BYTES 0x4000
extern u8 scaled_table_output[];
extern float scaled_table_source[];
extern s32 scaled_table_header_first_word SDATA(scaled_table_header_first_word);
extern s32 scaled_table_header_second_word MACRO_ADDR;
extern s32 scaled_table_header_third_word MACRO_ADDR;
extern s32 scaled_table_header_final_word MACRO_ADDR;

/* Fills scaled_table_output with the numbers of scaled_table_source times `scale`, after four words of its own, and
   keeps `alpha` for the grid.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002a4038.c, FUN_L02_002a4058. */
void setup_textured_grid(TexturedGrid *grid, int alpha, float scale) {
    int i;
    float *p;
    float *q;
    float *base;
    grid->alpha = alpha;
    *(s32 *)(scaled_table_output + 0) = (scaled_table_header_first_word);
    *(s32 *)(scaled_table_output + 4) = scaled_table_header_second_word;
    *(s32 *)(scaled_table_output + 8) = scaled_table_header_third_word;
    *(s32 *)(scaled_table_output + 12) = scaled_table_header_final_word;
    p = (float *)(scaled_table_output + 16);
    base = scaled_table_source;
    q = base + 4;
    for (i = 247; i >= 0; i--) {
        *p = *q * scale;
        p++;
        q++;
    }
}

/* As setup_textured_grid, with the whole grid visible. */
void prepare_scaled_table_with_byte_128(TexturedGrid *grid, float scale) {
    setup_textured_grid(grid, 128, scale);
}

/* One frame of an animated texture: where its two halves are in the file, in quadwords. */
typedef struct GridFrame {
    u8 pad00[8];
    u16 first_half; /* 0x08 */
    u16 second_half; /* 0x0A */
    u8 pad0C[4];
} GridFrame;

extern ViewParams aridia_view_params_r __asm__("D_L02_0016D0C0");
extern int textured_grid_fog_source_mode MACRO_ADDR;
extern float textured_grid_saved_fog_near_distance_r __asm__("D_L02_00161378") MACRO_ADDR;
extern float textured_grid_saved_fog_far_distance_r __asm__("D_L02_0016137C") MACRO_ADDR;
extern float textured_grid_saved_fog_near_intensity_r __asm__("D_L02_00161380") MACRO_ADDR;
extern float textured_grid_saved_fog_far_intensity_r __asm__("D_L02_00161384") MACRO_ADDR;
extern unsigned short font_vu_program_tag NOT_SDA;
extern char font_vu_program[];
extern int *l02_packet_r __asm__("D_L02_00161240") MACRO_ADDR;
extern char interpolated_draw_gif_preamble[];
extern GridFrame l02_interpolated_frame_source_index_table[];
extern int frame_counter_ref_r __asm__("D_L02_0015F6B0") MACRO_ADDR;
extern char *interpolated_frame_source_data MACRO_ADDR;
extern int g_gs_texture_allocation_cursor MACRO_ADDR;
extern long quad_texture_state MACRO_ADDR;

/* Puts all that comes before the triangles of a grid on the draw list: the view and the fog, a texture between the
   two pictures nearest in time, and the registers to draw with it. */
void build_interpolated_dma_packet(TexturedGrid *grid) {
    float to_camera[16];
    int *base;
    int *cursor;
    long *c;
    long fog_color;
    long test;
    unsigned int most_alpha;

    textured_grid_saved_fog_near_distance_r = aridia_view_params_r.fog_near;
    textured_grid_saved_fog_far_distance_r = aridia_view_params_r.fog_far;
    textured_grid_saved_fog_near_intensity_r = aridia_view_params_r.fog_near_intensity;
    textured_grid_saved_fog_far_intensity_r = aridia_view_params_r.fog_far_intensity;
    if (textured_grid_fog_source_mode != GRID_FOG_OF_LEVEL) {
        aridia_view_params_r.fog_near = grid->fog_near;
        aridia_view_params_r.fog_far = grid->fog_far;
        aridia_view_params_r.fog_near_intensity = grid->fog_near_intensity;
        aridia_view_params_r.fog_far_intensity = grid->fog_far_intensity;
    }
    UpdateViewContext();
    update_camera_view_matrices();
    set_scale_matrix(to_camera, 1024.0f);
    FastVecScale(&to_camera[12], aridia_camera_pos, -1024.0f);
    to_camera[15] = 1.0f;
    VU1_addDataRef(font_vu_program, font_vu_program_tag);
    l02_packet_r[0] = DMA_CNT(0); /* gets its length below */
    l02_packet_r[1] = 0;
    l02_packet_r[2] = VIF_FLUSH;
    l02_packet_r[3] = VIF_STCYCL(4, 4);
    base = l02_packet_r;
    base[4] = 0;
    base[5] = 0;
    base[6] = 0;
    base[7] = VIF_UNPACK_V4_32(12, 932);
    cursor = base + 8;
    multiply_matrix(cursor, VIEW_TO_SCREEN, to_camera);
    cursor = base + 24;
    multiply_matrix(cursor, VIEW_TO_FAR_CLIP, to_camera);
    /* the GIF tag that the program puts before its triangles */
    base[40] = 0x8000;
    base[41] = 0x303EC000;
    base[42] = 1042;
    *(float *)(base + 43) = aridia_view_params_r.fog_scale;
    cursor = base + 44;
    qcopy(cursor, &aridia_view_params_r.scale);
    cursor = base + 48;
    qcopy(cursor, &aridia_view_params_r.offset);
    *(float *)(base + 52) = aridia_view_params_r.fog_far_intensity;
    *(float *)(base + 53) = aridia_view_params_r.fog_near_intensity;
    base[54] = 0;
    base[55] = 0;
    base[56] = VIF_BASE(0);
    base[57] = VIF_OFFSET(466);
    base[58] = VIF_MSCALF(0);
    base[59] = 0;
    cursor = base + 60;
    l02_packet_r[0] |= (((char *)cursor - (char *)l02_packet_r) >> 4) - 1;
    l02_packet_r = cursor;
    l02_packet_r[0] = DMA_REF(3);
    l02_packet_r[1] = (int)interpolated_draw_gif_preamble;
    l02_packet_r[2] = 0;
    l02_packet_r[3] = VIF_DIRECT(3);
    l02_packet_r += 4;
    l02_packet_r[0] = DMA_CNT(9);
    l02_packet_r[1] = 0;
    l02_packet_r[2] = 0;
    l02_packet_r[3] = VIF_DIRECT(9);
    l02_packet_r += 4;
    {
        int ticks;
        int picture;
        float part;
        u8 *packet;
        GridFrame *now;
        GridFrame *next;
        char *now_first, *now_second, *next_first, *next_second;
        ticks = frame_counter_ref_r;
        picture = ticks / grid->frame_ticks;
        part = (float)ticks / (float)grid->frame_ticks - (float)picture;
        now = &l02_interpolated_frame_source_index_table[grid->first_frame + picture % grid->frame_count];
        next = &l02_interpolated_frame_source_index_table[grid->first_frame + (picture + 1) % grid->frame_count];
        now_first = interpolated_frame_source_data + now->first_half * 16;
        now_second = interpolated_frame_source_data + now->second_half * 16;
        next_second = interpolated_frame_source_data + next->second_half * 16;
        next_first = interpolated_frame_source_data + next->first_half * 16;
        packet = grid->packet;
        *(long *)packet = 0x0800000000000400; /* GIF tag: 1024 quadwords of picture */
        *(long *)(grid->packet + 8) = 0;
        vu0_lerp_vertex_table_pairs(grid->packet + 16, now_first, now_second, next_first, next_second, 4096, part);
    }
    quad_texture_state = (g_gs_texture_allocation_cursor >> 8) | 0x18100000 | 0x580000000;
    fog_color = grid->fog_color[0] | grid->fog_color[1] << 8 | grid->fog_color[2] << 16;
    if (textured_grid_fog_source_mode == GRID_FOG_OF_LEVEL) {
        fog_color = aridia_view_params_r.fog_color[0] | aridia_view_params_r.fog_color[1] << 8 |
                    aridia_view_params_r.fog_color[2] << 16;
    }
    c = (long *)l02_packet_r;
    most_alpha = 96;
    test = GS_DEPTH_CLOSER | GS_FAIL_COLOUR | 0x60A;
    if (!(most_alpha < grid->alpha)) {
        test = GS_DEPTH_CLOSER | GS_FAIL_COLOUR | 0x70B;
    }
    c[0] = 0x8000000000008001 /* GIF tag: 8 registers, each with its number */;
    c[1] = 0xEEEEEEEE;
    c[2] = GS_BLEND_FIXED(grid->alpha) | GS_BLEND_MIX_FIXED;
    c[3] = GS_REG_ALPHA;
    c[4] = quad_texture_state;
    c[5] = GS_REG_TEX0;
    c[6] = fog_color;
    c[7] = GS_REG_FOGCOL;
    c[8] = (long)(g_gs_texture_allocation_cursor >> 8) << 32 | 0x1000000000000;
    c[9] = GS_REG_BITBLTBUF;
    c[10] = 0;
    c[11] = GS_REG_TRXPOS;
    c[12] = 64 | 64L << 32 /* the picture is 64 by 64 */;
    c[13] = GS_REG_TRXREG;
    c[14] = 0;
    c[15] = GS_REG_TRXDIR;
    c[16] = test;
    c[17] = GS_REG_TEST;
    l02_packet_r = (int *)(c + 18);
    l02_packet_r[0] = DMA_REF(1025);
    l02_packet_r[1] = (int)grid->packet;
    l02_packet_r[2] = 0;
    l02_packet_r[3] = VIF_DIRECT(1025);
    l02_packet_r += 4;
    l02_packet_r[0] = DMA_CNT(2);
    l02_packet_r[1] = 0;
    l02_packet_r[2] = 0;
    l02_packet_r[3] = VIF_DIRECT(2);
    l02_packet_r += 4;
    c = (long *)l02_packet_r;
    c[0] = 0x1000000000008001;
    c[1] = 14;
    c[2] = 0;
    c[3] = GS_REG_TEXFLUSH;
    l02_packet_r = (int *)(c + 4);
    g_gs_texture_allocation_cursor += GRID_TEXTURE_BYTES;
}

extern float textured_grid_saved_fog_near_distance MACRO_ADDR;
extern float textured_grid_saved_fog_far_distance MACRO_ADDR;
extern float textured_grid_saved_fog_near_intensity MACRO_ADDR;
extern float textured_grid_saved_fog_far_intensity MACRO_ADDR;
extern ViewParams level02_camera_view_state;
extern int *l02_packet MACRO_ADDR;

/* Gives the view the fog back that it had before the grid. */
void restore_view_after_textured_grid(void) {
    ViewParams *view;
    long *regs;
    int *tag;
    vu1_add_vif_code(VIF_FLUSHA);
    view = &level02_camera_view_state;
    view->fog_near = textured_grid_saved_fog_near_distance;
    view->fog_far = textured_grid_saved_fog_far_distance;
    view->fog_near_intensity = textured_grid_saved_fog_near_intensity;
    view->fog_far_intensity = textured_grid_saved_fog_far_intensity;
    UpdateViewContext();
    update_camera_view_matrices();
    l02_packet[0] = DMA_CNT(2);
    l02_packet[1] = 0;
    l02_packet[2] = VIF_FLUSH;
    l02_packet[3] = VIF_DIRECT(2);
    tag = l02_packet;
    l02_packet = tag + 4;
    regs = (long *)(tag + 4);
    regs[0] = 0x1000000000008001L;
    regs[1] = 14;
    regs[2] = (long)view->fog_color[0] | ((long)view->fog_color[1] << 8) | ((long)view->fog_color[2] << 16);
    regs[3] = GS_REG_FOGCOL;
    l02_packet = tag + 12;
    AA_BlurPass();
}

extern unsigned int l02_trackdrive_left_moby_address_cutoff MACRO_ADDR;

/* Stops the animation of the wheels of a track that the level has placed. Those that were made later go on turning
   (assumed). */
void trackdrive_left_update(struct Moby *moby) {
    if ((unsigned int)moby < l02_trackdrive_left_moby_address_cutoff) {
        moby->anim_speed = 0;
        moby->flags |= MOBY_NO_ANIM;
    }
}

/* Moby.state of a class that uses Moby_UpdateState9FromCheck */
#define STATE_IS_FREE 1
#define STATE_IN_SUCK_CANNON 9

/* One of a class's Suck Cannon hooks (grab, place or fire), which the catalogue folds: each copy
   calls its own one, the fire with (moby, velocity, target, height), so the arguments go on as
   they came (retail touches none of a1, a2 and $f12 before its call). */
int Moby_UpdateState9FromCheck(struct Moby *moby, void *pos, void *target, float h) {
    int r = process_moby_suck_cannon_suction(moby, pos, target, h);
    if (r == 0) {
        if (moby->state == STATE_IN_SUCK_CANNON)
            moby->state = STATE_IS_FREE;
    } else {
        moby->state = STATE_IN_SUCK_CANNON;
    }
    return r;
}

extern CameraSystem aridia_player_camera_r __asm__("D_L02_00167300");
extern LevelCuboid *l02_cuboids MACRO_ADDR;

/* Where the camera of a puzzle goes: to the cuboid of the pad, or else beside the hero, on the side where the camera
   is now.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002a4038.c, FUN_L02_002d8910. */
void compute_tresspasser_pad_camera_transform(float *pos, float *rot, Moby *moby) {
    struct TrespasserPuzzleVars *vars = (struct TrespasserPuzzleVars *)moby->pvars;
    float middle[4] __attribute__((aligned(16)));
    float left;
    float right;
    float side;
    float to_camera;
    float left_turn;
    int cuboid;
    LevelCuboid *cuboids;

    cuboid = vars->camera_cuboid;
    if (cuboid == -1) {
        left = FastAddRots(moby->rot.z, DEG(90));
        right = FastAddRots(moby->rot.z, -DEG(90));
        to_camera =
            fast_atan2(aridia_player_camera_r.pos.f[0] - moby->pos.x, aridia_player_camera_r.pos.f[1] - moby->pos.y);
        left_turn = FastDiffRots(to_camera, left);
        side = left_turn < FastDiffRots(to_camera, right) ? left : right;
        FastVecAdd(middle, hero_pos, &moby->pos);
        FastVecScale(middle, middle, 0.5f);
        qcopy(pos, middle);
        pos[0] += FastCos(side) * 2.0f;
        pos[1] += FastSin(side) * 2.0f;
        pos[2] += 1.0f;
        rot[0] = 0;
        rot[1] = 0;
        rot[2] = FastAddRots(side, DEG(180));
    } else {
        cuboids = l02_cuboids;
        qcopy(pos, &cuboids[cuboid].pos);
        qcopy(rot, &cuboids[cuboid].rot);
    }
}

extern int Moby_PlaySound_r(int, int, Moby *) __asm__("func_0022ED80");

extern void align_hero_to_tresspasser_pad_r(Moby *) __asm__("func_L02_002DA728");
extern void compute_tresspasser_pad_camera_transform_r(void *, void *, Moby *) __asm__("func_L02_002D9D48");
extern float ApproachWithVelocity_r(float *, float *, float, float, float, float) __asm__("func_00214D88");

extern void AddDrawCallback_r(void (*)(void), Moby *) __asm__("func_001F49B0");
extern void draw_tresspasser_puzzle_r(void) __asm__("func_L02_002DA820");

extern float trespasser_arrow_corners_r[4][4] __asm__("D_L02_001D3680");
extern CheckpointState aridia_moby_collected;
extern int g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;
extern char level_moby_killed[];
extern Vec4A aridia_camera_pos_r2[] __asm__("D_L02_00167440");
extern float g_frame_time_sq_r __asm__("D_0015EE70") MACRO_ADDR;
extern float g_frame_time_r __asm__("D_0015EE6C") MACRO_ADDR;
extern int aridia_tresspasser_pad_camera_set;
extern CameraSystem aridia_player_camera_r2 __asm__("D_L02_00167300");
extern HelpState aridia_help_popup_state_r __asm__("D_L02_00179A90");
extern int aridia_moby_killed[];
extern int puzzle_texture_offset_gp SDATA(D_L02_00161BAC);
extern int pad_color_empty_gp SDATA(D_L02_00161B38);
extern int pad_color_no_tool_gp SDATA(D_L02_00161B34);
extern int pad_color_ready_gp SDATA(D_L02_00161B30);
extern Hero g_hero_r __asm__("D_0013F450");
extern char pad_globals_base_r[] __asm__("D_0013A5E0");
#define PAD ((PadState *)(pad_globals_base_r + 9312))

#define RING_TURN_SPEED DEG(360) /* per second */
#define SLOT_ANGLE DEG(30)
/* The bits that say which mobys of a level are gone for good. */
#define LEVEL_KILLED_BITS ((int *)(level_moby_killed + (g_current_level_index_r << 8)))

/* A pad where the Trespasser opens a lock. With the Trespasser in hand the hero starts the puzzle: left and right
   turn a ring by one place, up and down choose the ring. When light reaches all targets the lock is open. It stays
   so if the pad has a mission. */
void tresspasser_pad_update(Moby *moby) {
    Vec4A camera_pos, camera_rot;
    struct TrespasserPuzzleVars *vars = (struct TrespasserPuzzleVars *)moby->pvars;
    int i;

    if (vars == 0) {
        return;
    }
    switch (moby->state) {
        case PUZZLE_STARTS:
            vars->hero_on_pad = 0;
            moby->state = PUZZLE_WAITS;
            trespasser_arrow_corners_r[2][1] = 17.0f;
            trespasser_arrow_corners_r[0][1] = 17.0f;
            trespasser_arrow_corners_r[1][0] = 17.0f;
            trespasser_arrow_corners_r[1][1] = -17.0f;
            trespasser_arrow_corners_r[2][0] = -17.0f;
            trespasser_arrow_corners_r[3][0] = -17.0f;
            trespasser_arrow_corners_r[3][1] = -17.0f;
            trespasser_arrow_corners_r[0][0] = 17.0f;
            puzzle_texture_offset_gp = vars->texture_offset;
            if (moby->mission != MISSION_NONE) {
                if (aridia_moby_collected.mobys.killed[(short)moby->save_id] != 0 ||
                    (LEVEL_KILLED_BITS[(short)moby->save_id >> 5] >> (moby->save_id & 31)) & 1) {
                    moby->state = PUZZLE_DONE;
                }
            }
            break;
        case PUZZLE_WAITS:
            if (g_hero.ground_moby == moby && g_hero.air_frames.s == 0) {
                int has_trespasser;

                if (vars->hero_on_pad == 0) {
                    vars->hero_on_pad = 1;
                    Moby_PlaySound_r(3, 0, moby);
                }
                if (g_hero.items[0].moby != 0 && g_hero.items[0].item_id == ITEM_TRESPASSER) {
                    moby->glow_color = pad_color_ready_gp;
                    has_trespasser = 1;
                } else {
                    moby->glow_color = pad_color_no_tool_gp;
                    has_trespasser = 0;
                }
                if (has_trespasser && g_hero.items[0].moby->command != 0) {
                    vars->timer = scale_ticks(300);
                    vars->unk_11C = 0;
                    vars->tried = 0;
                    HeroL02_SetMoveState(HERO_STATE_STAND_STILL, 0);
                    set_hero_animation(HERO_ANIM_TRESPASSER_START, 0, scale_ticks(6));
                    pose_camera_start(&aridia_camera_pos_r2[0], &aridia_camera_pos_r2[1], 1, 0, 0);
                    moby->state = PUZZLE_PLAYS;
                    vars->timer = scale_ticks(60);
                    vars->camera_progress = 0.0f;
                    qcopy(&vars->camera_pos, &aridia_camera_pos_r2[0]);
                    qcopy(&vars->camera_rot, &aridia_camera_pos_r2[1]);
                }
            } else {
                vars->hero_on_pad = 0;
                moby->glow_color = pad_color_empty_gp;
            }
            break;
        case PUZZLE_PLAYS:
            align_hero_to_tresspasser_pad_r(moby);
            compute_tresspasser_pad_camera_transform_r(&camera_pos, &camera_rot, moby);
            ApproachWithVelocity_r(&vars->camera_progress, &vars->camera_velocity, 1.0f,
                                   g_frame_time_sq_r + g_frame_time_sq_r, g_frame_time_sq_r + g_frame_time_sq_r,
                                   g_frame_time_r + g_frame_time_r);
            lerp_vector(&camera_pos, &vars->camera_pos, &camera_pos, vars->camera_progress);
            camera_rot.z =
                FastAddRots(FastSubRots(camera_rot.z, vars->camera_rot.z) * vars->camera_progress, vars->camera_rot.z);
            camera_rot.y =
                FastAddRots(FastSubRots(camera_rot.y, vars->camera_rot.y) * vars->camera_progress, vars->camera_rot.y);
            set_camera_position(&camera_pos);
            set_camera_rotation(&camera_rot);
            aridia_tresspasser_pad_camera_set = 1;
            force_help_message(6, 0);
            if (aridia_player_camera_r2.current != 0 && aridia_player_camera_r2.current->id != CAMERA_ID_POSE) {
                pose_camera_start(&aridia_player_camera_r2.pos, &aridia_player_camera_r2.rot, 1, 0, 0);
            }
            i = 0;
            if (0.99f <= vars->camera_progress &&
                FastDiffRots(aridia_player_camera_r2.rot.f[2], camera_rot.z) < DEG(1)) {
                AddDrawCallback_r(draw_tresspasser_puzzle_r, moby);
                for (i = 0; i < PUZZLE_SLOTS; i++) {
                    if (vars->targets.slot[i] == PUZZLE_TARGET_DARK) {
                        break;
                    }
                }
                if (0.0f < vars->turn_angle) {
                    vars->turn_angle = FastAddRots(vars->turn_angle, g_frame_time_r * RING_TURN_SPEED);
                    if (SLOT_ANGLE < vars->turn_angle) {
                        vars->turn_angle = 0.0f;
                        if (vars->turning_ring == PUZZLE_RING_OUTER) {
                            vars->outer_shift += PUZZLE_SLOTS - 1;
                            vars->outer_shift %= PUZZLE_SLOTS;
                        } else if (vars->turning_ring == PUZZLE_RING_MIDDLE) {
                            vars->middle_shift += PUZZLE_SLOTS - 1;
                            vars->middle_shift %= PUZZLE_SLOTS;
                        } else {
                            vars->inner_shift += PUZZLE_SLOTS - 1;
                            vars->inner_shift %= PUZZLE_SLOTS;
                        }
                    }
                } else if (vars->turn_angle < 0.0f) {
                    vars->turn_angle = FastAddRots(vars->turn_angle, -(g_frame_time_r * RING_TURN_SPEED));
                    if (vars->turn_angle < -SLOT_ANGLE) {
                        vars->turn_angle = 0.0f;
                        if (vars->turning_ring == PUZZLE_RING_OUTER) {
                            vars->outer_shift += PUZZLE_SLOTS + 1;
                            vars->outer_shift %= PUZZLE_SLOTS;
                        } else if (vars->turning_ring == PUZZLE_RING_MIDDLE) {
                            vars->middle_shift += PUZZLE_SLOTS + 1;
                            vars->middle_shift %= PUZZLE_SLOTS;
                        } else {
                            vars->inner_shift += PUZZLE_SLOTS + 1;
                            vars->inner_shift %= PUZZLE_SLOTS;
                        }
                    }
                } else if (i == PUZZLE_SLOTS) {
                    if (FastDecTimer(&vars->timer)) {
                        moby->state = PUZZLE_SOLVED;
                    }
                } else if (((PadDwords *)PAD)->unmasked.l & ((long)(PAD_LEFT | PAD_RIGHT) << 32)) {
                    vars->tried |= PUZZLE_TRIED_TURNING;
                    Moby_PlaySound_r(0, 0, moby);
                    if (((PadDwords *)PAD)->unmasked.w.hi & PAD_LEFT) {
                        vars->turn_angle = -(g_frame_time_r * RING_TURN_SPEED);
                    } else {
                        vars->turn_angle = g_frame_time_r * RING_TURN_SPEED;
                    }
                } else if (PAD->pressed & PAD_UP) {
                    vars->tried |= PUZZLE_TRIED_CHOOSING;
                    vars->turning_ring = vars->turning_ring - 1;
                    if (vars->turning_ring == 0) {
                        vars->turning_ring = PUZZLE_RING_OUTER;
                    } else {
                        Moby_PlaySound_r(1, 0, moby);
                    }
                } else if (PAD->pressed & PAD_DOWN) {
                    vars->tried |= PUZZLE_TRIED_CHOOSING;
                    vars->turning_ring = vars->turning_ring + 1;
                    if (vars->turning_ring == PUZZLE_RING_INNER + 1) {
                        vars->turning_ring = PUZZLE_RING_INNER;
                    } else {
                        Moby_PlaySound_r(1, 0, moby);
                    }
                }
            } else if (g_hero_r.anim_flags & MOBY_ANIM_LOOPED) {
                set_hero_animation(HERO_ANIM_TRESPASSER_LOOP, 0, scale_ticks(6));
            }
            /* the player leaves, or something takes the hero or the Trespasser away */
            if (i != PUZZLE_SLOTS) {
                if (((PAD->pressed & PAD_TRIANGLE) && aridia_help_popup_state_r.state == 0 &&
                     aridia_help_popup_state_r.pending == -1) ||
                    g_hero.state.current != HERO_STATE_STAND_STILL || g_hero.items[0].item_id != ITEM_TRESPASSER) {
                    moby->state = PUZZLE_WAITS;
                    pose_camera_end(1);
                    l01_set_hero_idle_state_for_vehicle_mode();
                    vars->timer = scale_ticks(60);
                }
            }
            break;
        case PUZZLE_SOLVED:
            if (g_hero_r.anim_flags & MOBY_ANIM_LOOPED) {
                if (moby->mission != MISSION_NONE) {
                    LEVEL_KILLED_BITS[(short)moby->save_id >> 5] |= 1 << (moby->save_id & 31);
                    aridia_moby_killed[(short)moby->save_id >> 5] |= 1 << (moby->save_id & 31);
                }
                pose_camera_end(1);
                HeroL02_SetMoveState(HERO_STATE_IDLE, 1);
                moby->command = 1;
                moby->state = PUZZLE_DONE;
            }
            break;
    }
    StepColorFade(moby, &vars->light);
}

extern char hero_globals_base[];
extern float g_frame_time MACRO_ADDR;

/* Moves the hero to the middle of the pad and turns them to the lock, a bit each frame. */
void align_hero_to_tresspasser_pad(struct Moby *moby) {
    float to_pad[4];
    float *pos;
    float turn;
    float most;
    struct Hero *hero;
    moby_point_position(moby, 0, to_pad);
    pos = (float *)hero_pos;
    FastVecSub(to_pad, to_pad, pos);
    ClampVectorLength(to_pad, g_frame_time * 4.0f);
    FastVecAdd(pos, pos, to_pad);
    turn = FastAddRots(moby->rot.z, 3.14159f);
    turn = FastSubRots(turn, pos[6]);
    most = g_frame_time * DEG(360);
    if (most < turn) {
        turn = most;
    } else if (turn < -most) {
        turn = -most;
    }
    hero = &g_hero;
    hero->motion.rot.f[2] = FastAddRots(turn, hero->motion.rot.f[2]);
}

extern void draw_tresspasser_puzzle_ring_arc(int, u32, float, float, float, float);

/* The arrow to draw. */
enum PuzzleArrow { PUZZLE_ARROW_HITS = 0, PUZZLE_ARROW_LIT = 1, PUZZLE_ARROW_DARK = 2 };

extern void draw_tresspasser_puzzle_arrow(int, int, int, float, float);
extern void draw_tresspasser_puzzle_radial_strip(void *, f32, f32, f32, s32);

extern int tresspasser_third_ring_arc_second_boundary_radius_gp
    SDATA(tresspasser_third_ring_arc_second_boundary_radius_gp);
extern int tresspasser_third_ring_arc_first_boundary_radius_gp
    SDATA(tresspasser_third_ring_arc_first_boundary_radius_gp);
extern int tresspasser_third_ring_arrow_distance_gp SDATA(tresspasser_third_ring_arrow_distance_gp);
extern int tresspasser_second_ring_arc_second_boundary_radius_gp
    SDATA(tresspasser_second_ring_arc_second_boundary_radius_gp);
extern int tresspasser_second_ring_arc_first_boundary_radius_gp
    SDATA(tresspasser_second_ring_arc_first_boundary_radius_gp);
extern int tresspasser_second_ring_arrow_distance_gp SDATA(tresspasser_second_ring_arrow_distance_gp);
extern int tresspasser_first_ring_arc_second_boundary_radius_gp
    SDATA(tresspasser_first_ring_arc_second_boundary_radius_gp);
extern int tresspasser_first_ring_arc_first_boundary_radius_gp
    SDATA(tresspasser_first_ring_arc_first_boundary_radius_gp);
extern int tresspasser_first_ring_arrow_distance_gp SDATA(tresspasser_first_ring_arrow_distance_gp);
extern int tresspasser_marker_arc_second_boundary_radius_gp SDATA(tresspasser_marker_arc_second_boundary_radius_gp);
extern int tresspasser_marker_arc_first_boundary_radius_gp SDATA(tresspasser_marker_arc_first_boundary_radius_gp);
extern int tresspasser_unintercepted_strip_endpoint_distance_gp
    SDATA(tresspasser_unintercepted_strip_endpoint_distance_gp);
extern int tresspasser_selected_ring_base_color_gp SDATA(tresspasser_selected_ring_base_color_gp);
extern int tresspasser_unselected_ring_color_gp SDATA(tresspasser_unselected_ring_color_gp);
extern int tresspasser_arrow_unused_argument_gp SDATA(tresspasser_arrow_unused_argument_gp);
extern int tresspasser_default_radial_strip_color_gp SDATA(tresspasser_default_radial_strip_color_gp);
extern int tresspasser_reached_marker_strip_color_gp SDATA(tresspasser_reached_marker_strip_color_gp);
extern int tresspasser_reverse_radial_strip_color_gp SDATA(tresspasser_reverse_radial_strip_color_gp);
extern int tresspasser_unreached_marker_arc_flag_clear_color_gp
    SDATA(tresspasser_unreached_marker_arc_flag_clear_color_gp);
extern int tresspasser_unreached_marker_arc_flag_set_color_gp SDATA(tresspasser_unreached_marker_arc_flag_set_color_gp);
extern int tresspasser_reached_marker_arc_color_gp SDATA(tresspasser_reached_marker_arc_color_gp);
extern void draw_tresspasser_puzzle_textured_quads(void);
extern s32 frame_counter_ref MACRO_ADDR;

/* KEPT: these four with the types that the code below passes. */
#define GetEffectTex_v ((u64 (*)(int))GetEffectTex)
#define draw_tresspasser_puzzle_ring_arc_v \
    ((void (*)(u64, float, float, float, float, u32))draw_tresspasser_puzzle_ring_arc)
#define draw_tresspasser_puzzle_arrow_v ((void (*)(u64, int, int, float, float))draw_tresspasser_puzzle_arrow)
#define draw_tresspasser_puzzle_radial_strip_v ((void (*)(u64, f32, f32, f32, s32))draw_tresspasser_puzzle_radial_strip)

/* Draws a puzzle, and works out which targets the light reaches.

   Each arrow that is lit sends light to the middle and out on the other side, until an arrow of another ring (or of its
   own, on the other side) stops it. Light that gets out hits the target there. `*_step` is 1 or -1 for a ring that is
   more than half of the way to its next place: it counts as already there. */
void draw_tresspasser_puzzle(Moby *moby) {
    struct {
        char pad_00[120];
        u64 texture;
        char pad_80[16];
    } ctx;
    int outer_step, middle_step;
    struct TrespasserPuzzleVars *vars = (struct TrespasserPuzzleVars *)moby->pvars;
    PuzzleRing *targets = &vars->targets;
    PuzzleRing *outer, *middle, *inner;

    int i, state, inner_step;
    float phase;

    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(128) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    ctx.texture = GetEffectTex_v(16);
    draw_tresspasser_puzzle_textured_quads();
    {
        int n, *target;
        for (n = PUZZLE_SLOTS - 1, target = targets->slot; n >= 0; --n, ++target) {
            if (*target != 0)
                *target = PUZZLE_TARGET_DARK;
        }
    }
    outer_step = 0;
    middle_step = 0;
    inner_step = 0;
    if (vars->turn_angle > DEG(18)) {
        state = vars->turning_ring;
        if (state == PUZZLE_RING_OUTER)
            outer_step = 1;
        else if (state == PUZZLE_RING_MIDDLE)
            middle_step = 1;
        else
            inner_step = 1;
    } else if (vars->turn_angle < -DEG(18)) {
        state = vars->turning_ring;
        if (state == PUZZLE_RING_OUTER)
            outer_step = -1;
        else if (state == PUZZLE_RING_MIDDLE)
            middle_step = -1;
        else
            inner_step = -1;
    }

    i = 0;
    outer = &vars->outer;
    middle = &vars->middle;
    inner = &vars->inner;
    {
        int index, other, slot, is_stopped, color;
        float angle, light_end, phase;
        for (; i < PUZZLE_SLOTS; ++i) {
            is_stopped = 1;
            phase = -DEG(18);
            if (vars->turning_ring == PUZZLE_RING_OUTER)
                phase = FastAddRots(phase, vars->turn_angle);
            angle = FastAddRots(phase, (float)(i * 30) * DEG_TO_RAD);
            index = i + vars->outer_shift;
            slot = index % PUZZLE_SLOTS;
            if (outer->slot[slot] == PUZZLE_SLOT_LIT) {
                other = i + vars->middle_shift + outer_step - middle_step;
                color = tresspasser_default_radial_strip_color_gp;
                if (middle->slot[other % PUZZLE_SLOTS] != 0)
                    light_end = (float)tresspasser_second_ring_arrow_distance_gp;
                else {
                    int t = i + vars->inner_shift + outer_step - inner_step;
                    if (inner->slot[t % PUZZLE_SLOTS] != 0)
                        light_end = (float)tresspasser_third_ring_arrow_distance_gp;
                    else if (inner->slot[(t + PUZZLE_SLOTS / 2) % PUZZLE_SLOTS] != 0)
                        light_end = (float)-tresspasser_third_ring_arrow_distance_gp;
                    else if (middle->slot[(other + PUZZLE_SLOTS / 2) % PUZZLE_SLOTS] != 0)
                        light_end = (float)-tresspasser_second_ring_arrow_distance_gp;
                    else if (outer->slot[(index + PUZZLE_SLOTS / 2) % PUZZLE_SLOTS] != 0)
                        light_end = (float)-tresspasser_first_ring_arrow_distance_gp;
                    else {
                        int k;
                        light_end = (float)-tresspasser_unintercepted_strip_endpoint_distance_gp;
                        is_stopped = 0;
                        k = outer_step + PUZZLE_SLOTS / 2;
                        if (targets->slot[(i + k) % PUZZLE_SLOTS] != 0) {
                            int m = (i + k) % PUZZLE_SLOTS;
                            outer->slot[slot] = PUZZLE_SLOT_HITS;
                            targets->slot[m] = PUZZLE_TARGET_HIT;
                            color = tresspasser_reached_marker_strip_color_gp;
                        }
                    }
                }
                draw_tresspasser_puzzle_radial_strip_v(ctx.texture, FastAddRots(angle, DEG(18)),
                                                       (float)tresspasser_first_ring_arrow_distance_gp, light_end,
                                                       color);
                if (is_stopped) {
                    draw_tresspasser_puzzle_radial_strip_v(ctx.texture, FastAddRots(angle, DEG(18)), light_end,
                                                           (float)tresspasser_first_ring_arrow_distance_gp,
                                                           tresspasser_reverse_radial_strip_color_gp);
                }
            }
        }
    }
    {
        int i, index, other, slot, is_stopped, color;
        float angle, light_end, phase;
        for (i = 0; i < PUZZLE_SLOTS; ++i) {
            is_stopped = 1;
            phase = -DEG(18);
            color = tresspasser_default_radial_strip_color_gp;
            if (vars->turning_ring == PUZZLE_RING_MIDDLE)
                phase = FastAddRots(phase, vars->turn_angle);
            angle = FastAddRots(phase, (float)(i * 30) * DEG_TO_RAD);
            index = i + vars->middle_shift;
            slot = index % PUZZLE_SLOTS;
            if (middle->slot[slot] == PUZZLE_SLOT_LIT) {
                other = i + vars->inner_shift + middle_step - inner_step;
                if (inner->slot[other % PUZZLE_SLOTS] != 0)
                    light_end = (float)tresspasser_third_ring_arrow_distance_gp;
                else if (inner->slot[(other + PUZZLE_SLOTS / 2) % PUZZLE_SLOTS] != 0)
                    light_end = (float)-tresspasser_third_ring_arrow_distance_gp;
                else if (middle->slot[(index + PUZZLE_SLOTS / 2) % PUZZLE_SLOTS] != 0)
                    light_end = (float)-tresspasser_second_ring_arrow_distance_gp;
                else if (outer->slot[(i + vars->outer_shift + middle_step - outer_step + PUZZLE_SLOTS / 2) %
                                     PUZZLE_SLOTS] != 0)
                    light_end = (float)-tresspasser_first_ring_arrow_distance_gp;
                else {
                    int k;
                    light_end = (float)-tresspasser_unintercepted_strip_endpoint_distance_gp;
                    is_stopped = 0;
                    k = middle_step + PUZZLE_SLOTS / 2;
                    if (targets->slot[(i + k) % PUZZLE_SLOTS] != 0) {
                        int m = (i + k) % PUZZLE_SLOTS;
                        middle->slot[slot] = PUZZLE_SLOT_HITS;
                        targets->slot[m] = PUZZLE_TARGET_HIT;
                        color = tresspasser_reached_marker_strip_color_gp;
                    }
                }
                draw_tresspasser_puzzle_radial_strip_v(ctx.texture, FastAddRots(angle, DEG(18)),
                                                       (float)tresspasser_second_ring_arrow_distance_gp, light_end,
                                                       color);
                if (is_stopped) {
                    draw_tresspasser_puzzle_radial_strip_v(ctx.texture, FastAddRots(angle, DEG(18)), light_end,
                                                           (float)tresspasser_second_ring_arrow_distance_gp,
                                                           tresspasser_reverse_radial_strip_color_gp);
                }
            }
        }
    }
    {
        int i, index, other, slot, is_stopped, color;
        float angle, light_end, phase;
        for (i = 0; i < PUZZLE_SLOTS; ++i) {
            is_stopped = 1;
            phase = -DEG(18);
            color = tresspasser_default_radial_strip_color_gp;
            if (vars->turning_ring == PUZZLE_RING_INNER)
                phase = FastAddRots(phase, vars->turn_angle);
            angle = FastAddRots(phase, (float)(i * 30) * DEG_TO_RAD);
            index = i + vars->inner_shift;
            slot = index % PUZZLE_SLOTS;
            if (inner->slot[slot] == PUZZLE_SLOT_LIT) {
                if (inner->slot[(index + PUZZLE_SLOTS / 2) % PUZZLE_SLOTS] != 0)
                    light_end = (float)-tresspasser_third_ring_arrow_distance_gp;
                else if (middle->slot[(i + vars->middle_shift + inner_step - middle_step + PUZZLE_SLOTS / 2) %
                                      PUZZLE_SLOTS] != 0)
                    light_end = (float)-tresspasser_second_ring_arrow_distance_gp;
                else if (outer->slot[(i + vars->outer_shift + inner_step - outer_step + PUZZLE_SLOTS / 2) %
                                     PUZZLE_SLOTS] != 0)
                    light_end = (float)-tresspasser_first_ring_arrow_distance_gp;
                else {
                    int k;
                    light_end = (float)-tresspasser_unintercepted_strip_endpoint_distance_gp;
                    is_stopped = 0;
                    k = inner_step + PUZZLE_SLOTS / 2;
                    if (targets->slot[(i + k) % PUZZLE_SLOTS] != 0) {
                        int m = (i + k) % PUZZLE_SLOTS;
                        inner->slot[slot] = PUZZLE_SLOT_HITS;
                        targets->slot[m] = PUZZLE_TARGET_HIT;
                        color = tresspasser_reached_marker_strip_color_gp;
                    }
                }
                draw_tresspasser_puzzle_radial_strip_v(ctx.texture, FastAddRots(angle, DEG(18)),
                                                       (float)tresspasser_third_ring_arrow_distance_gp, light_end,
                                                       color);
                if (is_stopped) {
                    draw_tresspasser_puzzle_radial_strip_v(ctx.texture, FastAddRots(angle, DEG(18)), light_end,
                                                           (float)tresspasser_third_ring_arrow_distance_gp,
                                                           tresspasser_reverse_radial_strip_color_gp);
                }
            }
        }
    }
    {
        int i, color;
        float angle;
        for (i = 0; i < PUZZLE_SLOTS; ++i) {
            angle = -DEG(15);
            if (vars->turning_ring == PUZZLE_RING_OUTER) {
                color = FastTweenColor(tresspasser_selected_ring_base_color_gp,
                                       tresspasser_selected_ring_base_color_gp & 0xffffff,
                                       FastSin((float)((frame_counter_ref % 60) * 6) * DEG_TO_RAD) * 0.5f + 0.5f);
                if (vars->turn_angle != 0.0f)
                    angle = FastAddRots(angle, vars->turn_angle);
            } else
                color = tresspasser_unselected_ring_color_gp;
            angle = FastAddRots(angle, (float)(i * 30) * DEG_TO_RAD);
            phase = FastAddRots(angle, DEG(30));
            draw_tresspasser_puzzle_ring_arc_v(ctx.texture, angle, phase,
                                               (float)tresspasser_first_ring_arc_first_boundary_radius_gp,
                                               (float)tresspasser_first_ring_arc_second_boundary_radius_gp, color);
            if (outer->slot[(i + vars->outer_shift) % PUZZLE_SLOTS] != 0) {
                if (outer->slot[(i + vars->outer_shift) % PUZZLE_SLOTS] >= PUZZLE_SLOT_HITS) {
                    draw_tresspasser_puzzle_arrow_v(ctx.texture, tresspasser_arrow_unused_argument_gp,
                                                    PUZZLE_ARROW_HITS, FastAddRots(angle, DEG(15)),
                                                    (float)tresspasser_first_ring_arrow_distance_gp);
                    outer->slot[(i + vars->outer_shift) % PUZZLE_SLOTS] = PUZZLE_SLOT_LIT;
                } else if (outer->slot[(i + vars->outer_shift) % PUZZLE_SLOTS] == PUZZLE_SLOT_LIT) {
                    draw_tresspasser_puzzle_arrow_v(ctx.texture, tresspasser_arrow_unused_argument_gp, PUZZLE_ARROW_LIT,
                                                    FastAddRots(angle, DEG(15)),
                                                    (float)tresspasser_first_ring_arrow_distance_gp);
                } else {
                    draw_tresspasser_puzzle_arrow_v(ctx.texture, tresspasser_arrow_unused_argument_gp,
                                                    PUZZLE_ARROW_DARK, FastAddRots(angle, DEG(15)),
                                                    (float)tresspasser_first_ring_arrow_distance_gp);
                }
            }
        }
    }
    {
        int i, color;
        float angle;
        for (i = 0; i < PUZZLE_SLOTS; ++i) {
            angle = -DEG(15);
            if (vars->turning_ring == PUZZLE_RING_MIDDLE) {
                color = FastTweenColor(tresspasser_selected_ring_base_color_gp,
                                       tresspasser_selected_ring_base_color_gp & 0xffffff,
                                       FastSin((float)((frame_counter_ref % 60) * 6) * DEG_TO_RAD) * 0.5f + 0.5f);
                if (vars->turn_angle != 0.0f)
                    angle = FastAddRots(angle, vars->turn_angle);
            } else
                color = tresspasser_unselected_ring_color_gp;
            angle = FastAddRots(angle, (float)(i * 30) * DEG_TO_RAD);
            phase = FastAddRots(angle, DEG(30));
            draw_tresspasser_puzzle_ring_arc_v(ctx.texture, angle, phase,
                                               (float)tresspasser_second_ring_arc_first_boundary_radius_gp,
                                               (float)tresspasser_second_ring_arc_second_boundary_radius_gp, color);
            if (middle->slot[(i + vars->middle_shift) % PUZZLE_SLOTS] != 0) {
                if (middle->slot[(i + vars->middle_shift) % PUZZLE_SLOTS] >= PUZZLE_SLOT_HITS) {
                    draw_tresspasser_puzzle_arrow_v(ctx.texture, tresspasser_arrow_unused_argument_gp,
                                                    PUZZLE_ARROW_HITS, FastAddRots(angle, DEG(15)),
                                                    (float)tresspasser_second_ring_arrow_distance_gp);
                    middle->slot[(i + vars->middle_shift) % PUZZLE_SLOTS] = PUZZLE_SLOT_LIT;
                } else if (middle->slot[(i + vars->middle_shift) % PUZZLE_SLOTS] == PUZZLE_SLOT_LIT) {
                    draw_tresspasser_puzzle_arrow_v(ctx.texture, tresspasser_arrow_unused_argument_gp, PUZZLE_ARROW_LIT,
                                                    FastAddRots(angle, DEG(15)),
                                                    (float)tresspasser_second_ring_arrow_distance_gp);
                } else {
                    draw_tresspasser_puzzle_arrow_v(ctx.texture, tresspasser_arrow_unused_argument_gp,
                                                    PUZZLE_ARROW_DARK, FastAddRots(angle, DEG(15)),
                                                    (float)tresspasser_second_ring_arrow_distance_gp);
                }
            }
        }
    }
    {
        int i, color;
        float angle;
        for (i = 0; i < PUZZLE_SLOTS; ++i) {
            angle = -DEG(15);
            if (vars->turning_ring == PUZZLE_RING_INNER) {
                color = FastTweenColor(tresspasser_selected_ring_base_color_gp,
                                       tresspasser_selected_ring_base_color_gp & 0xffffff,
                                       FastSin((float)((frame_counter_ref % 60) * 6) * DEG_TO_RAD) * 0.5f + 0.5f);
                if (vars->turn_angle != 0.0f)
                    angle = FastAddRots(angle, vars->turn_angle);
            } else
                color = tresspasser_unselected_ring_color_gp;
            angle = FastAddRots(angle, (float)(i * 30) * DEG_TO_RAD);
            phase = FastAddRots(angle, DEG(30));
            draw_tresspasser_puzzle_ring_arc_v(ctx.texture, angle, phase,
                                               (float)tresspasser_third_ring_arc_first_boundary_radius_gp,
                                               (float)tresspasser_third_ring_arc_second_boundary_radius_gp, color);
            if (inner->slot[(i + vars->inner_shift) % PUZZLE_SLOTS] != 0) {
                if (inner->slot[(i + vars->inner_shift) % PUZZLE_SLOTS] >= PUZZLE_SLOT_HITS) {
                    draw_tresspasser_puzzle_arrow_v(ctx.texture, tresspasser_arrow_unused_argument_gp,
                                                    PUZZLE_ARROW_HITS, FastAddRots(angle, DEG(15)),
                                                    (float)tresspasser_third_ring_arrow_distance_gp);
                    inner->slot[(i + vars->inner_shift) % PUZZLE_SLOTS] = PUZZLE_SLOT_LIT;
                } else if (inner->slot[(i + vars->inner_shift) % PUZZLE_SLOTS] == PUZZLE_SLOT_LIT) {
                    draw_tresspasser_puzzle_arrow_v(ctx.texture, tresspasser_arrow_unused_argument_gp, PUZZLE_ARROW_LIT,
                                                    FastAddRots(angle, DEG(15)),
                                                    (float)tresspasser_third_ring_arrow_distance_gp);
                } else {
                    draw_tresspasser_puzzle_arrow_v(ctx.texture, tresspasser_arrow_unused_argument_gp,
                                                    PUZZLE_ARROW_DARK, FastAddRots(angle, DEG(15)),
                                                    (float)tresspasser_third_ring_arrow_distance_gp);
                }
            }
        }
    }
    {
        int value, color;
        float angle;
        for (i = 0; i < PUZZLE_SLOTS; ++i) {
            angle = FastAddRots(-DEG(5), (float)(i * 30) * DEG_TO_RAD);
            phase = FastAddRots(angle, DEG(10));
            value = targets->slot[i];
            if (value != 0) {
                if (value == PUZZLE_TARGET_HIT)
                    color = tresspasser_reached_marker_arc_color_gp;
                else if (frame_counter_ref & 32)
                    color = tresspasser_unreached_marker_arc_flag_set_color_gp;
                else
                    color = tresspasser_unreached_marker_arc_flag_clear_color_gp;
                draw_tresspasser_puzzle_ring_arc_v(ctx.texture, angle, phase,
                                                   (float)tresspasser_marker_arc_first_boundary_radius_gp,
                                                   (float)tresspasser_marker_arc_second_boundary_radius_gp, color);
            }
        }
    }
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
}

/* An XYZ2 value for the middle of the screen, in front of everything. X and Y are in 16ths of a pixel. */
#define SCREEN_FRONT 0xFFFFF000000000L
#define SCREEN_MIDDLE_16 0x8000
/* KEPT: the two ways the places are added up. */
#define ADD_SCREEN_Y(xy, y) (xy) += (u32)(-((y) << 16) - (int)0x80000000)
#define ADD_SCREEN_X(xy, x) (xy) += (x) + SCREEN_MIDDLE_16

extern short trespasser_arc_uv_0, trespasser_arc_uv_1, trespasser_arc_uv_2, trespasser_arc_uv_3;

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

/* Draws a piece of a ring around the middle of the screen, from one angle to the other, as five quads. */
void draw_tresspasser_puzzle_ring_arc(int tex, u32 color, float from, float to, float inner, float outer) {
    long xy[4];
    u32 colors[4];
    int uv[4];
    float step = FastSubRots(to, from) / 5.0f;
    int i;
    uv[0] = *(int *)&trespasser_arc_uv_0;
    uv[1] = *(int *)&trespasser_arc_uv_1;
    uv[2] = *(int *)&trespasser_arc_uv_2;
    uv[3] = *(int *)&trespasser_arc_uv_3;
    colors[3] = color;
    colors[2] = color;
    colors[1] = color;
    colors[0] = color;
    for (i = 0; i < 5; i++) {
        float t0 = FastAddRots(from, step * (float)i);
        float t1 = FastAddRots(from, step * (float)(i + 1));
        xy[3] = SCREEN_FRONT;
        xy[2] = SCREEN_FRONT;
        xy[1] = SCREEN_FRONT;
        xy[0] = SCREEN_FRONT;
        ADD_SCREEN_Y(xy[0], truncate_float_to_s32_r(FastCos(t0) * inner * 16.0f));
        ADD_SCREEN_X(xy[0], truncate_float_to_s32_r(FastSin(t0) * inner * 16.0f));
        ADD_SCREEN_Y(xy[1], truncate_float_to_s32_r(FastCos(t0) * outer * 16.0f));
        ADD_SCREEN_X(xy[1], truncate_float_to_s32_r(FastSin(t0) * outer * 16.0f));
        ADD_SCREEN_Y(xy[2], truncate_float_to_s32_r(FastCos(t1) * inner * 16.0f));
        ADD_SCREEN_X(xy[2], truncate_float_to_s32_r(FastSin(t1) * inner * 16.0f));
        ADD_SCREEN_Y(xy[3], truncate_float_to_s32_r(FastCos(t1) * outer * 16.0f));
        ADD_SCREEN_X(xy[3], truncate_float_to_s32_r(FastSin(t1) * outer * 16.0f));
        draw_screen_quad(xy, uv, colors, tex, 1);
    }
}

extern int trespasser_arrow_hit_uv_0 SDATA(trespasser_arrow_hit_uv_0);
extern int trespasser_arrow_hit_uv_1 SDATA(trespasser_arrow_hit_uv_1);
extern int trespasser_arrow_hit_uv_2 SDATA(trespasser_arrow_hit_uv_2);
extern int trespasser_arrow_hit_uv_3 SDATA(trespasser_arrow_hit_uv_3);
extern int trespasser_arrow_active_uv_0 SDATA(trespasser_arrow_active_uv_0);
extern int trespasser_arrow_active_uv_1 SDATA(trespasser_arrow_active_uv_1);
extern int trespasser_arrow_active_uv_2 SDATA(trespasser_arrow_active_uv_2);
extern int trespasser_arrow_active_uv_3 SDATA(trespasser_arrow_active_uv_3);
extern int trespasser_arrow_idle_uv_0 SDATA(trespasser_arrow_idle_uv_0);
extern int trespasser_arrow_idle_uv_1 SDATA(trespasser_arrow_idle_uv_1);
extern int trespasser_arrow_idle_uv_2 SDATA(trespasser_arrow_idle_uv_2);
extern int trespasser_arrow_idle_uv_3 SDATA(trespasser_arrow_idle_uv_3);
extern u32 trespasser_arrow_color SDATA(trespasser_arrow_color);
extern int l02_tresspasser_puzzle_texture_index_offset SDATA(l02_tresspasser_puzzle_texture_index_offset);
extern float trespasser_arrow_corners[4][4];

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

/* Draws the arrow of a slot at an angle and distance from the middle of the screen. It is drawn twice, to be
   brighter. */
void draw_tresspasser_puzzle_arrow(int unused_texture, int unused_color, int arrow, float angle, float distance) {
    long xy[4];
    u32 color[4];
    int uv[4];
    float corners[4][4];
    float rot[4];
    int x, y;
    long middle;
    int texture;
    switch (arrow) {
        case PUZZLE_ARROW_HITS:
            uv[0] = trespasser_arrow_hit_uv_0;
            uv[1] = trespasser_arrow_hit_uv_1;
            uv[2] = trespasser_arrow_hit_uv_2;
            uv[3] = trespasser_arrow_hit_uv_3;
            break;
        case PUZZLE_ARROW_LIT:
            uv[0] = trespasser_arrow_active_uv_0;
            uv[1] = trespasser_arrow_active_uv_1;
            uv[2] = trespasser_arrow_active_uv_2;
            uv[3] = trespasser_arrow_active_uv_3;
            break;
        case PUZZLE_ARROW_DARK:
        default:
            uv[0] = trespasser_arrow_idle_uv_0;
            uv[1] = trespasser_arrow_idle_uv_1;
            uv[2] = trespasser_arrow_idle_uv_2;
            uv[3] = trespasser_arrow_idle_uv_3;
            break;
    }
    color[3] = trespasser_arrow_color;
    color[2] = trespasser_arrow_color;
    color[1] = trespasser_arrow_color;
    color[0] = trespasser_arrow_color;
    y = truncate_float_to_s32_r(FastSin(angle) * distance * 16.0f);
    x = truncate_float_to_s32_r(FastCos(angle) * distance * 16.0f);
    middle = (long)y + 0xFFFFF080000000L;
    middle -= x << 16;
    middle += SCREEN_MIDDLE_16;
    xy[3] = middle;
    xy[2] = middle;
    xy[1] = middle;
    xy[0] = middle;
    clear_u64_value(rot);
    rot[2] = -angle;
    euler_to_matrix(corners, rot);
    multiply_matrix(corners, corners, trespasser_arrow_corners);
    xy[0] += truncate_float_to_s32_r(corners[0][0] * 16.0f) << 16;
    xy[0] += truncate_float_to_s32_r(corners[0][1] * 16.0f);
    xy[1] += truncate_float_to_s32_r(corners[1][0] * 16.0f) << 16;
    xy[1] += truncate_float_to_s32_r(corners[1][1] * 16.0f);
    xy[2] += truncate_float_to_s32_r(corners[2][0] * 16.0f) << 16;
    xy[2] += truncate_float_to_s32_r(corners[2][1] * 16.0f);
    xy[3] += truncate_float_to_s32_r(corners[3][0] * 16.0f) << 16;
    xy[3] += truncate_float_to_s32_r(corners[3][1] * 16.0f);
    texture = GetEffectTex(l02_tresspasser_puzzle_texture_index_offset + 41);
    draw_screen_quad(xy, uv, color, texture, 1);
    draw_screen_quad(xy, uv, color, texture, 1);
}

extern f32 trespasser_beam_scroll_speed SDATA(trespasser_beam_scroll_speed);
extern char *tresspasser_radial_strip_scrolling_first_vertex_uv_base_gp
    SDATA(tresspasser_radial_strip_scrolling_first_vertex_uv_base_gp);
extern char *tresspasser_radial_strip_scrolling_second_vertex_uv_base_gp
    SDATA(tresspasser_radial_strip_scrolling_second_vertex_uv_base_gp);
extern char *tresspasser_radial_strip_scrolling_third_vertex_uv_base_gp
    SDATA(tresspasser_radial_strip_scrolling_third_vertex_uv_base_gp);
extern char *tresspasser_radial_strip_scrolling_fourth_vertex_uv_base_gp
    SDATA(tresspasser_radial_strip_scrolling_fourth_vertex_uv_base_gp);
extern char *tresspasser_radial_strip_fixed_first_vertex_uv_gp SDATA(tresspasser_radial_strip_fixed_first_vertex_uv_gp);
extern char *tresspasser_radial_strip_fixed_second_vertex_uv_gp
    SDATA(tresspasser_radial_strip_fixed_second_vertex_uv_gp);
extern char *tresspasser_radial_strip_fixed_third_vertex_uv_gp SDATA(tresspasser_radial_strip_fixed_third_vertex_uv_gp);
extern char *tresspasser_radial_strip_fixed_fourth_vertex_uv_gp
    SDATA(tresspasser_radial_strip_fixed_fourth_vertex_uv_gp);
extern s32 tresspasser_radial_strip_texture_index_gp SDATA(tresspasser_radial_strip_texture_index_gp);

extern s32 truncate_float_to_s32(f32);

/* KEPT: here the multiplication by 16 is a shift of its own. */
#define ADD_STRIP_Y(xy, y)                        \
    {                                             \
        s32 place = (y);                          \
        place = place << 20;                      \
        (xy) += (u64)(u32)(-place + 0x80000000u); \
    }
#define ADD_STRIP_X(xy, x)                       \
    {                                            \
        s32 place = (x);                         \
        place = (place << 4) + SCREEN_MIDDLE_16; \
        (xy) += (u64)place;                      \
    }

/* Draws the light of an arrow, from one distance to the other along a line through the middle of the screen: a narrow
   strip with a texture that moves, and a wider one over it for the glow.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_002a4038.c, FUN_L02_002da938. */
void draw_tresspasser_puzzle_radial_strip(void *unused, f32 angle, f32 start, f32 end, s32 color) {
    u64 xy[4];
    s32 colors[4];
    s32 uv[4];
    s32 pixels;
    s32 scroll;
    s32 texture;
    f32 start_y2, start_x2, start_y1, end_y2, end_x2, start_x1, end_y1, end_x1;
    f32 side;

    pixels = truncate_float_to_s32((f32)frame_counter_ref * trespasser_beam_scroll_speed);
    scroll = (pixels % 512) << 16;
    colors[3] = color;
    colors[2] = color;
    colors[1] = color;
    colors[0] = color;
    uv[0] = (s32)(tresspasser_radial_strip_scrolling_first_vertex_uv_base_gp + scroll);
    uv[1] = (s32)(tresspasser_radial_strip_scrolling_second_vertex_uv_base_gp + scroll);
    uv[2] = (s32)(tresspasser_radial_strip_scrolling_third_vertex_uv_base_gp + scroll);
    uv[3] = (s32)(tresspasser_radial_strip_scrolling_fourth_vertex_uv_base_gp + scroll);

    start_x2 = FastSin(angle) * start;
    start_y2 = FastCos(angle) * start;
    end_x2 = FastSin(angle) * end;
    end_y2 = FastCos(angle) * end;
    side = FastCos(angle);
    start_x1 = start_x2 + side * 2.0f;
    side = FastCos(angle);
    start_x2 = start_x2 - side * 2.0f;
    side = FastSin(angle);
    start_y1 = start_y2 - side * 2.0f;
    side = FastSin(angle);
    start_y2 = start_y2 + side * 2.0f;
    side = FastCos(angle);
    end_x1 = end_x2 + side * 2.0f;
    side = FastCos(angle);
    end_x2 = end_x2 - side * 2.0f;
    side = FastSin(angle);
    end_y1 = end_y2 - side * 2.0f;
    side = FastSin(angle);
    end_y2 = end_y2 + side * 2.0f;

    xy[3] = SCREEN_FRONT;
    xy[2] = SCREEN_FRONT;
    xy[1] = SCREEN_FRONT;
    xy[0] = SCREEN_FRONT;

    ADD_STRIP_Y(xy[0], truncate_float_to_s32(start_y1));
    ADD_STRIP_X(xy[0], truncate_float_to_s32(start_x1));
    ADD_STRIP_Y(xy[1], truncate_float_to_s32(start_y2));
    ADD_STRIP_X(xy[1], truncate_float_to_s32(start_x2));
    ADD_STRIP_Y(xy[2], truncate_float_to_s32(end_y1));
    ADD_STRIP_X(xy[2], truncate_float_to_s32(end_x1));
    ADD_STRIP_Y(xy[3], truncate_float_to_s32(end_y2));
    ADD_STRIP_X(xy[3], truncate_float_to_s32(end_x2));

    texture = GetEffectTex(tresspasser_radial_strip_texture_index_gp);
    draw_screen_quad(xy, uv, colors, texture, 0);

    uv[0] = (s32)tresspasser_radial_strip_fixed_first_vertex_uv_gp;
    uv[1] = (s32)tresspasser_radial_strip_fixed_second_vertex_uv_gp;
    uv[2] = (s32)tresspasser_radial_strip_fixed_third_vertex_uv_gp;
    uv[3] = (s32)tresspasser_radial_strip_fixed_fourth_vertex_uv_gp;

    start_x2 = FastSin(angle) * start;
    start_y2 = FastCos(angle) * start;
    end_x2 = FastSin(angle) * end;
    end_y2 = FastCos(angle) * end;
    side = FastCos(angle);
    start_x1 = start_x2 + side * 5.0f;
    side = FastCos(angle);
    start_x2 = start_x2 - side * 5.0f;
    side = FastSin(angle);
    start_y1 = start_y2 - side * 5.0f;
    side = FastSin(angle);
    start_y2 = start_y2 + side * 5.0f;
    side = FastCos(angle);
    end_x1 = end_x2 + side * 5.0f;
    side = FastCos(angle);
    end_x2 = end_x2 - side * 5.0f;
    side = FastSin(angle);
    end_y1 = end_y2 - side * 5.0f;
    side = FastSin(angle);
    end_y2 = end_y2 + side * 5.0f;

    xy[3] = SCREEN_FRONT;
    xy[2] = SCREEN_FRONT;
    xy[1] = SCREEN_FRONT;
    xy[0] = SCREEN_FRONT;

    ADD_STRIP_Y(xy[0], truncate_float_to_s32(start_y1));
    ADD_STRIP_X(xy[0], truncate_float_to_s32(start_x1));
    ADD_STRIP_Y(xy[1], truncate_float_to_s32(start_y2));
    ADD_STRIP_X(xy[1], truncate_float_to_s32(start_x2));
    ADD_STRIP_Y(xy[2], truncate_float_to_s32(end_y1));
    ADD_STRIP_X(xy[2], truncate_float_to_s32(end_x1));
    ADD_STRIP_Y(xy[3], truncate_float_to_s32(end_y2));
    ADD_STRIP_X(xy[3], truncate_float_to_s32(end_x2));

    draw_screen_quad(xy, uv, colors, texture, 0);
}

/* XYZ2 values for the four corners of a quad. */
typedef struct QuadCorners {
    long xy[4];
} QuadCorners;
extern QuadCorners l02_tresspasser_textured_quad_packed_vertices[];
extern int trespasser_backdrop_color SDATA(trespasser_backdrop_color);
extern int trespasser_backdrop_uv_0 SDATA(trespasser_backdrop_uv_0);
extern int trespasser_backdrop_uv_1 SDATA(trespasser_backdrop_uv_1);
extern int trespasser_backdrop_uv_2 SDATA(trespasser_backdrop_uv_2);
extern int trespasser_backdrop_uv_3 SDATA(trespasser_backdrop_uv_3);

void AppendDisplayListEntry_tex0(QuadCorners *, int *, int *, u64, int) __asm__("func_L02_0020BF88");

/* Draws the background of the puzzle, four quads.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002a4038.c, FUN_L02_002dae88. */
void draw_tresspasser_puzzle_textured_quads(void) {
    QuadCorners corners;
    int colors[4];
    int uv[4];
    QuadCorners *quad = l02_tresspasser_textured_quad_packed_vertices;
    int i;
    for (i = 3; i >= 0; i--) {
        uv[0] = trespasser_backdrop_uv_0;
        uv[1] = trespasser_backdrop_uv_1;
        uv[2] = trespasser_backdrop_uv_2;
        uv[3] = trespasser_backdrop_uv_3;
        colors[0] = colors[1] = colors[2] = colors[3] = trespasser_backdrop_color;
        corners = *quad++;
        /* The TEX0 is 64 bits (its palette, height and colour mode in the upper half): read and
           passed whole, as draw_tresspasser_puzzle reads it, not through GetEffectTex's int declaration. */
        AppendDisplayListEntry_tex0(&corners, uv, colors,
                                    ((u64 (*)(int))GetEffectTex)(l02_tresspasser_puzzle_texture_index_offset + 40), 1);
    }
}

extern float g_frame_time_sq MACRO_ADDR;
extern int escalator_reverse_delay SDATA(escalator_reverse_delay);
extern float escalator_accel SDATA(escalator_accel);
extern float escalator_max_speed SDATA(escalator_max_speed);
/* An escalator: carries what stands on it one way for some time, slows down, and goes the other way at
   once. Some always go the same way. */
void escalator_update(Moby *moby) {
    struct EscalatorVars *vars = (struct EscalatorVars *)moby->pvars;
    float most;
    float velocity_y;
    int state;

    if (vars == 0)
        return;
    state = moby->state;
    switch (state) {
        case ESCALATOR_STARTS:
            clear_u64_value(&vars->velocity);
            vars->timer = scale_ticks(escalator_reverse_delay);
            vars->ride.flags |= MOBY_RIDE_FULL_STEP;
            if (vars->one_way != 0)
                moby->state = ESCALATOR_ONE_WAY;
            else
                moby->state = ESCALATOR_GOES_BACK;
            break;
        case ESCALATOR_GOES_BACK: {
            float speed;

            moby->anim_speed = 1.0f;
            if (fast_dec_timer(&vars->timer)) {
                speed = FastVecLength(&vars->velocity) - escalator_accel * g_frame_time_sq;
                if (speed <= 0.0f) {
                    vars->timer = scale_ticks(escalator_reverse_delay);
                    moby->state = ESCALATOR_GOES_FORWARD;
                } else {
                    vars->velocity.x = FastCos(moby->rot.z) * -speed;
                    velocity_y = FastSin(moby->rot.z) * -speed;
                    vars->velocity.z = 0.0f;
                    vars->velocity.y = velocity_y;
                }
            } else {
                speed = FastVecLength(&vars->velocity);
                most = absolute_float(escalator_max_speed * g_frame_time);
                if (speed < most)
                    speed += escalator_accel * g_frame_time_sq;
                vars->velocity.x = FastCos(moby->rot.z) * -speed;
                vars->velocity.y = FastSin(moby->rot.z) * -speed;
                *(int *)&vars->velocity.z = 0;
            }
            moby->anim_speed = speed / (escalator_max_speed * g_frame_time);
            break;
        }

        case ESCALATOR_GOES_FORWARD: {
            float speed;

            moby->anim_speed = -1.0f;
            if (fast_dec_timer(&vars->timer)) {
                speed = FastVecLength(&vars->velocity) - escalator_accel * g_frame_time_sq;
                if (speed <= 0.0f) {
                    vars->timer = scale_ticks(escalator_reverse_delay);
                    moby->state = ESCALATOR_GOES_BACK;
                } else {
                    vars->velocity.x = FastCos(moby->rot.z) * speed;
                    vars->velocity.y = FastSin(moby->rot.z) * speed;
                    vars->velocity.z = 0.0f;
                }
            } else {
                speed = FastVecLength(&vars->velocity);
                most = absolute_float(escalator_max_speed * g_frame_time);
                if (speed < most)
                    speed += escalator_accel * g_frame_time_sq;
                vars->velocity.x = FastCos(moby->rot.z) * speed;
                vars->velocity.y = FastSin(moby->rot.z) * speed;
                *(int *)&vars->velocity.z = 0;
            }
            moby->anim_speed = speed / -(escalator_max_speed * g_frame_time);
            break;
        }

        case ESCALATOR_ONE_WAY:
            vars->velocity.x = FastCos(moby->rot.z) * -(escalator_max_speed * g_frame_time);
            vars->velocity.y = FastSin(moby->rot.z) * -(escalator_max_speed * g_frame_time);
            *(int *)&vars->velocity.z = 0;
            break;
    }
    get_moby_ride_from_poses(&vars->ride, &vars->velocity, &moby->rot, &moby->rot);
}

extern Moby *aridia_mobys MACRO_ADDR;
extern unsigned char help_stats_base[];
extern float versatarget_sparkle_lifetime SDATA(versatarget_sparkle_lifetime);
extern int versatarget_sparkle_color SDATA(versatarget_sparkle_color);
extern float versatarget_sparkle_size SDATA(versatarget_sparkle_size);
extern float versatarget_sparkle_offset SDATA(versatarget_sparkle_offset);

extern void initialize_camera_offset_effect_state_c(char *) __asm__("func_L02_002FBB10");
extern float SteerAngleWithVelocity_v(float *, float, float *, float, float, float) __asm__("func_L00_0025CE58");

extern int truncate_float_to_s32(float);

enum VersatargetState {
    VERSATARGET_STARTS = 0,
    VERSATARGET_VISIBLE = 1,
    VERSATARGET_HIDDEN = 2 /* until its guard is gone, or without one until its mission has a state but 0 */
};

struct VersatargetVars {
    u8 pad_00[48];
    s32 mission; /* 0x30 that must have a state but 0 before it can be used, -1 none */
    u8 pad_34[4];
    f32 yaw_velocity; /* 0x38 */
    s32 guard; /* 0x3C number of a moby that must be gone first, -1 none */
};

extern void try_select_camera_offset_effect_moby(Moby *moby);
/* A target for the Swingshot. One to swing from turns to the hero, with sparks from its sides. */
void swingshot_versatarget_update(Moby *moby) {
    struct VersatargetVars *vars = (struct VersatargetVars *)moby->pvars;
    float spark_pos[4];
    float spark_velocity[4];
    Moby *guard;
    switch (moby->state) {
        case VERSATARGET_STARTS:
            if (vars->mission != -1 || (vars->guard != -1 && (guard = &aridia_mobys[vars->guard]) != 0 &&
                                        guard->state != MOBY_FREE && guard->state != MOBY_DELETED)) {
                moby->update_dist = 255;
                moby->state = VERSATARGET_HIDDEN;
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            } else {
                set_moby_color(moby, 192, 192, 192);
                initialize_camera_offset_effect_state_c(moby);
                moby->state = VERSATARGET_VISIBLE;
            }
            break;
        case VERSATARGET_VISIBLE:
            if (moby->oclass == MOBY_CLASS_SWINGSHOT_SWINGING_VERSATARGET) {
                Hero *hero = (Hero *)VIA_BASE(g_hero);
                float *turn = &moby->rot.z;
                float yaw = fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y);
                SteerAngleWithVelocity_v(turn, yaw, &vars->yaw_velocity, g_frame_time_sq * DEG(360),
                                         g_frame_time_sq * DEG(360), g_frame_time * DEG(720));
                if (frame_counter_ref_r & 1) {
                    if (moby->visible != 0) {
                        float side = 1.0f;
                        int lifetime;
                        if (frame_counter_ref_r & 4)
                            side = -1.0f;
                        vec_scale_to_length(spark_pos, &moby->rot_row1, side * versatarget_sparkle_offset);
                        vec_scale_to_length(spark_velocity, spark_pos,
                                            -2.0f / scale_by_frame_scale_sq(versatarget_sparkle_lifetime));
                        FastVecAdd(spark_pos, spark_pos, &moby->pos);
                        lifetime = truncate_float_to_s32(scale_by_frame_scale_sq(versatarget_sparkle_lifetime)) & 255;
                        spawn_fading_glow_particle(spark_pos, spark_velocity, versatarget_sparkle_color, lifetime,
                                                   random_integer_below(255) & 255, 0, versatarget_sparkle_size);
                    }
                }
            }
            {
                Hero *hero_now = (Hero *)VIA_BASE(g_hero);
                if (hero_now->state.current != HERO_STATE_GRAPPLE_SWING)
                    try_select_camera_offset_effect_moby(moby);
            }
            break;
        case VERSATARGET_HIDDEN:
            /* BUG: with a guard and no mission (-1) it reads the last byte of the level before. */
            if ((VIA_BASE(saved_mission_state))[vars->mission + (g_current_level_index_r << 4)] != 0 ||
                (vars->guard != -1 && ((guard = &aridia_mobys[vars->guard]) == 0 || guard->state == MOBY_FREE ||
                                       guard->state == MOBY_DELETED))) {
                moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                vars->mission = -1;
                moby->state = VERSATARGET_STARTS;
            }
            break;
    }
}

extern int aridia_game_mode MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;
extern CutsceneState aridia_cutscene_state;
extern Manip l02_big_head_cheat_manipulator;
/* Big head cheat: in a cutscene, makes the head larger of the actor that has the class of this moby. */
void attach_big_head_cheat_manipulator_to_matching_moby(Moby *moby) {
    int i;
    if (aridia_game_mode == GAME_MODE_CUTSCENE && gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        for (i = 0; i < aridia_cutscene_state.moby_count; i++) {
            Moby *actor = aridia_cutscene_state.mobys[i];
            if (actor->oclass == moby->oclass) {
                Manip *head = &l02_big_head_cheat_manipulator;
                if (head->attached == 0) {
                    AttachManipulator(actor, 0, head);
                    head->scale.f[0] = 2.75f;
                    head->scale.f[1] = 2.75f;
                    head->scale.f[2] = 2.75f;
                }
            }
        }
    }
}

extern char gHavePersuader[];
extern float aridia_coll_hit_z;
extern float aridia_fade_level MACRO_ADDR;
extern int frame_counter_ref MACRO_ADDR;
extern int aridia_banner_display_ticks MACRO_ADDR;
extern HelpState aridia_help_popup_state;
extern Camera *aridia_camera_moby;
extern void initialize_collectible_sprite_state(Moby *moby);
extern void update_collectible_sprite_effect(Moby *moby);

/* Moby.state of a gadget to pick up */
enum GadgetPickupState {
    GADGET_PICKUP_STARTS = 0,
    GADGET_PICKUP_WAITS = 1,
    GADGET_PICKUP_STATE_2 = 2, /* does nothing; nothing sets it */
    GADGET_PICKUP_TAKEN = 3, /* until its scene is over */
    GADGET_PICKUP_SHOWS_LOCK = 4, /* the Trespasser: the camera flies past the first lock */
    GADGET_PICKUP_FADES_IN = 5
};

typedef struct GadgetPickupVars {
    u8 pad_00[64];
    f32 flight; /* 0x40 of the camera, 0 to 1 */
    f32 flight_velocity; /* 0x44 */
} GadgetPickupVars;

/* items_acquired: what the hero has got, one byte for each item. */
#define HAVE_ITEM ((unsigned char *)(gHavePersuader + 5))

/* Both ends of the flight of the camera past the lock. */
typedef struct LockFlight {
    Vec4A from;
    Vec4A to;
    Vec4A from_rot;
    Vec4A to_rot;
} LockFlight;

/* A gadget that lies in a level: the Trespasser on Aridia, the Hydrodisplacer on Blarg. It turns around until the hero
   takes it, then a scene shows it. After the Trespasser the camera also flies past the lock that it opens. */
void tresspasser_update(Moby *moby) {
    GadgetPickupVars *vars;
    float *hero;
    Camera *camera;
    unsigned char *have;
    HelpState *help;
    int item;
    float turn;
    float t;
    float accel;
    float max_speed;
    float above_ground;
    float *rot;

    item = ITEM_HYDRODISPLACER;
    vars = (GadgetPickupVars *)moby->pvars;
    turn = DEG(180) / (float)scale_ticks(60);
    if (moby->oclass == MOBY_CLASS_TRESSPASSER) {
        item = ITEM_TRESPASSER;
    }

    switch (moby->state) {
        case GADGET_PICKUP_STARTS:
            initialize_collectible_sprite_state(moby);
            have = HAVE_ITEM;
            above_ground = 0.2f;
            if (have[item] != 0) {
                DeleteMoby(moby);
                break;
            }
            probe_ground_height(&moby->pos, 0, 0.5f);
            rot = (float *)&moby->rot;
            rot[0] = DEG(90);
            rot[1] = DEG(180);
            moby->pos.z = aridia_coll_hit_z + above_ground;
            moby->state = GADGET_PICKUP_WAITS;
            break;
        case GADGET_PICKUP_WAITS:
            moby->rot.z = FastAddRots(moby->rot.z, turn);
            update_collectible_sprite_effect(moby);
            if (frame_counter_ref % 10 != 0) {
                break;
            }
            hero = (float *)hero_pos;
            if (!(vec_distance_xy(&moby->pos, hero) < 1.0f)) {
                break;
            }
            t = absolute_float(moby->pos.z - hero[2]);
            if (!(t < 2.0f)) {
                break;
            }
            moby->state = GADGET_PICKUP_TAKEN;
            moby->flags |= MOBY_HIDDEN;
            moby->visible = 0;
            moby->collision = 0;
            if (moby->oclass == MOBY_CLASS_TRESSPASSER) {
                start_scene(4);
            } else {
                start_scene(2);
            }
            break;
        case GADGET_PICKUP_STATE_2:
            break;
        case GADGET_PICKUP_TAKEN:
            if (aridia_game_mode == GAME_MODE_CUTSCENE) {
                break;
            }
            if (*(unsigned char *)hero_vehicle_mode != HERO_AS_RATCHET) {
                if (item == ITEM_HYDRODISPLACER) {
                    grant_inventory_item(ITEM_HYDRODISPLACER, 0);
                    aridia_banner_display_ticks = 0;
                } else {
                    grant_inventory_item(item, 0);
                }
            } else {
                grant_inventory_item(item, 1);
            }
            if (moby->oclass == MOBY_CLASS_TRESSPASSER) {
                queue_dialogue_message(TEXT_FOUND_TRESPASSER, -1);
                clear_active_help_record();
                help_request(HELP_GOT_TRESPASSER, HELP_RECORD_GOT_TRESPASSER);
                aridia_fade_level = 1.0f;
                moby->state = GADGET_PICKUP_SHOWS_LOCK;
                place_hero(hero_pos, hero_pos + 16, HERO_STATE_STAND_STILL, 1);
            } else {
                memcard_Save(0, -1);
                DeleteMoby(moby);
            }
            break;
        case GADGET_PICKUP_SHOWS_LOCK: {
            LockFlight flight;
            float pos[4];
            float rot[4];
            *(VecQuad *)&flight.from = 0;
            *(VecQuad *)&flight.to = 0;
            *(VecQuad *)&flight.from_rot = 0;
            *(VecQuad *)&flight.to_rot = 0;
            flight.from.x = 91.2f;
            flight.from.y = 270.21f;
            flight.from.z = 64.85f;
            flight.to.x = 106.98f;
            flight.to.y = 273.46f;
            flight.to.z = 62.65f;
            flight.from_rot.x = 0.07f;
            flight.from_rot.y = 0.33f;
            flight.from_rot.z = 0.55f;
            flight.to_rot.x = 0.07f;
            flight.to_rot.y = 0.43f;
            flight.to_rot.z = 0.72f;
            accel = g_frame_time_sq * 0.15f;
            max_speed = g_frame_time * 0.15f;
            ApproachWithVelocity(&vars->flight, &vars->flight_velocity, 1.0f, accel, accel, max_speed);
            lerp_vector(pos, &flight.from, &flight.to, vars->flight);
            t = FastSubRots(flight.to_rot.z, flight.from_rot.z);
            rot[2] = FastAddRots(t * vars->flight, flight.from_rot.z);
            t = FastSubRots(flight.to_rot.y, flight.from_rot.y);
            rot[1] = FastAddRots(t * vars->flight, flight.from_rot.y);
            t = FastSubRots(flight.to_rot.x, flight.from_rot.x);
            rot[0] = FastAddRots(t * vars->flight, flight.from_rot.x);
            camera = aridia_camera_moby;
            if (camera != 0 && camera->id != CAMERA_ID_POSE) {
                pose_camera_start(pos, rot, 1, 0, 0);
            }
            set_camera_position(pos);
            set_camera_rotation(rot);
            /* The flight ends with the last help message. */
            help = &aridia_help_popup_state;
            if (aridia_help_popup_state.state == HELP_CLOSED && help->pending == -1 && vars->flight > 0.2f) {
                ApproachValue(&aridia_fade_level, 1.0f, g_frame_time * 4.0f);
            } else {
                ApproachValue(&aridia_fade_level, 0.0f, g_frame_time * 4.0f);
            }
            if (aridia_fade_level == 1.0f) {
                place_hero(hero_pos, hero_pos + 16, HERO_STATE_IDLE, 0);
                pose_camera_end(0);
                moby->state = GADGET_PICKUP_FADES_IN;
            }
        } break;
        case GADGET_PICKUP_FADES_IN:
            ApproachValue(&aridia_fade_level, 0.0f, g_frame_time * 4.0f);
            if (aridia_fade_level == 0.0f) {
                memcard_Save(0, -1);
                DeleteMoby(moby);
            }
            break;
    }
}

/* The light around something to pick up: four sprites that turn. The first block of its pvars. */
typedef struct PickupGlow {
    f32 angle[4]; /* 0x00 of 256 */
    f32 spin[4]; /* 0x10 per frame */
    s32 timer[4]; /* 0x20 for how bright each one is */
    f32 size[4]; /* 0x30 */
} PickupGlow;

#define PICKUP_GLOW_TICKS 255 /* from bright to dark and back */

/* Sets up the light around a gadget to pick up. */
void initialize_collectible_sprite_state(Moby *moby) {
    PickupGlow *glow = (PickupGlow *)moby->pvars;
    int *timer;
    int i;

    for (i = 0; i < 4; i++) {
        glow->angle[i] = (float)random_integer_below(255);
    }
    glow->spin[0] = -1.0f;
    glow->spin[1] = -2.25f;
    glow->spin[2] = 1.25f;
    glow->spin[3] = 2.5f;
    timer = glow->timer;
    for (i = 0; i < 4; i++) {
        timer[i] = scale_ticks(63 + i * 64);
    }
    glow->size[0] = 2.5f;
    glow->size[1] = 3.0f;
    glow->size[3] = 2.5f;
    glow->size[2] = 3.0f;
}

/* Turns the four sprites of the light around a gadget and draws them, a bit behind it as the camera sees it, each
   behind the one before. They get brighter and darker in turn. */
void update_collectible_sprite_effect(Moby *moby) {
    PickupGlow *glow = (PickupGlow *)moby->pvars;
    float pos[4] __attribute__((aligned(16)));
    float step[4] __attribute__((aligned(16)));
    int i, color;
    float part;

    moby->pos.z += 0.5f;
    FastVecSub(pos, aridia_camera_pos, &moby->pos);
    vec_scale_to_length(pos, pos, -0.3f);
    vec_scale_to_length(step, pos, 0.1f);
    FastVecAdd(pos, pos, &moby->pos);
    moby->pos.z -= 0.5f;
    for (i = 0; i < 4; i++) {
        float angle = glow->angle[i] + glow->spin[i];
        glow->angle[i] = angle;
        if (255.0f <= angle) {
            glow->angle[i] = angle - 255.0f;
        } else if (angle <= 0.0f) {
            glow->angle[i] = angle + 255.0f;
        }
        if (fast_dec_timer(&glow->timer[i])) {
            glow->timer[i] = scale_ticks(PICKUP_GLOW_TICKS);
        }
        part = IntToFloat(scale_ticks(PICKUP_GLOW_TICKS) - glow->timer[i]);
        part = part / (float)scale_ticks(PICKUP_GLOW_TICKS);
        color = FastTweenColor(0x4040FFFF, 0x1040FFFF, absolute_float(0.5f - part));
        spawn_timed_sprite_particle(pos, color, truncate_float_to_s32(glow->angle[i]) & 255, 53, 1, 2, 0,
                                    glow->size[i]);
        FastVecAdd(pos, pos, step);
    }
}

/* Draws the lights of all background ships in the group of this one, while they are on. */
void draw_background_ship_1_joint_billboards(Moby *self) {
    Moby *ship;
    get_first_moby_in_group((int *)&ship, self->group, 0, 0);
    while (ship != 0) {
        if (ship->visible != 0) {
            struct BackgroundShip1Vars *vars = (struct BackgroundShip1Vars *)ship->pvars;
            if (ship->oclass == self->oclass) {
                if ((vars->color & 255) > 128) {
                    Vec4A *light = vars->lights;
                    int i;
                    for (i = 2; i >= 0; i--) {
                        draw_glow_facing_camera(light, vars->color, 0.9f, 0.45f);
                        light++;
                    }
                }
            }
        }
        get_next_moby_in_group((int *)&ship, (int)ship, 0, 0);
    }
}

/* Works out where the lights of the ship are and which colour they have. The first ship of a group in a frame puts
   them on the draw list for all of it. */
void prepare_background_ship_1_joint_billboards(Moby *moby) {
    int i;
    struct BackgroundShip1Vars *vars;
    Vec4A *light;
    int frame;
    int red, green, blue, color;
    int *drawn;

    if (moby->group == MOBY_NO_GROUP) {
        return;
    }
    vars = (struct BackgroundShip1Vars *)moby->pvars;
    light = vars->lights;
    for (i = 0; i < 3; i++) {
        moby_point_position(moby, i + 3, light);
        light++;
    }
    frame = frame_counter_ref;
    red = ((unsigned char *)&moby->glow_color)[2];
    green = ((unsigned char *)&moby->glow_color)[1];
    blue = ((unsigned char *)&moby->glow_color)[0];
    color = (red << 16) | 0x30000000;
    color |= green << 8;
    color |= blue;
    vars->color = color;
    if (frame != 0) {
        drawn = vars->drawn_frame;
        if (frame != *drawn) {
            *drawn = frame;
            AddDrawCallback(draw_background_ship_1_joint_billboards, moby);
        }
    }
}

extern void spawn_background_ship_1_joint_sparks(Moby *moby, void *from);

extern float frame_scale MACRO_ADDR;
extern float aridia_zero_vec[] MACRO_ADDR;
extern char background_ship_1_no_path_msg[];
extern char background_ship_1_empty_path_msg[];
extern float background_ship_1_speed SDATA(background_ship_1_speed);
extern float background_ship_1_light_spin_rate SDATA(background_ship_1_light_spin_rate);
extern int background_ship_1_light_color_off SDATA(background_ship_1_light_color_off);
extern int background_ship_1_light_color_on SDATA(background_ship_1_light_color_on);
extern float background_ship_1_debris_speed SDATA(background_ship_1_debris_speed);
extern float background_ship_1_debris_lift SDATA(background_ship_1_debris_lift);
extern int aridia_skill_ship_kills MACRO_ADDR;
extern int gaspar_skill_ship_kills MACRO_ADDR;

/* A ship that flies along a path in the distance. A hit destroys it, and enough of them give a skill point on Aridia
   and Gaspar. */
void background_ship_1_update(Moby *moby) {
    struct BackgroundShip1Vars *vars;
    LevelPath *path;
    HitMessage *hit;
    int is_hit = 0;
    float velocity[4];
    float first_leg;
    float step;
    float glow;
    int r1;
    int r2;
    int r3;
    vars = (struct BackgroundShip1Vars *)moby->pvars;
    path = PATH(vars->path);
    hit = MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case BACKGROUND_SHIP_STARTS: {
            int none;
            moby->update_dist = 255;
            moby->draw_dist = 255;
            none = -1;
            if (vars->path == none) {
                STUB_printf(background_ship_1_no_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (PATH(vars->path)->count == 0) {
                STUB_printf(background_ship_1_empty_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            first_leg = fast_vec_dist(&PATH(vars->path)->points[0], &PATH(vars->path)->points[1]);
            vars->info.missile_speed = 40;
            vars->first_leg = first_leg;
            vars->info.no_aim_ahead = 1;
            qcopy(&moby->pos, &PATH(vars->path)->points[0]);
            vars->blink_angle = random_angle_radians();
            vars->voice = none;
            moby->state = BACKGROUND_SHIP_FLIES;
            moby->flags |= MOBY_GLOWS;
            vars->path_pos = vars->start_part * (float)path->count;
            break;
        }
        case BACKGROUND_SHIP_FLIES:
            qcopy(velocity, &moby->pos);
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(1, 4, (int)moby);
            }
            step = background_ship_1_speed * g_frame_time;
            vars->path_pos = vars->path_pos + step / vars->first_leg;
            if ((float)path->count < vars->path_pos) {
                vars->path_pos = vars->path_pos - (float)path->count;
            }
            if (g_current_level_index_r == LEVEL_GASPAR) {
                sample_camera_path((int *)path, 1, &moby->pos, &moby->rot.x, 0, vars->path_pos);
            } else {
                sample_camera_path((int *)path, 0, &moby->pos, &moby->rot.x, 0, vars->path_pos);
            }
            if (moby->pos.x < 8.0f) {
                moby->collision = 0;
            } else if (moby->pos.y < 8.0f) {
                moby->collision = 0;
            } else {
                moby->collision = moby->pclass->collision;
            }
            if (moby->visible != 0) {
                spawn_background_ship_1_joint_sparks(moby, velocity);
            }
            if (hit != 0 && 0.0f < hit->damage) {
                is_hit = 1;
            }
            if (is_hit) {
                moby->state = BACKGROUND_SHIP_EXPLODES;
            }
            break;
        case BACKGROUND_SHIP_EXPLODES:
            if (g_current_level_index_r == LEVEL_ARIDIA) {
                aridia_skill_ship_kills = aridia_skill_ship_kills + 1;
                if (aridia_skill_ship_kills >= 3) {
                    unsigned char *skill_points = gSkillPoints;
                    if (skill_points[SKILL_POINT_ARIDIA_SHIPS] == 0) {
                        skill_points[SKILL_POINT_ARIDIA_SHIPS] = 1;
                        allocate_voice_for_bank_entry(1, 0, 0);
                        queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                    }
                }
            }
            if (g_current_level_index_r == LEVEL_GASPAR) {
                if (*(int *)hero_current_state == HERO_STATE_RIDE) {
                    gaspar_skill_ship_kills = gaspar_skill_ship_kills + 1;
                    if (gaspar_skill_ship_kills >= 5) {
                        unsigned char *skill_points = gSkillPoints;
                        if (skill_points[SKILL_POINT_GASPAR_SHIPS] == 0) {
                            skill_points[SKILL_POINT_GASPAR_SHIPS] = 1;
                            allocate_voice_for_bank_entry(1, 0, 0);
                            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                        }
                    }
                }
            }
            Moby_PlaySound(0, 0, (int)moby);
            FastVecScale(velocity, &moby->rot_row0, background_ship_1_debris_speed * frame_scale);
            velocity[2] = velocity[2] + background_ship_1_debris_lift * frame_scale;
            r1 = scale_ticks(90);
            SpawnBreakFragment(moby, SHIP_1_PIECE_1522, &moby->pos.x, &moby->rot, r1, 0, g_frame_time_sq * 12.0f,
                               velocity, aridia_zero_vec, aridia_zero_vec);
            r2 = scale_ticks(90);
            SpawnBreakFragment(moby, SHIP_1_PIECE_1525, &moby->pos.x, &moby->rot, r2, 0, g_frame_time_sq * 12.0f,
                               velocity, aridia_zero_vec, aridia_zero_vec);
            r3 = scale_ticks(90);
            SpawnBreakFragment(moby, SHIP_1_PIECE_1936, &moby->pos.x, &moby->rot, r3, 0, g_frame_time_sq * 12.0f,
                               velocity, aridia_zero_vec, aridia_zero_vec);
            DeleteMoby(moby);
            break;
        default:
            break;
    }
    if (moby->visible != 0) {
        glow = FastSin(vars->blink_angle) * 4.0f - 3.0f;
        if (1.0f < glow) {
            glow = 1.0f;
        } else if (glow < 0.0f) {
            glow = 0.0f;
        }
        {
            int color;
            float turn;
            color = FastTweenColor(background_ship_1_light_color_off, background_ship_1_light_color_on, glow);
            turn = background_ship_1_light_spin_rate * DEG_TO_RAD * g_frame_time;
            moby->glow_color = color;
            vars->blink_angle = FastAddRots(vars->blink_angle, turn);
        }
        prepare_background_ship_1_joint_billboards(moby);
    }
}

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

extern float background_ship_1_first_spark_position_delta_scale_gp
    SDATA(background_ship_1_first_spark_position_delta_scale_gp);
extern float background_ship_1_second_spark_position_delta_scale_gp
    SDATA(background_ship_1_second_spark_position_delta_scale_gp);
extern float background_ship_1_spark_random_offset_radius_scale_gp
    SDATA(background_ship_1_spark_random_offset_radius_scale_gp);
extern int background_ship_1_spark_frame_count_random_span_gp SDATA(background_ship_1_spark_frame_count_random_span_gp);
extern int background_ship_1_spark_second_frame_count_base_gp SDATA(background_ship_1_spark_second_frame_count_base_gp);
extern int background_ship_1_spark_third_frame_count_base_gp SDATA(background_ship_1_spark_third_frame_count_base_gp);
extern float background_ship_1_spark_frame_count_variation_fraction_gp
    SDATA(background_ship_1_spark_frame_count_variation_fraction_gp);
extern float background_ship_1_first_spark_fourth_component_range_start_gp
    SDATA(background_ship_1_first_spark_fourth_component_range_start_gp);
extern float background_ship_1_first_spark_fourth_component_range_end_gp
    SDATA(background_ship_1_first_spark_fourth_component_range_end_gp);
extern float background_ship_1_second_spark_fourth_component_range_start_gp
    SDATA(background_ship_1_second_spark_fourth_component_range_start_gp);
extern float background_ship_1_second_spark_fourth_component_range_end_gp
    SDATA(background_ship_1_second_spark_fourth_component_range_end_gp);
extern int background_ship_1_first_spark_color_tween_start_gp SDATA(background_ship_1_first_spark_color_tween_start_gp);
extern int background_ship_1_first_spark_color_tween_end_gp SDATA(background_ship_1_first_spark_color_tween_end_gp);
extern int background_ship_1_second_spark_color_tween_start_gp
    SDATA(background_ship_1_second_spark_color_tween_start_gp);
extern int background_ship_1_spark_end_color_b SDATA(background_ship_1_spark_end_color_b);

/* The flames of the three engines of a background ship. `from` is where the ship was in the last frame. */
void spawn_background_ship_1_joint_sparks(Moby *moby, void *from) {
    float velocity[4], end_velocity[4], moved[4], random[4], pos[4];
    int i;
    FastVecSub(moved, &moby->pos, from);
    for (i = 0; i < 3; i++) {
        int color, end_color, ticks, second_ticks, third_ticks;
        Particle *flame;
        moby_point_position(moby, i, pos);
        FastVecScale(velocity, moved, background_ship_1_first_spark_position_delta_scale_gp);
        FastVecScale(end_velocity, moved, background_ship_1_second_spark_position_delta_scale_gp);
        random_vector(random, 0.0f, background_ship_1_spark_random_offset_radius_scale_gp * g_frame_time);
        FastVecAdd(end_velocity, end_velocity, random);
        velocity[3] = random_float_between(background_ship_1_first_spark_fourth_component_range_start_gp,
                                           background_ship_1_first_spark_fourth_component_range_end_gp);
        end_velocity[3] = random_float_between(background_ship_1_second_spark_fourth_component_range_start_gp,
                                               background_ship_1_second_spark_fourth_component_range_end_gp);
        color = FastTweenColor(background_ship_1_first_spark_color_tween_start_gp,
                               background_ship_1_first_spark_color_tween_end_gp, random_float_between(0.0f, 1.0f));
        end_color = FastTweenColor(background_ship_1_second_spark_color_tween_start_gp,
                                   background_ship_1_spark_end_color_b, random_float_between(0.0f, 1.0f));
        ticks = truncate_float_to_s32_r(scale_by_frame_scale_sq(
            (float)background_ship_1_spark_frame_count_random_span_gp * random_float_between(0.0f, 1.0f) + 1.0f));
        second_ticks = truncate_float_to_s32_r(
            scale_by_frame_scale_sq((float)background_ship_1_spark_second_frame_count_base_gp *
                                    (random_float_between(-background_ship_1_spark_frame_count_variation_fraction_gp,
                                                          background_ship_1_spark_frame_count_variation_fraction_gp) +
                                     1.0f)));
        third_ticks = truncate_float_to_s32_r(
            scale_by_frame_scale_sq((float)background_ship_1_spark_third_frame_count_base_gp *
                                    (random_float_between(-background_ship_1_spark_frame_count_variation_fraction_gp,
                                                          background_ship_1_spark_frame_count_variation_fraction_gp) +
                                     1.0f)));
        flame = PartType02Spawn(pos, velocity, end_velocity, color, end_color, ticks, second_ticks, third_ticks, -1);
        if (flame != 0)
            flame->draw_range = truncate_float_to_s32_r(8.0f) + 96;
    }
}

/* As draw_background_ship_1_joint_billboards, for the second sort of ship. */
void draw_second_background_ship_lights(Moby *self) {
    Moby *ship;
    get_first_moby_in_group((int *)&ship, self->group, 0, 0);
    while (ship != 0) {
        if (ship->visible != 0) {
            struct BackgroundShip2Vars *vars = (struct BackgroundShip2Vars *)ship->pvars;
            if (ship->oclass == self->oclass) {
                if ((vars->color & 255) > 128) {
                    Vec4A *light = vars->lights;
                    int i;
                    for (i = 5; i >= 0; i--) {
                        draw_glow_facing_camera(light, vars->color, 1.2f, 0.57f);
                        light++;
                    }
                }
            }
        }
        get_next_moby_in_group((int *)&ship, (int)ship, 0, 0);
    }
}

extern int frame_counter_ref;

/* As prepare_background_ship_1_joint_billboards, for the second sort of ship. */
void prepare_background_ship_2_joint_draw_data(Moby *moby) {
    int i;
    struct BackgroundShip2Vars *vars;
    Vec4A *light;
    int *drawn;
    int color;
    int frame;
    if (moby->group != MOBY_NO_GROUP) {
        vars = (struct BackgroundShip2Vars *)moby->pvars;
        light = vars->lights;
        for (i = 0; i < 6; i++, light++) {
            moby_point_position(moby, i + 2, light);
        }
        frame = frame_counter_ref;
        color = ((unsigned char *)&moby->glow_color)[2] << 16;
        color |= 0x30000000;
        color |= ((unsigned char *)&moby->glow_color)[1] << 8;
        color |= ((unsigned char *)&moby->glow_color)[0];
        vars->color = color;
        if (frame != 0) {
            drawn = vars->drawn_frame;
            if (frame != *drawn) {
                *drawn = frame;
                AddDrawCallback(draw_second_background_ship_lights, moby);
            }
        }
    }
}

extern void spawn_background_ship_2_joint_sparks(Moby *moby, void *from);
extern void spawn_background_ship_2_level_10_joint_sparks(Moby *moby, void *from);
extern void prepare_background_ship_2_joint_draw_data(Moby *moby);
extern char background_ship_2_no_path_msg[];
extern char background_ship_2_empty_path_msg[];
extern float background_ship_2_speed SDATA(background_ship_2_speed);
extern float background_ship_2_light_spin_rate SDATA(background_ship_2_light_spin_rate);
extern int background_ship_2_light_color_off SDATA(background_ship_2_light_color_off);
extern int background_ship_2_light_color_on SDATA(background_ship_2_light_color_on);
extern float background_ship_2_debris_speed SDATA(background_ship_2_debris_speed);
extern float background_ship_2_debris_lift SDATA(background_ship_2_debris_lift);

/* The second sort of ship. On Orxon they are smaller and slower, and Clank does not see them. */
void background_ship_2_update(Moby *moby) {
    struct BackgroundShip2Vars *vars;
    LevelPath *path;
    HitMessage *hit;
    int is_hit = 0;
    float velocity[4];
    float first_leg;
    float step;
    float glow;
    int r1;
    int r2;
    int r3;
    vars = (struct BackgroundShip2Vars *)moby->pvars;
    path = PATH(vars->path);
    hit = MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case BACKGROUND_SHIP_STARTS: {
            int none;
            moby->update_dist = 255;
            moby->draw_dist = 255;
            if (g_current_level_index_r == LEVEL_ORXON) {
                moby->scale = moby->scale * 0.5f;
            }
            none = -1;
            if (vars->path == none) {
                STUB_printf(background_ship_2_no_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            if (PATH(vars->path)->count == 0) {
                STUB_printf(background_ship_2_empty_path_msg, (short)moby->save_id);
                DeleteMoby(moby);
                return;
            }
            first_leg = fast_vec_dist(&PATH(vars->path)->points[0], &PATH(vars->path)->points[1]);
            vars->info.missile_speed = 40;
            vars->first_leg = first_leg;
            vars->info.no_aim_ahead = 1;
            qcopy(&moby->pos, &PATH(vars->path)->points[0]);
            vars->blink_angle = random_angle_radians();
            vars->voice = none;
            moby->state = BACKGROUND_SHIP_FLIES;
            moby->flags |= MOBY_GLOWS;
            vars->path_pos = vars->start_part * (float)path->count;
            break;
        }
        case BACKGROUND_SHIP_FLIES:
            if (*(unsigned char *)hero_vehicle_mode == HERO_AS_CLANK && g_current_level_index_r == LEVEL_ORXON) {
                DeleteMoby(moby);
                return;
            }
            qcopy(velocity, &moby->pos);
            if (voice_is_playing(moby, vars->voice) == 0) {
                vars->voice = Moby_PlaySound(1, 4, (int)moby);
            }
            step = background_ship_2_speed * g_frame_time;
            if (g_current_level_index_r == LEVEL_ORXON) {
                step = step * 0.25f;
            }
            vars->path_pos = vars->path_pos + step / vars->first_leg;
            if ((float)path->count < vars->path_pos) {
                vars->path_pos = vars->path_pos - (float)path->count;
            }
            if ((unsigned int)(g_current_level_index_r - LEVEL_GASPAR) < 2) {
                sample_camera_path((int *)path, 1, &moby->pos, &moby->rot.x, 0, vars->path_pos);
            } else {
                sample_camera_path((int *)path, 0, &moby->pos, &moby->rot.x, 0, vars->path_pos);
            }
            if (moby->pos.x < 8.0f) {
                moby->collision = 0;
            } else if (moby->pos.y < 8.0f) {
                moby->collision = 0;
            } else {
                moby->collision = moby->pclass->collision;
            }
            if (moby->visible != 0) {
                if (g_current_level_index_r != LEVEL_ORXON) {
                    spawn_background_ship_2_joint_sparks(moby, velocity);
                } else {
                    spawn_background_ship_2_level_10_joint_sparks(moby, velocity);
                }
            }
            if (hit != 0 && 0.0f < hit->damage) {
                is_hit = 1;
            }
            if (is_hit) {
                moby->state = BACKGROUND_SHIP_EXPLODES;
            }
            break;
        case BACKGROUND_SHIP_EXPLODES:
            if (g_current_level_index_r == LEVEL_ARIDIA) {
                aridia_skill_ship_kills = aridia_skill_ship_kills + 1;
                if (aridia_skill_ship_kills >= 3) {
                    unsigned char *skill_points = gSkillPoints;
                    if (skill_points[SKILL_POINT_ARIDIA_SHIPS] == 0) {
                        skill_points[SKILL_POINT_ARIDIA_SHIPS] = 1;
                        allocate_voice_for_bank_entry(1, 0, 0);
                        queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                    }
                }
            }
            if (g_current_level_index_r == LEVEL_GASPAR) {
                if (*(int *)hero_current_state == HERO_STATE_RIDE) {
                    gaspar_skill_ship_kills = gaspar_skill_ship_kills + 1;
                    if (gaspar_skill_ship_kills >= 5) {
                        unsigned char *skill_points = gSkillPoints;
                        if (skill_points[SKILL_POINT_GASPAR_SHIPS] == 0) {
                            skill_points[SKILL_POINT_GASPAR_SHIPS] = 1;
                            allocate_voice_for_bank_entry(1, 0, 0);
                            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                        }
                    }
                }
            }
            Moby_PlaySound(0, 0, (int)moby);
            FastVecScale(velocity, &moby->rot_row0, background_ship_2_debris_speed * frame_scale);
            velocity[2] = velocity[2] + background_ship_2_debris_lift * frame_scale;
            r1 = scale_ticks(90);
            SpawnBreakFragment(moby, SHIP_2_PIECE_1526, &moby->pos.x, &moby->rot, r1, 0, g_frame_time_sq * 12.0f,
                               velocity, aridia_zero_vec, aridia_zero_vec);
            r2 = scale_ticks(90);
            SpawnBreakFragment(moby, SHIP_2_PIECE_1528, &moby->pos.x, &moby->rot, r2, 0, g_frame_time_sq * 12.0f,
                               velocity, aridia_zero_vec, aridia_zero_vec);
            r3 = scale_ticks(90);
            SpawnBreakFragment(moby, SHIP_2_PIECE_1529, &moby->pos.x, &moby->rot, r3, 0, g_frame_time_sq * 12.0f,
                               velocity, aridia_zero_vec, aridia_zero_vec);
            DeleteMoby(moby);
            return;
        default:
            break;
    }
    if (moby->visible != 0) {
        glow = FastSin(vars->blink_angle) * 4.0f - 3.0f;
        if (1.0f < glow) {
            glow = 1.0f;
        } else if (glow < 0.0f) {
            glow = 0.0f;
        }
        {
            int color;
            float turn;
            color = FastTweenColor(background_ship_2_light_color_off, background_ship_2_light_color_on, glow);
            turn = background_ship_2_light_spin_rate * DEG_TO_RAD * g_frame_time;
            moby->glow_color = color;
            vars->blink_angle = FastAddRots(vars->blink_angle, turn);
        }
        prepare_background_ship_2_joint_draw_data(moby);
    }
}

extern float background_ship_2_first_spark_position_delta_scale_gp
    SDATA(background_ship_2_first_spark_position_delta_scale_gp);
extern float background_ship_2_second_spark_position_delta_scale_gp
    SDATA(background_ship_2_second_spark_position_delta_scale_gp);
extern float background_ship_2_spark_random_offset_radius_scale_gp
    SDATA(background_ship_2_spark_random_offset_radius_scale_gp);
extern int background_ship_2_spark_frame_count_random_span_gp SDATA(background_ship_2_spark_frame_count_random_span_gp);
extern int background_ship_2_spark_second_frame_count_base_gp SDATA(background_ship_2_spark_second_frame_count_base_gp);
extern int background_ship_2_spark_third_frame_count_base_gp SDATA(background_ship_2_spark_third_frame_count_base_gp);
extern float background_ship_2_spark_frame_count_variation_fraction_gp
    SDATA(background_ship_2_spark_frame_count_variation_fraction_gp);
extern float background_ship_2_first_spark_fourth_component_range_start_gp
    SDATA(background_ship_2_first_spark_fourth_component_range_start_gp);
extern float background_ship_2_first_spark_fourth_component_range_end_gp
    SDATA(background_ship_2_first_spark_fourth_component_range_end_gp);
extern float background_ship_2_second_spark_fourth_component_range_start_gp
    SDATA(background_ship_2_second_spark_fourth_component_range_start_gp);
extern float background_ship_2_second_spark_fourth_component_range_end_gp
    SDATA(background_ship_2_second_spark_fourth_component_range_end_gp);
extern int background_ship_2_first_spark_color_tween_start_gp SDATA(background_ship_2_first_spark_color_tween_start_gp);
extern int background_ship_2_first_spark_color_tween_end_gp SDATA(background_ship_2_first_spark_color_tween_end_gp);
extern int background_ship_2_second_spark_color_tween_start_gp
    SDATA(background_ship_2_second_spark_color_tween_start_gp);
extern int background_ship_2_second_spark_color_tween_end_gp SDATA(background_ship_2_second_spark_color_tween_end_gp);
/* As spawn_background_ship_1_joint_sparks, for the two engines of the second sort. */
void spawn_background_ship_2_joint_sparks(Moby *moby, void *from) {
    float velocity[4], end_velocity[4], moved[4], random[4], pos[4];
    int i;
    FastVecSub(moved, &moby->pos, from);
    for (i = 0; i < 2; i++) {
        int color, end_color, ticks, second_ticks, third_ticks;
        Particle *flame;
        moby_point_position(moby, i, pos);
        FastVecScale(velocity, moved, background_ship_2_first_spark_position_delta_scale_gp);
        FastVecScale(end_velocity, moved, background_ship_2_second_spark_position_delta_scale_gp);
        random_vector(random, 0.0f, background_ship_2_spark_random_offset_radius_scale_gp * g_frame_time);
        FastVecAdd(end_velocity, end_velocity, random);
        velocity[3] = random_float_between(background_ship_2_first_spark_fourth_component_range_start_gp,
                                           background_ship_2_first_spark_fourth_component_range_end_gp);
        end_velocity[3] = random_float_between(background_ship_2_second_spark_fourth_component_range_start_gp,
                                               background_ship_2_second_spark_fourth_component_range_end_gp);
        color = FastTweenColor(background_ship_2_first_spark_color_tween_start_gp,
                               background_ship_2_first_spark_color_tween_end_gp, random_float_between(0.0f, 1.0f));
        end_color = FastTweenColor(background_ship_2_second_spark_color_tween_start_gp,
                                   background_ship_2_second_spark_color_tween_end_gp, random_float_between(0.0f, 1.0f));
        ticks = truncate_float_to_s32_r(scale_by_frame_scale_sq(
            (float)background_ship_2_spark_frame_count_random_span_gp * random_float_between(0.0f, 1.0f) + 1.0f));
        second_ticks = truncate_float_to_s32_r(
            scale_by_frame_scale_sq((float)background_ship_2_spark_second_frame_count_base_gp *
                                    (random_float_between(-background_ship_2_spark_frame_count_variation_fraction_gp,
                                                          background_ship_2_spark_frame_count_variation_fraction_gp) +
                                     1.0f)));
        third_ticks = truncate_float_to_s32_r(
            scale_by_frame_scale_sq((float)background_ship_2_spark_third_frame_count_base_gp *
                                    (random_float_between(-background_ship_2_spark_frame_count_variation_fraction_gp,
                                                          background_ship_2_spark_frame_count_variation_fraction_gp) +
                                     1.0f)));
        flame = PartType02Spawn(pos, velocity, end_velocity, color, end_color, ticks, second_ticks, third_ticks, -1);
        if (flame != 0)
            flame->draw_range = truncate_float_to_s32_r(8.0f) + 96;
    }
}

extern float background_ship_2_level_10_first_spark_position_delta_scale_gp
    SDATA(background_ship_2_level_10_first_spark_position_delta_scale_gp);
extern float background_ship_2_level_10_second_spark_position_delta_scale_gp
    SDATA(background_ship_2_level_10_second_spark_position_delta_scale_gp);
extern float background_ship_2_level_10_spark_random_offset_radius_scale_gp
    SDATA(background_ship_2_level_10_spark_random_offset_radius_scale_gp);
extern int background_ship_2_level_10_first_spark_color_tween_start_gp
    SDATA(background_ship_2_level_10_first_spark_color_tween_start_gp);
extern int background_ship_2_level_10_first_spark_color_tween_end_gp
    SDATA(background_ship_2_level_10_first_spark_color_tween_end_gp);
extern int background_ship_2_level_10_second_spark_color_tween_start_gp
    SDATA(background_ship_2_level_10_second_spark_color_tween_start_gp);
/* The last colour. The other versions have it at an address of their own that the tools cannot find. */
#if defined(VERSION_PAL_V1)
extern int orxon_ship_last_spark_color_gp SDATA(D_E1_L02_00161FAC);
#elif defined(VERSION_JP)
extern int orxon_ship_last_spark_color_gp SDATA(D_J_L02_001620AC);
#else
extern int orxon_ship_last_spark_color_gp SDATA(background_ship_2_level_10_second_spark_color_tween_end_gp);
#endif

/* As spawn_background_ship_2_joint_sparks, for the smaller ships on Orxon. */
void spawn_background_ship_2_level_10_joint_sparks(Moby *moby, void *from) {
    float velocity[4];
    float end_velocity[4];
    float moved[4];
    float random[4];
    float pos[4];
    int i;
    FastVecSub(moved, &moby->pos, from);
    for (i = 0; i < 2; i++) {
        int color, end_color, ticks, second_ticks, third_ticks;
        Particle *flame;
        moby_point_position(moby, i, pos);
        FastVecScale(velocity, moved, background_ship_2_level_10_first_spark_position_delta_scale_gp);
        FastVecScale(end_velocity, moved, background_ship_2_level_10_second_spark_position_delta_scale_gp);
        random_vector(random, 0.0f, background_ship_2_level_10_spark_random_offset_radius_scale_gp * g_frame_time);
        FastVecAdd(end_velocity, end_velocity, random);
        velocity[3] = random_float_between(background_ship_2_first_spark_fourth_component_range_start_gp,
                                           background_ship_2_first_spark_fourth_component_range_end_gp) /
                      1.5f;
        end_velocity[3] = random_float_between(background_ship_2_second_spark_fourth_component_range_start_gp,
                                               background_ship_2_second_spark_fourth_component_range_end_gp) /
                          1.5f;
        color =
            FastTweenColor(background_ship_2_level_10_first_spark_color_tween_start_gp,
                           background_ship_2_level_10_first_spark_color_tween_end_gp, random_float_between(0.0f, 1.0f));
        end_color = FastTweenColor(background_ship_2_level_10_second_spark_color_tween_start_gp,
                                   orxon_ship_last_spark_color_gp, random_float_between(0.0f, 1.0f));
        ticks = truncate_float_to_s32_r(scale_by_frame_scale_sq(
            (float)background_ship_2_spark_frame_count_random_span_gp * random_float_between(0.0f, 1.0f) + 1.0f));
        second_ticks = truncate_float_to_s32_r(
            scale_by_frame_scale_sq((float)background_ship_2_spark_second_frame_count_base_gp *
                                    (random_float_between(-background_ship_2_spark_frame_count_variation_fraction_gp,
                                                          background_ship_2_spark_frame_count_variation_fraction_gp) +
                                     1.0f)));
        third_ticks = truncate_float_to_s32_r(
            scale_by_frame_scale_sq((float)background_ship_2_spark_third_frame_count_base_gp *
                                    (random_float_between(-background_ship_2_spark_frame_count_variation_fraction_gp,
                                                          background_ship_2_spark_frame_count_variation_fraction_gp) +
                                     1.0f)));
        flame = PartType02Spawn(pos, velocity, end_velocity, color, end_color, ticks, second_ticks, third_ticks, -1);
        if (flame != 0) {
            flame->draw_range = truncate_float_to_s32_r(8.0f) + 96;
        }
    }
}

/* Moby.state of a white flower */
enum WhiteFlowerState { WHITE_FLOWER_STARTS = 0, WHITE_FLOWER_STANDS = 1, WHITE_FLOWER_BREAKS = 2 };

/* A white flower that breaks when it is hit, gives bolts and leaves its stalk behind. */
void white_flower_update(Moby *moby) {
    int is_hit = 0;
    HitMessage *message = MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    switch (moby->state) {
        case WHITE_FLOWER_STARTS:
            moby->state = WHITE_FLOWER_STANDS;
            break;
        case WHITE_FLOWER_STANDS:
            if (message != 0 && message->damage > 0.0f)
                is_hit = 1;
            if (is_hit)
                moby->state = WHITE_FLOWER_BREAKS;
            break;
        case WHITE_FLOWER_BREAKS:
            Moby_PlaySound(0, 0, (int)moby);
            spawn_proximity_gated_bolts(moby);
            spawn_moby_break_fragments(moby, 1821, 1, 1821, 1, 5, 2);
            spawn_moby_from_placement(moby, MOBY_CLASS_WHITE_FLOWER_STALK);
            DeleteMoby(moby);
            break;
    }
}

/* What stops the camera behind the hero while one of these cameras leads it: COLL_* */
#define MOBY_CAMERA_MASK (COLL_BOTH_SIDES | COLL_SKIPS_GROUND | COLL_SKIPS_OPEN)

/* Sets what the camera behind the hero does not go through (COLL_*). */
void set_follow_camera_control_word(int value) {
    Camera *camera = aridia_camera_moby;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraState *state = (FollowCameraState *)camera->state_buf;
        state->collision.mask = value;
    }
}

/* Sets how that camera looks for walls between it and the hero. What is 0 stays off. */
void set_nonzero_follow_camera_parameters(float step_growth, float steps, float probe_scale) {
    Camera *camera = aridia_camera_moby;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraCollision *collision = &((FollowCameraState *)camera->state_buf)->collision;
        if (collision->step_growth != 0.0f) {
            collision->step_growth = step_growth;
        }
        if (collision->steps != 0.0f) {
            collision->steps = steps;
        }
        if (collision->probe_scale != 0.0f) {
            collision->probe_scale = probe_scale;
        }
    }
}

/* Sets the springs of the camera that is held at a pose: for its place, then for its view. */
void pose_camera_set_springs(float pos_damping, float pos_stiffness, float pos_max_speed, float turn_damping,
                             float turn_stiffness, float turn_max_speed) {
    Camera *camera = aridia_camera_moby;
    PoseCameraState *state = (PoseCameraState *)camera->state_buf;
    PoseCameraTurn *turn = &state->turn;
    turn->stiffness = turn_stiffness;
    turn->damping = turn_damping;
    turn->max_speed = turn_max_speed;
    {
        PoseCameraState *same_state = (PoseCameraState *)camera->state_buf;
        same_state->pos_stiffness = pos_stiffness;
        same_state->pos_damping = pos_damping;
        same_state->pos_max_speed = pos_max_speed;
    }
}

#define TARGET_LOOK_NONE 10000.0f
extern TargetLook camera_offset_effect_state_r __asm__("D_L02_00167680");
extern void apply_camera_offset_effect(void);

/* Sets up the search for Swingshot targets.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_002ec308.c, FUN_L02_002fa6d8. */
void initialize_camera_offset_effect_state(void) {
    camera_offset_effect_state_r.camera = 0;
    camera_offset_effect_state_r.target = 0;
    camera_offset_effect_state_r.distance = TARGET_LOOK_NONE;
    camera_offset_effect_state_r.strength = 0;
    camera_offset_effect_state_r.apply = apply_camera_offset_effect;
}

extern float camera_offset_effect_strength;
extern void follow_camera_set_look_height(int, float, float);
extern void update_camera_offset_effect_state(void);

/* Moves the camera of the hero while a target is near. */
void apply_camera_offset_effect(void) {
    if (camera_offset_effect_strength != 0.0f) {
        follow_camera_set_look_height(1, camera_offset_effect_strength * 0.35f + 0.0f, 0.005f);
        register_camera_update_callback(update_camera_offset_effect_state);
    }
}

extern TargetLook camera_offset_effect;
extern float camera_offset_effect_step SDATA(camera_offset_effect_step);
/* Starts the search of a frame over. With no target in the last one the camera goes back a bit. */
void update_camera_offset_effect_state(void) {
    TargetLook *look = &camera_offset_effect;
    look->distance = TARGET_LOOK_NONE;
    if (look->target == 0) {
        float strength = look->strength - camera_offset_effect_step;
        look->strength = strength;
        if (strength < 0.0f) {
            look->strength = 0.0f;
        }
    } else {
        look->target = 0;
    }
    look->camera = 0;
}

extern CameraSystem l02_camera;
extern char pad_globals_base[];
#define RIGHT_STICK_Y (((PadState *)(pad_globals_base + 9312))->analog[1])

/* Each Swingshot target calls this: takes it when it is the nearest one that is above the hero and in front of the
   camera. (It compares its distance from the hero with that of the last one from the camera.) Not while the player
   moves the camera up or down. */
/* FAKEMATCH: a redeclaration with another type can steer how the global is addressed. */
void try_select_camera_offset_effect_moby(Moby *moby) {
    float to_target[4];
    CameraSystem *system = &l02_camera;
    Camera *camera = system->current;
    TargetLook *look;
    float distance;
    float strength;
    float angle;
    if (camera->id == CAMERA_ID_BEHIND_HERO) {
        if (!(0.05f < absolute_float(RIGHT_STICK_Y))) {
            look = &system->target_look;
            FastVecSub(to_target, &moby->pos, hero_pos);
            distance = FastVecLength(to_target);
            if (distance < 22.0f) {
                if (0.0f < distance) {
                    if (distance < look->distance) {
                        if (0.0f < to_target[2]) {
                            angle = DEG(90) - FastArcSin(FastVecDot(camera, to_target) / distance);
                            if (angle < DEG(64)) {
                                FastVecSub(to_target, &moby->pos, &camera->pos);
                                distance = FastVecLength(to_target);
                                if (distance == 0.0f) {
                                    distance = 0.0001f;
                                }
                                angle = DEG(90) - FastArcSin(FastVecDot(camera, to_target) / distance);
                                if (angle < DEG(36)) {
                                    strength = look->strength + camera_offset_effect_step;
                                    system->target_look.camera = camera;
                                    look->distance = distance;
                                    look->target = moby;
                                    look->strength = strength;
                                    if (1.0f < strength) {
                                        look->strength = 1.0f;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

/* Which way a camera looks. */
#define CAMERA_FORWARD_X(camera) (*(f32 *)&(camera)->basis[0])
#define CAMERA_FORWARD_Y(camera) (((f32 *)&(camera)->basis[0])[1])

/* MobyCameraInfo.mode */
enum MobyCameraMode {
    MOBY_CAMERA_UNTIL_INPUT = 1, /* stops when the player moves the camera, and starts again after a while */
    MOBY_CAMERA_UNTIL_INPUT_2 = 2, /* the same, with other times */
    MOBY_CAMERA_SLIDES = 3, /* goes around the hero slowly at first */
    MOBY_CAMERA_ONE_WAY = 4, /* looks along the direction of the camera row, or against it */
    MOBY_CAMERA_LAST_WAY = 5, /* looks the way the player last turned the camera (right stick) */
    MOBY_CAMERA_ON_GROUND_MOBY = 6, /* only while the hero stands on the moby */
    MOBY_CAMERA_COMES_BACK = 7
};

/* CameraInfo of the cameras that turn the one behind the hero to a moby, while the hero is in some place. */
typedef struct MobyCameraInfo {
    f32 turn_speed; /* 0x00 degrees per frame */
    u8 pad04[4];
    s32 sphere; /* 0x08 the hero must be in this place. Only one of the four counts, below 0 is none */
    s32 cuboid; /* 0x0C */
    s32 cylinder; /* 0x10 */
    s32 area_path; /* 0x14 a path used as the outline of an area */
    u8 pad18[8];
    s16 timer; /* 0x20 frames it has been active, -1: its moby is gone */
    u8 is_near_moby; /* 0x22 1: the hero must be near the moby */
    u8 pad23;
    f32 near_distance; /* 0x24 */
    s32 moby; /* 0x28 number of the moby to look at */
    f32 max_up; /* 0x2C only when the camera looks at most so many degrees away from it, 0: any */
    f32 max_side; /* 0x30 */
    f32 distance; /* 0x34 0: the normal one */
    f32 height; /* 0x38 */
    s16 mode; /* 0x3C enum MobyCameraMode */
    s16 stopped_frames; /* 0x3E */
    f32 yaw; /* 0x40 for the modes that look one way */
    s32 group; /* 0x44 look at the first moby left of this group, below 0 for none */
    Moby *target; /* 0x48 */
    f32 offset_scale; /* 0x4C */
    s32 is_off; /* 0x50 something else turned it off in this frame */
} MobyCameraInfo;

/* The row of the level's camera table, as these cameras read it. */
typedef struct MobyCameraDef {
    u8 pad00[24];
    f32 yaw; /* 0x18 */
    MobyCameraInfo *info; /* 0x1C */
} MobyCameraDef;

extern MobyCameraDef *aridia_camera_descriptors MACRO_ADDR;
extern Moby *aridia_camera_follow_override_moby;

/* Is the hero where this camera works?
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/002ec308.c, FUN_L02_002fb648. */
int test_moby_camera_control_activation(Camera *camera) {
    Moby *special = aridia_camera_follow_override_moby;
    MobyCameraInfo *info = aridia_camera_descriptors[camera->def_index].info;
    Moby *target = info->target;
    LevelPath *area;
    int result;

    if (special != 0 && special == target) {
        return 1;
    }
    if (info->mode == MOBY_CAMERA_ON_GROUND_MOBY) {
        return g_hero.ground_moby == target;
    }
    if (info->is_near_moby == 1) {
        return fast_vec_dist(&g_hero.motion.pos, &target->pos) < info->near_distance;
    }
    if (info->cuboid >= 0) {
        result = is_point_in_cuboid(&g_hero.motion.pos, info->cuboid);
        if (result == 0) {
            goto outside;
        }
        return 1;
    }
    if (info->cylinder >= 0) {
        result = is_point_in_cylinder(&g_hero.motion.pos, info->cylinder);
        if (result == 0) {
            goto outside;
        }
        return 1;
    }
    if (info->sphere >= 0) {
        result = is_point_in_sphere(&g_hero.motion.pos, info->sphere);
        if (result == 0) {
            goto outside;
        }
        return 1;
    }
    if (info->area_path < 0) {
        goto outside;
    }
    area = PATH(info->area_path);
    result = point_in_path_xy(&g_hero.motion.pos, area->points, area->count);
    if (result == 0) {
        goto outside;
    }
    return 1;
outside:
    return 0;
}

extern CameraFollow aridia_player_camera_follow;

/* Does the camera look at most `max_side` degrees beside its target, and `max_up` above or below it? 0 is no limit. */
int test_moby_camera_target_angle_limits(Camera *self, float max_side, float max_up) {
    float to_target[4];
    float up_part[4];
    float target_flat[4];
    float view_flat[4];
    MobyCameraInfo *info;
    CameraFollow *follow = &aridia_player_camera_follow;
    CameraSystem *system;
    float target_up;
    float view_up;
    float target_length;
    float view_length;
    float dot;
    float lengths;

    MobyCameraDef *defs = aridia_camera_descriptors;
    Moby *target;

    info = defs[self->def_index].info;
    target = info->target;
    if (max_side == 0.0f && max_up == 0.0f) {
        return 1;
    }
    system = &l02_camera;
    FastVecSub(to_target, &target->pos, &system->current->pos);
    target_up = FastVecDot(to_target, &follow->up_target);
    FastVecScale(up_part, &follow->up_target, target_up);
    FastVecSub(target_flat, to_target, up_part);
    target_length = FastVecLength(target_flat);
    view_up = FastVecDot(system->current, &follow->up_target);
    FastVecScale(up_part, &follow->up_target, view_up);
    FastVecSub(view_flat, system->current, up_part);
    view_length = FastVecLength(view_flat);
    if (max_up != 0.0f) {
        float target_pitch = fast_atan2(target_length, target_up);
        float view_pitch = fast_atan2(view_length, view_up);
        float difference = FastDiffRots(target_pitch, view_pitch);
        if (max_up * DEG_TO_RAD < difference) {
            return 0;
        }
    }
    if (max_side == 0.0f) {
        return 1;
    }
    dot = FastVecDot(target_flat, view_flat);
    lengths = view_length * target_length;
    if (lengths == 0.0f) {
        return 0;
    }
    if (absolute_float(DEG(90) - FastArcSin(dot / lengths)) < max_side * DEG_TO_RAD) {
        return 1;
    }
    return 0;
}

extern PadState g_controller_state;
extern int aridia_moby_groups[];
extern void clear_follow_camera_volume_if_current(Camera *);
extern int try_select_follow_camera_volume(Camera *);

extern void set_follow_camera_angle_blend_from_direction(float, float, float *);
extern void set_follow_camera_angle_blend_from_position(float, float, void *);
extern void follow_camera_set_distance(int, float, float);
extern void follow_camera_no_pull_back(void);
extern void follow_camera_set_height(float, float);
extern void follow_camera_set_look_height(int, float, float);
extern void follow_camera_set_keep_orbit(int);
extern void follow_camera_start_slide(void);
extern void follow_camera_set_lateral_spring(float, float);

/* Turns the camera behind the hero to the moby that this camera is for, or one way, for as long as the hero is in its
   place.
   Adapted from Lombyte's project (GPL-3.0), FUN_L02_002fb9c8. */
void apply_moby_camera_control(Camera *self) {
    MobyCameraInfo *info = aridia_camera_descriptors[self->def_index].info;
    Moby *target;
    unsigned short *member;
    int entry;
    int group_index;
    int hold;
    int wait;
    int restart;
    int full;
    int active;
    int sees_target;
    float speed_scale;
    float view_yaw;
    float yaw;
    float turn;
    float direction[3];

    if (info->is_off != 0) {
        info->timer = 0;
        clear_follow_camera_volume_if_current(self);
        return;
    }
    group_index = info->group;
    if (group_index >= 0) {
        member = (unsigned short *)aridia_moby_groups[group_index];
        if (member == 0) {
            info->timer = -1;
            clear_follow_camera_volume_if_current(self);
            return;
        }
        {
            Moby *first;
            Moby *next;
            Moby *mobys;
            {
                int e = *member;
                mobys = aridia_mobys;
                first = &mobys[e & 0x7FFF];
                entry = e;
            }
            if ((s8)first->state < 0) {
                do {
                    /* the top bit marks the last one of the group */
                    if ((entry << 16) < 0) {
                        info->timer = -1;
                        clear_follow_camera_volume_if_current(self);
                        return;
                    }
                    member++;
                    {
                        int e = *member;
                        mobys = aridia_mobys;
                        next = &mobys[e & 0x7FFF];
                        entry = e;
                    }
                } while ((s8)next->state < 0);
                target = next;
            } else {
                target = first;
            }
        }
    } else {
        target = &aridia_mobys[info->moby];
        if ((s8)target->state < 0) {
            info->timer = -1;
            clear_follow_camera_volume_if_current(self);
            return;
        }
    }
    info->target = target;
    if (info->mode == MOBY_CAMERA_ON_GROUND_MOBY && g_hero.ground_moby != target) {
        info->timer = 0;
        clear_follow_camera_volume_if_current(self);
        return;
    }
    if (try_select_follow_camera_volume(self) <= 0) {
        info->timer = 0;
        return;
    }
    if (test_moby_camera_control_activation(self) == 0) {
        info->timer = 0;
        clear_follow_camera_volume_if_current(self);
        return;
    }
    if (info->mode == MOBY_CAMERA_LAST_WAY) {
        view_yaw = fast_atan2(CAMERA_FORWARD_X(aridia_camera_moby), CAMERA_FORWARD_Y(aridia_camera_moby));
        if (info->timer < 2)
            info->yaw = aridia_camera_descriptors[self->def_index].yaw;
        else if (absolute_float(g_controller_state.analog[0]) >= 0.3f ||
                 absolute_float(g_controller_state.analog[1]) >= 0.3f)
            info->yaw = view_yaw;
        yaw = info->yaw;
        /* BUG: the result is not used; MOBY_CAMERA_ONE_WAY below keeps it. */
        if (FastDiffRots(yaw, view_yaw) > DEG(90))
            FastAddRots(yaw, DEG(180));
    }
    if (info->mode == MOBY_CAMERA_ONE_WAY) {
        yaw = aridia_camera_descriptors[self->def_index].yaw;
        view_yaw = fast_atan2(CAMERA_FORWARD_X(aridia_camera_moby), CAMERA_FORWARD_Y(aridia_camera_moby));
        if (FastDiffRots(yaw, view_yaw) > DEG(90))
            yaw = FastAddRots(yaw, DEG(180));
        info->yaw = yaw;
    }
    active = 1;
    speed_scale = 1.0f;
    info->timer += 1;
    if (info->mode == MOBY_CAMERA_UNTIL_INPUT) {
        hold = scale_ticks(300);
        wait = scale_ticks(400);
        restart = scale_ticks(560);
        full = scale_ticks(200);
    } else {
        hold = scale_ticks(300);
        wait = scale_ticks(350);
        restart = scale_ticks(400);
        full = scale_ticks(200);
    }
    if (info->mode == MOBY_CAMERA_COMES_BACK) {
        if (g_controller_state.analog[0] != 0.0f)
            info->timer = hold;
        wait = info->timer;
        if (wait >= hold) {
            active = 0;
            info->stopped_frames += 1;
            if (hold + scale_ticks(30) < wait) {
                speed_scale = 0.1f;
                active = 1;
            }
        }
        if (info->timer >= restart) {
            active = 1;
            info->stopped_frames = 0;
            info->timer = 1;
        }
        if (full < info->timer && info->timer < hold) {
            info->stopped_frames = hold;
            info->timer = full;
        }
    } else if ((unsigned short)(info->mode - MOBY_CAMERA_UNTIL_INPUT) < 2) {
        set_follow_camera_control_word(MOBY_CAMERA_MASK);
        set_nonzero_follow_camera_parameters(1.0f, 12.0f, 0.11f);
        if (g_controller_state.analog[0] != 0.0f || g_controller_state.analog[1] != 0.0f)
            info->timer = hold;
        if (info->timer >= hold) {
            int waited = (unsigned short)info->stopped_frames + 1;
            info->stopped_frames = waited;
            if ((short)waited >= wait) {
                if (test_moby_camera_target_angle_limits(self, 30.0f, 0.0f) != 0)
                    info->timer = restart;
                else
                    active = 0;
            } else {
                active = 0;
            }
        }
        if (info->timer >= restart) {
            active = 1;
            info->stopped_frames = 0;
            info->timer = 1;
        }
        if (full < info->timer && info->timer < hold) {
            info->stopped_frames = hold;
            info->timer = full;
        }
    } else if (full < info->timer) {
        info->timer = full;
    }
    sees_target = 0;
    turn = info->turn_speed * speed_scale * DEG_TO_RAD * ((float)info->timer / IntToFloat(full));
    if (active) {
        if (test_moby_camera_target_angle_limits(self, info->max_side, info->max_up) != 0) {
            sees_target = 1;
            if ((unsigned short)(info->mode - MOBY_CAMERA_ONE_WAY) < 2) {
                direction[0] = FastCos(info->yaw);
                direction[1] = FastSin(info->yaw);
                direction[2] = 0.0f;
                set_follow_camera_angle_blend_from_direction(turn, 0.0f, direction);
            } else if (info->mode == MOBY_CAMERA_SLIDES) {
                float speed;
                if (info->timer < scale_ticks(90))
                    speed = (turn - 0.0f) * ((float)info->timer / IntToFloat(scale_ticks(90))) + 0.0f;
                else
                    speed = turn;
                set_follow_camera_angle_blend_from_position(speed, 0.0f, &target->pos);
            } else {
                set_follow_camera_angle_blend_from_position(turn, 0.0f, &target->pos);
            }
        }
    }
    if (info->distance != 0.0f) {
        follow_camera_set_distance(0, info->distance, 0.003f);
        follow_camera_no_pull_back();
    }
    if (info->height != 0.0f)
        follow_camera_set_height(info->height, 0.003f);
    if (info->offset_scale != 0.0f)
        follow_camera_set_look_height(0, info->offset_scale, 0.005f);
    if (info->mode == MOBY_CAMERA_SLIDES) {
        float yaw;
        follow_camera_set_keep_orbit(0);
        follow_camera_no_pull_back();
        follow_camera_start_slide();
        follow_camera_set_lateral_spring(0.01f, 0.2f);
        if (info->timer >= scale_ticks(120))
            yaw = 0.03f;
        else
            yaw = ((float)info->timer / IntToFloat(scale_ticks(120))) * 0.02f + 0.01f;
        follow_camera_set_lateral_spring(yaw, 0.2f);
    }
    if ((unsigned short)(info->mode - MOBY_CAMERA_ONE_WAY) < 2) {
        follow_camera_set_keep_orbit(0);
        follow_camera_no_pull_back();
        follow_camera_start_slide();
        follow_camera_set_lateral_spring(0.02f, 0.2f);
        follow_camera_set_distance(0, 5.84f, 0.003f);
        if (info->mode == MOBY_CAMERA_ONE_WAY) {
            float view_yaw;
            FastVecSub(direction, &target->pos, &g_hero.motion.pos);
            view_yaw = fast_atan2(direction[0], direction[1]);
            if (sees_target && FastDiffRots(view_yaw, info->yaw) > DEG(110)) {
                if (info->distance != 0.0f)
                    follow_camera_set_distance(0, info->distance + 3.36f, 0.003f);
                else
                    follow_camera_set_distance(0, 8.0f, 0.003f);
            }
        }
        set_follow_camera_control_word(MOBY_CAMERA_MASK);
    }
}

/* CameraType.check of these cameras. They only change the camera behind the hero and never take over from it. */
int update_moby_camera_control(Camera *camera) {
    MobyCameraInfo *info = aridia_camera_descriptors[camera->def_index].info;
    if (aridia_camera_moby->id == CAMERA_ID_BEHIND_HERO && info->timer >= 0)
        apply_moby_camera_control(camera);
    info->is_off = 0;
    return CAMERA_CHECK_RULE_DECIDES;
}
