/* Three particles of Batalia. Their update functions are in shared/effect_particle_updates.c and
   shared/alpha_fade_particle_updates.c. */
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
extern float moby_offset_effect_offset_length_gp SDATA(moby_offset_effect_offset_length_gp);
extern int moby_offset_effect_color_gp SDATA(moby_offset_effect_color_gp);
extern float moby_offset_effect_size_gp SDATA(moby_offset_effect_size_gp);

/* Type 39: an animation of 30 ticks on a moby, a little away from the camera. */
unsigned char *spawn_animated_particle_on_moby(Moby *moby) {
    float away[4];
    Particle *part = (Particle *)create_part(PART_TYPE_ANIMATED_ON_MOBY);
    char *moby_pos;
    AnimatedOnMobyData *data;
    if (part != 0) {
        moby_pos = (char *)&moby->pos;
        data = (AnimatedOnMobyData *)part->data;
        FastVecSub(away, moby_pos, batalia_camera_pos);
        vec_scale_to_length(away, away, moby_offset_effect_offset_length_gp);
        FastVecAdd(&part->pos, moby_pos, away);
        part->color = moby_offset_effect_color_gp;
        part->unk_09 = truncate_float_to_s32(4.0f) + 64;
        part->blend = PART_ADDS;
        part->unk_01 = 0;
        part->texture = *batalia_part_type39_textures;
        part->size = moby_offset_effect_size_gp;
        part->timer = scale_ticks(30);
        *(float *)&data->unk0 = 255.0f;
        data->target = moby;
        data->frame_counter = 0;
    }
    return (unsigned char *)part;
}

extern unsigned char *batalia_part_type43_textures;

/* Type 43: a cloud that fades in and out and rises. */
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
        part->unk_09 = truncate_float_to_s32(4.0f) + 64;
        part->blend = PART_ADDS;
        part->unk_01 = 0;
        part->spin = func_001160D8();
        part->texture = *batalia_part_type43_textures;
        part->size = size;
        part->timer = 0;
        data->max_timer = scale_ticks(ticks);
        data->owner = owner;
    }
    return (unsigned char *)part;
}

extern unsigned char *batalia_part_type77_textures;

/* Type 77: smoke that flies at vel and fades out in `ticks`. */
void spawn_faint_smoke_particle(char *pos, char *vel, int ticks, float size) {
    Particle *part = (Particle *)create_part(PART_TYPE_FAINT_SMOKE);
    float *data_vel;
    int life;
    if (part != 0) {
        qcopy(&part->pos, pos);
        data_vel = (float *)part->data;
        part->color = 0x50504040;
        part->unk_09 = truncate_float_to_s32(2.0f) + 64;
        part->blend = PART_ADDS;
        part->unk_01 = 0;
        part->texture = *batalia_part_type77_textures;
        part->spin = 160;
        part->size = size * PART_SIZE_ONE;
        life = scale_ticks(ticks);
        part->timer = life;
        *(VecQuad *)part->data = *(VecQuad *)vel;
        data_vel[3] = IntToFloat((short)life);
    }
}
