/*
 * Draws the sky: shells around the camera, one in the other, some with a texture and some with only colours. The
 * levels have more ways to turn them, in their sky_shells.c files.
 *
 * skyfunc.cpp in the original source; text 0x22BEB0-0x22CEB8. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "game/render/draw.h"
#include "game/render/skyfunc.h"
#include "game/render/vuchain.h"
#include "core/libc/printf_rand.h"
#include "data/executable.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "structs/gs_packet.h"
#include "structs/draw.h"
#include "structs/sky.h"

LINKER_REMNANT("asm/remnants/text", func_0022BEB0);

extern Sky *level_sky_effect_data MACRO_ADDR;
extern f32 sky_shell_scroll_step SDATA(sky_shell_scroll_step);
extern u8 sky_matrix_r[] __asm__("D_001D9A70");
extern u8 sky_shell_translation_r[] __asm__("D_00160560") MACRO_ADDR;

extern void SkyDrawShell_r(s32) __asm__("func_0022C9A8");

/* Draws the sky with five shells that turn around on their own, one after the other: each turns faster than the one
   before and is made less large (3 to 1.25 times). Shell 0 stands still. */
void DrawSkyShellsScrolling(void) {
    f32 rot[4];
    f32 scale;
    f32 *turn;
    f32 d;
    u8 *matrix;
    SkyShell **shells;
    s32 i;

    level_sky_effect_data->is_new = 0;
    set_identity_matrix(sky_matrix_r);
    clear_vector(rot);
    for (i = 0; i < level_sky_effect_data->shell_count; i++) {
        shells = level_sky_effect_data->shells;
        turn = &shells[i]->turn;
        scale = 1.0f;
        switch (i) {
            case 1:
                rot[1] = 0.02f;
                scale = 3.0f;
                *turn += sky_shell_scroll_step * 0.55f;
                break;
            case 2:
                rot[1] = -0.02f;
                scale = 2.5f;
                *turn += sky_shell_scroll_step * 0.6f;
                break;
            case 3:
                rot[1] = 0.01f;
                scale = 2.0f;
                *turn += sky_shell_scroll_step * 0.7f;
                break;
            case 4:
                rot[1] = -0.01f;
                scale = 1.5f;
                *turn += sky_shell_scroll_step * 0.75f;
                break;
            case 5:
                scale = 1.25f;
                *turn += sky_shell_scroll_step * 0.8f;
                break;
            default:
                set_identity_matrix(sky_matrix_r);
                break;
        }
        if (i > 0) {
            f32 start = (f32)i * 2000.0f;
            s32 angle = (s32)(*turn + start);
            rot[2] = (f32)(angle % 10000) * DEG(0.036f) - DEG(180);
            euler_to_matrix_ee(sky_matrix_r, rot);
            matrix = sky_matrix_r;
            scale_vector(matrix, matrix, scale);
            scale_vector(matrix + 16, matrix + 16, scale);
            scale_vector(matrix + 32, matrix + 32, scale);
            qcopy(matrix + 48, sky_shell_translation_r);
        }
        SkyDrawShell_r(i);
    }
}

#define SKY_STARS 256
#define SKY_MOVING_STARS 10 /* the last ones; they move over the whole sky, and are red */
#define SKY_RADIUS 50.0f
#define SKY_STAR_BRIGHT 0x702020F0 /* the colours of a star that twinkles: red, with more or less alpha */
#define SKY_STAR_DARK 0x202020F0
extern u8 sky_matrix[];

extern void SkyDrawShell(s32);

extern void VU1_addGSregister_r(s32, u64) __asm__("func_00234C98");

/* Draws a sky with sparks and stars between its shells. The sparks stand still, but their colours change all the
   time.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/rendering/sky/update_sky_effects.c, update_sky_effects. */
void draw_sky_and_stars(void) {
    f32 product;
    f32 pitch;
    f32 yaw;
    s32 color;
    u32 base_color;
    s32 n;
    s32 i;
    s32 alpha;
    s32 random_bits;
    s32 one;
    s32 flags;
    f32 radius;
    SkyStar *star;
    s16 *yaw_at;
    s16 *place;

    level_sky_effect_data->is_new = 0;
    set_identity_matrix(sky_matrix);
    SkyDrawShell(0);
    SkyDrawShell(1);
    if (level_sky_effect_data->star_count == 0) {
        level_sky_effect_data->star_count = SKY_STARS;
        srand(12345);
        for (n = 0; n < level_sky_effect_data->star_count; n++) {
            radius = 50.0f;
            one = 1;
            flags = 0x48;
            base_color = 0x30505050;
            star = &level_sky_effect_data->stars[n];
            if (n >= SKY_STARS - SKY_MOVING_STARS) {
                star->is_spark = 0;
                yaw_at = &star->u.place.yaw;
                star->u.place.yaw = (s16)(rand() >> 16);
                yaw_at[1] = (s16)(rand() >> 16);
                star->size = 0.16f;
                star->flags = flags;
                star->texture = one;
            } else {
                star->is_spark = one;
                color = random_integer_below(256);
                star->texture = one;
                star->flags = flags;
                star->u.place.yaw = color;
                star->angle = random_angle_radians();
                star->size = IntToFloat(random_integer_below(24) + 32) * (1.0f / 256.0f);
                yaw = FastAddRots(-3.0f, random_angle_radians() * 0.2f);
                pitch = random_angle_radians();
                pitch = pitch * 0.09f;
                pitch = pitch + 1.2f;
                product = FastCos(yaw);
                product = product * FastSin(pitch);
                product = product * radius;
                star->pos[0] = product;
                product = FastSin(yaw);
                product = product * FastSin(pitch);
                product = product * radius;
                star->pos[1] = product;
                star->pos[2] = FastCos(pitch) * radius;
                color = random_integer_below(24);
                alpha = random_integer_below(32) << 24;
                if ((rand() >> 16) & 1) {
                    star->u.color = alpha + ((color << 16) + base_color);
                } else {
                    star->u.color = (alpha + ((color << 8) + base_color)) | color;
                }
            }
        }
    }
    for (i = 0; i < level_sky_effect_data->star_count; i++) {
        star = &level_sky_effect_data->stars[i];
        if (star->is_spark == 0) {
            place = &star->u.place.yaw;
            yaw_at = &star->u.place.yaw;
            star->u.place.yaw = (s16)(star->u.place.yaw + 1);
            yaw_at[1] = (u16)(yaw_at[1] + 1);
            yaw = IntToFloat((*place & 4095) - 2048) * DEG(360.0f / 4096.0f);
            pitch = IntToFloat((yaw_at[1] & 4095) - 2048) * DEG(360.0f / 4096.0f);
            product = FastCos(yaw);
            product = product * FastSin(pitch);
            product = product * SKY_RADIUS;
            star->pos[0] = product;
            product = FastSin(yaw);
            product = product * FastSin(pitch);
            product = product * SKY_RADIUS;
            star->pos[1] = product;
            star->pos[2] = absolute_float(FastCos(pitch)) * SKY_RADIUS;
            if ((u32)(*place & 63) < 8U) {
                star->color = SKY_STAR_BRIGHT;
            } else {
                star->color = SKY_STAR_DARK;
            }
        } else {
            u32 new_color;
            u32 change;
            random_bits = rand() >> 16;
            change = ((random_bits & 0x1F00) << 10) + 0xFFDFDFE0;
            new_color = star->u.color + change;
            new_color += (random_bits & 0x1F0) << 6;
            new_color += (random_bits & 0x1F) << 2;
            star->color = new_color;
        }
    }
    SkySpriteProc();
    VU1_addGSregister_r(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    SkyDrawShell(2);
    SkyDrawShell(3);
}

/* KEPT: a struct; an array gives other code. */
struct SkyMatrix {
    f32 rows[4][4];
};
extern f32 sky_shell_base_rot_z SDATA(sky_shell_base_rot_z);
extern u8 sky_shell_translation_r2[] __asm__("D_00160560") MACRO_ADDR;
extern struct SkyMatrix sky_matrix_r2 __asm__("D_001D9A70");
extern s32 depth_buffer_address MACRO_ADDR;

/* Draws a sky with six shells that turn together, each a bit more or less than the others.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/rendering/sky/draw_sky_shells.c,
   draw_sky_shells. */
void draw_sky_shells(void) {
    f32 rot[4];
    f32 scale;
    u8 *row;
    s32 i;

    i = 0;
    SetupSkyGifPaging();
    level_sky_effect_data->is_new = 0;
    set_identity_matrix(&sky_matrix_r2);
    clear_vector(rot);
    if (level_sky_effect_data->shell_count > 0) {
        do {
            scale = 1.0f;
            switch (i) {
                case 0:
                    *(s32 *)&rot[1] = 0;
                    rot[2] = sky_shell_base_rot_z;
                    /* fall through */
                case 1:
                    *(s32 *)&rot[1] = 0;
                    rot[2] = FastAddRots(sky_shell_base_rot_z, rot[1]);
                    scale = 1.0f;
                    break;
                case 2:
                    rot[1] = -0.075f;
                    rot[2] = FastAddRots(sky_shell_base_rot_z, -0.15f);
                    scale = 1.25f;
                    break;
                case 3:
                    rot[1] = 0.05f;
                    rot[2] = FastAddRots(sky_shell_base_rot_z, 0.125f);
                    scale = 1.5f;
                    break;
                case 4:
                    rot[1] = 0.1f;
                    rot[2] = FastAddRots(sky_shell_base_rot_z, -0.05f);
                    scale = 1.75f;
                    break;
                case 5:
                    rot[1] = -0.15f;
                    rot[2] = FastAddRots(sky_shell_base_rot_z, 0.1f);
                    scale = 2.0f;
                    break;
            }
            euler_to_matrix_ee(&sky_matrix_r2, rot);
            row = (u8 *)&sky_matrix_r2;
            scale_vector(row, row, scale);
            scale_vector(row + 16, row + 16, scale);
            scale_vector(row + 32, row + 32, scale);
            row += 48;
            qcopy(row, sky_shell_translation_r2);
            SkyDrawShell(i);
            i++;
        } while (i < level_sky_effect_data->shell_count);
    }
    DoSkyGifPaging();
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_ZBUF, GS_ZBUF_24(depth_buffer_address));
}

extern int g_render_packet_cursor MACRO_ADDR;
extern int sky_gif_paging_tag MACRO_ADDR;
extern int g_gs_texture_allocation_start MACRO_ADDR;
extern int g_gs_texture_allocation_cursor MACRO_ADDR;
extern int pending_texture_upload_count MACRO_ADDR;
extern char sky_textures_label[];

/* Starts the packet for the sky: keeps room for a tag that DoSkyGifPaging fills in, and forgets which textures of the
   sky are in the memory of the GS. */
void SetupSkyGifPaging(void) {
    int p;
    Sky *sky;
    int i;

    p = g_render_packet_cursor;
    sky_gif_paging_tag = p;
    p += 16;
    g_render_packet_cursor = p;
    profile_draw_begin(sky_textures_label, 1);
    sky = level_sky_effect_data;
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_start;
    pending_texture_upload_count = 0;
    for (i = 0; i < sky->texture_count; i++) {
        sky->textures[i].tex0 = 0;
    }
}

extern int *g_render_packet_cursor_p __asm__("D_00161000") MACRO_ADDR;
extern int *sky_gif_paging_tag_p __asm__("D_00160570") MACRO_ADDR;
extern int *sky_gif_paging_bypass_tag MACRO_ADDR;

/* Ends what SetupSkyGifPaging started: the upload of the textures comes here, and the tag at the start of the packet
   jumps to it. DoGifPaging does the same for the rest. KEPT: the first step goes through a variable. */
void DoSkyGifPaging(void) {
    int *p = g_render_packet_cursor_p;

    sky_gif_paging_bypass_tag = p;
    p += 4;
    g_render_packet_cursor_p = p;
    sky_gif_paging_tag_p[0] = DMA_NEXT;
    sky_gif_paging_tag_p[1] = (int)g_render_packet_cursor_p;
    sky_gif_paging_tag_p[2] = 0;
    sky_gif_paging_tag_p[3] = 0;
    if (draw_config[DRAW_CONFIG_SKY_TEXTURES] != 0) {
        flush_pending_texture_uploads();
        VU1_texFlush();
    }
    g_render_packet_cursor_p[0] = DMA_NEXT;
    g_render_packet_cursor_p[1] = (int)(sky_gif_paging_tag_p + 4);
    g_render_packet_cursor_p[2] = 0;
    g_render_packet_cursor_p[3] = 0;
    g_render_packet_cursor_p += 4;
    sky_gif_paging_bypass_tag[0] = DMA_NEXT;
    sky_gif_paging_bypass_tag[1] = (int)g_render_packet_cursor_p;
    sky_gif_paging_bypass_tag[2] = 0;
    sky_gif_paging_bypass_tag[3] = 0;
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_start;
}

__asm__(".section .text\n\tnop\n");

LINKER_REMNANT("asm/remnants/text", func_0022C9A0);

/* Draws one shell of the sky. */
void SkyDrawShell(s32 number) {
    Sky *sky = level_sky_effect_data;

    if (number < sky->shell_count) {
        SkyShell *shell = sky->shells[number];
        if (shell->has_no_texture != 0) {
            SkyDrawShellGouraud(shell);
        } else {
            SkyDrawShellTextured(shell);
        }
    }
}

extern union PacketCursor g_render_packet_cursor_r __asm__("D_00161000") MACRO_ADDR;
extern s32 sky_tile_spr_buffers SDATA(sky_tile_spr_buffers);
extern s32 sky_part_buffer SDATA(D_00160510); /* which of the two is filled next */
extern u8 sky_textured_gs_block[];

#define SKY_POINTS (SCRATCHPAD + 8192) /* where the corners of a part are on the screen */

void func_0022CA00_r(SkyShell *shell) __asm__("func_0022CA00");
/* Draws a shell of the sky that has textures. Two buffers in the scratchpad take turns: one is filled with the next
   part while the other one is drawn. */
void func_0022CA00_r(SkyShell *shell) {
    u8 is_seen[shell->part_count];
    s32 i;
    s32 data;
    s32 faces;
    s32 colors;
    s32 next;

    if (shell->part_count == 0) {
        return;
    }

    sky_bsphere_check(shell->parts, shell->part_count, is_seen);

    g_render_packet_cursor_r.words[0] = DMA_REF(7);
    g_render_packet_cursor_r.words[1] = (s32)sky_textured_gs_block;
    g_render_packet_cursor_r.words[2] = 0;
    g_render_packet_cursor_r.words[3] = VIF_DIRECT(7);
    g_render_packet_cursor_r.words += 4;

    sky_part_buffer = 1 - sky_part_buffer;
    if (is_seen[0] == 1) {
        DmaToSpr(shell->parts[0].data, shell->parts[0].size >> 4, (&sky_tile_spr_buffers)[sky_part_buffer]);
    }

    for (i = 0; i < shell->part_count; i++) {
        if (is_seen[i] == 1) {
            DmaToSprSync();
        }

        next = i + 1;
        sky_part_buffer = 1 - sky_part_buffer;
        if (next < shell->part_count && is_seen[next] == 1) {
            DmaToSpr(shell->parts[next].data, shell->parts[next].size >> 4, (&sky_tile_spr_buffers)[sky_part_buffer]);
        }

        if (is_seen[i] == 1) {
            data = (&sky_tile_spr_buffers)[1 - sky_part_buffer];
            faces = data + shell->parts[i].faces;
            colors = data + shell->parts[i].colors;
            /* KEPT: (&parts[i])->faces; as parts[i].faces the code is different. */
            if (sky_transform_vertices(data + shell->parts[i].vertices, SKY_POINTS, shell->parts[i].vertex_count,
                                       (&shell->parts[i])->faces) == 0) {
                sky_build_gif_textured(shell->parts[i].face_count, faces, colors, SKY_POINTS);
            }
        }
    }
}

extern u8 sky_gouraud_gs_block[];
extern void sky_bsphere_check_r2(SkyPart *tiles, s32 count, u8 *visibility) __asm__("func_0022D7E0");

extern s32 VU1_addGSregister_r3(s32, s64) __asm__("func_00234C98");

void func_0022CC40_r(SkyShell *shell) __asm__("func_0022CC40");
/* Draws a shell of the sky that has only colours, no textures. After it the alpha test and the depths are set as
   sky_textured_gs_block has them for the shells with textures: test on, depths not written. */
void func_0022CC40_r(SkyShell *shell) {
    u8 is_seen[shell->part_count];
    s32 i;
    s32 data;
    s32 faces;
    s32 colors;
    s32 next;

    if (shell->part_count == 0) {
        return;
    }

    sky_bsphere_check_r2(shell->parts, shell->part_count, is_seen);

    g_render_packet_cursor_r.words[0] = DMA_REF(7);
    g_render_packet_cursor_r.words[1] = (s32)sky_gouraud_gs_block;
    g_render_packet_cursor_r.words[2] = 0;
    g_render_packet_cursor_r.words[3] = VIF_DIRECT(7);
    g_render_packet_cursor_r.words += 4;

    sky_part_buffer = 1 - sky_part_buffer;
    if (is_seen[0] == 1) {
        DmaToSpr(shell->parts[0].data, shell->parts[0].size >> 4, (&sky_tile_spr_buffers)[sky_part_buffer]);
    }

    for (i = 0; i < shell->part_count; i++) {
        if (is_seen[i] == 1) {
            DmaToSprSync();
        }

        next = i + 1;
        sky_part_buffer = 1 - sky_part_buffer;
        if (next < shell->part_count && is_seen[next] == 1) {
            DmaToSpr(shell->parts[next].data, shell->parts[next].size >> 4, (&sky_tile_spr_buffers)[sky_part_buffer]);
        }

        if (is_seen[i] == 1) {
            data = (&sky_tile_spr_buffers)[1 - sky_part_buffer];
            faces = data + shell->parts[i].faces;
            colors = data + shell->parts[i].colors;
            /* KEPT: (&parts[i])->faces; as parts[i].faces the code is different. */
            if (sky_transform_vertices(data + shell->parts[i].vertices, SKY_POINTS, shell->parts[i].vertex_count,
                                       (&shell->parts[i])->faces) == 0) {
                sky_build_gif_gouraud(shell->parts[i].face_count, faces, colors, SKY_POINTS);
            }
        }
    }

    VU1_addGSregister_r3(GS_REG_TEST, GS_TEST_ALPHA(128) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_ALWAYS);
    VU1_addGSregister_r3(GS_REG_ZBUF, (depth_buffer_address >> 13) | GS_DEPTH_24_BITS | GS_DEPTH_NOT_WRITTEN);
}
