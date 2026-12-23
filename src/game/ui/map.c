/*
 * The map screen: the five slots in memory that hold the maps of levels, which map to read or to drop next, moving
 * and zooming, and drawing the map with its icons.
 *
 * A map is a picture of 512 x 512 points, with a second one for the parts that the hero has not seen and a bit for
 * each point that says which of the two to show. The reading itself is done by DrawMapScreen (pause.c); menu.c has
 * the rest of the map code. See docs/game/ui.md.
 *
 * map.cpp in the original source; text 0x205520-0x2071A8. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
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
#include "structs/display.h"
#include "structs/font_window.h"
#include "enums/cheat.h"

extern int g_gs_texture_allocation_cursor MACRO_ADDR;
extern int pending_texture_upload_count MACRO_ADDR;
extern TextureUpload pending_texture_uploads[];

/* The TEX0 value of a texture with 256 colours. */
#define TEX0_256_COLOURS(image_block, buffer_width, width_log2, height_log2, palette_block)   \
    ((long)(image_block) | GS_TEX0_BUFFER_WIDTH(buffer_width) | GS_TEX0_PIXELS(GS_PIXELS_8) | \
     GS_TEX0_WIDTH_LOG2(width_log2) | GS_TEX0_HEIGHT_LOG2(height_log2) | GS_TEX0_HAS_ALPHA |  \
     GS_TEX0_PALETTE_BLOCK(palette_block) | GS_TEX0_LOAD_PALETTE)

#define MAP_SIZE_LOG2 9 /* a map has 512 x 512 points */

/* Puts a texture with 256 colours (PictureFile) in the queue for GS memory and returns its TEX0 value. It takes the
   next free GS memory. */
long load_texture_file(char *file) {
    PictureFile *picture = (PictureFile *)file;
    MipUpload upload;
    int buffer_width;
    int palette_block;
    int image_block;
    int address;
    long tex0;

    upload.palette_address = (int)picture->palette;
    upload.palette_size = GS_PALETTE_SIZE;
    upload.width_log2 = log2dim(picture->width);
    upload.height_log2 = log2dim(picture->height);
    upload.mip_addresses[0] = (int)picture->palette + upload.palette_size;
    address = g_gs_texture_allocation_cursor;
    palette_block = address >> 8;
    address += GS_PALETTE_SIZE;
    image_block = address >> 8;
    g_gs_texture_allocation_cursor = address + (1 << (upload.width_log2 + upload.height_log2));
    buffer_width = upload.width_log2 - 6;
    if (buffer_width < 0) {
        buffer_width = 0;
    }
    buffer_width = 1 << buffer_width;
    tex0 = TEX0_256_COLOURS(image_block, buffer_width, upload.width_log2, upload.height_log2, palette_block);
    if (pending_texture_upload_count < MAX_TEXTURE_UPLOADS) {
        pending_texture_uploads[pending_texture_upload_count].clut_data = upload.palette_address;
        pending_texture_uploads[pending_texture_upload_count].cbp = palette_block;
        pending_texture_uploads[pending_texture_upload_count].unk_04 = 0;
        pending_texture_uploads[pending_texture_upload_count].image_data = upload.mip_addresses[0];
        pending_texture_uploads[pending_texture_upload_count].tw = upload.width_log2;
        pending_texture_uploads[pending_texture_upload_count].th = upload.height_log2;
        pending_texture_uploads[pending_texture_upload_count].tbp = image_block;
        pending_texture_upload_count++;
    }
    return tex0;
}

/* Queues a texture with 256 colours of 1 << width_log2 by 1 << height_log2 for the GS memory at image_target, with its
   palette for palette_target, and returns its TEX0 value. palette and image are where they are now. */
long register_8bit_texture(int width_log2, int height_log2, int palette, int image, int palette_target,
                           int image_target) {
    int buffer_width = width_log2 - 6;
    long tex0;
    int image_block = image_target >> 8;
    int palette_block = palette_target >> 8;

    if (buffer_width < 0) {
        buffer_width = 0;
    }
    buffer_width = 1 << buffer_width;
    tex0 = TEX0_256_COLOURS(image_block, buffer_width, width_log2, height_log2, palette_block);
    if (pending_texture_upload_count < MAX_TEXTURE_UPLOADS) {

        pending_texture_uploads[pending_texture_upload_count].clut_data = palette;
        pending_texture_uploads[pending_texture_upload_count].cbp = palette_block;
        pending_texture_uploads[pending_texture_upload_count].unk_04 = 0;
        pending_texture_uploads[pending_texture_upload_count].image_data = image;
        pending_texture_uploads[pending_texture_upload_count].tw = width_log2;
        pending_texture_uploads[pending_texture_upload_count].th = height_log2;
        pending_texture_uploads[pending_texture_upload_count].tbp = image_block;
        pending_texture_upload_count++;
    }
    return tex0;
}
__asm__(".section .text\n\tnop\n");

extern int map_slot_table[];

/* Returns a map slot that has memory but holds no map (id -1), or -1. from_end: starts at the last slot. */
int find_free_map_slot(int from_end) {
    int *slots = map_slot_table;
    int *ids = map_slot_table + MAP_SLOT_COUNT;
    int i = 0;
    do {
        int idx = MAP_SLOT_COUNT - 1 - i;
        if (from_end == 0)
            idx = i;
        if (slots[idx] != 0 && ids[idx] == -1) {
            return idx;
        }
        i++;
    } while (i < MAP_SLOT_COUNT);
    return -1;
}

extern void move_map_entry_slot(int a, int b);

/* The state of the map screen: the chosen level, the slots and the zoom of each map. */
extern MapState level_map_selection;

/* Returns the last free map slot, or -1 when none is free. When only slot 0 is free, it moves the first map that is
   loaded completely down to slot 0 and returns its old slot, so slot 0 is never given out. */
int get_free_map_slot(void) {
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

/* Returns the slot that holds this map, or -1. id: a level, with MAP_WITH_SECRETS for the map of the Map-O-Matic. */
int find_map_entry_slot(int id) {
    int i;
    for (i = 0; i < MAP_SLOT_COUNT; i++) {
        if (level_map_selection.slot[i] != 0 && level_map_selection.slot_id[i] == id) {
            return i;
        }
    }
    return -1;
}

extern unsigned char gHaveMapOMatic NOT_SDA;
/* The levels in the order in which the map screen goes through them; 0 ends the list. */
extern int *menu_level_indices MACRO_ADDR;

/* Picks the map to load ahead: the chosen level if it is not in a slot yet, else the nearest one in the list
   menu_level_indices (1 after, 1 before, 2 after, ... 3 before). Returns -1 when all of these are loaded. */
int pick_next_map(void) {
    MapState *m = &level_map_selection;
    int kind = gHaveMapOMatic ? MAP_WITH_SECRETS : 0;
    int key;
    int i;
    int step;

    key = m->level + kind;
    if (find_map_entry_slot(key) == -1) {
        return key;
    }
    i = 0;
    if (m->level < MAP_COUNT) {
        while (menu_level_indices[i] != m->level) {
            i++;
        }
    }
    step = 1;
    do {
        int j = i + step;
        if (j >= 0) {
            if (j < MAP_COUNT && menu_level_indices[j] != 0) {
                key = menu_level_indices[j] + kind;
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
int find_level_in_map_order(int id) {
    int i;

    for (i = 0; menu_level_indices[i] != 0 && i < MAP_COUNT; i++) {
        if (menu_level_indices[i] == id) {
            return i;
        }
    }
    return -1;
}

/* Picks the slot for the next map: one that is free, or else the one whose map is furthest from the chosen level in
   the list. The slot of the map that is being read is never taken. Returns 1 when the level is not in the list. */
int pick_map_slot_to_evict(void) {
    int furthest = 0;
    int best_slot = -1;
    int level_place;

    if (level_map_selection.level == 0) {
        int i;
        for (i = MAP_SLOT_COUNT - 1; i >= 0; i--) {
            if (level_map_selection.slot[i] != 0 && i != level_map_selection.filling_slot &&
                level_map_selection.slot_id[i] == -1) {
                return i;
            }
        }
    }
    {
        int i;
        level_place = find_level_in_map_order(level_map_selection.level);
        if (level_place == -1) {
            return 1;
        }
        for (i = 0; i < MAP_SLOT_COUNT; i++) {
            if (level_map_selection.slot[i] != 0 && i != level_map_selection.filling_slot) {
                int d;
                if (level_map_selection.slot_id[i] == -1) {
                    return i;
                }
                d = absolute_int(find_level_in_map_order(level_map_selection.slot_id[i] & 0xFF) - level_place);
                if (furthest < d) {
                    furthest = d;
                    best_slot = i;
                }
            }
        }
    }
    if (best_slot == -1) {
        best_slot = 0;
    }
    level_map_selection.slot_id[best_slot] = -1;
    return best_slot;
}

/* Puts a 512x512 picture together: points whose bit in mask is set come from a, the others from b. */
void compose_bitmap_from_mask(unsigned char *dst, unsigned char *a, unsigned char *b, unsigned char *mask) {
    int i;
    int j;
    int bit;
    unsigned char *next;

    for (i = 0; i <= 512 * 512 / 8 - 1; i++) {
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

#define ZOOM_MAX 4.0f
#define ZOOM_MIN 0.65f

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
    zoom[m->loaded] *= 1.0f - pad->analog[RIGHT_Y] * 0.02f;
    if (zoom[m->loaded] > ZOOM_MAX) {
        zoom[m->loaded] = ZOOM_MAX;
    }
    if (zoom[m->loaded] < ZOOM_MIN) {
        zoom[m->loaded] = ZOOM_MIN;
    }
    xs = m->pan_x;
    ys = m->pan_y;
    {
        float scale = 3000000.0f / zoom[m->loaded];
        xs[m->loaded] += (int)(pad->analog[LEFT_X] * scale);
        ys[m->loaded] += (int)(pad->analog[LEFT_Y] * scale);
    }
    {
        float z = zoom[m->loaded];
        int xlo = (int)(0.0f / z) << 15;
        int ylo = (int)(1280.0f / z) << 15;
        int xhi = PAN_WHOLE_MAP - xlo;
        int yhi = PAN_WHOLE_MAP - ylo;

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
typedef struct {
    s32 flags;
    u8 pad4[12];
} MapIdFlags;

typedef struct {
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
} MapIconBounds;

extern union PacketCursor g_render_packet_cursor MACRO_ADDR;
extern ScreenExtent g_screen_extent;
extern Hero g_hero;
extern HudState hud_state;
extern MapIdFlags map_icon_flags_table[];
extern u16 occl_cam_param1[];
extern s32 g_current_level_index MACRO_ADDR;
extern s32 map_level_gp SDATA(D_0015EE84);
extern unsigned char gCheats[] MACRO_ADDR;
extern s32 is_other_map SDATA(D_0015FE20);
extern f32 shape_b_width SDATA(D_0015FE40);
extern f32 shape_b_height SDATA(D_0015FE44);
extern f32 shape_a_width SDATA(D_0015FE48);
extern f32 shape_a_height SDATA(D_0015FE4C);
extern f32 shape_c_width SDATA(D_0015FE50);
extern f32 shape_c_height SDATA(D_0015FE54);
extern u8 no_map_available_text[];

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
    s32 id, frame, label_offset_y, texture_width;
    f32 angle, sprite_width, sprite_height, center_x, center_y;
    s16 label_width;
    s32 label_height, label_offset_x;
    s32 label_x, label_y;
    s32 image_index;
    s32 flip;
    s32 texture_id;
    s32 tile_limit;

    /* A level without a map: only a line of text. */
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

    /* Where the map is on the screen. The background is a picture that repeats, so it needs the number of whole
       pictures to each side. */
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
    g_render_packet_cursor.tag->tag = DMA_CNT(5);
    g_render_packet_cursor.tag->addr = 0;
    g_render_packet_cursor.tag->vif0 = 0;
    g_render_packet_cursor.tag->vif1 = VIF_DIRECT(5);
    g_render_packet_cursor.tag++;
    background_tex0 = (long)GetFrameTex(GetIconFrame(HUD_ICON_MAP, level_map_selection.loaded));
    packet_words = (u64 *)g_render_packet_cursor.tag;
    packet_words[0] = GIF_REGLIST_END(7);
    packet_words[1] = GS_REGS_SPRITE;
    packet_words[2] = background_tex0;
    packet_words[3] = GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    packet_words[4] = 0x80808080;
    packet_words[5] = 0;
    packet_words[6] = GS_XYZ(x0 + g_screen_extent.left - 8, y0 + g_screen_extent.top - 8, level_map_selection.z);
    packet_words[7] = u | ((u64)v << 16);
    packet_words[8] = GS_XYZ(x1 + g_screen_extent.left - 8, y1 + g_screen_extent.top - 8, level_map_selection.z);
    packet_words[9] = 0;
    g_render_packet_cursor.tag = (struct DmaTag *)((u8 *)g_render_packet_cursor.tag + 80);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_EDGE);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96));

    /* The map itself: 8 bits a pixel, with the palette of the background. */
    palette_block = (background_tex0 >> 37) & 0x3FFF;
    g_render_packet_cursor.tag->tag = DMA_CNT(5);
    g_render_packet_cursor.tag->addr = 0;
    g_render_packet_cursor.tag->vif0 = 0;
    g_render_packet_cursor.tag->vif1 = VIF_DIRECT(5);
    map_tex0 = (u64)((level_map_selection.map_image_vram >> 8) | (512 / 64 << 14) | (GS_PIXELS_8 << 20) |
                     (MAP_SIZE_LOG2 << 26)) |
               GS_TEX0_HEIGHT_LOG2(MAP_SIZE_LOG2) | GS_TEX0_HAS_ALPHA | GS_TEX0_PALETTE_BLOCK(palette_block) |
               (long)GS_TEX0_LOAD_PALETTE;
    tag = g_render_packet_cursor.tag;
    g_render_packet_cursor.tag = tag + 1;
    packet_words = (u64 *)(tag + 1);
    packet_words[0] = GIF_REGLIST_END(7);
    packet_words[1] = GS_REGS_SPRITE;
    packet_words[2] = map_tex0;
    packet_words[3] = GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    packet_words[4] = 0x80808080;
    packet_words[5] = 0;
    packet_words[6] = GS_XYZ(rx0 + g_screen_extent.left - 8, ry0 + g_screen_extent.top - 8, level_map_selection.z);
    packet_words[7] = 0x20002000;
    packet_words[8] = GS_XYZ(rx1 + g_screen_extent.left - 8, ry1 + g_screen_extent.top - 8, level_map_selection.z);
    packet_words[9] = 0;
    g_render_packet_cursor.tag = (struct DmaTag *)((u8 *)g_render_packet_cursor.tag + 80);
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

    /* First the rectangle of each icon. */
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
            s32 left_overlap, right_overlap, top_overlap, bottom_overlap;
            s32 push_i_x, push_i_y, push_j_x, push_j_y;
            MapIcon *icon;
            s32 inner_offset;

            /* Icons that lie over each other move apart, along the side where they overlap the least, each push_j_y
               half of it. */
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
                        left_overlap = icon_bounds[j].x1 - icon_bounds[i].x0;
                        if (left_overlap <= 0)
                            continue;
                        right_overlap = icon_bounds[i].x1 - icon_bounds[j].x0;
                        if (right_overlap <= 0)
                            continue;
                        top_overlap = icon_bounds[j].y1 - icon_bounds[i].y0;
                        if (top_overlap <= 0)
                            continue;
                        bottom_overlap = icon_bounds[i].y1 - icon_bounds[j].y0;
                        if (bottom_overlap <= 0)
                            continue;
                        icon = (MapIcon *)(inner_offset + (s32)level_map_selection.icons);
                        if (icon->active == 0 || icon->texture_id == 0 ||
                            (icon->flags & (MAP_ICON_HIDDEN | MAP_ICON_NO_PUSH))) {
                            continue;
                        }
                        push_i_x = 0;
                        push_i_y = 0;
                        push_j_x = 0;
                        push_j_y = 0;
                        if (left_overlap <= right_overlap && left_overlap <= top_overlap &&
                            left_overlap <= bottom_overlap) {
                            push_i_x = left_overlap >> 1;
                            push_j_x = push_i_x - left_overlap;
                        } else if (right_overlap <= top_overlap && right_overlap <= bottom_overlap) {
                            push_j_x = right_overlap >> 1;
                            push_i_x = push_j_x - right_overlap;
                        } else if (top_overlap <= bottom_overlap) {
                            push_i_y = top_overlap >> 1;
                            push_j_y = push_i_y - top_overlap;
                        } else {
                            push_j_y = bottom_overlap >> 1;
                            push_i_y = push_j_y - bottom_overlap;
                        }
                        icon_bounds[i].x0 += push_i_x;
                        icon_bounds[i].x1 += push_i_x;
                        icon_bounds[i].y0 += push_i_y;
                        icon_bounds[i].y1 += push_i_y;
                        icon_bounds[j].x0 += push_j_x;
                        icon_bounds[j].x1 += push_j_x;
                        icon_bounds[j].y0 += push_j_y;
                        icon_bounds[j].y1 += push_j_y;
                    }
                next_outer_icon:
                    i++;
                } while (!(level_map_selection.icons[i + 1].flags & MAP_ICON_END));
        }

        /* Then the icons: a dark ground when the icon asks for it, the picture, turned or not, and the label in a
           frame. */
        {
            s32 i;

            i = 0;
            if (!(level_map_selection.icons[0].flags & MAP_ICON_END)) {
                do {
                    if (level_map_selection.icons[i].active != 0 &&
                        !(level_map_selection.icons[i].flags & MAP_ICON_HIDDEN)) {
                        id = level_map_selection.icons[i].texture_id;
                        frame = level_map_selection.icons[i].frame_index;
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
                                    sprite_width = s * shape_a_width;
                                    sprite_height = s * shape_a_height;
                                    if (map_icon_flags_table[level_map_selection.icons[i].id].flags & 2) {
                                        frame++;
                                    }
                                }
                                if (level_map_selection.icons[i].flags & MAP_ICON_SHAPE_B) {
                                    angle = FastAddRots(angle, DEG(90));
                                    texture_width = 64;
                                    sprite_width = s * shape_b_width;
                                    sprite_height = s * shape_b_height;
                                    if (map_icon_flags_table[level_map_selection.icons[i].id].flags & 2) {
                                        frame++;
                                    }
                                }
                                if (level_map_selection.icons[i].flags & MAP_ICON_SHAPE_C) {
                                    angle = FastAddRots(angle, DEG(90));
                                    sprite_width = s * shape_c_width;
                                    sprite_height = s * shape_c_height;
                                }
                                center_x = (f32)(icon_bounds[i].x0 + icon_bounds[i].x1) * 0.5f;
                                center_y = (f32)(icon_bounds[i].y0 + icon_bounds[i].y1) * 0.5f;
                                draw_rotated_sprite(center_x, center_y, sprite_width, sprite_height, angle,
                                                    texture_width, 32, (long)GetFrameTex(GetIconFrame(id, frame)));
                            } else {
                                draw_hud_sprite_subpixel(GetIconFrame(id, frame), icon_bounds[i].x0, icon_bounds[i].y0,
                                                         icon_bounds[i].x1 - icon_bounds[i].x0,
                                                         icon_bounds[i].y1 - icon_bounds[i].y0, 128);
                            }
                            if (level_map_selection.icons[i].flags & MAP_ICON_LABEL) {
                                label_width = level_map_selection.icons[i].label_width;
                                label_offset_x = level_map_selection.icons[i].label_offset_x;
                                label_height = level_map_selection.icons[i].label_height;
                                label_offset_y = level_map_selection.icons[i].label_offset_y;
                                if (label_offset_x == 0) {
                                    label_x = ((icon_bounds[i].x0 + icon_bounds[i].x1) >> 5) - label_width / 2;
                                } else {
                                    if (label_offset_x > 0) {
                                        label_x = (icon_bounds[i].x1 >> 4) - label_width / 2 + label_offset_x;
                                    } else {
                                        label_x = (icon_bounds[i].x0 >> 4) - label_width / 2 + label_offset_x;
                                    }
                                }
                                if (label_offset_y == 0) {
                                    label_y = ((icon_bounds[i].y0 + icon_bounds[i].y1) >> 5) - label_height / 2;
                                } else {
                                    if (label_offset_y > 0) {
                                        label_y = (icon_bounds[i].y1 >> 4) - label_height / 2 + label_offset_y;
                                    } else {
                                        label_y = (icon_bounds[i].y0 >> 4) - label_height / 2 + label_offset_y;
                                    }
                                }
                                DrawUIFrame(label_y, label_y + label_height, label_x, label_x + label_width, 64);
                                FormatMenuItemText(i, &label_buffer);
                                libc_memset(&text_window, 0, sizeof(text_window));
                                text_window.bottom = label_y + label_height;
                                text_window.right = label_x + label_width;
                                text_window.x = label_x + label_width / 2;
                                text_window.y = label_y + 4;
                                text_window.line_height = 15;
                                text_window.flags = FONT_WINDOW_CENTER_X;
                                text_window.top = label_y;
                                text_window.left = label_x;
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
        /* The hero, when this is the map of the level that is loaded. */
        MapState *m = &level_map_selection;

        if (g_current_level_index == m->loaded) {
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
            if (is_other_map != 0) {
                world_to_map_coords(g_hero.motion.pos.f[0], g_hero.motion.pos.f[1], &label_buffer.f[0],
                                    &label_buffer.f[1], g_current_level_index + OTHER_MAP);
                angle = FastAddRots(angle, DEG(90));
            } else {
                world_to_map_coords(g_hero.motion.pos.f[0], g_hero.motion.pos.f[1], &label_buffer.f[0],
                                    &label_buffer.f[1], map_level_gp);
            }
            label_buffer.f[0] = (f32)rx0 + label_buffer.f[0] * (f32)(rx1 - rx0);
            label_buffer.f[1] = (f32)ry0 + label_buffer.f[1] * (f32)(ry1 - ry0);
            if (gCheats[CHEAT_MIRRORED_LEVELS] != 0) {
                angle = FastSubRots(-FastAddRots(angle, DEG(90)), DEG(90));
            }
            {
                f32 size = s * 256.0f;

                draw_rotated_sprite(label_buffer.f[0], label_buffer.f[1], size, size, angle, 64, 64,
                                    (long)GetFrameTex(image_index));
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

/* Unpacks the mask of a map: 16 x 16 squares of 32 x 32 points with 4 bits each. A row of the packed data is one
   square. A point that is not 0 sets its bit in the output, which has a bit for each of the 512 x 512 points. */
void decode_map_mask(int *dst, unsigned char *src, short *offs) {
    int row;
    unsigned char *points = (unsigned char *)SCRATCHPAD;

    for (row = 0; row < 256; row++) {
        int *p;
        int j;

        decode_map_rle_row(points, row, src, offs);
        {
            int column = row % 16;
            int square_row = row / 16;
            p = dst + (column + square_row * 512);
        }
        for (j = 0; j < 32; j++) {
            int bits = 0;
            int k;

            for (k = 0; k < 32; k++) {
                unsigned char b = points[j * 16 + (k >> 1)];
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

/* Unpacks one row (a square of 32 x 32) of 4-bit points. Each run is three nibbles: the value, then a count, where 0
   stands for 256.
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
