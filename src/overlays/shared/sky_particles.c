/* The skies of the levels. A sky is made of shells around the camera, one inside the other (structs/sky.h). Each level
   has its own function here that draws them: some of the shells turn, each at its own speed, and some skies have stars
   between two shells. draw_level_sky (src/overlays/l00_veldin1/sky_shells.c) calls the one for the level.
   docs/game/effects.md has a table of them.

   An angle here comes from the number of frames the level has been running, so a shell turns 1.2 times slower at 50 Hz.
   Starts at 0x0028A198 (was shrubproc_0028A198.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/render/vuchain.h"
#include "game/render/skyfunc.h"
#include "core/libc/printf_rand.h"
#include "structs/gs_packet.h"
#include "structs/sky.h"

extern Sky *sky_data MACRO_ADDR; /* the sky of this level */
extern char sky_shell_matrix[] NOT_SDA; /* how SkyDrawShell turns the next shell */
extern int level_frame_counter MACRO_ADDR;

#define SKY_RADIUS 50.0f /* how far away the stars are */

/* A shell that turns once in so many frames: the angle for the frame `n`, from -180 to 180 degrees. */
#define TURN_PER_FRAME(frames) DEG(360.0 / (frames))
#define SHELL_ANGLE(n, frames) ((n) * TURN_PER_FRAME(frames) - DEG(180))

/* Stars that move or twinkle. */
#define STAR_ANGLE_UNITS 4096 /* of SkyStar.u.place, in a whole turn */
#define STAR_ANGLE(units) \
    (IntToFloat(((units) & (STAR_ANGLE_UNITS - 1)) - STAR_ANGLE_UNITS / 2) * DEG(360.0f / 4096.0f))
#define STAR_SIZE_UNIT (1.0f / 256.0f)
#define STAR_BLINK_FRAMES 64 /* a star that moves is bright for the first 8 of these */
#define STAR_RED_BRIGHT 0x702020F0 /* alpha, blue, green, red */
#define STAR_RED_DARK 0x202020F0
#define STAR_ALPHA_BRIGHT 0x70000000 /* for stars with a colour of their own */
#define STAR_ALPHA_DARK 0x24000000
#define STAR_BASE_COLOR 0x30505050 /* of one that twinkles; it gets more alpha, and more blue, or green and red */

/* Makes the stars of a sky: `twinkling` ones that stand still, with a random place in the upper half of the sky, and
   then `moving` ones. KEPT: `- -color` for the sum.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_00288ec0.c, FUN_L00_00288ec0. */
void sky_particles_init(int twinkling, int moving) {
    int i;
    SkyStar *star;
    float yaw, pitch;
    int tint, alpha, color;
    sky_data->star_count = twinkling + moving;
    for (i = 0; i < sky_data->star_count; i++) {
        star = &sky_data->stars[i];
        if (i >= twinkling) {
            short *place = &star->u.place.yaw;
            star->is_spark = SKY_STAR_MOVES;
            star->u.place.yaw = rand() >> 16;
            place[1] = rand() >> 16; /* pitch */
            star->texture = 1;
            star->flags = SKY_STAR_ADDS;
            star->size = 0.16f;
        } else {
            star->is_spark = SKY_STAR_TWINKLES;
            star->u.place.yaw = random_integer_below(256); /* not used: u.color is written over it */
            star->texture = (rand() >> 16) & 1;
            star->flags = SKY_STAR_ADDS;
            star->angle = random_angle_radians();
            star->size = IntToFloat(random_integer_below(48) + 32) * STAR_SIZE_UNIT;
            yaw = random_angle_radians();
            pitch = random_angle_radians();
            star->pos[0] = FastCos(yaw) * FastSin(pitch) * SKY_RADIUS;
            star->pos[1] = FastSin(yaw) * FastSin(pitch) * SKY_RADIUS;
            star->pos[2] = FastCos(pitch) * FastCos(pitch) * 36.0f + 16.0f;
            tint = random_integer_below(24);
            alpha = random_integer_below(32) << 24;
            if ((rand() >> 16) & 1) {
                color = tint << 16;
                color += STAR_BASE_COLOR;
                color = alpha - -color;
            } else {
                color = tint << 8;
                color += STAR_BASE_COLOR;
                color = alpha - -color;
                color |= tint;
            }
            star->u.color = color;
        }
    }
}

/* One frame of the stars: the ones that move go on by one unit in both angles and blink, the others get a random
   colour near their own: each part of it 32 less to 92 more.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_00288ec0.c, FUN_L00_00289108. */
void sky_particles_update(void) {
    int i;
    for (i = 0; i < sky_data->star_count; i++) {
        SkyStar *star = &sky_data->stars[i];
        if (star->is_spark == SKY_STAR_MOVES) {
            unsigned short *place = (unsigned short *)&star->u.place.yaw;
            float yaw, pitch;
            place[0]++;
            place[1]++;
            yaw = STAR_ANGLE(place[0]);
            pitch = STAR_ANGLE(place[1]);
            star->pos[0] = FastCos(yaw) * FastSin(pitch) * SKY_RADIUS;
            star->pos[1] = FastSin(yaw) * FastSin(pitch) * SKY_RADIUS;
            star->pos[2] = absolute_float(FastCos(pitch)) * SKY_RADIUS;
            if ((place[0] & (STAR_BLINK_FRAMES - 1)) < 8) {
                star->color = STAR_RED_BRIGHT;
            } else {
                star->color = STAR_RED_DARK;
            }
        } else if (star->is_spark == SKY_STAR_TWINKLES) {
            int random = rand() >> 16;
            int change = ((random & 0x1F00) << 10) - 0x202020;
            int color = star->u.color;
            color += change;
            color += (random & 0x1F0) << 6;
            color += (random & 0x1F) << 2;
            star->color = color;
        }
    }
}

/* All shells, and none of them turns. No level of the game uses this one. */
void update_sky_shells_static(void) {
    int i;
    set_identity_matrix(sky_shell_matrix);
    for (i = 0; i < sky_data->shell_count; i++) {
        SkyDrawShell(i);
    }
}

/* Novalis: shells 2, 3 and 4 turn, each twice as fast as the one before it. */
void update_sky_shells_animated(void) {
    float rot[4] __attribute__((aligned(16)));
    int i;
    sky_data->is_new = 0;
    qzero(rot);
    for (i = 0; i < sky_data->shell_count; i++) {
        switch (i) {
            case 2:
                rot[2] = SHELL_ANGLE(level_frame_counter & 0x3FFFF, 262144);
                fast_euler_to_matrix(sky_shell_matrix, rot);
                break;
            case 3:
                rot[2] = SHELL_ANGLE(level_frame_counter & 0x1FFFF, 131072);
                fast_euler_to_matrix(sky_shell_matrix, rot);
                break;
            case 4:
                rot[2] = SHELL_ANGLE((unsigned short)level_frame_counter, 65536);
                fast_euler_to_matrix(sky_shell_matrix, rot);
                break;
            default:
                set_identity_matrix(sky_shell_matrix);
        }
        SkyDrawShell(i);
    }
}

#define SKY_STARS 256 /* of the skies that make their own */

/* Aridia: two shells, 246 stars that twinkle and 10 that move, and two more shells. Nothing turns. As
   sky_particles_init and sky_particles_update in one, with other textures.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/unclassified_00288ec0.c, FUN_L00_002895a0. */
void draw_four_sky_shells_with_animated_particles(void) {
    int i, j;
    SkyStar *star;
    f32 yaw, pitch;
    int tint, alpha, random;
    sky_data->is_new = 0;
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(0);
    SkyDrawShell(1);
    if (sky_data->star_count == 0) {
        sky_data->star_count = SKY_STARS;
        for (i = 0; i < sky_data->star_count; i++) {
            star = &sky_data->stars[i];
            if (i >= SKY_STARS - 10) {
                u16 *place;
                star->is_spark = SKY_STAR_MOVES;
                place = (u16 *)&star->u.place.yaw;
                place[0] = rand() >> 16;
                place[1] = rand() >> 16;
                star->texture = 3;
                star->flags = SKY_STAR_ADDS;
                star->size = 0.16f;
            } else {
                star->is_spark = SKY_STAR_TWINKLES_2;
                star->u.place.yaw = random_integer_below(256); /* not used */
                {
                    int bits = rand() >> 16;
                    star->flags = SKY_STAR_ADDS;
                    star->texture = (bits & 1) + 2;
                }
                star->angle = random_angle_radians();
                star->size = IntToFloat(random_integer_below(48) + 32) * STAR_SIZE_UNIT;
                yaw = random_angle_radians();
                pitch = random_angle_radians();
                star->pos[0] = FastCos(yaw) * FastSin(pitch) * SKY_RADIUS;
                star->pos[1] = FastSin(yaw) * FastSin(pitch) * SKY_RADIUS;
                star->pos[2] = FastCos(pitch) * FastCos(pitch) * 36.0f + 16.0f;
                tint = random_integer_below(24);
                alpha = random_integer_below(32) << 24;
                {
                    u32 base, color;
                    if ((rand() >> 16) & 1) {
                        base = (tint << 16) + STAR_BASE_COLOR;
                        color = alpha + base;
                    } else {
                        base = (tint << 8) + STAR_BASE_COLOR;
                        color = alpha + base;
                        color |= tint;
                    }
                    star->u.color = color;
                }
            }
        }
    }
    for (j = 0; j < sky_data->star_count; j++) {
        star = &sky_data->stars[j];
        if (star->is_spark == SKY_STAR_MOVES) {
            u16 *place = (u16 *)&star->u.place.yaw;
            place[0]++;
            place[1]++;
            yaw = STAR_ANGLE(place[0]);
            pitch = STAR_ANGLE(place[1]);
            star->pos[0] = FastCos(yaw) * FastSin(pitch) * SKY_RADIUS;
            star->pos[1] = FastSin(yaw) * FastSin(pitch) * SKY_RADIUS;
            star->pos[2] = absolute_float(FastCos(pitch)) * SKY_RADIUS;
            if ((place[0] & (STAR_BLINK_FRAMES - 1)) < 8)
                star->color = STAR_RED_BRIGHT;
            else
                star->color = STAR_RED_DARK;
        } else if (star->is_spark == SKY_STAR_TWINKLES_2) {
            random = rand() >> 16;
            {
                u32 change = ((random & 0x1F00) << 10) + 0xFFDFDFE0; /* - 0x202020 */
                u32 color = star->u.color + change;
                color += (random & 0x1F0) << 6;
                color += (random & 0x1F) << 2;
                star->color = color;
            }
        }
    }
    SkySpriteProc();
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    SkyDrawShell(2);
    SkyDrawShell(3);
}

/* Kerwan: three shells; shell 1 turns twice as fast as shell 2. */
void sky_shells_rotate_two(void) {
    float rot[4] __attribute__((aligned(16)));
    sky_data->is_new = 0;
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(0);
    qzero(rot);
    rot[2] = SHELL_ANGLE((unsigned short)level_frame_counter, 65536);
    fast_euler_to_matrix(sky_shell_matrix, rot);
    SkyDrawShell(1);
    rot[2] = SHELL_ANGLE(level_frame_counter & 0x1FFFF, 131072);
    fast_euler_to_matrix(sky_shell_matrix, rot);
    SkyDrawShell(2);
}

/* Eudora: the same for all shells it has; the ones after shell 2 do not turn. */
void draw_sky_shells_with_fast_and_slow_rotation(void) {
    float rot[4] __attribute__((aligned(16)));
    int i;
    sky_data->is_new = 0;
    qzero(rot);
    for (i = 0; i < sky_data->shell_count; ++i) {
        switch (i) {
            case 1:
                rot[2] = SHELL_ANGLE((float)*(unsigned short *)&level_frame_counter, 65536);
                fast_euler_to_matrix(sky_shell_matrix, rot);
                break;
            case 2:
                rot[2] = SHELL_ANGLE((float)(level_frame_counter & 0x1FFFF), 131072);
                fast_euler_to_matrix(sky_shell_matrix, rot);
                break;
            default:
                set_identity_matrix(sky_shell_matrix);
                break;
        }
        SkyDrawShell(i);
    }
}

/* Rilgar: a shell, the stars, and a shell that turns.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_00288ec0.c, FUN_L00_00289bd8. */
void draw_sky_shells_with_particles_and_modulo_50000_rotation(void) {
    float rot[4] __attribute__((aligned(16)));
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(0);
    if (sky_data->star_count == 0)
        sky_particles_init(120, 8);
    sky_particles_update();
    SkySpriteProc();
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    qzero(rot);
    rot[2] = SHELL_ANGLE(level_frame_counter % 50000, 50000);
    fast_euler_to_matrix(sky_shell_matrix, rot);
    SkyDrawShell(1);
}

/* SkyStar.u of a star of a pair. */
typedef union StarPlace {
    struct {
        s16 yaw;
        s16 pitch;
    } place;
    struct {
        u8 pair; /* row of sky_pair_particle_positions and sky_type2_base_colors */
        u8 second; /* 1 for the second one of the pair */
        u8 phase; /* 0 to 47: it is brightest in the middle */
        u8 pad_03;
    } pair;
    u32 color;
} StarPlace;

#define PAIR_PHASES 48

/* KEPT: words, read through `short` so that they come from $gp. */
extern short sky_star_colors; /* four colours for the stars that move */
extern short sky_type2_base_colors; /* a colour for each pair */
extern u8 sky_pair_particle_positions[]; /* for each pair the place, and the size as w */

/* Blarg Station: a shell, the stars, and two more shells. Nothing turns. It has 234 stars that twinkle, all around and
   not only above, three pairs that shine at fixed places, and 16 that move and have one of four colours.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_00288ec0.c, FUN_L00_00289cb8. */
void draw_three_sky_shells_with_three_particle_types(void) {
    SkyStar *star;
    SkyStar *drawn;
    StarPlace *place;
    s32 j;
    s32 alpha;
    StarPlace *new_place;
    s32 i;
    s32 pair;
    s32 second;
    s32 number;
    s32 tint;
    s32 new_alpha;
    f32 yaw;
    f32 pitch;

    sky_data->is_new = 0;
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(0);
    if (sky_data->star_count == 0) {
        sky_data->star_count = SKY_STARS;
        for (i = 0; i < sky_data->star_count; i++) {
            star = &sky_data->stars[i];
            if (i >= SKY_STARS - 16) {
                star->is_spark = SKY_STAR_MOVES;
                new_place = (StarPlace *)&star->u;
                new_place->place.yaw = rand() >> 16;
                new_place->place.pitch = rand() >> 16;
                star->flags = SKY_STAR_ADDS;
                star->texture = 1;
                star->size = 0.18f;
                star->color = (((u32 *)&sky_star_colors))[(rand() >> 16) & 3];
            } else if (i >= SKY_STARS - 16 - 6) {
                number = i - (SKY_STARS - 16 - 6);
                star->texture = 2;
                pair = number >> 1;
                star->flags = SKY_STAR_ADDS;
                second = number & 1;
                star->angle = random_angle_radians();
                star->is_spark = SKY_STAR_PAIR;
                {
                    s32 offset = pair * 4;
                    u32 *color = (u32 *)(offset + (char *)&sky_type2_base_colors);
                    void *from = pair * 16 + sky_pair_particle_positions;
                    void *to = &star->pos;
                    star->color = *color;
                    qcopy(to, from); /* and the size, which is its w */
                }
                ((StarPlace *)&star->u)->pair.pair = pair;
                {
                    StarPlace *of_pair = (StarPlace *)&star->u;
                    of_pair->pair.second = second;
                    of_pair->pair.phase = second * (PAIR_PHASES / 2);
                }
            } else {
                star->is_spark = SKY_STAR_TWINKLES_2;
                star->u.place.yaw = random_integer_below(256); /* not used */
                star->texture = (rand() >> 16) & 1;
                star->flags = SKY_STAR_ADDS;
                star->angle = random_angle_radians();
                star->size = IntToFloat(random_integer_below(48) + 32) * STAR_SIZE_UNIT;
                yaw = random_angle_radians();
                pitch = random_angle_radians();
                star->pos[0] = FastCos(yaw) * FastSin(pitch) * SKY_RADIUS;
                star->pos[1] = FastSin(yaw) * FastSin(pitch) * SKY_RADIUS;
                star->pos[2] = FastCos(pitch) * SKY_RADIUS;
                tint = random_integer_below(24) + 8;
                new_alpha = random_integer_below(32) << 24;
                if ((rand() >> 16) & 1) {
                    {
                        u32 color = (tint << 16) + STAR_BASE_COLOR;
                        star->u.color = new_alpha - -color;
                    }
                } else {
                    {
                        u32 color = (tint << 8) + STAR_BASE_COLOR;
                        star->u.color = (new_alpha - -color) | tint;
                    }
                }
            }
        }
    }
    for (j = 0; j < sky_data->star_count; j++) {
        drawn = &sky_data->stars[j];
        if (drawn->is_spark == SKY_STAR_MOVES) {
            place = (StarPlace *)&drawn->u;
            drawn->u.place.yaw++;
            place->place.pitch++;
            yaw = STAR_ANGLE(drawn->u.place.yaw);
            pitch = STAR_ANGLE(place->place.pitch);
            drawn->pos[0] = FastCos(yaw) * FastSin(pitch) * SKY_RADIUS;
            drawn->pos[1] = FastSin(yaw) * FastSin(pitch) * SKY_RADIUS;
            drawn->pos[2] = FastCos(pitch) * SKY_RADIUS;
            drawn->color &= 0xFFFFFF;
            if (((u16)drawn->u.place.yaw & (STAR_BLINK_FRAMES - 1)) < 8) {
                drawn->color |= STAR_ALPHA_BRIGHT;
            } else {
                drawn->color |= STAR_ALPHA_DARK;
            }
        } else if (drawn->is_spark == SKY_STAR_PAIR) {
            place = (StarPlace *)&drawn->u;
            place->pair.phase = (place->pair.phase + 1) % PAIR_PHASES;
            /* Dark now: turn it a bit. The second one is 45 degrees further than the first. */
            if (place->pair.phase == 0) {
                drawn->angle =
                    IntToFloat((place->pair.second << 5) + ((rand() >> 16) & 0xF) - 8) * DEG(360.0f / 256.0f);
            }
            alpha = place->pair.phase * 4;
            if (alpha > 96)
                alpha = 192 - alpha;
            {
                s32 random = rand() >> 16;
                u32 color;
                color = (((u32 *)&sky_type2_base_colors))[((StarPlace *)&drawn->u)->pair.pair];
                color += (random & 0xF00) << 8;
                color += (random & 0xF0) << 4;
                color += random & 0xF;
                color += alpha << 24;
                drawn->color = color;
            }
        } else if (drawn->is_spark == SKY_STAR_TWINKLES_2) {
            s32 random = rand() >> 16;
            u32 color;
            {
                u32 change = ((random & 0x1F00) << 10) + 0xFFDFDFE0; /* - 0x202020 */
                color = drawn->u.color;
                color += change;
            }
            color += (random & 0x1F0) << 6;
            color += (random & 0x1F) << 2;
            drawn->color = color;
        }
    }
    SkySpriteProc();
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    SkyDrawShell(1);
    SkyDrawShell(2);
}

/* Umbris: a shell, the stars, and two more shells, of which the last one turns.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_00288ec0.c, FUN_L00_0028a208. */
void draw_three_sky_shells_with_particles_and_modulo_50000_rotation(void) {
    float rot[4] __attribute__((aligned(16)));
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(0);
    if (sky_data->star_count == 0)
        sky_particles_init(120, 8);
    sky_particles_update();
    SkySpriteProc();
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    SkyDrawShell(1);
    qzero(rot);
    rot[2] = SHELL_ANGLE(level_frame_counter % 50000, 50000);
    fast_euler_to_matrix(sky_shell_matrix, rot);
    SkyDrawShell(2);
}

/* Batalia: three shells; the one in the middle turns.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_00288ec0.c, FUN_L00_0028a2f0. */
void draw_sky_shells_with_modulo_40000_rotation(void) {
    Vec4 rot;
    sky_data->is_new = 0;
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(0);
    qzero(&rot);
    rot.f[2] = SHELL_ANGLE((f32)(level_frame_counter % 40000), 40000);
    fast_euler_to_matrix(sky_shell_matrix, &rot);
    SkyDrawShell(1);
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(2);
}

/* Gaspar: five shells; shell 3 is tilted and turns. */
void draw_sky_shells_with_modulo_25000_rotation(void) {
    float rot[3];
    int frame;
    sky_data->is_new = 0;
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(0);
    SkyDrawShell(1);
    SkyDrawShell(2);
    rot[0] = 0;
    rot[1] = 0.3f;
    frame = level_frame_counter % 25000;
    rot[2] = SHELL_ANGLE(frame, 25000);
    fast_euler_to_matrix(sky_shell_matrix, rot);
    SkyDrawShell(3);
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(4);
}

/* Orxon: shells 0 to 3 turn once in 65536, 26214, 26214 and 13107 frames; the others stand still.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_00288ec0.c, FUN_L00_0028a480. */
void draw_sky_shells_with_scaled_phase_rotation(void) {
    VecQuad rot[1];
    int i;

    qzero(rot);
    for (i = 0; i < sky_data->shell_count; i++) {
        switch (i) {
            case 0:
                ((float *)rot)[2] = SHELL_ANGLE((float)((level_frame_counter * 2) & 0x1FFFF), 131072);
                fast_euler_to_matrix(sky_shell_matrix, rot);
                break;
            case 1:
                ((float *)rot)[2] = SHELL_ANGLE((float)((level_frame_counter * 5) & 0x1FFFF), 131072);
                fast_euler_to_matrix(sky_shell_matrix, rot);
                break;
            case 2:
                ((float *)rot)[2] = SHELL_ANGLE((float)((level_frame_counter * 10) & 0x3FFFF), 262144);
                fast_euler_to_matrix(sky_shell_matrix, rot);
                break;
            case 3:
                ((float *)rot)[2] = SHELL_ANGLE((float)((level_frame_counter * 10) & 0x1FFFF), 131072);
                fast_euler_to_matrix(sky_shell_matrix, rot);
                break;
            default:
                set_identity_matrix(sky_shell_matrix);
                break;
        }
        SkyDrawShell(i);
    }
}

/* Pokitaru, Hoven and Kalebo III: shells 1, 2 and 3 turn, each twice as fast as the one before it. */
void draw_sky_shells_with_slow_medium_and_fast_rotation(void) {
    float rot[4] __attribute__((aligned(16)));
    int i;
    sky_data->is_new = 0;
    qzero(rot);
    for (i = 0; i < sky_data->shell_count; i++) {
        switch (i) {
            case 1:
                rot[2] = SHELL_ANGLE(level_frame_counter & 0x3FFFF, 262144);
                fast_euler_to_matrix(sky_shell_matrix, rot);
                break;
            case 2:
                rot[2] = SHELL_ANGLE(level_frame_counter & 0x1FFFF, 131072);
                fast_euler_to_matrix(sky_shell_matrix, rot);
                break;
            case 3:
                rot[2] = SHELL_ANGLE(*(unsigned short *)&level_frame_counter, 65536);
                fast_euler_to_matrix(sky_shell_matrix, rot);
                break;
            default:
                set_identity_matrix(sky_shell_matrix);
                break;
        }
        SkyDrawShell(i);
    }
}

/* Gemlik: two shells, the stars, and a shell. Nothing turns. */
void draw_three_sky_shells_with_particles(void) {
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(0);
    SkyDrawShell(1);
    if (sky_data->star_count == 0)
        sky_particles_init(120, 8);
    sky_particles_update();
    SkySpriteProc();
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    SkyDrawShell(2);
}

/* Oltanis: three shells; shell 1 turns twice as fast as shell 2.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_00288ec0.c, FUN_L00_0028a998. */
void SkyShellsRotatePair(void) {
    float rot[4] __attribute__((aligned(16)));
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(0);
    qzero(rot);
    rot[2] = SHELL_ANGLE(level_frame_counter % 50000, 50000);
    fast_euler_to_matrix(sky_shell_matrix, rot);
    SkyDrawShell(1);
    rot[2] = SHELL_ANGLE(level_frame_counter % 100000, 100000);
    fast_euler_to_matrix(sky_shell_matrix, rot);
    SkyDrawShell(2);
}

/* Quartu: a shell, the stars, and a shell. Nothing turns. */
void draw_two_sky_shells_with_particles(void) {
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(0);
    if (sky_data->star_count == 0)
        sky_particles_init(120, 8);
    sky_particles_update();
    SkySpriteProc();
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    SkyDrawShell(1);
}

/* Drek's fleet: as Blarg Station (draw_three_sky_shells_with_three_particle_types), but without the pairs: 240 stars
   that twinkle and 16 that move. */
void render_three_shell_particle_sky(void) {
    int i, j;
    SkyStar *star;
    f32 yaw, pitch;
    int tint, alpha, random;
    sky_data->is_new = 0;
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(0);
    if (sky_data->star_count == 0) {
        sky_data->star_count = SKY_STARS;
        for (i = 0; i < sky_data->star_count; i++) {
            star = &sky_data->stars[i];
            if (i >= SKY_STARS - 16) {
                u16 *place;
                star->is_spark = SKY_STAR_MOVES;
                place = (u16 *)&star->u.place.yaw;
                place[0] = rand() >> 16;
                place[1] = rand() >> 16;
                star->texture = 1;
                star->flags = SKY_STAR_ADDS;
                star->size = 0.18f;
                {
                    int offset = ((rand() >> 16) & 3) * 4;
                    star->color = *(u32 *)((char *)&sky_star_colors + offset);
                }
            } else {
                star->is_spark = SKY_STAR_TWINKLES;
                star->u.place.yaw = random_integer_below(256); /* not used */
                {
                    int bits = rand() >> 16;
                    star->flags = SKY_STAR_ADDS;
                    star->texture = bits & 1;
                }
                star->angle = random_angle_radians();
                star->size = IntToFloat(random_integer_below(48) + 32) * STAR_SIZE_UNIT;
                yaw = random_angle_radians();
                pitch = random_angle_radians();
                star->pos[0] = FastCos(yaw) * FastSin(pitch) * SKY_RADIUS;
                star->pos[1] = FastSin(yaw) * FastSin(pitch) * SKY_RADIUS;
                star->pos[2] = FastCos(pitch) * SKY_RADIUS;
                tint = random_integer_below(24) + 8;
                alpha = random_integer_below(32) << 24;
                {
                    u32 base, color;
                    if ((rand() >> 16) & 1) {
                        base = (tint << 16) + STAR_BASE_COLOR;
                        color = alpha + base;
                    } else {
                        base = (tint << 8) + STAR_BASE_COLOR;
                        color = alpha + base;
                        color |= tint;
                    }
                    star->u.color = color;
                }
            }
        }
    }
    for (j = 0; j < sky_data->star_count; j++) {
        star = &sky_data->stars[j];
        if (star->is_spark == SKY_STAR_MOVES) {
            u16 *place = (u16 *)&star->u.place.yaw;
            place[0]++;
            place[1]++;
            yaw = STAR_ANGLE(place[0]);
            pitch = STAR_ANGLE(place[1]);
            star->pos[0] = FastCos(yaw) * FastSin(pitch) * SKY_RADIUS;
            star->pos[1] = FastSin(yaw) * FastSin(pitch) * SKY_RADIUS;
            star->pos[2] = FastCos(pitch) * SKY_RADIUS;
            star->color &= 0xFFFFFF;
            if ((place[0] & (STAR_BLINK_FRAMES - 1)) < 8)
                star->color |= STAR_ALPHA_BRIGHT;
            else
                star->color |= STAR_ALPHA_DARK;
        } else {
            random = rand() >> 16;
            {
                u32 change = ((random & 0x1F00) << 10) + 0xFFDFDFE0; /* - 0x202020 */
                u32 color = star->u.color + change;
                color += (random & 0x1F0) << 6;
                color += (random & 0x1F) << 2;
                star->color = color;
            }
        }
    }
    SkySpriteProc();
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    SkyDrawShell(1);
    SkyDrawShell(2);
}

/* Veldin, last visit: seven shells. Shells 4 and 5 turn, each at its own speed.
   BUG: shells 0 to 3 are drawn before the first set_identity_matrix; sky_shell_matrix is still right from the end of
   the last frame, but not in the first one (assumed: it is 0 then).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_00288ec0.c, FUN_L00_0028b080. */
void draw_seven_sky_shells_with_modulo_40000_and_60000_rotation(void) {
    float rot[4] __attribute__((aligned(16)));
    sky_data->is_new = 0;
    SkyDrawShell(0);
    SkyDrawShell(1);
    SkyDrawShell(2);
    SkyDrawShell(3);
    qzero(rot);
    rot[2] = SHELL_ANGLE(level_frame_counter % 40000, 40000);
    fast_euler_to_matrix(sky_shell_matrix, rot);
    SkyDrawShell(4);
    rot[2] = SHELL_ANGLE(level_frame_counter % 60000, 60000);
    fast_euler_to_matrix(sky_shell_matrix, rot);
    SkyDrawShell(5);
    set_identity_matrix(sky_shell_matrix);
    SkyDrawShell(6);
}

extern short sky_shell_rotation_phase_step; /* KEPT: float; `short` reads it from $gp */
extern VecQuad sky_shell_origin MACRO_ADDR; /* the middle of all shells */

#define SHELL_PHASE_STEP (*(float *)&sky_shell_rotation_phase_step)
#define SHELL_PHASES 10000 /* of SkyShell.turn, in a whole turn */

/* Dead: draw_level_sky calls it for a level 19, and there is none. The same sky as DrawSkyShellsScrolling of the
   executable (src/game/render/skyfunc.c): shells 1 to 5 turn on their own, each smaller than the one before it, from 3
   to 1.25 times the normal size, and tilted (5 as 4).
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_00288ec0.c, FUN_L00_0028b1a0. */
void SkyShellsEntryUpdate(void) {
    float rot[4] __attribute__((aligned(16)));
    int i = 0;
    float *turn;
    unsigned char *matrix;
    float scale;
    sky_data->is_new = 0;
    set_identity_matrix(sky_shell_matrix);
    clear_u64_value(rot);
    for (; i < sky_data->shell_count; i++) {
        turn = &sky_data->shells[i]->turn;
        scale = 1.0f;
        switch (i) {
            case 1:
                rot[1] = 0.02f;
                scale = 3.0f;
                *turn += SHELL_PHASE_STEP * 0.55f;
                break;
            case 2:
                rot[1] = -0.02f;
                scale = 2.5f;
                *turn += SHELL_PHASE_STEP * 0.6f;
                break;
            case 3:
                rot[1] = 0.01f;
                scale = 2.0f;
                *turn += SHELL_PHASE_STEP * 0.7f;
                break;
            case 4:
                rot[1] = -0.01f;
                scale = 1.5f;
                *turn += SHELL_PHASE_STEP * 0.75f;
                break;
            case 5:
                scale = 1.25f;
                *turn += SHELL_PHASE_STEP * 0.8f;
                break;
            default:
                set_identity_matrix(sky_shell_matrix);
                break;
        }
        if (i > 0) {
            matrix = sky_shell_matrix;
            rot[2] = SHELL_ANGLE((float)((int)(*turn + i * 2000.0f) % SHELL_PHASES), SHELL_PHASES);
            fast_euler_to_matrix(matrix, rot);
            scale_vector(matrix, matrix, scale);
            scale_vector(matrix + 16, matrix + 16, scale);
            scale_vector(matrix + 32, matrix + 32, scale);
            qcopy(matrix + 48, &sky_shell_origin);
        }
        SkyDrawShell(i);
    }
}
