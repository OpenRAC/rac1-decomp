/* Two particles of the Fleet. Their update functions are in shared/alpha_fade_particle_updates.c. */
#include "common.h"
#include "enums/part_type.h"
#include "structs/particle_data.h"
#include "structs/particle.h"
#include "include_asm.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "structs/moby.h"

extern int truncate_float_to_s32(float);
extern unsigned char *fleet_part_type53_textures[];

/* Colours are alpha, blue, green, red */
#define BEAM_GLOW_COLOR 0x604040FF
#define TRAIL_FIRE_COLOR 0x60FF3020
#define TRAIL_LIGHT_COLOR 0x80D0A080

/* How many frames a piece of a trail lives */
#define TRAIL_FIRE_LIFE 15
#define TRAIL_LIGHT_LIFE 5

/* A red light of a beam. It stays with the moby and lives 2 to 6 ticks, or 4 times as long with no moby. */
unsigned char *spawn_beam_glow_particle(Moby *moby, void *pos, float *vel) {
    int longer = random_integer_below(5);
    unsigned char life = scale_ticks(longer + 2);
    unsigned char spin = random_integer_below(255);
    Particle *part = (Particle *)create_part(PART_TYPE_BEAM_GLOW);
    if (part != 0) {
        BeamGlowData *data = (BeamGlowData *)part->data;
        qcopy(&part->pos, pos);
        data->vel[0] = vel[0];
        data->vel[1] = vel[1];
        data->vel[2] = vel[2];
        if (moby != 0) {
            FastVecSub(data, &part->pos, &moby->pos);
            part->timer = life;
        } else {
            part->timer = life * 4;
        }
        data->moby = moby;
        part->color = BEAM_GLOW_COLOR;
        part->draw_range = truncate_float_to_s32(1.0f) + 32;
        part->blend = PART_ADDS;
        part->size = 42000.0f;
        part->spin = spin;
        part->shape = 0;
        part->texture = *fleet_part_type53_textures[0];
    }
    return (unsigned char *)part;
}

/* A piece of the trail of a ship or a shot: a light one, or a deep blue one that lives longer. `age` is how many frames
   old it is already, so that a trail can start with its tail. */
unsigned char *spawn_jet_trail_particle(char *pos, int is_light, int age) {
    Particle *part;
    int life;
    if (is_light)
        life = TRAIL_LIGHT_LIFE - age;
    else
        life = TRAIL_FIRE_LIFE - age;
    if (life >= 0) {
        part = (Particle *)create_part(PART_TYPE_JET_TRAIL);
        if (part != 0) {
            qcopy(&part->pos, pos);
            part->draw_range = truncate_float_to_s32(1.0f) + 112;
            *(int *)part->data = is_light;
            if (is_light == 0) {
                int left = TRAIL_FIRE_LIFE - age;
                part->color = TRAIL_FIRE_COLOR;
                part->blend = PART_ADDS;
                part->size = 630000.0f;
                part->timer = left;
                if (age != 0) {
                    float next = IntToFloat((short)left - 1);
                    part->color = FastTweenColor(JET_FIRE_END, part->color, next / IntToFloat(part->timer));
                }
            } else {
                int left = TRAIL_LIGHT_LIFE - age;
                part->color = TRAIL_LIGHT_COLOR;
                part->blend = PART_BLENDS;
                part->size = 420000.0f;
                part->timer = left;
                if (age != 0) {
                    float next = IntToFloat((short)left - 1);
                    part->color = FastTweenColor(JET_LIGHT_END, part->color, next / IntToFloat(part->timer));
                }
            }
            part->shape = 0;
            part->spin = random_integer_below(255);
            part->texture = *fleet_part_type53_textures[0];
        }
        return (unsigned char *)part;
    }
    return 0;
}
