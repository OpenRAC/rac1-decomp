/* Makes two particles: a puff of smoke, for the shots of the turrets of Umbris, the shots of Gemlik and the bolts that
   fly on Oltanis, and a light that stays at a joint of a moby, for the Snagglebeast and the ball of light of Umbris. */
#include "common.h"
#include "enums/part_type.h"
#include "structs/particle.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/projectile_expiry_particles.h"
#include "asm_functions/shared_levels.h"
#include "core/libc/printf_rand.h"

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");
extern unsigned char *umbris_part_type51_textures;

/* A puff of blue-grey smoke at `pos` that moves by `velocity` per frame. 0 when there is no room for a particle. */
void *spawn_puff_particle(void *pos, void *velocity) {
    struct PartBase *part = (struct PartBase *)create_part(PART_TYPE_PUFF);
    if (part != 0) {
        u8 *part_velocity = part->data;
        Vec4 *part_pos = &part->pos;
        qcopy(part_pos, pos);
        qcopy(part_velocity, velocity);
        part->color = 0x5E806040;
        part->draw_range = truncate_float_to_s32_r(4.0f) + 64;
        part->blend = PART_ADDS;
        part->shape = 0;
        part->spin = 0;
        part->texture = *umbris_part_type51_textures;
        part->timer = 120;
        part->size = 6300.0f;
    }
    return part;
}

extern int truncate_float_to_s32(float);
extern unsigned char *umbris_part_type61_textures;
extern float frame_scale MACRO_ADDR;
extern float umbris_camera_pos[];

/* PartBase.data of the particle at a joint */
typedef struct JointPartData {
    void *moby; /* 0x00 */
    f32 phase_start; /* 0x04 (assumed) */
    f32 phase; /* 0x08 0 to 1; its spin shows it */
    s16 texture; /* 0x0C of 16 */
    s16 joint; /* 0x0E */
    f32 phase_speed; /* 0x10 */
    f32 to_camera; /* 0x14 how far from the joint, towards the camera */
} JointPartData;

/* A particle that goes with joint `joint` of a moby, `to_camera` nearer to the camera. 0 when there is no room.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering/0029a2a0.c, FUN_L07_0029b8d8. */
void *spawn_animated_glow_on_joint_particle(void *moby, short joint, float size, float to_camera) {
    float joint_pos[4];
    float offset[4];
    struct PartBase *part = (struct PartBase *)create_part(PART_TYPE_ANIMATED_GLOW_ON_JOINT);
    if (part != 0) {
        JointPartData *data = (JointPartData *)part->data;
        data->moby = moby;
        part->timer = scale_ticks(80);
        data->phase_start = 0.0f;
        data->phase = random_float_between(data->phase_start, 1.0f);
        {
            int texture = rand() & 15;
            data->to_camera = to_camera;
            data->texture = texture;
        }
        part->spin = rand();
        part->color = 0x7F7F7F;
        /* FAKEMATCH: volatile: store order draw_range, blend, shape, size (10/376 bytes differ without it). */
        *(volatile unsigned char *)&part->draw_range = truncate_float_to_s32(4.0f) + 64;
        /* FAKEMATCH: volatile: store order draw_range, blend, shape, size (4/376 bytes differ without it). */
        *(volatile unsigned char *)&part->blend = PART_ADDS;
        /* FAKEMATCH: volatile: store order draw_range, blend, shape, size (6/376 bytes differ without it). */
        *(volatile unsigned char *)&part->shape = 0;
        /* FAKEMATCH: volatile: store order draw_range, blend, shape, size (6/376 bytes differ without it). */
        *(volatile float *)&part->size = size;
        part->texture = umbris_part_type61_textures[data->texture];
        data->phase_speed = frame_scale * 0.015f;
        data->joint = joint;
        part->spin = truncate_float_to_s32(data->phase * 255.0f);
        moby_point_position(data->moby, data->joint, joint_pos);
        FastVecSub(offset, umbris_camera_pos, joint_pos);
        vec_scale_to_length(offset, offset, data->to_camera);
        FastVecAdd(&part->pos, joint_pos, offset);
    }
    return part;
}
