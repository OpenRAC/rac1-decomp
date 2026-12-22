/*
 * Makes the particles that fade in and out again. The code that moves and draws them is in partproc.c.
 *
 * partupd.cpp in the original source; text 0x219780-0x219C08. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "enums/part_type.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"

#define PART_TEXTURE_ADDS 0x10000

extern u8 *particle_texture_ptrs[];
extern u8 *default_spark_lookup[];

extern s32 truncate_float_to_s32(f32);

/* Makes a particle that fades in, changes its velocity, size and colour, and fades out; NULL when there is no room.
   The size at the start and at the end is in the fourth place of the velocities. texture is a number in
   particle_texture_ptrs or -1, and PART_TEXTURE_ADDS makes it brighten what is behind it. KEPT: the velocities are
   unpacked again, for nothing.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/rendering/fun_00218888.c,
   FUN_00218888.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/rendering/fun_00218888.c,
   FUN_00218888. */
Particle *PartType02Spawn(void *pos, f32 *vel_start, f32 *vel_end, s32 color_start, s32 color_end, s32 in_ticks,
                          s32 mid_ticks, s32 out_ticks, s32 texture) {
    Particle *part;
    ThreePhaseData *data;
    f32 vel[4];
    f32 vel2[4];

    part = create_part(PART_TYPE_THREE_PHASE);
    if (part != 0) {
        qcopy(&part->pos, pos);
        part->color = color_start;
        part->draw_range = truncate_float_to_s32(4.0f) + 64;
        part->size = 0.0f;
        part->shape = 0;
        part->blend = PART_BLENDS;
        part->spin = truncate_float_to_s32(random_float_between(part->size, PART_FULL_TURN));
        if (texture == -1) {
            part->texture = *default_spark_lookup[0];
        } else {
            part->texture = *particle_texture_ptrs[(u16)texture];
            if (texture & PART_TEXTURE_ADDS) {
                part->blend = PART_ADDS;
            }
        }
        part->timer = in_ticks;
        data = (ThreePhaseData *)part->data;
        data->size_start = truncate_float_to_s32(vel_start[3] * PART_SIZE_ONE / 1000.0f);
        data->size_end = truncate_float_to_s32(vel_end[3] * PART_SIZE_ONE / 1000.0f);
        pack_vector_xyz_with_shared_scale(vel_start, &data->vel_start);
        pack_vector_xyz_with_shared_scale(vel_end, &data->vel_end);
        unpack_vector_xyz_with_shared_scale(vel, &data->vel_start);
        unpack_vector_xyz_with_shared_scale(vel2, &data->vel_end);
        data->color_start = color_start;
        data->color_end = color_end;
        data->in_ticks = in_ticks;
        data->mid_ticks = mid_ticks;
        data->out_ticks = out_ticks;
    }
    return part;
}

LINKER_REMNANT("asm/remnants/text", func_00219958);
