/*
 * The missions: which ones a planet has, which the player knows of, which are done, and what to do next. Also the
 * icons that show them on the map (update_map_icons).
 *
 * Nothing here is stored. A mission is a row of data with two conditions, "known if" and "done if" (enum
 * MissionCondition), and each is asked again when the map opens. A mission with more than one step has a function
 * that says at which step the player is; those are the small functions in the middle. See docs/game/gameplay.md.
 *
 * missionfunc.cpp in the original source; text 0x20C7A0-0x20D348. Name and boundary from the NTSC split of this
 * game, mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "enums/text_id.h"
#include "structs/hero.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "game/render/draw.h"
#include "game/ui/menu.h"
#include "structs/map.h"
#include "structs/mission.h"
#include "structs/moby.h"
#include "structs/font_window.h"
#include "enums/item_id.h"
#include "enums/level.h"

extern MapState level_map_selection;

extern int check_mission_condition(short type, int arg);
extern Mission *mission_lists_by_level[];
extern unsigned char level_visit_state[];
extern char mission_list_state[];

/* Looks at all missions of the level on the map screen: which are known, which are done, and which step they are at.
   Returns 1 when none is open, but 0 when the level has no missions. KEPT: `list` is a variable of each block. */
int update_mission_list(void) {
    Mission *mission;

    {
        MissionList *list = (MissionList *)mission_list_state;
        list->missions = mission_lists_by_level[level_map_selection.level];
        if (list->missions == 0) {
            return 0;
        }
        mission = list->missions;
    }
    while (mission->id != 0) {
        if ((mission->flags & MISSION_NEEDS_VISIT) && level_visit_state[level_map_selection.level] == 0) {
            mission->status = MISSION_IS_UNKNOWN;
        } else if (!check_mission_condition(mission->known_if, mission->known_arg)) {
            mission->status = MISSION_IS_UNKNOWN;
        } else if (!check_mission_condition(mission->done_if, mission->done_arg)) {
            mission->status = MISSION_IS_OPEN;
        } else {
            mission->status = MISSION_IS_DONE;
        }
        mission++;
    }
    {
        MissionList *list = (MissionList *)mission_list_state;
        for (mission = list->missions; mission->id != 0; mission++) {
            if (mission->get_step != 0) {
                mission->step = mission->get_step(mission->step_arg);
            }
        }
    }
    {
        MissionList *list = (MissionList *)mission_list_state;
        list->open_count = 0;
        for (mission = list->missions; mission->id != 0; mission++) {
            if (mission->status == MISSION_IS_OPEN && !(mission->flags & MISSION_HIDDEN)) {
                list->open_count += 1;
            }
        }
    }
    {
        MissionList *list = (MissionList *)mission_list_state;
        return list->open_count == 0;
    }
}

extern unsigned char level_available[];
extern unsigned char item_available_b[] __asm__("D_0013D5C8");
extern unsigned char items_acquired[];
extern MapPoint global_map_points_b[] __asm__("D_0013D6B8"); /* KEPT: global_map_points is an int here too */
extern unsigned char gSpecialItems[];
extern unsigned char gold_bolts_collected[][4];

/* Whether something is true (MissionCondition). */
int check_mission_condition(short type, int arg) {
    switch (type) {
        case MISSION_IF_ALWAYS:
            return 1;
        case MISSION_IF_LEVEL_OPEN:
            return level_available[arg] != 0;
        case MISSION_IF_HAS_ITEM:
            return item_available_b[arg] != 0;
        case MISSION_IF_GOT_ITEM:
            return items_acquired[arg] != 0;
        case MISSION_IF_POINT_CHANGED:
            if (arg < MAP_POINTS)
                return global_map_points_b[arg].state != 0;
            break;
        case MISSION_IF_POINT_DONE:
            if (arg < MAP_POINTS)
                return global_map_points_b[arg].state >= MAP_POINT_DONE;
            break;
        case MISSION_IF_SPECIAL_ITEM:
            return gSpecialItems[arg] != 0;
        case MISSION_IF_FUNCTION:
            return ((int (*)(void))arg)() != 0;
        case MISSION_IF_GOLD_BOLT:
            return gold_bolts_collected[arg >> 16][arg & 0xFFFF] != 0;
        case MISSION_IF_NEVER:
            break;
    }
    return 0;
}

extern Mission *current_mission_nodes;

/* Lists the missions to show: their texts go to `texts`, or with `want_steps` what to do now. done_mask has a bit for
   each that is done, and ALL_MISSIONS_DONE. map_points gets the point of the map for each. Returns how many there
   are. KEPT: texts is indexed with count. */
int collect_mission_ids(int *texts, int *done_mask, int *map_points, int want_steps) {
    Mission *mission = current_mission_nodes;
    int count = 0;
    int all_done = 1;

    *texts = 0;
    if (done_mask != 0) {
        *done_mask = 0;
    }
    if (map_points != 0) {
        *map_points = -1;
    }
    if (mission == 0) {
        return 0;
    }
    while (mission->id != 0) {
        unsigned short flags = mission->flags;
        short status = mission->status;

        if (status != MISSION_IS_DONE && !(flags & MISSION_HIDDEN)) {
            all_done = 0;
        }
        if (!(flags & MISSION_HIDDEN) && status != MISSION_IS_UNKNOWN &&
            !((flags & MISSION_HIDE_WHEN_DONE) && status == MISSION_IS_DONE)) {
            texts[count] = mission->id;
            if (want_steps != 0) {
                texts[count] =
                    (mission->status == MISSION_IS_DONE) ? TEXT_MISSION_COMPLETED : mission->texts[mission->step];
            }
            if (done_mask != 0 && mission->status == MISSION_IS_DONE) {
                *done_mask |= 1 << count;
            }
            if (map_points != 0) {
                *map_points++ = mission->first_map_point + mission->step;
            }
            count++;
        }
        mission++;
    }
    if (done_mask != 0 && all_done != 0) {
        *done_mask |= ALL_MISSIONS_DONE;
    }
    return count;
}

__asm__(".section .text\n\tnop\n");

extern int map_point_24_state NOT_SDA;
extern unsigned char special_item_kerwan_place_reached NOT_SDA;

/* Whether point 24 was reached and the hero was in the place on Kerwan that special item 24 stands for. */
int MissionCond_KerwanPlace(void) {
    if (map_point_24_state != 0 && special_item_kerwan_place_reached != 0)
        return 1;
    return 0;
}

extern int fred_place_state NOT_SDA;

/* Whether point 47 was reached, and on Blarg Station both the lift and the warship (special items 32 and 33). */
int MissionCond_BlargEscape(void) {
    if (fred_place_state != 0 && gSpecialItems[32] != 0 && gSpecialItems[33] != 0)
        return 1;
    return 0;
}

extern unsigned char gHaveHeliPack NOT_SDA;
extern int global_map_points NOT_SDA;

/* Whether points 63 and 64 were reached. */
int MissionCond_Points63And64(void) {
    MapPoint *points = (MapPoint *)&global_map_points;
    if (points[64].state != 0 && points[63].state != 0)
        return 1;
    return 0;
}

extern int map_point_66_state NOT_SDA;
extern unsigned char special_item_pokitaru_was_in_sewers NOT_SDA;

/* Whether point 66 was reached and the hero was in the sewers of Pokitaru (special item 85). */
int MissionCond_PokitaruSewers(void) {
    if (map_point_66_state != 0 && special_item_pokitaru_was_in_sewers != 0)
        return 1;
    return 0;
}

extern int map_point_70_state NOT_SDA;
extern unsigned char special_item_got_raritanium NOT_SDA;

/* Whether point 70 was reached and the miner on Hoven has given the Raritanium (special item 97). */
int MissionCond_HovenRaritanium(void) {
    if (map_point_70_state != 0 && special_item_got_raritanium != 0)
        return 1;
    return 0;
}

extern int map_point_87_state NOT_SDA;
extern unsigned char items_acquired_from_21 NOT_SDA;

/* Whether point 87 was reached and the hero has got the Morph-o-Ray: items_acquired_from_21 is items_acquired[21]. */
int MissionCond_Point87AndMorphORay(void) {
    if (map_point_87_state != 0 && items_acquired_from_21 != 0)
        return 1;
    return 0;
}

extern int item_available NOT_SDA;

/* Whether the hero has the Hologuise and the Map-O-Matic. */
int MissionCond_HologuiseAndMapOMatic(void) {
    unsigned char *items = (unsigned char *)&item_available;
    if (items[ITEM_MAP_O_MATIC] != 0 && items[ITEM_HOLOGUISE] != 0)
        return 1;
    return 0;
}

/* Whether the hero has an item. */
int is_item_available(int item) {
    unsigned char *items = (unsigned char *)&item_available;
    return items[item] != 0;
}

/* The step of a mission with points 20, 24 and 22, and the Heli-Pack between the last two. */
int get_map_point_mission_status(void) {
    if (global_map_points_b[20].state != 0 && global_map_points_b[24].state == 0) {
        return 1;
    }
    if (global_map_points_b[24].state != 0 && gHaveHeliPack != 0 && global_map_points_b[22].state == 0) {
        return 2;
    }
    return 0;
}

extern unsigned char blarg_lift_reached NOT_SDA;

/* The step of a mission on Blarg Station: 0 before point 47, then 1, and 2 when the lift was reached. */
int MissionCond_BlargLiftStep(void) {
    if (fred_place_state != 0) {
        return blarg_lift_reached ? 2 : 1;
    }
    return 0;
}

extern unsigned char gemlik_available NOT_SDA;

/* Whether the miner on Hoven has given the Raritanium (special item 97) and the hero can go to Gemlik. */
int MissionCond_RaritaniumAndGemlik(void) {
    if (special_item_got_raritanium != 0 && gemlik_available != 0)
        return 1;
    return 0;
}

extern unsigned char gHaveMorphORay NOT_SDA;

/* The step of the mission for the Morph-o-Ray: 2 with it, else 1 once point 87 was reached. */
int get_morph_o_ray_status(void) {
    if (gHaveMorphORay != 0)
        return 2;
    return map_point_87_state != 0;
}

extern unsigned char gHaveHologuise NOT_SDA;

/* Whether the hero has the Hologuise. */
int has_hologuise(void) {
    return gHaveHologuise != 0;
}

/* The step of the mission for the Hologuise: 2 with it, else 1 with the Map-O-Matic. */
int Mission_GetHologuiseOrMapStatus(void) {
    unsigned char *items = (unsigned char *)&item_available;
    if (items[ITEM_HOLOGUISE] != 0)
        return 2;
    return items[ITEM_MAP_O_MATIC] != 0;
}

extern struct Hero g_hero;
extern s32 g_current_level_index MACRO_ADDR;
extern MapIcon *map_icon_lists[];
extern s32 map_pan_x[] __asm__("D_001A02F4"); /* level_map_selection.pan_x */
extern s32 map_use_alt_level_layout MACRO_ADDR;
extern Moby *map_point_mobys[];
extern s32 map_icon_flags_table[];
extern MissionList mission_list __asm__("D_001A2F90");

#define LABEL_COLOR 0x80FFA888L
#define LABEL_BORDER 4

/* Puts the icons on the map of a level. Eight icons have fixed places; the others are at a moby of this level, or at a
   point of another one. An icon with a mission shows while that is open. Its label gets as narrow as it can be without
   one more line. With center_on_hero the map moves to the hero.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/ui/map/update_map_icons.c, update_map_icons. */
void update_map_icons(s32 level, s32 center_on_hero) {
    char text[128];
    f32 map_x;
    f32 map_y;
    MapIcon *icon;
    s32 i;

    if (level < LEVEL_COUNT && level_visit_state[level] != 0) {
        level_map_selection.icons = map_icon_lists[level];
    } else {
        level_map_selection.icons = 0;
    }

    if (g_hero.motion.pos.f[2] != 0.0f && level == g_current_level_index && center_on_hero) {
        world_to_map_coords(&map_x, &map_y, map_use_alt_level_layout ? level + OTHER_MAP : level,
                            g_hero.motion.pos.f[0], g_hero.motion.pos.f[1]);
        level_map_selection.pan_x[level] = (s32)(map_x * 4096.0f) << 16;
        level_map_selection.pan_y[level] = (s32)(map_y * 4096.0f) << 16;
    } else {
        /* BUG: this never runs, as the address is not 0. It was to put the map in the middle. */
        s32 *p = map_pan_x;
        if (p == 0) {
            p[level] = PAN_WHOLE_MAP / 2;
            p[level + MAP_COUNT] = PAN_WHOLE_MAP / 2;
        }
    }

    if (level_map_selection.icons == 0) {
        return;
    }

    if (!(level_map_selection.icons->flags & MAP_ICON_END)) {
        i = 0;
        do {
            icon = &level_map_selection.icons[i];
            if (icon->id == -1) {
                icon->x = 0.234375f;
                icon->y = 0.30078125f;
            } else if (icon->id == -2) {
                icon->x = 0.5390625f;
                icon->y = 0.365234375f;
            } else if (icon->id == -3) {
                icon->x = 0.58203125f;
                icon->y = 0.6875f;
            } else if (icon->id == -4) {
                icon->x = 0.720703125f;
                icon->y = 0.728515625f;
            } else if (icon->id == -5) {
                icon->x = 0.384765625f;
                icon->y = 0.396484375f;
            } else if (icon->id == -7) {
                icon->x = 0.8671875f;
                icon->y = 0.23046875f;
            } else if (icon->id == -8) {
                icon->x = 0.48046875f;
                icon->y = 0.5703125f;
            } else if (icon->id == -9) {
                icon->x = 0.625f;
                icon->y = 0.72265625f;
            } else {
                if (level == g_current_level_index) {
                    if (map_point_mobys[icon->id] != 0) {
                        world_to_map_coords(&icon->x, &icon->y, level, map_point_mobys[icon->id]->pos.x,
                                            map_point_mobys[icon->id]->pos.y);
                        level_map_selection.icons[i].angle = map_point_mobys[icon->id]->rot.z;
                    }
                } else {
                    world_to_map_coords(&icon->x, &icon->y, level, global_map_points_b[icon->id].x,
                                        global_map_points_b[icon->id].y);
                    level_map_selection.icons[i].angle = global_map_points_b[icon->id].angle;
                }
            }
            i++;
        } while (!(level_map_selection.icons[i].flags & MAP_ICON_END));
    }

    for (i = 0; !(level_map_selection.icons[i].flags & MAP_ICON_END); i++) {
        icon = &level_map_selection.icons[i];
        icon->flags &= ~MAP_ICON_LABEL;
        icon->active = 0;
        if (icon->link == -1) {
            icon->active = 1;
        } else {
            icon->active = mission_list.missions[icon->link].status == MISSION_IS_OPEN;
        }
        if ((icon->flags & MAP_ICON_SHAPE_C) && (map_icon_flags_table[icon->id * 4] ^ 1) & 1) {
            icon->active = 0;
        }
        if (level_map_selection.icons[i].label_text_id != 0) {
            s32 is_too_narrow = 0;
            s16 height;

            level_map_selection.icons[i].flags |= MAP_ICON_LABEL;
            FormatMenuItemText(i, text);
            {
                FontWindow window = {0,  icon->label_height, 0, icon->label_width, LABEL_BORDER, LABEL_BORDER, 0, 0,
                                     15, FONT_WINDOW_MEASURE};
                font_print_window_small(&window, LABEL_COLOR, text, -1);
                icon->label_height = window.text_height + 2 * LABEL_BORDER;
                height = window.text_height;
                do {
                    window.right -= LABEL_BORDER;
                    font_print_window_small(&window, LABEL_COLOR, text, -1);
                    if (window.text_height != height) {
                        is_too_narrow = 1;
                    }
                } while (!is_too_narrow);
                icon->label_width = window.right + LABEL_BORDER;
            }
        }
    }
}

__asm__(".section .text\n\tnop\n\tnop\n");
