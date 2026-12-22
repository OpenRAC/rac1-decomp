/*
 * What comes out of a crate or an enemy, and SetDeathBits: a moby is gone for good, and its bolts come out. Starts at
 * 0x00251A78. The first half of it is not C: the matrix and the animation of the mobys, the grid of cells that
 * collision tests look in, and the light of the zone a moby is in. Many mobys call SetDeathBits when they die;
 * spawn_randomized_bolt_drop is in moby_path_and_manipulators.c.
 */
#include "common.h"
#include "enums/item_id.h"
#include "structs/checkpoint.h"
#include "structs/records.h"
#include "structs/moby.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/bolt_source.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "data/shared_levels.h"
#include "game/moby/mobyutil.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "game/system/stub.h"
#include "overlays/shared/moby_drops_and_death.h"
extern int level_moby_killed[][64];

ASM_FUNC("asm/overlays", func_L00_00251A78);
ASM_FUNC("asm/overlays", func_L00_00251B58);
INCLUDE_ASM("asm/overlays", func_L00_00251D18);
ASM_FUNC("asm/overlays", func_L00_00251E30);
INCLUDE_ASM("asm/overlays", func_L00_00251F38);
ASM_FUNC("asm/overlays", func_L00_00252018);
INCLUDE_ASM("asm/overlays", func_L00_00252CEC);
ASM_FUNC("asm/overlays", func_L00_00252D20);
ASM_FUNC("asm/overlays", func_L00_002535C8);
ASM_FUNC("asm/overlays", func_L00_002539C8);
INCLUDE_ASM("asm/overlays", func_L00_00254130);
ASM_FUNC("asm/overlays", func_L00_00254218);
ASM_FUNC("asm/overlays", func_L00_00254A70);
ASM_FUNC("asm/overlays", func_L00_00255B90);
ASM_FUNC("asm/overlays", func_L00_002569F8);
ASM_FUNC("asm/overlays", func_L00_00257848);
ASM_FUNC("asm/overlays", func_L00_00257E18);
INCLUDE_ASM("asm/overlays", func_L00_00257EBC);
ASM_FUNC("asm/overlays", func_L00_00257F4C);
INCLUDE_ASM("asm/overlays", func_L00_00257FB4);
INCLUDE_ASM("asm/overlays", func_L00_0025804C);
ASM_FUNC("asm/overlays", func_L00_0025805C);

#define VENDOR_PLACES 12 /* in vendor_stock; the list may end before with 255 */
#define VENDOR_ITEM 0x3F /* the number of the item in a place */

extern VendorItemPrice item_price_table[];
extern unsigned char vendor_stock[] MACRO_ADDR;
extern unsigned char item_available[];
extern int weapon_ammo_counts[];

/* Whose ammo comes out of a moby. *item is what it was placed with; that stays when it is above 0 and the moby was not
   killed before. Else it is one of the weapons that the vendor has and the hero owns: first one that is not full, then
   any that takes ammo, and the Bomb Glove for a hero who has none. Returns how many: 1, or 2 one time in five. */
int ChooseDropItem(struct Moby *m, int *item) {
    extern short g_current_level_index;
    int not_full = 0;
    int owned = 0;
    int with_ammo = 0;
    int i;
    int place;
    unsigned int id;

    if (*item <= 0 ||
        (m != 0 &&
         ((*(int *)((char *)&level_moby_killed + ((short)m->save_id >> 5) * 4 + *(int *)&g_current_level_index * 256) >>
           (m->save_id & 31)) &
          1))) {
        {
            for (place = 0; place < VENDOR_PLACES && vendor_stock[place] != 255; place++) {
                id = vendor_stock[place] & VENDOR_ITEM;
                if (item_available[id]) {
                    VendorItemPrice *entry = &item_price_table[id];
                    owned++;
                    if (entry->max_ammo != 0) {
                        with_ammo++;
                    }
                    not_full += weapon_ammo_counts[id] < entry->max_ammo;
                }
            }
        }
        i = -1;
        if (not_full != 0) {
            place = random_integer_below(not_full);
            if (place >= 0) {
                i = -1;
                while (1) {
                    ++i;
                    id = vendor_stock[i] & VENDOR_ITEM;
                    if (item_available[id]) {
                        VendorItemPrice *entry = &item_price_table[id];
                        place -= weapon_ammo_counts[id] < entry->max_ammo;
                    }
                    if (place < 0) {
                        break;
                    }
                }
            }
            *item = vendor_stock[i] & VENDOR_ITEM;
        } else if (owned != 0) {
            {
                place = random_integer_below(with_ammo);
                if (place >= 0) {
                    i = -1;
                    while (1) {
                        i++;
                        id = vendor_stock[i] & VENDOR_ITEM;
                        if (item_available[id]) {
                            VendorItemPrice *entry = &item_price_table[id];
                            if (entry->max_ammo != 0) {
                                place--;
                            }
                        }
                        if (place < 0) {
                            break;
                        }
                    }
                }
                *item = vendor_stock[i] & VENDOR_ITEM;
            }
        } else {
            *item = ITEM_BOMB_GLOVE;
        }
    }
    {
        int roll = random_integer_below(5);
        int two = 2;
        int one = 1;
        return roll == 0 ? two : one;
    }
}

/* KEPT: short and MACRO_ADDR select how each function addresses this global. */
extern int g_current_level_index MACRO_ADDR;
extern int free_moby_slot_count MACRO_ADDR;
extern int level_moby_killed[][64];
extern unsigned char saved_mission_state[][16];
extern BoltSource bolt_source_stats[][BOLT_SOURCES];

/* CheckpointState.mobys.killed. KEPT: with CheckpointState the code is different. */
typedef struct {
    unsigned char before[1108];
    unsigned char killed[1];
} KilledList;
extern KilledList current_level_state;
extern KilledList checkpoint_level_state;
extern unsigned char mission_state[];
extern unsigned char death_bits_moby_debug_format[];
extern unsigned char death_bits_bolt_amount_debug_format[];
extern Hero g_hero;

extern int truncate_float_to_s32(float);

/* The flags of spawn_randomized_bolt_drop. */
#define BOLTS_DROP 1
#define BOLTS_FLY 2
#define BOLTS_MOVE_ALONG 4
#define BOLTS_FEW 8
#define BOLTS_CURVE 16

/* A moby is gone, and the game remembers it: in the save file, for this visit, and for the checkpoint when it has no
   mission or that was done in the saved game only. Then its bolts come out, a quarter more or less. What was not yet
   taken out of it counts when that is more than half. The bolts fly to the hero on a hoverboard (Hero.quick_drops),
   in a long jump close by, and when there is little room for mobys. `flags` are DROP_*; `counted` goes on to the
   bolts. Nothing happens for a moby without a save_id, or with 254 in bolt_source.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_00250df8.c, FUN_L00_00257470. */
void SetDeathBits(Moby *m, int flags, int counted) {
    float bolts;
    int level;
    int mission;
    int left;
    int drop_flags;
    int spread;
    int free_slots;

    bolts = m->bolts;
    STUB_printf(death_bits_moby_debug_format, m->oclass, (short)m->save_id, m->bolts, m->full_bolts);
    if (m->bolt_source == 254) {
        return;
    }
    if ((short)m->save_id < 0) {
        return;
    }
    level = g_current_level_index;
    level_moby_killed[level][(short)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
    session_moby_killed[(short)m->save_id >> 5] |= 1 << (m->save_id & 0x1F);
    current_level_state.killed[(short)m->save_id] = m->mission + 2;
    mission = m->mission;
    {
        unsigned int number = mission & 0xFF;
        if (mission == 255 ||
            (mission_state[number] != MISSION_DONE && saved_mission_state[level][number] == MISSION_DONE)) {
            checkpoint_level_state.killed[(short)m->save_id] = mission + 2;
        }
    }
    if ((signed char)m->bolt_source >= 0) {
        int all = m->full_bolts;
        left = all - (s16)bolt_source_stats[g_current_level_index][m->bolt_source].bolts;
        {
            int more = (all + 1) / 2 < left ? left : 0;
            if (more) {
                bolts = more;
            }
        }
        if (bolts < 1.0f) {
            bolts = 1.0f;
        }
        STUB_printf(death_bits_bolt_amount_debug_format, truncate_float_to_s32(bolts));
    }
    drop_flags = BOLTS_DROP;
    if (flags & DROP_MOVES_ALONG) {
        drop_flags = BOLTS_DROP | BOLTS_MOVE_ALONG;
    }
    if (g_hero.quick_drops || (flags & DROP_FLIES)) {
        drop_flags |= BOLTS_FLY;
    }
    if (g_hero.state.current == HERO_STATE_PACK_LONG_JUMP && fast_vec_dist(&g_hero.motion, &m->pos) < 4.0f) {
        drop_flags |= BOLTS_FLY;
    }
    free_slots = free_moby_slot_count;
    if (flags & DROP_CURVES) {
        drop_flags |= BOLTS_CURVE;
    }
    if (free_slots < 100 || (flags & DROP_FEW)) {
        drop_flags |= BOLTS_FEW;
    }
    if (free_moby_slot_count < 50) {
        drop_flags |= BOLTS_FLY;
    }
    if (bolts < 0.0f) {
        bolts = 0.0f;
    }
    if (bolts > 0.0f) {
        spread = 0;
        if (bolts >= 8.0f) {
            spread = truncate_float_to_s32(bolts * 0.25f);
        } else if (bolts >= 2.0f) {
            spread = 1;
        }
        {
            int least = truncate_float_to_s32(bolts);
            int most = least + spread;
            least -= spread;
            spawn_randomized_bolt_drop(m, least, most, drop_flags, counted);
        }
    }
}
