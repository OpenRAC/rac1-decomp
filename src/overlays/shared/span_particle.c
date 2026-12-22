/* Rain: the code that makes a drop. particle_type_registry.c moves the drops (update_falling_particle), and
   local_rain_update in scoutbot_and_paratrooper.c lets it rain around a moby.
   Starts at 0x00273A80 (was partproc_00273A80.c). */
#include "common.h"
#include "structs/particle.h"
#include "structs/particle_data.h"
#include "enums/part_type.h"
#include "include_asm.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"

typedef int u128 __attribute__((mode(TI)));
extern unsigned char *batalia_span_particle_textures_ptr; /* part_type_textures[PART_TYPE_FALLING] */

extern int truncate_float_to_s32(float);

enum RainKind {
    RAIN_THIN = 0, /* also the shortest: up to 1 unit */
    RAIN_WIDE = 1, /* 1 to 5 units */
    RAIN_LONG = 2 /* 20 to 30 units, and the widest; it keeps to `ground` (update_falling_particle) */
};

/* Type 0: a drop of rain of some kind (RAIN_*) at a place, a line in the direction of its velocity. It is gone below
   the height `ground`. */
void spawn_rain_drop(float *pos, int kind, float *vel_in, float ground) {
    float vel[4];
    float *vel_ptr = vel;
    float along[4];
    float tip[4];
    FallingParticle *part;
    int kept_kind = kind;
    int alpha;
    float length;
    float width;
    int texture;
    *(u128 *)vel = *(u128 *)vel_in;
    part = create_part(PART_TYPE_FALLING);
    if (part != 0) {
        alpha = 0;
        texture = kept_kind;
        width = 0.0f;
        length = width;
        switch (texture) {
            case RAIN_THIN:
                alpha = 20;
                width = 0.015f;
                length = random_float_between(0.01f, 1.0f);
                break;
            case RAIN_WIDE:
                alpha = 13;
                width = 0.5f;
                length = random_float_between(1.0f, 5.0f);
                break;
            case RAIN_LONG:
                alpha = 13;
                width = 1.0f;
                texture = 1;
                length = random_float_between(20.0f, 30.0f);
                break;
        }
        *(u128 *)along = *(u128 *)vel_ptr;
        vec_scale_to_length(along, along, length);
        part->timer = kept_kind;
        part->color = ((alpha >> 2) << 24) | 0x606060;
        part->tip_color = (alpha << 24) | 0x907070;
        part->draw_range = truncate_float_to_s32(4.0f) + 96;
        part->blend = PART_BLENDS;
        part->is_streak = 3;
        part->texture = batalia_span_particle_textures_ptr[texture];
        *(u128 *)&part->pos = *(u128 *)pos;
        FastVecAdd(tip, pos, along);
        *(u128 *)&part->tip = *(u128 *)tip;
        part->pos.f[3] = width;
        part->tip.f[3] = 1.0f;
        *(u128 *)&part->vel = *(u128 *)vel_ptr;
        part->vel.f[3] = ground;
    }
}
