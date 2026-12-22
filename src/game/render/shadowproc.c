/*
 * The shadows of mobys, in assembly: outlines of spheres and capsules on the ground, drawn as strips.
 *
 * shadowproc.cpp in the original source; text 0x228A58-0x229C08. Name and boundary from the NTSC split of this
 * game, mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"

/* build_shadow_command_stream: for each object with a shadow, what draws it, from the direction of the light. */
ASM_FUNC("asm/handwritten/text", func_00228A58);

/* project_setup_strips_to_screen: moves the strips of a shadow from the level to the screen. */
ASM_FUNC("asm/handwritten/text", func_00228D20);

/* build_shadow_sphere_outline: the outline of the shadow of a sphere. */
ASM_FUNC("asm/handwritten/text", func_00229098);

/* build_shadow_capsule_outline: the outline of the shadow of a capsule, two spheres with a tube between them. */
ASM_FUNC("asm/handwritten/text", func_002291E8);

/* stretch_scratchpad_segments_to_depths: moves both ends of each line in the scratchpad to two given depths. */
ASM_FUNC("asm/handwritten/text", func_00229838);

/* emit_setup_strips_of_kind: copies the strips of one kind from the scratchpad to the packet. */
ASM_FUNC("asm/handwritten/text", func_002298B0);
