/* Two particles of Rilgar. Their update functions are in shared/alpha_fade_particle_updates.c. */
#include "common.h"
#include "enums/part_type.h"
#include "structs/particle_data.h"
#include "structs/particle.h"
#include "include_asm.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"

extern int truncate_float_to_s32(float);

extern unsigned char *rilgar_velocity_particle_texture_ptr;

/* Type 48: a piece that flies and turns, and fades in and out in its life. */
unsigned char *spawn_tumbling_particle(void *pos, void *vel, int life, int spin_speed, int color, float size) {
    Particle *part = (Particle *)create_part(PART_TYPE_TUMBLING);
    TumblingData *data;
    if (part != 0) {
        int clear;
        float two;
        qcopy(&part->pos, pos);
        data = (TumblingData *)part->data;
        clear = color & PART_RGB;
        two = 2.0f;
        part->color = clear;
        part->unk_09 = truncate_float_to_s32(two) + 16;
        part->blend = PART_BLENDS;
        part->unk_01 = 0;
        part->texture = *rilgar_velocity_particle_texture_ptr;
        part->size = size * PART_SIZE_ONE;
        part->spin = random_integer_below(256);
        qcopy(data, vel);
        data->inv_half_life = two / IntToFloat(life);
        part->timer = life;
        *(short *)&data->spin_speed = spin_speed;
        data->color_start = clear;
        data->color_middle = color;
    }
    return (unsigned char *)part;
}
extern unsigned char *rilgar_random_particle_textures_ptr;

/* Type 50: a piece that flies, falls after 15 ticks, and is gone below floor_z. */
unsigned char *spawn_chip_particle(void *pos, void *vel, int color, int picture, float size, float floor_z,
                                   float gravity) {
    Particle *part = (Particle *)create_part(PART_TYPE_CHIP);
    ChipData *data;
    if (part != 0) {
        data = (ChipData *)part->data;
        qcopy(&part->pos, pos);
        part->unk_09 = truncate_float_to_s32(1.0f) + 64;
        part->blend = PART_BLENDS;
        part->unk_01 = 0;
        part->texture = rilgar_random_particle_textures_ptr[picture];
        part->color = color;
        part->size = size * PART_SIZE_ONE;
        part->spin = (int)random_float_between(0.0f, 255.0f);
        part->timer = scale_ticks(15);
        qcopy(data, vel);
        data->floor_z = floor_z;
        data->spin_speed = truncate_float_to_s32(random_float_between(-3.0f, 3.0f));
        data->gravity = gravity;
    }
    return (unsigned char *)part;
}
