/* The level copies of functions of src/game/ui/menu.c, which says more about them. In this order:
   - the map filters: may the hero uncover this point of the map, from the height that they are at?
   - the unpacked squares of the map, and the way from a place in a level to a point of its map
   - the steps of the memory card menu
   docs/game/ui.md describes the map and the card menu. */
#include "common.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/map.h"
#include "structs/memcard.h"
#include "enums/card_menu.h"
#include "enums/level.h"
#include "game/ui/map.h"
#include "data/shared_levels.h"

/* The map filters of map_filter_callback_table, for MAP_FILTER_CALLBACK_0 to 7: _lNN_K is function K of level NN. Each
   says if the hero at (x, y, z) in the level can uncover the point (px, py) of the map. The map is 512 x 512 points,
   and one filter often serves two parts of it, so it first looks on which of them the point is.
   The functions that end in _tail are not functions of their own: each is the second half of the one above it, where
   the level images have a symbol. The INCLUDE_ASM pieces are such second halves too.

   special_item_... are rows of gSpecialItems, which says what the player has done in the levels: such a filter uncovers
   what lies behind a door, a gate or a bridge only once that is open or built. */

extern int hero_control_mode;
extern unsigned char special_item_novalis_cave_open NOT_SDA;
extern unsigned char special_item_batalia_pad_door_open NOT_SDA;
extern unsigned char special_item_orxon_gate_open NOT_SDA;
extern unsigned char special_item_pokitaru_bridge_built NOT_SDA;
extern unsigned char special_item_pokitaru_sewer_door_0_open[];
extern unsigned char special_item_pokitaru_curved_door_open[];
extern int map_menu_filter_flag_6; /* MapState.filter_flags[6] */
extern int map_menu_filter_flag_4; /* MapState.filter_flags[4] */
extern Hero g_hero;

/* 1 when FLAG is set. */
static inline unsigned char is_flag_set(unsigned char flag) {
    if (flag != 0)
        return 1;
    return 0;
}

/* Map filter: on the left half once the cave is open (special item 14), or on the right half at a height of 58 to
   86, but not while the hero slides. */
int ovl_map_filter_l01_4(int px, int py, float x, float y, float z) {
    int sliding = hero_control_mode == HERO_MODE_SLIDE;

    if (px < 256) {
        return is_flag_set(special_item_novalis_cave_open);
    }
    if (z >= 58.0f && z <= 86.0f) {
        if (sliding == 0)
            return 1;
    }
    return 0;
}

/* The end of ovl_map_filter_l01_4, which is where `sliding` is set. */
int ovl_map_filter_l01_4_tail(float x, float y, float z) {
    int sliding;

    if (z >= 58.0f && z <= 86.0f) {
        if (sliding == 0) {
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
            g_hero.in_water == 1) {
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

/* Map filter: the upper part at a height of 73.5 to 80 while flag 6 of the map state is set, the lower part at 51.5 to
   54 while flag 4 is set. */
int ovl_map_filter_l07_5(int px, int py, float x, float y, float z) {
    if (py < 157) {
        if (z < 73.5f || 80.0f < z || map_menu_filter_flag_6 == 0)
            return 0;
        return 1;
    }
    if (z < 51.5f || 54.0f < z || map_menu_filter_flag_4 == 0)
        return 0;
    return 1;
}
INCLUDE_ASM("asm/overlays", func_L00_00249F40);

/* Map filter: on the lower half while the hero rides a rail, or on the upper half once the door with
   the Trespasser pad is open (special item 53). */
int ovl_map_filter_l08_0(int px, int py) {
    if (py > 256)
        return hero_control_mode == HERO_MODE_GRIND;
    return special_item_batalia_pad_door_open != 0;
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
int ovl_map_filter_l08_3(int px, int py, float x, float y, float z) {
    if (px < 224)
        return z >= 42.0f && z <= 43.0f;
    return z >= 39.0f;
}
INCLUDE_ASM("asm/overlays", func_L00_0024A25C);

/* Map filter: on the right part once the gate is open (special item 80), else above 58.5. */
int ovl_map_filter_l10_0(int px, int py, float x, float y, float z) {
    if (px >= 190)
        return special_item_orxon_gate_open != 0;
    return z >= 58.5f;
}

/* The end of ovl_map_filter_l10_0. */
int ovl_map_filter_l10_0_tail(float x, float y, float z) {
    return z >= 58.5f;
}

/* Map filter: height band 232-235 on the left part once the bridge is built (special item 86), else up to 180. */
int ovl_map_filter_l11_0(int px, int py, float x, float y, float z) {
    if (px < 221)
        return z >= 232.0f && z <= 235.0f && special_item_pokitaru_bridge_built != 0;
    return z <= 180.0f;
}

/* The end of ovl_map_filter_l11_0. */
int ovl_map_filter_l11_0_tail(float x, float y, float z) {
    return z <= 180.0f;
}

/* Map filter: above 242 on the left part, else up to 180 once sewer door 0 is open (special item 87). */
int ovl_map_filter_l11_1(int px, int py, float x, float y, float z) {
    if (px < 221)
        return z >= 242.0f;
    return z <= 180.0f && special_item_pokitaru_sewer_door_0_open[0] != 0;
}

/* The end of ovl_map_filter_l11_1. */
int ovl_map_filter_l11_1_tail(float x, float y, float z) {
    return z <= 180.0f && special_item_pokitaru_sewer_door_0_open[0] != 0;
}

/* Map filter: height band 238-241 on the left part, else up to 180 once sewer door 1 is open (special item
   88). */
int ovl_map_filter_l11_2(int px, int py, float x, float y, float z) {
    if (px < 221)
        return z >= 238.0f && z <= 241.0f;
    return z <= 180.0f && special_item_pokitaru_sewer_door_0_open[1] != 0;
}
INCLUDE_ASM("asm/overlays", func_L00_0024A4DC);

/* Map filter: in the water above 200 on the left part, else height band 233-235 once the curved door is
   open (special item 90). */
int ovl_map_filter_l11_3(int px, int py, float x, float y, float z) {
    int in_water = 0;

    if (g_hero.state.control_mode == HERO_MODE_SWIM || g_hero.state.control_mode == HERO_MODE_WATER_SURFACE ||
        g_hero.in_water == 1) {
        in_water = 1;
    }
    if (px < 351) {
        return z >= 200.0f ? in_water : 0;
    }
    return z >= 233.0f && z <= 235.0f && special_item_pokitaru_curved_door_open[0] != 0;
}

/* The end of ovl_map_filter_l11_3. */
int ovl_map_filter_l11_3_tail(float x, float y, float z) {
    return z >= 233.0f && z <= 235.0f && special_item_pokitaru_curved_door_open[0] != 0;
}

/* Map filter: height band 228-230 on the left part, else band 233-235 once the curved gate is open (special item
   91). */
int ovl_map_filter_l11_4(int px, int py, float x, float y, float z) {
    if (px < 351)
        return z >= 228.0f && z <= 230.0f;
    return z >= 233.0f && z <= 235.0f && special_item_pokitaru_curved_door_open[1] != 0;
}
INCLUDE_ASM("asm/overlays", func_L00_0024A60C);

/* A MapSquare, copied in one go. */
typedef unsigned int MapSquareQuad __attribute__((mode(TI), aligned(16)));

extern MapState map_menu_state;
extern int rendered_frame_count MACRO_ADDR;

/* Makes sure that square `cell` of the level's map is unpacked, and moves it to the front of the list. A new one
   takes the place of the one that was not used for the longest time. Returns 1 when it had to be unpacked.
   KEPT: the double loop, the pointers that step by 4 words (one MapSquare), and unpacked++ and --; they keep the
   registers and the order of retail. */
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

/* Notes a moby (its address) as the one of row `index` of global_map_points, counted from the first row of this
   level. */
void set_map_point_moby(int id, int index) {
    int level = g_current_level_index;
    if (level < LEVEL_COUNT) {
        index += level_point_starts[level];
        level_point_mobys[index] = id;
    }
}

extern MapScale map_coefficients[];

#define MAP_POINTS_WIDE 512

/* Turns a place in a level into a place on its map, from 0 to 1. A level of -1 is the current one. With 100 added to
   it, Blarg gives the place on its second map, which is turned by 90 degrees. */
void map_world_to_uv(float *u, float *v, int level, float x, float y) {
    int second_map = 0;

    if (level >= OTHER_MAP) {
        level -= OTHER_MAP;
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
        *u = (map_coefficients[level].y_scale * y + 1053.0f) * (1.0f / MAP_POINTS_WIDE);
        *v = (740.0f - map_coefficients[level].x_scale * x) * (1.0f / MAP_POINTS_WIDE);
    } else {
        *u = (map_coefficients[level].x_start + map_coefficients[level].x_scale * x) * (1.0f / MAP_POINTS_WIDE);
        *v = (map_coefficients[level].y_start + map_coefficients[level].y_scale * y) * (1.0f / MAP_POINTS_WIDE);
    }
}
INCLUDE_ASM("asm/overlays", func_L00_0024B2A4);

/* The steps of the memory card menu: the level copies of save_card_state_* and CardMenu_State* in
   src/game/ui/menu.c. Each is the handler of one CardMenuState: it runs once a frame while mode_freeze_state is that
   step, and it goes on by setting another one. mode_freeze_flags has the wishes and the answers of the player. The
   INCLUDE_ASM pieces are again ends of the function before them. */

/* What the save folder takes, in KB. */
#ifdef VERSION_JP
#define SAVE_KB 351
#else
#define SAVE_KB CARD_SAVE_KB
#endif

extern MemoryCardState memory_card_state;
extern int memory_card_status; /* memory_card_state.card[0].result */
extern int mode_freeze_flags MACRO_ADDR;
extern int mode_freeze_state MACRO_ADDR;
extern int memcard_menu_alt_route MACRO_ADDR; /* the check at the start of the game, not the pause menu */

/* There is a save on the card: goes to the message when a save or a load failed, or when the card is gone. */
void AdvanceCardMenu(void) {
    int old = mode_freeze_flags;
    int not_load = old & ~CARD_FLAG_LOAD; /* the wishes to load and to save are done */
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

/* Once a PS2 card is in: is it formatted or not? */
void CardMenu_AdvanceOnStatus(void) {
    mode_freeze_flags &= ~CARD_FLAG_NO;
    if (memory_card_state.card[0].type == CARD_TYPE_PS2) {
        int result = memory_card_state.card[0].result;
        if (result == 0)
            mode_freeze_state = CARD_MENU_FORMATTED;
        else if (result == MC_NEW_CARD) {
            memory_card_state.card[0].result = 0;
            mode_freeze_state = CARD_MENU_FORMATTED;
        } else if (result == MC_NO_FORMAT)
            mode_freeze_state = CARD_MENU_UNFORMATTED;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_0024B8F0);
INCLUDE_ASM("asm/overlays", func_L00_0024B908);

/* The card is not formatted: asks to do it when the player wants to save. */
void CardMenu_AdvanceOnCardStatus(void) {
    /* KEPT: memory_card_status is memory_card_state.card[0].result by a name of its own; by its field the code is
       different here and in the next function. */
    if (memory_card_status != MC_NO_FORMAT) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (mode_freeze_flags & CARD_FLAG_SAVE) {
        mode_freeze_state = CARD_MENU_ASK_FORMAT;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_0024B940);

/* Asks to format the card. No goes back to the page for a card without format (at the start of the game: to the one for
   then), yes formats it. */
void card_menu_advance_on_ready_flags(void) {
    int flags;
    if (memory_card_status != MC_NO_FORMAT) {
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

    if (card->state == CARD_IDLE && card->job < 0) {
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
void card_menu_formatted_level(void) {
    if (memory_card_state.card[0].result != 0) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (mode_freeze_flags & (CARD_FLAG_SAVE | CARD_FLAG_LOAD)) {
        mode_freeze_state = CARD_MENU_LOOK_FOR_SAVE;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_0024BA8C);

/* Waits for the search: there is a save, there is none, or there is not even room for one. While
   the card code is busy, a check that a menu asked for turns into "there is another card". */
void card_menu_looking_level(void) {
    MemoryCardState *card = &memory_card_state;

    if (card->state > CARD_IDLE || card->job >= 0) {
        /* KEPT: &card->card[card->cur].request, worked out by hand. */
        int index = card->cur;
        char *requests = (char *)&card->card[0].request;
        int *request = (int *)(index * sizeof(McCard) + requests);
        if (*request == CARD_REQUEST_CHECK)
            *request = CARD_REQUEST_CHANGED;
    }
    card = &memory_card_state;
    if (card->card[0].result < MC_NEW_CARD || card->error) {
        mode_freeze_state = CARD_MENU_START;
        return;
    }
    if (card->card[0].save_index == CARD_NO_SAVES) {
        if (card->card[0].free + card->card[0].used_blocks < SAVE_KB) {
            mode_freeze_state = CARD_MENU_FULL;
            return;
        }
        mode_freeze_state = CARD_MENU_NO_SAVE;
        return;
    }
    if (card->card[0].save_index >= CARD_SLOT_NONE)
        mode_freeze_state = CARD_MENU_HAS_SAVE;
}
INCLUDE_ASM("asm/overlays", func_L00_0024BB5C);
INCLUDE_ASM("asm/overlays", func_L00_0024BB90);
INCLUDE_ASM("asm/overlays", func_L00_0024BB98);

/* Asks to make a save file. No goes back to the page for a card without a save (at the start of the game: to the one
   for then), yes makes it. */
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

    if (card->state == CARD_IDLE && card->job < 0) {
        if (card->error) {
            mode_freeze_state = CARD_MENU_CREATE_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE;
        } else {
            card->chosen_card = 0;
            card->job = CARD_LOOK_FOR_SAVES;
            card->card[0].save_index = 0;
            card->job_card = 0;
            mode_freeze_state = CARD_MENU_HAS_SAVE;
        }
    }
}
INCLUDE_ASM("asm/overlays", func_L00_0024BCF0);

/* There is a save file on the card: waits until the player has saved or loaded (save_requests), or for something to go
   wrong. */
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
void card_menu_auto_saving_level(void) {
    if (memory_card_state.state <= CARD_IDLE && memory_card_state.job < 0) {
        if (memory_card_state.error != 0) {
            memory_card_state.save_requests = 0;
            mode_freeze_state = CARD_MENU_SAVE_FAILED;
            mode_freeze_flags |= CARD_FLAG_MESSAGE | CARD_FLAG_AUTO_SAVE_FAILED;
        } else {
            mode_freeze_state = CARD_MENU_READY;
        }
    }
}
