/* Batalia (level 8): three particles, a glow on a moby, a cloud and faint smoke. Their update functions are in
   shared/effect_particle_updates.c and shared/alpha_fade_particle_updates.c. */
#include "common.h"
#include "enums/part_type.h"
#include "structs/particle_data.h"
#include "structs/particle.h"
#include "include_asm.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "asm_functions/shared_levels.h"
#include "core/libc/printf_rand.h"
#include "structs/moby.h"

extern int truncate_float_to_s32(float);

extern char batalia_camera_pos[];
extern unsigned char *batalia_part_type39_textures;
extern float batalia_animated_on_moby_particle_camera_offset SDATA(batalia_animated_on_moby_particle_camera_offset);
extern int batalia_animated_on_moby_particle_color SDATA(batalia_animated_on_moby_particle_color);
extern float batalia_animated_on_moby_particle_size SDATA(batalia_animated_on_moby_particle_size);

/* A cyan glow on a moby, an animation of 30 ticks. The bolts of initialize_bolt_pickup have it. The distance that would
   push it away from the camera is 0. */
unsigned char *spawn_bolt_glow_particle(Moby *moby) {
    float away[4];
    Particle *part = (Particle *)create_part(PART_TYPE_ANIMATED_ON_MOBY);
    char *moby_pos;
    AnimatedOnMobyData *data;
    if (part != 0) {
        moby_pos = (char *)&moby->pos;
        data = (AnimatedOnMobyData *)part->data;
        FastVecSub(away, moby_pos, batalia_camera_pos);
        vec_scale_to_length(away, away, batalia_animated_on_moby_particle_camera_offset);
        FastVecAdd(&part->pos, moby_pos, away);
        part->color = batalia_animated_on_moby_particle_color;
        part->draw_range = truncate_float_to_s32(4.0f) + 64;
        part->blend = PART_ADDS;
        part->shape = 0;
        part->texture = *batalia_part_type39_textures;
        part->size = batalia_animated_on_moby_particle_size;
        part->timer = scale_ticks(30);
        *(float *)&data->unk_00 = 255.0f;
        data->target = moby;
        data->frame_counter = 0;
    }
    return (unsigned char *)part;
}

extern unsigned char *batalia_part_type43_textures;

/* A cloud that fades in and out and moves at `vel` a frame, for `ticks`. The fires make their sparks with it. The owner
   is kept, but nothing reads it. */
unsigned char *spawn_rising_cloud_particle(int owner, void *pos, void *vel, short ticks, unsigned char red,
                                           unsigned char green, unsigned char blue, unsigned char alpha, float size) {
    Particle *part = (Particle *)create_part(PART_TYPE_RISING_CLOUD);
    RisingCloudData *data;
    if (part != 0) {
        data = (RisingCloudData *)part->data;
        qcopy(&part->pos, pos);
        qcopy(data, vel);
        data->red = red;
        data->green = green;
        data->blue = blue;
        data->alpha = alpha;
        part->color = (blue << 16) | (green << 8) | red;
        part->draw_range = truncate_float_to_s32(4.0f) + 64;
        part->blend = PART_ADDS;
        part->shape = 0;
        part->spin = rand();
        part->texture = *batalia_part_type43_textures;
        part->size = size;
        part->timer = 0;
        data->max_timer = scale_ticks(ticks);
        data->owner = owner;
    }
    return (unsigned char *)part;
}

#define FAINT_SMOKE_COLOR 0x50504040 /* alpha, blue, green, red */

extern unsigned char *batalia_part_type77_textures;

/* Smoke that moves at `vel` a frame and fades out in `ticks`. The steam vents make it. */
void spawn_faint_smoke_particle(char *pos, char *vel, int ticks, float size) {
    Particle *part = (Particle *)create_part(PART_TYPE_FAINT_SMOKE);
    float *data_vel;
    int life;
    if (part != 0) {
        qcopy(&part->pos, pos);
        data_vel = (float *)part->data;
        part->color = FAINT_SMOKE_COLOR;
        part->draw_range = truncate_float_to_s32(2.0f) + 64;
        part->blend = PART_ADDS;
        part->shape = 0;
        part->texture = *batalia_part_type77_textures;
        part->spin = 160;
        part->size = size * PART_SIZE_ONE;
        life = scale_ticks(ticks);
        part->timer = life;
        *(VecQuad *)part->data = *(VecQuad *)vel;
        data_vel[3] = IntToFloat((short)life);
    }
}
