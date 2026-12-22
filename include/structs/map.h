#ifndef STRUCTS_MAP_H
#define STRUCTS_MAP_H

#include "types.h"

#define MAP_COUNT 20
#define MAP_SLOT_COUNT 5
#define MAP_SQUARE_COUNT 8
#define PAN_WHOLE_MAP 0x10000000 /* the whole map in MapState.pan_x and pan_y */
#define OTHER_MAP 100 /* added to a level id for world_to_map_coords: the second map of Blarg Station */
/* Added to a level id for the map that the Map-O-Matic shows. */
#define MAP_WITH_SECRETS 256
/* Set in MapState.slot_id while the map is still being read. */
#define MAP_SLOT_LOADING 0x1000

/* MapIcon.flags */
enum MapIconFlags {
    MAP_ICON_HIDDEN = 0x1,
    MAP_ICON_NO_PUSH = 0x2, /* does not move aside for other icons */
    MAP_ICON_END = 0x4, /* the list ends here; the entry is not an icon */
    MAP_ICON_LABEL = 0x10, /* draw the text too; set by update_map_icons */
    MAP_ICON_BACKGROUND = 0x40, /* a dark box behind it */
    MAP_ICON_BIG = 0x80, /* one and a half times the size */
    MAP_ICON_TURNS = 0x100, /* points along angle */
    MAP_ICON_FULL_ZOOM = 0x200, /* grows with the map */
    MAP_ICON_SHAPE_A = 0x400, /* turned icons with a size of their own */
    MAP_ICON_SHAPE_B = 0x800,
    MAP_ICON_SHAPE_C = 0x1000
};

/* One entry of a level's map icon list (map_icon_lists). */
typedef struct MapIcon {
    s16 id; /* 0x00: moby index (current level) or level_object_states index; -1 to -9 without -6 are fixed positions */
    s16 link; /* 0x02: -1 always active, else the link's active word decides */
    u16 flags; /* 0x04: MAP_ICON_* */
    u16 texture_id; /* 0x06: enum HudIconId */
    s16 frame_index; /* 0x08 */
    s16 label_text_id; /* 0x0A: 0 = no label */
    s16 label_item; /* 0x0C: item whose price "%b" in the label stands for */
    u16 label_width; /* 0x0E */
    s16 label_height; /* 0x10 */
    s16 label_offset_x; /* 0x12 */
    s16 label_offset_y; /* 0x14 */
    u8 pad16[2];
    f32 x; /* 0x18: place on the map, 0 to 1 */
    f32 y; /* 0x1C */
    f32 angle; /* 0x20 */
    s32 active; /* 0x24 */
} MapIcon;

typedef struct MapMarker {
    f32 x; /* 0x0: place in the level */
    f32 y;
    s32 icon; /* 0x8: icon id, or -1 for a plain square */
    u32 frame; /* 0xC: the icon's frame, or the square's colour */
} MapMarker;

/* Head of the unpacked data of one map; everything is an offset from it. */
typedef struct MapHdr {
    s32 codes_offset; /* 0x00: the same points packed, 8 bytes behind this (MapState.mask_codes) */
    s32 mask_offset; /* 0x04: bits of the points that the map shows at all */
    s32 unseen_offset; /* 0x08: the map as it looks where the hero has not been, 512x512 with a byte for each point */
    s32 map_offset; /* 0x0C: the map; the points that were not seen are put in here */
    s32 picture_offset[3]; /* 0x10: textures around the map (MapState.tex0 to tex2) */
} MapHdr;

/* An unpacked square of the mask, 32x32 points with 4 bits each. The map has 16x16 of them. */
typedef struct MapSquare {
    s32 cell; /* 0x0: which one, or -1 */
    s32 last_used; /* 0x4: rendered_frame_count */
    u8 *points; /* 0x8 */
    s32 padC;
} MapSquare;

/* From a place in a level to a point of its map: start + scale * place (map_coefficients). */
typedef struct MapScale {
    f32 x_start; /* 0x0 */
    f32 x_scale; /* 0x4 */
    f32 y_start; /* 0x8 */
    f32 y_scale; /* 0xC */
} MapScale;

/* Two places in a level and where they are on its map (map_points). */
typedef struct MapPoints {
    f32 x0, y0, x1, y1;
    f32 u0, v0, u1, v1; /* 0x10: from 0 to 512 */
} MapPoints;

/* MapFilter.flags */
enum MapFilterFlags {
    MAP_FILTER_IN_WATER = 0x1, /* the hero has to be in the water */
    MAP_FILTER_NOT_IN_WATER = 0x2,
    MAP_FILTER_SLIDE = 0x4, /* the hero slides down a slope */
    MAP_FILTER_NOT_SLIDE = 0x8,
    MAP_FILTER_GRIND = 0x10, /* on a rail */
    MAP_FILTER_NOT_GRIND = 0x20,
    MAP_FILTER_MAGNET = 0x40, /* held by the Magneboots */
    MAP_FILTER_FLAG = 0x80, /* MapState.filter_flags */
    MAP_FILTER_CALLBACK_0 = 0x100, /* eight functions of the level (map_filter_callback_table) */
    MAP_FILTER_CALLBACK_1 = 0x200,
    MAP_FILTER_CALLBACK_2 = 0x400,
    MAP_FILTER_CALLBACK_3 = 0x800,
    MAP_FILTER_CALLBACK_4 = 0x1000,
    MAP_FILTER_CALLBACK_5 = 0x2000,
    MAP_FILTER_CALLBACK_6 = 0x4000,
    MAP_FILTER_CALLBACK_7 = 0x8000
};

#define MAP_FILTER_COUNT 16

/* Each point of a map has a kind from 0 to 15. This says when the hero can uncover the points of one kind, so that
   a floor below or above the hero stays hidden (map_filter_range_table). */
typedef struct MapFilter {
    f32 lower; /* 0x0: the height that the hero has to be at, any when both are the same */
    f32 upper;
    u32 flags; /* 0x8: MapFilterFlags; all of them have to be true */
    s32 flag; /* 0xC */
} MapFilter;

/* The level maps and their screen (level_map_selection). */
typedef struct MapState {
    u8 *mask_codes; /* 0x000: the packed points that the map shows at all */
    s16 *mask_ends; /* 0x004: where each square of it ends */
    u8 *square_points; /* 0x008: memory of squares */
    u8 *hidden; /* 0x00C: 1 bit for each of the 512x512 points of this level: set until the hero comes near */
    s32 unk_10; /* 0x010: only set to 1, at the start of a level */
    s32 shown_mask; /* 0x014: address of the bits of the points that the map shows at all */
    s32 z; /* 0x018: depth of the map quads for the GS */
    MapMarker *markers; /* 0x01C: may be null */
    MapIcon *icons; /* 0x020: icon list of the shown level, may be null */
    s32 available; /* 0x024: 0 gives the text "no map available" */
    s32 has_map; /* 0x028: 0 when this level has no map; then its page in the save is cleared */
    s32 show_squares; /* 0x02C: darkens the squares that are unpacked */
    MapSquare squares[MAP_SQUARE_COUNT]; /* 0x030 */
    s32 marker_count; /* 0x0B0 */
    f32 zoom[MAP_COUNT]; /* 0x0B4: 0.65 to 4 */
    s32 pan_x[MAP_COUNT]; /* 0x104: 0 to PAN_WHOLE_MAP */
    s32 pan_y[MAP_COUNT]; /* 0x154 */
    u8 outside_circle[32][4]; /* 0x1A4: 32x32 bits, set outside the circle that the hero sees */
    s32 level; /* 0x224: the chosen level */
    s32 loaded; /* 0x228: the map on the screen, -1 none */
    s32 stash_address; /* 0x22C: packed map of the current level in IOP memory */
    s32 stash_has_secrets; /* 0x230: 1 when it is the map for the Map-O-Matic */
    s32 stash_size; /* 0x234 */
    u8 pad238[4];
    MapHdr *hdr; /* 0x23C */
    s32 map_image_vram; /* 0x240: the 512x512 map put together, in GS memory */
    s32 tex_clut_vram; /* 0x244: palette of tex0 to tex2 */
    s32 tex0_vram; /* 0x248 */
    s32 tex1_vram; /* 0x24C */
    s32 tex2_vram; /* 0x250 */
    u8 pad254[4];
    s64 tex0; /* 0x258: TEX0 of the three pictures around the map */
    s64 tex1; /* 0x260 */
    s64 tex2; /* 0x268 */
    u8 pad270[8];
    s32 slot[MAP_SLOT_COUNT]; /* 0x278: memory for a packed map, 0 if there is none */
    s32 slot_id[MAP_SLOT_COUNT]; /* 0x28C: the map in it, -1 if none */
    s32 filling_slot; /* 0x2A0: the slot that is being read, -1 none */
    s32 slot_size[MAP_SLOT_COUNT]; /* 0x2A4: in 16-byte units */
    s32 filter_flags[8]; /* 0x2B8: for MAP_FILTER_FLAG, by MapFilter.flag (the count is assumed) */
} MapState;

/* A place of a level that missions and icons of the map look at (level_object_states). */
typedef struct MapPoint {
    f32 x;
    f32 y;
    f32 angle;
    s32 state; /* MAP_POINT_* */
} MapPoint;
/* MapPoint.state */
#define MAP_POINT_NOTHING_YET 0
#define MAP_POINT_DONE 2
#define MAP_POINTS 121

#endif /* STRUCTS_MAP_H */
