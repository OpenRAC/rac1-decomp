#include "common.h"
#include "structs/freeze_screen.h"
#include "structs/data/game_ui_menu.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "structs/hero.h"
#include "structs/memcard.h"
#include "structs/moby.h"
#include "asm_functions/executable.h"
#include "game/ui/hud.h"
#include "game/ui/help.h"
#include "structs/hud.h"
#include "structs/map.h"
#include "enums/card_menu.h"

/*
 * menu.cpp in the original source; text 0x2071A8-0x209A60.
 * Name and boundary from the NTSC split of this game, mapped to PAL by matching function
 * sizes -- see docs/history/decomp-progress.md. Compiled as C for now.
 */

extern MapState level_map_selection;

/* Is this point of the map on the near side of one fixed line? Returns what point_is_clockwise returns. */
int Menu_IsPointInFixedQuad(int x1, int y1) {
    return point_is_clockwise(x1, y1, 211, 219, 297, 249);
}

extern unsigned char menu_item_enabled_0 NOT_SDA;

/* Map filter: shown once menu item flag 0 is set. */
int map_filter_l01_1(void) {
    return menu_item_enabled_0 != 0;
}

extern unsigned char g_menu_item_enabled_1 NOT_SDA;

/* Map filter: shown once menu item flag 1 is set. */
int map_filter_l01_2(void) {
    return g_menu_item_enabled_1 != 0;
}

extern unsigned char menu_item_enabled_9 NOT_SDA;

/* Map filter: shown once menu item flag 9 is set. */
int map_filter_l02_0(void) {
    return menu_item_enabled_9 != 0;
}

extern Hero g_hero;

/* Map filters: is this point of the map (px, py) explored by a hero who stands at x, y, z? They tell apart parts of a
   level that lie over each other on the map. This one: out of the water at a height of 39.5 to 42.5, or on the right
   half above 87. */
int map_filter_l01_3(int px, int py, float x, float y, float z) {
    Hero *hero = &g_hero;
    int in_mode_16 = hero->state.control_mode == 16;
    int in_water = hero->state.control_mode == HERO_MODE_SWIM || hero->state.control_mode == HERO_MODE_WATER_SURFACE ||
                   hero->base_condition == 1;

    if (py < 200 && z >= 39.5f && z <= 42.5f && !in_water) {
        return 1;
    }
    if (py >= 200 && z >= 87.0f && !in_mode_16) {
        return 1;
    }
    return 0;
}

extern int hero_control_mode_early __asm__("D_001414DC") NOT_SDA;
extern unsigned char menu_item_enabled_2 NOT_SDA;

/* Map filter: on the left half once flag 2 is set, or on the right half at a height of 58 to 86. */
int map_filter_l01_4(int px, int py, float x, float y, float z) {
    int in_mode_16 = hero_control_mode_early == 16;

    if (px < 256) {
        if (menu_item_enabled_2 != 0) {
            return 1;
        }
    } else if (z >= 58.0f && z <= 86.0f && !in_mode_16) {
        return 1;
    }
    return 0;
}

/* Map filter: on the left half in the water, or on the right half above 95. */
int map_filter_l01_5(int px, int py, float x, float y, float z) {
    if (px < 256) {
        struct Hero *hero = &g_hero;
        return hero->state.control_mode == HERO_MODE_SWIM || hero->state.control_mode == HERO_MODE_WATER_SURFACE ||
               hero->base_condition == 1;
    }
    return (z >= 95.0f) ? 1 : 0;
}

extern int menu_selection_count SDATA(menu_selection_count);

/* Map filter: shown while the menu selection count is zero. */
int map_filter_l03_0(void) {
    return menu_selection_count == 0;
}

extern unsigned char menu_item_enabled_16 NOT_SDA;

/* Map filter: shown once menu item flag 16 is set. */
int map_filter_l04_0(void) {
    return menu_item_enabled_16 != 0;
}

extern unsigned char menu_item_enabled_17 NOT_SDA;

/* Map filter: shown once menu item flag 17 is set. */
int map_filter_l04_1(void) {
    return menu_item_enabled_17 != 0;
}

extern unsigned char menu_item_enabled_18 NOT_SDA;

/* Map filter: shown once menu item flag 18 is set. */
int map_filter_l04_2(void) {
    return menu_item_enabled_18 != 0;
}

extern unsigned char menu_item_enabled_19 NOT_SDA;

/* Map filter: shown once menu item flag 19 is set. */
int map_filter_l04_3(void) {
    return menu_item_enabled_19 != 0;
}

extern unsigned char menu_item_enabled_25 NOT_SDA;

/* Map filter: shown once menu item flag 25 is set. */
int map_filter_l06_0(void) {
    return menu_item_enabled_25 != 0;
}

typedef u32 u128 __attribute__((mode(TI), aligned(16)));
extern s32 region_enabled[];
union RegionVector {
    u128 region_center;
    f32 f[4];
};
extern s32 point_is_clockwise(s32, s32, s32, s32, s32, s32);
extern f32 vec_distance_xy_r(union RegionVector *, union RegionVector *) __asm__("func_001F9D48");
/* Map filter: three areas with lines as their sides: one from height 43.9 up, one around a fixed place, and one in the
   water.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/textbin/fun_00206bd8.c, passes_projected_region_callback_0. */
int map_filter_l07_0(int px, int py, float x, float y, float z) {
    s32 in_water;

    if (point_is_clockwise(px, py, 393, 367, 135, 237)) {
        if (point_is_clockwise(px, py, 117, 326, 395, 460) && point_is_clockwise(px, py, 321, 304, 176, 304)) {
            if (43.9f <= z) {
                return 1;
            }
            return 0;
        }
    } else if (point_is_clockwise(px, py, 401, 205, 210, 315)) {
        union RegionVector position;
        union RegionVector region_center;

        position.region_center = 0;
        region_center.region_center = 0;
        position.f[0] = x;
        position.f[1] = y;
        region_center.f[0] = 337.5f;
        region_center.f[1] = 250.0f;
        if (vec_distance_xy_r(&position, &region_center) <= 7.0f) {
            return 1;
        }
        if (point_is_clockwise(px, py, 322, 298, 371, 252) && region_enabled[0]) {
            return 1;
        }
        return 0;
    } else {
        in_water = 0;
        if ((u32)(g_hero.state.control_mode - HERO_MODE_SWIM) < 2 || g_hero.base_condition == 1) {
            in_water = 1;
        }
        if (in_water && point_is_clockwise(px, py, 299, 184, 314, 242) &&
            point_is_clockwise(px, py, 304, 237, 357, 203) && point_is_clockwise(px, py, 353, 220, 315, 176) &&
            point_is_clockwise(px, py, 342, 168, 281, 209)) {
            return 1;
        }
    }
    return 0;
}

extern int map_region_enabled_0 NOT_SDA;

/* Map filter: the lower area once region 0 is open and from height 47.7 up, or an area in the water. */
int map_filter_l07_1(int px, int py, float x, float y, float z) {
    Hero *hero = &g_hero;
    int in_water = hero->state.control_mode == HERO_MODE_SWIM || hero->state.control_mode == HERO_MODE_WATER_SURFACE ||
                   hero->base_condition == 1;

    if (point_is_clockwise(px, py, 147, 360, 386, 360) != 0 && py >= 309 && map_region_enabled_0 != 0 && z >= 47.7f) {
        return 1;
    }
    if (!in_water) {
        return 0;
    }
    if (point_is_clockwise(px, py, 197, 154, 316, 225) != 0 && point_is_clockwise(px, py, 214, 195, 343, 197) != 0 &&
        point_is_clockwise(px, py, 263, 218, 369, 160) != 0) {
        return 1;
    }
    return 0;
}

/* Map filter: the upper area inside four lines, or the lower one right of one line of each of three pairs. */
int map_filter_l07_2(int px, int py, float x, float y, float z) {
    if (py < 233) {
        if (point_is_clockwise(px, py, 306, 160, 351, 216) && point_is_clockwise(px, py, 333, 216, 385, 154) &&
            point_is_clockwise(px, py, 386, 180, 311, 147) && point_is_clockwise(px, py, 343, 140, 304, 170)) {
            return 1;
        }
        return 0;
    }
    {
        int a = point_is_clockwise(px, py, 143, 277, 328, 331);
        int b = point_is_clockwise(px, py, 231, 264, 295, 356);
        if (a == 0 && b == 0) {
            return 0;
        }
    }
    {
        int a = point_is_clockwise(px, py, 237, 351, 340, 270);
        int b = point_is_clockwise(px, py, 162, 299, 367, 327);
        if (a == 0 && b == 0) {
            return 0;
        }
    }
    {
        int a = point_is_clockwise(px, py, 306, 355, 321, 204);
        int b = point_is_clockwise(px, py, 194, 264, 416, 302);
        if (!a && !b) {
            return 0;
        }
        return 1;
    }
}

/* Retail carries 4 bytes of inter-function padding after this endlabel. */
__asm__(".section .text\n\tnop\n");

extern int map_region_enabled_5 NOT_SDA;

/* Map filter: the upper part out of the water once region 5 is open, or the lower part at a height of 51.5 to 54. */
int map_filter_l07_3(int px, int py, float x, float y, float z) {
    if (py < 187) {
        Hero *hero = &g_hero;
        int in_water = hero->state.control_mode == HERO_MODE_SWIM ||
                       hero->state.control_mode == HERO_MODE_WATER_SURFACE || hero->base_condition == 1;

        if (!in_water && map_region_enabled_5 != 0) {
            return 1;
        }
        return 0;
    }
    if (z >= 51.5f && z <= 54.0f && point_is_clockwise(px, py, 266, 229, 292, 249) != 0) {
        return 1;
    }
    return 0;
}

extern int map_region_enabled_3 NOT_SDA;

/* Map filter: two areas, once region 3 is open. */
int map_filter_l07_4(int px, int py, float x, float y, float z) {
    int a = point_is_clockwise(px, py, 153, 237, 352, 279);
    int b = point_is_clockwise(px, py, 270, 247, 317, 281);
    int r = 0;

    if (map_region_enabled_3 != 0) {
        r = 1;
        if (a == 0) {
            r = 0;
            if (b != 0) {
                *(short *)&r = 1;
            }
        }
    }
    return r;
}

extern int map_region_enabled_6 NOT_SDA;
extern int map_region_enabled_4 NOT_SDA;

/* Map filter: the upper part at a height of 73.5 to 80 once region 6 is open, the lower part at 51.5 to 54 once region
   4 is open. */
int map_filter_l07_5(int px, int py, float x, float y, float z) {
    if (py < 157) {
        if (z < 73.5f || z > 80.0f || map_region_enabled_6 == 0) {
            return 0;
        }
        return 1;
    } else {
        if (z < 51.5f || z > 54.0f || map_region_enabled_4 == 0) {
            return 0;
        }
        return 1;
    }
}

extern int map_region_enabled_1 NOT_SDA;
extern int point_is_clockwise(int, int, int, int, int, int);

/* Map filter: the lowest part from height 47.7 up once region 1 is open; above it in the water, but not in one area. */
int map_filter_l07_6(int px, int py, float x, float y, float z) {
    Hero *hero = &g_hero;
    int in_water = hero->state.control_mode == HERO_MODE_SWIM || hero->state.control_mode == HERO_MODE_WATER_SURFACE ||
                   hero->base_condition == 1;
    int result;

    if (py >= 261) {
        if (map_region_enabled_1 == 0) {
            return 0;
        }
        return (z >= 47.7f) ? 1 : 0;
    }
    if (py < 193) {
        return in_water;
    }
    result = in_water;
    if (point_is_clockwise(px, py, 217, 184, 342, 210) != 0) {
        result = 0;
    }
    return result;
}

/* Map filter: out of the water from height 71.5 up, between two lines. */
int map_filter_l07_7(int px, int py, float x, float y, float z) {
    struct Hero *hero = &g_hero;
    s32 in_water = hero->state.control_mode == HERO_MODE_SWIM || hero->state.control_mode == HERO_MODE_WATER_SURFACE ||
                   hero->base_condition == 1;

    if (in_water) {
        return 0;
    }
    if (z < 71.5f) {
        return 0;
    }
    if (point_is_clockwise(px, py, 305, 226, 198, 147) != 0) {
        return 0;
    }
    return point_is_clockwise(px, py, 400, 137, 209, 251) == 0;
}

extern unsigned char menu_item_enabled_41 NOT_SDA;
extern int hero_control_mode NOT_SDA;

/* Map filter: the lower part needs hero control mode 15, else menu item flag 41. */
int map_filter_l08_0(int px, int py, float x, float y, float z) {
    if (py >= 257) {
        return hero_control_mode == HERO_MODE_GRIND;
    }
    return menu_item_enabled_41 != 0;
}

/* Map filter: the left part from height 47.75 up, the right part below 29. */
int map_filter_l08_1(int px, int py, float x, float y, float z) {
    if (px < 224) {
        return (z >= 47.75f) ? 1 : 0;
    }
    return (z < 29.0f) ? 1 : 0;
}

/* Map filter: the left part at a height of 44 to 45, the right part from 37 up. */
int map_filter_l08_2(int px, int py, float x, float y, float z) {
    if (px < 224) {
        return (z >= 44.0f && z <= 45.0f) ? 1 : 0;
    }
    return (z >= 37.0f) ? 1 : 0;
}

/* Map filter: the left part at a height of 42 to 43, the right part from 39 up. */
int map_filter_l08_3(int px, int py, float x, float y, float z) {
    if (px < 224) {
        return (z >= 42.0f && z <= 43.0f) ? 1 : 0;
    }
    return (z >= 39.0f) ? 1 : 0;
}

/* Map filter: the left part up to height 38. */
int map_filter_l08_4(int px, int py, float x, float y, float z) {
    if (px >= 224) {
        return 0;
    }
    return (z <= 38.0f) ? 1 : 0;
}

extern unsigned char menu_item_enabled_36 NOT_SDA;
extern unsigned char menu_item_enabled_37 NOT_SDA;
extern unsigned char menu_item_enabled_38 NOT_SDA;
extern unsigned char menu_item_enabled_55 NOT_SDA;
extern unsigned char menu_item_enabled_56 NOT_SDA;
extern unsigned char menu_item_enabled_57 NOT_SDA;

/* Map filter: shown once menu item flag 36 is set. */
int map_filter_l08_5(void) {
    return menu_item_enabled_36 != 0;
}

/* Map filter: shown once menu item flag 37 is set. */
int map_filter_l08_6(void) {
    return menu_item_enabled_37 != 0;
}

/* Map filter: shown once menu item flag 38 is set. */
int map_filter_l08_7(void) {
    return menu_item_enabled_38 != 0;
}

/* Map filter: shown once menu item flag 55 is set. */
int map_filter_l09_0(void) {
    return menu_item_enabled_55 != 0;
}

/* Map filter: shown once menu item flag 56 is set. */
int map_filter_l09_1(void) {
    return menu_item_enabled_56 != 0;
}

/* Map filter: shown once menu item flag 57 is set. */
int map_filter_l09_2(void) {
    return menu_item_enabled_57 != 0;
}

extern unsigned char menu_item_enabled_68 NOT_SDA;
/* Map filter: the right part once flag 68 is set, the left part from height 58.5 up. */
int map_filter_l10_0(int px, int py, float x, float y, float z) {
    if (px >= 190)
        return menu_item_enabled_68 != 0;
    return (z >= 58.5f) ? 1 : 0;
}

extern unsigned char menu_item_enabled_64 NOT_SDA;
extern unsigned char menu_item_enabled_65 NOT_SDA;
extern unsigned char menu_item_enabled_66 NOT_SDA;
extern unsigned char menu_item_enabled_67 NOT_SDA;
extern unsigned char menu_item_enabled_69 NOT_SDA;

/* Map filter: shown once menu item flag 64 is set. */
int map_filter_l10_1(void) {
    return menu_item_enabled_64 != 0;
}

/* Map filter: shown once menu item flag 65 is set. */
int map_filter_l10_2(void) {
    return menu_item_enabled_65 != 0;
}

/* Map filter: shown once menu item flag 66 is set. */
int map_filter_l10_3(void) {
    return menu_item_enabled_66 != 0;
}

/* Map filter: shown once menu item flag 67 is set. */
int map_filter_l10_4(void) {
    return menu_item_enabled_67 != 0;
}

/* Map filter: shown once menu item flag 69 is set. */
int map_filter_l10_5(void) {
    return menu_item_enabled_69 != 0;
}

extern unsigned char menu_item_enabled_74 NOT_SDA;

/* Map filter: height band 232-235 plus flag 74 on the left part, else height at most 180. */
int map_filter_l11_0(int px, int py, float x, float y, float z) {
    if (px < 221) {
        return z >= 232.0f && z <= 235.0f && menu_item_enabled_74 != 0;
    }
    return (z <= 180.0f) ? 1 : 0;
}

extern unsigned char menu_item_enabled_75 NOT_SDA;

/* Map filter: height at least 242 on the left part, else height at most 180 plus flag 75. */
int map_filter_l11_1(int px, int py, float x, float y, float z) {
    if (px < 221) {
        return (z >= 242.0f) ? 1 : 0;
    }
    return z <= 180.0f && menu_item_enabled_75 != 0;
}

extern unsigned char menu_item_enabled_76 NOT_SDA;

/* Map filter: height band 238-241 on the left part, else height at most 180 plus flag 76. */
int map_filter_l11_2(int px, int py, float x, float y, float z) {
    if (px < 221) {
        return (z >= 238.0f && z <= 241.0f) ? 1 : 0;
    }
    return z <= 180.0f && menu_item_enabled_76 != 0;
}

extern unsigned char menu_item_enabled_78 NOT_SDA;

/* Map filter: the left part in the water from height 200 up, the right part at 233 to 235 once flag 78 is set. */
int map_filter_l11_3(int px, int py, float x, float y, float z) {
    struct Hero *hero = &g_hero;
    int in_water = hero->state.control_mode == HERO_MODE_SWIM || hero->state.control_mode == HERO_MODE_WATER_SURFACE ||
                   hero->base_condition == 1;

    if (px < 351) {
        return (z >= 200.0f) ? in_water : 0;
    }
    return z >= 233.0f && z <= 235.0f && menu_item_enabled_78 != 0;
}

extern unsigned char menu_item_enabled_79 NOT_SDA;

/* Map filter: height band 228-230 on the left part, else band 233-235 plus flag 79. */
int map_filter_l11_4(int px, int py, float x, float y, float z) {
    if (px < 351) {
        return (z >= 228.0f && z <= 230.0f) ? 1 : 0;
    }
    return z >= 233.0f && z <= 235.0f && menu_item_enabled_79 != 0;
}

extern unsigned char menu_item_enabled_77 NOT_SDA;

/* Map filter: shown once menu item flag 77 is set. */
int map_filter_l11_5(void) {
    return menu_item_enabled_77 != 0;
}

/* Map filter: the lower part, and the upper part from height 63.5 up. */
int map_filter_l12_0(int px, int py, float x, float y, float z) {
    int r = 1;

    if (py < 321 && !(63.5f <= z)) {
        r = 0;
    }
    return r;
}

/* Map filter that always returns 1. */
int map_filter_l12_1(void) {
    return 1;
}

/* Map filter that always returns 1. */
int map_filter_l12_2(void) {
    return 1;
}

typedef float FVec4[4] __attribute__((aligned(16)));

/* Map filter: within 35 points of one place, or everywhere once region 0 is open. */
int map_filter_l15_0(int px, int py, float x, float y, float z) {
    if (map_region_enabled_0 == 0) {
        FVec4 p = {(float)px, (float)py};
        FVec4 c = {0};

        c[0] = 161.5f;
        c[1] = 249.0f;
        return vec_distance_xy(p, c) <= 35.0f ? 1 : 0;
    }
    return 1;
}

extern unsigned char menu_item_enabled_102 NOT_SDA;

/* Map filter: shown once menu item flag 102 is set. */
int map_filter_l16_0(void) {
    return menu_item_enabled_102 != 0;
}

extern unsigned char menu_item_enabled_103 NOT_SDA;

/* Map filter: shown once menu item flag 103 is set. */
int map_filter_l16_1(void) {
    return menu_item_enabled_103 != 0;
}

extern unsigned char menu_item_enabled_104 NOT_SDA;
extern unsigned char menu_item_enabled_105 NOT_SDA;
extern unsigned char menu_item_enabled_115 NOT_SDA;

/* Map filter: shown once menu item flag 104 is set. */
int map_filter_l16_2(void) {
    return menu_item_enabled_104 != 0;
}

/* Map filter: shown once menu item flag 105 is set. */
int map_filter_l16_3(void) {
    return menu_item_enabled_105 != 0;
}

/* Map filter: shown once menu item flag 115 is set. */
int map_filter_l18_0(void) {
    return menu_item_enabled_115 != 0;
}

extern int max_coverage_save_result_by_level[];
extern void noop_memory_callback(void);

extern void downsample_map_coverage(void *dst);

extern int g_current_level_index MACRO_ADDR;

/* Writes what the hero has seen of this level into its page of the save (dst, 2048 bytes), packed when it fits and
   else with less detail. Clears the page when there is nothing to keep.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
void save_map_coverage(int dst) {
    int n;

    noop_memory_callback();
    if (level_map_selection.has_map == 0) {
        FastMemSet((void *)dst, 0, 2048);
        return;
    }
    n = compress_map_coverage((void *)dst, 2048, level_map_selection.shown_mask, level_map_selection.hidden);
    if (n == -1) {
        downsample_map_coverage((void *)dst);
    }
    if (max_coverage_save_result_by_level[g_current_level_index] < n) {
        max_coverage_save_result_by_level[g_current_level_index] = n;
    }
}

extern int map_coverage_active[] NOT_SDA;
extern void decode_compressed_occlusion_map(void *, unsigned char *, int);
extern void expand_map_coverage(void *, unsigned char *);

/* Reads a page of save_map_coverage back into the bits of a map. The first bit says whether it is packed. */
void load_map_chunk(void *bits, unsigned char *page, int map_mask) {
    noop_memory_callback();
    if (!map_coverage_active[0]) {
        return;
    }
    if (*page & 1) {
        decode_compressed_occlusion_map(bits, page, map_mask);
    } else {
        expand_map_coverage(bits, page);
    }
}

/* Unpacks a saved page of compress_map_coverage into the bits of a map (32 KB at dst). The page holds run lengths of
   seen and unseen points, and only for points that the map shows: spans says where those are. A point is one byte in
   the scratchpad first, then eight go to a byte, 1 KB at a time. */
void decode_compressed_occlusion_map(void *dst, unsigned char *ctrl, int spans) {
    unsigned char *dst_end;
    unsigned char *end;
    unsigned char *span;
    unsigned char *cursor;
    unsigned char *next_dst;
    unsigned char *next;
    unsigned char *wrapped;
    unsigned char *r;
    unsigned char *w;
    unsigned char *from;
    unsigned char *to;
    int count;
    int n;
    int bit;

    dst_end = (unsigned char *)dst + 32768;
    end = (unsigned char *)(SCRATCHPAD + 0x2000);
    span = (unsigned char *)spans;
    count = *ctrl >> 1;
    ctrl++;
    FastMemSet((void *)SCRATCHPAD, 0, 0x2400);
    bit = 1;
    cursor = (unsigned char *)SCRATCHPAD;
    for (;;) {
        next_dst = (unsigned char *)dst + 1024;
        do {
            cursor += *span++;
            n = *span++;
            if (n != 0) {
                do {
                    n--;
                    next = cursor + 1;
                    if (count == 0) {
                        do {
                            count = *ctrl++;
                            bit = !bit;
                        } while (count == 0);
                    }
                    *cursor = bit;
                    count--;
                    cursor = next;
                } while (n != 0);
            }
        } while (cursor < end);
        r = (unsigned char *)SCRATCHPAD;
        w = (unsigned char *)SCRATCHPAD;
        do {
            *w = *r++;
            *w |= *r++ << 1;
            *w |= *r++ << 2;
            *w |= *r++ << 3;
            *w |= *r++ << 4;
            *w |= *r++ << 5;
            *w |= *r++ << 6;
            *w |= *r++ << 7;
            w++;
        } while (r < end);
        FastMemCopy(dst, (void *)SCRATCHPAD, 0x400);
        dst = next_dst;
        if (next_dst == dst_end) {
            return;
        }
        FastMemSet((void *)SCRATCHPAD, 0, 0x2000);
        wrapped = cursor - 8192;
        from = (unsigned char *)(SCRATCHPAD + 0x2000);
        to = (unsigned char *)SCRATCHPAD;
        if (cursor > end) {
            do {
                *to++ = *from++;
            } while (from < cursor);
        }
        FastMemSet((void *)(SCRATCHPAD + 0x2000), 0, 1024);
        cursor = wrapped;
    }
}

/* Unpacks a saved page of downsample_map_coverage: each bit stands for 4x4 points of the map. */
void expand_map_coverage(void *dst, unsigned char *src) {
    unsigned int table[256];
    unsigned int rowbuf[16];
    int i, j, row;

    for (i = 0; i < 256; i++) {
        table[i] = 0;
        if (i & 1) {
            table[i] = 15;
        }
        if (i & 0x2) {
            table[i] |= 0xF0;
        }
        if (i & 0x4) {
            table[i] |= 0xF00;
        }
        if (i & 0x8) {
            table[i] |= 0xF000;
        }
        if (i & 0x10) {
            table[i] |= 0xF0000;
        }
        if (i & 0x20) {
            table[i] |= 0xF00000;
        }
        if (i & 0x40) {
            table[i] |= 0xF000000;
        }
        if (i & 0x80) {
            table[i] |= 0xF0000000;
        }
    }
    for (row = 0; row < 128; row++) {
        unsigned int *p = rowbuf;
        for (j = 0; j < 16; j++) {
            *p++ = table[*src++];
        }
        FastMemCopy(dst, rowbuf, 64);
        dst = (char *)dst + 64;
        FastMemCopy(dst, rowbuf, 64);
        dst = (char *)dst + 64;
        FastMemCopy(dst, rowbuf, 64);
        dst = (char *)dst + 64;
        FastMemCopy(dst, rowbuf, 64);
        dst = (char *)dst + 64;
    }
}

LINKER_REMNANT("asm/remnants/text", func_00208858);

/* Bit counts of the 16 nibbles. */

extern NibbleBits map_coverage_nibble_contribution_table;
extern unsigned char *map_coverage_buffer;

/* Saves what was seen with less detail: one bit for each 4x4 points, set when at least 8 of them were seen. The first
   byte gets the mark that says it is not packed. */
void downsample_map_coverage(void *buffer) {
    unsigned char *dst = buffer;
    int acc[128];
    NibbleBits bits;
    unsigned char *src;
    unsigned char *out;
    int i, j, k, m;

    bits = map_coverage_nibble_contribution_table;
    src = map_coverage_buffer;
    out = dst;
    for (i = 0; i < 512; i++) {
        if ((i & 3) == 0) {
            FastMemSet(acc, 0, 512);
        }
        for (j = 0; j < 128; j += 2) {
            unsigned int b = *src++;
            acc[j] += bits.n[b & 0xF];
            acc[j + 1] += bits.n[b >> 4];
        }
        if (i % 4 == 3) {
            for (k = 0; k < 128; k++) {
                if (acc[k] < 8) {
                    acc[k] = 0;
                } else {
                    acc[k] = 1 << (k % 8);
                }
            }
            for (m = 0; m < 128; m += 8) {
                *out++ =
                    acc[m] | acc[m + 1] | acc[m + 2] | acc[m + 3] | acc[m + 4] | acc[m + 5] | acc[m + 6] | acc[m + 7];
            }
        }
    }
    dst[0] = (dst[0] & 0xFE) | 2;
}

extern char menu_item_decimal_format[]; /* "%d" */
extern char menu_token_error_text[]; /* "error" */
extern VendorItemPrice vendor_item_prices[];
extern int sprintf_3(void *, char *, int) __asm__("func_00116248");
extern int sprintf_2(void *, char *) __asm__("func_00116248");

/* Writes the label of a map icon to dst. "%b" in the text becomes the price of the item of that icon; any other "%"
   gives "error". */
void FormatMenuItemText(int icon, unsigned char *dst) {
    unsigned char value[16];
    unsigned char *src;
    unsigned char *p;
    MapState *map;

    map = &level_map_selection;
    src = msg_string(map->icons[icon].label_text_id);
    p = value;
    if (src == 0) {
        return;
    }
    while (*src != 0 && *src != '%') {
        *dst++ = *src++;
    }
    if (*src == 0) {
        *dst = *src;
        return;
    }
    src++;
    if (*src == 'b') {
        MapState *same_map = &level_map_selection;
        sprintf_3(value, menu_item_decimal_format, vendor_item_prices[same_map->icons[icon].label_item].price);
    } else {
        sprintf_2(value, menu_token_error_text);
    }
    src++;
    while (*p != 0) {
        *dst++ = *p++;
    }
    while (*src != 0) {
        *dst++ = *src++;
    }
    *dst = 0;
}

/* Retail carries 12 bytes of inter-function padding after this endlabel. */
__asm__(".section .text\n\tnop\n\tnop\n\tnop\n");

typedef struct {
    float x_offset, x_scale, y_offset, y_scale; /* in points of a 512x512 map */
} LevelMapTransform;
extern LevelMapTransform level_map_transforms[];

/* Turns a place in a level into a place on its map, 0 to 1. level -1 is the current one, and level + 100 the other map
   of level 6. */
void world_to_map_coords(float *map_x, float *map_y, int level, float x, float y) {
    int row;
    int other_map = 0;

    if (level >= 100) {
        level -= 100;
        other_map = 1;
    }

    row = level;
    if (row == -1) {
        row = g_current_level_index;
    }
    if (row < 0) {
        row = 0;
    }
    if (row >= 19) {
        row = 0;
    }

    if (row == 6 && other_map) {
        *map_x = (level_map_transforms[6].y_scale * y + 1053.0f) * (1.0f / 512.0f);
        *map_y = (740.0f - level_map_transforms[6].x_scale * x) * (1.0f / 512.0f);
        return;
    }

    *map_x = (level_map_transforms[row].x_offset + level_map_transforms[row].x_scale * x) * (1.0f / 512.0f);
    *map_y = (level_map_transforms[row].y_offset + level_map_transforms[row].y_scale * y) * (1.0f / 512.0f);
}

LINKER_REMNANT("asm/remnants/text", func_00208D30);

extern int marker_half_size MACRO_ADDR;

extern HudState hud_state;

/* Draws the markers of the level inside this rectangle: squares, or icons that grow a little with the zoom. */
void draw_map_markers(int left, int top, int right, int bottom) {
    float nx;
    float ny;
    int n = level_map_selection.marker_count;
    MapMarker *m = level_map_selection.markers;

    while (n-- != 0) {
        int sx;
        int sy;

        world_to_map_coords(&nx, &ny, g_current_level_index, m->x, m->y);
        sx = left + (int)((float)(right - left) * nx);
        sy = top + (int)((float)(bottom - top) * ny);
        if (sx < -409 || sy < -409 || sx >= 8602 || sy >= 7066) {
            m++;
            continue;
        }
        if (m->icon == -1) {
            append_screen_rect_packet(sx - marker_half_size, sy - marker_half_size, sx + marker_half_size,
                                      sy + marker_half_size, m->frame, 1);
        } else {
            int tex = GetIconFrame(m->icon, m->frame);
            MapState *map = &level_map_selection;
            HudState *hud = &hud_state;
            HudTexture *image = &hud->images[hud->frames[tex].image];
            float scale = (2.0f * map->zoom[map->level] + 5.0f) / 13.0f;
            float w = scale * (float)(1 << (image->width_log2 + 4));

            draw_hud_sprite_subpixel(tex, sx - (int)(scale * (float)(1 << (image->width_log2 + 3))),
                                     sy - (int)(scale * (float)(1 << (image->height_log2 + 3))), (int)w,
                                     (int)(scale * (float)(1 << (image->height_log2 + 4))), 128);
        }
        m++;
    }
}

extern int level_object_index_boundaries[];
extern void *menu_action_messages[];
extern char level_object_states[];

/* Keeps the place and the angle of each object of this level, so the map can show them from another level. */
void copy_level_object_positions(void) {
    int i = g_current_level_index;
    if ((unsigned int)i < 19) {
        int start = level_object_index_boundaries[i];
        int end = level_object_index_boundaries[i + 1];
        if (start < end) {
            void **sbase = menu_action_messages;
            char *dbase = level_object_states;
            float *dst = (float *)(dbase + start * 16);
            void **src = &sbase[start];
            start = end - start;
            do {
                Moby *moby = *src;
                if (moby != 0) {
                    dst[0] = moby->pos.x;
                    dst[1] = moby->pos.y;
                    dst[2] = moby->rot.z;
                }
                dst += 4;
                start--;
                src++;
            } while (start != 0);
        }
    }
}

/* Empty debug hook; retail calls it but it does nothing. */
void noop_memory_callback(void) {
}

/* Sign of the 2D cross product (x2-x0,y2-y0) x (x1-x0,y1-y0): true when
   the second vector is clockwise from the first.

   The `< 0` has to be written as an explicit if/return pair. Returning
   the comparison directly makes GCC emit the cheap sign-bit extract
   `srl $v0,$v0,31`; retail has `slti $v0,$v0,0`, which is what you get
   when the comparison feeds a branch rather than being the return value
   itself.

   The subtractions must be written in this order (x2/y2 before x1/y1): in a run of independent arithmetic
   statements, the last one in the source is emitted first. */
int point_is_clockwise(int x1, int y1, int x0, int y0, int x2, int y2) {
    int cross;

    x2 -= x0;
    y2 -= y0;
    x1 -= x0;
    y1 -= y0;
    cross = x2 * y1 - y2 * x1;
    if (cross < 0) {
        return 1;
    }
    return 0;
}

extern char memory_card_state[];
extern int mode_freeze_state MACRO_ADDR;
extern int mode_freeze_flags MACRO_ADDR;
extern int memory_card_error_latch MACRO_ADDR;
extern int menu_state_frame_count MACRO_ADDR;
extern void (*menu_state_handlers[])(void);

/* Runs the memory card menu for a frame: a failed save or load goes to its message first, then the handler of the step
   runs. menu_state_frame_count counts the frames since the last step began. */
void Menu_RunStateHandler(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    int old;

    if (b->error != 0 || b->card[0].result != 0) {
        memory_card_error_latch = 1;
    }
    old = mode_freeze_state;
    if (mode_freeze_flags & CARD_FLAG_SAVE_FAILED) {
        mode_freeze_state = CARD_MENU_SAVE_FAILED;
        mode_freeze_flags = (mode_freeze_flags & ~CARD_FLAG_SAVE_FAILED) | CARD_FLAG_MESSAGE;
    }
    if (mode_freeze_flags & CARD_FLAG_LOAD_FAILED) {
        mode_freeze_state = CARD_MENU_LOAD_FAILED;
        mode_freeze_flags = (mode_freeze_flags & ~CARD_FLAG_LOAD_FAILED) | CARD_FLAG_MESSAGE;
    }
    menu_state_handlers[mode_freeze_state]();
    menu_state_frame_count++;
    if (mode_freeze_state != old) {
        menu_state_frame_count = 0;
    }
}

extern char memory_card_state[];
/* menu.cpp's state word and flags. Stored through the assembler's lui
   macro, and $gp-relative where the access sits in a delay slot (see
   tools/check_macro_slots.py). */
extern int memory_card_status;

/* Word view of the memory_card_state record: indexing an int array here, rather
   than casting byte offsets off a char pointer, is what lets GCC keep the
   record address's lui/addiu pair together before the mode_freeze_state store. */
extern int memory_card_state_i[] __asm__("D_0013D390");

/* Begins to look at the card, and forgets that it had a save of this game. */
void save_card_state_init(void) {
    mode_freeze_state = CARD_MENU_START;
    memory_card_state_i[63] = 0;
    memory_card_state_i[7] = memory_card_state_i[49];
}

/* There is a save of this game on the card: waits for an error, an auto save, or the card to go. */
void save_card_state_good_save(void) {
    int flags = mode_freeze_flags;
    MemoryCardState *b;
    int nf;
    mode_freeze_flags = flags & ~CARD_FLAG_LOAD;
    b = (MemoryCardState *)memory_card_state;
    nf = mode_freeze_flags & ~CARD_FLAG_SAVE;
    mode_freeze_flags = nf;
    if (b->save_requests == 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (flags & CARD_FLAG_SAVE_FAILED) {
        mode_freeze_state = CARD_MENU_SAVE_FAILED;
        mode_freeze_flags = (nf ^ CARD_FLAG_SAVE_FAILED) | CARD_FLAG_MESSAGE;
        return;
    }
    if (flags & CARD_FLAG_LOAD_FAILED) {
        mode_freeze_state = CARD_MENU_LOAD_FAILED;
        mode_freeze_flags = (nf ^ CARD_FLAG_LOAD_FAILED) | CARD_FLAG_MESSAGE;
        return;
    }
    if (b->card[0].result != 0) {
        b->save_requests = 0;
        mode_freeze_flags = nf | CARD_FLAG_REMOVED;
        mode_freeze_state = CARD_MENU_REMOVED;
        return;
    }
    if (flags & CARD_FLAG_AUTO_SAVE) {
        mode_freeze_flags = nf ^ CARD_FLAG_AUTO_SAVE;
        mode_freeze_state = CARD_MENU_AUTO_SAVING;
    }
}

/* The card with the save is gone: waits until the player closes the message, then starts again. */
void save_card_state_warning(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    char *base = (char *)&b->card[0].request;
    int idx = b->cur;
    int *slot = (int *)(base + idx * sizeof(McCard));
    if (*slot == 2) {
        *slot = 0;
    }
    if ((mode_freeze_flags ^ CARD_FLAG_REMOVED) & CARD_FLAG_REMOVED) {
        mode_freeze_state = CARD_MENU_START;
    }
}

/* Forgets the saves of the last card and goes on to check the card. */
void CardMenu_State03ClearSlots(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    char *base = (char *)&b->card[0].request;
    int idx = b->cur;
    int *slot;
    b->job = -1;
    b->job_card = -1;
    b->card[0].slots[0].level = -1;
    b->card[0].slots[1].level = -1;
    b->card[0].slots[2].level = -1;
    b->card[0].slots[3].level = -1;
    b->card[0].slots[4].level = -1;
    slot = (int *)(base + idx * sizeof(McCard));
    if (*slot == 2) {
        *slot = 0;
    }
    mode_freeze_state = CARD_MENU_CHECK_CARD;
}

/* Waits for the answer of the card: formatted or not. */
void CardMenu_State04AdvanceOnStatus(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    int v;
    mode_freeze_flags &= ~CARD_FLAG_NO;
    if (b->card[0].type != 2) {
        return;
    }
    v = b->card[0].result;
    if (v == 0) {
        mode_freeze_state = CARD_MENU_FORMATTED;
    } else if (v == -1) {
        b->card[0].result = 0;
        mode_freeze_state = CARD_MENU_FORMATTED;
    } else if (v == -2) {
        mode_freeze_state = CARD_MENU_UNFORMATTED;
    }
}

/* The card is not formatted: asks to format it when the player wants to save. */
void save_card_state_unformatted(void) {
    if (memory_card_status != -2) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (mode_freeze_flags & CARD_FLAG_SAVE) {
        mode_freeze_state = CARD_MENU_ASK_FORMAT;
    }
}

extern int boot_level_active MACRO_ADDR;

/* Asks to format the card. No goes back (or to the start of the game), yes formats it. */
void save_card_state_prompt_format(void) {
    int flags;
    if (memory_card_status != -2) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    flags = mode_freeze_flags;
    if (flags & CARD_FLAG_NO) {
        mode_freeze_flags = flags ^ CARD_FLAG_NO;
        if (boot_level_active != 0) {
            mode_freeze_state = CARD_MENU_BEGIN_UNFORMATTED;
            return;
        }
        mode_freeze_state = CARD_MENU_UNFORMATTED;
        return;
    }
    if (flags & CARD_FLAG_FORMAT) {
        mode_freeze_flags = flags ^ CARD_FLAG_FORMAT;
        mode_freeze_state = CARD_MENU_START_FORMAT;
    }
}

/* Gives the order to format the card. */
void save_card_state_format_pending(void) {
    MemoryCardState *s = (MemoryCardState *)memory_card_state;
    s->card[0].result = 0;
    if (s->job < 0) {
        s->job_card = 0;
        s->job = CARD_DO_FORMAT;
    }
    mode_freeze_state = CARD_MENU_FORMATTING;
}

/* Waits for the format. It can fail. */
void save_card_state_formatting(void) {
    MemoryCardState *s = (MemoryCardState *)memory_card_state;
    if (s->state == 2 && s->job < 0) {
        if (s->error != 0) {
            mode_freeze_state = CARD_MENU_FORMAT_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE;
            return;
        }
        mode_freeze_state = CARD_MENU_START_CREATE;
    }
}

/* The card is formatted: looks for a save when the player wants to save or load. */
void save_card_state_formatted(void) {
    if (memory_card_status != 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (mode_freeze_flags & (CARD_FLAG_SAVE | CARD_FLAG_LOAD)) {
        mode_freeze_state = CARD_MENU_LOOK_FOR_SAVE;
    }
}

/* Gives the order to look for a save file, once the card is free. */
void save_card_state_check_save(void) {
    MemoryCardState *s = (MemoryCardState *)memory_card_state;
    if (s->state == 2 && s->job < 0) {
        s->job = CARD_DO_LOOK_FOR_SAVES;
        s->job_card = 0;
        mode_freeze_state = CARD_MENU_LOOKING;
    }
}

extern char memory_card_state[];

/* Waits for the search: there is a save, there is none, or there is not even room for one (350 KB). */
void CardMenu_State11MarkSlotChoose(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    int v;
    if (b->state >= 3 || b->job >= 0) {
        char *base = (char *)&b->card[0].request;
        int idx = b->cur;
        int *slot = (int *)(base + idx * sizeof(McCard));
        if (*slot == 1) {
            *slot = 2;
        }
    }
    b = (MemoryCardState *)memory_card_state;
    if (b->card[0].result < -1 || b->error != 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    v = b->card[0].x14;
    if (v == -2) {
        if (b->card[0].free + b->card[0].used_blocks < 350) {
            mode_freeze_state = CARD_MENU_FULL;
        } else {
            mode_freeze_state = CARD_MENU_NO_SAVE;
        }
        return;
    }
    if (v >= -1) {
        mode_freeze_state = CARD_MENU_HAS_SAVE;
    }
}

/* There is no save on the card: asks to make one when the player wants to save. */
void save_card_state_no_save(void) {
    if (memory_card_status != 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (mode_freeze_flags & CARD_FLAG_SAVE) {
        mode_freeze_state = CARD_MENU_ASK_CREATE;
    }
}

/* Asks to make a save file. No goes back (or to the start of the game), yes makes it. */
void save_card_state_prompt_create_save(void) {
    int flags;
    if (memory_card_status != 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    flags = mode_freeze_flags;
    if (flags & CARD_FLAG_NO) {
        mode_freeze_flags = flags ^ CARD_FLAG_NO;
        if (boot_level_active != 0) {
            mode_freeze_state = CARD_MENU_BEGIN_NO_SAVE;
            return;
        }
        mode_freeze_state = CARD_MENU_NO_SAVE;
        return;
    }
    if (flags & CARD_FLAG_CREATE) {
        mode_freeze_flags = flags ^ CARD_FLAG_CREATE;
        mode_freeze_state = CARD_MENU_START_CREATE;
    }
}

/* Gives the order to make the save file, once the card is free. */
void save_card_state_create_save_pending(void) {
    MemoryCardState *s = (MemoryCardState *)memory_card_state;
    if (s->state == 2 && s->job < 0) {
        s->job = CARD_DO_CREATE_SAVE;
        s->job_card = 0;
        mode_freeze_state = CARD_MENU_CREATING;
    }
}

/* Waits for the new save file, and then looks at it. It can fail. */
void save_card_state_creating_save(void) {
    MemoryCardState *s = (MemoryCardState *)memory_card_state;
    if (s->state == 2 && s->job < 0) {
        if (s->error != 0) {
            mode_freeze_state = CARD_MENU_CREATE_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE;
            return;
        }
        s->job = CARD_DO_LOOK_FOR_SAVES;
        s->xC8 = 0;
        s->card[0].x14 = 0;
        s->job_card = 0;
        mode_freeze_state = CARD_MENU_HAS_SAVE;
    }
}

/* There is a save file on the card: waits until it is known to be of this game, or for something to go wrong. */
void CardMenu_State16NextState(void) {
    int flags;
    MemoryCardState *b;
    if (mode_freeze_flags & CARD_FLAG_LOAD) {
        mode_freeze_flags &= ~CARD_FLAG_LOAD;
    }
    if (mode_freeze_flags & CARD_FLAG_SAVE) {
        mode_freeze_flags &= ~CARD_FLAG_SAVE;
    }
    flags = mode_freeze_flags;
    if (flags & CARD_FLAG_SAVE_FAILED) {
        mode_freeze_state = CARD_MENU_SAVE_FAILED;
        mode_freeze_flags = (flags ^ CARD_FLAG_SAVE_FAILED) | CARD_FLAG_MESSAGE;
        return;
    }
    if (flags & CARD_FLAG_LOAD_FAILED) {
        mode_freeze_state = CARD_MENU_LOAD_FAILED;
        mode_freeze_flags = (flags ^ CARD_FLAG_LOAD_FAILED) | CARD_FLAG_MESSAGE;
        return;
    }
    b = (MemoryCardState *)memory_card_state;
    if (b->card[0].result != 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (b->save_requests != 0) {
        mode_freeze_state = CARD_MENU_READY;
    }
}

/* The format failed: waits until the player closes the message, then starts again. */
void save_card_state_format_failed(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    char *base = (char *)&b->card[0].request;
    int idx = b->cur;
    int *slot = (int *)(base + idx * sizeof(McCard));
    if (*slot == 2) {
        *slot = 0;
    }
    if (!(mode_freeze_flags & CARD_FLAG_MESSAGE)) {
        mode_freeze_state = CARD_MENU_START;
    }
}

/* The new save file failed: waits until the player closes the message, then starts again. */
void save_card_state_create_failed(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    char *base = (char *)&b->card[0].request;
    int idx = b->cur;
    int *slot = (int *)(base + idx * sizeof(McCard));
    if (*slot == 2) {
        *slot = 0;
    }
    if (!(mode_freeze_flags & CARD_FLAG_MESSAGE)) {
        mode_freeze_state = CARD_MENU_START;
    }
}

/* The card is full: starts again when there is another card. */
void save_card_state_no_room(void) {
    if (memory_card_status != 0) {
        mode_freeze_state = CARD_MENU_START;
    }
}

/* The load failed: waits until the player closes the message, then starts again. */
void save_card_state_load_failed(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    char *base = (char *)&b->card[0].request;
    int idx = b->cur;
    int *slot = (int *)(base + idx * sizeof(McCard));
    if (*slot == 2) {
        *slot = 0;
    }
    if (!(mode_freeze_flags & CARD_FLAG_MESSAGE)) {
        mode_freeze_state = CARD_MENU_START;
    }
}

/* The save failed: waits until the player closes the message, then starts again. */
void save_card_state_save_failed(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    char *base = (char *)&b->card[0].request;
    int idx = b->cur;
    int *slot = (int *)(base + idx * sizeof(McCard));
    if (*slot == 2) {
        *slot = 0;
    }
    if (!(mode_freeze_flags & CARD_FLAG_MESSAGE)) {
        mode_freeze_state = CARD_MENU_START;
    }
}

/* Waits for the auto save. It can fail. */
void CardMenu_State22StartOrFinish(void) {
    MemoryCardState *b = (MemoryCardState *)memory_card_state;
    if (b->state < 3 && b->job < 0) {
        if (b->error != 0) {
            b->save_requests = 0;
            mode_freeze_state = CARD_MENU_SAVE_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE | CARD_FLAG_AUTO_SAVE_FAILED;
            return;
        }
        mode_freeze_state = CARD_MENU_READY;
    }
}

/* The start of the game with a card that is not formatted: waits until the player goes on without saving. */
void save_card_state_prompt_begin_unformatted(void) {
    int flags;
    if (memory_card_status != -2) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    flags = mode_freeze_flags;
    if (flags & CARD_FLAG_NO) {
        mode_freeze_flags = flags ^ CARD_FLAG_NO;
        mode_freeze_state = CARD_MENU_UNFORMATTED;
    }
}

/* The start of the game with a card that has no save: waits until the player goes on without saving. */
void save_card_state_prompt_begin_no_save(void) {
    int flags;
    if (memory_card_status != 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    flags = mode_freeze_flags;
    if (flags & CARD_FLAG_NO) {
        mode_freeze_flags = flags ^ CARD_FLAG_NO;
        mode_freeze_state = CARD_MENU_NO_SAVE;
    }
}
