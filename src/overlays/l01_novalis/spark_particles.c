/* Three particles of Novalis. Their update functions are in shared/effect_particle_updates.c and
   shared/alpha_fade_particle_updates.c. */
#include "common.h"
#include "enums/part_type.h"
#include "structs/particle_data.h"
#include "structs/particle.h"
#include "include_asm.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"

extern int truncate_float_to_s32(float);

extern unsigned char *novalis_part_type_textures[];

/* Type 6: a particle whose ParticleConfig tells how it moves. `blend` 255: `layer` has the blend in its lowest bit. */
void spawn_configured_particle(int config, float *pos, int life, unsigned char layer, unsigned char type,
                               unsigned char blend, float vel_x, float vel_y, float vel_z, float size, float spin,
                               float red, float green, float blue, float alpha) {
    float place_at[4];
    float *place = place_at;
    Particle *part;
    ConfiguredData *data;
    *(VecQuad *)place = *(VecQuad *)pos;
    if (config != 0) {
        part = (Particle *)create_part(PART_TYPE_CONFIGURED);
        if (part != 0) {
            data = (ConfiguredData *)part->data;
            qcopy(&part->pos, place);
            if (blend == 255) {
                part->draw_range = ((layer >> 5) << 4) + truncate_float_to_s32(4.0f);
                if (layer & 1) {
                    part->blend = PART_ADDS;
                } else {
                    part->blend = PART_BLENDS;
                }
            } else {
                part->draw_range = layer;
                part->blend = blend;
            }
            part->shape = 0;
            part->texture = *novalis_part_type_textures[type];
            data->vel.x = vel_x;
            data->vel.y = vel_y;
            data->vel.z = vel_z;
            data->spin = spin;
            data->color_frac[0] = truncate_float_to_s32(red * 65535.0f);
            data->color_frac[1] = truncate_float_to_s32(green * 65535.0f);
            data->color_frac[2] = truncate_float_to_s32(blue * 65535.0f);
            data->alpha = alpha;
            data->def = (ParticleConfig *)config;
            part->size = size;
            part->spin = (int)(spin * 255.0f);
            part->timer = scale_ticks(life);
            data->flags = 0;
            part->color = PackColorRGBA(red, green, blue, alpha);
        }
    }
}

extern char *novalis_part_type56_textures;

/* Type 56: a gray piece of random brightness that flies and grows. */
unsigned char *spawn_pool_bubble_particle(void *pos, void *vel, float size) {
    Particle *part = (Particle *)create_part(PART_TYPE_POOL_BUBBLE);
    int gray, green_alpha;
    if (part != 0) {
        qcopy(&part->pos, pos);
        gray = random_integer_below(16) * 2 + 96;
        green_alpha = (gray << 8) | 0x40000000;
        part->color = (gray << 16) | green_alpha | gray;
        part->draw_range = truncate_float_to_s32(4.0f) + 32;
        part->blend = PART_ADDS;
        part->shape = 0;
        part->texture = *(unsigned char *)novalis_part_type56_textures;
        part->size = size;
        qcopy(part->data, vel);
        part->spin = random_integer_below(256);
    }
    return (unsigned char *)part;
}

extern char *novalis_part_type57_textures;

/* Type 57: a ring that flies, grows and turns, for 128 frames. */
unsigned char *spawn_pool_bubbles_particle(void *pos, void *vel, float size, float turn_speed) {
    Particle *part = (Particle *)create_part(PART_TYPE_POOL_BUBBLES);
    PoolBubblesData *data;
    int alpha;
    if (part != 0) {
        qcopy(&part->pos, pos);
        data = (PoolBubblesData *)part->data;
        alpha = random_integer_below(16);
        part->color = (alpha << 25) | 0x808080;
        part->draw_range = truncate_float_to_s32(12.0f) + 32;
        part->blend = PART_ADDS;
        part->shape = 1;
        part->texture = *(unsigned char *)novalis_part_type57_textures;
        part->timer = 128;
        part->size = size * PART_SIZE_ONE;
        qcopy(data, vel);
        data->turn = random_float_between(0.0f, 256.0f);
        part->spin = truncate_float_to_s32(data->turn);
        data->turn_speed = turn_speed;
    }
    return (unsigned char *)part;
}

LINKER_REMNANT("asm/overlays", func_L01_0028C548);
