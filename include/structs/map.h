#ifndef STRUCTS_MAP_H
#define STRUCTS_MAP_H

#include "types.h"

#define MAP_COUNT 20
#define MAP_SLOT_COUNT 5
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
    s16 id; /* 0x00: moby index (current level) or level_object_states index; -1..-9 are fixed positions */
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
    s32 unk0;
    s32 mask_offset; /* 0x04: bits of the points that the map shows at all */
    s32 image_offset; /* 0x08: the map, 512x512 with a byte for each point */
    s32 cover_offset; /* 0x0C: what is seen where the hero has not been; the map is put together here */
    s32 picture_offset[3]; /* 0x10: textures around the map (MapState.tex0 to tex2) */
} MapHdr;

/* The level maps and their screen (level_map_selection). */
typedef struct MapState {
    u8 pad0[8];
    s32 marks_enabled; /* 0x008 */
    u8 *explored; /* 0x00C: 1 bit for each of the 512x512 points of this level that the hero has seen */
    u8 pad10[4];
    s32 shown_mask; /* 0x014: address of the bits of the points that the map shows at all */
    s32 z; /* 0x018: depth of the map quads for the GS */
    MapMarker *markers; /* 0x01C: may be null */
    MapIcon *icons; /* 0x020: icon list of the shown level, may be null */
    s32 available; /* 0x024: 0 gives the text "no map available" */
    s32 can_save; /* 0x028: 0 clears the page in the save, so nothing is kept */
    s32 show_marks; /* 0x02C */
    struct {
        s32 cell; /* one of 16x16 squares to darken, or -1 */
        u8 pad4[12];
    } marks[8]; /* 0x030 */
    s32 marker_count; /* 0x0B0 */
    f32 zoom[MAP_COUNT]; /* 0x0B4: 0.65 to 4 */
    s32 pan_x[MAP_COUNT]; /* 0x104: the whole map is 0x10000000 */
    s32 pan_y[MAP_COUNT]; /* 0x154 */
    u8 pad1A4[128];
    s32 level; /* 0x224: the chosen level */
    s32 loaded; /* 0x228: the map on the screen, -1 none */
    s32 stash_address; /* 0x22C: packed map of the current level in IOP memory */
    s32 stash_level; /* 0x230: its level, negative for the map without secrets (assumed) */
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
} MapState;

#endif /* STRUCTS_MAP_H */
