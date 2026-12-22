/* A shot that is a line. Its update function is in alpha_fade_particle_updates.c. */
#include "common.h"
#include "enums/part_type.h"
#include "structs/particle_data.h"
#include "structs/particle.h"
#include "include_asm.h"
#include "asm_functions/executable.h"

extern int truncate_float_to_s32(float);

/* Type 49: a white line from `back` to `front` that flies at vel for `life` frames, or until it hits something other
   than `owner`. */
void spawn_beam_shot_particle(int owner, int *back, int *front, float *vel, int life) {
    Particle *part = (Particle *)create_part(PART_TYPE_BEAM_SHOT);
    if (part != 0) {
        float *data_vel;
        part->color = 0x7FFFFFFF;
        *(int *)&part->size = 0xFFFFFFF; /* the colour at its back */
        part->draw_range = truncate_float_to_s32(2.0f) + 112;
        part->blend = PART_BLENDS;
        data_vel = (float *)&part->data[16];
        part->shape = 2;
        qcopy(&part->pos, front);
        qcopy(part->data, back);
        data_vel[0] = vel[0];
        data_vel[1] = vel[1];
        data_vel[2] = vel[2];
        *(int *)(data_vel + 3) = owner;
        part->timer = life;
    }
}
LINKER_REMNANT("asm/overlays", func_L03_002653D8);
