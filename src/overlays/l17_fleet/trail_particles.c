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
extern unsigned char *fleet_trail_texture_ptr[];

/* Type 79: a red light that lives 2 to 6 ticks with a moby, or 4 times as long with none. */
unsigned char *spawn_beam_glow_particle(Moby *moby, void *pos, float *vel) {
    int more = random_integer_below(5);
    unsigned char life = scale_ticks(more + 2);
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
            part->timer = life << 2;
        }
        data->moby = moby;
        part->color = 0x604040FF;
        part->unk_09 = truncate_float_to_s32(1.0f) + 32;
        part->blend = PART_ADDS;
        part->size = 42000.0f;
        part->spin = spin;
        part->unk_01 = 0;
        part->texture = *fleet_trail_texture_ptr[0];
    }
    return (unsigned char *)part;
}

/* Type 80: a piece of the trail of a ship, already `step` frames old. It lives for 5 frames when it is light, or 15. */
unsigned char *spawn_jet_trail_particle(char *pos, int is_light, int step) {
    Particle *part;
    int life;
    if (is_light)
        life = 5 - step;
    else
        life = 15 - step;
    if (life >= 0) {
        part = (Particle *)create_part(PART_TYPE_JET_TRAIL);
        if (part != 0) {
            qcopy(&part->pos, pos);
            part->unk_09 = truncate_float_to_s32(1.0f) + 112;
            *(int *)part->data = is_light;
            if (is_light == 0) {
                int left = 15 - step;
                part->color = 0x60FF3020;
                part->blend = PART_ADDS;
                part->size = 630000.0f;
                part->timer = left;
                if (step != 0) {
                    float next = IntToFloat((short)left - 1);
                    part->color = FastTweenColor(JET_FIRE_END, part->color, next / IntToFloat(part->timer));
                }
            } else {
                int left = 5 - step;
                part->color = 0x80D0A080;
                part->blend = PART_BLENDS;
                part->size = 420000.0f;
                part->timer = left;
                if (step != 0) {
                    float next = IntToFloat((short)left - 1);
                    part->color = FastTweenColor(JET_LIGHT_END, part->color, next / IntToFloat(part->timer));
                }
            }
            part->unk_01 = 0;
            part->spin = random_integer_below(255);
            part->texture = *fleet_trail_texture_ptr[0];
        }
        return (unsigned char *)part;
    }
    return 0;
}
