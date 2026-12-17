/* The particles: the function that moves each type in a frame, and for most the one that makes it. Every particle is a
   Particle (structs/particle.h) with 64 bytes that its type uses as it wants; those structs are here, each before its
   functions. Types are numbers for create_part. Starts at 0x0026A130. */
#include "common.h"
#include "structs/particle.h"
#include "via_base.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/wind.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "structs/camera.h"
#include "overlays/shared/moby_ground_collision.h"
#include "asm_functions/shared_levels.h"
#include "data/shared_levels.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "core/libc/printf_rand.h"
#include "enums/ground_type.h"
#include "enums/item_id.h"
#include "enums/part_type.h"
#include "structs/collision.h"
#include "structs/hit_message.h"
extern Hero g_hero;

extern int level_frame_counter MACRO_ADDR;

#define PART_RGB 0xFFFFFF /* Particle.color without its alpha */
#define FLAME_PICTURES 8 /* in the texture list of PART_TYPE_FLAME: 8 normal ones, then 8 green ones */

extern Vec4 collision_hit_point;
extern unsigned char *part_type_textures[]; /* for each PartType the ids of its textures */

/* The data of a three-phase particle (PartBase.data): fade in, blend, fade out. */
struct ThreePhaseData {
    s32 vel_start; /* 0x00: packed velocity (unpack_vector_xyz_with_shared_scale) */
    s32 vel_end; /* 0x04: packed velocity of the last phase */
    s32 color_start; /* 0x08 */
    s32 color_end; /* 0x0C */
    s16 in_ticks; /* 0x10: phase 1 length; 0 once done */
    s16 mid_ticks; /* 0x12: phase 2 length; 0 once done */
    s16 out_ticks; /* 0x14: phase 3 length */
    s16 size_start; /* 0x16: size / 1000 */
    s16 size_end; /* 0x18 */
};

/* A particle that fades in, changes its velocity, size and colour, and fades out. */
void update_three_phase_particle(Particle *part) {
    struct ThreePhaseData *data = (struct ThreePhaseData *)part->data;
    float step[4];
    float from[4];
    float to[4];
    float left;
    if (level_frame_counter & 1) {
        (*(char *)&part->spin)++;
    }
    if (data->in_ticks != 0) {
        *(volatile int *)0x10000000 = 0; /* KEPT: sets timer 0 of the machine to 0, for a measurement (assumed) */
        unpack_vector_xyz_with_shared_scale(step, &data->vel_start);
        FastVecAdd(&part->pos, &part->pos, step);
        left = IntToFloat(part->timer);
        left = left / IntToFloat(data->in_ticks);
        part->color = FastTweenColor(data->color_start & PART_RGB, data->color_start, 1.0f - left);
        part->size = data->size_start * 1000;
        if (FastDecTimer(&part->timer)) {
            data->in_ticks = 0;
            part->timer = *(unsigned short *)&data->mid_ticks;
        }
    } else if (data->mid_ticks != 0) {
        unpack_vector_xyz_with_shared_scale(from, &data->vel_start);
        unpack_vector_xyz_with_shared_scale(to, &data->vel_end);
        left = IntToFloat(part->timer);
        left = left / IntToFloat(data->mid_ticks);
        lerp_vector(step, to, from, left);
        FastVecAdd(&part->pos, &part->pos, step);
        part->size = ((float)(data->size_start - data->size_end) * left + (float)data->size_end) * 1000.0f;
        part->color = FastTweenColor(data->color_end, data->color_start, left);
        if (FastDecTimer(&part->timer)) {
            data->mid_ticks = 0;
            part->timer = *(unsigned short *)&data->out_ticks;
        }
    } else {
        int clear;
        unpack_vector_xyz_with_shared_scale(step, &data->vel_end);
        FastVecAdd(&part->pos, &part->pos, step);
        clear = data->color_end & PART_RGB;
        left = IntToFloat(part->timer);
        left = left / IntToFloat(data->out_ticks);
        part->color = FastTweenColor(clear, data->color_end, left);
        part->size = data->size_end * 1000;
        if (FastDecTimer(&part->timer)) {
            KillPart(part);
        }
    }
}

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

extern LevelWind level_wind_state;
extern char g_debug_camera[];

struct PartType03Data {
    Vec4 wind_drift; /* 0x00: drift vector computed from level_wind_state */
    u8 *spawn_flag; /* 0x10: set to 0 when it is gone */
    s32 fade_mode; /* 0x14: 0 = fade in, 1 = fade out */
    s32 out_of_view_count; /* 0x18: increments when angle from camera > 60 deg */
    s32 collision_timer; /* 0x1C: checks coll_sphere when >= 3 */
};

/* Type 3: dust that floats in the wind around the camera, 8 to 96 away. What leaves the view comes back in at the
   other side; it fades out when it comes to something solid, too near or too far. */
void update_wind_dust_particle(Particle *part) {
    struct PartType03Data *data = (struct PartType03Data *)part->data;
    float place[4];
    float distance, angle;
    int checks, timer, alpha;
    LevelWind *wind;
    char *camera_pos;
    CameraSystem *camera;
    checks = data->collision_timer;
    if (checks >= 3) {
        timer = part->timer;
        if (timer > scale_ticks(120) && coll_sphere(7.99f, &part->pos, 0x12, 0)) {
            data->fade_mode = 1;
            part->timer = scale_ticks(120);
            data->collision_timer = -1;
        } else {
            data->collision_timer = 0;
        }
    } else {
        if (checks < 0)
            goto keep_near;
        data->collision_timer = checks + 1;
    }
    if (data->collision_timer >= 0) {
        wind = &level_wind_state;
        data->wind_drift.f[0] = FastCos(wind->yaw) * wind->speed / 2.5f;
        data->wind_drift.f[1] = FastSin(wind->yaw) * wind->speed / 2.5f;
        data->wind_drift.f[2] = 0.0f;
        FastVecAdd(&part->pos, &part->pos, &data->wind_drift);
    }
keep_near:
    camera_pos = g_debug_camera;
    camera = (CameraSystem *)(camera_pos - 0x140);
    distance = fast_vec_dist(&part->pos, camera_pos);
    angle =
        FastSubRots(fast_atan2(part->pos.f[0] - camera->pos.f[0], part->pos.f[1] - camera->pos.f[1]), camera->rot.f[2]);
    if (absolute_float(angle) > DEG(60)) {
        if (data->out_of_view_count++ >= 6)
            goto kill;
        place[0] = FastCos(FastAddRots(camera->rot.f[2], angle > 0.0f ? -DEG(60) : DEG(60))) * distance;
        place[1] = FastSin(FastAddRots(camera->rot.f[2], angle > 0.0f ? -DEG(60) : DEG(60))) * distance;
        place[2] = part->pos.f[2] - camera->pos.f[2];
        FastVecAdd(&part->pos, place, camera_pos);
        qcopy(place, &part->pos);
        place[2] = place[2] + 32.0f;
        if (coll_line(&part->pos, place, 0x12, 0, 0))
            goto kill;
    }
    if ((level_frame_counter & 3) == 0)
        (*(char *)&part->spin)++;
    timer = part->timer;
    if (scale_ticks(120) >= timer) {
        if (data->fade_mode) {
            alpha = part->timer * 20 / scale_ticks(120);
        } else {
            alpha = (scale_ticks(120) - part->timer) * 20 / scale_ticks(120);
        }
    } else {
        alpha = 20;
    }
    if (distance < 8.0f || distance > 96.0f)
        goto kill;
    if (distance < 16.0f) {
        alpha = truncate_float_to_s32_r(IntToFloat(alpha) * (distance - 8.0f) * 0.125f);
    } else if (distance > 80.0f) {
        alpha = truncate_float_to_s32_r(IntToFloat(alpha) * (96.0f - distance) * 0.0625f);
    }
    part->color = (alpha << 24) | (part->color & PART_RGB);
    if (FastDecTimer(&part->timer)) {
        if (data->fade_mode) {
        kill:
            *data->spawn_flag = 0;
            KillPart(part);
        } else {
            data->fade_mode = 1;
            part->timer = random_int_between(scale_ticks(120) * 3, scale_ticks(120) * 9);
        }
    }
}

typedef struct PartType04Data {
    Vec4 vel; /* 0x00 */
    s32 color_start; /* 0x10 */
    s32 color_end; /* 0x14 */
    s16 size_gain; /* 0x18 in its whole life, in thousands */
    s16 size_start; /* 0x1A */
    s32 lifetime; /* 0x1C */
} PartType04Data;

/* Type 4: a spark that flies, slows down and grows from size_start by size_gain (in thousands), and goes from a
   colour to another. */
void spawn_growing_spark_particle(void *pos, void *vel, int color_start, int color_end, int life, int size_start,
                                  int size_gain, int adds) {
    Particle *part = (Particle *)create_part(PART_TYPE_GROWING_SPARK);
    if (part) {
        PartType04Data *data;
        unsigned char *part_pos;
        qcopy(&part->pos, pos);
        part_pos = (unsigned char *)&part->pos;
        part->color = color_start;
        part->unk_09 = truncate_float_to_s32_r(4.0f) - 96;
        part->blend = adds ? PART_ADDS : PART_BLENDS;
        part->unk_01 = 0;
        part->texture = *part_type_textures[PART_TYPE_GROWING_SPARK];
        part->spin = func_001160D8();
        data = (PartType04Data *)part->data;
        *(int *)&part->size = 0;
        qcopy(part_pos, pos);
        qcopy(&data->vel, vel);
        part->timer = life;
        data->lifetime = life;
        data->color_start = color_start;
        data->color_end = color_end;
        data->size_gain = size_gain;
        data->size_start = size_start;
    }
}

/* Calls FastTweenColor. KEPT: the name of its symbol is that of another small function with the same code. */
extern int blend_color(int end, int start, float start_part) __asm__("func_L00_00237B70");

extern float frame_scale MACRO_ADDR;

/* Type 4. */
void update_growing_spark_particle(Particle *part) {
    PartType04Data *data = (PartType04Data *)part->data;
    part->size =
        IntToFloat(data->size_gain * (data->lifetime - part->timer) / data->lifetime + data->size_start) * 1000.0f;
    FastVecScale(&data->vel, &data->vel, frame_scale * -0.019999981f + 1.0f);
    FastVecAdd(&part->pos, &part->pos, &data->vel);
    part->spin++;
    part->color = blend_color(data->color_end, data->color_start, (float)part->timer / IntToFloat(data->lifetime));
    if (FastDecTimer(&part->timer))
        KillPart(part);
}

typedef struct PartType05Data {
    s32 timer; /* 0x00: ticks left (fast_dec_timer) */
    f32 size_rate; /* 0x04: growth rate added each frame */
} PartType05Data;

/* Type 5: a flash that stays in its place and grows from a size by `growth` in its life. */
void spawn_flash_particle(void *pos, unsigned char red, unsigned char green, unsigned char blue, int life, float growth,
                          float size) {
    Particle *part;
    PartType05Data *data;
    if (life) {
        part = (Particle *)create_part(PART_TYPE_FLASH);
        if (part) {
            qcopy(&part->pos, pos);
            part->color = 0x7F000000 | (blue << 16) | (green << 8) | red;
            data = (PartType05Data *)part->data;
            part->unk_09 = truncate_float_to_s32_r(4.0f) - 96;
            part->blend = PART_ADDS;
            part->size = size;
            part->unk_01 = 0;
            part->spin = 0;
            part->texture = *part_type_textures[PART_TYPE_FLASH];
            data->timer = life;
            data->size_rate = growth / IntToFloat(life);
        }
    }
}

/* Type 5; it fades out in the last 6 ticks. */
void update_flash_particle(Particle *part) {
    PartType05Data *data = (PartType05Data *)part->data;
    if (fast_dec_timer(&data->timer)) {
        KillPart(part);
        return;
    }
    part->size += data->size_rate;
    if (scale_ticks(6) > data->timer) {
        part->color = (part->color & PART_RGB) | ((data->timer * 127 / scale_ticks(6)) << 24);
    }
}

extern int truncate_float_to_s32(float);

extern f32 coll_hit_normal[];

/* Type 6: how it moves and changes is in a record that many of them share. */
typedef struct PartType06Def {
    Vec4 accel; /* 0x00 */
    Vec4 min_bounds; /* 0x10 */
    Vec4 max_bounds; /* 0x20 */
    f32 size_rate; /* 0x30 */
    f32 spin_rate; /* 0x34 */
    f32 alpha_rate; /* 0x38 */
    f32 bounce_scale; /* 0x3C */
    f32 max_speed; /* 0x40 */
    f32 min_alpha; /* 0x44 */
    f32 max_alpha; /* 0x48 */
    f32 color_rate[3]; /* 0x4C: R, G, B */
    f32 min_color[3]; /* 0x58: min R, G, B */
    f32 max_color[3]; /* 0x64: max R, G, B */
    s32 flags; /* 0x70 CONF_* */
    f32 min_size; /* 0x74 */
    f32 max_size; /* 0x78 */
    Moby *moby; /* 0x7C */
} PartType06Def;

typedef struct PartType06Data {
    Vec3f vel; /* 0x00 */
    struct PartType06Def *def; /* 0x0C */
    f32 alpha; /* 0x10 */
    f32 spin; /* 0x14 */
    u8 color_frac[3]; /* 0x18 */
    u8 flags; /* 0x1B CONF_GOES_DOWN */
} PartType06Data;

/* PartType06Def.flags */
#define CONF_HITS 0x1 /* it bounces off what it hits */
#define CONF_COLOR 0x2 /* its colour changes */
#define CONF_ALPHA 0x4
#define CONF_ACCEL 0x8 /* its velocity changes */
#define CONF_TURNS_AT_MIN(part) (0x10 << (part)) /* this part of its colour goes back up from its minimum; 3 is alpha */
#define CONF_TURNS_AT_MAX(part) (0x100 << (part)) /* and back down from its maximum */
#define CONF_MOBY_ACCEL 0x8000 /* `accel` turns with the moby */

/* PartType06Data.flags: this part of its colour goes down now */
#define CONF_GOES_DOWN(part) (0x10 << (part))

/* Type 6. It dies at the end of its time, when it is clear, or when it leaves its bounds. */
void update_configured_particle(Particle *part) {
    PartType06Def *def;
    PartType06Data *data;
    float next[4];
    float out[4];
    float vel[4];
    float off_wall[4];
    float matrix[16];
    float time;
    float blue, green, red;
    int def_flags;
    int bb;
    int red_byte, green_byte, blue_byte, alpha_byte;

    data = (PartType06Data *)part->data;
    def = data->def;
    next[0] = part->pos.f[0] + data->vel.x;
    next[1] = part->pos.f[1] + data->vel.y;
    next[2] = part->pos.f[2] + data->vel.z;

    if ((def->flags & CONF_HITS) && coll_line(&part->pos, next, 4, (int)part, 0)) {
        vel[0] = data->vel.x;
        vel[1] = data->vel.y;
        vel[2] = data->vel.z;
        subtract_homogeneous_scaled_vector_xyz(out, vel, coll_hit_normal, def->bounce_scale);
        data->vel.x = out[0];
        data->vel.y = out[1];
        data->vel.z = out[2];
        vec_scale_to_length(off_wall, coll_hit_normal, 0.055f);
        FastVecAdd(&part->pos, (char *)coll_hit_normal - 32, off_wall); /* KEPT: collision_hit_point, from the normal */
    } else {
        /* KEPT: a test of something that is not set, with the same in both branches. Without it GCC orders the code of
           the test above in another way. */
        unsigned char *never_set;
        if (never_set)
            *(VecQuad *)&part->pos = *(VecQuad *)next;
        else
            *(VecQuad *)&part->pos = *(VecQuad *)next;
    }

    def_flags = def->flags;
    if (def_flags & CONF_COLOR) {
        red = IntToFloat((*(unsigned char *)&part->color << 8) | data->color_frac[0]) / 65535.0f;
        green = (float)truncate_float_to_s32((float)((part->color & 0xFF00) | data->color_frac[1])) / 65535.0f;
        blue = (float)truncate_float_to_s32(
                   (float)((int)(((unsigned int)part->color >> 8) & 0xFF00) | data->color_frac[2])) /
               65535.0f;

        if (data->flags & CONF_GOES_DOWN(0)) {
            red = red - def->color_rate[0] * frame_scale;
            time = frame_scale;
        } else {
            red = red + def->color_rate[0] * frame_scale;
            time = frame_scale;
        }
        if (data->flags & CONF_GOES_DOWN(1)) {
            green = green - def->color_rate[1] * time;
        } else {
            green = green + def->color_rate[1] * time;
        }
        if (data->flags & CONF_GOES_DOWN(2)) {
            blue = blue - def->color_rate[2] * frame_scale;
        } else {
            blue = blue + def->color_rate[2] * frame_scale;
        }

        if (def->max_color[0] < red) {
            red = def->max_color[0];
            if (def->flags & CONF_TURNS_AT_MAX(0))
                data->flags ^= CONF_GOES_DOWN(0);
        }
        if (red < def->min_color[0]) {
            red = def->min_color[0];
            if (def->flags & CONF_TURNS_AT_MIN(0))
                data->flags ^= CONF_GOES_DOWN(0);
        }
        if (def->max_color[1] < green) {
            green = def->max_color[1];
            if (def->flags & CONF_TURNS_AT_MAX(1))
                data->flags ^= CONF_GOES_DOWN(1);
        }
        if (green < def->min_color[1]) {
            green = def->min_color[1];
            if (def->flags & CONF_TURNS_AT_MIN(1))
                data->flags ^= CONF_GOES_DOWN(1);
        }
        if (def->max_color[2] < blue) {
            blue = def->max_color[2];
            if (def->flags & CONF_TURNS_AT_MAX(2))
                data->flags ^= CONF_GOES_DOWN(2);
        }
        if (blue < def->min_color[2]) {
            blue = def->min_color[2];
            if (def->flags & CONF_TURNS_AT_MIN(2))
                data->flags ^= CONF_GOES_DOWN(2);
        }

        {
            float to_word = 65535.0f;
            float to_byte;
            /* KEPT: a byte never has this bit, but the test gives both factors the registers they need. */
            if (*(unsigned char *)&part->color & 0x100)
                data->color_frac[0] = 0;
            to_byte = 255.0f;
            data->color_frac[0] = truncate_float_to_s32(red * to_word);
            data->color_frac[1] = truncate_float_to_s32(green * to_word);
            data->color_frac[2] = truncate_float_to_s32(blue * to_word);
            red_byte = truncate_float_to_s32(red * to_byte);
            green_byte = truncate_float_to_s32(green * to_byte);
            blue_byte = truncate_float_to_s32(blue * to_byte);
            alpha_byte = truncate_float_to_s32(data->alpha * to_byte);
        }
        part->color = (red_byte & 0xFF) | ((green_byte & 0xFF) << 8) | ((blue_byte & 0xFF) << 16) | (alpha_byte << 24);
        goto change_alpha;
    }
    if (!(def_flags & CONF_ALPHA))
        goto turn;
    alpha_byte = truncate_float_to_s32(data->alpha * 255.0f);
    part->color = (part->color & PART_RGB) | (alpha_byte << 24);
change_alpha:
    if (def->flags & CONF_ALPHA) {
        time = frame_scale;
        if (data->flags & CONF_GOES_DOWN(3)) {
            data->alpha = data->alpha - def->alpha_rate * time;
        } else {
            data->alpha = data->alpha + def->alpha_rate * time;
        }
        if (data->alpha > def->max_alpha) {
            data->alpha = def->max_alpha;
            if (def->flags & CONF_TURNS_AT_MAX(3))
                data->flags ^= CONF_GOES_DOWN(3);
        }
        if (data->alpha < def->min_alpha) {
            data->alpha = def->min_alpha;
            if (def->flags & CONF_TURNS_AT_MIN(3))
                data->flags ^= CONF_GOES_DOWN(3);
        }
    }
turn:
    part->spin = truncate_float_to_s32(data->spin * 255.0f);

    if (def->flags & CONF_ACCEL) {
        next[0] = data->vel.x;
        next[1] = data->vel.y;
        next[2] = data->vel.z;
        if (def->flags & CONF_MOBY_ACCEL) {
            euler_to_matrix(matrix, &def->moby->rot);
            transform_vector(out, def, matrix);
        } else {
            *(VecQuad *)out = *(VecQuad *)def;
        }
        FastVecAdd(next, next, out);
        clamp_vec_length(next, next, def->max_speed);
        data->vel.x = next[0];
        data->vel.y = next[1];
        data->vel.z = next[2];
    }

    part->size = part->size + def->size_rate * frame_scale;
    if (part->size < def->min_size)
        part->size = def->min_size;
    if (part->size > def->max_size)
        part->size = def->max_size;

    data->spin = data->spin + def->spin_rate * frame_scale;
    if (data->alpha <= 0.0f || FastDecTimer(&part->timer) || part->pos.f[0] < def->min_bounds.f[0] ||
        part->pos.f[1] < def->min_bounds.f[1] || part->pos.f[2] < def->min_bounds.f[2] ||
        def->max_bounds.f[0] < part->pos.f[0] || def->max_bounds.f[1] < part->pos.f[1] ||
        def->max_bounds.f[2] < part->pos.f[2]) {
        KillPart(part);
    }
}

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

typedef struct PartType08Data {
    Vec4 vel; /* 0x00 */
    s32 color_start; /* 0x10 */
    s32 color_end; /* 0x14 */
    s32 max_life; /* 0x18 */
    f32 size_step; /* 0x1C */
} PartType08Data;

/* Type 8: smoke that flies and grows to a size, goes from a colour to another, and shows 10 pictures one after the
   other. */
void spawn_smoke_particle(void *pos, void *vel, int color, int color_end, int life, float size) {
    if (life != 0) {
        Particle *part = (Particle *)create_part(PART_TYPE_SMOKE);
        if (part != 0) {
            PartType08Data *data;
            qcopy(&part->pos, pos);
            data = (PartType08Data *)part->data;
            part->color = color;
            part->unk_09 = truncate_float_to_s32_r(4.0f) - 96;
            part->blend = PART_ADDS;
            part->unk_01 = 0;
            *(int *)&part->size = 0;
            part->spin = 0;
            part->texture = *part_type_textures[PART_TYPE_SMOKE];
            qcopy(&data->vel, vel);
            part->timer = life;
            data->max_life = life;
            data->size_step = size / IntToFloat(life);
            data->color_start = color;
            data->color_end = color_end;
        }
    }
}

/* Type 8. */
void update_smoke_particle(Particle *part) {
    PartType08Data *data = (PartType08Data *)part->data;
    FastVecAdd(&part->pos, &part->pos, &data->vel);
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
        return;
    }
    part->size += data->size_step;
    part->color = FastTweenColor(data->color_end, data->color_start, (float)part->timer / IntToFloat(data->max_life));
    if (part->timer < scale_ticks(6)) {
        int alpha = ((unsigned char *)&part->color)[3];
        part->color = (part->color & PART_RGB) | ((part->timer * alpha / scale_ticks(6)) << 24);
    }
    part->texture = part_type_textures[PART_TYPE_SMOKE][(data->max_life - part->timer) * 10 / data->max_life];
}

extern int rotating_gray_particle_fade_ticks SDATA(rotating_gray_particle_fade_ticks);

typedef struct PartType09Data {
    int timer; /* 0x00 */
    int pad_04; /* 0x04 */
    float rot_speed; /* 0x08 */
    float angle; /* 0x0C */
    int max_alpha; /* 0x10 */
} PartType09Data;

/* Type 9: turns, and fades in and out in the first and the last quarter of its life. */
void update_rotating_gray_particle(Particle *part) {
    PartType09Data *data = (PartType09Data *)part->data;
    int alpha;
    if (fast_dec_timer(data)) {
        KillPart(part);
        return;
    }
    data->angle = FastAddRots(data->angle, data->rot_speed);
    part->spin = truncate_float_to_s32_r(data->angle * 128.0f / DEG(180)) - 128;
    if (scale_ticks(rotating_gray_particle_fade_ticks) * 3 / 4 < data->timer) {
        int life = scale_ticks(rotating_gray_particle_fade_ticks);
        alpha = data->max_alpha * (life - data->timer) / (scale_ticks(rotating_gray_particle_fade_ticks) / 4);
    } else if (data->timer < scale_ticks(rotating_gray_particle_fade_ticks) / 4) {
        alpha = data->max_alpha * data->timer / (scale_ticks(rotating_gray_particle_fade_ticks) / 4);
    } else {
        alpha = data->max_alpha;
    }
    part->color = (alpha << 24) + (part->blend == PART_ADDS ? 0x4F4F4F : 0x7F7F7F);
}

typedef struct PartType10Data {
    Vec4 vel; /* 0x00 */
    u8 pad_10[8]; /* 0x10 */
    f32 blue; /* 0x18: blue channel, rises to 0.225 */
    f32 alpha; /* 0x1C: fades out, kills the particle at 0 */
} PartType10Data;

/* Type 10: grows, slows down, fades out and becomes more blue. */
void update_blue_shift_particle(Particle *part) {
    PartType10Data *data = (PartType10Data *)part->data;
    int blue;
    float time;

    data->alpha += frame_scale * -0.04f;
    if (data->alpha <= 0.0f || FastDecTimer(&part->timer) != 0) {
        KillPart(part);
        return;
    }
    time = frame_scale;
    part->size += time * 12000.0f;
    if (data->blue < 0.225f) {
        data->blue += time * 0.0484f;
    }
    blue = truncate_float_to_s32_r(data->blue * 255.0f) & 255;
    part->color = (part->color & 0xFFFF) | (blue << 16) | (truncate_float_to_s32_r(data->alpha * 255.0f) << 24);
    FastVecAdd(&part->pos, &part->pos, &data->vel);
    FastVecScale(&data->vel, &data->vel, frame_scale * -0.10000002384185791f + 1.0f);
    part->spin--;
}

extern float cpu_frame_load MACRO_ADDR;
extern float level_draw_frame_load MACRO_ADDR;
typedef struct PartType11Data {
    Vec3f vel; /* 0x00 */
    float speed_factor; /* 0x0C */
    int color_start; /* 0x10 */
    int color_end; /* 0x14 */
    unsigned char smoke_timer; /* 0x18 */
    unsigned char flags; /* 0x19 FIRE_* */
    unsigned char branches; /* 0x1A how often it was split; not after 2 */
    unsigned char max_timer; /* 0x1B */
    float size; /* 0x1C */
} PartType11Data;

#define FIRE_IS_SMOKE 1 /* its second life */
#define FIRE_LIVES_TWICE 2
#define FIRE_RISES 4
#define FIRE_LONG_SMOKE 8

/* Type 11: a part of an explosion. It flies in a random direction at `speed`, added to vel, splits in five twice, and
   then becomes smoke. Some are left out when the frames take too long. */
void spawn_fire_particle(void *pos, void *vel, int color_start, int color_end, int life, int smoke_life, int branches,
                         float size, int flags, float speed) {
    Particle *part;
    PartType11Data *data;
    Vec4 way;
    Vec4 random;

    if (0 == life) {
        return;
    }
    if (0.85f < cpu_frame_load || 0.85f < level_draw_frame_load) {
        if (random_integer_below(3) == 0) {
            return;
        }
    }
    if (0.9f < cpu_frame_load || 0.9f < level_draw_frame_load) {
        if (random_integer_below(2) == 0) {
            return;
        }
    }
    if (1.0f < cpu_frame_load || 1.0f < level_draw_frame_load) {
        if (random_integer_below(1) == 0) {
            return;
        }
    }
    part = (Particle *)create_part(PART_TYPE_FIRE);
    if (part == 0) {
        return;
    }
    qcopy(&part->pos, pos);
    part->color = color_start;
    part->unk_09 = truncate_float_to_s32_r(4.0f) - 96;
    part->blend = (random_integer_below(100) < 20) ? PART_BLENDS : PART_ADDS;
    part->unk_01 = 0;
    data = (PartType11Data *)part->data;
    *(int *)&part->size = 0;
    part->spin = func_001160D8();
    part->texture = *part_type_textures[PART_TYPE_FIRE];
    random.q = 0;
    random.f[0] = random_float_between(-1.0f, 1.0f);
    random.f[1] = random_float_between(-1.0f, 1.0f);
    random.f[2] = random_float_between(-1.0f, 1.0f);
    way.q = random.q;
    vec_scale_to_length(&way, &way, speed);
    FastVecAdd(data, vel, &way);
    data->speed_factor = speed * 0.75f;
    part->timer = life;
    data->max_timer = life;
    data->smoke_timer = smoke_life;
    data->size = size;
    data->color_start = color_start;
    data->color_end = color_end;
    data->branches = branches;
    data->flags = flags;
}

extern float g_frame_time_sq MACRO_ADDR;
extern float cpu_frame_load MACRO_ADDR;

/* Type 11. Its size goes up fast and down slowly: it is a solution of a quadratic equation for the time. */
void update_fire_particle(Particle *part) {
    PartType11Data *data = (PartType11Data *)part->data;
    (*(char *)&part->spin)++;
    if ((data->flags ^ FIRE_IS_SMOKE) & FIRE_IS_SMOKE) {
        int i;
        FastVecAdd(&part->pos, &part->pos, data);
        if (data->flags & FIRE_RISES) {
            data->vel.z += g_frame_time_sq * 9.8f;
        }
        {
            float slow = 0.8f;
            if (data->flags & FIRE_LIVES_TWICE)
                slow = 0.6f;
            FastVecScale(data, data, slow);
        }
        if (part->timer == truncate_float_to_s32_r((float)data->max_timer * 0.85f) && data->branches < 2 &&
            !(data->flags & FIRE_RISES)) {
            for (i = 4; i >= 0; i--) {
                int life = truncate_float_to_s32_r((float)data->max_timer * random_float_between(0.9f, 1.1f));
                int smoke_life = data->smoke_timer;
                float speed_part = random_float_between(0.85f, 1.0f);
                spawn_fire_particle(&part->pos, data, data->color_start, data->color_end, life, smoke_life,
                                    data->branches + 1, data->size, data->flags, data->speed_factor * speed_part);
            }
        }
        if (!(data->flags & FIRE_RISES)) {
            float size = data->size;
            float max_life = IntToFloat(data->max_timer);
            float b = (max_life * 8.0f - max_life * 3.0f * size) / (size * 8.0f * size + size * 8.0f);
            float c = (max_life * 3.0f + b * 8.0f * size) / (size * -8.0f);
            float left = IntToFloat(part->timer);
            float slow = square_root(b * b - c * 4.0f * (max_life - left));
            float second = (-b + slow) / (c + c);
            float first = (-b - slow) / (c + c);
            float distance;
            if (first < second)
                part->size = second;
            else
                part->size = first;
            distance = fast_vec_dist(&part->pos, g_debug_camera);
            if (distance < 10.0f) {
                part->size *= distance * 0.075f + 0.25f;
            }
        }
        if (data->flags & FIRE_LIVES_TWICE) {
            part->color = FastTweenColor(data->color_start, 0xFFFFFFF, (float)part->timer / (float)data->max_timer);
        } else {
            part->color =
                FastTweenColor(data->color_end, data->color_start, (float)part->timer / (float)data->max_timer);
        }
        fast_subtract_rotations_cf(&data->smoke_timer);
        if (FastDecTimer(&part->timer)) {
            if (data->flags & FIRE_LIVES_TWICE) {
                int life = data->max_timer * 3;
                part->timer = life;
                data->max_timer = life;
                data->flags = (data->flags & (255 - FIRE_LIVES_TWICE)) | FIRE_RISES;
                vec_scale_to_length(data, data, data->speed_factor * random_float_between(1.6f, 2.0f));
            } else {
                int life2;
                data->color_start = data->color_end;
                data->color_end = ((unsigned char)*(char *)&part->blend == PART_ADDS) ? 0 : 0xF2F3F3F;
                data->flags |= FIRE_IS_SMOKE;
                life2 = random_int_between(data->max_timer * 2, data->max_timer * 3);
                if (data->flags & FIRE_LONG_SMOKE)
                    life2 *= 5;
                data->max_timer = life2;
                part->timer = (unsigned char)life2;
            }
        }
    } else {
        int fade_start = truncate_float_to_s32_r((float)data->max_timer * 0.75f) + 1;
        int fade_in = truncate_float_to_s32_r((float)data->max_timer * 0.25f) + 1;
        int life;
        data->vel.z += g_frame_time_sq * 3.0f;
        FastVecAdd(&part->pos, &part->pos, data);
        FastVecScale(data, data, 0.98f);
        life = part->timer;
        if (fade_start < life) {
            part->color =
                FastTweenColor(data->color_end, data->color_start, (float)(life - fade_start) / (float)fade_in);
        } else if ((unsigned char)*(char *)&part->blend == PART_ADDS) {
            part->timer = 0;
        } else {
            part->color = (part->color & PART_RGB) | ((life * 15 / fade_start) << 24);
        }
        if (cpu_frame_load > 1.0f)
            FastDecTimer(&part->timer);
        if (FastDecTimer(&part->timer))
            KillPart(part);
    }
}

extern int truncate_float_to_s32(float);

extern int spin_particle_start_color_from SDATA(spin_particle_start_color_from);
extern int spin_particle_start_color_to SDATA(spin_particle_start_color_to);
extern int spin_particle_end_color_from SDATA(spin_particle_end_color_from);
extern int spin_particle_end_color_to SDATA(spin_particle_end_color_to);
extern float spin_particle_start_size SDATA(spin_particle_start_size);
extern int spin_particle_life_min SDATA(spin_particle_life_min);
extern int spin_particle_life_max SDATA(spin_particle_life_max);
extern int spin_particle_alt_start_color_from SDATA(spin_particle_alt_start_color_from);
extern int spin_particle_alt_start_color_to SDATA(spin_particle_alt_start_color_to);
extern int spin_particle_alt_end_color_from SDATA(spin_particle_alt_end_color_from);
extern int spin_particle_alt_end_color_to SDATA(spin_particle_alt_end_color_to);
extern float spin_particle_alt_start_size SDATA(spin_particle_alt_start_size);
extern int spin_particle_alt_life_min SDATA(spin_particle_alt_life_min);
extern int spin_particle_alt_life_max SDATA(spin_particle_alt_life_max);
extern unsigned char gold_weapon_purchased[];

typedef struct PartType12Data {
    Vec3f vel; /* 0x00 */
    float pad_0C; /* 0x0C */
    float size; /* 0x10 */
    int color_start; /* 0x14 */
    int color_end; /* 0x18 */
    unsigned char pad_1C; /* 0x1C */
    unsigned char max_timer; /* 0x1D */
    signed char spin_rate; /* 0x1E */
    unsigned char flags; /* 0x1F FLAME_* */
} PartType12Data;

#define FLAME_SMALL 1 /* it uses the spin_particle_alt_* values */
#define FLAME_OF_PYROCITOR 4 /* green and longer with the gold one */
#define FLAME_SIZE 210000.0f /* Particle.size for a size of 1 */

/* Type 12: a flame. KEPT: the data as bytes.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering/00269290.c, FUN_L00_0026b230. */
unsigned char *spawn_flame_particle(void *pos, void *vel, unsigned char flags, float size) {
    void *place = pos;
    Particle *part = (Particle *)create_part2(PART_TYPE_FLAME, 0);
    if (part) {
        PartType12Data *data = (PartType12Data *)part->data;
        qcopy(&part->pos, place);
        qcopy(data, vel);
        if (flags & FLAME_SMALL) {
            float one = 1.0f;
            float zero = 0.0f;
            float size_now = (spin_particle_alt_start_size);
            float max = (float)(spin_particle_alt_life_max);
            float min = (float)(spin_particle_alt_life_min);
            part->color = (spin_particle_alt_start_color_from);
            part->size = size_now * FLAME_SIZE;
            part->timer = truncate_float_to_s32(multiply_global_factor(random_float_between(min, max)));
            data->color_start = FastTweenColor((spin_particle_alt_start_color_from), (spin_particle_alt_start_color_to),
                                               random_float_between(zero, one));
            data->color_end = FastTweenColor((spin_particle_alt_end_color_from), (spin_particle_alt_end_color_to),
                                             random_float_between(zero, one));
            {
                unsigned char picture = *part_type_textures[PART_TYPE_HALO];
                part->blend = PART_ADDS;
                part->texture = picture;
            }
        } else {
            int gold_offset = 0;
            float one = 1.0f;
            float zero = 0.0f;
            float size_now = (spin_particle_start_size);
            float max = (float)(spin_particle_life_max);
            float min = (float)(spin_particle_life_min);
            part->color = (spin_particle_start_color_from);
            part->size = size_now * FLAME_SIZE;
            part->timer = truncate_float_to_s32(multiply_global_factor(random_float_between(min, max)));
            data->color_start = FastTweenColor((spin_particle_start_color_from), (spin_particle_start_color_to),
                                               random_float_between(zero, one));
            data->color_end = FastTweenColor((spin_particle_end_color_from), (spin_particle_end_color_to),
                                             random_float_between(zero, one));
            if (flags & FLAME_OF_PYROCITOR) {
                gold_offset = 8;
                if (!gold_weapon_purchased[ITEM_PYROCITOR])
                    gold_offset = 0;
            }
            part->texture = part_type_textures[PART_TYPE_FLAME][random_integer_below(8) + gold_offset];
            part->blend = PART_BLENDS;
        }
        part->unk_09 = truncate_float_to_s32(4.0f) + 64;
        part->unk_01 = 0;
        part->spin = random_integer_below(255);
        data->spin_rate = truncate_float_to_s32(randf_sym(1.0f, 4.0f));
        data->size = size;
        data->flags = flags;
        if (flags & FLAME_OF_PYROCITOR) {
            part->timer = part->timer * (gold_weapon_purchased[ITEM_PYROCITOR] + 2) / 2;
            swap_packed_color_channels(part->color, gold_weapon_purchased[ITEM_PYROCITOR]);
            swap_packed_color_channels(data->color_start, gold_weapon_purchased[ITEM_PYROCITOR]);
            swap_packed_color_channels(data->color_end, gold_weapon_purchased[ITEM_PYROCITOR]);
        }
        data->max_timer = *(unsigned char *)&part->timer;
    }
    return (unsigned char *)part;
}

extern unsigned char screen_globals_base[];
extern float g_frame_time MACRO_ADDR;
extern float spin_particle_speed_decay SDATA(spin_particle_speed_decay);
extern float spin_particle_rise_speed SDATA(spin_particle_rise_speed);
extern float spin_particle_alt_end_size SDATA(spin_particle_alt_end_size);
extern float spin_particle_end_size SDATA(spin_particle_end_size);

/* Type 12. It slows down, rises, and dies sooner when it stands still or leaves the level. */
void update_flame_particle(Particle *part) {
    PartType12Data *data = (PartType12Data *)part->data;
    float speed;
    float gold_size = 1.0f;
    float left;
    part->spin = part->spin + data->spin_rate;
    if (data->flags & FLAME_OF_PYROCITOR) {
        gold_size = IntToFloat(VIA_BASE_gold_weapon_purchased[ITEM_PYROCITOR]) * 0.5f + gold_size;
    }
    FastVecAdd(&part->pos, &part->pos, data);
    speed = -FastVecLength(data);
    ApproachWithVelocity(&data->size, &speed, 0.0f, 0.0f, spin_particle_speed_decay * g_frame_time_sq, speed);
    vec_scale_to_length(data, data, -speed);
    part->pos.f[2] = part->pos.f[2] + spin_particle_rise_speed * g_frame_time;
    left = IntToFloat(part->timer) / IntToFloat(data->max_timer);
    if (data->flags & FLAME_SMALL) {
        float end_size = spin_particle_alt_end_size * gold_size;
        part->size = ((spin_particle_alt_start_size - end_size) * left + end_size) * FLAME_SIZE;
    } else {
        float end_size = spin_particle_end_size * gold_size;
        part->size = ((spin_particle_start_size - end_size) * left + end_size) * FLAME_SIZE;
    }
    part->color = FastTweenColor(data->color_end, data->color_start, left);
    if (part->timer < scale_ticks(15)) {
        float timer = IntToFloat(part->timer);
        float fade = timer / IntToFloat(scale_ticks(10));
        part->color = FastTweenColor(part->color & PART_RGB, part->color, fade);
    }
    if (part->pos.f[0] < 2.0f || part->pos.f[0] > 1021.0f || part->pos.f[1] < 2.0f || part->pos.f[1] > 1021.0f ||
        part->pos.f[2] < 2.0f || part->pos.f[2] > 1021.0f || FastDecTimer(&part->timer) != 0) {
        KillPart(part);
    } else if (data->size < 0.01f) {
        part->timer = part->timer - 1;
    }
}

typedef struct PartType13Data {
    u8 pad_0[4];
    s32 state; /* 0x04: 0 = fade in, 1 = fade out */
    s32 spin_speed; /* 0x08 only the low byte counts */
    f32 size_scale; /* 0x0C */
    f32 vel_z; /* 0x10 */
    s32 base_color; /* 0x14 */
} PartType13Data;

/* Type 13: a light near a place (up to `range` away from it in x, y and z) that turns, rises and changes its size by
   a factor between two each frame. */
unsigned char *spawn_twinkle_particle(void *pos, int spin, int color, float range, float size_factor_min,
                                      float size_factor_max, float rise, float size) {
    Particle *part = (Particle *)create_part(PART_TYPE_TWINKLE);
    PartType13Data *data;
    if (part != 0) {
        qcopy(&part->pos, pos);
        data = (PartType13Data *)part->data;
        part->color = color;
        part->unk_09 = truncate_float_to_s32_r(4.0f) + 64;
        part->blend = PART_ADDS;
        part->unk_01 = 0;
        part->size = size;
        part->spin = 0;
        part->texture = *part_type_textures[PART_TYPE_TWINKLE];
        part->pos.f[0] += randf_sym(0.0f, range);
        part->pos.f[1] += randf_sym(0.0f, range);
        part->pos.f[2] += randf_sym(0.0f, range);
        part->timer = scale_ticks(10);
        data->state = 0;
        if (random_integer_below(2)) {
            data->spin_speed = spin;
        } else {
            data->spin_speed = -spin;
        }
        data->base_color = color & PART_RGB;
        data->size_scale = random_float_between(size_factor_min, size_factor_max);
        data->vel_z = rise;
    }
    return (unsigned char *)part;
}

/* Type 13: fades in for 10 ticks and out for 30. */
void update_twinkle_particle(Particle *part) {
    PartType13Data *data = (PartType13Data *)part->data;
    part->spin += data->spin_speed;
    part->pos.f[2] += data->vel_z;
    part->size *= data->size_scale;
    if (data->state == 0) {
        if (FastDecTimer(&part->timer)) {
            data->state = 1;
            part->timer = scale_ticks(30);
            part->color = data->base_color | 0x7F000000;
        } else {
            int ticks = scale_ticks(10);
            int ticks2 = scale_ticks(10);
            int value = truncate_float_to_s32_r((float)(ticks - part->timer) * (96.0f / (float)ticks2));
            part->color = ((value + 32) << 24) | data->base_color;
        }
    } else {
        if (FastDecTimer(&part->timer)) {
            KillPart(part);
        } else {
            int value = scale_ticks(30);
            value = truncate_float_to_s32_r((float)part->timer * (127.0f / (float)value));
            part->color = (value << 24) | data->base_color;
        }
    }
}

typedef struct PartType14Data {
    s8 spin_speed; /* 0x00 */
    u8 pad[3]; /* 0x01 */
    s32 state; /* 0x04: 0 on its moby, else it fades out */
    Moby *target; /* 0x08 */
} PartType14Data;

/* Type 14: a light on a moby, a little towards the camera, until it has to go. */
void update_attached_particle(Particle *part) {
    float to_camera[4];
    PartType14Data *data = (PartType14Data *)part->data;
    char *pos;
    part->spin += data->spin_speed;
    if (data->state == 0) {
        pos = (char *)&part->pos;
        qcopy(pos, &data->target->pos);
        FastVecSub(to_camera, g_debug_camera, pos);
        vec_scale_to_length(to_camera, to_camera, 0.01f);
        FastVecAdd(pos, pos, to_camera);
    } else if (FastDecTimer(&part->timer)) {
        KillPart(part);
    } else {
        float factor = 127.0f / (float)scale_ticks(6);
        int alpha = truncate_float_to_s32_r((float)part->timer * factor);
        part->color = (alpha << 24) | PART_RGB;
    }
}

typedef struct PartType15Data {
    Vec3f vel; /* 0x00 */
    float pad_0C; /* 0x0C */
    int color_start; /* 0x10 */
    int color_end; /* 0x14 */
    short max_timer; /* 0x18 */
    short has_trail; /* 0x1A it leaves smaller ones behind */
    float base_size; /* 0x1C */
} PartType15Data;

/* Type 15: a spark that falls and becomes smaller. -1 for the texture and the blend are the normal ones. */
void *spawn_falling_spark_particle(void *pos, void *vel, int color_start, int color_end, int life, int has_trail,
                                   int texture, int blend, float size) {
    Particle *part;
    PartType15Data *data;
    if (life == 0)
        return 0;
    part = (Particle *)create_part(PART_TYPE_FALLING_SPARK);
    if (part != 0) {
        qcopy(&part->pos, pos);
        part->color = color_start;
        part->unk_09 = truncate_float_to_s32_r(4.0f) - 96;
        if (blend != -1) {
            part->blend = blend;
        } else {
            part->blend = PART_ADDS;
        }
        part->unk_01 = 0;
        part->size = size;
        part->spin = func_001160D8();
        if (texture == -1) {
            part->texture = *part_type_textures[PART_TYPE_FALLING_SPARK];
        } else {
            part->texture = texture;
        }
        data = (PartType15Data *)part->data;
        part->timer = life;
        data->max_timer = life;
        data->base_size = size;
        data->color_start = color_start;
        data->color_end = color_end;
        data->has_trail = has_trail;
        qcopy(data, vel);
    }
    return (char *)part;
}

extern float g_frame_time_sq_r __asm__("D_0015EE70") MACRO_ADDR;
extern int level_frame_counter_r __asm__("D_L00_0015F6B0") MACRO_ADDR;

extern unsigned char *spawn_falling_spark_particle_r(void *, void *, int, int, int, float, int, int,
                                                     int) __asm__("func_L00_0026CA10");
/* Type 15.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/rendering_00269290.c, FUN_L00_0026bca8. */
void update_falling_spark_particle(Particle *part) {
    Vec4 unused, way, random;
    PartType15Data *data = (PartType15Data *)part->data;
    unsigned char *pos;
    float value, value2;
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
        return;
    }
    pos = (unsigned char *)&part->pos;
    value = IntToFloat(part->timer);
    value2 = IntToFloat(data->max_timer);
    value *= data->base_size;
    value /= value2;
    part->size = value;
    value = IntToFloat(part->timer);
    part->color = blend_color(data->color_end, data->color_start, value / IntToFloat(data->max_timer));
    FastVecAdd(pos, pos, data);
    data->vel.z -= g_frame_time_sq_r * 14.6f;
    qcopy(&unused, pos);
    if (data->has_trail && (level_frame_counter_r & 1)) {
        random.q = 0;
        random.f[0] = random_float_between(-1.0f, 1.0f);
        random.f[1] = random_float_between(-1.0f, 1.0f);
        random.f[2] = random_float_between(-1.0f, 1.0f);
        way.q = random.q;
        value2 = FastVecLength(data);
        vec_scale_to_length(&way, &way, value2 * random_float_between(0.15f, 0.25f));
        FastVecAdd(&way, &way, data);
        FastVecScale(&way, &way, random_float_between(0.75f, 0.95f));
        spawn_falling_spark_particle_r(pos, &way, part->color, data->color_end, scale_ticks(random_int_between(15, 30)),
                                       part->size, 0, part->texture, part->blend);
    } else {
        FastVecScale(data, data, 0.96f);
    }
}

extern float cpu_frame_load MACRO_ADDR;

typedef struct PartType16Data {
    float vel[4]; /* w: the height where it lands */
    int color_start; /* 0x10 */
    int color_end;
    short life; /* 0x18 */
    short kind; /* 0x1A DEBRIS_* */
    float size; /* 0x1C */
} PartType16Data;

#define DEBRIS_SMOKES 1 /* where it lands it makes one of kind 3 */
#define DEBRIS_SMOKE 3 /* it rises */

/* Type 16: a piece that flies away and falls; it lands half a metre under its start. Some are left out when the
   frames take too long. */
char *spawn_debris_particle(float size, char *pos, char *vel, int color_start, int color_end, int life, int kind) {
    Particle *part;
    PartType16Data *data;
    int value;
    unsigned char *textures;
    unsigned char *texture;
    if (life == 0)
        return 0;
    if (cpu_frame_load > 0.9f && random_integer_below(3) == 0)
        return 0;
    if (cpu_frame_load > 0.95f && random_integer_below(2) == 0)
        return 0;
    if (cpu_frame_load > 1.0f && random_integer_below(1) == 0)
        return 0;
    part = (Particle *)create_part(PART_TYPE_DEBRIS);
    if (part != 0) {
        qcopy(&part->pos, pos);
        part->color = color_start;
        value = truncate_float_to_s32_r(4.0f);
        part->unk_01 = 0;
        part->size = size;
        part->blend = PART_BLENDS;
        part->unk_09 = value + 64;
        part->spin = func_001160D8();
        data = (PartType16Data *)part->data;
        textures = part_type_textures[PART_TYPE_DEBRIS];
        texture = textures + kind;
        if (kind == DEBRIS_SMOKE)
            texture = textures;
        part->texture = *texture;
        part->timer = life;
        data->life = life;
        data->size = size;
        data->color_start = color_start;
        data->color_end = color_end;
        data->kind = kind;
        qcopy(data, vel);
        data->vel[3] = ((float *)pos)[2] - 0.5f;
    }
    return (char *)part;
}

extern float cpu_frame_load_r __asm__("D_L00_0015F6B4") MACRO_ADDR;
extern char g_debug_camera_r[] __asm__("D_L00_00166EC0");

extern int truncate_float_to_s32_r2(float) __asm__("func_001FA898");

extern void spawn_debris_particle_r(void *, void *, int, int, float, int, int) __asm__("func_L00_0026CD70");

/* Type 16: fades out near the camera and at the end. */
void update_debris_particle(Particle *part) {
    float unused[4];
    float gravity[4] = {g_frame_time_sq_r * 4.8f, g_frame_time_sq_r * 24.5f, g_frame_time_sq_r * 9.8f,
                        -(g_frame_time_sq_r * 0.24f)};
    PartType16Data *data = (PartType16Data *)part->data;
    int alpha, life, kind;
    float distance;

    if (data->kind == DEBRIS_SMOKE && cpu_frame_load_r > 0.95f)
        FastDecTimer(&part->timer);
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
        return;
    }
    {
        float timer = IntToFloat(part->timer);
        part->color = blend_color(data->color_end, data->color_start, timer / IntToFloat(data->life));
        alpha = part->color >> 24;
        distance = fast_vec_dist(&part->pos, g_debug_camera_r);
        if (part->timer < scale_ticks(6))
            alpha = alpha * part->timer / scale_ticks(6);
        if (distance < 4.0f) {
            KillPart(part);
            return;
        }
        if (distance < 8.0f)
            alpha = truncate_float_to_s32_r2(IntToFloat(alpha) * (distance - 4.0f) * 0.25f);
        part->color = (alpha << 24) | (part->color & PART_RGB);
        FastVecAdd(&part->pos, &part->pos, data);
        kind = data->kind;
        data->vel[2] -= gravity[kind];
        qcopy(unused, &part->pos);
        if (part->pos.f[2] < data->vel[3]) {
            if (kind == DEBRIS_SMOKES) {
                int smoke_color, smoke_end_color, min_life;
                smoke_color = blend_color(0x7F000000, 0x7F182030, random_float_between(0.25f, 1.0f));
                smoke_end_color = blend_color(0, 0x5F5F5F, random_float_between(0.5f, 1.0f));
                data->vel[2] = 0;
                distance = random_float_between(200000.0f, 300000.0f);
                min_life = scale_ticks(90);
                life = random_int_between(min_life, scale_ticks(150));
                spawn_debris_particle_r(&part->pos, data, smoke_color, smoke_end_color, distance, life, DEBRIS_SMOKE);
            }
            KillPart(part);
        } else
            part->spin++;
    }
}

typedef struct PartType18Data {
    f32 unk0;
    f32 alpha; /* 0x04 */
    f32 turn; /* 0x08: 0 to 1 */
    f32 direction; /* 0x0C: of the alpha, 1 or -1 */
} PartType18Data;

extern int truncate_float_to_s32(float);

/* Type 18: dust near a place of something, which has the matrix `mat`.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_00269290.c, FUN_L00_0026c3d0. */
void spawn_sinking_dust_particle(void *pos, VecQuad *mat) {
    Particle *part = (Particle *)create_part(PART_TYPE_SINKING_DUST);
    if (part) {
        PartType18Data *data = (PartType18Data *)part->data;
        VecQuad offset[1];
        float local[4] __attribute__((aligned(16)));
        VecQuad rotation[4];
        qzero(&rotation[3]);
        rotation[0] = mat[0];
        rotation[1] = mat[1];
        rotation[2] = mat[2];
        local[0] = random_float_between(-0.1f, 0.1f);
        local[1] = random_float_between(-0.3f, 0.3f);
        local[2] = random_float_between(-0.3f, 0.3f);
        transform_vector(offset, local, rotation);
        FastVecAdd(&part->pos, offset, pos);
        part->color = 0x806040;
        part->unk_09 = truncate_float_to_s32(4.0f) + 64;
        part->unk_01 = 0;
        part->blend = PART_ADDS;
        part->spin = func_001160D8();
        part->texture = *part_type_textures[PART_TYPE_SINKING_DUST];
        data->alpha = 0.08f;
        part->size = random_float_between(27993.002f, 49980.0f);
        part->timer = scale_ticks(210);
        data->direction = 1.0f;
    }
}

extern float frame_scale_far __asm__("D_0015EE60") MACRO_ADDR;
extern float frame_scale_alias SDATA(frame_scale_alias);

/* Type 18: fades in to 0.22 and out again while it grows, turns and sinks.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/rendering_00269290.c, FUN_L00_0026c558. */
void update_sinking_dust_particle(Particle *part) {
    PartType18Data *data = (PartType18Data *)part->data;
    float back, turn;
    int alpha;
    data->alpha += frame_scale_far * 0.013f * data->direction;
    if (data->alpha <= 0.0f || FastDecTimer(&part->timer)) {
        KillPart(part);
        return;
    }
    if (data->alpha >= 0.22f) {
        back = -data->direction;
        data->alpha += frame_scale_alias * 0.013f * back;
        data->direction = back;
    }
    part->size += frame_scale_far * 8190.0f;
    alpha = truncate_float_to_s32_r(data->alpha * 255.0f) << 24;
    turn = frame_scale_far * 0.012f;
    part->color = (part->color & PART_RGB) | alpha;
    data->turn += turn;
    if (data->turn > 1.0f)
        data->turn -= 1.0f;
    part->spin = (int)(data->turn * 255.0f);
    part->pos.f[2] -= 0.02f;
}

/* Type 19 as a whole: its struct is not only of the data. */
typedef struct StreakParticle {
    u8 unk_00;
    u8 is_streak; /* 0x01: 3 (assumed) */
    u8 texture;
    u8 blend;
    s32 color; /* 0x04 */
    u8 spin;
    u8 unk_09;
    s16 timer;
    s32 end_color; /* 0x0C */
    Vec4 pos; /* 0x10 */
    Vec4 end; /* 0x20 (w of both places: the width, assumed) */
    Vec4 vel; /* 0x30 */
} StreakParticle;

/* Type 19: a line from its place to two steps behind it. */
void spawn_streak_particle(char *pos, char *vel) {
    StreakParticle *part = (StreakParticle *)create_part(PART_TYPE_STREAK);
    int color;
    if (part) {
        color = (random_integer_below(6) * 6 + 64) | 0x78404000;
        part->color = color;
        part->end_color = color;
        part->unk_09 = truncate_float_to_s32_r(2.0f) + 32;
        part->blend = PART_ADDS;
        part->is_streak = 3;
        part->texture = *part_type_textures[PART_TYPE_STREAK];
        qcopy(&part->pos, pos);
        qcopy(&part->vel, vel);
        FastVecSub(&part->end, pos, &part->vel);
        FastVecSub(&part->end, &part->end, &part->vel);
        part->pos.f[3] = 0.09f;
        part->end.f[3] = 0.5f;
    }
}

/* Type 19: 6 of 255 less alpha each frame; it is gone below 0. */
void update_streak_particle(StreakParticle *part) {
    int color;
    FastVecAdd(&part->pos, &part->pos, &part->vel);
    FastVecAdd(&part->end, &part->end, &part->vel);
    color = part->color + 0xFA000000;
    part->color = color;
    part->end_color = color;
    if (color < 0)
        KillPart(part);
}

typedef struct {
    VecQuad row[3];
} Rows3;

typedef struct PartType20Data {
    Rows3 *matrix; /* 0x00: it turns around the x axis of this */
    f32 alpha; /* 0x04 */
    f32 turn; /* 0x08: 0 to 1 */
    f32 direction; /* 0x0C: of the alpha, 1 or -1 */
    f32 radius; /* 0x10 */
    f32 angle; /* 0x14 */
    Moby *target; /* 0x18 */
    f32 speed; /* 0x1C */
} PartType20Data;
extern f32 frame_scale MACRO_ADDR;

s32 truncate_float_to_s32(f32);

/* Type 20: flies to a moby faster and faster, in a spiral that gets narrower, and is gone when it is behind that
   moby.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_00269290.c, FUN_L00_0026c860. */
void update_spiraling_particle(Particle *part) {
    PartType20Data *data = (PartType20Data *)part->data;
    Vec4A target, step, offset;
    VecQuad mat[4];
    if (data->radius != 0.0f) {
        f32 zero = 0.0f;
        mat[0] = data->matrix->row[0];
        mat[1] = data->matrix->row[1];
        mat[2] = data->matrix->row[2];
        step.y = FastSin(data->angle) * data->radius;
        step.z = FastCos(data->angle) * data->radius;
        step.x = zero;
        step.w = zero;
        transform_vector(&offset, &step, mat);
        FastVecSub(&part->pos, &part->pos, &offset);
        data->speed += frame_scale * 0.06001f;
        moby_point_position(data->target, 0, &target);
        FastVecSub(&step, &target, &part->pos);
        vec_scale_to_length(&step, &step, data->speed);
        FastVecAdd(&part->pos, &part->pos, &step);
        data->angle = FastAddRots(data->angle, frame_scale * DEG(30));
        data->radius *= frame_scale * -0.100000024f + 1.0f;
        step.y = FastSin(data->angle) * data->radius;
        step.z = FastCos(data->angle) * data->radius;
        step.x = zero;
        step.w = zero;
        transform_vector(&offset, &step, mat);
        FastVecAdd(&part->pos, &part->pos, &offset);
        if (zero < compute_transformed_delta_component(&target, &data->target->rot_row0, &part->pos, 1)) {
            KillPart(part);
            return;
        }
    }
    data->alpha += frame_scale * 0.011f * data->direction;
    if (data->alpha <= 0.0f || FastDecTimer(&part->timer)) {
        KillPart(part);
        return;
    }
    if (1.0f <= data->alpha) {
        data->direction = -data->direction;
        data->alpha += frame_scale * 0.011f * data->direction;
    }
    part->size += frame_scale * -2940.0f;
    part->color = (part->color & PART_RGB) | (truncate_float_to_s32(data->alpha * 255.0f) << 24);
    data->turn += frame_scale * 0.006f;
    if (1.0f < data->turn)
        data->turn -= 1.0f;
    part->spin = data->turn * 255.0f;
}

typedef struct PartType21Data {
    Vec4 vel; /* 0x00: velocity; vel.f[2] lowered each frame */
    s32 color_start; /* 0x10 */
    s32 color_end; /* 0x14 */
    s16 max_life; /* 0x18 */
    s16 splits; /* 0x1A: it throws off small ones */
    f32 base_scale; /* 0x1C */
} PartType21Data;

/* Type 21: a spark that flies and becomes smaller until it is gone. */
char *spawn_spark_particle(void *pos, void *dir, int color, int end_color, int life, int splits, float size) {
    Particle *part;
    PartType21Data *data;
    int value;
    if (life == 0)
        return 0;
    part = (Particle *)create_part(PART_TYPE_SPARK);
    if (part) {
        qcopy(&part->pos, pos);
        part->color = color;
        value = truncate_float_to_s32_r(4.0f) - 96;
        part->unk_01 = 0;
        part->size = size;
        part->blend = PART_ADDS;
        part->unk_09 = value;
        part->spin = func_001160D8();
        data = (PartType21Data *)part->data;
        part->texture = *part_type_textures[PART_TYPE_SPARK];
        part->timer = life;
        data->max_life = life;
        data->base_scale = size;
        data->color_start = color;
        data->color_end = end_color;
        data->splits = splits;
        qcopy(&data->vel, dir);
    }
    return (char *)part;
}

extern float g_frame_scale_sq MACRO_ADDR;

/* Type 21. In every second frame one that splits throws off a small one; else it slows down.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/rendering_00269290.c, FUN_L00_0026ccb0. */
void update_spark_particle(Particle *part) {
    PartType21Data *data = (PartType21Data *)part->data;
    Vec4 *pos;
    Vec4A unused, way;
    Vec4A *small_vel;
    float speed;
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
    } else {
        pos = &part->pos;
        part->size = IntToFloat(part->timer) * data->base_scale / IntToFloat(data->max_life);
        part->color =
            blend_color(data->color_end, data->color_start, IntToFloat(part->timer) / IntToFloat(data->max_life));
        FastVecAdd(pos, pos, &data->vel);
        data->vel.f[2] -= g_frame_scale_sq * 0.001f;
        qcopy(&unused, pos);
        if (data->splits != 0 && (level_frame_counter & 1)) {
            Vec4A random = {0};
            random.x = random_float_between(-1.0f, 1.0f);
            random.y = random_float_between(-1.0f, 1.0f);
            random.z = random_float_between(-1.0f, 1.0f);
            way = random;
            speed = FastVecLength(&data->vel);
            small_vel = &way;
            vec_scale_to_length(small_vel, small_vel, speed * random_float_between(0.21f, 0.25f));
            FastVecAdd(small_vel, small_vel, &data->vel);
            FastVecScale(small_vel, small_vel, random_float_between(0.75f, 0.95f));
            spawn_spark_particle(pos, small_vel, part->color, data->color_end, scale_ticks(random_int_between(15, 20)),
                                 0, part->size);
        } else {
            FastVecScale(&data->vel, &data->vel, 0.96f);
        }
    }
}

extern float g_frame_time_sq MACRO_ADDR;

typedef struct PartType22Data {
    Vec3f vel; /* 0x00 */
    float gravity; /* 0x0C */
    int color_start; /* 0x10 */
    int color_end; /* 0x14 */
    short max_timer; /* 0x18 */
    short pad_1A; /* 0x1A */
    float size_step; /* 0x1C in each frame */
} PartType22Data;

/* Type 22: starts with a fifth of its size and grows to it, flies, falls and changes its colour. Its update function
   is in another file. */
void spawn_growing_particle(void *pos, void *vel, int color_start, int color_end, int life, float size) {
    Particle *part = (Particle *)create_part(PART_TYPE_GROWING);
    PartType22Data *data;
    int value;
    if (part != 0) {
        data = (PartType22Data *)part->data;
        part->color = color_start;
        value = truncate_float_to_s32_r(4.0f) + 112;
        part->unk_01 = 0;
        part->blend = PART_BLENDS;
        part->unk_09 = value;
        part->size = size * 0.2f;
        part->spin = func_001160D8();
        part->texture = *part_type_textures[PART_TYPE_GROWING];
        part->timer = life;
        data->max_timer = life;
        data->size_step = (size - part->size) / IntToFloat(life);
        data->color_start = color_start;
        data->color_end = color_end;
        qcopy(data, vel);
        qcopy(&part->pos, pos);
        data->gravity = g_frame_time_sq * 1.24f;
    }
}

typedef struct PartType23Data {
    int color; /* 0x00 */
    int state; /* 0x04 GLOW_* */
    char spin_speed; /* 0x08 */
    char pad_09; /* 0x09 */
    unsigned char max_alpha; /* 0x0A */
    unsigned char max_timer; /* 0x0B */
    float size_factor; /* 0x0C each frame */
    Vec4 vel; /* 0x10 */
} PartType23Data;

/* PartType23Data.state */
#define GLOW_FADES_IN 0 /* and then out */
#define GLOW_FADES_OUT 1
#define GLOW_FADES_OUT_FROM_MAX 2
#define GLOW_FADES_IN_TO_MAX 3 /* then 2 */

/* Type 23: a light up to `range` from a place, which flies at vel, turns by `spin` one way or the other, and changes
   its size by a factor between two. */
void *spawn_drifting_glow_particle(void *pos, int spin, void *vel, int color, float range, float size_factor_min,
                                   float size_factor_max, float size) {
    Particle *part = (Particle *)create_part(PART_TYPE_DRIFTING_GLOW);
    if (part != 0) {
        PartType23Data *data;
        qcopy(&part->pos, pos);
        part->color = color | 0x20000000;
        data = (PartType23Data *)part->data;
        part->unk_09 = truncate_float_to_s32_r(4.0f) + 112;
        part->blend = PART_ADDS;
        part->size = size;
        part->unk_01 = 0;
        part->spin = 0;
        part->texture = *part_type_textures[PART_TYPE_DRIFTING_GLOW];
        part->pos.f[0] += randf_sym(0.0f, range);
        part->pos.f[1] += randf_sym(0.0f, range);
        part->pos.f[2] += randf_sym(0.0f, range);
        part->timer = scale_ticks(10);
        data->state = GLOW_FADES_IN;
        data->color = color;
        if (random_integer_below(2) != 0) {
            *(short *)&data->spin_speed = truncate_float_to_s32_r(frame_scale * (float)spin);
        } else {
            *(short *)&data->spin_speed = truncate_float_to_s32_r((float)-spin * frame_scale);
        }
        data->size_factor = random_float_between(size_factor_min, size_factor_max);
        qcopy(&data->vel, vel);
    }
    return part;
}

/* Type 23. */
void update_drifting_glow_particle(Particle *part) {
    PartType23Data *data = (PartType23Data *)part->data;
    int state;
    float max_timer;
    int alpha;

    *(char *)&part->spin += data->spin_speed;
    FastVecAdd(&part->pos, &part->pos, &data->vel);
    part->size *= (data->size_factor - 1.0f) * frame_scale + 1.0f;
    state = data->state;
    if (state == GLOW_FADES_IN) {
        if (FastDecTimer(&part->timer)) {
            data->state = GLOW_FADES_OUT;
            part->timer = scale_ticks(20);
            part->color = data->color | 0x7F000000;
        } else {
            int a = scale_ticks(10);
            float r = 96.0f / (float)scale_ticks(10);
            alpha = truncate_float_to_s32_r((float)(a - part->timer) * r);
            part->color = ((alpha + 32) << 24) | data->color;
        }
    } else if (state == GLOW_FADES_OUT_FROM_MAX) {
        if (FastDecTimer(&part->timer)) {
            KillPart(part);
            return;
        }
        max_timer = IntToFloat(data->max_timer);
        alpha = truncate_float_to_s32_r((float)data->max_alpha * ((float)part->timer / max_timer) + 0.0f);
        part->color = (alpha << 24) | (data->color & PART_RGB);
    } else if (state == GLOW_FADES_IN_TO_MAX) {
        float fade;
        FastDecTimer(&part->timer);
        fade = IntToFloat(data->max_timer - part->timer);
        fade = fade / IntToFloat(scale_ticks(30));
        if (fade > 1.0f) {
            fade = 1.0f;
        }
        alpha = truncate_float_to_s32_r((float)data->max_alpha * fade + 0.0f);
        part->color = (alpha << 24) | (data->color & PART_RGB);
        if (data->max_timer - part->timer >= scale_ticks(30)) {
            data->max_timer -= scale_ticks(30);
            data->state = GLOW_FADES_OUT_FROM_MAX;
        }
    } else if (FastDecTimer(&part->timer)) {
        KillPart(part);
    } else {
        float r = 127.0f / (float)scale_ticks(20);
        alpha = truncate_float_to_s32_r((float)part->timer * r);
        part->color = (alpha << 24) | data->color;
    }
}

typedef struct HaloData {
    Particle *source; /* 0x00: the particle it belongs to */
    f32 size_factor; /* 0x04: its size is that of the source with this factor */
    f32 size_more; /* 0x08: and this more */
    f32 alpha; /* 0x0C: 0 to 1 */
    f32 source_alpha; /* 0x10: how much of the alpha of the source it adds */
    f32 alpha_step; /* 0x14 */
} HaloData;

/* Type 24: a light around another particle, with its place and turn. It is gone when the other is. */
void update_halo_particle(char *m) {
    Particle *part;
    HaloData *data;
    Particle *source;
    float alpha;
    u32 rgb;
    if (m == 0)
        return;
    part = (Particle *)m;
    source = ((HaloData *)part->data)->source;
    data = (HaloData *)part->data;
    if (source == 0 || (source->unk_01 & 128)) {
        KillPart(m);
        return;
    }
    qcopy(&part->pos, &source->pos);
    part->spin = source->spin;
    part->size = source->size * data->size_factor + data->size_more;
    alpha = data->alpha + data->alpha_step;
    data->alpha = alpha;
    if (alpha < 0.0f) {
        data->alpha = 0.0f;
        return;
    }
    if (1.0f < alpha)
        data->alpha = 1.0f;
    rgb = part->color & PART_RGB;
    part->color = rgb | (truncate_float_to_s32_r((IntToFloat(((unsigned char *)&data->source->color)[3]) *
                                                      (data->source_alpha * (1.0f / 256.0f)) +
                                                  data->alpha) *
                                                 256.0f)
                         << 24);
}

typedef struct PartType25Data {
    float vel[4]; /* 0x00; w: gravity, 0 for the normal one */
    float r, g, b, a; /* 0x10: the colours are negative for the second kind */
} PartType25Data;

/* Type 25: a spark that flies and stays, twice as big, where it hits something. It goes from white to red, or, with
   `is_green`, to green. */
void spawn_sticking_spark_particle(char *pos, char *vel, int is_green) {
    Particle *part = (Particle *)create_part(PART_TYPE_STICKING_SPARK);
    PartType25Data *data;
    float one;
    if (part) {
        data = (PartType25Data *)part->data;
        qcopy(&part->pos, pos);
        if (is_green == 0) {
            one = 1.0f;
            part->color = PackColorRGBA(one, one, one, 0.6f);
            data->r = one;
            data->g = one;
            data->b = one;
        } else {
            part->color = PackColorRGBA(1.0f, 1.0f, 1.0f, 0.6f);
            data->r = -1.0f;
            data->g = -1.0f;
            data->b = -1.0f;
        }
        part->unk_09 = truncate_float_to_s32_r(4.0f) + 64;
        part->unk_01 = 0;
        part->blend = PART_ADDS;
        part->size = random_float_between(5000.0f, 30000.0f);
        part->spin = 0;
        part->texture = *part_type_textures[PART_TYPE_STICKING_SPARK];
        data->a = 0.6f;
        part->timer = scale_ticks(80);
        qcopy(data, vel);
    }
}

extern VecQuad collision_hit_point_q __asm__("D_L00_00173F60") NOT_SDA;

/* Per-frame update of a fading, bouncing spark particle: moves it, bounces off geometry, dims its colour and kills it when spent. Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/rendering_00269290.c, FUN_L00_0026d700. */
extern Moby *g_hero_moby NOT_SDA;

/* Type 25. */
void update_sticking_spark_particle(Particle *part) {
    Vec4A next;
    PartType25Data *data;
    float r, g, b, time;
    int is_green;
    if (part == 0)
        return;
    data = (PartType25Data *)part->data;
    r = data->r;
    is_green = 0;
    g = data->g;
    b = data->b;
    if (r < 0.0f || g < 0.0f || b < 0.0f) {
        r = -r;
        is_green = 1;
        g = -g;
        b = -b;
    }
    data->a += frame_scale * 0.0f;
    part->size += frame_scale * -100.0f;
    FastVecAdd(&next, &part->pos, data);
    if (data->vel[0] != 0.0f || data->vel[1] != 0.0f || data->vel[2] != 0.0f) {
        if (coll_line(&part->pos, &next, 2, g_hero_moby, 0)) {
            *(VecQuad *)&part->pos = collision_hit_point_q;
            clear_u64_value(data);
            part->size += part->size;
        } else {
            *(VecQuad *)&part->pos = *(VecQuad *)&next;
            if (data->vel[3] != 0.0f)
                data->vel[2] += data->vel[3];
            else
                data->vel[2] += g_frame_scale_sq * -0.0063f;
        }
    }
    if (data->a <= 0.0f || FastDecTimer(&part->timer) || part->size < 0.0f || next.x < 0.01f || next.y < 0.01f ||
        next.z < 0.01f) {
        KillPart(part);
        return;
    }
    if (!is_green) {
        r += frame_scale * -0.01f;
        time = frame_scale;
        if (r < 0.0f)
            r = 0.0f;
        g += time * -0.03001f;
        if (g < 0.0f)
            g = 0.0f;
    } else {
        g += frame_scale * -0.01f;
        time = frame_scale;
        if (g < 0.0f)
            g = 0.0f;
        r += time * -0.03001f;
        if (r < 0.0f)
            r = 0.0f;
    }
    b += time * -0.05f;
    if (b < 0.0f)
        b = 0.0f;
    data->a += time * 0.0f;
    if (data->a < 0.0f)
        data->a = 0.0f;
    part->color = PackColorRGBA(r, g, b, data->a);
    if (is_green > 0) {
        data->r = -r;
        data->g = -g;
        data->b = -b;
    } else {
        data->r = r;
        data->g = g;
        data->b = b;
    }
    part->spin--;
}

typedef struct PartType26Data {
    Moby *moby; /* 0x00 the moby the particle is attached to */
    s16 timer; /* 0x04 frames left; the alpha ramps while it is under total_life / 5 */
    s16 joint; /* 0x06 joint index on moby; -1 uses moby's position */
    s32 total_life; /* 0x08 full lifetime */
    s32 peak_alpha; /* 0x0C peak alpha */
} PartType26Data;

/* Type 26: a light on a joint of a moby (-1: its place), a little towards the camera. */
char *spawn_glow_on_moby_particle(char *moby, int color, int life, int joint, float size) {
    Particle *part = (Particle *)create_part(PART_TYPE_GLOW_ON_MOBY);
    PartType26Data *data;
    if (part != 0) {
        float place[4];
        float to_camera[4];
        data = (PartType26Data *)part->data;
        data->moby = (Moby *)moby;
        data->total_life = life;
        data->timer = life;
        data->peak_alpha = color >> 24;
        data->joint = joint;
        if ((short)joint == -1) {
            qcopy(&part->pos, &((Moby *)moby)->pos);
        } else {
            moby_point_position(data->moby, (short)joint, place);
            FastVecSub(to_camera, g_debug_camera, place);
            vec_scale_to_length(to_camera, to_camera, 0.4f);
            FastVecAdd(&part->pos, place, to_camera);
        }
        part->spin = func_001160D8();
        part->color = color;
        part->unk_09 = truncate_float_to_s32_r(4.0f) + 112;
        part->blend = PART_ADDS;
        part->size = size;
        part->unk_01 = 0;
        part->texture = *part_type_textures[PART_TYPE_GLOW_ON_MOBY];
    }
    return (char *)part;
}

/* Type 26: stays on its moby while that is there, and fades out in the last fifth of its life. */
void update_glow_on_moby_particle(Particle *part) {
    float place[4];
    float to_camera[4];
    PartType26Data *data;
    if (part == 0)
        return;
    data = (PartType26Data *)part->data;
    if (FastDecTimer(&data->timer) || data->moby == 0 || (s8)data->moby->state < 0) {
        KillPart(part);
        return;
    }
    if (data->timer < data->total_life / 5) {
        /* BUG: it fades out in a fifth, but starts at 3/5 of its alpha as if it was a third. */
        part->color = (part->color & PART_RGB) + (((data->peak_alpha * data->timer) / (data->total_life / 3)) << 24);
    }
    if (data->joint == -1) {
        qcopy(&part->pos, &data->moby->pos);
        return;
    }
    moby_point_position(data->moby, data->joint, place);
    FastVecSub(to_camera, g_debug_camera, place);
    vec_scale_to_length(to_camera, to_camera, 0.4f);
    FastVecAdd(&part->pos, place, to_camera);
}

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

typedef struct PartType27Data {
    Vec4 vel; /* 0x00 */
    s32 timer; /* 0x10 */
    s32 lifetime; /* 0x14 */
    s32 peak_alpha; /* 0x18 */
} PartType27Data;

/* Type 27: flies at vel and fades out. */
char *spawn_fading_particle(char *pos, char *vel, int color, int life, float size) {
    Particle *part = (Particle *)create_part(PART_TYPE_FADING);
    if (part != 0) {
        PartType27Data *data = (PartType27Data *)part->data;
        qcopy(&part->pos, pos);
        part->spin = func_001160D8();
        part->color = color;
        part->unk_09 = truncate_float_to_s32_r(4.0f) + 64;
        part->blend = PART_ADDS;
        part->size = size;
        part->unk_01 = 0;
        part->texture = *part_type_textures[PART_TYPE_FADING];
        data->peak_alpha = ((char *)&part->color)[3];
        qcopy(data, vel);
        data->timer = life;
        data->lifetime = life;
    }
    return (char *)part;
}

/* Type 27. */
void update_fading_particle(Particle *part) {
    PartType27Data *data = (PartType27Data *)part->data;
    FastVecAdd(&part->pos, &part->pos, data);
    part->color = (*(unsigned *)&part->color & PART_RGB) + (((data->peak_alpha * data->timer) / data->lifetime) << 24);
    if (fast_dec_timer(&data->timer))
        KillPart(part);
}

typedef struct PartType28Data {
    f32 unk0;
    f32 alpha; /* 0x04 */
    f32 turn; /* 0x08: 0 to 1 */
    f32 direction; /* 0x0C: of the alpha, 1 or -1 */
    Vec4 vel; /* 0x10 */
} PartType28Data;

s32 truncate_float_to_s32(f32);

/* Type 28: a small cloud in a random light colour that sinks, and flies at `speed`: along the x axis of a matrix, or,
   with none, in a random direction.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_00269290.c, FUN_L00_0026de90. */
void spawn_small_cloud_particle(void *pos, void *matrix, f32 speed) {
    Particle *part;
    Vec4A offset, local, vel;
    VecQuad rotation[4];
    s32 red, green, blue;
    PartType28Data *data;
    part = create_part(PART_TYPE_SMALL_CLOUD);
    if (part) {
        data = (PartType28Data *)part->data;
        local.x = random_float_between(-0.03f, 0.03f);
        local.y = random_float_between(-0.03f, 0.03f);
        local.z = 0.0f;
        if (matrix) {
            copy_matrix_rotation(rotation, matrix);
            transform_vector(&offset, &local, rotation);
            FastVecAdd(&part->pos, &offset, pos);
        } else {
            FastVecAdd(&part->pos, &local, pos);
        }
        part->pos.f[2] -= 0.05f;
        red = func_001160D8() % 96;
        if (!red)
            red = 1;
        green = func_001160D8() % red % 64;
        if (!green)
            green = 1;
        blue = func_001160D8() % green % 48;
        part->color = (red + 143) | ((green + 143) << 8) | ((blue + 111) << 16);
        part->unk_09 = truncate_float_to_s32(4.0f) + 64;
        part->blend = PART_ADDS;
        part->unk_01 = 0;
        part->spin = 0;
        part->texture = *part_type_textures[PART_TYPE_SMALL_CLOUD];
        data->alpha = random_float_between(0.0f, 0.0223456f) + 0.00001f;
        part->size = random_float_between(10080.0f, 19950.0f);
        data->turn = 0.0f;
        part->timer = scale_ticks(252);
        data->direction = 1.0f;
        qzero(&vel);
        if (matrix) {
            vel.x = speed;
            vel.z = -0.0025f;
            transform_vector_by_basis(&data->vel, &vel, matrix);
        } else {
            data->vel.f[0] = random_float_between(-speed, speed);
            data->vel.f[1] = random_float_between(-speed, speed);
            data->vel.f[2] = -0.0025f;
        }
    }
}

extern int truncate_float_to_s32_r3(float) __asm__("func_001FA898");

/* Type 28: fades in to 0.12 and out again.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/rendering_00269290.c, FUN_L00_0026e150. */
void update_small_cloud_particle(Particle *part) {
    PartType28Data *data = (PartType28Data *)part->data;
    float direction = data->direction;
    float alpha;
    float time;

    if (0.0f < direction) {
        data->alpha += frame_scale_far * 0.007f * direction;
    } else if (0.03f < data->alpha) {
        data->alpha = data->alpha + frame_scale_far * 0.007f * direction;
    } else {
        time = frame_scale_far;
        data->alpha = data->alpha + time * 0.007f * direction * 0.2f;
        part->size += time * 5460.0f;
    }
    if (data->alpha <= 0.0244f || FastDecTimer(&part->timer) != 0) {
        KillPart(part);
        return;
    }
    alpha = data->alpha;
    if (0.12f <= alpha) {
        data->direction = -data->direction;
        data->alpha = alpha + frame_scale_far * 0.007f * data->direction;
    }
    part->size += frame_scale_far * 5460.0f;
    part->color = (part->color & PART_RGB) | (truncate_float_to_s32_r3(data->alpha * 255.0f) << 24);
    data->turn += frame_scale_far * 0.002f;
    if (1.0f < data->turn) {
        data->turn -= 1.0f;
    }
    part->spin = (int)(data->turn * 255.0f);
    FastVecAdd(&part->pos, &part->pos, &data->vel);
}

extern f32 frame_scale_r __asm__("D_0015EE60") MACRO_ADDR;
typedef struct PartType29Data {
    Moby *moby; /* 0x00 */
    f32 alpha; /* 0x04 */
    f32 turn; /* 0x08: 0 to 1 */
    s16 picture; /* 0x0C: 0 to 15 */
    s16 joint; /* 0x0E: -1 stays where it was made */
    f32 alpha_step; /* 0x10 */
    f32 to_camera; /* 0x14: goes to 1 */
} PartType29Data;

#define GLOW_SIZE 159600.0f /* Particle.size that it goes to */

extern f32 g_debug_camera_r2[4] __asm__("D_L00_00166EC0");

extern s32 truncate_float_to_s32(f32);

/* Type 29: a light of 16 pictures on a joint of a moby; its alpha goes up to 0.3 (0.15 while it is too big) and down
   again.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_00269290.c, FUN_L00_0026e3a8. */
void update_animated_glow_on_moby_particle(Particle *part) {
    PartType29Data *data;
    f32 max;
    f32 place[4] __attribute__((aligned(16)));
    f32 to_camera[4] __attribute__((aligned(16)));
    if (part == 0) {
        return;
    }
    data = (PartType29Data *)part->data;
    if (FastDecTimer(&part->timer) || data->moby == 0 || (s8)data->moby->state < 0) {
        goto kill;
    }
    data->picture = (data->picture + 1) & 15;
    if (part->size < GLOW_SIZE) {
        part->size += frame_scale_r * 3989.99976f;
        if (GLOW_SIZE < part->size) {
            part->size = GLOW_SIZE;
        }
    } else if (GLOW_SIZE < part->size) {
        part->size -= frame_scale_r * 15959.999f;
        if (part->size < GLOW_SIZE) {
            part->size = GLOW_SIZE;
        }
    }
    data->turn += frame_scale_r * 0.001f;
    part->spin = truncate_float_to_s32(data->turn * 255.0f);
    part->texture = part_type_textures[PART_TYPE_ANIMATED_GLOW_ON_MOBY][data->picture];
    if (part->size <= GLOW_SIZE || 0.0f < data->alpha_step) {
        f32 *alpha = &data->alpha;
        *alpha += alpha[3]; /* KEPT: alpha_step through a pointer */
    }
    {
        f32 alpha_now;
        if (part->size <= GLOW_SIZE) {
            alpha_now = data->alpha;
            max = 0.3f;
        } else {
            alpha_now = data->alpha;
            max = 0.15f;
        }
        if (!(max < alpha_now)) {
            if (alpha_now < 0.0f) {
            kill:
                KillPart(part);
                return;
            }
        } else {
            data->alpha_step = -data->alpha_step;
            data->alpha = alpha_now + data->alpha_step;
        }
    }
    part->color = (part->color & PART_RGB) + (truncate_float_to_s32(data->alpha * 256.0f) << 24);
    data->to_camera += (1.0f - data->to_camera) * (frame_scale_r * 0.175f);
    if (data->joint != -1) {
        moby_point_position(data->moby, data->joint, place);
        FastVecSub(to_camera, g_debug_camera_r2, place);
        vec_scale_to_length(to_camera, to_camera, data->to_camera);
        FastVecAdd(&part->pos, place, to_camera);
    }
}

/* Type 30: a piece of a string. Each piece hangs on the one before it. */
typedef struct StringParticle StringParticle;

typedef struct StringData {
    f32 vel[3]; /* 0x00 */
    u8 pad_0C[4];
    StringParticle *before; /* 0x10: it stays at STRING_PIECE from this */
    StringParticle *after; /* 0x14 */
    u32 unk18;
    s16 hit; /* 0x1C: it touches something */
    u16 flags; /* 0x1E: STRING_* */
} StringData;

#define STRING_STILL 1 /* it does not fly by itself */
#define STRING_FADES 2

/* StringData from unk18 as 64 bits: `hit` and the low bits of `flags` are not 0 */
#define STRING_HIT_OR_FLAGS 0x1FFFF00000000LL

#define STRING_PIECE 0.15f /* length of a piece */

struct StringParticle {
    u8 p0[4];
    u32 color; /* 0x04 */
    u8 spin; /* 0x08 */
    u8 p9[7];
    Vec4 pos; /* 0x10 */
    StringData data; /* 0x20 */
    u8 p40[4];
    s32 unk44;
};
extern f32 g_frame_scale_sq MACRO_ADDR;
extern Vec4 coll_hit_position;
extern Vec4 g_debug_camera_r3 __asm__("D_L00_00166EC0");
extern Vec4 coll_hit_normal_r __asm__("D_L00_00173F80");

s32 truncate_float_to_s32(f32);
s32 sphere_hits(void *, s32, s32, f32) __asm__("func_L00_001F10E0");

void kill_string_particle(StringParticle *) __asm__("func_L00_002688A8");

/* Type 30: pulled on by the pieces after it, falls, stays at its distance from the one before, bounces off walls, and
   turns its picture along the string on the screen. When it fades, the string gets shorter from its end.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_00269290.c, FUN_L00_0026e670. */
void update_string_particle(StringParticle *part) {
    Vec4 next, step, way, on_screen;
    StringData *data = &part->data;

    if ((data->flags ^ STRING_STILL) & STRING_STILL) {
        StringParticle *other = data->after;
        StringData *other_data = 0;
        f32 count = 2.0f, stretch;
        if (other)
            other_data = &other->data;
        clear_u64_value(&way);
        stretch = 0.15f;
        if (data->hit == 0 && other != 0 && !(*(long *)&other_data->unk18 & STRING_HIT_OR_FLAGS)) {
            f32 squared;
            f32 fifth = 0.2f, one = 1.0f, almost_one = 0.999f;
            do {
                squared = count * count;
                FastVecSub(&next, &other->pos, &part->pos);
                count += one;
                stretch *= almost_one;
                vec_scale_to_length(&next, &next, fifth / squared);
                FastVecAdd(&way, &way, &next);
                other = other_data->after;
                if (other)
                    other_data = &other->data;
                if (!other)
                    break;
            } while (!(*(long *)&other_data->unk18 & STRING_HIT_OR_FLAGS));
        }
        stretch = (0.15f - stretch) + 1.07f;
        if (other_data == 0 || other_data->hit == 0)
            FastVecAdd(data, data, &way);
        else
            FastVecScale(data, data, 0.5f);
        if (data->after)
            FastVecScale(data, data, stretch);
        else
            FastVecScale(data, data, 0.97f);
        data->vel[2] -= g_frame_scale_sq * 0.02f;
        FastVecAdd(&next, &part->pos, data);
    } else {
        qcopy(&next, &part->pos);
    }
    if (data->before) {
        FastVecSub(&way, &next, &data->before->pos);
        if (0.1f < absolute_float(FastVecLength(&way) - STRING_PIECE)) {
            vec_scale_to_length(&way, &way, STRING_PIECE);
            FastVecAdd(&next, &way, &data->before->pos);
        }
        if (sphere_hits(&next, 0, 0, 0.15f)) {
            if (data->hit == 0)
                qcopy(&next, &coll_hit_position);
            else
                qcopy(&next, &part->pos);
            data->hit = 1;
        } else {
            data->hit = 0;
        }
        FastVecSub(&way, &data->before->pos, &g_debug_camera_r3);
        transform_vector(&way, &way, (u8 *)&g_debug_camera_r3 - 128);
        FastVecScale(&way, &way, 1.0f / way.f[3]);
        FastVecSub(&on_screen, &next, &g_debug_camera_r3);
        transform_vector(&on_screen, &on_screen, (u8 *)&g_debug_camera_r3 - 128);
        FastVecScale(&on_screen, &on_screen, 1.0f / on_screen.f[3]);
        FastVecSub(&way, &way, &on_screen);
        part->spin = truncate_float_to_s32(fast_atan2(way.f[0], way.f[1]) * 128.0f / DEG(180)) - 32;
        if (data->hit) {
            reflect_vector(data, data, &coll_hit_normal_r);
            FastVecScale(data, data, 0.95f);
        } else {
            FastVecSub(&step, &next, &part->pos);
            FastVecAdd(data, data, &step);
            FastVecScale(data, data, 0.5f);
        }
        FastVecSub(&step, &next, &part->pos);
        FastVecAdd(data, data, &step);
        FastVecScale(data, data, 0.5f);
    }
    qcopy(&part->pos, &next);
    if (data->flags & STRING_FADES) {
        s32 alpha = (part->color >> 24) - 2;
        if (alpha > 0) {
            part->color = (part->color & PART_RGB) | (alpha << 24);
        } else if (data->after == 0) {
            if (data->before)
                data->before->data.after = 0;
            kill_string_particle(part);
        }
    }
}

/* Type 31 as a whole: its struct is not only of the data. */
typedef struct PulledStreakParticle {
    u8 unk_00[10];
    s16 timer; /* 0x0A */
    f32 size;
    Vec4 pos; /* 0x10 */
    Vec4 end; /* 0x20 */
    Moby *moby; /* 0x30 */
} PulledStreakParticle;

extern float two_point_particle_head_pull SDATA(two_point_particle_head_pull);
extern float two_point_particle_tail_pull SDATA(two_point_particle_tail_pull);

/* Type 31: a line whose two ends are pulled to a moby, each at its own speed, until it is there or too short.

   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/rendering_00269290.c, FUN_L00_0026eb88. */
void update_pulled_streak_particle(PulledStreakParticle *part) {
    Vec4 scaled[1];
    Vec4 way;
    Moby *moby = part->moby;
    if (moby == 0 || moby->state == MOBY_FREE || moby->state == MOBY_DELETED || FastDecTimer(&part->timer)) {
        KillPart(part);
        return;
    }
    FastVecSub(&way, &part->moby->pos, &part->pos);
    scaled[0] = way;
    FastVecScale(scaled, scaled, (two_point_particle_head_pull - 1.0f) * frame_scale + 1.0f);
    FastVecAdd(&way, scaled, &part->moby->pos);
    part->pos = way;
    FastVecSub(&way, &part->moby->pos, &part->end);
    scaled[0] = way;
    FastVecScale(scaled, scaled, (two_point_particle_tail_pull - 1.0f) * frame_scale + 1.0f);
    FastVecAdd(&way, scaled, &part->moby->pos);
    part->end = way;
    if (fast_vec_dist(&part->pos, &part->end) < 0.1f || fast_vec_dist(&part->pos, &part->moby->pos) < 1.0f) {
        KillPart(part);
    }
}

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");
extern float frame_scale MACRO_ADDR;

typedef struct PartType32Data {
    Moby *moby; /* 0x00 */
    float alpha; /* 0x04 */
    float alpha_rate; /* 0x08 in each frame */
    float turn; /* 0x0C: 0 to 1 */
    float r; /* 0x10 */
    float g; /* 0x14 */
    float b; /* 0x18 */
} PartType32Data;

/* Type 32: a glow on a moby that fades in and out and goes from white to blue. */
void *spawn_moby_heat_particle(void *moby) {
    Particle *part = (Particle *)create_part(PART_TYPE_MOBY_HEAT);

    if (part != 0) {
        float rate = frame_scale * 0.016f;
        PartType32Data *data = (PartType32Data *)part->data;

        data->moby = moby;
        data->alpha = 0.0f;
        data->alpha_rate = rate;
        data->turn = random_float_between(data->alpha, 1.0f);
        data->r = 1.0f;
        data->g = 1.0f;
        data->b = 1.0f;
        qcopy(&part->pos, &((Moby *)moby)->pos);

        part->color = PackColorRGBA(1.0f, 1.0f, 1.0f, data->alpha);
        part->unk_09 = (char)(truncate_float_to_s32_r(4.0f) + 64);
        part->unk_01 = 0;
        part->blend = PART_ADDS;
        part->size = random_float_between(50000.0f, 50000.0f);
        part->spin = (char)truncate_float_to_s32_r(data->turn * 255.0f);
        part->texture = *part_type_textures[PART_TYPE_SMOKE];
    }

    return (char *)part;
}

/* Type 32: the bigger the moby, the bigger the glow. */
void update_moby_heat_particle(Particle *part) {
    PartType32Data *data;
    Moby *moby;
    int color;
    float turn;

    if (part != 0) {
        data = (PartType32Data *)part->data;
        moby = data->moby;
        if (moby == 0 || (moby->state & 0xF0) == 0xF0) {
            KillPart(part);
            return;
        }
        qcopy(&part->pos, &moby->pos);
        data->alpha = data->alpha + data->alpha_rate;
        if (data->alpha < 0.0f) {
            KillPart(part);
            return;
        }
        if (data->alpha > 0.6f) {
            data->alpha_rate = -data->alpha_rate;
            data->alpha = data->alpha + data->alpha_rate;
        }
        data->r = data->r + frame_scale * -0.0174f;
        if (data->r < 0.0f) {
            data->r = 0.0f;
        }
        data->g = data->g + frame_scale * -0.01446f;
        if (data->g < 0.0f) {
            data->g = 0.0f;
        }
        data->b = data->b + frame_scale * -0.0015f;
        if (data->b < 0.0f) {
            data->b = 0.0f;
        }
        color = PackColorRGBA(data->r, data->g, data->b, data->alpha);
        turn = frame_scale * 0.0011f;
        part->color = color;
        data->turn = data->turn + turn;
        if (data->turn > 1.0f) {
            data->turn = data->turn - 1.0f;
        }
        part->spin = truncate_float_to_s32_r(data->turn * 255.0f);
        part->size = data->moby->scale * 100000.0f * 30.0f + 50000.0f;
    }
}

/* Type 33: only dies at the end of its time. */
void update_timed_particle(Particle *part) {
    if (FastDecTimer(&part->timer) != 0) {
        KillPart(part);
    }
}

extern float g_frame_time MACRO_ADDR;

typedef struct PartType34Data {
    float vel[3]; /* 0x00 */
    float size; /* 0x0C: it grows to this */
    float surface_z; /* 0x10: of the water */
    float angle; /* 0x14: of the way it sways */
    float turn; /* 0x18: of that angle in each frame */
    float sway; /* 0x1C */
} PartType34Data;

#define BUBBLE_FADE (scale_ticks(14)) /* how long it fades out */

/* Type 34: a bubble under water. `surface_z` -1 is the surface of the water where the hero is. */
char *spawn_bubble_particle(char *pos, float *vel, float size, float surface_z) {
    Particle *part = (Particle *)create_part(PART_TYPE_BUBBLE);
    PartType34Data *data;
    int value, min_life, max_life;
    float min, max, random;
    if (part) {
        data = (PartType34Data *)part->data;
        part->color = 0x88A0A0A0;
        value = truncate_float_to_s32_r(4.0f);
        part->unk_01 = 0;
        part->blend = PART_BLENDS;
        part->unk_09 = value + 64;
        data->size = random_float_between(0.75f, 1.25f) * size;
        part->size = 5250.0f;
        value = random_int_between(-10, 10);
        part->spin = value - 128;
        part->texture = *part_type_textures[PART_TYPE_BUBBLE];
        min_life = scale_ticks(70);
        max_life = scale_ticks(140);
        part->timer = random_int_between(min_life, max_life);
        if (surface_z == -1.0f) {
            struct Hero *hero = &g_hero;
            if (hero->state.current == HERO_STATE_VOICE_SLOT_CLEANUP_IDLE_EXIT) {
                data->surface_z = hero->motion.pos.f[2] + 0.4f;
            } else {
                data->surface_z = hero->water_surface_z;
            }
        } else {
            data->surface_z = surface_z;
        }
        random = random_angle_radians();
        min = g_frame_time * DEG(100);
        max = g_frame_time * DEG(400);
        data->angle = random;
        random = random_float_between(min, max);
        min = g_frame_time * 0.5f;
        max = g_frame_time * 1.4f;
        data->turn = random;
        data->sway = random_float_between(min, max);
        data->vel[0] = vel[0];
        data->vel[1] = vel[1];
        data->vel[2] = vel[2];
        qcopy(&part->pos, pos);
    }
    return (char *)part;
}

extern void ApproachValue_v(void *, float, float) __asm__("func_00214D28");
extern Vec4 camera_rotation;

/* Type 34: rises at up to 1.3 a second, sways to the sides of the screen, and fades out at the surface, or sometimes
   shortly before. */
void update_bubble_particle(Particle *part) {
    PartType34Data *data = (PartType34Data *)part->data;
    float move[3];
    float angle, distance;
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
        return;
    }
    if (part->pos.f[2] > data->surface_z) {
        int timer;
        *(int *)&data->vel[2] = 0;
        timer = part->timer;
        if (BUBBLE_FADE - 2 < timer)
            part->timer = BUBBLE_FADE - 2;
    }
    if (data->surface_z < part->pos.f[2] + g_frame_time * 1.3f * 40.0f) {
        if (random_integer_below(20) == 0) {
            int timer = part->timer;
            if (BUBBLE_FADE - 2 < timer)
                part->timer = BUBBLE_FADE - 2;
        }
    }
    if (part->timer < BUBBLE_FADE) {
        int alpha = ((unsigned char *)&part->color)[3];
        part->color = ((alpha * part->timer / BUBBLE_FADE) << 24) | (part->color & PART_RGB);
    }
    part->size += frame_scale * 840.00006f;
    if (data->size < part->size)
        part->size = data->size;
    move[0] = data->vel[0];
    move[1] = data->vel[1];
    move[2] = data->vel[2];
    {
        float speed = vector_length_xy(move);
        vec_set_length_xy(move, move, frame_scale * -0.029999971f * speed + speed);
    }
    FastVecAdd(&part->pos, &part->pos, move);
    ApproachValue_v(move + 2, g_frame_time * 1.3f, g_frame_time_sq * 5.0f);
    data->vel[1] = move[1];
    data->vel[0] = move[0];
    data->vel[2] = move[2];
    data->angle = FastAddRots(data->angle, data->turn);
    angle = FastAddRots(camera_rotation.f[2], DEG(90));
    distance = FastSin(data->angle) * data->sway;
    move[0] = FastCos(angle) * distance;
    move[1] = FastSin(angle) * distance;
    move[2] = 0;
    FastVecAdd(&part->pos, &part->pos, move);
}

extern float g_frame_time_sq MACRO_ADDR;

typedef struct DropData {
    Vec4f vel; /* 0x00 */
    s32 mode; /* 0x10 DROP_* */
    s32 frames; /* 0x14: when they are over it fades out fast */
    f32 floor_z; /* 0x18: the same when it is below this */
    f32 gravity; /* 0x1C subtracted from vel.z each frame */
} DropData;

/* DropData.mode */
#define DROP_HITS_NOTHING 0
#define DROP_RINGS_ON_WATER 1 /* it makes a ring where it falls in water, and is gone where it hits something else */
#define DROP_SPLASHES 2 /* it makes a small splash where it hits something that is not water; falls down to z 0 */
#define DROP_RINGS_ON_HERO_WATER 3 /* as 1, for the surface of the water the hero is in */

/* Type 35: a drop that flies and falls for `life` frames. */
void spawn_drop_particle(void *pos, void *vel, int mode, int life) {
    Particle *part = (Particle *)create_part(PART_TYPE_DROP);

    if (part != 0) {
        DropData *data;

        qcopy(&part->pos, pos);
        part->color = 0x80808080;
        data = (DropData *)part->data;
        part->unk_09 = (char)(truncate_float_to_s32_r(2.0f) + 16);
        part->unk_01 = 0;
        part->blend = PART_BLENDS;
        part->size = random_float_between(10500.0f, 16800.0f);
        part->texture = *part_type_textures[PART_TYPE_DROP];
        qcopy(data, vel);
        data->frames = life;
        data->mode = mode;
        data->floor_z = part->pos.f[2];
        if (mode == DROP_SPLASHES)
            *(int *)&data->floor_z = 0;
        data->gravity = random_float_between(g_frame_time_sq * 10.5f, g_frame_time_sq * 18.0f);
    }
}

extern CollisionHit coll_hit_result;

/* Type 35. */
void update_drop_particle(Particle *part) {
    DropData *data = (DropData *)part->data;
    int mode = data->mode;
    Vec4 next;
    Vec4 *pos;
    float water_z;

    if (mode == DROP_HITS_NOTHING) {
        FastVecAdd(&part->pos, &part->pos, data);
    } else if (mode == DROP_RINGS_ON_WATER) {
        pos = &part->pos;
        FastVecAdd(&next, pos, data);
        if (coll_line(pos, &next, 2, 0, 0)) {
            if (CollType() == GROUND_WATER) {
                spawn_moving_resizing_height_snapped_alpha_fade_particle(&collision_hit_point, 0, -1, 0.2f, 5250.0f);
            }
            KillPart(part);
            return;
        }
        qcopy(pos, &next);
    } else if (mode == DROP_RINGS_ON_HERO_WATER) {
        pos = &part->pos;
        FastVecAdd(pos, pos, data);
        water_z = g_hero.water_surface_z;
        if (part->pos.f[2] < water_z) {
            part->pos.f[2] = water_z;
            spawn_moving_resizing_height_snapped_alpha_fade_particle(pos, 0, -1, 0.2f, 5250.0f);
            KillPart(part);
            return;
        }
    } else {
        pos = &part->pos;
        FastVecAdd(&next, pos, data);
        if (coll_line(pos, &next, 2, 0, 0)) {
            if (CollType() != GROUND_WATER) {
                CollisionHit *hit = &coll_hit_result;
                hit->point.f[2] += 0.05f;
                spawn_random_planar_drift_particle(&hit->point, -1, 0.25f, 3150.0f);
            }
            KillPart(part);
            return;
        }
        qcopy(pos, &next);
    }
    data->vel.z -= data->gravity;
    part->spin += 2;
    data->frames -= 1;
    if (data->frames <= 0 || part->pos.f[2] < data->floor_z) {
        part->color += 0xF0000000; /* 16 of 255 less alpha */
        if (part->color < 0) {
            KillPart(part);
        }
    }
}

typedef struct PartType36Data {
    s32 *is_on; /* 0x00: it lives while this is set, and sets it to 0 when it is gone */
    f32 angle; /* 0x04 */
    f32 dark_below; /* 0x08: it is dark while the sine of the angle is below this */
    s32 color; /* 0x0C */
    f32 place[3]; /* 0x10 */
    f32 turn; /* 0x1C: of the angle in each frame */
} PartType36Data;

/* Type 36: a light at a place, a little towards the camera, that goes on and off. After its time it ends when it is
   dark. */
void update_pulsing_particle(Particle *part) {
    float to_camera[4];
    PartType36Data *data;
    float wave;
    data = (PartType36Data *)part->data;
    FastVecSub(to_camera, g_debug_camera, data->place);
    if (FastVecLength(to_camera) > 1.0f)
        vec_scale_to_length(to_camera, to_camera, 0.25f);
    else
        FastVecScale(to_camera, to_camera, 0.25f);
    FastVecAdd(&part->pos, data->place, to_camera);
    data->angle = FastAddRots(data->angle, data->turn);
    wave = FastSin(data->angle);
    if (FastDecTimer(&part->timer) && (wave < data->dark_below || wave < -0.9f) || *data->is_on == 0) {
        *data->is_on = 0;
        KillPart(part);
        return;
    }
    if (wave > data->dark_below) {
        part->color = ((int (*)(float, int, int))blend_color)(/* KEPT: the order of these arguments changes the code */
                                                              (wave - data->dark_below) / (1.0f - data->dark_below), 0,
                                                              data->color);
    } else {
        part->color = 0;
    }
}

extern float g_debug_camera_r4[] __asm__("D_L00_00166EC0");

typedef struct PartType37Data {
    Vec4f place; /* 0x00 */
    s32 color; /* 0x10 */
    s32 half_life; /* 0x14: it is brightest then */
} PartType37Data;

/* Type 37: a light at a place, a quarter of the way to the camera (or 1.25), that fades in and out once. */
void update_pulse_at_place_particle(Particle *part) {
    Vec4f to_camera;
    PartType37Data *data = (PartType37Data *)part->data;
    int half_life, distance;
    if (FastDecTimer(&part->timer)) {
        KillPart(part);
        return;
    }
    FastVecSub(&to_camera, g_debug_camera_r4, &data->place);
    if (FastVecLength(&to_camera) > 5.0f) {
        vec_scale_to_length(&to_camera, &to_camera, 1.25f);
    } else {
        FastVecScale(&to_camera, &to_camera, 0.25f);
    }
    FastVecAdd(&part->pos, &data->place, &to_camera);
    half_life = data->half_life;
    distance = part->timer - half_life;
    distance = distance < 0 ? -distance : distance;
    part->color = DefaultVtbl_DeleteMoby((float)(half_life - distance) / (float)half_life, 0, data->color);
}

typedef struct PartType38Data {
    Vec4 vel;
    float size_rate; /* 0x10 */
    float alpha; /* 0x14 */
} PartType38Data;
extern int truncate_float_to_s32(float);

/* Type 38: flies, slows down, turns, changes its size and fades out.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_00269290.c, FUN_L00_0026fb00. */
void update_slowing_particle(Particle *part) {
    PartType38Data *data = (PartType38Data *)part->data;
    float zero, alpha, not_negative;
    if (FastDecTimer(&part->timer)) {
        goto kill;
    }
    part->size += data->size_rate;
    part->spin++;
    zero = 0.0f;
    alpha = data->alpha - frame_scale * 0.01f;
    data->alpha = alpha;
    not_negative = zero;
    if (!(alpha < zero))
        not_negative = alpha;
    data->alpha = not_negative;
    part->color &= 0xFFFFFF;
    part->color |= truncate_float_to_s32(data->alpha * 255.0f) << 24;
    if (data->alpha <= zero) {
    kill:
        KillPart(part);
        return;
    }
    FastVecAdd(&part->pos, &part->pos, &data->vel);
    FastVecScale(&data->vel, &data->vel, frame_scale * -0.019999981f + 1.0f);
}

extern float offset_particle_size SDATA(offset_particle_size);
extern int offset_particle_color SDATA(offset_particle_color);
extern float offset_particle_camera_offset SDATA(offset_particle_camera_offset);
extern char offset_particle_spin_step;

typedef struct PartType39Data {
    s32 unk0; /* 0x00 */
    Moby *target; /* 0x04 */
    s32 frame_counter; /* 0x08: 0 to 30 */
} PartType39Data;

/* Type 39: an animation of 16 pictures on a moby, a little away from the camera. It stays until something sets its
   timer to 0. */
void update_animated_particle_on_moby(Particle *part) {
    float away[4];
    PartType39Data *data = (PartType39Data *)part->data;
    float size = offset_particle_size;
    int color = offset_particle_color;
    part->size = size;
    part->color = color;
    part->spin += *(unsigned char *)&offset_particle_spin_step;
    FastVecSub(away, &data->target->pos, g_debug_camera);
    vec_scale_to_length(away, away, offset_particle_camera_offset);
    FastVecAdd(&part->pos, &data->target->pos, away);
    part->texture =
        part_type_textures[PART_TYPE_ANIMATED_ON_MOBY][truncate_float_to_s32_r((float)(data->frame_counter / 2))];
    data->frame_counter += 1;
    if (data->frame_counter >= 31)
        data->frame_counter = 0;
    if (part->timer == 0)
        KillPart(part);
}

/* Types 40 and 42: the fire of something that breathes it. A piece grows, splits once into two that die soon, and slows
   down and dies at what it hits. Type 42 tests for hits only now and then. */
typedef struct FireBreathData {
    Vec4 vel; /* 0x00 */
    f32 turn; /* 0x10: 0 to 1 */
    s16 age; /* 0x14: nothing counts it up, so it stays 0 */
    s16 end_age; /* 0x16: frames since it began to die */
    u8 flags; /* 0x18 BREATH_* */
    u8 pad_19[3];
    void *owner; /* 0x1C: the moby it does not hit */
} FireBreathData;

/* FireBreathData.flags */
#define BREATH_TURNS_BACK 1
#define BREATH_DIES 8
#define BREATH_STANDS 64 /* its hits have no speed */
#define BREATH_HAS_SPLIT 128

#define BREATH_SIZE 260000.0f /* that it grows to */
#define BREATH_ALPHA 0.08f
#define BREATH_LIFE ((int)(8.0f / (frame_scale * 0.443f))) /* frames */

/* Type 40: flags below 5 give it a random size and life. */
void *spawn_fire_breath_particle(char *pos, char *vel, unsigned char flags, int owner) {
    Particle *part = (Particle *)create_part(PART_TYPE_FIRE_BREATH);

    if (part != 0) {
        FireBreathData *data = (FireBreathData *)part->data;
        float turn;
        int random;

        qcopy(&part->pos, pos);
        qcopy(data, vel);
        part->color = PackColorRGBA(0.7f, 0.7f, 0.7f, 0.08f);
        part->unk_09 = (char)(truncate_float_to_s32_r(4.0f) + 64);
        part->unk_01 = 0;
        part->blend = PART_BLENDS;
        turn = random_angle_radians();
        data->turn = turn;
        part->spin = (char)(int)(turn * 256.0f);
        part->texture = part_type_textures[PART_TYPE_FLAME][func_001160D8() & (FLAME_PICTURES - 1)];
        data->flags = flags;
        data->age = 0;
        data->end_age = 0;
        if (flags < 5) {
            int life;
            int max_less;

            part->size = random_float_between(7000.0f, 10000.0f);
            random = func_001160D8();
            life = BREATH_LIFE;
            max_less = life * 6 / 7;
            part->timer = life - random % max_less;
        } else {
            part->timer = BREATH_LIFE;
            part->size = 10000.0f;
        }
        data->owner = (void *)owner;
    }
    return (char *)part;
}

extern f32 coll_hit_normal[];
extern f32 frame_scale MACRO_ADDR;
extern f32 g_frame_scale_sq MACRO_ADDR;
extern s32 FastDecTimer_r3(s16 *) __asm__("func_001F9938");

extern Particle *spawn_fire_breath_particle_r(void *, void *, s32, void *) __asm__("func_L00_00270BC8");

extern s32 coll_line_r(void *, void *, s32, void *, void *) __asm__("func_L00_001EFFF0");

extern void KillPart_r3(Particle *) __asm__("func_L00_002688A8");

extern s32 truncate_float_to_s32(f32);

/* Type 40.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_00269290.c, FUN_L00_0026ff10. */
void update_fire_breath_particle(Particle *part) {
    Vec4 next;
    Vec4 from;
    HitInfo info;
    f32 off[4];
    FireBreathData *data;
    Particle *other;
    u8 *textures;
    u8 flags;
    s32 flags2;
    s64 hit;
    s32 age, what, life, age2;
    void *info_arg, *owner, *from_arg, *next_arg;
    f32 value, way, alpha;

    data = (FireBreathData *)part->data;
    if (part->timer != 0 && FastDecTimer_r3(&part->timer) != 0) {
        f32 spread, min, max, part_of, zero, minus_spread;
        data->flags |= BREATH_HAS_SPLIT | BREATH_DIES;
        min = 0.5f;
        spread = part->size / 900000.0f;
        max = 0.7f;
        part_of = 0.2f;
        part->size = part->size * 0.8f;
        zero = 0.0f;
        value = random_float_between(min, max);
        minus_spread = -spread;
        FastVecScale(next.f, data, value);
        from.f[0] = part->pos.f[0] + random_float_between(minus_spread, spread);
        from.f[1] = part->pos.f[1] + random_float_between(minus_spread, spread);
        from.f[2] = part->pos.f[2] + random_float_between(minus_spread, spread);
        next.f[0] = next.f[0] + random_float_between(-data->vel.f[0] * part_of, data->vel.f[0] * part_of);
        next.f[1] = next.f[1] + random_float_between(-data->vel.f[1] * part_of, data->vel.f[1] * part_of);
        next.f[2] = next.f[2] + random_float_between(-data->vel.f[2] * part_of, zero);
        other = spawn_fire_breath_particle_r(from.f, next.f, BREATH_HAS_SPLIT | BREATH_DIES, data->owner);
        if (other != 0) {
            other->timer = scale_ticks(2);
            other->size = part->size;
        }
        FastVecScale(data, data, random_float_between(min, max));
        data->vel.f[0] = data->vel.f[0] + random_float_between(-data->vel.f[0] * part_of, data->vel.f[0] * part_of);
        data->vel.f[1] = data->vel.f[1] + random_float_between(-data->vel.f[1] * part_of, data->vel.f[1] * part_of);
        data->vel.f[2] = data->vel.f[2] + random_float_between(-data->vel.f[2] * part_of, zero);
        part->pos.f[0] = part->pos.f[0] + random_float_between(minus_spread, spread);
        part->pos.f[1] = part->pos.f[1] + random_float_between(minus_spread, spread);
        part->pos.f[2] = part->pos.f[2] + random_float_between(minus_spread, spread);
    }
    textures = part_type_textures[PART_TYPE_FLAME];
    part->texture = textures[(part->timer + data->end_age + (part->texture - textures[0])) & (FLAME_PICTURES - 1)];
    FastVecAdd(next.f, part->pos.f, data);
    age = data->age;
    if (scale_ticks(3) < age) {
        FastVecSub(from.f, part->pos.f, data);
    } else {
        from.q = part->pos.q;
    }
    FastVecScale(&info, &info, 0.01f);
    flags = data->flags;
    if (flags & BREATH_DIES) {
        if ((part->color & 0xFF000000) == 0)
            goto kill;
        data->flags = flags | BREATH_DIES;
        owner = data->owner;
        from_arg = from.f;
        next_arg = next.f;
        what = 4;
        info_arg = 0;
    } else {
        info.source = data->owner;
        info.flags = HIT_FROM_MOBY | 1;
        info.damage = 1.0f;
        info.push.q = *(VecQuad *)data;
        if (flags & BREATH_STANDS)
            clear_u64_value(&info);
        info.has_push = 1;
        owner = data->owner;
        info_arg = &info;
        from_arg = from.f;
        next_arg = next.f;
        what = 0;
    }
    hit = coll_line_r(from_arg, next_arg, what, owner, info_arg) != 0;
    if (hit) {
        vec_scale_to_length(off, coll_hit_normal, 1.0f);
        reflect_vector(data, data, coll_hit_normal);
        FastVecScale(data, data, 0.02f);
        vec_scale_to_length(off, coll_hit_normal, 0.055f);
        FastVecAdd(part->pos.f, coll_hit_normal - 8, off);
        if (part->size < 200000.0f && (data->flags & BREATH_DIES) == 0) {
            part->size = part->size + part->size;
        }
        data->flags |= BREATH_DIES;
    } else {
        qcopy(part->pos.f, next.f);
    }
    if (data->flags & BREATH_DIES) {
        f32 time = frame_scale;
        f32 size;
        life = 8.0f / (time * 0.443f);
        data->end_age++;
        size = part->size - BREATH_SIZE / (f32)life * time * 1.25f;
        part->size = size;
        if (size <= 0.0f) {
        kill:
            KillPart_r3(part);
            return;
        }
    } else {
        f32 time = frame_scale;
        life = 8.0f / (time * 0.443f);
        part->size = part->size + BREATH_SIZE / (f32)life * time;
    }
    value = IntToFloat(data->age);
    {
        f32 time = frame_scale;
        f32 life2;
        life = 8.0f / (time * 0.443f);
        life2 = (f32)life;
        alpha = BREATH_ALPHA / life2 * time * (value / life2) + BREATH_ALPHA;
        if (alpha < 0.0f)
            alpha = 0.0f;
        if (BREATH_ALPHA < alpha)
            alpha = BREATH_ALPHA;
    }
    if (data->flags & BREATH_DIES) {
        alpha = alpha / ((f32)data->end_age / 7.0f + 1.0f);
    }
    part->color = (part->color & PART_RGB) | (truncate_float_to_s32(alpha * 256.0f) << 24);
    data->vel.f[2] = data->vel.f[2] + g_frame_scale_sq * 0.008f;
    age2 = data->age;
    if (scale_ticks(25) < age2 || (data->flags & BREATH_DIES)) {
        data->vel.f[0] = data->vel.f[0] * 0.95f;
        data->vel.f[1] = data->vel.f[1] * 0.95f;
    }
    flags2 = data->flags;
    way = -1.0f;
    if (flags2 & BREATH_TURNS_BACK)
        way = 1.0f;
    if (flags2 & BREATH_DIES) {
        data->vel.f[2] = data->vel.f[2] + g_frame_scale_sq * 0.008f;
        value = IntToFloat(data->end_age);
        data->turn = data->turn + way * (frame_scale * -0.01f) / value;
    } else {
        data->turn = data->turn + way * (frame_scale * -0.01f);
    }
    if (1.0f < data->turn)
        data->turn = data->turn - 1.0f;
    if (data->turn < 0.0f)
        data->turn = data->turn + 1.0f;
    part->spin = (s32)(data->turn * 256.0f);
}

/* Type 41: only dies at the end of its time; with a timer of -1 it stays. */
void update_optionally_timed_particle(Particle *part) {
    if (part->timer != -1) {
        if (FastDecTimer(&part->timer) != 0) {
            KillPart(part);
        }
    }
}

/* Type 42: flags below 5 give it a random size and life. */
void *spawn_light_fire_breath_particle(char *pos, char *vel, unsigned char flags, int owner) {
    Particle *part = (Particle *)create_part(PART_TYPE_LIGHT_FIRE_BREATH);

    if (part != 0) {
        FireBreathData *data = (FireBreathData *)part->data;
        float turn;
        int random;

        qcopy(&part->pos, pos);
        qcopy(data, vel);
        part->color = PackColorRGBA(0.7f, 0.7f, 0.7f, 0.08f);
        part->unk_09 = (char)(truncate_float_to_s32_r(4.0f) + 64);
        part->unk_01 = 0;
        part->blend = PART_BLENDS;
        turn = random_float_between(0.0f, 1.0f);
        data->turn = turn;
        part->spin = (char)(int)(turn * 256.0f);
        part->texture = part_type_textures[PART_TYPE_FLAME][func_001160D8() & (FLAME_PICTURES - 1)];
        data->flags = flags;
        data->age = 0;
        data->end_age = 0;
        if (flags < 5) {
            int life;
            int max_less;

            part->size = random_float_between(7000.0f, 10000.0f);
            random = func_001160D8();
            life = BREATH_LIFE;
            max_less = life * 6 / 7;
            part->timer = life - random % max_less;
        } else {
            part->timer = BREATH_LIFE;
            part->size = 10000.0f;
        }
        data->owner = (void *)owner;
    }
    return (char *)part;
}

extern f32 frame_scale_r2 __asm__("D_0015EE60") MACRO_ADDR;

extern s32 FastDecTimer_r4(s16 *) __asm__("func_001F9938");
extern Particle *spawn_light_fire_breath_particle_r(void *, void *, s32, s32) __asm__("func_L00_002715F8");

extern s32 coll_line_r2(void *, void *, s32, s32, void *) __asm__("func_L00_001EFFF0");

/* Type 42: the same as type 40, but it tests one time in three, and stays where it hit.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/rendering_00269290.c, FUN_L00_00270948. */
void update_light_fire_breath_particle(Particle *part) {
    Vec4 next, from;
    HitInfo info;
    FireBreathData *data = (FireBreathData *)part->data;
    Particle *other;
    f32 spread, minus_spread, alpha, value;
    s32 hit;
    u8 flags;

    if (part->timer != 0 && FastDecTimer_r4(&part->timer)) {
        data->flags |= BREATH_HAS_SPLIT | BREATH_DIES;
        spread = part->size / 900000.0f;
        part->size *= 0.8f;
        minus_spread = -spread;
        FastVecScale(&next, data, random_float_between(0.5f, 0.7f));
        from.f[0] = part->pos.f[0] + random_float_between(minus_spread, spread);
        from.f[1] = part->pos.f[1] + random_float_between(minus_spread, spread);
        from.f[2] = part->pos.f[2] + random_float_between(minus_spread, spread);
        next.f[0] += random_float_between(-data->vel.f[0] * 0.2f, data->vel.f[0] * 0.2f);
        next.f[1] += random_float_between(-data->vel.f[1] * 0.2f, data->vel.f[1] * 0.2f);
        next.f[2] += random_float_between(-data->vel.f[2] * 0.2f, 0.0f);
        other = spawn_light_fire_breath_particle_r(&from, &next, BREATH_HAS_SPLIT | BREATH_DIES, data->owner);
        if (other) {
            other->timer = scale_ticks(2);
            other->size = part->size;
        }
        FastVecScale(data, data, random_float_between(0.5f, 0.7f));
        data->vel.f[0] += random_float_between(-data->vel.f[0] * 0.2f, data->vel.f[0] * 0.2f);
        data->vel.f[1] += random_float_between(-data->vel.f[1] * 0.2f, data->vel.f[1] * 0.2f);
        data->vel.f[2] += random_float_between(-data->vel.f[2] * 0.2f, 0.0f);
        part->pos.f[0] += random_float_between(minus_spread, spread);
        part->pos.f[1] += random_float_between(minus_spread, spread);
        part->pos.f[2] += random_float_between(minus_spread, spread);
    }
    part->texture =
        part_type_textures[PART_TYPE_FLAME]
                          [(part->timer + data->end_age + (part->texture - part_type_textures[PART_TYPE_FLAME][0])) &
                           (FLAME_PICTURES - 1)];
    FastVecAdd(&next, &part->pos, data);
    hit = 0;
    if (data->age > scale_ticks(3)) {
        FastVecSub(&from, &part->pos, data);
    } else {
        from.q = part->pos.q;
    }
    FastVecScale(&info, &info, 0.01f);
    flags = data->flags;
    if (flags & BREATH_DIES) {
        if (!(part->color & 0xFF000000))
            goto kill;
        data->flags = flags | BREATH_DIES;
        if (!random_integer_below(3))
            hit = coll_line_r2(&from, &next, 0, data->owner, 0) != 0;
    } else {
        info.source = data->owner;
        info.damage = 1.0f;
        info.push.q = data->vel.q;
        info.flags = 1;
        info.has_push = 1;
        if (!random_integer_below(3))
            hit = coll_line_r2(&from, &next, 0, data->owner, &info) != 0;
    }
    if (hit)
        data->flags |= BREATH_DIES;
    else
        qcopy(&part->pos, &next);
    if (data->flags & BREATH_DIES) {
        data->end_age++;
        part->size -= BREATH_SIZE / (f32)(s32)(8.0f / (frame_scale_r2 * 0.443f)) * frame_scale_r2 * 1.25f;
        if (part->size <= 0.0f) {
        kill:
            KillPart(part);
            return;
        }
    } else {
        part->size += BREATH_SIZE / (f32)(s32)(8.0f / (frame_scale_r2 * 0.443f)) * frame_scale_r2;
    }
    value = IntToFloat(data->age);
    {
        f32 life = (f32)(s32)(8.0f / (frame_scale_r2 * 0.443f));
        alpha = BREATH_ALPHA / life * frame_scale_r2 * (value / life) + BREATH_ALPHA;
    }
    if (alpha < 0.0f)
        alpha = 0.0f;
    if (BREATH_ALPHA < alpha)
        alpha = BREATH_ALPHA;
    if (data->flags & BREATH_DIES)
        alpha /= (f32)data->end_age / 7.0f + 1.0f;
    part->color = (part->color & PART_RGB) | (truncate_float_to_s32(alpha * 256.0f) << 24);
    data->vel.f[2] += g_frame_scale_sq * 0.008f;
    if (data->age > scale_ticks(25) || (data->flags & BREATH_DIES)) {
        data->vel.f[0] *= 0.95f;
        data->vel.f[1] *= 0.95f;
    }
    {
        u8 flags2 = data->flags;
        value = -1.0f;
        if (flags2 & BREATH_TURNS_BACK)
            value = 1.0f;
        if (flags2 & BREATH_DIES) {
            data->vel.f[2] += g_frame_scale_sq * 0.008f;
            data->turn += value * (frame_scale_r2 * -0.01f) / IntToFloat(data->end_age);
        } else {
            data->turn += value * (frame_scale_r2 * -0.01f);
        }
    }
    if (1.0f < data->turn)
        data->turn -= 1.0f;
    if (data->turn < 0.0f)
        data->turn += 1.0f;
    part->spin = (s32)(data->turn * 256.0f);
}

extern float g_frame_scale_sq MACRO_ADDR;

typedef struct PartType43Data {
    Vec3f vel; /* 0x00 */
    float pad_0C; /* 0x0C */
    u8 pad_10[4]; /* 0x10 */
    u8 red, green, blue, alpha; /* 0x14 */
    short max_timer; /* 0x18 */
} PartType43Data;

/* Type 43: rises faster and faster, fades in for 30 ticks and then out. BUG: the colour should change with its age
   too, but by a thousandth of one unit. */
void update_rising_cloud_particle(Particle *part) {
    PartType43Data *data = (PartType43Data *)part->data;
    short age;
    float progress, max_alpha;
    unsigned char red, green, blue, alpha;
    age = ++part->timer;
    if (data->max_timer < age) {
        KillPart(part);
        return;
    }
    progress = IntToFloat(age);
    progress = progress / IntToFloat(data->max_timer);
    progress = 1.0f - progress;
    red = truncate_float_to_s32_r(IntToFloat(data->red) + progress * -0.001f);
    green = truncate_float_to_s32_r(IntToFloat(data->green) + progress * -0.0011f);
    blue = truncate_float_to_s32_r(IntToFloat(data->blue) + progress * -0.00111f);
    if (part->timer < scale_ticks(30)) {
        progress = IntToFloat(part->timer);
        progress = progress / IntToFloat(scale_ticks(30));
        max_alpha = IntToFloat(data->alpha);
        alpha = truncate_float_to_s32_r(max_alpha * progress);
    } else {
        progress = IntToFloat(part->timer - scale_ticks(30));
        progress = progress / IntToFloat(data->max_timer - scale_ticks(30));
        max_alpha = IntToFloat(data->alpha);
        progress = 1.0f - progress;
        alpha = truncate_float_to_s32_r(max_alpha * progress);
    }
    {
        unsigned int color = alpha << 24;
        color |= blue << 16;
        color |= green << 8;
        color |= red;
        part->color = color;
    }
    part->spin++;
    FastVecAdd(&part->pos, &part->pos, data);
    data->vel.z += g_frame_scale_sq * 0.0005f;
}
