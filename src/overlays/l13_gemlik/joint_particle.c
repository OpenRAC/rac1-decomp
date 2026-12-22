/* A particle of Gemlik Base. Its update function is in shared/alpha_fade_particle_updates.c. */
#include "common.h"
#include "enums/part_type.h"
#include "structs/particle_data.h"
#include "structs/particle.h"
#include "structs/moby.h"
#include "include_asm.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_frame_packet.h"

extern int truncate_float_to_s32(float);

extern unsigned char *gemlik_part_type68_textures;

/* Type 68: a flickering line from a joint of a moby. `jitter`: how much its length changes, in percent. */
unsigned char *spawn_joint_ray_particle(Moby *moby, unsigned char joint, int color, int end_color, unsigned char jitter,
                                        float width, float end_width, float length) {
    JointRayParticle *part = (JointRayParticle *)create_part(PART_TYPE_JOINT_RAY);
    if (part != 0) {
        char *pos;
        int value;
        JointRayData *data;
        part->color = color;
        part->end_color = end_color;
        pos = (char *)&part->pos;
        value = truncate_float_to_s32(0.4f);
        part->draw_range = (((short)(unsigned short)moby->draw_dist >> 5) << 4) + value;
        part->blend = PART_ADDS;
        part->shape = 3;
        part->texture = *gemlik_part_type68_textures;
        moby_point_position(moby, joint, pos);
        qcopy(&part->end, pos);
        part->end.f[3] = end_width;
        part->pos.f[3] = width;
        part->ray.moby = moby;
        data = &part->ray;
        data->oclass = moby->oclass;
        data->joint = joint;
        data->width = width;
        data->length = length;
        data->jitter = jitter;
    }
    return (unsigned char *)part;
}
