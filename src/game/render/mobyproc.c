/*
 * The part of the moby code that has to be fast, in assembly for the VU0 and the scratchpad: which mobys are
 * updated, the grid that finds them by place, their poses, and the packets that draw them. The C around it is in
 * moby/mobyfunc.c and moby/mobyutil.c. See docs/game/mobys.md.
 *
 * mobyproc.cpp in the original source; text 0x20E6B8-0x213A78. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"

/* build_resident_visibility_list: walks all mobys and makes the list of those that are near enough to be updated,
   linked through Moby.next. Returns the first. */
ASM_FUNC("asm/handwritten/text", func_0020E6B8);

/* No name: nothing in the C calls it. */
ASM_FUNC("asm/handwritten/text", func_0020E838);

/* moby_grid_free_slots: takes a moby out of the grid. */
ASM_FUNC("asm/handwritten/text", func_0020E990);

/* moby_grid_alloc_slots: puts a moby into the grid. */
ASM_FUNC("asm/handwritten/text", func_0020E9F0);

/* update_moby_grids: the cells of the grid a moby is in, after it moved. DeleteMoby takes a moby out of all. */
ASM_FUNC("asm/handwritten/text", func_0020EA70);

/* refresh_moby_spatial_bounds: after the update of a moby: its matrix, its bounding sphere and its place in the
   grid. */
ASM_FUNC("asm/handwritten/text", func_0020ED48);

/* refresh_moby_spatial_bounds_from_basis: the same with a matrix that is given (assumed from the name). */
ASM_FUNC("asm/handwritten/text", func_0020EEE8);

/* evaluate_moby_anim_pose: works out the pose of a moby from its frames, on VU0. */
ASM_FUNC("asm/handwritten/text", func_0020EF30);

/* capture_moby_blend_pose: keeps the pose of a moby, for a blend from it into another animation. */
ASM_FUNC("asm/handwritten/text", func_0020FC38);

/* compute_moby_joint_matrices: the matrices of all joints of a moby. */
ASM_FUNC("asm/handwritten/text", func_002108E0);

/* get_moby_joint_matrices_batch: the matrices of several joints. */
ASM_FUNC("asm/handwritten/text", func_00211548);

/* get_moby_joint_matrices: the matrix of one joint and those above it (assumed). */
ASM_FUNC("asm/handwritten/text", func_002116A0);

/* moby_anim_eval_chain: one chain of joints, for the functions before it (assumed). */
ASM_FUNC("asm/handwritten/text", func_00211808);

/* upload_used_moby_textures: queues the textures of the mobys that are drawn. */
ASM_FUNC("asm/handwritten/text", func_00212258);

/* apply_moby_word_fill_table: fills words of a table with values (what for is not worked out). */
ASM_FUNC("asm/handwritten/text", func_00212508);

/* MobyAnimProc: the pose of each moby that is drawn. */
ASM_FUNC("asm/handwritten/text", func_00212578);

/* moby_proc: writes the packets that draw the mobys. */
ASM_FUNC("asm/handwritten/text", func_00212658);
