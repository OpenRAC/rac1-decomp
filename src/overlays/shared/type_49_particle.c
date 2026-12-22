/* A particle for the weather. Its update function is in alpha_fade_particle_updates.c. */
#include "common.h"
#include "enums/part_type.h"
#include "structs/particle_data.h"
#include "structs/particle.h"
#include "include_asm.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyutil.h"


extern int truncate_float_to_s32(float);
extern unsigned char *batalia_part_type49_textures;

/* Type 73: what falls from the sky, of a kind of enum WeatherKind. `ground`: the height where it lands. */
void spawn_weather_particle(void *pos, int kind, void *vel, float ground) {
    float vel_copy[4];
    Particle *part;
    float *vel_at = vel_copy;
    *(VecQuad *)vel_copy = *(VecQuad *)vel;
    part = (Particle *)create_part(PART_TYPE_WEATHER);
    if (part != 0) {
        float size = 0.0f;
        int alpha = 0;
        switch (kind) {
            case WEATHER_SMALL:
                alpha = 32;
                size = 0.12f;
                random_float_between(0.25f, 0.25f); /* not used */
                break;
            case WEATHER_BIG:
                alpha = 13;
                size = 0.5f;
                random_float_between(1.0f, 1.0f); /* not used */
                break;
        }
        part->timer = scale_ticks(55);
        part->color = (alpha << 24) | PART_RGB;
        part->draw_range = truncate_float_to_s32(4.0f) + 32;
        part->blend = PART_ADDS;
        part->shape = 0;
        part->texture = batalia_part_type49_textures[kind];
        part->size = size * PART_SIZE_ONE;
        part->spin = (int)random_float_between(0.0f, 360.0f);
        *(VecQuad *)&part->pos = *(VecQuad *)pos;
        *(VecQuad *)part->data = *(VecQuad *)vel_at;
        ((float *)part->data)[3] = ground;
    }
}
