#include "common.h"
#include "structs/data/game_ui_map.h"
#include "structs/hero.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "game/ui/map.h"
#include "asm_functions/executable.h"
#include "game/render/draw.h"
#include "game/render/vuchain.h"
#include "game/ui/hud.h"
#include "game/ui/menu.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/map.h"
#include "structs/gs.h"
#include "structs/gs_packet.h"
#include "structs/pad.h"
#include "enums/cheat.h"

/*
 * map.cpp in the original source; text 0x205520-0x2071A8.
 * Name and boundary from the NTSC split of this game, mapped to PAL by matching function
 * sizes -- see docs/history/decomp-progress.md. Compiled as C for now.
 */

extern int g_gs_texture_allocation_cursor MACRO_ADDR;
extern int pending_texture_upload_count MACRO_ADDR;
extern TextureUpload pending_texture_uploads[];
typedef struct {
    char *clut;          /* 0x00 */
    char *pix;           /* 0x04 */
    char pad08[12];
    int clutSize;        /* 0x14 */
    char pad18[52];
    int tw;              /* 0x4C */
    int th;              /* 0x50 */
    char pad54[12];
} TexDesc;

/* Puts a 256-colour texture file in the queue for GS memory and returns its TEX0 value. The file has the width at +8,
   the height at +0xC, the palette at +0x20 and then the pixels. They take the next free GS memory. */
long load_texture_file(char *p) {
    TexDesc t;
    int w;
    int cbp;
    int tbp;
    int addr;
    long reg;

    t.clut = p + 0x20;
    t.clutSize = 1024;
    t.tw = log2dim(*(int *)(p + 8));
    t.th = log2dim(*(int *)(p + 0xC));
    t.pix = p + 0x20 + t.clutSize;
    addr = g_gs_texture_allocation_cursor;
    cbp = addr >> 8;
    addr += 1024;
    tbp = addr >> 8;
    g_gs_texture_allocation_cursor = addr + (1 << (t.tw + t.th));
    w = t.tw - 6;
    if (w < 0) {
        w = 0;
    }
    w = 1 << w;
    reg = (long)tbp | ((long)w << 14) | ((long)0x13 << 20) | ((long)t.tw << 26) | ((long)t.th << 30) | ((long)1 << 34) |
          ((long)cbp << 37) | ((long)4 << 61);
    if (pending_texture_upload_count < MAX_TEXTURE_UPLOADS) {
        pending_texture_uploads[pending_texture_upload_count].clut_data = (int)t.clut;
        pending_texture_uploads[pending_texture_upload_count].cbp = cbp;
        pending_texture_uploads[pending_texture_upload_count].unk4 = 0;
        pending_texture_uploads[pending_texture_upload_count].image_data = (int)t.pix;
        pending_texture_uploads[pending_texture_upload_count].tw = t.tw;
        pending_texture_uploads[pending_texture_upload_count].th = t.th;
        pending_texture_uploads[pending_texture_upload_count].tbp = tbp;
        pending_texture_upload_count++;
    }
    return reg;
}

/* Queues an 8-bit texture of 1 << tw by 1 << th for the GS blocks of tex, with its palette for clut, and returns its
   TEX0 value. clut_data and image_data are where they are now. */
long register_8bit_texture(int tw, int th, int a2, int a3, int clut, int tex) {
    int w = tw - 6;
    long reg;
    int tbp = tex >> 8;
    int cbp = clut >> 8;

    if (w < 0) {
        w = 0;
    }
    w = 1 << w;
    reg = (long)tbp | ((long)w << 14) | ((long)0x13 << 20) | ((long)tw << 26) | ((long)th << 30) | ((long)1 << 34) |
          ((long)cbp << 37) | ((long)4 << 61);
    if (pending_texture_upload_count < MAX_TEXTURE_UPLOADS) {

        pending_texture_uploads[pending_texture_upload_count].clut_data = a2;
        pending_texture_uploads[pending_texture_upload_count].cbp = cbp;
        pending_texture_uploads[pending_texture_upload_count].unk4 = 0;
        pending_texture_uploads[pending_texture_upload_count].image_data = a3;
        pending_texture_uploads[pending_texture_upload_count].tw = tw;
        pending_texture_uploads[pending_texture_upload_count].th = th;
        pending_texture_uploads[pending_texture_upload_count].tbp = tbp;
        pending_texture_upload_count++;
    }
    return reg;
}
__asm__(".section .text\n\tnop\n");

extern int map_slot_table[];

/* Returns a used map slot that holds no map (id -1), searched downward unless arg0 is 0. */
int find_free_map_slot(int arg0) {
    int *a = map_slot_table;
    int *b = map_slot_table + 5;
    int i = 0;
    do {
        int idx = MAP_SLOT_COUNT - 1 - i;
        if (arg0 == 0)
            idx = i;
        if (a[idx] != 0 && b[idx] == -1) {
            return idx;
        }
        i++;
    } while (i < MAP_SLOT_COUNT);
    return -1;
}

extern void move_map_entry_slot(int a, int b);

/* level_map_selection typed as the object it is, so that the two 5/6-entry int
   arrays at +0x278 and +0x28C are members rather than constants added
   to an index. See the note on promote_first_available_map_entry -- this is what makes it
   match. Aliased rather than renamed because the rest of this file
   still reaches the same symbol as a flat int array. */
extern MapState level_map_selection;

/* Frees the first map slot, or finds one that is free already (1 to 4). When all are taken it moves the first map that
   is loaded completely down to slot 0 and returns its old slot. */
int promote_first_available_map_entry(void) {
    int i;

    i = find_free_map_slot(1);
    if (i != 0) {
        return i;
    }
    i = 1;
    while (i < MAP_SLOT_COUNT) {
        if ((level_map_selection.slot_id[i] & MAP_SLOT_LOADING) == 0 && level_map_selection.slot[i] != 0) {
            break;
        }
        i++;
    }
    move_map_entry_slot(0, i);
    return i;
}


/* Moves the map in slot b to slot a and marks b as free. */
void move_map_entry_slot(int a, int b) {
    MapState *base = &level_map_selection;
    int *dst = base->slot;
    int *size = base->slot_size;
    int *id;

    FastMemCopy((void *)dst[a], (void *)dst[b], size[b] << 4);

    id = base->slot_id;
    id[a] = id[b];
    size[a] = size[b];
    id[b] = -1;
}


/* Returns the used map slot that holds map arg0, or -1. */
int find_map_entry_slot(int arg0) {
    int i;
    for (i = 0; i < MAP_SLOT_COUNT; i++) {
        if (level_map_selection.slot[i] != 0 && level_map_selection.slot_id[i] == arg0) {
            return i;
        }
    }
    return -1;
}

extern unsigned char gHaveMapOMatic NOT_SDA;
/* The MACRO_ADDR view declared further down, needed here already. */
extern int *menu_level_indices MACRO_ADDR;

/* Picks the map to load ahead: the chosen level if it is not in a slot yet, else the nearest one in the list
   menu_level_indices (1 after, 1 before, 2 after, ... 3 before). Returns -1 when all of these are loaded. */
int pick_next_map(void) {
    MapState *m = &level_map_selection;
    int off = gHaveMapOMatic ? MAP_WITH_SECRETS : 0;
    int key;
    int i;
    int step;

    key = m->level + off;
    if (find_map_entry_slot(key) == -1) {
        return key;
    }
    i = 0;
    if (m->level < 20) {
        while (menu_level_indices[i] != m->level) {
            i++;
        }
    }
    step = 1;
    do {
        int j = i + step;
        if (j >= 0) {
            if (j < 20 && menu_level_indices[j] != 0) {
                key = menu_level_indices[j] + off;
                if (find_map_entry_slot(key) == -1) {
                    return key;
                }
            }
        }
        step = (step > 0) ? -step : 1 - step;
    } while (step != 4);
    return -1;
}

/* Returns the place of a level in menu_level_indices, or -1. The list ends at 0. */
int find_id_in_terminated_table(int arg0) {
    int i;

    for (i = 0; menu_level_indices[i] != 0 && i < 20; i++) {
        if (menu_level_indices[i] == arg0) {
            return i;
        }
    }
    return -1;
}

/* Picks the slot for the next map: one that is free, or else the one whose map is furthest from the chosen level in
   the list. The slot of the map that is being read is never taken. Returns 1 when the level is not in the list. */
int pick_map_slot_to_evict(void) {
    int best = 0;
    int bestIdx = -1;
    int cur;

    if (level_map_selection.level == 0) {
        int i;
        for (i = 4; i >= 0; i--) {
            if (level_map_selection.slot[i] != 0 && i != level_map_selection.filling_slot &&
                level_map_selection.slot_id[i] == -1) {
                return i;
            }
        }
    }
    {
        int i;
        cur = find_id_in_terminated_table(level_map_selection.level);
        if (cur == -1) {
            return 1;
        }
        for (i = 0; i < MAP_SLOT_COUNT; i++) {
            if (level_map_selection.slot[i] != 0 && i != level_map_selection.filling_slot) {
                int d;
                if (level_map_selection.slot_id[i] == -1) {
                    return i;
                }
                d = subtract_integer_with_clamp(find_id_in_terminated_table(level_map_selection.slot_id[i] & 0xFF) -
                                                cur);
                if (best < d) {
                    best = d;
                    bestIdx = i;
                }
            }
        }
    }
    if (bestIdx == -1) {
        bestIdx = 0;
    }
    level_map_selection.slot_id[bestIdx] = -1;
    return bestIdx;
}

/* Puts a 512x512 picture together: points whose bit in mask is set come from a, the others from b. */
void compose_bitmap_from_mask(unsigned char *dst, unsigned char *a, unsigned char *b, unsigned char *mask) {
    int i;
    int j;
    int bit;
    unsigned char *next;

    for (i = 0; i <= 0x7FFF; i++) {
        bit = 1;
        next = mask + 1;
        for (j = 7; j >= 0; j--) {
            if (*mask & bit) {
                *dst = *a;
            } else {
                *dst = *b;
            }
            bit <<= 1;
            a++;
            b++;
            dst++;
        }
        mask = next;
    }
}

extern PadState g_controller_state;

/* Moves and zooms the map with the sticks and keeps it on the screen. Returns 1 when Select or R3 was pressed, to
   leave the map. */
int update_map_zoom_and_pan(void) {
    PadState *pad;
    MapState *m;
    float *zoom;
    int *xs;
    int *ys;

    noop_memory_callback();
    pad = &g_controller_state;
    if (pad->pressed & (PAD_SELECT | PAD_R3)) {
        return 1;
    }
    m = &level_map_selection;
    if (m->available == 0) {
        return 0;
    }
    if (m->loaded < 0) {
        return 0;
    }
    zoom = m->zoom;
    zoom[m->loaded] *= 1.0f - pad->analog[1] * 0.02f;
    if (zoom[m->loaded] > 4.0f) {
        zoom[m->loaded] = 4.0f;
    }
    if (zoom[m->loaded] < 0.65f) {
        zoom[m->loaded] = 0.65f;
    }
    xs = m->pan_x;
    ys = m->pan_y;
    {
        float scale = 3000000.0f / zoom[m->loaded];
        xs[m->loaded] += (int)(pad->analog[2] * scale);
        ys[m->loaded] += (int)(pad->analog[3] * scale);
    }
    {
        float z = zoom[m->loaded];
        int xlo = (int)(0.0f / z) << 15;
        int ylo = (int)(1280.0f / z) << 15;
        int xhi = 0x10000000 - xlo;
        int yhi = 0x10000000 - ylo;

        if (xs[m->loaded] < xlo) {
            xs[m->loaded] = xlo;
        }
        if (xs[m->loaded] > xhi) {
            xs[m->loaded] = xhi;
        }
        if (ys[m->loaded] < ylo) {
            ys[m->loaded] = ylo;
        }
        if (ys[m->loaded] > yhi) {
            ys[m->loaded] = yhi;
        }
    }
    return 0;
}

/* Adapted from Lombyte's project (GPL-3.0): src/assembly/textbin/ui/map/draw_map_overlay.c. */
struct DmaTag {
    u32 tag, addr, vif0, vif1;
};
struct TagPtr {
    struct DmaTag *p;
};
typedef struct {
    s32 flags;
    u8 pad4[12];
} MapIdFlags;

struct ScreenOffsets {
    u8 pad0[16];
    s32 x;
    s32 y;
};

typedef struct {
    s16 s[12];
} FontWindow;

typedef struct {
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
} MapIconBounds;

extern struct TagPtr g_render_packet_cursor MACRO_ADDR;
extern struct ScreenOffsets g_screen_extent;
extern Hero g_hero;
extern HudState hud_state;
extern MapIdFlags map_icon_flags_table[];
extern u16 occl_cam_param1[];
extern s32 map_data_0015EE84 __asm__("D_0015EE84") MACRO_ADDR;
extern s32 map_current_level_205E70 SDATA(D_0015EE84);
extern unsigned char gCheats[] MACRO_ADDR;
extern s32 map_data_0015FE20 SDATA(D_0015FE20);
extern f32 map_data_0015FE40 SDATA(D_0015FE40);
extern f32 map_data_0015FE44 SDATA(D_0015FE44);
extern f32 map_data_0015FE48 SDATA(D_0015FE48);
extern f32 map_data_0015FE4C SDATA(D_0015FE4C);
extern f32 map_data_0015FE50 SDATA(D_0015FE50);
extern f32 map_data_0015FE54 SDATA(D_0015FE54);
extern u8 no_map_available_text[];

extern void world_to_map_coords_r(f32 *, f32 *, s32, f32, f32) __asm__("func_00208C38");
/* EABI places floating and integer arguments in independent register banks. */
extern void world_to_map_coords_xy_205E70(f32, f32, f32 *, f32 *, s32) __asm__("func_00208C38");

extern void *libc_memset(void *, s32, u32);

/* Draws the map screen: the background, the map, the dark squares, the icons with their labels, the hero and the
   markers. Icons that lie over each other are pushed apart first. */
void draw_map_overlay(void) {
    union {
        u8 b[128];
        f32 f[2];
    } label_buffer;
    FontWindow text_window;
    s32 rx0, ry0, rx1, ry1;
    struct DmaTag *tag;
    u64 *packet_words;
    u64 background_tex0;
    u64 map_tex0;
    s32 palette_block;
    s32 mirror_sign;
    s32 tile_size;
    s32 left_tile_count, top_tile_count, right_tile_count, bottom_tile_count;
    s32 x0, y0, x1, y1;
    s32 u, v;
    s32 dx, dy;
    s32 i, j;
    s32 cell, cell_y, cell_x;
    MapIconBounds *r;
    MapIconBounds *icon_bounds;
    MapIcon *icon;
    HudTexture *texture_info;
    f32 zoom;
    f32 icon_scale;
    f32 icon_size_multiplier;
    f32 s;
    f32 icon_center_x, icon_center_y;
    s32 pan_x, map_extent, pan_y, oy1;
    s32 ax, ay, bx, by;
    /* The frame temporary becomes the vertical label offset after drawing. */
    s32 id, sprite_word, texture_width;
    f32 angle, sprite_width, sprite_height, center_x, center_y;
    s16 label_width;
    s32 label_height, label_offset_x;
    s32 label_x, label_y;
    s32 image_index;
    s32 flip;
    s32 texture_id;
    s32 tile_limit;

    if (level_map_selection.available == 0) {
        u8 *font = no_map_available_text;

        SetupGifPaging(0);
        print_debug_text_centered(256, (s16)occl_cam_param1[0] >> 1, 0x80909090, font);
        DoGifPaging();
        return;
    }
    if (level_map_selection.loaded < 0) {
        return;
    }

    rx0 = 4096;
    SetupGifPaging(0);
    ry0 = 2048;
    mirror_sign = gCheats[CHEAT_MIRRORED_LEVELS] ? -1 : 1;
    zoom = level_map_selection.zoom[level_map_selection.loaded];
    pan_y = zoom * (f32)(level_map_selection.pan_y[level_map_selection.loaded] >> 15);
    map_extent = zoom * 8192.0f;
    pan_x = zoom * (f32)(level_map_selection.pan_x[level_map_selection.loaded] >> 15);
    tile_size = zoom * 512.0f;
    tile_limit = tile_size + 8192;
    rx0 -= pan_x * mirror_sign;
    ry0 -= pan_y;
    rx1 = rx0 + map_extent * mirror_sign;
    ry1 = ry0 + map_extent;
    left_tile_count = (rx0 + tile_size - 1) / tile_size;
    top_tile_count = (ry0 + tile_size - 1) / tile_size;
    right_tile_count = (tile_limit - rx1 - 1) / tile_size;
    bottom_tile_count = (tile_limit - ry1 - 1) / tile_size;
    x0 = rx0 - tile_size * left_tile_count;
    y0 = ry0 - tile_size * top_tile_count;
    x1 = rx1 + tile_size * right_tile_count;
    y1 = ry1 + tile_size * bottom_tile_count;
    u = ((left_tile_count + right_tile_count) << 9) + 8192;
    v = ((top_tile_count + bottom_tile_count) << 9) + 8192;

    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEST, 0);
    g_render_packet_cursor.p->tag = DMA_CNT(5);
    g_render_packet_cursor.p->addr = 0;
    g_render_packet_cursor.p->vif0 = 0;
    g_render_packet_cursor.p->vif1 = VIF_DIRECT(5);
    g_render_packet_cursor.p++;
    background_tex0 = GetFrameTex(GetIconFrame(HUD_ICON_MAP, level_map_selection.loaded));
    packet_words = (u64 *)g_render_packet_cursor.p;
    packet_words[0] = GIF_REGLIST_END(7);
    packet_words[1] = GS_REGS_SPRITE;
    packet_words[2] = background_tex0;
    packet_words[3] = GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    packet_words[4] = 0x80808080;
    packet_words[5] = 0;
    packet_words[6] = GS_XYZ(x0 + g_screen_extent.x - 8, y0 + g_screen_extent.y - 8, level_map_selection.z);
    packet_words[7] = u | ((u64)v << 16);
    packet_words[8] = GS_XYZ(x1 + g_screen_extent.x - 8, y1 + g_screen_extent.y - 8, level_map_selection.z);
    packet_words[9] = 0;
    g_render_packet_cursor.p = (struct DmaTag *)((u8 *)g_render_packet_cursor.p + 80);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_EDGE);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96));

    palette_block = (background_tex0 >> 37) & 0x3FFF;
    g_render_packet_cursor.p->tag = DMA_CNT(5);
    g_render_packet_cursor.p->addr = 0;
    g_render_packet_cursor.p->vif0 = 0;
    g_render_packet_cursor.p->vif1 = VIF_DIRECT(5);
    map_tex0 = (u64)((level_map_selection.map_image_vram >> 8) | (8 << 14) | (0x13 << 20) | (9 << 26)) |
               ((u64)9 << 30) | ((u64)1 << 34) | ((u64)palette_block << 37) | ((long)0x8000000000000000ULL);
    tag = g_render_packet_cursor.p;
    g_render_packet_cursor.p = tag + 1;
    packet_words = (u64 *)(tag + 1);
    packet_words[0] = GIF_REGLIST_END(7);
    packet_words[1] = GS_REGS_SPRITE;
    packet_words[2] = map_tex0;
    packet_words[3] = GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    packet_words[4] = 0x80808080;
    packet_words[5] = 0;
    packet_words[6] = GS_XYZ(rx0 + g_screen_extent.x - 8, ry0 + g_screen_extent.y - 8, level_map_selection.z);
    packet_words[7] = 0x20002000;
    packet_words[8] = GS_XYZ(rx1 + g_screen_extent.x - 8, ry1 + g_screen_extent.y - 8, level_map_selection.z);
    packet_words[9] = 0;
    g_render_packet_cursor.p = (struct DmaTag *)((u8 *)g_render_packet_cursor.p + 80);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR);

    if (level_map_selection.show_squares != 0 && level_map_selection.square_points != 0) {
        dx = rx1 - rx0;
        dy = ry1 - ry0;
        for (i = 0; i < MAP_SQUARE_COUNT; i++) {
            cell = level_map_selection.squares[i].cell;
            if (cell >= 0) {
                cell_x = cell % 16;
                cell_y = cell / 16;
                append_screen_rect_packet(rx0 + cell_x * dx / 16, ry0 + cell_y * dy / 16, rx0 + (cell_x + 1) * dx / 16,
                                          ry0 + (cell_y + 1) * dy / 16, 0x20000000, 1);
            }
        }
    }

    if (level_map_selection.icons != 0) {
        icon_bounds = ((MapIconBounds *)SCRATCHPAD);
        icon_scale = (level_map_selection.zoom[level_map_selection.loaded] * 2.0f + 5.0f) / 13.0f;
        if (!(level_map_selection.icons[0].flags & MAP_ICON_END)) {
            MapIconBounds *r;
            s32 i;
            MapIcon *icon;
            f32 icon_size_multiplier;
            s32 image_index;
            f32 icon_center_x, icon_center_y;
            HudTexture *texture_info;
            f32 s;
            s32 texture_id;

            i = 0;
            do {
                if (level_map_selection.icons[i].active != 0 &&
                    (texture_id = level_map_selection.icons[i].texture_id) != 0 &&
                    !(level_map_selection.icons[i].flags & MAP_ICON_HIDDEN)) {
                    icon_size_multiplier = 1.0f;
                    if (level_map_selection.icons[i].flags & MAP_ICON_BIG) {
                        icon_size_multiplier = 1.5f;
                    }
                    image_index = GetIconFrame(texture_id, level_map_selection.icons[i].frame_index);
                    icon_center_x = (f32)rx0 + level_map_selection.icons[i].x * (f32)(rx1 - rx0);
                    icon_center_y = (f32)ry0 + level_map_selection.icons[i].y * (f32)(ry1 - ry0);
                    texture_info = &hud_state.images[hud_state.frames[image_index].image];
                    if (level_map_selection.icons[i].flags & MAP_ICON_FULL_ZOOM) {
                        s = level_map_selection.zoom[level_map_selection.loaded];
                    } else {
                        s = icon_scale;
                    }
                    icon_bounds[i].x0 =
                        icon_center_x - icon_size_multiplier * s * (f32)(1 << (texture_info->width_log2 + 3));
                    icon_bounds[i].x1 =
                        (f32)icon_bounds[i].x0 + icon_size_multiplier * s * (f32)(1 << (texture_info->width_log2 + 4));
                    icon_bounds[i].y0 =
                        icon_center_y - icon_size_multiplier * s * (f32)(1 << (texture_info->height_log2 + 3));
                    icon_bounds[i].y1 =
                        (f32)icon_bounds[i].y0 + icon_size_multiplier * s * (f32)(1 << (texture_info->height_log2 + 4));
                }
                i++;
            } while (!(level_map_selection.icons[i].flags & MAP_ICON_END));
        }

        {
            s32 i, j;
            s32 pan_x, map_extent, pan_y, oy1;
            s32 ax, ay, bx, by;
            MapIcon *icon;
            s32 inner_offset;

            /* The flag-4 entry terminates the list. Separate overlapping icon
               bounds before either icon is drawn, using half of the smallest
               positive edge distance for each pair. */
            i = 0;
            if (!(level_map_selection.icons[1].flags & MAP_ICON_END))
                do {
                    if (level_map_selection.icons[i].active == 0 || level_map_selection.icons[i].texture_id == 0 ||
                        (level_map_selection.icons[i].flags & (MAP_ICON_HIDDEN | MAP_ICON_NO_PUSH))) {
                        goto next_outer_icon;
                    }
                    j = i + 1;
                    for (; !(level_map_selection.icons[j].flags & MAP_ICON_END); j++) {
                        inner_offset = j * sizeof(MapIcon);
                        pan_x = icon_bounds[j].x1 - icon_bounds[i].x0;
                        if (pan_x <= 0)
                            continue;
                        map_extent = icon_bounds[i].x1 - icon_bounds[j].x0;
                        if (map_extent <= 0)
                            continue;
                        pan_y = icon_bounds[j].y1 - icon_bounds[i].y0;
                        if (pan_y <= 0)
                            continue;
                        oy1 = icon_bounds[i].y1 - icon_bounds[j].y0;
                        if (oy1 <= 0)
                            continue;
                        icon = (MapIcon *)(inner_offset + (s32)level_map_selection.icons);
                        if (icon->active == 0 || icon->texture_id == 0 ||
                            (icon->flags & (MAP_ICON_HIDDEN | MAP_ICON_NO_PUSH))) {
                            continue;
                        }
                        ax = 0;
                        ay = 0;
                        bx = 0;
                        by = 0;
                        if (pan_x <= map_extent && pan_x <= pan_y && pan_x <= oy1) {
                            ax = pan_x >> 1;
                            bx = ax - pan_x;
                        } else if (map_extent <= pan_y && map_extent <= oy1) {
                            bx = map_extent >> 1;
                            ax = bx - map_extent;
                        } else if (pan_y <= oy1) {
                            ay = pan_y >> 1;
                            by = ay - pan_y;
                        } else {
                            by = oy1 >> 1;
                            ay = by - oy1;
                        }
                        icon_bounds[i].x0 += ax;
                        icon_bounds[i].x1 += ax;
                        icon_bounds[i].y0 += ay;
                        icon_bounds[i].y1 += ay;
                        icon_bounds[j].x0 += bx;
                        icon_bounds[j].x1 += bx;
                        icon_bounds[j].y0 += by;
                        icon_bounds[j].y1 += by;
                    }
                next_outer_icon:
                    i++;
                } while (!(level_map_selection.icons[i + 1].flags & MAP_ICON_END));
        }

        {
            s32 i;

            i = 0;
            if (!(level_map_selection.icons[0].flags & MAP_ICON_END)) {
                do {
                    if (level_map_selection.icons[i].active != 0 &&
                        !(level_map_selection.icons[i].flags & MAP_ICON_HIDDEN)) {
                        id = level_map_selection.icons[i].texture_id;
                        sprite_word = level_map_selection.icons[i].frame_index;
                        if (id != 0) {
                            if (level_map_selection.icons[i].flags & MAP_ICON_BACKGROUND) {
                                append_screen_rect_packet(icon_bounds[i].x0 - 32, icon_bounds[i].y0 - 32,
                                                          icon_bounds[i].x1 + 32, icon_bounds[i].y1 + 32, 0x80000000,
                                                          1);
                            }
                            if (level_map_selection.icons[i].flags & MAP_ICON_FULL_ZOOM) {
                                s = level_map_selection.zoom[level_map_selection.loaded];
                            } else {
                                s = icon_scale;
                            }
                            if (level_map_selection.icons[i].flags & MAP_ICON_TURNS) {
                                angle = level_map_selection.icons[i].angle;
                                texture_width = 32;
                                sprite_height = s * 256.0f;
                                sprite_width = sprite_height;
                                if (level_map_selection.icons[i].flags & MAP_ICON_SHAPE_A) {
                                    angle = FastAddRots(angle, DEG(90));
                                    texture_width = 64;
                                    sprite_width = s * map_data_0015FE48;
                                    sprite_height = s * map_data_0015FE4C;
                                    if (map_icon_flags_table[level_map_selection.icons[i].id].flags & 2) {
                                        sprite_word++;
                                    }
                                }
                                if (level_map_selection.icons[i].flags & MAP_ICON_SHAPE_B) {
                                    angle = FastAddRots(angle, DEG(90));
                                    texture_width = 64;
                                    sprite_width = s * map_data_0015FE40;
                                    sprite_height = s * map_data_0015FE44;
                                    if (map_icon_flags_table[level_map_selection.icons[i].id].flags & 2) {
                                        sprite_word++;
                                    }
                                }
                                if (level_map_selection.icons[i].flags & MAP_ICON_SHAPE_C) {
                                    angle = FastAddRots(angle, DEG(90));
                                    sprite_width = s * map_data_0015FE50;
                                    sprite_height = s * map_data_0015FE54;
                                }
                                center_x = (f32)(icon_bounds[i].x0 + icon_bounds[i].x1) * 0.5f;
                                center_y = (f32)(icon_bounds[i].y0 + icon_bounds[i].y1) * 0.5f;
                                draw_rotated_sprite(center_x, center_y, sprite_width, sprite_height, angle,
                                                    texture_width, 32, GetFrameTex(GetIconFrame(id, sprite_word)));
                            } else {
                                draw_hud_sprite_subpixel(GetIconFrame(id, sprite_word), icon_bounds[i].x0,
                                                         icon_bounds[i].y0, icon_bounds[i].x1 - icon_bounds[i].x0,
                                                         icon_bounds[i].y1 - icon_bounds[i].y0, 128);
                            }
                            if (level_map_selection.icons[i].flags & MAP_ICON_LABEL) {
                                label_width = level_map_selection.icons[i].label_width;
                                label_offset_x = level_map_selection.icons[i].label_offset_x;
                                label_height = level_map_selection.icons[i].label_height;
                                sprite_word = level_map_selection.icons[i].label_offset_y;
                                if (label_offset_x == 0) {
                                    label_x = ((icon_bounds[i].x0 + icon_bounds[i].x1) >> 5) - label_width / 2;
                                } else {
                                    if (label_offset_x > 0) {
                                        label_x = (icon_bounds[i].x1 >> 4) - label_width / 2 + label_offset_x;
                                    } else {
                                        label_x = (icon_bounds[i].x0 >> 4) - label_width / 2 + label_offset_x;
                                    }
                                }
                                if (sprite_word == 0) {
                                    label_y = ((icon_bounds[i].y0 + icon_bounds[i].y1) >> 5) - label_height / 2;
                                } else {
                                    if (sprite_word > 0) {
                                        label_y = (icon_bounds[i].y1 >> 4) - label_height / 2 + sprite_word;
                                    } else {
                                        label_y = (icon_bounds[i].y0 >> 4) - label_height / 2 + sprite_word;
                                    }
                                }
                                DrawUIFrame(label_y, label_y + label_height, label_x, label_x + label_width, 64);
                                FormatMenuItemText(i, &label_buffer);
                                libc_memset(&text_window, 0, sizeof(text_window));
                                text_window.s[1] = label_y + label_height;
                                text_window.s[3] = label_x + label_width;
                                text_window.s[4] = label_x + label_width / 2;
                                text_window.s[5] = label_y + 4;
                                text_window.s[8] = 15;
                                text_window.s[9] = 1;
                                text_window.s[0] = label_y;
                                text_window.s[2] = label_x;
                                font_print_window_small(&text_window, 0x80FFA888, &label_buffer, -1);
                            }
                        }
                    }
                    i++;
                } while (!(level_map_selection.icons[i].flags & MAP_ICON_END));
            }
        }
    }

    {
        MapState *m = &level_map_selection;

        if (map_data_0015EE84 == m->loaded) {
            s32 image_index;
            f32 s;
            f32 angle;
            s32 flip;

            image_index = GetIconFrame(HUD_ICON_MAP_PARTS, 5);
            s = ((m->zoom[m->loaded] * 4.0f + 10.0f) * 0.75f) / 13.0f;
            angle = g_hero.motion.rot.f[2];
            flip = g_hero.state.control_mode == HERO_MODE_GRIND;
            if (flip) {
                angle = FastAddRots(angle, DEG(90));
            }
            if (map_data_0015FE20 != 0) {
                world_to_map_coords_r(&label_buffer.f[0], &label_buffer.f[1], map_data_0015EE84 + 100,
                                      g_hero.motion.pos.f[0], g_hero.motion.pos.f[1]);
                angle = FastAddRots(angle, DEG(90));
            } else {
                world_to_map_coords_xy_205E70(g_hero.motion.pos.f[0], g_hero.motion.pos.f[1], &label_buffer.f[0],
                                              &label_buffer.f[1], map_current_level_205E70);
            }
            label_buffer.f[0] = (f32)rx0 + label_buffer.f[0] * (f32)(rx1 - rx0);
            label_buffer.f[1] = (f32)ry0 + label_buffer.f[1] * (f32)(ry1 - ry0);
            if (gCheats[CHEAT_MIRRORED_LEVELS] != 0) {
                angle = FastSubRots(-FastAddRots(angle, DEG(90)), DEG(90));
            }
            {
                f32 sz = s * 256.0f;

                draw_rotated_sprite(label_buffer.f[0], label_buffer.f[1], sz, sz, angle, 64, 64,
                                    GetFrameTex(image_index));
            }
        }
    }
    DoGifPaging();
    if (level_map_selection.markers != 0) {
        SetupGifPaging(0);
        draw_map_markers(rx0, ry0, rx1, ry1);
        DoGifPaging();
    }
}

/* Unpacks the mask of a map from a 1024x256 (assumed) picture with 4 bits for each point: a point that is not 0 sets
   its bit. Sixteen rows lie side by side in the output. */
void decode_map_mask(int *dst, unsigned char *src, short *offs) {
    int row;
    unsigned char *scr = (unsigned char *)SCRATCHPAD;

    for (row = 0; row < 256; row++) {
        int *p;
        int j;

        decode_map_rle_row(scr, row, src, offs);
        {
            int r = row % 16;
            int q = row / 16;
            p = dst + (r + q * 512);
        }
        for (j = 0; j < 32; j++) {
            int bits = 0;
            int k;

            for (k = 0; k < 32; k++) {
                unsigned char b = scr[j * 16 + (k >> 1)];
                int v;

                if (k & 1) {
                    v = b >> 4;
                } else {
                    v = b & 0xF;
                }
                if (v != 0) {
                    bits |= 1 << k;
                }
                if ((k & 31) == 31) {
                    *p++ = bits;
                    bits = 0;
                }
            }
            p += 15;
        }
    }
}

/* Unpacks one row of 4-bit points. Each run is three nibbles: the value, then a count, where 0 stands for 256.
   ends[row] is where the codes of a row end; row 0 starts after that table. half means that the last byte has room for
   one more point. */
void decode_map_rle_row(unsigned char *dst, int row, unsigned char *src, short *offs) {
    int half = 0;
    unsigned char *p;
    int n;
    int i;

    if (row != 0) {
        p = src + offs[row - 1];
    } else {
        p = src + 0x200;
    }
    n = (src + offs[row] - p) * 2 / 3;
    for (i = 0; i < n; i++) {
        int nib = i * 3;
        unsigned char *q = p + (nib >> 1);
        unsigned char v = q[0];
        unsigned char c = q[1];
        unsigned char pair;
        int count;

        if (nib & 1) {
            v >>= 4;
        } else {
            c = (c << 4) | (v >> 4);
            v &= 0xF;
        }
        pair = v | (v << 4);
        count = 256;
        if (c != 0) {
            count = c;
        }
        if (half) {
            *dst |= v << 4;
            dst++;
            half = 0;
            count--;
        }
        if (count != 0) {
            do {
                *dst = pair;
                count -= 2;
                dst++;
            } while (count > 0);
            if (count != 0) {
                dst--;
                half = 1;
                *dst = v;
            }
        }
    }
}
