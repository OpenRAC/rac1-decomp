/* Shared code following vendor: waves in pools, the wind, the vendor machine, the bolts, the wrench, the missiles of
   Giant Clank and the start of the mines. Starts at 0x002A5138 (was vendor_002A5138.c). */
#include "common.h"
#include "callees.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/collision.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/camera.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "overlays/shared/vendor_menu.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_animation_slots.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/ui/hud.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/trespasser_and_throwing_gloves.h"
#include "overlays/shared/collision_queries.h"
#include "overlays/shared/glint_effects.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "structs/pad.h"
#include "enums/ground_type.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "enums/hero_anim.h"
#include "pvars/missile.h"
#include "pvars/wrench.h"
#include "structs/checkpoint.h"
#include "structs/gs_packet.h"
#include "structs/hero_attack.h"
#include "structs/hit_message.h"
#include "structs/target_info.h"
#include "structs/voice.h"
#include "structs/water_pool.h"
#include "structs/wind.h"
#include "structs/world_quad.h"

extern Hero g_hero;
extern PadState g_controller_state;
extern CameraSystem gCameraLvl;
extern u32 pad0_pressed[]; /* g_controller_state.pressed */
extern u32 pad_held; /* g_controller_state.held */

LINKER_REMNANT("asm/overlays", func_L00_002A5138);

/* What is where in l00_pool_height_grid_layout. */
enum PoolLayout { POOL_FIRST_X = 2, POOL_FIRST_Y = 3, POOL_STEP_X = 4, POOL_STEP_Y = 5 };

extern float l00_pool_height_grid_layout[];
/* KEPT: both are words, but the code only matches when they are read through a short. */
extern short l00_pool_height_write_bank_index;
extern short l00_pool_height_additive_read_bank_index;
#define POOL_BANK_NOW (*(int *)&l00_pool_height_write_bank_index)
#define POOL_BANK_LAST (*(int *)&l00_pool_height_additive_read_bank_index)

/* Makes a round wave at x, y: it sets the height of the points within `radius` points, less the further they are from
   the middle. With mode 0 only where the water is not already higher, else on top of the last height. The points on the
   edge of a tile also go to the copies that the tiles next to it keep. */
void pool_splash(PoolTile *tile, int count, int mode, float x, float y, float radius, float amount) {
    PoolTile *tiles = tile;
    int row;
    int i;

    for (i = 0; i < count; i++) {
        float first_y = tile->y + l00_pool_height_grid_layout[POOL_FIRST_Y];
        float middle_row = (y - first_y) / l00_pool_height_grid_layout[POOL_STEP_Y];
        float middle_column =
            (x - (tile->x + l00_pool_height_grid_layout[POOL_FIRST_X])) / l00_pool_height_grid_layout[POOL_STEP_X];
        int first_row, last_row, first_column, last_column;
        float point_y;

        first_row = (int)(middle_row - radius);
        last_row = (int)(middle_row + radius);
        if (first_row < 0)
            first_row = 0;
        if (last_row >= POOL_TILE_POINTS)
            last_row = POOL_TILE_POINTS - 1;
        first_column = (int)(middle_column - radius);
        last_column = (int)(middle_column + radius);
        if (last_column >= POOL_TILE_POINTS)
            last_column = POOL_TILE_POINTS - 1;
        if (first_column < 0)
            first_column = 0;
        point_y = first_y + l00_pool_height_grid_layout[POOL_STEP_Y] * (float)first_row;

        for (row = first_row; row <= last_row; row++) {
            float point_x = (tile->x + l00_pool_height_grid_layout[POOL_FIRST_X]) +
                            l00_pool_height_grid_layout[POOL_STEP_X] * (float)first_column;
            int column;

            for (column = first_column; column <= last_column; column++) {
                float distance_sq = (x - point_x) * (x - point_x) + (y - point_y) * (y - point_y);
                float height;

                if (distance_sq < 1.0f) {
                    height = amount;
                } else {
                    height = amount / square_root(distance_sq);
                }
                if (mode == 0) {
                    float size = absolute_float(height);
                    if (size < absolute_float(tile->height[POOL_BANK_NOW][row][column])) {
                        height = tile->height[POOL_BANK_NOW][row][column];
                    }
                } else {
                    height += tile->height[POOL_BANK_LAST][row][column];
                }
                {
                    int now = POOL_BANK_NOW;
                    tile->height[now][row][column] = height;

                    if (row < 2 && tile->neighbor[POOL_ROW_BEFORE] != POOL_NO_NEIGHBOR) {
                        if (row == 0) {
                            tiles[tile->neighbor[POOL_ROW_BEFORE]].height[now][POOL_EDGE_ROW_AFTER][column] =
                                tile->height[now][0][column];
                        } else {
                            tiles[tile->neighbor[POOL_ROW_BEFORE]].height[now][POOL_EDGE_ROW_AFTER_2][column] = height;
                        }
                    }
                }
                if (column < 2 && tile->neighbor[POOL_COLUMN_BEFORE] != POOL_NO_NEIGHBOR) {
                    if (column == 0) {
                        tiles[tile->neighbor[POOL_COLUMN_BEFORE]].height[POOL_BANK_NOW][POOL_EDGE_COLUMN_AFTER][row] =
                            tile->height[POOL_BANK_NOW][row][0];
                    } else {
                        tiles[tile->neighbor[POOL_COLUMN_BEFORE]].height[POOL_BANK_NOW][POOL_EDGE_COLUMN_AFTER_2][row] =
                            tile->height[POOL_BANK_NOW][row][column];
                    }
                }
                if (row == 15 && tile->neighbor[POOL_ROW_AFTER] != POOL_NO_NEIGHBOR) {
                    int now = POOL_BANK_NOW;
                    tiles[tile->neighbor[POOL_ROW_AFTER]].height[now][POOL_EDGE_ROW_BEFORE][column] =
                        tile->height[now][row][column];
                }
                if (column == 15 && tile->neighbor[POOL_COLUMN_AFTER] != POOL_NO_NEIGHBOR) {
                    int now = POOL_BANK_NOW;
                    tiles[tile->neighbor[POOL_COLUMN_AFTER]].height[now][POOL_EDGE_COLUMN_BEFORE][row] =
                        tile->height[now][row][column];
                }
                if (tile->neighbor[POOL_CORNER_BEFORE] != POOL_NO_NEIGHBOR) {
                    if (column == 0 && row == 0) {
                        int now = POOL_BANK_NOW;
                        tiles[tile->neighbor[POOL_CORNER_BEFORE]].height[now][POOL_EDGE_CORNERS][3] =
                            tile->height[now][row][column];
                    }
                    if (column == 1 && row == 0) {
                        int now = POOL_BANK_NOW;
                        tiles[tile->neighbor[POOL_CORNER_BEFORE]].height[now][POOL_EDGE_CORNERS][4] =
                            tile->height[now][0][1];
                    }
                    if (column == 0 && row == 1) {
                        int now = POOL_BANK_NOW;
                        tiles[tile->neighbor[POOL_CORNER_BEFORE]].height[now][POOL_EDGE_CORNERS][5] =
                            tile->height[now][1][0];
                    }
                }
                if (tile->neighbor[POOL_CORNER_ROW_BEFORE] != POOL_NO_NEIGHBOR && column == 15 && row == 0) {
                    int now = POOL_BANK_NOW;
                    tiles[tile->neighbor[POOL_CORNER_ROW_BEFORE]].height[now][POOL_EDGE_CORNERS][2] =
                        tile->height[now][0][15];
                }
                if (tile->neighbor[POOL_CORNER_COLUMN_BEFORE] != POOL_NO_NEIGHBOR && column == 0 && row == 15) {
                    int now = POOL_BANK_NOW;
                    tiles[tile->neighbor[POOL_CORNER_COLUMN_BEFORE]].height[now][POOL_EDGE_CORNERS][1] =
                        tile->height[now][15][0];
                }
                if (tile->neighbor[POOL_CORNER_AFTER] != POOL_NO_NEIGHBOR && column == 15 && row == 15) {
                    int now = POOL_BANK_NOW;
                    tiles[tile->neighbor[POOL_CORNER_AFTER]].height[now][POOL_EDGE_CORNERS][0] =
                        tile->height[now][15][15];
                }
                point_x += l00_pool_height_grid_layout[POOL_STEP_X];
            }
            point_y += l00_pool_height_grid_layout[POOL_STEP_Y];
        }
        tile++;
    }
}
LINKER_REMNANT("asm/overlays", func_L00_002A5AC0);

extern float g_frame_time MACRO_ADDR;
extern LevelWind level_wind_state;

extern int truncate_float_to_s32(float);

/* The speed moves one step further, but never above 9.6 a second in either direction. */
#define STEP_WIND_SPEED(wind)                           \
    (wind)->speed = (wind)->speed + (wind)->speed_step; \
    speed = absolute_float((wind)->speed);              \
    limit = g_frame_time * 9.6f;                        \
    if (limit < speed) {                                \
        if ((wind)->speed < 0.0f)                       \
            limit = -limit;                             \
        (wind)->speed = limit;                          \
    }

/* The wind of the level: one frame. Unless it is steady, it waits a while, picks another direction and speed by chance,
   goes there over some time and waits again. Gusts come in pairs: up to twice the normal speed, then back to about the
   normal one. */
void update_ambience_target_cycle(void) {
    LevelWind *wind = &level_wind_state;
    float frames, new_speed, new_yaw, speed, limit;
    switch (wind->mode) {
        case WIND_STEADY:
            break;
        case WIND_CHANGES:
            switch (wind->step) {
                case 0:
                    if (FastDecTimer(&wind->timer)) {
                        frames = IntToFloat(wind->hold_frames) * random_float_between(0.5f, 1.5f);
                        new_yaw = FastAddRots(wind->base_yaw, random_float_between(-DEG(60), DEG(60)));
                        new_speed = random_float_between(wind->base_speed * 0.5f, wind->base_speed * 1.5f);
                        wind->yaw_step = FastSubRots(new_yaw, wind->yaw) / frames;
                        wind->speed_step = (new_speed - wind->speed) / frames;
                        wind->timer = truncate_float_to_s32(frames);
                        wind->step = 1;
                    }
                    break;
                case 1:
                    if (FastDecTimer(&wind->timer)) {
                        wind->timer =
                            truncate_float_to_s32(IntToFloat(wind->hold_frames) * random_float_between(2.0f, 3.0f));
                        wind->step = 0;
                    } else {
                        wind->yaw = FastAddRots(wind->yaw, wind->yaw_step);
                        STEP_WIND_SPEED(wind)
                    }
                    break;
            }
            break;
        case WIND_GUSTS:
            switch (wind->step) {
                case 0:
                    if (FastDecTimer(&wind->timer)) {
                        frames = multiply_global_factor(random_float_between(45.0f, 60.0f));
                        new_yaw = FastAddRots(wind->base_yaw, random_float_between(-DEG(90), DEG(90)));
                        new_speed = random_float_between(wind->base_speed * 1.5f, wind->base_speed + wind->base_speed);
                        wind->yaw_step = FastSubRots(new_yaw, wind->yaw) / frames;
                        wind->speed_step = (new_speed - wind->speed) / frames;
                        wind->timer = truncate_float_to_s32(frames);
                        wind->step = 1;
                    }
                    break;
                case 1:
                    if (FastDecTimer(&wind->timer)) {
                        wind->timer =
                            truncate_float_to_s32(IntToFloat(wind->hold_frames) * random_float_between(1.0f, 1.5f));
                        wind->step = 2;
                    } else {
                        wind->yaw = FastAddRots(wind->yaw, wind->yaw_step);
                        STEP_WIND_SPEED(wind)
                    }
                    break;
                case 2:
                    if (FastDecTimer(&wind->timer)) {
                        frames = multiply_global_factor(random_float_between(45.0f, 60.0f));
                        new_yaw =
                            FastAddRots(wind->base_yaw, random_float_between(-0.785398f, 0.785398f)); /* 45 degrees */
                        new_speed = random_float_between(wind->base_speed * 0.8f, wind->base_speed * 1.2f);
                        wind->yaw_step = FastSubRots(new_yaw, wind->yaw) / frames;
                        wind->speed_step = (new_speed - wind->speed) / frames;
                        wind->timer = truncate_float_to_s32(frames);
                        wind->step = 3;
                    }
                    break;
                case 3:
                    if (FastDecTimer(&wind->timer)) {
                        wind->timer =
                            truncate_float_to_s32(IntToFloat(wind->hold_frames) * random_float_between(3.0f, 5.0f));
                        wind->step = 0;
                    } else {
                        wind->yaw = FastAddRots(wind->yaw, wind->yaw_step);
                        STEP_WIND_SPEED(wind)
                    }
                    break;
            }
            break;
    }
}

extern float frame_scale MACRO_ADDR;
extern int configured_unscaled_frame_count_gp SDATA(configured_unscaled_frame_count_gp);
extern int configured_reciprocal_frame_count_gp SDATA(configured_reciprocal_frame_count_gp);
extern int configured_reciprocal_denominator_frames SDATA(configured_reciprocal_denominator_frames);
extern float smoke_scroll_offset SDATA(smoke_scroll_offset);
extern float wrapped_value_decrement_rate_gp SDATA(wrapped_value_decrement_rate_gp);
extern int smoke_particle_stagger_ticks SDATA(smoke_particle_stagger_ticks);
extern int smoke_particle_timer_ticks SDATA(smoke_particle_timer_ticks);
extern float smoke_particle_timer_ticks_inv SDATA(smoke_particle_timer_ticks_inv);
extern int smoke_particle_aux_ticks MACRO_ADDR;
extern float smoke_particle_aux_ticks_inv SDATA(smoke_particle_aux_ticks_inv);
extern int fetch_add_accumulator MACRO_ADDR;

/* What all the smoking fires share: at the start it works out their times in frames, then it moves the picture on them
   each frame, and back by 8 when it is that far. */
void smoke_fire_controller_update(Moby *m) {
    switch (m->state) {
        case 0: {
            float one;
            fetch_add_accumulator = 0;
            m->state = 1;
            m->update_dist = 255;
            one = 1.0f;
            smoke_particle_stagger_ticks = scale_ticks(configured_unscaled_frame_count_gp);
            smoke_particle_timer_ticks = scale_ticks(configured_reciprocal_frame_count_gp);
            smoke_particle_timer_ticks_inv = one / IntToFloat(smoke_particle_timer_ticks);
            smoke_particle_aux_ticks = scale_ticks(configured_reciprocal_denominator_frames);
            smoke_particle_aux_ticks_inv = one / (float)smoke_particle_aux_ticks;
            break;
        }
        case 1: {
            float offset = smoke_scroll_offset - wrapped_value_decrement_rate_gp * frame_scale;
            smoke_scroll_offset = offset;
            if (offset <= -8.0f) {
                smoke_scroll_offset = offset + 8.0f;
            }
            break;
        }
    }
}

/* Takes `count` places in the list of smoke particles; returns the first one.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/unclassified_002a4830.c, FUN_L00_002a4dc8. */
int fetch_and_add_global_accumulator(int count) {
    int first = fetch_add_accumulator;
    fetch_add_accumulator = first + count;
    return first;
}

/* Makes the moby that stands where the camera is, so that things can touch it. Returns 0 if there is no room. */
void *create_camera_collision_moby(void *pos) {
    Moby *m = CreateMoby(MOBY_CLASS_CAMERA_OBJECT);

    if (m != 0) {
        m->update_dist = 255;
        m->flags |= MOBY_NO_ANIM | MOBY_HIDDEN;
        qcopy(&m->pos, pos);
        moby_build_matrix(m);
    }
    return m;
}

/* The moby of the camera: one frame. It goes where the camera is. When the camera is at the height of the hero and the
   hero runs towards it, it goes to their height instead (not while they swim), so that they can push it. Otherwise, and
   without a camera, it waits in a corner of the level. */
void camera_object_update(Moby *m) {
    Vec4 *hero_pos;
    Vec4A *pos;
    float way[4];
    float up[4];
    float height;
    Hero *hero;
    CameraSystem *system = &gCameraLvl;
    Camera *camera = system->current;

    if (camera != 0) {
        pos = (Vec4A *)&m->pos;
        qcopy(pos, &camera->pos);
        hero_pos = &g_hero.motion.pos;
        FastVecSub(way, pos, hero_pos);
        /* KEPT: g_hero from the address of its place. */
        hero = (Hero *)((char *)hero_pos - 128);
        height = FastVecDot(way, &hero->moby->rot_row2);
        FastVecScale(up, &hero->moby->rot_row2, height);
        FastVecSub(way, way, up);
        if (absolute_float(height) < 2.5f) {
            if (FastVecLength(way) < 0.1f || FastDiffRots(hero->motion.rot.f[2], system->rot.f[2]) < DEG(135) ||
                hero->motion.flat_speed < g_frame_time * 0.1f) {
                m->pos.z = 15.0f;
                m->pos.y = 15.0f;
                m->pos.x = 15.0f;
            } else {
                height = FastVecDot(pos, &hero->moby->rot_row2);
                FastVecScale(up, &hero->moby->rot_row2, height);
                FastVecSub(way, pos, up);
                height = FastVecDot(hero_pos, &hero->moby->rot_row2);
                if (hero->state.control_mode != HERO_MODE_SWIM) {
                    FastVecScale(up, &hero->moby->rot_row2, height);
                    FastVecAdd(pos, way, up);
                }
            }
        }
    } else {
        m->pos.z = 5.0f;
        m->pos.y = 5.0f;
        m->pos.x = 5.0f;
    }
}

/* Vendor machine */
struct VendorVars {
    s32 unk00; /* 0x00 */
    s32 unk04; /* 0x04 */
    u8 pad08[4];
    Moby *ring; /* 0x0C the ball with two rings that turns above it */
    struct HeroManipulator ring_manip[2]; /* 0x10 */
    f32 size; /* 0x90 0 to 1: of the rings and the light, as the machine opens */
};

extern float vendor_sparkle_uv_scroll SDATA(vendor_sparkle_uv_scroll);
extern float vendor_glow_phase SDATA(vendor_glow_phase);
extern float l00_vendor_sparkle_local_vertices[][4];
extern float l00_vendor_sparkle_base_uvs[][2];

extern int vendor_sparkle_colors[];
extern int vendor_sparkle_quad_corners[][4];

typedef struct {
    float x, y, z, w;
} __attribute__((aligned(16))) VendorGlowCorner;

/* Draws the light of the vendor machine: four sides with a picture that moves upwards, a square that grows and fades
   out above it, again and again, and a small light at each of the four corners. */
void draw_vendor_effects(Moby *m) {
    struct VendorVars *vars = (struct VendorVars *)m->pvars;
    WorldQuad quad;
    float corner[4][4];
    float rot[4];
    float basis[3][4];
    /* KEPT: pi and half are variables, declared before zero; else the registers differ. */
    float pi;
    float half;
    float zero;
    CameraSystem *camera;
    CameraSystem *camera2;
    float (*base_v)[2];
    float (*base_uv)[2];
    int zero_bits;
    float offset;
    int side, i, corner0, corner1, corner2, corner3, color;

    camera = &gCameraLvl;
    rot[2] = camera->rot.f[2];
    rot[0] = 0.0f;
    rot[1] = 0.0f;
    euler_rotation_basis(basis, rot);

    vendor_sparkle_uv_scroll = vendor_sparkle_uv_scroll + 0.01f;
    if (1.0f < vendor_sparkle_uv_scroll) {
        vendor_sparkle_uv_scroll = vendor_sparkle_uv_scroll - 1.0f;
    }

    quad.tex1 = 1;
    quad.alpha = GS_BLEND_FIXED(64) | GS_BLEND_MIX;
    quad.clamp = GS_CLAMP_REPEAT;
    quad.tex0 = GetEffectTex(24);

    for (side = 0; side < 4; side++) {
        transform_vector_by_basis(corner[0], l00_vendor_sparkle_local_vertices[vendor_sparkle_quad_corners[side][0]],
                                  basis);
        transform_vector_by_basis(corner[1], l00_vendor_sparkle_local_vertices[vendor_sparkle_quad_corners[side][1]],
                                  basis);
        transform_vector_by_basis(corner[2], l00_vendor_sparkle_local_vertices[vendor_sparkle_quad_corners[side][2]],
                                  basis);
        transform_vector_by_basis(corner[3], l00_vendor_sparkle_local_vertices[vendor_sparkle_quad_corners[side][3]],
                                  basis);

        quad.corner[0][0] = m->pos.x + corner[0][0] * vars->size;
        quad.corner[0][1] = m->pos.y + corner[0][1] * vars->size;
        quad.corner[0][2] = m->pos.z + corner[0][2];
        quad.corner[1][0] = m->pos.x + corner[1][0] * vars->size;
        quad.corner[1][1] = m->pos.y + corner[1][1] * vars->size;
        quad.corner[1][2] = m->pos.z + corner[1][2];
        quad.corner[2][0] = m->pos.x + corner[2][0] * vars->size;
        quad.corner[2][1] = m->pos.y + corner[2][1] * vars->size;
        quad.corner[2][2] = m->pos.z + corner[2][2];
        quad.corner[3][0] = m->pos.x + corner[3][0] * vars->size;
        quad.corner[3][1] = m->pos.y + corner[3][1] * vars->size;
        quad.corner[3][2] = m->pos.z + corner[3][2];

        corner0 = vendor_sparkle_quad_corners[side][0];
        corner1 = vendor_sparkle_quad_corners[side][1];
        corner2 = vendor_sparkle_quad_corners[side][2];
        corner3 = vendor_sparkle_quad_corners[side][3];
        offset = vendor_sparkle_uv_scroll;
        quad.color[0] = vendor_sparkle_colors[corner0];
        quad.color[1] = vendor_sparkle_colors[corner1];
        quad.color[2] = vendor_sparkle_colors[corner2];
        quad.color[3] = vendor_sparkle_colors[corner3];
        base_uv = l00_vendor_sparkle_base_uvs;
        base_v = (float (*)[2]) & base_uv[0][1];
        quad.uv[0][0] = base_uv[corner0][0];
        quad.uv[0][1] = base_v[corner0][0] + offset;
        quad.uv[1][0] = base_uv[corner1][0];
        quad.uv[1][1] = base_v[corner1][0] + offset;
        quad.uv[2][0] = base_uv[corner2][0];
        quad.uv[2][1] = base_v[corner2][0] + offset;
        quad.uv[3][0] = base_uv[corner3][0];
        quad.uv[3][1] = base_v[corner3][0] + offset;
        draw_world_quad(&quad, 0, 1);
    }

    quad.tex0 = GetEffectTex(27);

    vendor_glow_phase = vendor_glow_phase + 0.01f;
    if (1.0f < vendor_glow_phase) {
        vendor_glow_phase = 0.0f;
    }

    {
        float phase = vendor_glow_phase;
        float low = -phase * 1.2f;
        float high = phase * 1.2f;
        float z = phase * 1.4f + 1.1f;
        float z_near = z - 0.2f;
        VendorGlowCorner glow[4] = {
            {low * vars->size, low * vars->size, z},
            {high * vars->size, low * vars->size, z_near},
            {low * vars->size, high * vars->size, z},
            {high * vars->size, high * vars->size, z_near},
        };

        camera2 = &gCameraLvl;
        offset = camera2->rot.f[2];
        rot[0] = 0.0f;
        rot[2] = offset;
        rot[1] = 0.0f;
        euler_rotation_basis(basis, rot);
        transform_vector_by_basis(corner[0], &glow[0], basis);
        transform_vector_by_basis(corner[1], &glow[1], basis);
        transform_vector_by_basis(corner[2], &glow[2], basis);
        transform_vector_by_basis(corner[3], &glow[3], basis);
    }

    color = ((int)((1.0f - vendor_glow_phase) * 128.0f) << 24) | 0x808080;
    quad.corner[0][0] = m->pos.x + corner[0][0];
    quad.corner[0][1] = m->pos.y + corner[0][1];
    quad.corner[0][2] = m->pos.z + corner[0][2];
    quad.corner[1][0] = m->pos.x + corner[1][0];
    quad.corner[1][1] = m->pos.y + corner[1][1];
    quad.corner[1][2] = m->pos.z + corner[1][2];
    quad.corner[2][0] = m->pos.x + corner[2][0];
    quad.corner[2][1] = m->pos.y + corner[2][1];
    quad.corner[2][2] = m->pos.z + corner[2][2];
    quad.corner[3][0] = m->pos.x + corner[3][0];
    quad.corner[3][1] = m->pos.y + corner[3][1];
    quad.corner[3][2] = m->pos.z + corner[3][2];
    quad.color[0] = color;
    quad.color[1] = color;
    quad.color[2] = color;
    quad.color[3] = color;
    quad.uv[0][0] = 0.0f;
    quad.uv[0][1] = 0.0f;
    quad.uv[1][0] = 1.0f;
    quad.uv[1][1] = 0.0f;
    quad.uv[2][0] = 0.0f;
    quad.uv[2][1] = 1.0f;
    quad.uv[3][0] = 1.0f;
    quad.uv[3][1] = 1.0f;
    draw_world_quad(&quad, 0, 1);

    /* KEPT: 0 by way of an int, as the old code has it on the stack. */
    zero_bits = 0;
    zero = *(float *)&zero_bits;
    pi = 3.14159f;
    half = 0.5f;
    for (i = 0; i < 4; i++) {
        Vec4 place;
        float angle = (float)i * pi * half - pi;
        place.f[0] = FastCos(angle) * 1.1f;
        place.f[1] = FastSin(angle) * 1.1f;
        place.f[2] = 0.59f;
        transform_vector_by_basis(&place, &place, &m->rot_row0);
        FastVecAdd(&place, &place, &m->pos);
        draw_offset_textured_effect_quad(&place, m->glow_color & 0xFFFF0000, 0.1333f, zero);
    }
}

extern int level_frame_counter MACRO_ADDR;
extern float vendor_glow_pulse_phase SDATA(vendor_glow_pulse_phase);
extern float vendor_ring_a_angle SDATA(vendor_ring_a_angle);
extern float vendor_ring_b_angle SDATA(vendor_ring_b_angle);

/* Moby.state of the vendor machine. */
enum VendorMachineState {
    VENDOR_MACHINE_NEW = 0,
    VENDOR_MACHINE_CLOSED = 1,
    VENDOR_MACHINE_OPEN = 2,
    VENDOR_MACHINE_IN_USE = 3 /* its menu is open */
};

/* Vendor machine: one frame. It opens when the hero comes near (16 to the side, 8 up or down) and closes when they go
   away. When they stand in front of it, look at it and have nothing better to do, the game says which button opens the
   menu, and the button does. Only Ratchet can use it.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/unclassified_002a4830.c, FUN_L00_002a57a8. */
void vendor_update(Moby *moby) {
    struct VendorVars *vars = (struct VendorVars *)moby->pvars;
    Moby *new_ring;
    int i;
    float pulse;
    float angle;
    float size;
    Moby *ring;

    vendor_glow_pulse_phase += 0.05f;
    if (3.14f < vendor_glow_pulse_phase)
        vendor_glow_pulse_phase = -3.14f;
    pulse = FastSin(vendor_glow_pulse_phase);
    moby->glow_color = (((int)(pulse * 48.0f) + 96) * 0x10101) | 0x80000000;

    switch (moby->state) {
        case VENDOR_MACHINE_NEW:
            moby->state = VENDOR_MACHINE_CLOSED;
            vars->unk00 = 0;
            vars->unk04 = 0;
            vars->ring = CreateMoby(MOBY_CLASS_VENDOR_ORB);
            vars->ring->flags |= MOBY_NO_UPDATE;
            vars->ring->draw_dist = 64;
            vars->ring->pos.x = moby->pos.x;
            vars->ring->pos.y = moby->pos.y;
            vars->ring->pos.z = moby->pos.z + 2.95f;
            new_ring = vars->ring;
            if (((u8 *)new_ring->pclass)[6] != 0)
                new_ring->unk73 = 32;
            vars->size = 0.0f;
            for (i = 0; i < 2; i++) {
                AttachManipulator(vars->ring, i, &vars->ring_manip[i]);
            }
            moby_build_matrix(vars->ring);
            break;
        case VENDOR_MACHINE_CLOSED:
            if (vars->size > 0.0f)
                vars->size -= 0.1f;
            if (vars->size <= 0.0f)
                vars->ring->flags |= MOBY_HIDDEN;
            if ((level_frame_counter & 7) == 0) {
                Vec4 *hero_pos = &g_hero.motion.pos;
                if (vec_distance_xy(&moby->pos, hero_pos) <= 16.0f) {
                    if (absolute_float(moby->pos.z - hero_pos->f[2]) <= 8.0f) {
                        moby->state = VENDOR_MACHINE_OPEN;
                        if (moby->prev_seq != 1)
                            MobyBlendAnimation(moby, 1, 0, 10);
                        vars->ring->flags &= ~MOBY_HIDDEN;
                    }
                }
            }
            AddDrawCallback(draw_vendor_effects, moby);
            build_axis_rotation_quaternion(&vars->ring_manip[0].quat, 2, vendor_ring_a_angle);
            build_axis_rotation_quaternion(&vars->ring_manip[1].quat, 2, vendor_ring_b_angle);
            vendor_ring_a_angle = FastAddRots(vendor_ring_a_angle, 0.01f);
            angle = FastAddRots(vendor_ring_b_angle, -0.02f);
            ring = vars->ring;
            size = vars->size * ring->pclass->scale * 2.5f;
            vendor_ring_b_angle = angle;
            ring->scale = size;
            moby_build_matrix(vars->ring);
            break;
        case VENDOR_MACHINE_OPEN: {
            float distance;
            float height;
            Vec4 *hero_pos;
            int can_open;
            int show_help;
            int help_shown;
            if (vars->size < 1.0f)
                vars->size += 0.1f;
            hero_pos = &g_hero.motion.pos;
            distance = vec_distance_xy(&moby->pos, hero_pos);
            height = absolute_float(moby->pos.z - hero_pos->f[2]);
            if ((level_frame_counter & 7) == 0) {
                if (18.0f < distance || 10.0f < height) {
                    moby->state = VENDOR_MACHINE_CLOSED;
                    if (moby->prev_seq != 0)
                        MobyBlendAnimation(moby, 0, 0, 10);
                    return;
                }
            }
            AddDrawCallback(draw_vendor_effects, moby);
            can_open = 1;
            show_help = 1;
            build_axis_rotation_quaternion(&vars->ring_manip[0].quat, 2, vendor_ring_a_angle);
            build_axis_rotation_quaternion(&vars->ring_manip[1].quat, 2, vendor_ring_b_angle);
            vendor_ring_a_angle = FastAddRots(vendor_ring_a_angle, 0.01f);
            angle = FastAddRots(vendor_ring_b_angle, -0.02f);
            ring = vars->ring;
            size = vars->size * ring->pclass->scale * 2.5f;
            vendor_ring_b_angle = angle;
            ring->scale = size;
            moby_build_matrix(vars->ring);
            if (g_hero.state.control_mode != HERO_MODE_IDLE && g_hero.state.current != HERO_STATE_STOP &&
                g_hero.state.control_mode != HERO_MODE_RUN) {
                can_open = 0;
                show_help = 0;
            }
            if (g_hero.state.current == HERO_STATE_VISIBOMB || g_hero.state.current == HERO_STATE_RIDE) {
                can_open = 0;
                show_help = 0;
            }
            if (g_hero.vehicle_mode) {
                can_open = 0;
                show_help = 0;
            }
            if (moby->seq != 1)
                can_open = 0;
            if (4.0f < distance || 2.0f < height) {
                can_open = 0;
                show_help = 0;
            }
            if (FastDiffRots(g_hero.motion.rot.f[2], fast_atan2(moby->pos.x - g_hero.motion.pos.f[0],
                                                                moby->pos.y - g_hero.motion.pos.f[1])) > DEG(90)) {
                can_open = 0;
                show_help = 0;
            }
            help_shown = 0;
            if (show_help != 0)
                help_shown = try_set_help_message(1, TEXT_ASK_USE_VENDOR) != 0;
            if (pad0_pressed[0] & PAD_TRIANGLE) {
                if (can_open != 0 && help_shown != 0) {
                    open_vendor_menu(moby);
                    moby->state = VENDOR_MACHINE_IN_USE;
                }
            }
            break;
        }
        case VENDOR_MACHINE_IN_USE:
            ring = vars->ring;
            if (ring != 0) {
                vars->size = 0.0f;
                ring->scale = ring->pclass->scale * vars->size * 2.5f;
                moby_build_matrix(vars->ring);
            }
            break;
    }
}

/* Bolt (pickup) */
typedef struct BoltVars {
    Vec4 rest_pos; /* 0x00 where it lies; seen from `carrier` if there is one */
    Vec4 rest_rot; /* 0x10 the slope of the ground there */
    Vec4 velocity; /* 0x20 per frame */
    Vec4 spin; /* 0x30 turn of each frame, as a quaternion */
    u8 counted; /* 0x40 its value also goes into counted_bolts_total */
    u8 pad41[7];
    f32 curve_pitch; /* 0x48 it does not fly straight to the hero, but bends this much up */
    f32 curve_yaw; /* 0x4C and this much to the side */
    f32 roll; /* 0x50 */
    u8 no_ground; /* 0x54 1: at the start it does not look for the ground below */
    u8 flags; /* 0x55 BOLT_ROLLS_BACK */
    u8 hop_frames; /* 0x56 how long the little hop takes */
    u8 hop_left; /* 0x57 */
    f32 yaw; /* 0x58 */
    Moby *carrier; /* 0x5C the moving ground that it lies on, 0 none */
    Moby *target; /* 0x60 who it flies to */
    f32 pull_speed; /* 0x64 how fast it flies there */
    f32 start_z; /* 0x68 */
    s16 glint; /* 0x6C number of its sparkle in `glints`, -1 none */
    s16 glint_timer; /* 0x6E frames until the next one */
} BoltVars;

#define BOLT_ROLLS_BACK 1

/* Moby.state of a bolt. */
enum BoltState {
    BOLT_NEW = 0,
    BOLT_FALLS = 1,
    BOLT_LANDS = 2, /* the hop with which it comes to rest */
    BOLT_LIES = 3,
    BOLT_FLIES = 4 /* to the hero */
};

/* Places and turns that bolt_update works with, on one piece of the stack. */
typedef union BoltWork {
    struct {
        float way[4];
        float rot[4];
        float basis[12];
    } ground;
    struct {
        float basis[12];
        float way[4];
        float angles[4];
    } air;
} BoltWork;

/* A sparkle that shows for a moment (allocate_glint_slot). */
typedef struct Glint {
    float pos[4]; /* 0x00 */
    char pad10[4];
    short moby_index; /* 0x14 the moby that it is on */
    char pad16[10];
} Glint;

extern int cinematic_mode MACRO_ADDR;
extern CollisionHit coll_hit_result;
extern Glint glints[];
extern float l00_bolt_glint_local_offsets_by_class[][4];
extern Moby *moby_array_start MACRO_ADDR;
/* KEPT: the next ones have two names each: later code reaches them in another way. */
extern Moby *level_mobys_end_r __asm__("D_L00_0016009C") MACRO_ADDR;
extern float g_frame_time_sq_r __asm__("D_0015EE70") MACRO_ADDR;
extern int free_moby_slot_count MACRO_ADDR;
extern s32 g_current_level_index MACRO_ADDR;
extern CheckpointState current_level_state;
extern CheckpointState checkpoint_level_state;
extern unsigned char mission_state[] MACRO_ADDR;
extern unsigned char saved_mission_state[][16];

extern void update_bolt_grounded_pose(Moby *, void *, void *);
extern int begin_bolt_attraction_r(void *, void *, float, float) __asm__("func_L00_002A84B0");
extern float ApproachValue_r(float *, float, float) __asm__("func_00214D28");
extern void collect_bolt(Moby *);

/* The little hop: 0 at both ends, 1/4 in the middle (t goes from 1 to 0). */
#define HOP_HEIGHT(t) (-(((t) - 0.5f) * ((t) - 0.5f) - 0.25f))

/* A bolt (classes 13 to 16): one frame. It falls, bounces off walls, and lands with a little hop on ground that is flat
   enough; from then on it lies there, turning, also on ground that moves, and sparkles now and then. When the hero is
   near enough it flies to them in a curve and is collected. Bolts that came with the level stay gone then; of the
   others the ones that are far away and not seen go when there are few mobys left. */
void bolt_update(Moby *m) {
    BoltVars *vars = *(BoltVars **)&m->pvars;
    BoltWork work;
    float curve[12];

    if (cinematic_mode == 2) {
        m->visible = 0;
        m->flags |= MOBY_HIDDEN;
    } else {
        m->visible = 1;
        m->flags &= ~MOBY_HIDDEN;
    }
    switch (m->state) {
        case BOLT_NEW: {
            int on_ground;
            m->state = BOLT_LIES;
            m->unk73 = 20;
            m->flags |= 0x100;
            m->update_dist = 32;
            m->draw_dist = 32;
            if (random_integer_below(2) == 0) {
                vars->flags |= BOLT_ROLLS_BACK;
            }
            vec_scale_to_length(work.ground.way, &m->rot_row2, 0.2f);
            FastVecAdd(work.ground.way, work.ground.way, &m->pos);
            vec_scale_to_length(work.ground.rot, &m->rot_row2, -3.0f);
            FastVecAdd(work.ground.rot, work.ground.rot, &m->pos);
            on_ground = coll_line(work.ground.way, work.ground.rot, 0x22, 0, 0);
            if (vars->no_ground == 0 && on_ground != 0) {
                CollisionHit *hit;
                qcopy(&vars->rest_pos, &coll_hit_result.point);
                hit = &coll_hit_result;
                clear_u64_value(&vars->rest_rot);
                vars->rest_rot.f[2] = fast_atan2(hit->normal.f[0], hit->normal.f[1]);
                vars->rest_rot.f[1] = fast_atan2(hit->normal.f[2], vector_length_xy(&hit->normal));
                if (((Moby *)hit->moby) != 0 && get_moby_pvars_link((Moby *)hit->moby) != 0) {
                    vars->carrier = (Moby *)hit->moby;
                    convert_pose_to_reference_local(m, vars->carrier, &vars->rest_pos, &vars->rest_rot, &vars->rest_pos,
                                                    &vars->rest_rot);
                }
            } else {
                qcopy(&vars->rest_pos, &m->pos);
                clear_u64_value(&vars->rest_rot);
            }
            vars->roll = random_angle_radians();
            vars->yaw = random_angle_radians();
            vars->start_z = m->pos.z;
            vars->glint_timer = random_int_between(0, scale_ticks(600));
            vars->glint = -1;
            switch (m->oclass) {
                case BOLT_CLASS_ONE:
                    m->scale = m->pclass->scale * 0.65f;
                    break;
                case BOLT_CLASS_FIVE:
                    m->scale = m->pclass->scale * 0.7f;
                    break;
                case BOLT_CLASS_TWENTY:
                    m->scale = m->pclass->scale * 0.75f;
                    break;
                case BOLT_CLASS_FIFTY:
                    m->scale = m->pclass->scale * 0.6f;
                    break;
            }
            break;
        }
        case BOLT_FALLS: {
            float radius;
            float distance;
            vars->velocity.f[2] -= g_frame_time_sq_r * 10.8f;
            FastVecAdd(&m->pos, &m->pos, &vars->velocity);
            quaternion_to_rotation_basis(&vars->spin, work.ground.basis);
            multiply_matrix3x3(&m->rot_row0, work.ground.basis, &m->rot_row0);
            switch (m->oclass) {
                case BOLT_CLASS_ONE:
                    radius = 0.15f;
                    break;
                case BOLT_CLASS_FIVE:
                    radius = 0.23f;
                    break;
                case BOLT_CLASS_TWENTY:
                    radius = 0.23f;
                    break;
                default:
                    radius = 0.25f;
                    break;
            }
            /* It fell off something: the hero gets it anyway. */
            if (m->pos.z < vars->start_z - 2.0f) {
                Hero *hero = &g_hero;
                if (m->pos.z < hero->motion.pos.f[2] - 2.0f) {
                    begin_bolt_attraction_r(m, hero->moby, random_float_between(-15.0f, 15.0f) * DEG_TO_RAD, 0.0f);
                    break;
                }
            }
            if (coll_sphere(radius, &m->pos, 0x22, m) == 0) {
                break;
            }
            {
                CollisionHit *hit;
                qcopy(&vars->rest_pos, &coll_hit_result.point);
                hit = &coll_hit_result;
                clear_u64_value(&vars->rest_rot);
                vars->rest_rot.f[2] = fast_atan2(hit->normal.f[0], hit->normal.f[1]);
                vars->rest_rot.f[1] = fast_atan2(hit->normal.f[2], vector_length_xy(&hit->normal));
            }
            FastVecSub(work.ground.way, &m->pos, &coll_hit_result.point);
            reflect_vector(&vars->velocity, &vars->velocity, work.ground.way);
            distance = vec_distance_xy(&m->pos, &g_hero.motion.pos);
            {
                Hero *hero = &g_hero;
                if (distance < hero->reach_distance &&
                    absolute_float(m->pos.z - hero->motion.pos.f[2]) < hero->reach_height) {
                    if (hero->health.hp != 0) {
                        vec_scale_to_length(&vars->velocity, &vars->velocity,
                                            random_float_between(3.0f, 7.0f) * g_frame_time);
                        begin_bolt_attraction_r(m, hero->moby, 0.0f, 0.0f);
                    }
                    break;
                }
            }
            if (fast_atan2(work.ground.way[2], vector_length_xy(work.ground.way)) < DEG(45)) {
                CollisionHit *hit = &coll_hit_result;
                if (fast_atan2(hit->normal.f[2], vector_length_xy(&hit->normal)) < DEG(45)) {
                    m->state = BOLT_LANDS;
                    vars->hop_frames = vars->hop_left =
                        truncate_float_to_s32(multiply_global_factor(random_float_between(30.0f, 40.0f)));
                    if (((Moby *)hit->moby) != 0 && get_moby_pvars_link((Moby *)hit->moby) != 0) {
                        vars->carrier = (Moby *)hit->moby;
                        convert_pose_to_reference_local(m, vars->carrier, &vars->rest_pos, &vars->rest_rot,
                                                        &vars->rest_pos, &vars->rest_rot);
                    }
                    matrix_to_euler(&m->rot_row0, work.ground.rot);
                    build_quaternion_from_axis_rotations(&vars->spin, work.ground.rot);
                }
            }
            break;
        }
        case BOLT_LANDS: {
            float step;
            float t;
            update_bolt_grounded_pose(m, work.ground.rot, 0);
            work.ground.rot[2] += 0.25f;
            matrix_to_euler(&m->rot_row0, work.ground.way);
            build_quaternion_from_axis_rotations(work.ground.basis, work.ground.way);
            step = 1.0f / IntToFloat(vars->hop_left);
            t = IntToFloat(vars->hop_left) / IntToFloat(vars->hop_frames);
            quaternion_nlerp(&vars->spin, &vars->spin, work.ground.basis, step);
            lerp_vector(&m->pos, &m->pos, work.ground.rot, t);
            m->pos.z += HOP_HEIGHT(t) * ((float)vars->hop_frames * 0.025f);
            quaternion_to_rotation_basis(&vars->spin, &m->rot_row0);
            if (--vars->hop_left == 0) {
                m->state = BOLT_LIES;
                vars->hop_frames = vars->hop_left =
                    truncate_float_to_s32(multiply_global_factor(random_float_between(10.0f, 20.0f)));
            }
            break;
        }
        case BOLT_LIES: {
            float distance;
            distance = vec_distance_xy(&m->pos, &g_hero.motion.pos);
            {
                Hero *hero = &g_hero;
                if (distance < hero->reach_distance &&
                    absolute_float(m->pos.z - hero->motion.pos.f[2]) < hero->reach_height) {
                    begin_bolt_attraction_r(m, hero->moby, 0.0f, 0.0f);
                    break;
                }
            }
            if (level_mobys_end_r < m && free_moby_slot_count < 200 && distance > 48.0f && m->visible == 0) {
                DeleteMoby(m);
                break;
            }
            if (m->visible != 0 || vars->carrier != 0) {
                update_bolt_grounded_pose(m, 0, 0);
                if (vars->hop_left != 0) {
                    float t = IntToFloat(vars->hop_left) / IntToFloat(vars->hop_frames);
                    m->pos.z += HOP_HEIGHT(t) * ((float)vars->hop_frames * 0.0125f);
                    vars->hop_left--;
                }
                if (vars->glint >= 0) {
                    transform_vector_by_basis(work.ground.way, l00_bolt_glint_local_offsets_by_class[m->oclass],
                                              &m->rot_row0);
                    FastVecAdd(glints[vars->glint].pos, work.ground.way, &m->pos);
                    if (glints[vars->glint].moby_index != m - moby_array_start) {
                        vars->glint = -1;
                    }
                } else {
                    vars->glint_timer--;
                    if (vars->glint_timer <= 0) {
                        int shortest;
                        transform_vector_by_basis(work.ground.way, l00_bolt_glint_local_offsets_by_class[m->oclass],
                                                  &m->rot_row0);
                        FastVecAdd(work.ground.way, work.ground.way, &m->pos);
                        vars->glint = allocate_glint_slot(work.ground.way, m - moby_array_start, 1.4f);
                        shortest = scale_ticks(300);
                        vars->glint_timer = random_int_between(shortest, scale_ticks(600));
                    }
                }
            } else {
                if (vars->hop_left != 0) {
                    vars->hop_left--;
                }
            }
            break;
        }
        case BOLT_FLIES: {
            int below = 0;
            if (vars->target->oclass == MOBY_CLASS_RATCHET) {
                FastVecSub(work.ground.way, &m->pos, &g_hero.ground_point);
                transform_vector(work.ground.way, work.ground.way, g_hero.inv_rot_matrix);
                if (work.ground.way[2] < 0.0f) {
                    below = 1;
                }
            }
            if (below) {
                /* First up, out of the ground. */
                vec_scale_to_length(work.ground.way, &g_hero.rot_matrix[8], g_frame_time * 7.0f);
                FastVecSub(work.ground.rot, work.ground.way, &vars->velocity);
                ClampVectorLength(work.ground.rot, g_frame_time_sq_r * 50.0f);
                FastVecAdd(&vars->velocity, &vars->velocity, work.ground.rot);
            } else {
                /* Its own speed runs out, the pull grows. */
                float brake = g_frame_time_sq_r * 10.0f;
                if (brake < FastVecLength(&vars->velocity)) {
                    vec_scale_to_length(work.ground.way, &vars->velocity, brake);
                    FastVecSub(&vars->velocity, &vars->velocity, work.ground.way);
                }
                ApproachValue_r(&vars->pull_speed, g_frame_time * 48.0f, g_frame_time_sq_r * 16.0f);
                {
                    Hero *hero = &g_hero;
                    if (g_frame_time * 8.0f < hero->motion.speed_xy) {
                        vec_scale_to_length(work.ground.rot, &hero->motion.displacement,
                                            (hero->motion.speed_xy - g_frame_time * 8.0f) * 0.5f);
                        FastVecAdd(&m->pos, &m->pos, work.ground.rot);
                    }
                }
            }
            quaternion_to_rotation_basis(&vars->spin, work.air.basis);
            multiply_matrix3x3(&m->rot_row0, work.air.basis, &m->rot_row0);
            FastVecAdd(&m->pos, &m->pos, &vars->velocity);
            FastVecSub(work.air.way, &g_hero.motion.body_center, &m->pos);
            if (vars->pull_speed < FastVecLength(work.air.way)) {
                if (vars->curve_yaw != 0.0f || vars->curve_pitch != 0.0f) {
                    transform_vector_by_basis(work.air.way, work.air.way, g_hero.inv_rot_matrix);
                    clear_u64_value(work.air.angles);
                    work.air.angles[1] = vars->curve_pitch;
                    work.air.angles[2] = vars->curve_yaw;
                    euler_rotation_basis(curve, work.air.angles);
                    transform_vector_by_basis(work.air.way, work.air.way, curve);
                    transform_vector_by_basis(work.air.way, work.air.way, &g_hero);
                }
                vec_scale_to_length(work.air.way, work.air.way, vars->pull_speed);
                FastVecAdd(&m->pos, &m->pos, work.air.way);
                break;
            }
            collect_bolt(m);
            if (m < level_mobys_end_r) {
                current_level_state.mobys.killed[(short)m->save_id] = m->mission + 2;
                if (m->mission == 255 || (mission_state[m->mission] != 255 &&
                                          saved_mission_state[g_current_level_index][m->mission] == 255)) {
                    checkpoint_level_state.mobys.killed[(short)m->save_id] = m->mission + 2;
                }
            }
            DeleteMoby(m);
            break;
        }
    }
}

/* How many bolts came out of something in a level, by Moby.unkB1. */
typedef struct {
    u16 unk0;
    u16 bolts;
} BoltSourceStats;
extern s32 gBolts MACRO_ADDR;
extern s32 counted_bolts_total MACRO_ADDR;
extern BoltSourceStats bolt_source_stats[][64];

extern s32 current_moby_mission_complete MACRO_ADDR;
extern Moby *level_mobys_end SDATA(level_mobys_end);

/* The hero gets the bolt: 1, 5, 20 or 50 for its class. That goes into the bolt count, into what the level gave so far
   and what the thing it came out of gave. The counter shows, and two sparkles appear next to the bolt, which turn in
   opposite ways.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/entities/002a4830.c, FUN_L00_002a6b70. */
void collect_bolt(Moby *bolt) {
    Vec4 vel;
    Vec4 pos;
    s32 value;
    s32 spin;
    f32 scale;
    f32 size;
    Moby *source;

    switch (bolt->oclass) {
        default:
        case MOBY_CLASS_RATCHET:
            value = 1;
            break;
        case BOLT_CLASS_FIVE:
            value = 5;
            break;
        case BOLT_CLASS_TWENTY:
            value = 20;
            break;
        case BOLT_CLASS_FIFTY:
            value = 50;
            break;
    }

    source = bolt->parent;
    if (source && !(source->unkB1 & 0x80)) /* with this bit it has no number */
        bolt_source_stats[g_current_level_index][source->unkB1].bolts += value;
    gBolts += value;
    if (((BoltVars *)bolt->pvars)->counted || (current_moby_mission_complete && bolt < level_mobys_end))
        counted_bolts_total += value;
    level_bolts[g_current_level_index] += value;

    scale = 0.7f;
    show_hud_element(HUD_SLOT_BOLTS, HUD_ICON_BOLTS, initialize_bolt_counter_hud,
                     update_bolt_counter_hud_animation_and_visibility, draw_bolt_counter_hud_panel, &gBolts, 9999999);

    random_vector(&vel, g_frame_time * scale, g_frame_time);
    FastVecScale(&pos, &vel, 10.0f);
    FastVecAdd(&pos, &pos, &bolt->pos);
    spin = random_integer_below(2);
    if (spin == 0)
        spin--;
    size = random_float_between(0.4f, 0.5f);
    PartType53Spawn(&pos, scale_ticks(25), size * 0.2f, size, 0x7F207F7F, 0, spin, &vel, 0.0f);
    spin = -spin;
    PartType53Spawn(&pos, scale_ticks(25), size * 0.14f, size * scale, 0x7F7F7F7F, 1, spin, &vel, 0.0f);
}

/* Puts a bolt where it lies, turning: at rest_pos, tilted with the ground, or on its carrier. When the carrier goes
   away, or the bolt no longer touches it, the bolt falls off with the speed that the carrier had. Gives the place in
   `pos` and the slope in `rot` (0: not wanted). */
void update_bolt_grounded_pose(Moby *moby, void *pos, void *rot) {
    BoltVars *vars = (BoltVars *)moby->pvars;
    float own_basis[12];
    float ground_basis[12];
    float angles[4];
    float side[4];
    float place[4];
    float slope[4];
    float away[4];
    float up[4];
    float roll_speed, tilt, height, offset, radius;

    if (vars->carrier != 0) {
        transform_attachment_pose((int)moby, vars->carrier, &vars->rest_pos, &vars->rest_rot, place, slope);
    } else {
        qcopy(place, &vars->rest_pos);
        qcopy(slope, &vars->rest_rot);
    }
    switch (moby->oclass) {
        case BOLT_CLASS_ONE:
            roll_speed = 0.04f;
            tilt = -0.25f;
            height = 0.04875f;
            offset = 0.325f;
            radius = 0.15f;
            break;
        case BOLT_CLASS_FIVE:
            roll_speed = 0.03f;
            tilt = -0.5f;
            height = 0.0245f;
            offset = 0.35f;
            radius = 0.23f;
            break;
        case BOLT_CLASS_TWENTY:
            roll_speed = 0.025f;
            tilt = -0.4f;
            height = 0.05625f;
            offset = 0.375f;
            radius = 0.23f;
            break;
        default:
            roll_speed = 0.0175f;
            tilt = -0.35f;
            height = 0.135f;
            offset = 0.3f;
            radius = 0.25f;
            break;
    }
    if (vars->flags & BOLT_ROLLS_BACK) {
        vars->roll = FastAddRots(vars->roll, roll_speed);
        vars->yaw = FastAddRots(vars->yaw, -0.0125f);
    } else {
        vars->roll = FastSubRots(vars->roll, roll_speed);
        vars->yaw = FastSubRots(vars->yaw, -0.0125f);
    }
    qcopy(angles, &vars->roll); /* roll and yaw, with other things between them */
    angles[1] = tilt;
    euler_rotation_basis(own_basis, angles);
    euler_rotation_basis(ground_basis, slope);
    multiply_matrix3x3(&moby->rot_row0, ground_basis, own_basis);
    FastVecScale(&moby->pos, &ground_basis[8], height);
    FastVecScale(side, &moby->rot_row0, offset);
    FastVecAdd(&moby->pos, &moby->pos, side);
    FastVecAdd(&moby->pos, &moby->pos, place);
    if (pos != 0)
        qcopy(pos, place);
    if (rot != 0)
        qcopy(rot, slope);
    if (moby->state == BOLT_LIES) {
        Moby *carrier = vars->carrier;
        if (carrier != 0 && vars->hop_left == 0) {
            int falls;
            char *link;
            if (carrier->state == 254 || vars->carrier->state == 253) {
                falls = 1;
            } else {
                falls = coll_sphere(radius, &moby->pos, 0x22, moby) == 0;
            }
            if (falls) {
                moby->state = BOLT_FALLS;
                clear_u64_value(&vars->spin);
                vars->spin.f[3] = 1.0f;
                link = get_moby_pvars_link(vars->carrier);
                if (link != 0) {
                    qcopy(&vars->velocity, link + 16);
                } else {
                    clear_u64_value(&vars->velocity);
                }
                vec_scale_to_length(up, &ground_basis[8], g_frame_time);
                vec_scale_to_length(away, &moby->rot_row0, g_frame_time);
                FastVecAdd(up, up, away);
                FastVecAdd(&vars->velocity, &vars->velocity, up);
                FastVecAdd(&moby->pos, &moby->pos, &vars->velocity);
                vars->carrier = 0;
            }
        }
    }
}
extern int last_bolt_attraction_sound_frame_gp SDATA(last_bolt_attraction_sound_frame_gp);
extern float bolt_spin_angle_limit_degrees_gp SDATA(bolt_spin_angle_limit_degrees_gp);

/* Lets a bolt fly to the target, in a curve bent by the two angles, if it does not already. The first one in three
   frames makes a sound and goes the straight way; the others get a curve by chance if the caller gave none. */
int begin_bolt_attraction(void *bolt, int target_address, float curve_yaw, float curve_pitch) {
    Moby *moby = bolt;
    Moby *target = (Moby *)target_address;
    union {
        float basis[12];
        struct {
            float axis[4];
            float way[4];
        } v;
    } work;
    BoltVars *vars = (BoltVars *)moby->pvars;

    if (moby->state == BOLT_FLIES) {
        return 0;
    }
    if (last_bolt_attraction_sound_frame_gp + scale_ticks(3) < level_frame_counter ||
        level_frame_counter < last_bolt_attraction_sound_frame_gp) {
        last_bolt_attraction_sound_frame_gp = level_frame_counter;
        Moby_PlaySound(0, 32, (int)moby);
    } else {
        if (curve_yaw == 0.0f) {
            curve_yaw = random_float_between(-30.0f, 30.0f) * DEG_TO_RAD;
        }
        if (curve_pitch == 0.0f) {
            curve_pitch = random_float_between(0.0f, 30.0f) * DEG_TO_RAD;
        }
    }
    if (moby->state == BOLT_LIES) {
        euler_rotation_basis(work.basis, &vars->rest_rot);
        vec_scale_to_length(&vars->velocity, &work.basis[8], random_float_between(3.0f, 7.0f) * g_frame_time);
    }
    vars->curve_yaw = curve_yaw;
    vars->curve_pitch = curve_pitch;
    vars->pull_speed = 0.0f;
    vars->target = target;
    FastVecSub(work.v.way, &target->pos, &moby->pos);
    FastVecCross(work.v.axis, &vars->velocity, work.v.way);
    vec_scale_to_length(&vars->spin, work.v.axis, 1.0f);
    build_quaternion_from_axis_angle(
        &vars->spin, &vars->spin,
        random_float_between(bolt_spin_angle_limit_degrees_gp * 0.333f, bolt_spin_angle_limit_degrees_gp) * DEG_TO_RAD *
            g_frame_time);
    moby->state = BOLT_FLIES;
    return 1;
}

extern void *g_hero_moby; /* g_hero.moby */

/* Flags for spawn_bolt_by_value. */
#define BOLT_SPAWN_FLIES 2 /* goes to the hero at once */
#define BOLT_SPAWN_CURVES 16 /* and in a curve */

/* Makes a bolt that is worth `value` (1, 5, 20 or 50) at `pos`, flying with `vel`, in the colour of the light on what
   it comes out of. When there is no room for a moby the value goes straight into the bolt count.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/entities/002a4830.c, FUN_L00_002a7438. */
Moby *spawn_bolt_by_value(Moby *source, void *pos, void *vel, int flags, int value, int counted) {
    f32 axis[4] __attribute__((aligned(16)));
    f32 way[4] __attribute__((aligned(16)));
    Moby *m;
    BoltVars *vars;
    Moby *root;
    u8 *color;
    float scale;
    float spin;
    float angle;

    switch (value) {
        default:
        case 1:
            m = (Moby *)CreateMoby(BOLT_CLASS_ONE);
            scale = 0.65f;
            break;
        case 5:
            m = (Moby *)CreateMoby(BOLT_CLASS_FIVE);
            scale = 0.7f;
            break;
        case 20:
            m = (Moby *)CreateMoby(BOLT_CLASS_TWENTY);
            scale = 0.75f;
            break;
        case 50:
            m = (Moby *)CreateMoby(BOLT_CLASS_FIFTY);
            scale = 0.6f;
            break;
    }
    if (0 != m) {
        vars = (BoltVars *)m->pvars;
        vars->counted = counted;
        /* What the source itself came out of counts. */
        root = source;
        if (source != 0) {
            while (root->parent != 0)
                root = root->parent;
        }
        m->parent = root;
        m->unk73 = 20;
        m->flags |= 0x100;
        m->update_dist = 64;
        m->draw_dist = 64;
        m->visible = 1;
        m->state = BOLT_FALLS;
        m->scale = m->pclass->scale * scale;
        euler_rotation_basis(&m->rot_row0, &m->rot);
        if ((source->flags & 0x20) && (color = *(u8 **)(source->pvars + 12)) != 0)
            set_moby_color(m, color[4], color[5], color[6]);
        else
            m->spawn_frame = source->spawn_frame;
        vars->glint_timer = random_int_between(0, scale_ticks(600));
        vars->glint = -1;
        qcopy(&m->pos, pos);
        qcopy(&vars->velocity, vel);
        if (random_integer_below(2))
            vars->flags |= BOLT_ROLLS_BACK;
        vars->roll = random_angle_radians();
        vars->yaw = random_angle_radians();
        vars->start_z = m->pos.z;
        spin = random_float_between(0.0f, bolt_spin_angle_limit_degrees_gp) * DEG_TO_RAD * g_frame_time;
        FastVecSub(way, &source->pos, &m->pos);
        FastVecCross(axis, &vars->velocity, way);
        vec_scale_to_length(&vars->spin, axis, 1.0f);
        build_quaternion_from_axis_angle(&vars->spin, &vars->spin, spin);
        if (flags & BOLT_SPAWN_FLIES) {
            angle = 0.0f;
            if (flags & BOLT_SPAWN_CURVES)
                angle = random_float_between(-30.0f, 30.0f) * DEG_TO_RAD;
            begin_bolt_attraction_r(m, g_hero_moby, angle, 0.0f);
        }
        moby_build_matrix(m);
    } else {
        gBolts += value;
    }
    return m;
}


/* The trail of one swing of the wrench (g_effects): a strip of quads that the picture runs along. Our names. */
typedef struct SwingTrail {
    short key_row[4]; /* 0x00 the quads with colours of their own */
    unsigned int key_color[4][4]; /* 0x08 for each of their corners */
    float speed; /* 0x48 of the picture */
    Vec4 *points; /* 0x4C */
    short (*quads)[4][2]; /* 0x50 for each corner: number of the point, number of the place in the picture */
    float *uv; /* 0x54 */
    short count; /* 0x58 of quads */
    float uv_step; /* 0x5C */
} SwingTrail;

enum SwingTrailId { TRAIL_SWING_1 = 0, TRAIL_SWING_2 = 1, TRAIL_SWING_3 = 2, TRAIL_SLAM = 3 };

extern SwingTrail g_effects[];
extern int last_frame MACRO_ADDR;
/* KEPT: a float, but the code only matches when it is read through a short. */
extern short uv_scale;
#define TRAIL_UV_SCALE (*(float *)&uv_scale)

#define IS_COMBO_SWING(anim) ((unsigned)((anim) - HERO_ANIM_WRENCH_COMBO) < 3)

/* Draws the trail behind the wrench: one for each of the three swings in a row, and a bluish one for the slam. It stays
   where the hero was when the swing began, but moves along with them. */
void draw_wrench_swing_effect(void *moby) {
    Moby *wrench = (Moby *)moby;
    WrenchVars *vars;
    SwingTrail *trail;
    WorldQuad quad;
    int key0, key1, key2, key3;
    unsigned int color;
    float size, strength;
    int texture, id, blend;
    int anim;
    int i, j, frames, now;
    float frame, shift;

    vars = (WrenchVars *)wrench->pvars;
    if (vars == 0)
        return;
    if (vars->trail_frame == 0.0f)
        return;
    if (vars->trail_frame == 1.0f) {
        if (g_hero.moby->seq != g_hero.moby->prev_seq) {
            vars->trail_frame = 0.0f;
            return;
        }
        if (g_hero.moby->seq == 255) {
            vars->trail_frame = 0.0f;
            return;
        }
    }
    size = 1.0f;
    texture = 20;
    blend = 1;
    color = 0x808080;
    strength = size;
    if (!(IS_COMBO_SWING(g_hero.moby->seq) || g_hero.moby->seq == HERO_ANIM_WRENCH_SLAM))
        anim = vars->trail_anim;
    else
        anim = g_hero.moby->seq;
    if (anim == HERO_ANIM_WRENCH_COMBO) {
        vars->trail_anim = anim;
        id = TRAIL_SWING_1;
    } else if (anim == HERO_ANIM_WRENCH_COMBO + 1) {
        vars->trail_anim = anim;
        id = TRAIL_SWING_2;
    } else if (anim == HERO_ANIM_WRENCH_COMBO + 2) {
        vars->trail_anim = anim;
        id = TRAIL_SWING_3;
    } else {
        vars->trail_anim = HERO_ANIM_WRENCH_SLAM;
        strength = 0.7f;
        id = TRAIL_SLAM;
        size = 1.25f;
        texture = 12;
        blend = 2;
        color = 0x408080;
    }
    frame = vars->trail_frame;
    trail = &g_effects[id];
    key0 = trail->key_row[0];
    key1 = trail->key_row[1];
    key2 = trail->key_row[2];
    key3 = trail->key_row[3];
    if (frame == 1.0f) {
        Moby *hero_moby = g_hero.moby;
        qcopy(&vars->trail_matrix[0], &hero_moby->rot_row0);
        qcopy(&vars->trail_matrix[1], &hero_moby->rot_row1);
        qcopy(&vars->trail_matrix[2], &hero_moby->rot_row2);
        last_frame = level_frame_counter;
    }
    now = level_frame_counter;
    frames = now - last_frame;
    if (frames <= 0)
        frames = 1;
    vars->trail_frame = frame + (float)frames * trail->speed;
    last_frame = now;
    if ((float)(trail->count * 2) <= vars->trail_frame) {
        /* It is over; during a swing it only stops. */
        int swing = g_hero.moby->seq;
        if (IS_COMBO_SWING(swing))
            return;
        if (swing != HERO_ANIM_WRENCH_SLAM)
            vars->trail_frame = 0.0f;
        return;
    }
    quad.tex0 = GetEffectTex(texture);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_EDGE;
    quad.alpha = (blend << 2) | (GS_BLEND_FIXED(128) | 0x40); /* GS_BLEND_MIX or GS_BLEND_ADD */
    qcopy(&vars->trail_matrix[3], &g_hero.moby->pos);
    for (i = 0; i < trail->count; i++) {
        for (j = 0; j < 4; j++) {
            int point = trail->quads[i][j][0];
            float *uv;
            if (i == key0)
                quad.color[j] = trail->key_color[0][j];
            else if (i == key1)
                quad.color[j] = trail->key_color[1][j];
            else if (i == key2)
                quad.color[j] = trail->key_color[2][j];
            else if (i == key3)
                quad.color[j] = trail->key_color[3][j];
            else
                quad.color[j] = 0x50808080;
            quad.color[j] = (truncate_float_to_s32(((int)quad.color[j] >> 24) * strength) << 24) | color;
            FastVecScale(&quad.corner[j], &trail->points[point], size);
            uv = (float *)(trail->quads[i][j][1] * 8 + (int)trail->uv);
            shift = 1.0f - vars->trail_frame * trail->uv_step;
            quad.uv[j][0] = (uv[0] - 0.5f) * TRAIL_UV_SCALE + 0.5f;
            quad.uv[j][1] = (uv[1] - 0.5f) * TRAIL_UV_SCALE + 0.5f + shift;
        }
        draw_world_quad(&quad, vars, 0);
    }
}

/* When the hero turns a crank, the wrench plays the animation that fits to theirs (64 and 65: at the same frame), and
   goes back to its normal one after that. */
void update_wrench_animation_from_hero_state(Moby *m) {
    Hero *hero = &g_hero;
    int anim;
    if (hero->state.current == HERO_STATE_CRANK) {
        int hero_anim = hero->moby->prev_seq;
        anim = 11;
        if (hero_anim == 64)
            anim = 19;
        if (hero_anim == 65)
            anim = 18;
        if (anim >= 18 && anim <= 19) {
            m->seq = anim;
            m->prev_seq = anim;
            m->anim_time = hero->moby->anim_time;
            m->frame = hero->moby->frame;
            m->prev_frame = hero->moby->prev_frame;
            if (hero->moby->seq != hero->moby->prev_seq) {
                m->frame = m->prev_frame;
            }
            update_moby_animation_state(m);
        } else {
            MobyBlendAnimation(m, anim, 0, scale_ticks(7));
        }
    } else if (hero->state.prev == HERO_STATE_CRANK) {
        if (hero->state_timer == 1) {
            MobyBlendAnimation(m, 1, 0, scale_ticks(17));
        }
    }
}
extern Moby *g_coll_hit_moby;

/* Which of the two hit sounds of the wrench fits to the moby that it hit: 0 or 1. */
int get_wrench_hit_sound_variant(void) {
    int sound = 0;
    MobyTargetInfo *info = 0;
    if (g_coll_hit_moby != 0)
        info = get_moby_target_info_lvl(g_coll_hit_moby);
    if (info != 0)
        sound = info->wrench_sound == 1;
    return sound;
}

/* 1 if the moby that the wrench hit is so hard that the wrench bounces off. */
int should_trigger_wrench_hit_reaction(void) {
    MobyTargetInfo *info = get_moby_target_info_lvl(g_coll_hit_moby);
    if (info != 0) {
        if (info->flags & MOBY_INFO_HARD) {
            return 1;
        }
    }
    return 0;
}

/* KEPT: PartType53Spawn with its floats behind the rest; with the order of the header the code is different. */
extern void PartType53Spawn_v(void *, int, int, int, int, void *, float, float, float) __asm__("func_L00_00272F00");

/* Adds n pairs of sparkles, which fly off in any direction. Each one starts a bit away from the last one: `pos` moves. */
void emit_randomized_sparkle_pairs(float *pos, int n) {
    float velocity[8];
    int i;

    for (i = 0; i < n; i++) {
        float size = random_float_between(0.1f, 2.0f);
        int spin = random_integer_below(2);
        float yaw, pitch;

        if (spin == 0) {
            spin = spin - 1;
        }
        yaw = random_angle_radians();
        pitch = random_float_between(DEG(20), DEG(88));
        BuildSphericalOffset(velocity, random_float_between(0.05f, 0.1f), yaw, pitch);
        qcopy(velocity + 4, pos);
        pos[0] += randf_sym(0.0f, 0.15f);
        pos[1] += randf_sym(0.0f, 0.15f);
        pos[2] += randf_sym(0.0f, 0.15f);
        PartType53Spawn_v(pos, scale_ticks(30), 0x7F207F7F, 0, spin, velocity, size * 0.1f, size, 0.0030f);
        spin = -spin;
        PartType53Spawn_v(pos, scale_ticks(30), 0x7F7F7F7F, 1, spin, velocity, size * 0.07f, size * 0.7f, 0.0030f);
    }
}
typedef float V[4] __attribute__((aligned(16)));
extern V collision_hit_point; /* coll_hit_result.point */
extern V g_debug_camera; /* gCameraLvl.pos */

/* Sparks where the wrench hit, and more of them for the slam. */
void spawn_wrench_impact_effects(Moby *m) {
    V velocity;
    V pos;
    float distance, pitch, spark_pitch, spark_yaw;
    int i, frames;
    CollisionHit *hit;
    FastVecSub(velocity, g_debug_camera, collision_hit_point);
    distance = vector_length_xy(velocity);
    pitch = -fast_atan2(distance, velocity[2]);
    fast_atan2(velocity[0], velocity[1]);
    for (i = 19; i >= 0; i--) {
        spark_pitch = FastAddRots(randf_sym(0.0f, DEG(180)), pitch);
        spark_yaw = FastAddRots(randf_sym(0.0f, DEG(180)), pitch);
        BuildSphericalOffset(velocity, 0.2f, spark_yaw, spark_pitch);
        FastVecScale(pos, velocity, random_float_between(1.0f, 3.0f));
        FastVecAdd(pos, pos, collision_hit_point);
        spawn_two_point_effect_particle(pos, velocity);
    }
    hit = &coll_hit_result;
    for (i = 9; i >= 0; i--) {
        pos[0] = hit->point.f[0] + randf_sym(0.0f, 0.1f);
        pos[1] = hit->point.f[1] + randf_sym(0.0f, 0.1f);
        pos[2] = hit->point.f[2] + randf_sym(0.0f, 0.1f);
        spark_pitch = FastAddRots(randf_sym(0.0f, DEG(180)), pitch);
        spark_yaw = FastAddRots(randf_sym(0.0f, DEG(180)), pitch);
        BuildSphericalOffset(velocity, 0.05f, spark_yaw, spark_pitch);
        frames = random_int_between(scale_ticks(10), scale_ticks(20));
        spawn_burst(pos, velocity, 0x4F007FFF, 0x1FFFFFFF, frames, 1, 20000.0f);
    }
    if (((WrenchVars *)m->pvars)->trail_anim == HERO_ANIM_WRENCH_SLAM)
        emit_randomized_sparkle_pairs(collision_hit_point, 10);
}
extern Moby *suck_moby_list MACRO_ADDR;

extern int begin_bolt_attraction(void *, int, float, float);

/* MobyClass.type of the bolts. */
#define MOBY_TYPE_BOLT 19

/* The wrench on its way back takes things along: one bolt or one piece of ammo that is within 2.7 goes to the hero. */
void process_mobies_near_returning_wrench(Moby *wrench) {
    Moby *m = suck_moby_list;
    if (m != 0) {
        Hero *hero = &g_hero;
        do {
            int state = m->state;
            if (state == 254)
                return;
            if (state == 253)
                return;
            if (m != 0 && m->pclass != 0 && m->pclass->type == MOBY_TYPE_BOLT) {
                if (fast_vec_dist(&m->pos, &wrench->pos) < 2.7f) {
                    float curve = random_float_between(-30.0f, 30.0f);
                    if (begin_bolt_attraction(m, (int)hero->moby, curve * DEG_TO_RAD, 0.0f))
                        return;
                }
            } else {
                if (is_bomb_glove_ammo_cc_de_3ee_d6_e1_d5_or_df(m) != 0) {
                    if (fast_vec_dist(&m->pos, &wrench->pos) < 2.7f) {
                        if (try_collect_ammo_pickup(m))
                            return;
                    }
                }
            }
            m = m->next;
        } while (m != 0);
    }
}

/* Makes the way that a hit reaches shorter, the more it points away from where the hero looks: to 70% at 105 degrees. */
void scale_wrench_collision_vector_by_heading(float *way) {
    float widest = DEG(105);
    float yaw = fast_atan2(way[0], way[1]);
    float angle = FastDiffRots(g_hero.motion.rot.f[2], yaw);
    if (angle > widest)
        angle = widest;
    vec_scale_to_length(way, way, FastVecLength(way) * ((widest - angle) / widest * 0.3f + 0.7f));
}

extern HeroAttack attack_records[];
extern Moby *coll_sphere_moby_hits[];
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time_cube MACRO_ADDR;
extern unsigned char voice_pool[];
extern char hero_globals_base[];

/* KEPT: coll_sphere_mobys with the radius as the second argument, as the code sets it up in that order. */
extern int coll_sphere_mobys_v(void *, float, int, void *, void *) __asm__("func_L00_001F2BE8");

/* What wrench_update works with, on one piece of the stack: places and ways, and the hit that it sends out. */
typedef union WrenchWork {
    V v[8];
    Vec4 q[8];
    HitInfo swing_hit; /* in v[0] to v[2] */
    struct {
        Vec4 pad0;
        HitInfo hit; /* in v[1] to v[3] */
    } flight;
} WrenchWork;

static __inline__ Hero *get_hero(void) {
    return &g_hero;
}

/* KEPT: g_hero.wrench_tip by way of hero_globals_base, and the hero from there. */
static __inline__ float *wrench_tip(void) {
    return (float *)(hero_globals_base + 6173);
}

#define WRENCH_HANDLE (wrench_tip() - 4) /* g_hero.wrench_handle */

static __inline__ Hero *hero_from_tip(void) {
    return (Hero *)((char *)wrench_tip() - 2560);
}

/* KEPT: a test of two sequences in a row, as an unsigned long. */
static __inline__ unsigned long anims_after_15(int anim) {
    return (unsigned char)(anim - 15);
}

/* Stops the sound of the flying wrench. */
#define STOP_WRENCH_VOICE                                                                     \
    voice = get_hero()->wrench_voice;                                                         \
    if (voice != -1) {                                                                        \
        unsigned char *row = voice_pool + voice * 112;                                        \
        if (((VoicePoolRow *)row)->owner == get_hero()->moby && ((VoicePoolRow *)row)->state) \
            Sound_StopSlot(voice);                                                            \
    }                                                                                         \
    get_hero()->wrench_voice = -1;

/* OmniWrench: one frame. In the hand it follows what the hero does: it looks for a target while they look round with R1
   or R2, folds away while it is hidden, and during a swing it hits what is between handle and tip, along the way they
   went since the last frame. A swing can hit one thing with a sound and sparks; hard things bounce the hero back. Walls
   in front of the hero count too, and the slam hits the ground. Thrown, it turns and goes slower until it stops or hits
   something, then it comes back faster and faster, takes bolts along, hits what is on its way and ends in the hand. */
void wrench_update(Moby *m) {
    WrenchVars *vars = (WrenchVars *)m->pvars;
    WrenchWork work;
    Hero *hero = get_hero();
    hero->items[0].switch_lock = 0;
    if (hero->items[0].state == HERO_ITEM_RELEASED)
        return;
    switch (m->state) {
        case WRENCH_IN_HAND: {
            int hero_state;
            int anim;
            Moby *hero_moby;
            HeroAttack *attack;
            int can_hit;
            int bounces;
            float angle_off, yaw;
            m->parent = hero->moby;
            hero_state = hero->state.current;
            if (hero_state == HERO_STATE_LOOK) {
                if (pad_held & (PAD_R2 | PAD_R1))
                    EffectQueue_Add((int)m, 0xFF917267, 1.0f, 0.0f, 0, 37, -1, 90.0f, 4);
                vars->has_target = 0;
                BuildSphericalOffset(work.v[0], 10.0f, gCameraLvl.rot.f[2], -gCameraLvl.rot.f[1]);
                FastVecAdd(work.v[0], work.v[0], &gCameraLvl.pos);
                if (coll_line(&gCameraLvl.pos, work.v[0], 4, (int)hero->moby, 0)) {
                    vars->has_target = hero_state;
                    qcopy(&vars->target, collision_hit_point);
                }
            }
            AddDrawCallback(draw_wrench_swing_effect, m);
            anim = m->prev_seq;
            if ((unsigned char)anim != 0) {
                if ((unsigned char)anim == 14) {
                    if (m->anim_flags & 2)
                        MobyBlendAnimation(m, 1, 0, scale_ticks(5));
                    return;
                } else if (get_hero()->hide_wrench) {
                    if (anims_after_15(anim) >= 2U)
                        MobyBlendAnimation(m, 15, 0, scale_ticks(4));
                    else if ((m->anim_flags & 2) && (unsigned char)anim == 15)
                        MobyBlendAnimation(m, 16, 0, scale_ticks(5));
                    return;
                } else if (anims_after_15(anim) < 2U) {
                    MobyBlendAnimation(m, 14, 0, scale_ticks(2));
                    return;
                }
            }
            if ((m->anim_flags & 2) && get_hero()->state.current != HERO_STATE_CRANK && m->prev_seq != 1)
                MobyBlendAnimation(m, 1, 0, scale_ticks(5));
            update_wrench_animation_from_hero_state(m);
            {
                int current_state = get_hero()->state.current;
                if (current_state != HERO_STATE_WRENCH_COMBO && current_state != HERO_STATE_ATTACK_BOUNCE &&
                    current_state != HERO_STATE_GRIND_ATTACK && current_state != HERO_STATE_MAGNET_ATTACK &&
                    current_state != HERO_STATE_WRENCH_SLAM) {
                    int anim2 = m->prev_seq;
                    if ((unsigned int)anim2 >= 3 && m->prev_seq < 6)
                        MobyBlendAnimation(m, 1, 0, scale_ticks(4));
                }
            }
            hero_moby = get_hero()->moby;
            if (hero_moby->prev_seq != hero_moby->seq || (int)hero_moby->prev_frame - hero_moby->frame >= 3)
                vars->swing_count++;
            m->anim_speed = get_hero()->anim_speed;
            attack = &attack_records[get_hero()->attack_record];
            if (get_hero()->state.control_mode != HERO_MODE_ATTACK &&
                get_hero()->state.current != HERO_STATE_GRIND_ATTACK)
                break;
            can_hit = 1;
            bounces = 0;
            if (get_hero()->anim_changing || get_hero()->anim_frame < (float)attack->hit_start_frame ||
                (float)attack->hit_end_frame < get_hero()->anim_frame)
                can_hit = 0;
            {
                int new_trail = 0;
                if (vars->trail_count != vars->swing_count) {
                    Moby *hero_moby2 = get_hero()->moby;
                    int swing = hero_moby2->seq;
                    if (swing == hero_moby2->prev_seq) {
                        if (swing == HERO_ANIM_WRENCH_COMBO)
                            new_trail = 0.0f <= get_hero()->anim_frame;
                        else if (swing == HERO_ANIM_WRENCH_COMBO + 1)
                            new_trail = 0.0f <= get_hero()->anim_frame;
                        else if (swing == HERO_ANIM_WRENCH_COMBO + 2)
                            new_trail = 12.0f <= get_hero()->anim_frame;
                        else if (swing == HERO_ANIM_WRENCH_SLAM)
                            new_trail = 23.0f <= get_hero()->anim_frame;
                    }
                }
                if (new_trail) {
                    vars->trail_frame = 1.0f;
                    vars->trail_count = vars->swing_count;
                }
            }
            angle_off = 0.0f;
            yaw = get_hero()->motion.rot.f[2];
            qcopy(&get_hero()->last_wrench_tip, &get_hero()->wrench_tip);
            qcopy(&get_hero()->last_wrench_handle, &get_hero()->wrench_handle);
            moby_point_position(m, 1, &get_hero()->wrench_tip);
            moby_point_position(get_hero()->moby, 0, &get_hero()->wrench_handle);
            if (get_hero()->state.current == HERO_STATE_WRENCH_COMBO ||
                get_hero()->state.current == HERO_STATE_MAGNET_ATTACK ||
                get_hero()->state.current == HERO_STATE_GRIND_ATTACK) {
                yaw = fast_atan2(get_hero()->wrench_tip.f[0] - get_hero()->motion.pos.f[0],
                                 get_hero()->wrench_tip.f[1] - get_hero()->motion.pos.f[1]);
                if (attack_records[get_hero()->attack_record].swing == 1)
                    yaw = FastAddRots(yaw, -DEG(90));
                else
                    yaw = FastAddRots(yaw, DEG(90));
            }
            FastVecSub(work.v[0], wrench_tip(), WRENCH_HANDLE);
            vec_scale_to_length(work.v[0], work.v[0], FastVecLength(work.v[0]) + 0.17f);
            if (hero_from_tip()->state.control_mode != HERO_MODE_GRIND &&
                hero_from_tip()->state.current != HERO_STATE_MAGNET_ATTACK &&
                hero_from_tip()->state.current != HERO_STATE_WRENCH_SLAM) {
                angle_off =
                    FastDiffRots(hero_from_tip()->motion.rot.f[2],
                                 fast_atan2(hero_from_tip()->wrench_tip.f[0] - hero_from_tip()->motion.pos.f[0],
                                            hero_from_tip()->wrench_tip.f[1] - hero_from_tip()->motion.pos.f[1]));
                if (angle_off > DEG(90))
                    can_hit = 0;
                scale_wrench_collision_vector_by_heading(work.v[0]);
            }
            FastVecAdd(wrench_tip(), WRENCH_HANDLE, work.v[0]);
            if (hero_from_tip()->state.current != HERO_STATE_GRIND_ATTACK &&
                hero_from_tip()->state.current != HERO_STATE_MAGNET_ATTACK && angle_off < DEG(70) &&
                scale_ticks(10) < hero_from_tip()->state_timer) {
                float angle;
                qcopy(work.v[0], &hero_from_tip()->motion.pos);
                work.v[0][2] += 0.5f;
                angle = fast_atan2(hero_from_tip()->wrench_tip.f[0] - hero_from_tip()->motion.pos.f[0],
                                   hero_from_tip()->wrench_tip.f[1] - hero_from_tip()->motion.pos.f[1]);
                qcopy(work.v[1], &hero_from_tip()->motion.pos);
                work.v[1][2] += 0.5f;
                work.v[2][0] = FastCos(angle) * 1.4f;
                work.v[2][1] = FastSin(angle) * 1.4f;
                work.v[2][2] = 0.0f;
                scale_wrench_collision_vector_by_heading(work.v[2]);
                FastVecAdd(work.v[1], work.v[1], work.v[2]);
                if (!hero_from_tip()->wrench_hit_latch && coll_line(work.v[0], work.v[1], 2, 0, 0) && CollType()) {
                    if (!coll_hit_result.moby || is_nonnull_moby_outside_table_or_class_range_500_to_540_or_class_502(
                                                     (char *)coll_hit_result.moby)) {
                        hero_from_tip()->wrench_hit_latch = 1;
                        Moby_PlaySound(2, 0, (int)m);
                        spawn_wrench_impact_effects(m);
                        if (coll_hit_result.moby) {
                            work.v[3][0] = FastCos(yaw);
                            work.v[3][1] = FastSin(yaw);
                            work.v[3][2] = 0.0f;
                            PostHitMessage(coll_hit_result.moby, (int)m, 0x10000, &coll_hit_result.point, work.v[3],
                                           1.0f);
                        }
                    }
                }
            }
            if (get_hero()->state.current == HERO_STATE_WRENCH_SLAM && test_hero_animation_frame_window(27.0f)) {
                Moby_PlaySound(2, 0, (int)m);
                qcopy(work.v[0], &get_hero()->wrench_tip);
                qcopy(work.v[1], work.v[0]);
                offset_hero_position_against_gravity(work.v[0], work.v[0], 0.7f);
                offset_hero_position_against_gravity(work.v[1], work.v[1], -0.9f);
                if (coll_line(work.v[0], work.v[1], 2, 0, 0))
                    spawn_wrench_impact_effects(m);
            }
            if (can_hit) {
                int count = 1;
                float scale = 1.0f, radius;
                if (get_hero()->state.current == HERO_STATE_WRENCH_SLAM) {
                    scale = 1.55f;
                    count = 2;
                }
                work.v[3][0] = FastCos(yaw);
                work.v[3][1] = FastSin(yaw);
                work.v[3][2] = 0.0f;
                make_hit_descriptor(work.v[0], m, 0x10000, (float)count, work.v[3]);
                vec_set_length_xy(work.v[0], work.v[0], scale);
                work.swing_hit.push.f[2] = 1.0f;
                work.swing_hit.push.f[3] = HIT_PUSH_MARK;
                work.swing_hit.strength = 1;
                work.swing_hit.source_class = m->oclass;
                work.swing_hit.kind = 0;
                if (sweep_hit_segment(&get_hero()->wrench_handle, &get_hero()->wrench_tip,
                                      &get_hero()->last_wrench_handle, &get_hero()->last_wrench_tip, get_hero()->moby,
                                      &work, 5) &&
                    coll_hit_result.moby) {
                    if (should_trigger_wrench_hit_reaction())
                        bounces = 1;
                    else if (!get_hero()->wrench_hit_latch) {
                        if (!coll_hit_result.moby || !((Moby *)coll_hit_result.moby)->pclass ||
                            ((Moby *)coll_hit_result.moby)->pclass->type != 20) {
                            get_hero()->wrench_hit_latch = 1;
                            Moby_PlaySound(get_wrench_hit_sound_variant(), 0, (int)m);
                            spawn_wrench_impact_effects(m);
                        }
                    }
                }
                FastVecSub(work.v[5], wrench_tip(), WRENCH_HANDLE);
                vec_scale_to_length(work.v[5], work.v[5], FastVecLength(work.v[5]) - 0.085f);
                FastVecAdd(work.v[4], work.v[5], WRENCH_HANDLE);
                radius = 0.35f;
                if (hero_from_tip()->state.control_mode == HERO_MODE_GRIND)
                    radius = 0.7f;
                if (hero_from_tip()->state.current == HERO_STATE_WRENCH_SLAM)
                    radius = 0.47f;
                if (coll_sphere_mobys_v(work.v[4], radius, 0, hero_from_tip()->moby, work.v[0]) &&
                    (!coll_sphere_moby_hits[0] || !coll_sphere_moby_hits[0]->pclass ||
                     coll_sphere_moby_hits[0]->pclass->type != 18)) {
                    if (should_trigger_wrench_hit_reaction())
                        bounces = 1;
                    else if (!get_hero()->wrench_hit_latch) {
                        get_hero()->wrench_hit_latch = 1;
                        Moby_PlaySound(get_wrench_hit_sound_variant(), 0, (int)m);
                        spawn_wrench_impact_effects(m);
                    }
                }
            }
            if (bounces) {
                HeroEnterMoveState(HERO_STATE_ATTACK_BOUNCE, 1);
                if (g_coll_hit_moby) {
                    Moby *target = g_coll_hit_moby;
                    get_hero()->pushback_yaw = fast_atan2(get_hero()->motion.pos.f[0] - target->pos.x,
                                                          get_hero()->motion.pos.f[1] - target->pos.y);
                } else
                    get_hero()->pushback_yaw = FastAddRots(get_hero()->motion.rot.f[2], DEG(180));
            }
            break;
        }
        case WRENCH_FLIES:
        case WRENCH_RETURNS: {
            int hit_wall;
            float *pos;
            float radius;
            {
                /* KEPT: the hero from the address of wrench_trail. */
                struct MobyTrail *trail = &g_hero.wrench_trail;
                Hero *trail_hero = (Hero *)((char *)trail - 6064);
                update_moby_transform_history(trail, 0);
                m->parent = trail_hero->moby;
                trail_hero->items[0].switch_lock = 2;
                if (m->state == WRENCH_FLIES && trail_hero->wrench_voice == -1)
                    trail_hero->wrench_voice = Moby_PlaySound(14, 4, (int)trail_hero->moby);
            }
            compose_target_euler_rotation(m, 0.0f, 0.0f, g_frame_time * 24.434608f);
            if (get_hero()->wrench_hit_latch && fast_dec_timer(&vars->hit_timer))
                get_hero()->wrench_hit_latch = 0;
            pos = (float *)&m->pos;
            if (!get_hero()->gravity_mode) {
                float ground = probe_ground_height(pos, 0, 0.5f);
                if (m->pos.z - ground < 0.8f) {
                    ground += 0.55f;
                    if (m->pos.z < ground)
                        ApproachValue(&m->pos.z, ground, g_frame_time * 4.0f);
                    else
                        ApproachValue(&m->pos.z, ground, g_frame_time);
                }
            }
            qcopy(work.v[0], pos);
            if (m->state == WRENCH_FLIES) {
                qcopy(work.v[1], &g_hero.motion.platform_carry);
                FastVecScale(work.v[1], work.v[1], 0.7f);
                FastVecAdd(pos, pos, work.v[1]);
                vec_scale_to_length(work.v[1], &vars->direction, vars->speed);
                FastVecAdd(pos, pos, work.v[1]);
                vars->acceleration += g_frame_time_cube * 170.0f;
                ApproachValue(&vars->speed, 0.0f, vars->acceleration);
                if (vars->speed == 0.0f)
                    m->state = WRENCH_RETURNS;
            } else {
                int arrives = 0;
                float length, steps;
                process_mobies_near_returning_wrench(m);
                FastVecSub(work.v[1], VIA_BASE(wrench_return_position), pos);
                vars->acceleration += g_frame_time_sq * 0.9f;
                vars->speed += vars->acceleration;
                length = FastVecLength(work.v[1]);
                steps = vars->speed;
                steps = length / steps;
                if (steps < (float)scale_ticks(5) && m->prev_seq != 1)
                    MobyBlendAnimation(m, 1, 0, scale_ticks(5));
                if (length <= vars->speed) {
                    vars->speed = length;
                    arrives = 1;
                }
                vec_scale_to_length(work.v[1], work.v[1], vars->speed);
                FastVecAdd(pos, pos, work.v[1]);
                if (length / vars->speed < (float)scale_ticks(4) && get_hero()->anim_loop_frame != -1) {
                    int voice;
                    hero_set_attack_ticks(2);
                    get_hero()->queued_anim_frame = 26;
                    STOP_WRENCH_VOICE
                }
                if (arrives) {
                    int voice;
                    allocate_hero_voice_for_entry(5, 0);
                    STOP_WRENCH_VOICE
                    clear_moby_transform_history(&get_hero()->wrench_trail);
                    get_hero()->items[0].thrown = 0;
                    m->state = WRENCH_IN_HAND;
                }
            }
            hit_wall = 0;
            if (coll_line(work.v[0], pos, 2, 0, 0) && CollType() &&
                (!coll_hit_result.moby || !is_moby_in_class_range_500_to_540(coll_hit_result.moby)))
                hit_wall = coll_hit_result.unk1C != 0;
            if (hit_wall || vars->near_wall) {
                vars->near_wall = 0;
                if (!get_hero()->wrench_hit_latch) {
                    vars->hit_timer = scale_ticks(30);
                    get_hero()->wrench_hit_latch = 1;
                    Moby_PlaySound(2, 0, (int)m);
                }
                if (m->state == WRENCH_FLIES) {
                    spawn_wrench_impact_effects(m);
                    vars->speed *= 0.5f;
                    m->state = WRENCH_RETURNS;
                }
            }
            radius = 1.2f;
            if (m->state == WRENCH_RETURNS)
                radius = -0.37f;
            vec_scale_to_length(work.v[4], &vars->direction, radius);
            make_hit_descriptor(work.v[1], m, 0x10000, 1.0f, work.v[4]);
            work.flight.hit.push.f[2] = 1.0f;
            work.flight.hit.push.f[3] = HIT_PUSH_MARK;
            work.flight.hit.strength = 1;
            work.flight.hit.source_class = get_hero()->crouch_swing_flip + 1;
            work.flight.hit.kind = 0;
            moby_point_position(m, 1, work.v[5]);
            if (coll_sphere_mobys_v(work.v[5], 0.4f, 0, get_hero()->moby, work.v[1]) ||
                (moby_point_position(m, 0, work.v[5]),
                 coll_sphere_mobys_v(work.v[5], 0.4f, 0, get_hero()->moby, work.v[1]))) {
                if (!get_hero()->wrench_hit_latch && coll_hit_result.moby &&
                    (!((Moby *)coll_hit_result.moby)->pclass || ((Moby *)coll_hit_result.moby)->pclass->type != 20)) {
                    MobyTargetInfo *info = get_moby_target_info_lvl(coll_hit_result.moby);
                    if (!info || info->hit_count < 2 || info->last_hit != work.flight.hit.source_class) {
                        work.q[7] = *(Vec4 *)&((Moby *)coll_hit_result.moby)->pos;
                        interpolate_vector(work.v[6], work.v[5], work.v[7], 0.5f);
                        emit_randomized_sparkle_pairs(work.v[6], 5);
                        vars->hit_timer = scale_ticks(30);
                        get_hero()->wrench_hit_latch = 1;
                        Moby_PlaySound(get_wrench_hit_sound_variant(), 0, (int)m);
                    }
                }
            }
            break;
        }
        default:
            break;
    }
}
extern float l00_missile_spawn_scale_multiplier SDATA(l00_missile_spawn_scale_multiplier);
extern short active_homing_missiles[];

/* Giant Clank fires a missile from `pos`: at `target`, or else at what is nearest within 20 degrees of the way it goes.
   What is aimed at can ask for a missile with another speed, or for one that does not aim ahead of it. If a wall is
   between Clank and `pos`, it starts at the wall and bursts at once. */
char *spawn_giant_clank_missile(void *owner, void *pos, float aim_yaw, float aim_pitch, float aim_height, char *target,
                                float yaw, float pitch) {
    Moby *m;
    MissileVars *vars;
    Vec4 way;
    Vec4 from;
    m = CreateMoby(MOBY_CLASS_GIANT_CLANK_MISSILE);
    if (m != 0) {
        m->update_dist = 255;
        m->visible = 1;
        m->state = 0;
        m->scale *= l00_missile_spawn_scale_multiplier;
        m->draw_dist = 255;
        vars = (MissileVars *)m->pvars;
        m->rot.z = yaw;
        m->rot.y = pitch;
        if (target == 0) {
            BuildSphericalOffset(&way, g_frame_time * 20.0f, yaw, pitch);
            from = *(Vec4 *)pos;
            target = select_auto_aim_target_moby(owner, &from, &way, &aim_yaw, &aim_pitch, &aim_height, DEG(20));
        }
        vars->owner = owner;
        qcopy(&m->pos, pos);
        vars->full_speed = g_frame_time * 100.0f;
        vars->aims_ahead = 1;
        vars->yaw_velocity = 0.0f;
        vars->pitch_velocity = 0.0f;
        vars->speed = 0.0f;
        vars->target = (Moby *)target;
        if (target != 0) {
            MobyTargetInfo *info = get_moby_target_info_lvl(target);
            if (info != 0) {
                info->flags |= MOBY_INFO_MISSILE_COMES;
                if (info->no_aim_ahead != 0)
                    vars->aims_ahead = 0;
                if (info->missile_speed != 0)
                    vars->full_speed = (float)info->missile_speed * g_frame_time;
            }
        }
        vars->yaw = aim_yaw;
        vars->pitch = aim_pitch;
        vars->life = scale_ticks(150);
        if (target != 0) {
            qcopy(&vars->aim_pos, &((Moby *)target)->pos);
            vars->aim_pos.z += aim_height;
            vars->aim_height = aim_height;
        }
        {
            int frames;
            if (FastVecLength(&g_hero.motion.platform_carry) > g_frame_time * 0.1f) {
                frames = scale_ticks(60);
                vars->carry_frames = frames;
                vars->carry_timer = frames;
            } else {
                frames = scale_ticks(1);
                vars->carry_frames = frames;
                vars->carry_timer = frames;
            }
        }
        way = *(Vec4 *)&((Moby *)owner)->pos;
        way.f[2] = ((float *)pos)[2];
        if (coll_line(&way, pos, 0, (int)g_hero.moby, 0) != 0) {
            m->command = 1;
            qcopy(&m->pos, collision_hit_point);
        }
        moby_build_matrix(m);
        append_unique_moby_index(m, active_homing_missiles, 31);
        m->scale += m->scale;
    }
    return (char *)m;
}
LINKER_REMNANT("asm/overlays", func_L00_002AAC48);

/* Giant Clank hit sphere (assumed: the ball in which a punch of Giant Clank hits) */
typedef struct HitSphereVars {
    float unk00;
    int life; /* 0x04 frames left (assumed) */
    int frames; /* 0x08 what life began with (assumed) */
    float unk0C;
} HitSphereVars;

/* Makes the ball at `pos`, for `frames` frames. */
void *spawn_giant_clank_hit_sphere(int unused, void *pos, int frames, float radius, float a, float b) {
    Moby *m = CreateMoby(MOBY_CLASS_GIANT_CLANK_HIT_SPHERE);
    if (m != 0) {
        HitSphereVars *vars;
        float size;
        qcopy(&m->pos, pos);
        set_moby_color(m, 128, 128, 112);
        vars = (HitSphereVars *)m->pvars;
        size = radius + radius;
        vars->unk00 = a;
        m->scale = size;
        m->scale = size * m->pclass->scale;
        vars->life = frames;
        vars->frames = frames;
        vars->unk0C = b;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->state = 0;
    }
    return m;
}
LINKER_REMNANT("asm/overlays", func_L00_002AAD28);

extern int level_screen_fade_on MACRO_ADDR;
extern int level_screen_overlay_on MACRO_ADDR;
/* KEPT: the moby of the charged blast, 0 none; the code only matches when it is read through a short. */
extern short tracked_class_5f3_moby;
#define CHARGED_BLAST (*(Moby **)&tracked_class_5f3_moby)
#define CHARGED_BLAST_WORD (*(int *)&tracked_class_5f3_moby)
extern int level_screen_fade_rgba MACRO_ADDR;
extern int level_screen_overlay_rgba MACRO_ADDR;
extern long level_screen_overlay_gs_reg MACRO_ADDR;
extern long level_screen_fade_gs_reg MACRO_ADDR;

/* Charged blast of Giant Clank */
typedef struct ChargedBlastVars {
    Vec4 velocity; /* 0x00 */
    s32 charge_frames; /* 0x10 */
    s32 fly_frames; /* 0x14 */
    u8 pad18[20];
    s16 light; /* 0x2C point light, -1 none */
    s16 charging; /* 0x2E set each frame while Clank still holds it */
} ChargedBlastVars;

/* Makes the charged blast; there is only one at a time. The screen gets its colours later, as it charges. */
void *spawn_giant_clank_charged_blast(int unused, float *pos) {
    Moby *m = CreateMoby(MOBY_CLASS_GIANT_CLANK_CHARGED_BLAST);
    if (m != 0 && CHARGED_BLAST_WORD == 0) {
        ChargedBlastVars *vars;
        m->state = 0;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        vars = (ChargedBlastVars *)m->pvars;
        *(Vec4 *)&m->pos = *(Vec4 *)pos;
        level_screen_fade_rgba = 0xFF;
        level_screen_overlay_rgba = 0xFFFFFF;
        level_screen_overlay_gs_reg = GS_BLEND_FIXED(31) | GS_BLEND_SUBTRACT;
        CHARGED_BLAST_WORD = (int)m;
        level_screen_fade_gs_reg = 0;
        level_screen_fade_on = 0;
        level_screen_overlay_on = 0;
        vars->charge_frames = 0;
        vars->light = allocate_packed_color_point_light_slot(pos, 0.0f, 0.0f, 0);
    }
    return m;
}

/* While Giant Clank charges, each frame: puts the blast at `pos`, and makes it first if it is not there. */
void set_giant_clank_charged_blast_position(int owner, char *pos) {
    Vec4 place = *(Vec4 *)pos;
    int there = CHARGED_BLAST_WORD;
    if (there == 0) {
        spawn_giant_clank_charged_blast(owner, (float *)&place);
        there = CHARGED_BLAST_WORD;
    }
    if (there != 0) {
        Moby *m = CHARGED_BLAST;
        ChargedBlastVars *vars = (ChargedBlastVars *)m->pvars;
        if (m->oclass == MOBY_CLASS_GIANT_CLANK_CHARGED_BLAST) {
            *(Vec4 *)&m->pos = place;
            vars->charging = 1;
        }
    }
}

/* Takes the charged blast away if it has not been fired yet. */
void remove_giant_clank_charged_blast(void) {
    Moby *m = CHARGED_BLAST;
    if (m != 0) {
        if (m->oclass == MOBY_CLASS_GIANT_CLANK_CHARGED_BLAST) {
            ChargedBlastVars *vars;
            int light;
            if (m->state != 0)
                return;
            vars = (ChargedBlastVars *)m->pvars;
            level_screen_fade_on = 0;
            level_screen_overlay_on = 0;
            light = *(short *)((char *)vars + 44); /* KEPT: vars->light; as a field it is read too early */
            if (light != -1)
                release_point_light_slot(light);
            DeleteMoby(CHARGED_BLAST);
        }
        CHARGED_BLAST_WORD = 0;
    }
}

/* Mine, the thing that the Mine Glove throws */
typedef struct MineVars {
    Vec4 velocity; /* 0x00 per frame */
    Vec4 impact; /* 0x10 where it will come down */
    Vec4 impact_normal; /* 0x20 the slope there */
    Moby *owner; /* 0x30 the glove, 0 once it is thrown (assumed) */
    s16 fall_frames; /* 0x34 how long it flies at most */
    u16 unk36; /* 0x36 */
    f32 spin_a; /* 0x38 turns per frame */
    f32 spin_b; /* 0x3C */
    u8 pad40[28];
    s32 spawn_frame; /* 0x5C -1: it must go, there are too many */
    f32 unk60; /* 0x60 */
    f32 unk64; /* 0x64 */
    s32 voice; /* 0x68 (assumed) */
    f32 unk6C; /* 0x6C */
    f32 unk70; /* 0x70 */
    s32 unk74; /* 0x74 */
    char *target; /* 0x78 where it goes: the Taunter */
} MineVars;

extern float impact_marker_euler SDATA(impact_marker_euler);
extern float impact_marker_euler_v[] __asm__("D_L00_001614B0") MACRO_ADDR;

/* Draws the mark on the ground where the mine in the hand would come down: two pictures that turn in opposite ways, one
   turn in three seconds. */
void draw_mine_predicted_impact_marker(Moby *mine) {
    WorldQuad quad;
    float ground[4][4];
    float spin[4][4];
    float slope[4];
    MineVars *vars = (MineVars *)mine->pvars;
    int i;

    if (cinematic_mode == 2)
        return;
    for (i = 0; i < 2; i++) {
        int second = i & 1;
        float angle;
        float frames;
        float turn;
        int texture;
        float x = vars->impact_normal.f[0];
        float z = vars->impact_normal.f[2];
        slope[0] = FastAddRots(-fast_atan2(square_root(x * x + z * z), vars->impact_normal.f[1]), DEG(90));
        slope[1] = fast_atan2(vars->impact_normal.f[2], vars->impact_normal.f[0]);
        slope[2] = 0;
        slope[3] = 0;
        impact_marker_euler = 0;
        angle = IntToFloat(level_frame_counter % scale_ticks(180));
        frames = multiply_global_factor(180.0f);
        angle *= DEG(360);
        turn = FastNormalizeAngle(angle / frames);
        if (second)
            turn = -turn;
        impact_marker_euler_v[1] = turn;
        impact_marker_euler_v[2] = 0;
        impact_marker_euler_v[3] = 0;
        euler_to_matrix(spin, &impact_marker_euler);
        euler_to_matrix(ground, slope);
        multiply_matrix(ground, ground, spin);
        qcopy(ground[3], &vars->impact);
        texture = 17;
        if (second)
            texture = 18;
        quad.color[0] = 0x80808080;
        quad.color[1] = 0x80808080;
        quad.color[2] = 0x80808080;
        quad.color[3] = 0x80808080;
        quad.tex0 = GetEffectTex(texture);
        quad.tex1 = GS_TEX1_SMOOTH;
        quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
        quad.clamp = GS_CLAMP_REPEAT;
        quad.corner[0][0] = -1.0f;
        quad.corner[0][1] = 0;
        quad.corner[0][2] = 1.0f;
        quad.corner[0][3] = 1.0f;
        quad.corner[1][0] = 1.0f;
        quad.corner[1][1] = 0;
        quad.corner[1][2] = 1.0f;
        quad.corner[1][3] = 1.0f;
        quad.corner[2][0] = -1.0f;
        quad.corner[2][1] = 0;
        quad.corner[2][2] = -1.0f;
        quad.corner[2][3] = 1.0f;
        quad.corner[3][0] = 1.0f;
        quad.corner[3][1] = 0;
        quad.corner[3][2] = -1.0f;
        quad.corner[3][3] = 1.0f;
        quad.uv[0][0] = 0;
        quad.uv[0][1] = 1.0f;
        quad.uv[1][0] = 1.0f;
        quad.uv[1][1] = 1.0f;
        quad.uv[2][0] = 0;
        quad.uv[2][1] = 0;
        quad.uv[3][0] = 1.0f;
        quad.uv[3][1] = 0;
        draw_world_quad(&quad, ground, 1);
    }
}

/* Makes the mine that the glove holds.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/unclassified_002a4830.c, FUN_L00_002a9ed0. */
Moby *spawn_mine(Moby *owner, Vec4 *pos) {
    Moby *m = CreateMoby(MOBY_CLASS_MINE_74);
    if (m) {
        MineVars *vars = (MineVars *)m->pvars;
        m->update_dist = 255;
        m->draw_dist = 127;
        m->visible = 1;
        m->scale = m->scale * 0.5f;
        m->state = 0;
        vars->owner = owner;
        *(short *)&vars->unk36 = 0;
        vars->target = 0;
        qcopy(&m->pos, pos);
        clear_u64_value(&vars->velocity);
        {
            float a = random_float_between(g_frame_time * DEG(60), g_frame_time * DEG(180));
            float second = g_frame_time;
            float b;
            int now;
            float zero;
            vars->spin_a = a;
            b = random_float_between(second * DEG(60), second * DEG(180));
            now = level_frame_counter;
            zero = 0.0f;
            vars->spin_b = b;
            vars->unk64 = zero;
            vars->unk60 = zero;
            vars->unk70 = zero;
            vars->unk6C = zero;
            vars->spawn_frame = now;
            vars->unk74 = 0;
            vars->voice = -1;
            m->collision = 0;
        }
        moby_build_matrix(m);
    }
    return m;
}

#define MINE_LIMIT 8

/* The glove lets go of the mine at `pos` with `velocity`, a bit off by chance, and plus that of the ground if it moves.
   With eight others of it around, the oldest one must go. If a wall is in the way, it starts at the wall and bounces
   off.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/unclassified_002a4830.c, FUN_L00_002aa008. */
void initialize_moby_motion_at_position(Vec4 *pos, Moby *self, void *velocity) {
    Vec4 off;
    Vec4 from;
    Vec4 away;
    MineVars *vars;
    Hero *hero;
    Moby *other;
    int count;
    Moby *oldest;
    int oldest_frame;
    Vec4 *hit;
    from.q = 0;
    vars = (MineVars *)self->pvars;
    from.f[0] = random_float_between(-1.0f, 1.0f);
    from.f[1] = random_float_between(-1.0f, 1.0f);
    from.f[2] = random_float_between(-1.0f, 1.0f);
    self->state = 1;
    self->scale = self->scale / 0.65f;
    off.q = from.q;
    vec_scale_to_length(off.f, off.f, random_float_between(g_frame_time * 0.01f, g_frame_time * 0.1f));
    FastVecAdd(&vars->velocity, &off, velocity);
    hero = &g_hero;
    if (hero->ground_moby && get_moby_pvars_link(hero->ground_moby)) {
        FastVecAdd(&vars->velocity, &vars->velocity, &hero->motion.displacement);
    }
    vars->fall_frames = scale_ticks(120);
    count = 0;
    oldest = 0;
    oldest_frame = 0;
    for (other = suck_moby_list; other; other = other->next) {
        if (other->state != 254)
            if (other->state != 253)
                if (other->oclass == self->oclass)
                    if (other != self) {
                        if (oldest == 0 || ((MineVars *)other->pvars)->spawn_frame < oldest_frame) {
                            oldest_frame = ((MineVars *)other->pvars)->spawn_frame;
                            oldest = other;
                        }
                        count++;
                    }
    }
    if (count >= MINE_LIMIT)
        ((MineVars *)oldest->pvars)->spawn_frame = -1;
    qcopy(&self->pos, pos);
    from.q = ((Vec4 *)&g_hero.moby->pos)->q;
    from.f[2] = pos->f[2];
    if (coll_line(&from, pos, 0, (int)g_hero.moby, 0)) {
        hit = (Vec4 *)collision_hit_point;
        qcopy(&self->pos, &hit[0]);
        vec_scale_to_length(away.f, hit[2].f, g_frame_time_sq * 9.7f); /* hit[2] is the normal */
        FastVecAdd(&self->pos, &self->pos, &away);
        reflect_vector(&vars->velocity, &vars->velocity, &hit[2]);
        FastVecScale(&vars->velocity, &vars->velocity, 0.6f);
    }
}

extern float coll_hit_normal[];

/* PredictMode: what the mine may come down on. */
enum PredictMode {
    PREDICT_MOVING_GROUND = 0, /* only a moby that moves as ground; the speed of the hero's own ground does not count */
    PREDICT_ANY = 1,
    PREDICT_HIDE_ON_MOVING_GROUND = 2 /* as ANY, but there the mark does not show */
};

/* Works out where the mine comes down, ten steps per frame that it will fly, and lets the mark there be drawn. Still in
   the hand it starts next to the hero, else where it is. Returns 1 if it found the place. */
int predict_mine_impact(MineVars *vars, Moby *mine, int mode) {
    float pos[4];
    float velocity[4];
    float last_pos[4];
    float hero_pos[4];
    int frames;
    Hero *hero = &g_hero;
    int i;
    char *owner_vars;
    if (hero->state.current == HERO_STATE_STAND_STILL)
        return 0;
    if (cinematic_mode != 0)
        return 0;
    qcopy(last_pos, &mine->pos);
    if (mine->state == 0) {
        pos[0] = FastCos(FastAddRots(-0.36196801f, fast_atan2(hero->facing_x, hero->facing_y))) * 0.859039f;
        pos[1] = FastSin(FastAddRots(-0.36196801f, fast_atan2(hero->facing_x, hero->facing_y))) * 0.859039f;
        *(int *)&pos[2] = 0;
        FastVecAdd(pos, pos, &hero->motion.pos);
        pos[2] = pos[2] + 0.49082f;
        qcopy(velocity, &vars->velocity);
        if (hero->ground_moby != 0 && get_moby_pvars_link(hero->ground_moby) != 0 && mode != PREDICT_MOVING_GROUND) {
            FastVecAdd(velocity, velocity, &hero->motion.displacement);
        }
        frames = scale_ticks(120);
    } else {
        owner_vars = (char *)vars->owner->pvars;
        qcopy(pos, &mine->pos);
        qcopy(velocity, &vars->velocity);
        {
            short fall_frames = vars->fall_frames;
            int released = *(int *)(owner_vars + 80);
            frames = fall_frames;
            if (released != 0)
                *(short *)&vars->unk36 = 1;
        }
    }
    {
        Hero *hero2 = &g_hero;
        Moby *hero_moby = hero2->moby;
        *(Vec4 *)hero_pos = *(Vec4 *)&hero_moby->pos;
        hero_pos[2] = pos[2];
        if (coll_line(hero_pos, pos, 16, (int)hero_moby, 0) != 0) {
            if (CollType() != GROUND_WATER && coll_hit_result.unk1C > 0) {
                qcopy(&vars->impact, &coll_hit_result.point);
            }
        }
    }
    while (fast_dec_timer(&frames) == 0) {
        qcopy(last_pos, pos);
        i = 9;
        do {
            FastVecAdd(pos, pos, velocity);
            velocity[2] = velocity[2] - g_frame_time_sq * 9.8f;
        } while (--i >= 0);
        if (coll_line(last_pos, pos, 18, (int)mine, 0) == 0)
            continue;
        if (CollType() == GROUND_WATER && 0.0f < velocity[2])
            continue;
        if (coll_hit_result.unk1C > 0) {
            qcopy(&vars->impact, &coll_hit_result.point);
            break;
        }
    }
    if (frames != 0) {
        if (mode == PREDICT_MOVING_GROUND) {
            if (g_coll_hit_moby == 0)
                return 0;
            if (get_moby_pvars_link(g_coll_hit_moby) == 0)
                return 0;
        }
        if (mode != PREDICT_HIDE_ON_MOVING_GROUND || g_coll_hit_moby == 0 ||
            get_moby_pvars_link(g_coll_hit_moby) == 0) {
            AddDrawCallback(draw_mine_predicted_impact_marker, mine);
        }
        {
            /* A bit towards the camera, so that the ground does not hide it. */
            char *camera = (char *)&g_debug_camera;
            Vec4 *impact = &vars->impact;
            vars->impact_normal = *(Vec4 *)coll_hit_normal;
            FastVecSub(last_pos, impact, camera);
            FastVecScale(last_pos, last_pos, 0.95f);
            FastVecAdd(impact, last_pos, camera);
        }
        return 1;
    }
    return 0;
}
