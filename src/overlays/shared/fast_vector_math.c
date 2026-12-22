/* Small functions for vectors, angles and matrices that only the level programs have; those that the main program
   has too are in src/game/math/fastfunc.c. Then the set-up of the pictures in the memory of the GS. a, b and c are
   the vectors that a function gets, in this order, x its number. Unless a comment says so, w is not looked at.
   Starts at 0x001FEF78 (was fastfunc_001FEF78.c). */
#include "common.h"
#include "include_asm.h"
#include "core/gs/def_disp_env.h"
#include "core/gs/def_draw_env.h"
#include "asm_functions/executable.h"
#include "data/executable.h"
#include "game/math/fastfunc.h"
#include "structs/gs.h"
#include "structs/gs_packet.h"
#include "structs/fs_aa.h"

/* The assembly here was written by hand, for the FPU or the VU0. INCLUDE_ASM marks parts of the function above it,
   which the split of the program counts as functions of their own. */

/* fast_dec_byte_timer: counts a timer of one byte down: returns 1 when it was 0, 2 when it gets there now, else 0. */
ASM_FUNC("asm/overlays", func_L00_001FEF78);

/* countdown_loop_tail: waits for about n turns, as spin_wait does. Nothing calls it. */
ASM_FUNC("asm/overlays", func_L00_001FEFE0);

/* copy_memory_by_alignment: copies n bytes from b to a: 16 or 4 bytes at a time when both places and n are multiples of
   that, else byte by byte. BUG: with n 0 it does not stop. */
ASM_FUNC("asm/overlays", func_L00_001FF040);

/* Two parts of that function: the loops for 4 and for 16 bytes. */
INCLUDE_ASM("asm/overlays", func_L00_001FF088);
INCLUDE_ASM("asm/overlays", func_L00_001FF0B0);

/* Sets x, y and z to 0. */
void clear_twelve_bytes(s64 *v) {
    v[0] = 0;
    __asm__ volatile("nop");
    ((s32 *)v)[2] = 0;
}

/* add_vectors: b += c. It does not use a: the result goes to the second vector, whose w stays. */
ASM_FUNC("asm/overlays", func_L00_001FF240);

/* vec3_sub_in_place_second_arg: b -= c. It does not use a either. */
ASM_FUNC("asm/overlays", func_L00_001FF270);

/* scale_vector_xyz_in_place: b *= x. The same here: a is not used. */
ASM_FUNC("asm/overlays", func_L00_001FF2C8);

/* vec_mul_components: a = b * c, each part for itself. */
ASM_FUNC("asm/overlays", func_L00_001FF2F8);

/* divide_vector_xyz: a = b / x. */
ASM_FUNC("asm/overlays", func_L00_001FF328);

/* lensq_cc2e8: the square of the length. */
ASM_FUNC("asm/overlays", func_L00_001FF3E0);

/* bspheres_overlap: 1 when two balls overlap (w is the radius): the square of the distance is less than that of
   the sum of the radii. Else 0, from the end of another function. */
ASM_FUNC("asm/overlays", func_L00_001FF468);

/* vec_scale_to_length: a = b, made x long. A vector without a length stays 0. */
ASM_FUNC("asm/overlays", func_L00_001FF4B0);

/* The rest of that function: the vector has no length. */
INCLUDE_ASM("asm/overlays", func_L00_001FF4F0);

/* vec_set_length_xy: the same for x and y only, without a look at z. */
ASM_FUNC("asm/overlays", func_L00_001FF500);

/* Its rest for a vector without a length. */
INCLUDE_ASM("asm/overlays", func_L00_001FF538);

/* clamp_vec_length: a = b, made no longer than x. Returns 1 when it was longer; else 0, and a is not written. */
ASM_FUNC("asm/overlays", func_L00_001FF548);

/* clamp_vec_length_xy: the same for the length in x and y. */
ASM_FUNC("asm/overlays", func_L00_001FF5B0);

/* reflect_vector: a = b as it bounces off a surface with the normal c. When b already goes away from the surface,
   a = b. */
ASM_FUNC("asm/overlays", func_L00_001FF610);

/* The rest of that function: b goes away. */
INCLUDE_ASM("asm/overlays", func_L00_001FF670);

/* pack_vector_s16: a vector * x as four whole numbers of 16 bits in one register; too large ones become the largest. */
ASM_FUNC("asm/overlays", func_L00_001FF718);

/* fast_atan2: the angle of (x, y), as fast_arc_tan of the main program gives it. */
ASM_FUNC("asm/overlays", func_L00_001FF860);

/* The rest of that function: 0 for a vector without a length. */
INCLUDE_ASM("asm/overlays", func_L00_001FF968);

/* fast_euler_to_matrix: a = the turn by the three angles b: around z, then y, then x. An angle of 0 costs no time. */
ASM_FUNC("asm/overlays", func_L00_001FFA40);

/* Its part that works out the sine and the cosine. */
INCLUDE_ASM("asm/overlays", func_L00_001FFB78);

/* matrix4_scale: a = b * x, all 16 numbers. */
ASM_FUNC("asm/overlays", func_L00_001FFCF8);

/* matrix4_add: a = b + c, all 16 numbers. */
ASM_FUNC("asm/overlays", func_L00_001FFDD0);

/* build_axis_rotation_quaternion: a = the turn by an angle around one axis (0 x, 1 y, 2 z), as a quaternion. */
ASM_FUNC("asm/overlays", func_L00_001FFED8);

/* split_float_fraction: writes the whole part of x to a, and returns the rest. */
ASM_FUNC("asm/overlays", func_L00_002001D8);

/* fast_fmod: x modulo y. */
ASM_FUNC("asm/overlays", func_L00_00200210);

/* FastBSphereCheck: whether a ball (w is the radius) can be seen: -1 when it is off the screen or further than x, 0
   when it is seen but what is in it may have to be cut off, else 1. */
ASM_FUNC("asm/overlays", func_L00_00200290);

/* bitmap_run_length_encode: packs a row of bits, in the order that a table gives, as the lengths of its runs. Returns
   how many bytes that is, or -1 when they do not fit. The level's copy of save_map_coverage calls it. */
ASM_FUNC("asm/overlays", func_L00_002003C8);

/* Turns an angle towards another one, the short way and by no more than STEP. */
float step_rotation_toward_target(float angle, float target, float step) {
    float left = FastSubRots(target, angle);
    if (!(left > 0.0f)) {
        step = -step;
    }
    if (step > absolute_float(left)) {
        step = absolute_float(left);
    } else if (step < -absolute_float(left)) {
        step = -absolute_float(left);
    }
    return FastAddRots(angle, step);
}

typedef unsigned int Quad128 __attribute__((mode(TI)));

extern DisplayBuffers fs_aa_buffer;
extern void *active_fs_aa_buffer MACRO_ADDR;
extern int display_buffer_address MACRO_ADDR;
extern int draw_buffer_address MACRO_ADDR;
extern int depth_buffer_address MACRO_ADDR;

extern char second_clear_packet[];

#define FA ((DisplayBuffers *)active_fs_aa_buffer)

/* A copy of SetupFS_AA_buffer (src/game/render/framebuf.c) in the level programs: sets the sizes of the pictures in the
   memory of the GS, and makes the packets that the frames send. */
void setup_fs_aa_buffer_level(int display_width, int display_height, int storage_width, int storage_height,
                              int display_offset_x, int display_offset_y) {
    unsigned long *q;

    active_fs_aa_buffer = &fs_aa_buffer;
    fs_aa_buffer.display_width = display_width;
    fs_aa_buffer.display_height = display_height;
    fs_aa_buffer.storage_width = storage_width;
    fs_aa_buffer.storage_height = storage_height;
    fs_aa_buffer.display_offset_x = display_offset_x;
    fs_aa_buffer.display_offset_y = display_offset_y;
    fs_aa_buffer.unk_170 = 0;
    fs_aa_buffer.storage_pixels = 0;
    fs_aa_buffer.draw_pixels = 0;
    fs_aa_buffer.target_pixels = 0;
    fs_aa_buffer.depth_pixels = GS_PIXELS_Z24;
    fs_aa_buffer.storage_page = display_buffer_address >> 13;
    fs_aa_buffer.draw_page = draw_buffer_address >> 13;
    fs_aa_buffer.depth_page = depth_buffer_address >> 13;
    sceGsDefDispEnv(&fs_aa_buffer, 0, storage_width, storage_height, display_offset_x, display_offset_y);
    FA->dispfb.FBP = fs_aa_buffer.storage_page;
    sce_gs_set_def_draw_env(&FA->draw_frame, fs_aa_buffer.draw_pixels, fs_aa_buffer.display_width,
                            fs_aa_buffer.display_height, 3, fs_aa_buffer.depth_pixels);
    FA->draw_frame.FBP = fs_aa_buffer.draw_page;
    *(unsigned long *)&FA->draw_registers[1] =
        (long)fs_aa_buffer.depth_page | ((unsigned long)(fs_aa_buffer.depth_pixels & 0xF) << 24);
    *(Quad128 *)&FA->draw_tag = 0;
    FA->draw_tag.NLOOP = 8;
    FA->draw_tag.EOP = 1;
    FA->draw_tag.NREG = 1;
    FA->draw_tag.REGS0 = GIF_REGS_AD;
    sce_gs_set_def_draw_env(&FA->storage_frame, fs_aa_buffer.storage_pixels, fs_aa_buffer.storage_width,
                            fs_aa_buffer.storage_height, 0, 0);
    FA->storage_frame.FBP = fs_aa_buffer.storage_page;
    *(unsigned long *)&FA->storage_registers[1] = GS_DEPTH_NOT_WRITTEN;
    *(Quad128 *)&FA->storage_tag = 0;
    FA->storage_tag.NLOOP = 8;
    FA->storage_tag.EOP = 1;
    FA->storage_tag.NREG = 1;
    FA->storage_tag.REGS0 = GIF_REGS_AD;

    /* Draws the picture that was drawn into the one that is shown, in strips, with the size of the latter. A line
       at the left edge follows. */
    q = (unsigned long *)fs_aa_transfer_packet;
    q[0] = GIF_AD_PRIM(4, GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_UV);
    q[1] = GIF_REGS_AD4;
    q[2] = GS_DEPTH_ALWAYS;
    q[3] = GS_REG_TEST;
    q[4] = GS_CLAMP_EDGE;
    q[5] = GS_REG_CLAMP;
    q[6] = GS_TEX1_SMOOTH_ONE_LEVEL;
    q[7] = GS_REG_TEX1;
    q[8] = DRAWN_PICTURE_TEX0;
    q[9] = GS_REG_TEX0;
    q[10] = GIF_REGLIST_END_TIMES(4, STRIPS);
    q[11] = GS_REGS_TEXTURED_CORNERS;
    {
        unsigned long *p;
        int i;
        for (i = 0, p = q + 12; i < STRIPS; i++) {
            *p++ = i * FA->display_width;
            *p++ = (i * FA->storage_width + (GS_CENTRE - FA->storage_width * 8)) |
                   ((long)(GS_CENTRE - 8 - FA->storage_height * 8) << 16);
            *p++ = (i + 1) * FA->display_width | ((long)FA->display_height << 20);
            *p++ = ((i + 1) * FA->storage_width + (GS_CENTRE - FA->storage_width * 8)) |
                   ((long)(FA->storage_height * 8 + GS_CENTRE - 8) << 16);
        }
    }
    q[76] = GIF_REGLIST_END(4);
    q[77] = GS_REGS_FLAT;
    q[78] = GS_PRIM_LINE | GS_PRIM_ANTIALIAS | GS_PRIM_UV;
    q[79] = 0x80000000UL;
    q[80] = (STRIPS_LEFT - 8) | ((long)(GS_CENTRE - 8 - FA->storage_height * 8) << 16);
    q[81] = (STRIPS_LEFT - 8) | ((long)(FA->storage_height * 8 + GS_CENTRE - 8) << 16);

    /* The same with strips of a fixed width, 512 in all, as high as the picture that is shown. */
    q = (unsigned long *)fs_aa_resample_packet;
    q[0] = GIF_AD_PRIM(3, GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_UV);
    q[1] = GIF_REGS_AD3;
    q[2] = GS_DEPTH_ALWAYS;
    q[3] = GS_REG_TEST;
    q[4] = GS_TEX1_SMOOTH_ONE_LEVEL;
    q[5] = GS_REG_TEX1;
    q[6] = DRAWN_PICTURE_TEX0;
    q[7] = GS_REG_TEX0;
    q[8] = GIF_REGLIST_END_TIMES(4, STRIPS);
    q[9] = GS_REGS_TEXTURED_CORNERS;
    {
        unsigned long *p = q + 10;
        int i;
        for (i = 0; i < STRIPS; i++) {
            *p++ = i * FA->display_width;
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8) | ((long)(GS_CENTRE - 8 - FA->storage_height * 8) << 16);
            *p++ = (i + 1) * FA->display_width | (416 << 20);
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8 + STRIP_WIDTH) |
                   ((long)(FA->storage_height * 8 + GS_CENTRE - 8) << 16);
        }
    }

    /* The same with strips of a fixed width, as high as the picture that was drawn. */
    q = (unsigned long *)fs_aa_draw_packet;
    q[0] = GIF_AD_PRIM(4, GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_UV);
    q[1] = GIF_REGS_AD4;
    q[2] = GS_DEPTH_ALWAYS;
    q[3] = GS_REG_TEST;
    q[4] = GS_CLAMP_EDGE;
    q[5] = GS_REG_CLAMP;
    q[6] = GS_TEX1_SMOOTH_ONE_LEVEL;
    q[7] = GS_REG_TEX1;
    q[8] = DRAWN_PICTURE_TEX0;
    q[9] = GS_REG_TEX0;
    q[10] = GIF_REGLIST_END_TIMES(4, STRIPS);
    q[11] = GS_REGS_TEXTURED_CORNERS;
    {
        unsigned long *p = q + 12;
        int i;
        for (i = 0; i < STRIPS; i++) {
            *p++ = i * STRIP_WIDTH;
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT) | ((long)(GS_CENTRE - FA->display_height * 8) << 16);
            *p++ = (i * STRIP_WIDTH + STRIP_WIDTH) | ((long)FA->display_height << 20);
            *p++ =
                (i * STRIP_WIDTH + STRIPS_LEFT + STRIP_WIDTH) | ((long)(FA->display_height * 8 + GS_CENTRE - 16) << 16);
        }
    }

    /* Clears the picture that is drawn. */
    q = (unsigned long *)fs_aa_clear_packet;
    q[0] = GIF_AD(1);
    q[1] = GIF_REGS_AD;
    q[2] = GS_DEPTH_ALWAYS;
    q[3] = GS_REG_TEST;
    q[4] = GIF_REGLIST_END(2);
    q[5] = GS_REGS_COLOUR;
    q[6] = GS_PRIM_SPRITE | GS_PRIM_UV;
    q[7] = 0x80008000UL;
    q[8] = GIF_REGLIST_END_TIMES(2, STRIPS);
    q[9] = GS_REGS_CORNERS;
    {
        unsigned long *p = q + 10;
        int i;
        for (i = 0; i < STRIPS; i++) {
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8) | ((long)(GS_CENTRE - 8 - FA->display_height * 8) << 16);
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8 + STRIP_WIDTH) |
                   ((long)(FA->display_height * 8 + GS_CENTRE - 8) << 16);
        }
    }

    /* The strips of two more packets that clear: this one for the picture that is drawn, */
    q = (unsigned long *)first_clear_packet;
    {
        unsigned long *p = q + 8;
        int i;
        for (i = 0; i < STRIPS; i++) {
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8) | ((long)(GS_CENTRE - 8 - FA->display_height * 8) << 16);
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8 + STRIP_WIDTH) |
                   ((long)(FA->display_height * 8 + GS_CENTRE - 8) << 16);
        }
    }

    /* and this one for the picture that is shown. */
    q = (unsigned long *)second_clear_packet;
    {
        unsigned long *p = q + 8;
        int i;
        for (i = 0; i < STRIPS; i++) {
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8) | ((long)(GS_CENTRE - 8 - FA->storage_height * 8) << 16);
            *p++ = (i * STRIP_WIDTH + STRIPS_LEFT - 8 + STRIP_WIDTH) |
                   ((long)(FA->storage_height * 8 + GS_CENTRE - 8) << 16);
        }
    }
}

/* The rest of that function, in two parts. */
INCLUDE_ASM("asm/overlays", func_L00_0020079C);
INCLUDE_ASM("asm/overlays", func_L00_002007A0);
