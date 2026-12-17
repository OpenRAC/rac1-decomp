/* Shared code following menu: the tests that the level entries use to pick a map, the cache of unpacked map squares,
   and the steps of the memory card menu. Starts at 0x00249720 (was menu_00249720.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/map.h"
#include "structs/memcard.h"
#include "enums/card_menu.h"
#include "enums/level.h"
#include "game/ui/map.h"
#include "data/shared_levels.h"

/* The map filters of map_filter_callback_table: each says whether a map icon or area is to be used for a point of the
   map (px, py) at a place (x, y, z) in the level. map_filter_* in src/game/ui/menu.c are the same ones for the main
   program. The functions that end in _tail are the second half of the one above them: the level images have a symbol
   there. */

extern int hero_control_mode;
extern unsigned char menu_item_enabled_2 NOT_SDA;
extern unsigned char menu_item_enabled_41 NOT_SDA;
extern unsigned char menu_item_enabled_68 NOT_SDA;
extern unsigned char menu_item_enabled_74 NOT_SDA;
extern unsigned char menu_item_enabled_75[];
extern unsigned char menu_item_enabled_78[];
extern int map_menu_state_field_2d0;
extern int map_menu_state_field_2c8;
extern Hero g_hero;

/* 1 when FLAG is set. */
static inline unsigned char is_flag_set(unsigned char flag) {
    if (flag != 0)
        return 1;
    return 0;
}

/* Map filter: on the left half once flag 2 is set, or on the right half at a height of 58 to 86. */
int ovl_map_filter_l01_4(int px, int py, float x, float y, float z) {
    int in_mode_16 = hero_control_mode == 16;

    if (px < 256) {
        return is_flag_set(menu_item_enabled_2);
    }
    if (z >= 58.0f && z <= 86.0f) {
        if (in_mode_16 == 0)
            return 1;
    }
    return 0;
}

/* The end of ovl_map_filter_l01_4, which is where in_mode_16 is set. */
int ovl_map_filter_l01_4_tail(float x, float y, float z) {
    int in_mode_16;

    if (z >= 58.0f && z <= 86.0f) {
        if (in_mode_16 == 0) {
            return 1;
        }
    }
    return 0;
}

/* Map filter: on the left half in the water, or on the right half above 95. */
int ovl_map_filter_l01_5(int px, int py, float x, float y, float z) {
    int in_water;

    if (px < 256) {
        in_water = 0;
        if (g_hero.state.control_mode == HERO_MODE_SWIM || g_hero.state.control_mode == HERO_MODE_WATER_SURFACE ||
            g_hero.base_condition == 1) {
            in_water = 1;
        }
        return in_water;
    }
    return z >= 95.0f;
}

/* The end of ovl_map_filter_l01_5. */
int ovl_map_filter_l01_5_tail(float x, float y, float z) {
    return z >= 95.0f;
}

/* Map filter: two height bands, each with a word of the map state that has to be set. */
int ovl_map_filter_l07_5(int px, int py, float x, float y, float z) {
    if (py < 157) {
        if (z < 73.5f || 80.0f < z || map_menu_state_field_2d0 == 0)
            return 0;
        return 1;
    }
    if (z < 51.5f || 54.0f < z || map_menu_state_field_2c8 == 0)
        return 0;
    return 1;
}
INCLUDE_ASM("asm/overlays", func_L00_00249F40);

/* Map filter: on the lower half while the hero rides a rail, or on the upper half once flag 41 is set. */
int ovl_map_filter_l08_0(int px, int py) {
    if (py > 256)
        return hero_control_mode == HERO_MODE_GRIND;
    return menu_item_enabled_41 != 0;
}
INCLUDE_ASM("asm/overlays", func_L00_0024A12C);

/* Map filter: above 47.75 on the left part, else below 29. */
int ovl_map_filter_l08_1(int px, int py, float x, float y, float z) {
    if (px < 224)
        return z >= 47.75f;
    return z < 29.0f;
}

/* The end of ovl_map_filter_l08_1. */
int ovl_map_filter_l08_1_tail(float x, float y, float z) {
    return z < 29.0f;
}

/* Map filter: height band 44-45 on the left part, else above 37. */
int ovl_map_filter_l08_2(int px, int py, float x, float y, float z) {
    if (px < 224)
        return z >= 44.0f && z <= 45.0f;
    return z >= 37.0f;
}
INCLUDE_ASM("asm/overlays", func_L00_0024A1E4);

/* Map filter: height band 42-43 on the left part, else above 39. */
int test_selected_z_range(int px, int py, float x, float y, float z) {
    if (px < 224)
        return z >= 42.0f && z <= 43.0f;
    return z >= 39.0f;
}
INCLUDE_ASM("asm/overlays", func_L00_0024A25C);

/* Map filter: on the right part once flag 68 is set, else above 58.5. */
int ovl_map_filter_l10_0(int px, int py, float x, float y, float z) {
    if (px >= 190)
        return menu_item_enabled_68 != 0;
    return z >= 58.5f;
}

/* The end of ovl_map_filter_l10_0. */
int ovl_map_filter_l10_0_tail(float x, float y, float z) {
    return z >= 58.5f;
}

/* Map filter: height band 232-235 plus flag 74 on the left part, else up to 180. */
int ovl_map_filter_l11_0(int px, int py, float x, float y, float z) {
    if (px < 221)
        return z >= 232.0f && z <= 235.0f && menu_item_enabled_74 != 0;
    return z <= 180.0f;
}

/* The end of ovl_map_filter_l11_0. */
int ovl_map_filter_l11_0_tail(float x, float y, float z) {
    return z <= 180.0f;
}

/* Map filter: above 242 on the left part, else up to 180 plus flag 75. */
int ovl_map_filter_l11_1(int px, int py, float x, float y, float z) {
    if (px < 221)
        return z >= 242.0f;
    return z <= 180.0f && menu_item_enabled_75[0] != 0;
}

/* The end of ovl_map_filter_l11_1. */
int ovl_map_filter_l11_1_tail(float x, float y, float z) {
    return z <= 180.0f && menu_item_enabled_75[0] != 0;
}

/* Map filter: height band 238-241 on the left part, else up to 180 plus flag 76. */
int ovl_map_filter_l11_2(int px, int py, float x, float y, float z) {
    if (px < 221)
        return z >= 238.0f && z <= 241.0f;
    return z <= 180.0f && menu_item_enabled_75[1] != 0;
}
INCLUDE_ASM("asm/overlays", func_L00_0024A4DC);

/* Map filter: in the water above 200 on the left part, else height band 233-235 plus flag 78. */
int ovl_map_filter_l11_3(int px, int py, float x, float y, float z) {
    int in_water = 0;

    if (g_hero.state.control_mode == HERO_MODE_SWIM || g_hero.state.control_mode == HERO_MODE_WATER_SURFACE ||
        g_hero.base_condition == 1) {
        in_water = 1;
    }
    if (px < 351) {
        return z >= 200.0f ? in_water : 0;
    }
    return z >= 233.0f && z <= 235.0f && menu_item_enabled_78[0] != 0;
}

/* The end of ovl_map_filter_l11_3. */
int ovl_map_filter_l11_3_tail(float x, float y, float z) {
    return z >= 233.0f && z <= 235.0f && menu_item_enabled_78[0] != 0;
}

/* Map filter: height band 228-230 on the left part, else band 233-235 plus flag 79. */
int ovl_map_filter_l11_4(int px, int py, float x, float y, float z) {
    if (px < 351)
        return z >= 228.0f && z <= 230.0f;
    return z >= 233.0f && z <= 235.0f && menu_item_enabled_78[1] != 0;
}
INCLUDE_ASM("asm/overlays", func_L00_0024A60C);

/* A MapSquare, copied in one go. */
typedef unsigned int MapSquareQuad __attribute__((mode(TI), aligned(16)));

extern MapState map_menu_state;
extern int rendered_frame_count MACRO_ADDR;

/* Makes sure that square `cell` of the level's map is unpacked, and moves it to the front of the list. A new one
   takes the place of the one that was not used for the longest time. Returns 1 when it had to be unpacked. */
int ensure_menu_cache_entry(int cell) {
    int i;
    int oldest;
    int unpacked;
    int *entry;
    int *times;
    MapSquareQuad *first;
    MapSquareQuad *found;
    MapSquareQuad swap;

    if (!map_menu_state.has_map) {
        return 0;
    }
    unpacked = 0;
    oldest = 0;
    i = 0;
    if (map_menu_state.squares[0].cell != cell) {
        times = &map_menu_state.squares[0].last_used;
        entry = &map_menu_state.squares[0].cell;
        do {
            do {
                if (entry[1] < times[oldest * 4]) {
                    oldest = i;
                }
                ++i;
                entry += 4;
            } while (i < MAP_SQUARE_COUNT && *entry != cell);
        } while (0);
    }
    if (i == MAP_SQUARE_COUNT) {
        decode_map_rle_row(map_menu_state.squares[oldest].points, cell, map_menu_state.mask_codes,
                           map_menu_state.mask_ends);
        map_menu_state.squares[oldest].cell = cell;
        i = oldest;
        unpacked = 1;
    }
    if (i != 0) {
        first = (MapSquareQuad *)&map_menu_state.squares[0];
        found = first + i;
        swap = *found;
        unpacked++;
        unpacked--;
        *found = *first;
        *first = swap;
    }
    map_menu_state.squares[0].last_used = rendered_frame_count;
    return unpacked;
}

extern int g_current_level_index MACRO_ADDR;

/* Sets the id of dialogue entry `index` of this level. */
void store_current_level_table_value(int id, int index) {
    int level = g_current_level_index;
    if (level < LEVEL_COUNT) {
        index += dialogue_entry_level_starts[level];
        dialogue_entry_ids[index] = id;
    }
}

extern MapScale map_coefficients[];

/* Turns a place in a level into a place on its map, from 0 to 1. A level of -1 is the current one. With 100 added to
   it, Blarg gives the place on its second map, which is turned by 90 degrees. */
void map_world_to_uv(float *u, float *v, int level, float x, float y) {
    int second_map = 0;

    if (level >= 100) {
        level -= 100;
        second_map = 1;
    }
    if (level == -1) {
        level = g_current_level_index;
    }
    if (level < 0) {
        level = 0;
    }
    if (level >= LEVEL_COUNT) {
        level = 0;
    }
    if (level == LEVEL_BLARG && second_map) {
        *u = (map_coefficients[level].y_scale * y + 1053.0f) * (1.0f / 512);
        *v = (740.0f - map_coefficients[level].x_scale * x) * (1.0f / 512);
    } else {
        *u = (map_coefficients[level].x_start + map_coefficients[level].x_scale * x) * (1.0f / 512);
        *v = (map_coefficients[level].y_start + map_coefficients[level].y_scale * y) * (1.0f / 512);
    }
}
INCLUDE_ASM("asm/overlays", func_L00_0024B2A4);

/* The steps of the memory card menu: the level copies of save_card_state_* and CardMenu_State* in
   src/game/ui/menu.c. Each is the handler of one CardMenuState. */

extern MemoryCardState memory_card_state;
extern int memory_card_status; /* memory_card_state.card[0].result */
extern int mode_freeze_flags MACRO_ADDR;
extern int mode_freeze_state MACRO_ADDR;
extern int memcard_menu_alt_route MACRO_ADDR;

/* There is a save on the card: goes to the message when a save or a load failed, or when the card is gone. */
void AdvanceCardMenu(void) {
    int old = mode_freeze_flags;
    int not_load = old & ~CARD_FLAG_LOAD;
    int flags = not_load & ~CARD_FLAG_SAVE;

    mode_freeze_flags = flags;
    if (memory_card_state.save_requests == 0)
        mode_freeze_state = CARD_MENU_START;
    else if (old & CARD_FLAG_SAVE_FAILED) {
        mode_freeze_state = CARD_MENU_SAVE_FAILED;
        mode_freeze_flags = (flags ^ CARD_FLAG_SAVE_FAILED) | CARD_FLAG_MESSAGE;
    } else if (old & CARD_FLAG_LOAD_FAILED) {
        mode_freeze_state = CARD_MENU_LOAD_FAILED;
        mode_freeze_flags = (flags ^ CARD_FLAG_LOAD_FAILED) | CARD_FLAG_MESSAGE;
    } else if (memory_card_state.card[0].result != 0) {
        memory_card_state.save_requests = 0;
        mode_freeze_flags = flags | CARD_FLAG_REMOVED;
        mode_freeze_state = CARD_MENU_REMOVED;
    } else if (old & CARD_FLAG_AUTO_SAVE) {
        mode_freeze_flags = flags ^ CARD_FLAG_AUTO_SAVE;
        mode_freeze_state = CARD_MENU_AUTO_SAVING;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_0024B788);
INCLUDE_ASM("asm/overlays", func_L00_0024B7AC);

/* Looks at the card once the card code is ready: is it formatted or not? */
void CardMenu_AdvanceOnStatus(void) {
    mode_freeze_flags &= ~CARD_FLAG_NO;
    if (memory_card_state.card[0].type == 2) {
        int result = memory_card_state.card[0].result;
        if (result == 0)
            mode_freeze_state = CARD_MENU_FORMATTED;
        else if (result == -1) {
            memory_card_state.card[0].result = 0;
            mode_freeze_state = CARD_MENU_FORMATTED;
        } else if (result == -2)
            mode_freeze_state = CARD_MENU_UNFORMATTED;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_0024B8F0);
INCLUDE_ASM("asm/overlays", func_L00_0024B908);

/* The card is not formatted: asks to do it when the player wants to save. */
void CardMenu_AdvanceOnCardStatus(void) {
    /* The card status word at 0x13D3AC, reached the way the assembly names it (special_items_base + 0x57). Its
       neighbours in this file read the same word as memory_card_state.card[0].result; that spelling does not give
       retail's bytes here. Accepted as a last resort. */
    if (memory_card_status != -2) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (mode_freeze_flags & CARD_FLAG_SAVE) {
        mode_freeze_state = CARD_MENU_ASK_FORMAT;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_0024B940);

/* Asks to format the card. No goes back (or to the start of the game), yes formats it. */
void card_menu_advance_on_ready_flags(void) {
    int flags;
    if (memory_card_status != -2) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    flags = mode_freeze_flags;
    if (flags & CARD_FLAG_NO) {
        mode_freeze_flags = flags ^ CARD_FLAG_NO;
        if (memcard_menu_alt_route != 0) {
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
INCLUDE_ASM("asm/overlays", func_L00_0024B980);
INCLUDE_ASM("asm/overlays", func_L00_0024B9A8);
INCLUDE_ASM("asm/overlays", func_L00_0024B9B4);

/* Waits for the format, and then makes a save file. It can fail. */
void SetMenuStateFromCardStatus(void) {
    MemoryCardState *card = &memory_card_state;

    if (card->state == 2 && card->job < 0) {
        if (card->error != 0) {
            mode_freeze_state = CARD_MENU_FORMAT_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE;
        } else {
            mode_freeze_state = CARD_MENU_START_CREATE;
        }
    }
}
INCLUDE_ASM("asm/overlays", func_L00_0024BA60);

/* The card is formatted: looks for a save file when the player wants to save or load. */
void CardMenu_AdvanceOnSaveByte(void) {
    if (memory_card_state.card[0].result != 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (mode_freeze_flags & (CARD_FLAG_SAVE | CARD_FLAG_LOAD)) {
        mode_freeze_state = CARD_MENU_LOOK_FOR_SAVE;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_0024BA8C);

/* Waits for the search: there is a save, there is none, or there is not even room for one (350 KB). */
void MarkSelectedCardSlot(void) {
    MemoryCardState *card = &memory_card_state;

    if (card->state >= 3 || card->job >= 0) {
        int index = card->cur;
        char *requests = (char *)&card->card[0].request;
        int *request = (int *)(index * sizeof(McCard) + requests);
        if (*request == 1)
            *request = 2;
    }
    card = &memory_card_state;
    if (card->card[0].result < -1 || card->error) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (card->card[0].x14 == -2) {
        if (card->card[0].free + card->card[0].used_blocks < 350) {
            mode_freeze_state = CARD_MENU_FULL;
            return;
        }
        mode_freeze_state = CARD_MENU_NO_SAVE;
        return;
    }
    if (card->card[0].x14 >= -1)
        mode_freeze_state = CARD_MENU_HAS_SAVE;
}
INCLUDE_ASM("asm/overlays", func_L00_0024BB5C);
INCLUDE_ASM("asm/overlays", func_L00_0024BB90);
INCLUDE_ASM("asm/overlays", func_L00_0024BB98);

/* Asks to make a save file. No goes back (or to the start of the game), yes makes it. */
void CardMenu_AdvanceOnFlags(void) {
    int flags;

    if (memory_card_state.card[0].result != 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    flags = mode_freeze_flags;
    if (flags & CARD_FLAG_NO) {
        mode_freeze_flags = flags ^ CARD_FLAG_NO;
        if (memcard_menu_alt_route != 0) {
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
INCLUDE_ASM("asm/overlays", func_L00_0024BC04);

/* Goes back to the step without a save. */
void CardMenu_SetStateTwelve(void) {
    mode_freeze_state = CARD_MENU_NO_SAVE;
}
INCLUDE_ASM("asm/overlays", func_L00_0024BC38);

/* Waits for the new save file, and then looks at it. It can fail. */
void CardMenu_AdvanceOrAlternate(void) {
    MemoryCardState *card = &memory_card_state;

    if (card->state == 2 && card->job < 0) {
        if (card->error) {
            mode_freeze_state = CARD_MENU_CREATE_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE;
        } else {
            card->xC8 = 0;
            card->job = CARD_DO_LOOK_FOR_SAVES;
            card->card[0].x14 = 0;
            card->job_card = 0;
            mode_freeze_state = CARD_MENU_HAS_SAVE;
        }
    }
}
INCLUDE_ASM("asm/overlays", func_L00_0024BCF0);

/* There is a save file on the card: waits until it is known to be of this game, or for something to go wrong. */
void CardMenu_NextStateFromFlags(void) {
    if (mode_freeze_flags & CARD_FLAG_LOAD)
        mode_freeze_flags &= ~CARD_FLAG_LOAD;
    if (mode_freeze_flags & CARD_FLAG_SAVE)
        mode_freeze_flags &= ~CARD_FLAG_SAVE;
    if (mode_freeze_flags & CARD_FLAG_SAVE_FAILED) {
        mode_freeze_state = CARD_MENU_SAVE_FAILED;
        mode_freeze_flags = (mode_freeze_flags ^ CARD_FLAG_SAVE_FAILED) | CARD_FLAG_MESSAGE;
    } else if (mode_freeze_flags & CARD_FLAG_LOAD_FAILED) {
        mode_freeze_state = CARD_MENU_LOAD_FAILED;
        mode_freeze_flags = (mode_freeze_flags ^ CARD_FLAG_LOAD_FAILED) | CARD_FLAG_MESSAGE;
    } else if (memory_card_state.card[0].result != 0)
        mode_freeze_state = CARD_MENU_START;
    else if (memory_card_state.save_requests != 0)
        mode_freeze_state = CARD_MENU_READY;
}
INCLUDE_ASM("asm/overlays", func_L00_0024BD84);
INCLUDE_ASM("asm/overlays", func_L00_0024BDB8);

/* Waits for the automatic save. If it fails, there is a message, and the save is no longer known to be good. */
void CardMenu_NextStateOnCounters(void) {
    if (memory_card_state.state < 3 && memory_card_state.job < 0) {
        if (memory_card_state.error != 0) {
            memory_card_state.save_requests = 0;
            mode_freeze_state = CARD_MENU_SAVE_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE | CARD_FLAG_AUTO_SAVE_FAILED;
        } else {
            mode_freeze_state = CARD_MENU_READY;
        }
    }
}
