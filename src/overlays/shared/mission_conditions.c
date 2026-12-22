/* What the missions ask that is more than one thing: copies of functions of src/game/gameplay/missionfunc.c for
   the level programs, where the missions are explained. C code does not call them; the rows of the lists of
   missions have their addresses. At the end one function that counts free mobys. Starts at 0x0024EEF0 (was
   missionfunc_0024EEF0.c). */
#include "common.h"
#include "enums/item_id.h"
#include "enums/special_item.h"
#include "enums/text_id.h"
#include "structs/map.h"
#include "structs/mission.h"
#include "structs/moby.h"
#include "include_asm.h"

extern Mission *mission_node_list;

/* Lists the missions to show: a copy of collect_mission_ids. The texts go to `texts`, or with `want_steps` what to
   do now. done_mask has a bit for each that is done, and ALL_MISSIONS_DONE. map_points gets the point of the map
   for each. Returns how many there are. */
int CollectMissionNodes(int *texts, int *done_mask, int *map_points, int want_steps) {
    Mission *mission = mission_node_list;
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

/* The rest of that function, which the split of the program counts as one of its own. */
INCLUDE_ASM("asm/overlays", func_L00_0024EF28);

extern int fred_place_state NOT_SDA; /* the state of point 47: Fred on Blarg Station */
extern unsigned char gSpecialItems[];

/* Whether point 47 (a row of level_object_states) was reached, and on Blarg Station both the lift and the warship. */
int mission_cond_blarg_escape(void) {
    if (fred_place_state != 0) {
        if (gSpecialItems[SPECIAL_ITEM_BLARG_LIFT_REACHED] != 0 &&
            gSpecialItems[SPECIAL_ITEM_BLARG_WARSHIP_REACHED] != 0) {
            return 1;
        }
    }
    return 0;
}

extern MapPoint level_object_states[];
extern unsigned char item_available[];

/* The step of a mission: 1 from point 20 to 24, 2 with the Heli-Pack from point 24 to 22, else 0, also at the end. */
int GetMapPointMissionStatus(void) {
    if (level_object_states[20].state && !level_object_states[24].state)
        return 1;
    if (level_object_states[24].state && item_available[ITEM_HELI_PACK] && !level_object_states[22].state)
        return 2;
    return 0;
}

/* The rest of that function, from its second test on. */
INCLUDE_ASM("asm/overlays", func_L00_0024F198);

extern u8 menu_item_enabled_20 NOT_SDA; /* gSpecialItems[SPECIAL_ITEM_BLARG_LIFT_REACHED] */

/* The step of a mission on Blarg Station: 0 before point 47, then 1, and 2 when the lift was reached. */
int mission_cond_obj2f_variant(void) {
    if (fred_place_state == 0)
        return 0;
    if (menu_item_enabled_20 == 0)
        return 1;
    return 2;
}

extern u8 gHaveMorphORay NOT_SDA;
extern int race_gates_87_status NOT_SDA; /* the state of point 87 */

/* The step of the mission for the Morph-o-Ray: 2 with it, else 1 once point 87 was reached. */
int GetMorphORayStatus(void) {
    if (gHaveMorphORay)
        return 2;
    return race_gates_87_status != 0;
}

/* The step of the mission for the Hologuise: 2 with it, else 1 with the Map-O-Matic. */
int mission_get_hologuise_or_map_status(void) {
    if (item_available[ITEM_HOLOGUISE])
        return 2;
    return item_available[ITEM_MAP_O_MATIC] != 0;
}

/* KEPT: addresses as bytes, for the same code. */
extern u8 *level_mobys_end MACRO_ADDR;
extern u8 *moby_array_last MACRO_ADDR;
extern u32 level_frame_counter MACRO_ADDR;
extern s32 free_moby_slot_count MACRO_ADDR;

/* Counts how many mobys can still be made, among those that are not the level's own: the free ones that may be used
   again, and everything behind the end of the list. What makes many mobys looks at the number first.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_map_0024e7a8.c, FUN_L00_0024e7a8. */
void count_free_mobys(void) {
    u8 *moby;
    s32 past_end = 0;
    free_moby_slot_count = 0;
    for (moby = level_mobys_end; moby < moby_array_last; moby += sizeof(Moby)) {
        if ((((Moby *)moby)->state >= MOBY_FREE && level_frame_counter >= ((Moby *)moby)->spawn_frame) || past_end) {
            free_moby_slot_count++;
            if (((Moby *)moby)->state == MOBY_LIST_END)
                past_end = 1;
        }
    }
}
