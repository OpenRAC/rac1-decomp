#ifndef ENUMS_CARD_MENU_H
#define ENUMS_CARD_MENU_H

/* The steps of the memory card menu (mode_freeze_state). Each has a handler in menu_state_handlers. */
enum CardMenuState {
    CARD_MENU_READY = 1, /* there is a save of this game on the card */
    CARD_MENU_REMOVED = 2, /* the card with the save of this game is gone */
    CARD_MENU_START = 3,
    CARD_MENU_CHECK_CARD = 4,
    CARD_MENU_UNFORMATTED = 5,
    CARD_MENU_ASK_FORMAT = 6,
    CARD_MENU_START_FORMAT = 7,
    CARD_MENU_FORMATTING = 8,
    CARD_MENU_FORMATTED = 9,
    CARD_MENU_LOOK_FOR_SAVE = 10,
    CARD_MENU_LOOKING = 11,
    CARD_MENU_NO_SAVE = 12,
    CARD_MENU_ASK_CREATE = 13,
    CARD_MENU_START_CREATE = 14,
    CARD_MENU_CREATING = 15,
    CARD_MENU_HAS_SAVE = 16,
    CARD_MENU_FORMAT_FAILED = 17,
    CARD_MENU_CREATE_FAILED = 18,
    CARD_MENU_FULL = 19,
    CARD_MENU_LOAD_FAILED = 20,
    CARD_MENU_SAVE_FAILED = 21,
    CARD_MENU_AUTO_SAVING = 22,
    CARD_MENU_BEGIN_UNFORMATTED = 23, /* the last two are for the start of the game */
    CARD_MENU_BEGIN_NO_SAVE = 24
};

/* mode_freeze_flags: what the player or the card asks of the menu. */
enum CardMenuFlags {
    CARD_FLAG_REMOVED = 0x1, /* the message that the card is gone is open */
    CARD_FLAG_SAVE = 0x2, /* the player chose to save */
    CARD_FLAG_LOAD = 0x4, /* or to load */
    CARD_FLAG_FORMAT = 0x8, /* yes to formatting */
    CARD_FLAG_CREATE = 0x10, /* yes to a new save file */
    CARD_FLAG_NO = 0x20, /* no to either */
    CARD_FLAG_MESSAGE = 0x40, /* an error message is open */
    CARD_FLAG_SAVE_FAILED = 0x80,
    CARD_FLAG_LOAD_FAILED = 0x100,
    CARD_FLAG_AUTO_SAVE = 0x200,
    CARD_FLAG_AUTO_SAVE_FAILED = 0x400
};

/* What the card code does next (MemoryCardState.err). */
enum CardCommand { CARD_DO_NOTHING = -1, CARD_DO_FORMAT = 3, CARD_DO_LOOK_FOR_SAVES = 7, CARD_DO_CREATE_SAVE = 9 };

#endif /* ENUMS_CARD_MENU_H */
