#ifndef STRUCTS_ITEM_INFO_H
#define STRUCTS_ITEM_INFO_H

#include "common.h"

/* What the menus know of an item: item_info_table[ITEM_...]. It starts like ItemDef (structs/item_def.h), the record that
   the hero code uses. */
typedef struct ItemInfo {
    s32 name_id; /* 0x00: text */
    s32 unk04;
    s32 slot; /* 0x08: the hero slot it goes in */
    s32 joint; /* 0x0C: the hero's joint it hangs on */
    s32 oclass; /* 0x10: class of its moby */
    s32 oclass2; /* 0x14: the other boot, -1 none */
    s32 hands; /* 0x18 */
    u8 pad1C[28];
    u16 icon; /* 0x38: HUD_ICON_... */
    u8 pad3A[4];
    s16 max_ammo; /* 0x3E */
    u8 pad40[12];
} ItemInfo;
typedef char item_info_size[(sizeof(ItemInfo) == 76) ? 1 : -1];

#endif /* STRUCTS_ITEM_INFO_H */
