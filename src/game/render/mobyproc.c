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

/* build_resident_visibility_list: walks all mobys and makes the list of those to update, linked through Moby.next,
   those of one class after each other. Returns the first. A moby is in it when it was in view (`visible`), when its
   update_dist is 255, or when it is nearer to the camera than that. When one moby of a group is in it, all of the group
   are. Never one with MOBY_NO_UPDATE. Also makes a list of all with MOBY_IS_TARGET, 0 at its end. */
ASM_FUNC("asm/handwritten/text", func_0020E6B8);

/* No name: the second half of the function above, which jumps here. */
ASM_FUNC("asm/handwritten/text", func_0020E838);

/* moby_grid_free_blocks(first, count): the grid keeps the mobys of its cells in blocks of 32 bytes. Gives `count`
   blocks back, from number `first` on. Stops the game (a trap) when one of them was free. */
ASM_FUNC("asm/handwritten/text", func_0020E990);

/* moby_grid_alloc_blocks(count): takes `count` free blocks that lie together, a power of two, and returns the number of
   the first one. */
ASM_FUNC("asm/handwritten/text", func_0020E9F0);

/* update_moby_grids(moby, bounds): the cells of the grid that a moby is in, after it moved. `bounds` is the new
   Moby.grid_bounds as one word: the moby goes out of the cells that are not in it and into the new ones. A negative one
   means no cells: DeleteMoby takes a moby out of all with it. */
ASM_FUNC("asm/handwritten/text", func_0020EA70);

/* refresh_moby_spatial_bounds(moby): after the update of a moby: its matrix, from rot, its bounding sphere, from the
   spheres of its two frames, and its place in the grid, when it has a collision. Nothing for a moby that is gone. */
ASM_FUNC("asm/handwritten/text", func_0020ED48);

/* refresh_moby_spatial_bounds_from_basis(moby): the same, but its matrix (rot_row0 to 2) stays as the caller has set
   it, and rot does not count. */
ASM_FUNC("asm/handwritten/text", func_0020EEE8);

/* evaluate_moby_anim_pose(record, work memory): works out the pose of a moby on VU0, from the record that moby_proc
   made for it: blends its two frames, then puts its anim slots and manipulators on top. Leaves a matrix of 64 bytes for
   each joint at the start of the scratchpad, which cmecpu_process uses next. */
ASM_FUNC("asm/handwritten/text", func_0020EF30);

/* capture_moby_blend_pose(moby, slot | flags): keeps the pose of a moby as a frame in the memory of a blend slot, for a
   blend from it into another animation. The flags leave a part out: 0x100 the manipulators, 0x200 the anim slots. */
ASM_FUNC("asm/handwritten/text", func_0020FC38);

/* compute_moby_joint_matrices(moby, count, out): works out the first `count` joints of a moby, in the space of its
   model. Their places go to the start of the scratchpad, 16 bytes each, and also to `out` when that is above 0. With -1
   for `out` the scratchpad holds their matrices instead, 64 bytes each. */
ASM_FUNC("asm/handwritten/text", func_002108E0);

/* get_moby_joint_places_in_model(moby, count, joints, out): only the places of `count` joints, 16 bytes each, in the
   space of the model (1024 is one unit). */
ASM_FUNC("asm/handwritten/text", func_00211548);

/* get_moby_joint_matrices(moby, count, joints, out): the matrices of `count` joints, 64 bytes each, in the space of the
   model (1024 is one unit). Only the joints above them are worked out too. */
ASM_FUNC("asm/handwritten/text", func_002116A0);

/* eval_marked_moby_joints(moby, marks): the matrices of some joints, into the scratchpad. `marks` has a byte for each
   joint, 1 when it is needed; the two functions before this one mark the joints they want and all those above them. */
ASM_FUNC("asm/handwritten/text", func_00211808);

/* upload_used_moby_textures(place in the GS): writes the upload of the textures of all classes that are drawn into the
   packet, until the memory of the GS is full: the half size always, the full size only when one of the class is near.
   Keeps where they are, and returns the next free place in the GS. */
ASM_FUNC("asm/handwritten/text", func_00212258);

/* apply_moby_glow_colors: for the mobys that glow (MOBY_GLOWS): writes Moby.glow_color over the colours of the
   parts that glow, in the packet. moby_proc made the table of them. */
ASM_FUNC("asm/handwritten/text", func_00212508);

/* MobyAnimProc(records, work memory): for each record of moby_proc, up to the one that is 0: evaluate_moby_anim_pose,
   then cmecpu_process. So it works out the pose, the corners and the light of the mobys that are drawn. */
ASM_FUNC("asm/handwritten/text", func_00212578);

/* moby_proc(mobys, records, last, shadows_last): writes the packets that draw the mobys of a list up to number `last`,
   or to the end of the list with -1. Sets Moby.visible of each: is it near enough and in the picture? For each one that
   is, it leaves a record for MobyAnimProc, 0 after the last one, and lists those with a shadow for
   build_shadow_command_stream. With `shadows_last` those with a shadow come after all others. Returns where the records
   end. */
ASM_FUNC("asm/handwritten/text", func_00212658);
