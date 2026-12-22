/*
 * Two parts of the menu that have little to do with each other.
 *
 * First the map: which points the hero can uncover from where they stand (the map_filter functions, one group per
 * level), how what was seen is packed into the save, and the texts and markers on the map. The map screen itself is
 * in map.c.
 *
 * Then the memory card, as the player sees it: a state machine that checks the card, asks to format it or to make a
 * save, and shows what went wrong (Menu_RunStateHandler). The reading and writing is in system/memcard.c. See
 * docs/game/ui.md.
 *
 * menu.cpp in the original source; text 0x2071A8-0x209A60. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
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
#include "enums/level.h"

extern MapState level_map_selection;

/* On which side of one fixed line is this point of the map? Returns what point_is_clockwise returns. */
int is_point_left_of_fixed_line(int x1, int y1) {
    return point_is_clockwise(x1, y1, 211, 219, 297, 249);
}

extern unsigned char special_item_novalis_crank_1_done NOT_SDA;

/* Map filter: shown once the first bolt crank of Novalis (52) is done (special item 12). */
int map_filter_l01_1(void) {
    return special_item_novalis_crank_1_done != 0;
}

extern unsigned char special_item_novalis_crank_2_done NOT_SDA;

/* Map filter: shown once the second bolt crank of Novalis (53) is done (special item 13). */
int map_filter_l01_2(void) {
    return special_item_novalis_crank_2_done != 0;
}

extern unsigned char special_item_aridia_rocks_gone NOT_SDA;

/* Map filter: shown once the rocks of Aridia are gone (special item 21). */
int map_filter_l02_0(void) {
    return special_item_aridia_rocks_gone != 0;
}

extern Hero g_hero;

/* Map filters: is this point of the map (px, py) explored by a hero who stands at x, y, z? They tell apart parts of a
   level that lie over each other on the map. This one: in the upper part out of the water at a height of 39.5 to 42.5,
   or in the lower part above 87 when they do not slide. */
int map_filter_l01_3(int px, int py, float x, float y, float z) {
    Hero *hero = &g_hero;
    int sliding = hero->state.control_mode == HERO_MODE_SLIDE;
    int in_water = hero->state.control_mode == HERO_MODE_SWIM || hero->state.control_mode == HERO_MODE_WATER_SURFACE ||
                   hero->in_water == 1;

    if (py < 200 && z >= 39.5f && z <= 42.5f && !in_water) {
        return 1;
    }
    if (py >= 200 && z >= 87.0f && !sliding) {
        return 1;
    }
    return 0;
}

extern int hero_control_mode_early __asm__("D_001414DC") NOT_SDA;
extern unsigned char special_item_novalis_cave_open NOT_SDA;

/* Map filter: on the left half once the cave is open (special item 14), or on the right half at a height of 58 to 86
   when they do not slide. */
int map_filter_l01_4(int px, int py, float x, float y, float z) {
    int sliding = hero_control_mode_early == HERO_MODE_SLIDE;

    if (px < 256) {
        if (special_item_novalis_cave_open != 0) {
            return 1;
        }
    } else if (z >= 58.0f && z <= 86.0f && !sliding) {
        return 1;
    }
    return 0;
}

/* Map filter: on the left half in the water, or on the right half above 95. */
int map_filter_l01_5(int px, int py, float x, float y, float z) {
    if (px < 256) {
        struct Hero *hero = &g_hero;
        return hero->state.control_mode == HERO_MODE_SWIM || hero->state.control_mode == HERO_MODE_WATER_SURFACE ||
               hero->in_water == 1;
    }
    return (z >= 95.0f) ? 1 : 0;
}

extern int map_filter_l03_0_closed SDATA(map_filter_l03_0_closed);

/* Map filter: shown while a number is 0 that nothing found sets. */
int map_filter_l03_0(void) {
    return map_filter_l03_0_closed == 0;
}

extern unsigned char special_item_eudora_lock_1_open NOT_SDA;

/* Map filter: shown once the first lock of Eudora is open (special item 28). */
int map_filter_l04_0(void) {
    return special_item_eudora_lock_1_open != 0;
}

extern unsigned char special_item_eudora_lock_2_open NOT_SDA;

/* Map filter: shown once the second lock of Eudora is open (special item 29). */
int map_filter_l04_1(void) {
    return special_item_eudora_lock_2_open != 0;
}

extern unsigned char special_item_eudora_crank_1_done NOT_SDA;

/* Map filter: shown once the first bolt crank of Eudora is done (special item 30). */
int map_filter_l04_2(void) {
    return special_item_eudora_crank_1_done != 0;
}

extern unsigned char special_item_eudora_crank_2_done NOT_SDA;

/* Map filter: shown once the second bolt crank of Eudora is done (special item 31). */
int map_filter_l04_3(void) {
    return special_item_eudora_crank_2_done != 0;
}

extern unsigned char special_item_blarg_trespasser_used NOT_SDA;

/* Map filter: shown once the Trespasser was used on Blarg Station (special item 37). */
int map_filter_l06_0(void) {
    return special_item_blarg_trespasser_used != 0;
}

typedef u32 u128 __attribute__((mode(TI), aligned(16)));
extern s32 map_filter_flag_2[];
union MapPlace {
    u128 q;
    f32 f[4];
};
extern s32 point_is_clockwise(s32, s32, s32, s32, s32, s32);
extern f32 vec_distance_xy_r(union MapPlace *, union MapPlace *) __asm__("func_001F9D48");
/* The flags in the filters of Umbris and Quartu are MapState.filter_flags, which the level sets.
   Map filter: three areas with lines as their sides: one from height 43.9 up; one while they are within 7 of a fixed
   place, and a part of it also while flag 2 is set; and one in the water.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/fun_00206bd8.c, passes_projected_region_callback_0. */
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
        union MapPlace position;
        union MapPlace centre;

        position.q = 0;
        centre.q = 0;
        position.f[0] = x;
        position.f[1] = y;
        centre.f[0] = 337.5f;
        centre.f[1] = 250.0f;
        if (vec_distance_xy_r(&position, &centre) <= 7.0f) {
            return 1;
        }
        if (point_is_clockwise(px, py, 322, 298, 371, 252) && map_filter_flag_2[0]) {
            return 1;
        }
        return 0;
    } else {
        in_water = 0;
        if ((u32)(g_hero.state.control_mode - HERO_MODE_SWIM) < 2 || g_hero.in_water == 1) {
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

extern int map_filter_flag_0 NOT_SDA;

/* Map filter: the lower area while flag 0 is set and from height 47.7 up, or an area in the water. */
int map_filter_l07_1(int px, int py, float x, float y, float z) {
    Hero *hero = &g_hero;
    int in_water = hero->state.control_mode == HERO_MODE_SWIM || hero->state.control_mode == HERO_MODE_WATER_SURFACE ||
                   hero->in_water == 1;

    if (point_is_clockwise(px, py, 147, 360, 386, 360) != 0 && py >= 309 && map_filter_flag_0 != 0 && z >= 47.7f) {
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

/* Map filter: the upper area inside four lines, or the lower one where point_is_clockwise is true for a line of each
   of three pairs. */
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

/* Padding: the next function starts at a multiple of 8. */
__asm__(".section .text\n\tnop\n");

extern int map_filter_flag_5 NOT_SDA;

/* Map filter: the upper part out of the water while flag 5 is set, or the lower part at a height of 51.5 to 54. */
int map_filter_l07_3(int px, int py, float x, float y, float z) {
    if (py < 187) {
        Hero *hero = &g_hero;
        int in_water = hero->state.control_mode == HERO_MODE_SWIM ||
                       hero->state.control_mode == HERO_MODE_WATER_SURFACE || hero->in_water == 1;

        if (!in_water && map_filter_flag_5 != 0) {
            return 1;
        }
        return 0;
    }
    if (z >= 51.5f && z <= 54.0f && point_is_clockwise(px, py, 266, 229, 292, 249) != 0) {
        return 1;
    }
    return 0;
}

extern int map_filter_flag_3 NOT_SDA;

/* Map filter: two areas, while flag 3 is set. */
int map_filter_l07_4(int px, int py, float x, float y, float z) {
    int a = point_is_clockwise(px, py, 153, 237, 352, 279);
    int b = point_is_clockwise(px, py, 270, 247, 317, 281);
    int r = 0;

    if (map_filter_flag_3 != 0) {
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

extern int map_filter_flag_6 NOT_SDA;
extern int map_filter_flag_4 NOT_SDA;

/* Map filter: the upper part at a height of 73.5 to 80 while flag 6 is set, the lower part at 51.5 to 54 while flag
   4 is set. */
int map_filter_l07_5(int px, int py, float x, float y, float z) {
    if (py < 157) {
        if (z < 73.5f || z > 80.0f || map_filter_flag_6 == 0) {
            return 0;
        }
        return 1;
    } else {
        if (z < 51.5f || z > 54.0f || map_filter_flag_4 == 0) {
            return 0;
        }
        return 1;
    }
}

extern int map_filter_flag_1 NOT_SDA;
extern int point_is_clockwise(int, int, int, int, int, int);

/* Map filter: the lowest part from height 47.7 up while flag 1 is set; above it in the water, but not in one area. */
int map_filter_l07_6(int px, int py, float x, float y, float z) {
    Hero *hero = &g_hero;
    int in_water = hero->state.control_mode == HERO_MODE_SWIM || hero->state.control_mode == HERO_MODE_WATER_SURFACE ||
                   hero->in_water == 1;
    int result;

    if (py >= 261) {
        if (map_filter_flag_1 == 0) {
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
                   hero->in_water == 1;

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

extern unsigned char special_item_batalia_pad_door_open NOT_SDA;
extern int hero_control_mode NOT_SDA;

/* Map filter: the lower part while they grind on a rail, the upper part once the door with the Trespasser pad is open
   (special item 53). */
int map_filter_l08_0(int px, int py, float x, float y, float z) {
    if (py >= 257) {
        return hero_control_mode == HERO_MODE_GRIND;
    }
    return special_item_batalia_pad_door_open != 0;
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

extern unsigned char special_item_batalia_gate_0_open NOT_SDA;
extern unsigned char special_item_batalia_gate_1_open NOT_SDA;
extern unsigned char special_item_batalia_gate_2_open NOT_SDA;
extern unsigned char special_item_gaspar_barrier_0_broken NOT_SDA;
extern unsigned char special_item_gaspar_barrier_1_broken NOT_SDA;
extern unsigned char special_item_gaspar_barrier_2_broken NOT_SDA;

/* Map filter: shown once gate 0 of Batalia is open (special item 48). */
int map_filter_l08_5(void) {
    return special_item_batalia_gate_0_open != 0;
}

/* Map filter: shown once gate 1 of Batalia is open (special item 49). */
int map_filter_l08_6(void) {
    return special_item_batalia_gate_1_open != 0;
}

/* Map filter: shown once gate 2 of Batalia is open (special item 50). */
int map_filter_l08_7(void) {
    return special_item_batalia_gate_2_open != 0;
}

/* Map filter: shown once barrier 0 of Gaspar is broken (special item 67). */
int map_filter_l09_0(void) {
    return special_item_gaspar_barrier_0_broken != 0;
}

/* Map filter: shown once barrier 1 of Gaspar is broken (special item 68). */
int map_filter_l09_1(void) {
    return special_item_gaspar_barrier_1_broken != 0;
}

/* Map filter: shown once barrier 2 of Gaspar is broken (special item 69). */
int map_filter_l09_2(void) {
    return special_item_gaspar_barrier_2_broken != 0;
}

extern unsigned char special_item_orxon_gate_open NOT_SDA;
/* Map filter: the right part once the gate is open (special item 80), the left part from height 58.5 up. */
int map_filter_l10_0(int px, int py, float x, float y, float z) {
    if (px >= 190)
        return special_item_orxon_gate_open != 0;
    return (z >= 58.5f) ? 1 : 0;
}

extern unsigned char special_item_orxon_door_0_opened NOT_SDA;
extern unsigned char special_item_orxon_door_1_opened NOT_SDA;
extern unsigned char special_item_orxon_door_2_opened NOT_SDA;
extern unsigned char special_item_orxon_door_3_opened NOT_SDA;
extern unsigned char special_item_81 NOT_SDA;

/* Map filter: shown once door 0 of Orxon was opened (special item 76; no door is known to have that number). */
int map_filter_l10_1(void) {
    return special_item_orxon_door_0_opened != 0;
}

/* Map filter: shown once door 1 of Orxon was opened (special item 77). */
int map_filter_l10_2(void) {
    return special_item_orxon_door_1_opened != 0;
}

/* Map filter: shown once door 2 of Orxon was opened (special item 78). */
int map_filter_l10_3(void) {
    return special_item_orxon_door_2_opened != 0;
}

/* Map filter: shown once door 3 of Orxon was opened (special item 79). */
int map_filter_l10_4(void) {
    return special_item_orxon_door_3_opened != 0;
}

/* Map filter: shown once special item 81 is set; what it is, is not known. */
int map_filter_l10_5(void) {
    return special_item_81 != 0;
}

extern unsigned char special_item_pokitaru_bridge_built NOT_SDA;

/* Map filter: the left part at 232 to 235 once the bridge is built (special item 86), else height at most 180. */
int map_filter_l11_0(int px, int py, float x, float y, float z) {
    if (px < 221) {
        return z >= 232.0f && z <= 235.0f && special_item_pokitaru_bridge_built != 0;
    }
    return (z <= 180.0f) ? 1 : 0;
}

extern unsigned char special_item_pokitaru_sewer_door_0_open NOT_SDA;

/* Map filter: height at least 242 on the left part, else height at most 180 once sewer door 0 is open (special item
   87). */
int map_filter_l11_1(int px, int py, float x, float y, float z) {
    if (px < 221) {
        return (z >= 242.0f) ? 1 : 0;
    }
    return z <= 180.0f && special_item_pokitaru_sewer_door_0_open != 0;
}

extern unsigned char special_item_pokitaru_sewer_door_1_open NOT_SDA;

/* Map filter: height band 238-241 on the left part, else height at most 180 once sewer door 1 is open (special item
   88). */
int map_filter_l11_2(int px, int py, float x, float y, float z) {
    if (px < 221) {
        return (z >= 238.0f && z <= 241.0f) ? 1 : 0;
    }
    return z <= 180.0f && special_item_pokitaru_sewer_door_1_open != 0;
}

extern unsigned char special_item_pokitaru_curved_door_open NOT_SDA;

/* Map filter: the left part in the water from height 200 up, the right part at 233 to 235 once the curved door is
   open (special item 90). */
int map_filter_l11_3(int px, int py, float x, float y, float z) {
    struct Hero *hero = &g_hero;
    int in_water = hero->state.control_mode == HERO_MODE_SWIM || hero->state.control_mode == HERO_MODE_WATER_SURFACE ||
                   hero->in_water == 1;

    if (px < 351) {
        return (z >= 200.0f) ? in_water : 0;
    }
    return z >= 233.0f && z <= 235.0f && special_item_pokitaru_curved_door_open != 0;
}

extern unsigned char special_item_pokitaru_curved_gate_open NOT_SDA;

/* Map filter: height band 228-230 on the left part, else band 233-235 once the curved gate is open (special item
   91). */
int map_filter_l11_4(int px, int py, float x, float y, float z) {
    if (px < 351) {
        return (z >= 228.0f && z <= 230.0f) ? 1 : 0;
    }
    return z >= 233.0f && z <= 235.0f && special_item_pokitaru_curved_gate_open != 0;
}

extern unsigned char special_item_pokitaru_sewer_door_2_open NOT_SDA;

/* Map filter: shown once sewer door 2 of Pokitaru is open (special item 89). */
int map_filter_l11_5(void) {
    return special_item_pokitaru_sewer_door_2_open != 0;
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

/* Map filter: within 35 points of one place, or everywhere while flag 0 is set. */
int map_filter_l15_0(int px, int py, float x, float y, float z) {
    if (map_filter_flag_0 == 0) {
        FVec4 p = {(float)px, (float)py};
        FVec4 c = {0};

        c[0] = 161.5f;
        c[1] = 249.0f;
        return vec_distance_xy(p, c) <= 35.0f ? 1 : 0;
    }
    return 1;
}

extern unsigned char special_item_kalebo3_room_0_beaten NOT_SDA;

/* Map filter: shown once the test dummies of room 0 are beaten (special item 114). */
int map_filter_l16_0(void) {
    return special_item_kalebo3_room_0_beaten != 0;
}

extern unsigned char special_item_kalebo3_room_1_beaten NOT_SDA;

/* Map filter: shown once the test dummies of room 1 are beaten (special item 115). */
int map_filter_l16_1(void) {
    return special_item_kalebo3_room_1_beaten != 0;
}

extern unsigned char special_item_kalebo3_room_2_beaten NOT_SDA;
extern unsigned char special_item_kalebo3_room_3_beaten NOT_SDA;
extern unsigned char special_item_veldin2_red_lock_down NOT_SDA;

/* Map filter: shown once the test dummies of room 2 are beaten (special item 116). */
int map_filter_l16_2(void) {
    return special_item_kalebo3_room_2_beaten != 0;
}

/* Map filter: shown once the test dummies of room 3 are beaten (special item 117). */
int map_filter_l16_3(void) {
    return special_item_kalebo3_room_3_beaten != 0;
}

/* Map filter: shown once a red lock of Veldin is slammed down (special item 127). */
int map_filter_l18_0(void) {
    return special_item_veldin2_red_lock_down != 0;
}

#define MAP_PAGE_SIZE 2048 /* of a level, in the save */
#define MAP_PAGE_PACKED 1 /* in its first byte; the rest of that byte is the first run of compress_map_coverage */

extern int max_coverage_save_result_by_level[];
extern void noop_memory_callback(void);

extern void downsample_map_coverage(void *dst);

extern int g_current_level_index MACRO_ADDR;

/* Writes what the hero has seen of this level into its page of the save (dst, MAP_PAGE_SIZE bytes), packed when it fits
   and else with less detail. Clears the page when there is nothing to keep.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
void save_map_coverage(int dst) {
    int n;

    noop_memory_callback();
    if (level_map_selection.has_map == 0) {
        FastMemSet((void *)dst, 0, MAP_PAGE_SIZE);
        return;
    }
    n = compress_map_coverage((void *)dst, MAP_PAGE_SIZE, level_map_selection.shown_mask, level_map_selection.hidden);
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
    if (*page & MAP_PAGE_PACKED) {
        decode_compressed_occlusion_map(bits, page, map_mask);
    } else {
        expand_map_coverage(bits, page);
    }
}

#define MAP_BITS_SIZE (512 * 512 / 8)
#define UNPACK_POINTS 0x2000 /* points that are unpacked at a time, a byte each */
#define UNPACK_SPILL 0x400 /* for the end of a run that goes past them */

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

    dst_end = (unsigned char *)dst + MAP_BITS_SIZE;
    end = (unsigned char *)(SCRATCHPAD + UNPACK_POINTS);
    span = (unsigned char *)spans;
    count = *ctrl >> 1;
    ctrl++;
    FastMemSet((void *)SCRATCHPAD, 0, UNPACK_POINTS + UNPACK_SPILL);
    bit = 1;
    cursor = (unsigned char *)SCRATCHPAD;
    for (;;) {
        next_dst = (unsigned char *)dst + UNPACK_POINTS / 8;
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
        FastMemCopy(dst, (void *)SCRATCHPAD, UNPACK_POINTS / 8);
        dst = next_dst;
        if (next_dst == dst_end) {
            return;
        }
        FastMemSet((void *)SCRATCHPAD, 0, UNPACK_POINTS);
        wrapped = cursor - UNPACK_POINTS;
        from = (unsigned char *)(SCRATCHPAD + UNPACK_POINTS);
        to = (unsigned char *)SCRATCHPAD;
        if (cursor > end) {
            do {
                *to++ = *from++;
            } while (from < cursor);
        }
        FastMemSet((void *)(SCRATCHPAD + UNPACK_POINTS), 0, UNPACK_SPILL);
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
        if (i & 0x1) {
            table[i] = 0xF;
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
        FastMemCopy(dst, rowbuf, sizeof(rowbuf));
        dst = (char *)dst + sizeof(rowbuf);
        FastMemCopy(dst, rowbuf, sizeof(rowbuf));
        dst = (char *)dst + sizeof(rowbuf);
        FastMemCopy(dst, rowbuf, sizeof(rowbuf));
        dst = (char *)dst + sizeof(rowbuf);
        FastMemCopy(dst, rowbuf, sizeof(rowbuf));
        dst = (char *)dst + sizeof(rowbuf);
    }
}

LINKER_REMNANT("asm/remnants/text", func_00208858);

/* Bit counts of the 16 nibbles. */

extern NibbleBits map_coverage_nibble_contribution_table;
extern unsigned char *map_coverage_buffer;

/* Saves what was seen with less detail: one bit for each 4x4 points, set when at least 8 of them are still hidden. The
   first byte gets the mark that says it is not packed. */
void downsample_map_coverage(void *buffer) {
    unsigned char *dst = buffer;
    int hidden[128];
    NibbleBits bits;
    unsigned char *src;
    unsigned char *out;
    int i, j, k, m;

    bits = map_coverage_nibble_contribution_table;
    src = map_coverage_buffer;
    out = dst;
    for (i = 0; i < 512; i++) {
        if ((i & 3) == 0) {
            FastMemSet(hidden, 0, sizeof(hidden));
        }
        for (j = 0; j < 128; j += 2) {
            unsigned int b = *src++;
            hidden[j] += bits.n[b & 0xF];
            hidden[j + 1] += bits.n[b >> 4];
        }
        if (i % 4 == 3) {
            for (k = 0; k < 128; k++) {
                if (hidden[k] < 8) {
                    hidden[k] = 0;
                } else {
                    hidden[k] = 1 << (k % 8);
                }
            }
            for (m = 0; m < 128; m += 8) {
                *out++ = hidden[m] | hidden[m + 1] | hidden[m + 2] | hidden[m + 3] | hidden[m + 4] | hidden[m + 5] |
                         hidden[m + 6] | hidden[m + 7];
            }
        }
    }
    dst[0] = (dst[0] & ~MAP_PAGE_PACKED & 0xFF) | 2;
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

/* Padding: the next function starts at a multiple of 16. */
__asm__(".section .text\n\tnop\n\tnop\n\tnop\n");

extern MapScale level_map_transforms[]; /* in points of a 512x512 map */

/* Turns a place in a level into a place on its map, 0 to 1. level -1 is the current one, and level + OTHER_MAP the
   other map of Blarg Station. */
void world_to_map_coords(float *map_x, float *map_y, int level, float x, float y) {
    int row;
    int other_map = 0;

    if (level >= OTHER_MAP) {
        level -= OTHER_MAP;
        other_map = 1;
    }

    row = level;
    if (row == -1) {
        row = g_current_level_index;
    }
    if (row < 0) {
        row = 0;
    }
    if (row >= LEVEL_COUNT) {
        row = 0;
    }

    if (row == LEVEL_BLARG && other_map) {
        *map_x = (level_map_transforms[LEVEL_BLARG].y_scale * y + 1053.0f) * (1.0f / 512.0f);
        *map_y = (740.0f - level_map_transforms[LEVEL_BLARG].x_scale * x) * (1.0f / 512.0f);
        return;
    }

    *map_x = (level_map_transforms[row].x_start + level_map_transforms[row].x_scale * x) * (1.0f / 512.0f);
    *map_y = (level_map_transforms[row].y_start + level_map_transforms[row].y_scale * y) * (1.0f / 512.0f);
}

LINKER_REMNANT("asm/remnants/text", func_00208D30);

extern int marker_half_size MACRO_ADDR;

extern HudState hud_state;

/* Draws the markers of the level inside this rectangle: squares, or icons that grow a little with the zoom. */
void draw_map_markers(int left, int top, int right, int bottom) {
    float map_x;
    float map_y;
    int markers_left = level_map_selection.marker_count;
    MapMarker *marker = level_map_selection.markers;

    while (markers_left-- != 0) {
        int x;
        int y;

        world_to_map_coords(&map_x, &map_y, g_current_level_index, marker->x, marker->y);
        x = left + (int)((float)(right - left) * map_x);
        y = top + (int)((float)(bottom - top) * map_y);
        if (x < -409 || y < -409 || x >= 8602 || y >= 7066) {
            marker++;
            continue;
        }
        if (marker->icon == -1) {
            append_screen_rect_packet(x - marker_half_size, y - marker_half_size, x + marker_half_size,
                                      y + marker_half_size, marker->frame, 1);
        } else {
            int icon_frame = GetIconFrame(marker->icon, marker->frame);
            MapState *map = &level_map_selection;
            HudState *hud = &hud_state;
            HudTexture *image = &hud->images[hud->frames[icon_frame].image];
            float scale = (2.0f * map->zoom[map->level] + 5.0f) / 13.0f;
            float width = scale * (float)(1 << (image->width_log2 + 4));

            draw_hud_sprite_subpixel(icon_frame, x - (int)(scale * (float)(1 << (image->width_log2 + 3))),
                                     y - (int)(scale * (float)(1 << (image->height_log2 + 3))), (int)width,
                                     (int)(scale * (float)(1 << (image->height_log2 + 4))), 128);
        }
        marker++;
    }
}

extern int level_object_index_boundaries[];
extern void *map_point_mobys[];
extern char global_map_points[];

/* Keeps the place and the angle of each object of this level, so the map can show them from another level. */
void copy_level_object_positions(void) {
    int i = g_current_level_index;
    if ((unsigned int)i < LEVEL_COUNT) {
        int start = level_object_index_boundaries[i];
        int end = level_object_index_boundaries[i + 1];
        if (start < end) {
            void **sbase = map_point_mobys;
            char *dbase = global_map_points;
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

/* On which side of the line from (x0, y0) to (x2, y2) is the point (x1, y1)? 1 when the cross product of the two
   ways from (x0, y0) is below 0. The map filters use it to split a map along slanted lines. For the match the order
   of the subtractions and the two returns have to stay. */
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
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    int old_state;

    if (card->error != 0 || card->card[0].result != 0) {
        memory_card_error_latch = 1;
    }
    old_state = mode_freeze_state;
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
    if (mode_freeze_state != old_state) {
        menu_state_frame_count = 0;
    }
}

extern char memory_card_state[];
/* From here on: the steps of the memory card menu. mode_freeze_state is the step (enum CardMenuState),
   mode_freeze_flags what the player or the card asks for (enum CardMenuFlags). Each function below is the handler
   of one step. */
extern int memory_card_status;

/* memory_card_state as whole numbers; the match needs this view of it. */
extern int memory_card_state_i[] __asm__("D_0013D390");
#define CARD_RESULT memory_card_state_i[7] /* card[0].result */
#define CARD_LAST_RESULT memory_card_state_i[49] /* result */
#define CARD_SAVE_REQUESTS memory_card_state_i[63]

/* Begins to look at the card, and turns saving off until the player saves or loads again. */
void save_card_state_init(void) {
    mode_freeze_state = CARD_MENU_START;
    CARD_SAVE_REQUESTS = 0;
    CARD_RESULT = CARD_LAST_RESULT;
}

/* The player has saved or loaded on this card: waits for an error, an auto save, or the card to go. */
void save_card_state_good_save(void) {
    int flags = mode_freeze_flags;
    MemoryCardState *card;
    int new_flags;
    mode_freeze_flags = flags & ~CARD_FLAG_LOAD;
    card = (MemoryCardState *)memory_card_state;
    new_flags = mode_freeze_flags & ~CARD_FLAG_SAVE;
    mode_freeze_flags = new_flags;
    if (card->save_requests == 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (flags & CARD_FLAG_SAVE_FAILED) {
        mode_freeze_state = CARD_MENU_SAVE_FAILED;
        mode_freeze_flags = (new_flags ^ CARD_FLAG_SAVE_FAILED) | CARD_FLAG_MESSAGE;
        return;
    }
    if (flags & CARD_FLAG_LOAD_FAILED) {
        mode_freeze_state = CARD_MENU_LOAD_FAILED;
        mode_freeze_flags = (new_flags ^ CARD_FLAG_LOAD_FAILED) | CARD_FLAG_MESSAGE;
        return;
    }
    if (card->card[0].result != 0) {
        card->save_requests = 0;
        mode_freeze_flags = new_flags | CARD_FLAG_REMOVED;
        mode_freeze_state = CARD_MENU_REMOVED;
        return;
    }
    if (flags & CARD_FLAG_AUTO_SAVE) {
        mode_freeze_flags = new_flags ^ CARD_FLAG_AUTO_SAVE;
        mode_freeze_state = CARD_MENU_AUTO_SAVING;
    }
}

/* The card with the save is gone: waits until the player closes the message, then starts again. */
void save_card_state_warning(void) {
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    char *requests = (char *)&card->card[0].request;
    int index = card->cur;
    int *request = (int *)(requests + index * sizeof(McCard));
    if (*request == CARD_REQUEST_CHANGED) {
        *request = CARD_REQUEST_NONE;
    }
    if ((mode_freeze_flags ^ CARD_FLAG_REMOVED) & CARD_FLAG_REMOVED) {
        mode_freeze_state = CARD_MENU_START;
    }
}

/* Forgets the saves of the last card and goes on to check the card. */
void CardMenu_State03ClearSlots(void) {
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    char *requests = (char *)&card->card[0].request;
    int index = card->cur;
    int *request;
    card->job = CARD_NO_JOB;
    card->job_card = -1;
    card->card[0].slots[0].level = -1;
    card->card[0].slots[1].level = -1;
    card->card[0].slots[2].level = -1;
    card->card[0].slots[3].level = -1;
    card->card[0].slots[4].level = -1;
    request = (int *)(requests + index * sizeof(McCard));
    if (*request == CARD_REQUEST_CHANGED) {
        *request = CARD_REQUEST_NONE;
    }
    mode_freeze_state = CARD_MENU_CHECK_CARD;
}

/* Waits for the answer of the card: formatted or not. */
void CardMenu_State04AdvanceOnStatus(void) {
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    int result;
    mode_freeze_flags &= ~CARD_FLAG_NO;
    if (card->card[0].type != CARD_TYPE_PS2) {
        return;
    }
    result = card->card[0].result;
    if (result == 0) {
        mode_freeze_state = CARD_MENU_FORMATTED;
    } else if (result == MC_NEW_CARD) {
        card->card[0].result = 0;
        mode_freeze_state = CARD_MENU_FORMATTED;
    } else if (result == MC_NO_FORMAT) {
        mode_freeze_state = CARD_MENU_UNFORMATTED;
    }
}

/* The card is not formatted: asks to format it when the player wants to save. */
void save_card_state_unformatted(void) {
    if (memory_card_status != MC_NO_FORMAT) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (mode_freeze_flags & CARD_FLAG_SAVE) {
        mode_freeze_state = CARD_MENU_ASK_FORMAT;
    }
}

extern int boot_level_active MACRO_ADDR;

/* Asks to format the card. No goes back to the page for a card without format (at the start of the game: to the one for
   then), yes formats it. */
void save_card_state_prompt_format(void) {
    int flags;
    if (memory_card_status != MC_NO_FORMAT) {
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
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    card->card[0].result = 0;
    if (card->job < 0) {
        card->job_card = 0;
        card->job = CARD_FORMAT;
    }
    mode_freeze_state = CARD_MENU_FORMATTING;
}

/* Waits for the format. It can fail. */
void save_card_state_formatting(void) {
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    if (card->state == CARD_IDLE && card->job < 0) {
        if (card->error != 0) {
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
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    if (card->state == CARD_IDLE && card->job < 0) {
        card->job = CARD_LOOK_FOR_SAVES;
        card->job_card = 0;
        mode_freeze_state = CARD_MENU_LOOKING;
    }
}

extern char memory_card_state[];

/* Waits for the search: there is a save, there is none, or there is not even room for one (350 KB). */
void card_menu_looking(void) {
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    int save;
    if (card->state > CARD_IDLE || card->job >= 0) {
        char *requests = (char *)&card->card[0].request;
        int index = card->cur;
        int *request = (int *)(requests + index * sizeof(McCard));
        if (*request == CARD_REQUEST_CHECK) {
            *request = CARD_REQUEST_CHANGED;
        }
    }
    card = (MemoryCardState *)memory_card_state;
    if (card->card[0].result < -1 || card->error != 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    save = card->card[0].save_index;
    if (save == CARD_NO_SAVES) {
        if (card->card[0].free + card->card[0].used_blocks < CARD_SAVE_KB) {
            mode_freeze_state = CARD_MENU_FULL;
        } else {
            mode_freeze_state = CARD_MENU_NO_SAVE;
        }
        return;
    }
    if (save >= CARD_SLOT_NONE) {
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

/* Asks to make a save file. No goes back to the page for a card without a save (at the start of the game: to the one
   for then), yes makes it. */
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
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    if (card->state == CARD_IDLE && card->job < 0) {
        card->job = CARD_CREATE_SAVE;
        card->job_card = 0;
        mode_freeze_state = CARD_MENU_CREATING;
    }
}

/* Waits for the new save file, and then looks at it. It can fail. */
void save_card_state_creating_save(void) {
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    if (card->state == CARD_IDLE && card->job < 0) {
        if (card->error != 0) {
            mode_freeze_state = CARD_MENU_CREATE_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE;
            return;
        }
        card->job = CARD_LOOK_FOR_SAVES;
        card->chosen_card = 0;
        card->card[0].save_index = 0;
        card->job_card = 0;
        mode_freeze_state = CARD_MENU_HAS_SAVE;
    }
}

/* There is a save file on the card: waits until the player has saved or loaded (save_requests), or for something to go
   wrong. */
void CardMenu_State16NextState(void) {
    int flags;
    MemoryCardState *card;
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
    card = (MemoryCardState *)memory_card_state;
    if (card->card[0].result != 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (card->save_requests != 0) {
        mode_freeze_state = CARD_MENU_READY;
    }
}

/* The format failed: waits until the player closes the message, then starts again. */
void save_card_state_format_failed(void) {
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    char *requests = (char *)&card->card[0].request;
    int index = card->cur;
    int *request = (int *)(requests + index * sizeof(McCard));
    if (*request == CARD_REQUEST_CHANGED) {
        *request = CARD_REQUEST_NONE;
    }
    if (!(mode_freeze_flags & CARD_FLAG_MESSAGE)) {
        mode_freeze_state = CARD_MENU_START;
    }
}

/* The new save file failed: waits until the player closes the message, then starts again. */
void save_card_state_create_failed(void) {
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    char *requests = (char *)&card->card[0].request;
    int index = card->cur;
    int *request = (int *)(requests + index * sizeof(McCard));
    if (*request == CARD_REQUEST_CHANGED) {
        *request = CARD_REQUEST_NONE;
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
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    char *requests = (char *)&card->card[0].request;
    int index = card->cur;
    int *request = (int *)(requests + index * sizeof(McCard));
    if (*request == CARD_REQUEST_CHANGED) {
        *request = CARD_REQUEST_NONE;
    }
    if (!(mode_freeze_flags & CARD_FLAG_MESSAGE)) {
        mode_freeze_state = CARD_MENU_START;
    }
}

/* The save failed: waits until the player closes the message, then starts again. */
void save_card_state_save_failed(void) {
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    char *requests = (char *)&card->card[0].request;
    int index = card->cur;
    int *request = (int *)(requests + index * sizeof(McCard));
    if (*request == CARD_REQUEST_CHANGED) {
        *request = CARD_REQUEST_NONE;
    }
    if (!(mode_freeze_flags & CARD_FLAG_MESSAGE)) {
        mode_freeze_state = CARD_MENU_START;
    }
}

/* Waits for the auto save. It can fail. */
void card_menu_auto_saving(void) {
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    if (card->state <= CARD_IDLE && card->job < 0) {
        if (card->error != 0) {
            card->save_requests = 0;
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
    if (memory_card_status != MC_NO_FORMAT) {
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
