/*
 * Small functions for numbers and vectors: scaling for the length of a frame, timers, trigonometry, vectors and
 * colours. Most are assembly for the FPU or the VU0. See "Frames and time" in docs/game/gameplay.md for the first
 * of them.
 *
 * fastfunc.cpp in the original source; text 0x1F9810-0x1FAA28. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"

/* All of the assembly here was written by hand: the compiler would use other registers and no empty instructions. The
   first seven multiply with a number for how long this frame is (the game runs with 50 or 60 pictures a second, and
   with half of that). */

LINKER_REMNANT("asm/remnants/text", func_001F9810);

/* scale_by_frame_scale: x for this frame: for things that are given for each frame at 60 frames a second. */
ASM_FUNC("asm/handwritten/text", func_001F9840);

/* scale_ticks: x * frame_scale, rounded: x at 60 frames a second, 1.2 times x at 50. The timers count one down in each
   frame, so at 50 a time that is set with it lasts 1.44 times as long. On a count of frames it gives 1/60 seconds. */
ASM_FUNC("asm/handwritten/text", func_001F9850);

/* scale_by_frame_scale_sq: x * g_frame_scale_sq, for an acceleration. */
ASM_FUNC("asm/handwritten/text", func_001F9878);

/* scale_ticks_by_frame_scale_sq: the same as scale_ticks for the square. */
ASM_FUNC("asm/handwritten/text", func_001F9888);

/* multiply_global_scale: x * inv_frame_scale. */
ASM_FUNC("asm/handwritten/text", func_001F98B0);

/* scale_game_frame_count: the same as scale_ticks for inv_frame_scale. */
ASM_FUNC("asm/handwritten/text", func_001F98C0);

/* scale_by_frame_time: x for each second, for this frame. */
ASM_FUNC("asm/handwritten/text", func_001F98E8);

/* multiply_global_factor_ed70: x * the square of that. */
ASM_FUNC("asm/handwritten/text", func_001F98F8);

/* fast_dec_timer: counts a timer (int) down: returns 1 when it was 0, 2 when it gets there now, else 0. */
ASM_FUNC("asm/handwritten/text", func_001F9908);

/* FastDecTimer: the same for a timer of 16 bits. */
ASM_FUNC("asm/handwritten/text", func_001F9938);

/* log2dim: the number of the highest bit of x. */
ASM_FUNC("asm/handwritten/text", func_001F9968);

/* raise_kernel_trap: stops the program, for a debugger. */
ASM_FUNC("asm/handwritten/text", func_001F9978);

/* spin_wait: waits for about n turns. */
ASM_FUNC("asm/handwritten/text", func_001F9988);

/* FastMemSet: fills memory with a word. */
ASM_FUNC("asm/handwritten/text", func_001F99B0);

/* FastMemZero16: fills memory with 0, 16 bytes at a time. */
ASM_FUNC("asm/handwritten/text", func_001F99D8);

/* copy_memory_aligned: copies blocks of 64 bytes. */
ASM_FUNC("asm/handwritten/text", func_001F9A00);

/* FastMemCopy: copies 16 bytes at a time. */
ASM_FUNC("asm/handwritten/text", func_001F9A98);

/* fast_mem_or16: ORs 16 bytes at a time into memory. */
ASM_FUNC("asm/handwritten/text", func_001F9AC0);

/* write_dma_channel: starts a copy from the scratchpad to the memory (DMA channel 8). */
ASM_FUNC("asm/handwritten/text", func_001F9AF0);

/* is_vector_outside_clip: whether a point is outside of what the VU0 clips to. */
ASM_FUNC("asm/handwritten/text", func_001F9B20);

LINKER_REMNANT("asm/remnants/text", func_001F9B48);

/* square_root: the square root. */
ASM_FUNC("asm/handwritten/text", func_001F9B50);

/* absolute_int: x without its sign (assumed: all callers give one number and use it that way). */
ASM_FUNC("asm/handwritten/text", func_001F9B70);

/* x without its sign. */
float absolute_float(float x) {
    return __builtin_fabsf(x);
}

/* The larger of two. */
float max_float(float a, float b) {
    return b > a ? b : a;
}

/* The smaller of two. */
float min_float(float a, float b) {
    return b < a ? b : a;
}

/* min3_int: the smallest of three. */
ASM_FUNC("asm/handwritten/text", func_001F9BA0);

/* clamp_float: x between a lower and an upper limit. */
ASM_FUNC("asm/handwritten/text", func_001F9BB0);

/* clear_u64_value: sets 16 bytes to 0. An assignment in C makes one more instruction. */
ASM_FUNC("asm/handwritten/text", func_001F9BC0);

/* set_vector_unit_z: sets a vector to (0, 0, 1). */
ASM_FUNC("asm/handwritten/text", func_001F9BC8);

/* FastVecAdd: a = b + c. */
ASM_FUNC("asm/handwritten/text", func_001F9BD8);

/* FastVecSub: a = b - c. */
ASM_FUNC("asm/handwritten/text", func_001F9BF0);

/* lerp_vector: a point between two others. */
ASM_FUNC("asm/handwritten/text", func_001F9C08);

/* FastVecScale: a = b * x. */
ASM_FUNC("asm/handwritten/text", func_001F9C30);

/* scale_vector: the same, w too. */
ASM_FUNC("asm/handwritten/text", func_001F9C48);

/* multiply_vector_components: a = b * c, each part for itself. */
ASM_FUNC("asm/handwritten/text", func_001F9C60);

/* FastVecDot: the dot product. */
ASM_FUNC("asm/handwritten/text", func_001F9C78);

/* FastVecCross: the cross product. */
ASM_FUNC("asm/handwritten/text", func_001F9CA0);

/* FastVecLength: the length of a vector. */
ASM_FUNC("asm/handwritten/text", func_001F9CB8);

/* vector_length_xy: the length of a vector seen from above. */
ASM_FUNC("asm/handwritten/text", func_001F9CE8);

/* fast_vec_dist: how far two points are from each other. */
ASM_FUNC("asm/handwritten/text", func_001F9D10);

/* vec_distance_xy: the same seen from above. */
ASM_FUNC("asm/handwritten/text", func_001F9D48);

/* spheres_intersect: whether two spheres (w is the radius) touch. */
ASM_FUNC("asm/handwritten/text", func_001F9D78);

/* fast_vec_normalize: makes a vector x long. */
ASM_FUNC("asm/handwritten/text", func_001F9DC0);

/* set_vector_length_xy: makes a vector x long seen from above. */
ASM_FUNC("asm/handwritten/text", func_001F9E10);

/* clamp_vector_length: makes a vector no longer than x. */
ASM_FUNC("asm/handwritten/text", func_001F9E58);

/* transform_vector_by_basis: turns a vector with a matrix. */
ASM_FUNC("asm/handwritten/text", func_001F9EC0);

/* transform_vector: turns and moves a point with a matrix. */
ASM_FUNC("asm/handwritten/text", func_001F9EE8);

/* FastVectorFromPackedChars: makes a vector of three bytes with a sign. */
ASM_FUNC("asm/handwritten/text", func_001F9F18);

/* FastVectorToPackedChars: and the other way round. */
ASM_FUNC("asm/handwritten/text", func_001F9F30);

/* FastCountChars: the length of a string. */
ASM_FUNC("asm/handwritten/text", func_001F9F60);

/* FastCos: the cosine. */
ASM_FUNC("asm/handwritten/text", func_001F9F90);

/* FastSin: the sine. */
ASM_FUNC("asm/handwritten/text", func_001F9FA8);

/* FastArcSin: the arc sine. */
ASM_FUNC("asm/handwritten/text", func_001F9FC0);

/* fast_arc_tan: the angle of (x, y). */
ASM_FUNC("asm/handwritten/text", func_001FA058);

/* set_identity_rotation_rows: the rotation that changes nothing. */
ASM_FUNC("asm/handwritten/text", func_001FA168);

/* set_identity_matrix: the matrix that changes nothing. */
ASM_FUNC("asm/handwritten/text", func_001FA190);

/* set_scale_matrix: a matrix that makes larger. */
ASM_FUNC("asm/handwritten/text", func_001FA1C0);

/* euler_rotation_basis: a rotation from three angles. */
ASM_FUNC("asm/handwritten/text", func_001FA1F8);

/* euler_to_matrix: a matrix from three angles. */
ASM_FUNC("asm/handwritten/text", func_001FA218);

/* euler_to_matrix_ee: the same without the VU0. */
ASM_FUNC("asm/handwritten/text", func_001FA238);

/* copy_matrix_rotation: copies the rotation of a matrix. */
ASM_FUNC("asm/handwritten/text", func_001FA460);

/* copy_matrix3x4: copies the rows of a matrix but the last. By hand: the first row goes through $1, which the compiler
   never uses. */
ASM_FUNC("asm/handwritten/text", func_001FA480);

/* matrix_from_basis_rows: a matrix from its three axes. */
ASM_FUNC("asm/handwritten/text", func_001FA4A0);

/* multiply_matrix3x3: multiplies two rotations. */
ASM_FUNC("asm/handwritten/text", func_001FA4F0);

/* multiply_matrix: multiplies two matrices. */
ASM_FUNC("asm/handwritten/text", func_001FA540);

/* multiply_quaternions: multiplies two quaternions. */
ASM_FUNC("asm/handwritten/text", func_001FA588);

/* quaternion_nlerp: a quaternion between two others. */
ASM_FUNC("asm/handwritten/text", func_001FA5C8);

/* quaternion_to_rotation_basis: a rotation from a quaternion. */
ASM_FUNC("asm/handwritten/text", func_001FA648);

/* quaternion_to_matrix: a matrix from a quaternion. */
ASM_FUNC("asm/handwritten/text", func_001FA6C0);

/* FastAddRots: the sum of two angles, from -PI to PI. */
ASM_FUNC("asm/handwritten/text", func_001FA748);

/* FastSubRots: the difference of two angles, from -PI to PI. */
ASM_FUNC("asm/handwritten/text", func_001FA790);

/* FastNormalizeAngle: an angle, from -PI to PI. */
ASM_FUNC("asm/handwritten/text", func_001FA7D8);

/* FastDiffRots: how far two angles are from each other, without a sign. */
ASM_FUNC("asm/handwritten/text", func_001FA850);

/* A whole number as a float. */
float IntToFloat(int x) {
    return (float)x;
}

/* truncate_float_to_s32: a float without what is behind the point. */
ASM_FUNC("asm/handwritten/text", func_001FA898);

/* FastTweenColor: a colour between two others. */
ASM_FUNC("asm/handwritten/text", func_001FA8A8);

/* fast_bsphere_check: whether a sphere is on the screen. */
ASM_FUNC("asm/handwritten/text", func_001FA8F0);

/* bsphere_check_alpha: the same, and how much of it the distance leaves. */
ASM_FUNC("asm/handwritten/text", func_001FA9E8);
