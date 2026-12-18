#ifndef STRUCTS_VENDOR_H
#define STRUCTS_VENDOR_H

#include "common.h"
#include "structs/moby.h"

/* vendor_stock: what the vendor sells. Each byte is an item, with VENDOR_STOCK_AMMO for the ammo of it. */
#define VENDOR_STOCK_SIZE 12
#define VENDOR_STOCK_ITEM 0x3F
#define VENDOR_STOCK_AMMO 0x40
#define VENDOR_STOCK_EMPTY 255

enum VendorStep {
    VENDOR_OPENING = 0,
    VENDOR_OPEN = 1,
    VENDOR_CLOSING = 2,
    VENDOR_GIVES_ITEM = 3 /* the scene in which Ratchet gets a new item */
};

enum VendorBuyStep {
    VENDOR_BUY_NONE = 0,
    VENDOR_BUY_START = 1,
    VENDOR_BUY_ASK = 2, /* waits for yes or no, and for ammo how many */
    VENDOR_BUY_ANSWERED = 3,
    VENDOR_BUY_FINISH = 4 /* the panel folds away, then the player pays */
};

/* The mobys that the vendor shows (VendorState.models). */
enum VendorModel {
    VENDOR_MODEL_PRICE_BOLT = 0,
    VENDOR_MODEL_ITEM = 1, /* on the screen with the price */
    VENDOR_MODEL_AMMO_HOLOGRAM = 2,
    VENDOR_MODEL_ITEM_HOLOGRAM = 3,
    VENDOR_MODEL_BUY_PANEL = 4,
    VENDOR_MODEL_BUY_BOLT = 5
};

/* What the shopkeeper reacts to (handle_vendor_auxiliary_moby_event). */
enum VendorEvent {
    VENDOR_EVENT_OTHER_ITEM = 0,
    VENDOR_EVENT_OPENED = 1,
    VENDOR_EVENT_BOUGHT_ITEM = 2,
    VENDOR_EVENT_BOUGHT_AMMO = 3
};

/* While the vendor is open the draw lists of the level only get this much memory; it uses the rest. */
#define VENDOR_DRAW_LIST_SIZE 0x60000
/* The packed animations of the shopkeeper are read this far behind the place that they are unpacked to. */
#define VENDOR_PACKED_OFFSET 0x80000

#define VENDOR_ITEM_WIDTH 56 /* of an icon in the row of items, in pixels */

/* Something for sale. */
typedef struct VendorRow {
    s32 item; /* 0x00: ITEM_... */
    s32 is_ammo; /* 0x04: 1: ammo for it, 0: the item itself */
    s32 locked; /* 0x08: it cannot be bought; nothing sets this */
    s32 unk0C;
    s32 unk10; /* VendorItemInfo.unk00 of the item */
} VendorRow;

/* The vendor: vendor_state, and vendor_menu in the levels. */
typedef struct VendorState {
    s32 step; /* 0x000: enum VendorStep */
    s32 timer; /* 0x004 */
    s32 draw_ready; /* 0x008: the copy of the screen and the mobys are there */
    s32 draw_wanted; /* 0x00C */
    s32 screen_copy; /* 0x010: the level behind the vendor */
    char *memory; /* 0x014: shopkeeper, mobys, status text, shopkeeper file */
    s32 shopkeeper_file; /* 0x018: the animations of the shopkeeper */
    Moby *moby; /* 0x01C: the vendor itself */
    Moby *models; /* 0x020: enum VendorModel */
    Moby *shopkeeper; /* 0x024 */
    Moby *giver; /* 0x028: who gives the item, when it is not the vendor */
    char *status; /* 0x02C: the text that scrolls by */
    s32 last_reaction; /* 0x030: frame of the last remark about a button */
    s32 idle_timer; /* 0x034 */
    s32 voice_language; /* 0x038 */
    s32 remark; /* 0x03C: 0 or 1, which line the shopkeeper says */
    s32 is_portable; /* 0x040: opened with the PDA; it sells ammo only */
    s32 status_scroll; /* 0x044 */
    s32 bought_item; /* 0x048: -1 none */
    s32 row_scroll; /* 0x04C: how far the row of items still has to move */
    s32 ammo_hud; /* 0x050: HUD element, -1 none */
    s32 bolts_hud; /* 0x054 */
    s32 selected; /* 0x058: row */
    s32 buy_step; /* 0x05C: enum VendorBuyStep */
    Vec4 camera_pos; /* 0x060 */
    Vec4 camera_rot; /* 0x070 */
    Vec4 scene_axes[3]; /* 0x080: VENDOR_GIVES_ITEM plays at this place */
    Vec4 scene_rot; /* 0x0B0 */
    Vec4 scene_pos; /* 0x0C0 */
    VendorRow rows[16]; /* 0x0D0 */
    s32 row_count; /* 0x210 */
    u8 pad214[12];
} VendorState;
typedef char vendor_state_size[(sizeof(VendorState) == 0x220) ? 1 : -1];

/* What the vendor says of an item (vendor_item_info). */
typedef struct VendorItemInfo {
    s32 unk00;
    u8 pad04[12];
    s32 text_id; /* 0x10 */
} VendorItemInfo;

/* How the vendor holds an item (vendor_item_slot1_placement on the screen, vendor_item_slot3_placement as a
   hologram). */
typedef struct VendorItemPlace {
    Vec4 center; /* 0x00: the item turns around this point */
    Vec4 rot; /* 0x10 */
    Vec4 offset; /* 0x20: w: up by this much above a price, and once more above a second price */
} VendorItemPlace;

/* The same for the ammo of an item (vendor_item_slot2_placement). */
typedef struct VendorAmmoPlace {
    Vec4 center;
    Vec4 rot; /* 0x10 */
    Vec4 offset; /* 0x20 */
    s32 oclass; /* 0x30: 0: it has no ammo to show */
    u8 pad34[12];
} VendorAmmoPlace;

#endif /* STRUCTS_VENDOR_H */
