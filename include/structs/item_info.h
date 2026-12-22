#ifndef STRUCTS_ITEM_INFO_H
#define STRUCTS_ITEM_INFO_H

#include "common.h"

/* ItemInfo.slot */
enum ItemSlot { ITEM_IN_HAND = 0, ITEM_ON_FEET = 1, ITEM_ON_HEAD = 2, ITEM_ON_BACK = 3 };

/* What the menus know of an item: item_info_table[ITEM_...]. It starts like ItemDef (structs/item_def.h), the record
   that the hero code uses. */
typedef struct ItemInfo {
    s32 name_id; /* 0x00: text */
    s32 gold_name_id; /* 0x04: text: the name of the gold version; not read here */
    s32 slot; /* 0x08: ItemSlot, where the hero has it */
    s32 joint; /* 0x0C: the hero's joint it hangs on */
    s32 oclass; /* 0x10: class of its moby */
    s32 oclass2; /* 0x14: the other boot, -1 none */
    s32 hands; /* 0x18 */
    u8 pad1C[28];
    u16 icon; /* 0x38: HUD_ICON_... */
    s16 preview_class; /* 0x3A: class of the moby that shows it in the menu, -1 none */
    u8 pad3C[2];
    s16 max_gold; /* 0x3E: the most gold versions, as in ItemDef; not read here */
    s16 name_text; /* 0x40 */
    s16 gold_name_text; /* 0x42: the name of the gold version */
    s16 help_text; /* 0x44 */
    u8 pad46[6];
} ItemInfo;
typedef char item_info_size[(sizeof(ItemInfo) == 76) ? 1 : -1];

#endif /* STRUCTS_ITEM_INFO_H */
