#include "common.h"
#include "enums/hero_state.h"
#include "structs/display.h"
#include "structs/moby.h"
#include "structs/data/game_render_effects.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "game/render/draw.h"
#include "data/executable.h"
#include "structs/level_records.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"

/*
 * effects.cpp in the original source; text 0x1EDFF8-0x1EE9F8.
 * Name and boundary from the NTSC split of this game, mapped to PAL by matching function
 * sizes -- see docs/history/decomp-progress.md. Compiled as C for now.
 */

#define LENS_FLARES 16

/* The flares that a bright light makes on the lens of a camera: round pictures on the line from the light through the
   middle of the screen. */
typedef struct LensFlare {
    Moby *moby; /* 0x000 the light */
    s32 state; /* 0x004 1 on */
    f32 intensity; /* 0x008 above 0: draw it in this frame */
    s32 unk0C;
    s16 alpha[LENS_FLARES]; /* 0x010 */
    s16 texture[LENS_FLARES]; /* 0x030 */
    s32 color[LENS_FLARES]; /* 0x050 */
    f32 place[LENS_FLARES]; /* 0x090 on the line: -1 at the light, 0 in the middle */
    f32 scale[LENS_FLARES]; /* 0x0D0 */
} LensFlare;
extern u8 camera_position[];
extern ScreenExtent g_screen_extent;
extern LensFlare effect_ribbon;

extern s32 truncate_float_to_s32(f32);

extern s64 get_effect_texture(s32) __asm__("func_001F4868"); /* KEPT: GetEffectTex, read as the whole 64-bit tex0 */

/* Draws the flares of a light that is on the screen. They get weaker when the light is less than 6 units away, and
   when it is near the edge of the screen.
   Adapted from Lombyte's project (GPL-3.0) for PAL: rendering/effects/fun_001edc50.c, FUN_001edc50.
   Adapted from Lombyte's project (GPL-3.0) for PAL: rendering/effects/fun_001edc50.c, FUN_001edc50. */
void draw_lens_flare(void) {
    f32 light[4];
    f32 centre[4];
    f32 way[4];
    f32 offset[4];
    f32 place[4];
    f32 dist;
    f32 fade;
    f32 fade_x;
    f32 fade_y;
    f32 half;
    s32 i;
    s32 size;
    s64 texture;
    s32 color;
    s32 width;
    s32 x;
    s32 y;

    if (effect_ribbon.state != 1 || (effect_ribbon.moby->state & 0x80)) {
        effect_ribbon.state = 0;
        return;
    }
    if (effect_ribbon.intensity <= 0.0f) {
        return;
    }
    dist = fast_vec_dist(camera_position, &effect_ribbon.moby->pos);
    centre[0] = IntToFloat(g_screen_extent.half_width);
    centre[1] = IntToFloat(g_screen_extent.half_height);
    project_to_screen(light, &effect_ribbon.moby->pos);
    light[0] = (light[0] - IntToFloat(g_screen_extent.left)) * (1.0f / 16.0f);
    light[1] = (light[1] - IntToFloat(g_screen_extent.top)) * (1.0f / 16.0f);
    way[0] = centre[0] - light[0];
    way[1] = centre[1] - light[1];
    for (i = 0; i < LENS_FLARES; i++) {
        texture = get_effect_texture(effect_ribbon.texture[i] + 6);
        size = (i != 0) ? 32 : 64;
        offset[0] = way[0] * effect_ribbon.place[i];
        offset[1] = way[1] * effect_ribbon.place[i];
        place[0] = centre[0] + offset[0];
        place[1] = centre[1] + offset[1];
        fade = dist - 5.0f;
        if (fade > 1.0f) {
            fade = 1.0f;
        } else if (fade < 0.0f) {
            fade = 0.0f;
        }
        fade_x = absolute_float(way[0]) / centre[0] * -5.0f + 5.5f;
        if (fade_x > 1.0f) {
            fade_x = 1.0f;
        } else if (fade_x < 0.0f) {
            fade_x = 0.0f;
        }
        fade_y = absolute_float(way[1]) / centre[1] * -5.0f + 5.5f;
        if (fade_y > 1.0f) {
            fade_y = 1.0f;
        } else if (fade_y < 0.0f) {
            fade_y = 0.0f;
        }
        fade = fade * (fade_x * fade_y);
        color = (truncate_float_to_s32(fade * effect_ribbon.alpha[i]) << 24) | (effect_ribbon.color[i] & 0xFFFFFF);
        width = truncate_float_to_s32(size * effect_ribbon.scale[i]);
        half = width >> 1;
        x = truncate_float_to_s32(place[0] - half);
        y = truncate_float_to_s32(place[1] - half);
        DrawTexturedQuad(x, y, width, width, 0, 0, size, size, color, texture);
    }
    effect_ribbon.intensity = 0.0f;
}

/* A picture to draw in front of everything, at the place of a moby. */
typedef struct QueuedSprite {
    f32 pos[4]; /* 0x00 in the level */
    f32 size; /* 0x10 */
    s32 color; /* 0x14 */
    s32 texture; /* 0x18 */
    f32 angle; /* 0x1C */
    Moby *moby; /* 0x20 */
    s16 is_at_pos; /* 0x24 else it is in the middle of the screen */
    s16 count; /* 0x26 */
    f32 angle_step; /* 0x28 */
    s32 shape; /* 0x2C SPRITE_... */
} QueuedSprite;

enum QueuedSpriteShape {
    SPRITE_FAN = 0, /* `count` of them, each turned a bit more */
    SPRITE_FOUR_QUARTERS = 1, /* the picture is one quarter; the others are its mirror pictures */
    SPRITE_ONE = 2
};

#define SPRITE_SIZE 40.0f /* pixels for a size of 1 */
#define SPRITE_DEPTH 0xFFFFF3 /* in front of everything */

/* Draws a picture of the queue around (x, y). KEPT: `scale` is a variable, and the offsets are an array. */
void spawn_particle_burst(void *queued, float x, float y) {
    float scale = SPRITE_SIZE;
    QueuedSprite *sprite = (QueuedSprite *)queued;
    int texture = GetEffectTex(sprite->texture);
    int shape = sprite->shape;
    float angle = sprite->angle;
    float size;
    int i;

    switch (shape) {
        case SPRITE_FAN:
            for (i = 0; i < sprite->count; i++) {
                append_rotated_sprite_quad(x, y, scale * sprite->size, scale * sprite->size, angle, 63, 63, texture,
                                           SPRITE_DEPTH, sprite->color, 0, 0, 0.0f, 0.0f);
                angle = FastAddRots(angle, sprite->angle_step);
            }
            break;
        case SPRITE_FOUR_QUARTERS: {
            float offsets[6]; /* up at 0, to the side at 4 */

            offsets[0] = FastSin(angle) * scale * sprite->size;
            offsets[1] = FastCos(angle) * scale * sprite->size;
            offsets[4] = FastCos(angle) * scale * sprite->size;
            offsets[5] = FastSin(angle) * -scale * sprite->size;

            size = sprite->size * scale;
            append_rotated_sprite_quad(x, y, size, size, angle, 63, 63, texture, SPRITE_DEPTH, sprite->color, 0, 0,
                                       0.0f, 0.0f);

            size = sprite->size;
            size *= scale;
            append_rotated_sprite_quad(x + offsets[4], y + offsets[5], size, size, angle, 63, 63, texture, SPRITE_DEPTH,
                                       sprite->color, 1, 0, 0.0f, 0.0f);

            size = sprite->size;
            size *= scale;
            append_rotated_sprite_quad(x - offsets[0], y - offsets[1], size, size, angle, 63, 63, texture, SPRITE_DEPTH,
                                       sprite->color, 0, 1, 0.0f, 0.0f);

            size = sprite->size;
            size *= scale;
            append_rotated_sprite_quad(x + offsets[4] - offsets[0], y + offsets[5] - offsets[1], size, size, angle, 63,
                                       63, texture, SPRITE_DEPTH, sprite->color, 1, 1, 0.0f, 0.0f);
            break;
        }
        case SPRITE_ONE:
            size = sprite->size;
            size *= scale;
            append_rotated_sprite_quad(x, y, size, size, angle, 63, 63, texture, SPRITE_DEPTH, sprite->color, 0, 0,
                                       0.5f, 0.5f);
            break;
    }
}

LINKER_REMNANT("asm/remnants/text", func_001EE6D0);

#define SPRITE_QUEUE_SIZE 4

/* The pictures of this frame. */
typedef struct SpriteQueue {
    QueuedSprite sprites[SPRITE_QUEUE_SIZE];
    int count; /* 0xC0 */
} SpriteQueue;

extern SpriteQueue rotated_sprite_queue;

extern void spawn_particle_burst(void *, float, float);

/* Draws the pictures of the queue whose moby is still there, and empties it. */
void render_queued_rotated_sprites(void) {
    float centre[4];
    float pos[4];
    int i;

    if (hero_current_state == HERO_STATE_STAND_STILL) {
        rotated_sprite_queue.count = 0;
    }
    if (rotated_sprite_queue.count != 0) {
        centre[0] = IntToFloat(g_screen_extent.half_width);
        centre[1] = IntToFloat(g_screen_extent.half_height);
        for (i = 0; i < rotated_sprite_queue.count; i++) {
            QueuedSprite *sprite = &rotated_sprite_queue.sprites[i];

            if (sprite->moby == 0 || sprite->moby->state == MOBY_FREE || sprite->moby->state == MOBY_DELETED) {
                continue;
            }
            if (sprite->is_at_pos != 0) {
                project_to_screen(pos, sprite);
                pos[0] = (pos[0] - IntToFloat(g_screen_extent.left)) * (1.0f / 16.0f);
                pos[1] = (pos[1] - IntToFloat(g_screen_extent.top)) * (1.0f / 16.0f);
            } else {
                qcopy(pos, centre);
            }
            spawn_particle_burst(sprite, pos[0], pos[1]);
        }
        rotated_sprite_queue.count = 0;
    }
}

LINKER_REMNANT("asm/remnants/text", func_001EE850);

#define REGION_HAS_FOG 2 /* CameraEnvironmentRegion.flags */

extern struct CameraEnvironmentRegion camera_environment_regions[];
extern FogPreset fog_color_red MACRO_ADDR;

extern s32 truncate_float_to_s32(f32);

/* Sets the fog for a place: some areas of a level have their own, which goes from one fog on the one side to another
   one on the other side.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/update_camera_environment_from_regions.c, update_camera_environment_from_regions; the fog preset
   written as the struct src/game/render/draw.c reads.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/update_camera_environment_from_regions.c, * update_camera_environment_from_regions; the fog preset
   written as the struct src/game/render/draw.c reads. */
void update_camera_environment_from_regions(void *position) {
    f32 blend;
    s32 index;
    struct CameraEnvironmentRegion *region;
    u32 positive_weight;
    u32 negative_weight;
    s32 negative_color;
    s32 positive_color;
    f32 inverse_blend;
    u32 red;
    u32 green;
    u32 positive_red;
    u32 negative_red;
    u32 positive_green;
    u32 negative_green;
    u32 positive_blue;
    u32 negative_blue;

    if (find_camera_environment_region(position, &blend, &index) == 0) {
        return;
    }
    region = &camera_environment_regions[index];
    if (!(region->flags & REGION_HAS_FOG)) {
        return;
    }
    positive_weight = truncate_float_to_s32(blend * 255.0f);
    negative_weight = 255 - positive_weight;
    inverse_blend = 1.0f - blend;
    positive_color = region->positive_color;
    negative_color = region->negative_color;
    positive_red = (positive_color & 0xFF) * positive_weight;
    positive_green = ((positive_color >> 8) & 0xFF) * positive_weight;
    positive_blue = (positive_color >> 16) & 0xFF;
    negative_red = (negative_color & 0xFF) * negative_weight;
    negative_green = ((negative_color >> 8) & 0xFF) * negative_weight;
    negative_blue = (negative_color >> 16) & 0xFF;
    red = (s32)(positive_red + negative_red) >> 8;
    green = (s32)(positive_green + negative_green) >> 8;
    fog_color_red.b = (s32)(positive_blue * positive_weight + negative_blue * negative_weight) >> 8;
    fog_color_red.r = red;
    fog_color_red.g = green;
    fog_color_red.f[0] = (region->positive_near * blend + region->negative_near * inverse_blend) * 1024.0f;
    fog_color_red.f[1] = (region->positive_far * blend + region->negative_far * inverse_blend) * 1024.0f;
    fog_color_red.f[2] =
        255.0f - (region->positive_near_fog * blend + region->negative_near_fog * inverse_blend) * 255.0f;
    fog_color_red.f[3] =
        255.0f - (region->positive_far_fog * blend + region->negative_far_fog * inverse_blend) * 255.0f;
}

LINKER_REMNANT("asm/remnants/text", func_001EE9E8);
