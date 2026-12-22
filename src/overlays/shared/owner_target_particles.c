/* Makes two particles that a moby pulls: streaks for the charged blast of Giant Clank, and the ones of the force field;
   both are in sentrybot.c. Their update functions are in effect_particle_updates.c and alpha_fade_particle_updates.c.
   */
#include "common.h"
#include "enums/part_type.h"
#include "structs/particle_data.h"
#include "structs/particle.h"
#include "include_asm.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "structs/moby.h"

extern int truncate_float_to_s32(float);

extern int quartu_owner_target_particle_life SDATA(quartu_owner_target_particle_life);

/* Type 31: a line from `pos` to three quarters of the way to a moby; both ends are pulled to that moby. */
void spawn_pulled_streak_particle(int color, void *pos, Moby *moby_at) {
    struct {
        VecQuad pos, quarter, way;
    } work;
    PulledStreakParticle *part;
    Moby *moby = moby_at;
    work.pos = *(VecQuad *)pos;
    part = (PulledStreakParticle *)create_part(PART_TYPE_PULLED_STREAK);
    if (part != 0) {
        VecQuad *way = &work.way;
        Vec4f *moby_pos = &moby->pos;
        FastVecSub(way, &work.pos, moby_pos);
        work.quarter = work.way;
        {
            VecQuad *quarter = &work.quarter;
            FastVecScale(quarter, quarter, 0.25f);
            FastVecAdd(way, moby_pos, quarter);
            part->pos.q = work.way;
            part->end.q = work.pos;
            part->color = color;
            part->end_color = color & PART_RGB;
            part->draw_range = truncate_float_to_s32(4.0f) + 112;
            part->blend = PART_BLENDS;
            part->shape = 2;
            {
                part->timer = scale_ticks(quartu_owner_target_particle_life);
                part->moby = moby;
            }
        }
    }
}
extern int *quartu_part_type71_textures;

/* Type 71: a particle in three phases (in, mid, out, with their ticks) that the first pvars of a moby pull. The w of
   `vel` is its size. */
unsigned char *spawn_three_phase_pulled_particle(void *pos, float *vel, float *end_vel, int color_far, int color_near,
                                                 int in_ticks, int mid_ticks, int out_ticks, Moby *moby) {
    Particle *part = (Particle *)create_part(PART_TYPE_THREE_PHASE_PULLED);
    if (part != 0) {
        PulledData *data;
        int *packed_end;
        float unused[4], unused2[4];
        qcopy(&part->pos, pos);
        data = (PulledData *)part->data;
        packed_end = &((PulledData *)part->data)->vel_end;
        part->color = color_far;
        part->draw_range = truncate_float_to_s32(4.0f) + 64;
        part->blend = PART_BLENDS;
        part->shape = 0;
        part->size = truncate_float_to_s32(vel[3] * PART_SIZE_ONE);
        part->spin = random_integer_below(255);
        part->texture = *(unsigned char *)quartu_part_type71_textures;
        part->timer = in_ticks;
        pack_vector_xyz_with_shared_scale(vel, (int *)data);
        pack_vector_xyz_with_shared_scale(end_vel, packed_end);
        unpack_vector_xyz_with_shared_scale(unused, (int *)data);
        unpack_vector_xyz_with_shared_scale(unused2, packed_end);
        data->color_far = color_far;
        data->color_near = color_near;
        data->in_ticks = in_ticks;
        data->mid_ticks = mid_ticks;
        data->out_ticks = out_ticks;
        data->place = (f32 *)moby->pvars;
    }
    return (unsigned char *)part;
}
