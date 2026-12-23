#ifndef MENU_H
#define MENU_H

#include "structs/vector.h"

/*
 * The pause menu's page, system and item grid cell records, laid out as the
 * NTSC decomp's ui/menus/menu_system.h and menu_screen.h have them.
 */

#include "common.h"

struct MenuScreen;

/* MenuSystem.state, also in MenuPage.state. Not every value has a name: many pages have a number of their own. */
enum MenuState {
    MENU_OPEN = 0, /* asked for; the first update sets it up */
    MENU_SWITCHING = 1, /* the panels turn to the next page */
    MENU_MAIN = 2,
    MENU_STATE_3 = 3, /* which page is not known; the code asks for it only in a place that is never reached */
    MENU_GOODIES = 9,
    MENU_OPEN_MAP = 10,
    MENU_MAP = 11,
    MENU_OPEN_PLANETS = 14,
    MENU_PLANETS = 15, /* choose the planet to fly to */
    MENU_PLANET_CHOSEN = 16, /* the same, one page further: closing the menu from here flies there */
    MENU_STATE_17 = 17, /* opens the menu like the others that do; no caller of open_pause_menu gives it */
    MENU_STATE_18 = 18, /* unpacks the pictures as MENU_MAP; no page has this number */
    MENU_CLOSING = 20,
    MENU_CARD_QUESTION = 26, /* a yes or no about the memory card */
    MENU_SAVE = 30,
    MENU_LOAD = 31,
    MENU_OPEN_GAME_WON = 33, /* after the last movie: save the game */
    MENU_GAME_WON = 34,
    MENU_CREDITS = 35, /* the credits, which cannot be left with one button; no caller of open_pause_menu gives it */
    MENU_OPEN_TITLE = 45 /* the menu of the title screen */
};

/* MenuSystem.close_request: what comes after the menu. */
enum MenuClose {
    MENU_STAYS_OPEN = 0,
    MENU_CLOSE = 1,
    MENU_CLOSE_TRAVEL = 2, /* to the planet that was chosen */
    MENU_CLOSE_MOVIE = 3, /* the number is in action_value, also for the next three */
    MENU_CLOSE_MOVIE_IN_LANGUAGE = 4,
    MENU_CLOSE_SCENE = 5,
    MENU_CLOSE_MOVIE_LANGUAGE_0 = 6,
    MENU_CLOSE_SLIDESHOW = 7
};

/* A piece of memory that a screen can borrow to read pictures or animations from the disc. There are five. */
typedef struct {
    s32 address;
    s32 flags;
} MenuStreamBuffer;

enum MenuStreamBufferFlags {
    MENU_BUFFER_BIG = 1, /* for animations: 0x4F000 bytes, the others have 0x11800 */
    MENU_BUFFER_TAKEN = 2,
    MENU_BUFFER_READING = 4 /* the disc reads into it now */
};

#define MENU_BUFFERS 5
#define STREAMED_PICTURE_SIZE 0x11800
#define STREAMED_ANIMATION_SIZE 0x4F000
/* The four of them that are in one piece of memory; the fifth is behind the background. */
#define STREAM_BUFFERS_SIZE (2 * STREAMED_PICTURE_SIZE + 2 * STREAMED_ANIMATION_SIZE)
#define MENU_BACKGROUND_SIZE 0xE0000 /* 512 * 448 points of 32 bits */

#define MENU_PANELS 14
#define MENU_PREVIEW_MOBYS 24
/* This panel of the 14 is only there with MenuSystem.has_goodies. */
#define MENU_PANEL_GOODIES 6

/* MenuScreen.flags */
enum MenuScreenFlags {
    MENU_SCREEN_DRAWS_DIRECTLY = 1, /* on the screen, not through a texture */
    MENU_SCREEN_FIRST = 2, /* drawn before the others */
    MENU_SCREEN_HIDDEN = 4
};

/* What MenuScreen.draw gives back: which part of its texture goes on the panel. */
enum MenuDrawResult {
    MENU_DRAW_NOTHING = 1,
    MENU_DRAW_CORNER = 2, /* as many points as the panel has, from the corner */
    MENU_DRAW_KEEP_SHAPE = 4, /* the biggest part with the shape of the panel */
    MENU_DRAW_MIDDLE = 8, /* as many points as the panel has, from the middle */
    MENU_DRAW_ALL = 16
};

struct MenuScreenWords {
    u8 pad_30[4];
    union {
        s32 map_flags; /* 0x34: MAP_SCREEN_... on the map screen */
        struct MenuTextItem *entries;
    };
    s32 saved_text_count; /* 0x38: previous help_msg_count */
    s32 stream_buffer; /* 0x3C: from acquire_menu_stream_buffer */
    u8 pad_40[4];
    union {
        struct {
            u8 pad_44[12];
            s32 load_state; /* 0x50: enum HelpTextLoad in pause.c: waits, loads, ready, failed */
            s32 saved_text_table; /* 0x54: previous help_msgs_m */
            u8 pad_58[8];
        };
        s32 slots[MENU_PREVIEW_MOBYS]; /* 0x44: Moby *; Ratchet and all that he wears */
    };
};

/* The texts of a level (level_select_texts). */
typedef struct PlanetTexts {
    s32 planet;
    s32 place;
    s32 pad_08; /* 0x08: 0 in the data */
} PlanetTexts;

struct MenuOption {
    s32 text; /* 0x0: 0 ends the list */
    u8 *flag; /* 0x4: Cross turns it on and off */
    s32 on_text; /* 0x8 */
    s32 off_text;
    s32 flags; /* 0x10: MENU_OPTION_VIDEO_MODE */
};
typedef struct MenuOption MenuOption;

/* MenuOption.flags: Cross changes the video mode instead, behind a black screen. */
#define MENU_OPTION_VIDEO_MODE 1

struct MenuOptionListData {
    s32 flags; /* 0x30: 1 = the list of the cheats, with a text when there are none */
    MenuOption *list; /* 0x34 */
    s32 selection; /* 0x38 */
    s32 fade_timer; /* 0x3C: counts down while the screen goes black */
};

struct MenuChoice {
    s32 text; /* 0x0: 0 ends the list */
    u8 *value; /* 0x4: chosen option; confirm advances it */
    s32 option[4]; /* 0x8: the text of each value; 0 ends them early */
};
typedef struct MenuChoice MenuChoice;

struct MenuChoiceListData {
    u8 pad_30[4];
    MenuChoice *list; /* 0x34 */
    s32 selection; /* 0x38 */
};

struct MenuMissionListData {
    s32 choice[19]; /* 0x30: selected mission per level; -1 while unfocused */
    s32 count; /* 0x7C: collect_mission_ids result */
};

struct MenuItemGridData {
    s32 flags; /* 0x30: 2 fixed row step, 4/8 lockable, 0x20 no equipped frame */
    f32 margin_x; /* 0x34: left margin */
    f32 margin_y; /* 0x38: top margin */
    s32 selected_cell; /* 0x3C: highlighted cell */
    s32 rows; /* 0x40 */
    s32 cols; /* 0x44 */
    struct MenuGridCell *cells; /* 0x48: rows * cols */
    struct MenuScreen *up; /* 0x4C */
    struct MenuScreen *down; /* 0x50 */
    struct MenuScreen *left; /* 0x54 */
    struct MenuScreen *right; /* 0x58 */
};

struct MenuIcon {
    u16 icon; /* 0x0: get_icon_frame icon */
    s16 frame; /* 0x2: get_icon_frame frame */
};

struct MenuIconRow {
    u16 icon; /* HUD_ICON_... */
    s16 frame;
    u8 pad4[6];
};

struct MenuIconListData {
    u8 pad_30[12];
    s32 cursor; /* 0x3C: highlighted icon */
    s32 count; /* 0x40: icons drawn */
    u8 pad_44[4];
    struct MenuIconRow *list; /* 0x48 */
    u8 pad_4C[16];
    s32 first_y; /* 0x5C: of the first icon, in 1/16 of a pixel */
    s32 first_row; /* 0x60: the first icon that can be seen */
};

enum MenuSaveFlags {
    SAVE_ONLY_BUTTONS = 0x1, /* the arrow buttons move the choice, the stick does not */
    SAVE_FOR_CHALLENGE = 0x2000 /* after the save the game starts again with all that the player has */
};

enum MenuSaveStep { SAVE_IDLE = 0, SAVE_START = 1, SAVE_STARTED = 2 };

struct MenuSaveSlotData {
    s32 flags; /* 0x30: MenuSaveFlags */
    u8 pad_34[12];
    s32 slot; /* 0x40: the chosen save, 0 to 4 */
    u8 pad_44[4];
    s32 save_data; /* 0x48: buffer for the save */
    s32 step; /* 0x4C: MenuSaveStep */
};

struct MenuPromptData {
    u8 pad_30[36];
    s32 buffer; /* 0x54: stream buffer */
};

struct MenuItemSlotsData {
    s32 items[8]; /* 0x30: item id per slot */
    s32 cursor; /* 0x50: slot 0..7, pad 8/4 step it */
};

struct MenuCycleData {
    u8 pad_30[36];
    s32 selection; /* 0x54: one of twelve, wraps */
};

struct MenuTextItem {
    s16 text; /* 0x0: help text id; 0 ends the list */
    s16 action; /* 0x2: what Cross does, enum MenuListAction */
    union {
        s32 value; /* page, close value, level or language */
        struct {
            u16 lo; /* action 6: menu_system.action_value */
            s16 hi; /* action 6: map_point_mobys index, 0 = none */
        } half;
    } param; /* 0x4 */
    s16 subtext; /* 0x8: second line text id, 0 = none */
    s16 fade_timer; /* 0xA: up while selected, down otherwise */
};
typedef struct MenuTextItem MenuTextItem;

struct MenuTextListData {
    s32 flags; /* 0x30: enum MenuListFlags */
    struct MenuTextItem *items; /* 0x34: ended by a zero text */
    struct MenuScreen *up; /* 0x38: focus above the first entry */
    struct MenuScreen *down; /* 0x3C: focus below the last entry */
    s32 selected; /* 0x40: highlighted entry */
    s32 scroll; /* 0x44: text offset, keeps the selection visible */
};

struct MenuStreamEntry {
    s32 sector; /* 0x0: start_audio_stream_read sector */
    s32 sector_count; /* 0x4: 0 = nothing to load */
};

typedef struct MenuStreamEntry MenuStreamEntry;

/* MenuStreamData.flags: which picture the screen shows, and how it is read. */
enum MenuStreamFlags {
    STREAM_FIXED = 0x1, /* fixed_entry */
    STREAM_OF_PLANET = 0x2, /* the selected planet */
    STREAM_OF_CELL = 0x4, /* the selected cell of the grid with the focus */
    STREAM_OF_CELL_ENTRY = 0x8, /* its stream_entry */
    STREAM_FLAG_10 = 0x10, /* no difference in what it does */
    STREAM_PACKED = 0x20, /* read to the end of the buffer, then unpacked to its start */
    STREAM_OF_SAVE = 0x100, /* the level of the selected save */
    STREAM_BIG_BUFFER = 0x200,
    STREAM_CYCLES = 0x400, /* another one every 5 seconds */
    STREAM_OF_LANGUAGE = 0x1000,
    STREAM_OF_SKILL_POINT = 0x2000, /* picture 30 until the skill point is done */
    STREAM_OF_CHEAT = 0x4000 /* picture 9 for an entry that refuses */
};

/* MenuStreamData.state: which of the two buffers is read, and which is shown. */
enum MenuStreamState {
    STREAM_FAILED = -1,
    STREAM_START = 0,
    STREAM_FIRST_READS = 1,
    STREAM_FIRST_READY = 2,
    STREAM_SECOND_READS = 3,
    STREAM_SECOND_READY = 4,
    STREAM_FIRST_READS_AGAIN = 5,
    STREAM_FIRST_READY_AGAIN = 6
};

struct MenuStreamData {
    struct MenuStreamEntry *entries; /* 0x30 */
    s32 flags; /* 0x34: MenuStreamFlags */
    s32 texture_width; /* 0x38: draw size of the streamed image */
    s32 texture_height; /* 0x3C */
    s32 *language_base; /* 0x40: base entry for flags 0x1000 */
    s32 state; /* 0x44: MenuStreamState */
    s32 buffer[2]; /* 0x48: stream buffers */
    s32 loaded_entry[2]; /* 0x50: entry held by each buffer, -1 none */
    s32 fixed_entry; /* 0x58: entry for flags 1, -1 none */
    s32 elapsed_frames; /* 0x5C: updates since enter */
    s32 read_offset; /* 0x60: data offset of a flags 0x20 read */
};

/* MenuPreviewSceneData.step */
enum MenuHelperStep { HELPER_START = 0, HELPER_READS = 1, HELPER_TALKS = 2, HELPER_FAILED = 3 };

/* Ratchet and all that he wears, on the pages of the pause menu. The mobys are MENU_PREVIEW_MOBYS pointers in a row. */
struct MenuPreviewSceneData {
    u8 pad_30[4];
    s32 step; /* 0x34: MenuHelperStep, of the screen with the helper (HelperMobyMenu_Init) */
    u8 pad_38[4];
    s32 buffer; /* 0x3C: of the same screen */
    s32 read_offset; /* 0x40: of the same screen */
    struct Moby *ratchet; /* 0x44, or the helper */
    struct Moby *plain_pack; /* 0x48 */
    struct Moby *pack; /* 0x4C: Heli-Pack, Thruster-Pack or Hydro-Pack */
    struct Moby *helmet; /* 0x50 */
    struct Moby *hand_item; /* 0x54 */
    struct Moby *left_boot; /* 0x58 */
    struct Moby *right_boot; /* 0x5C */
    struct Moby *attachments[3]; /* 0x60: mobys that belong to the animation of the item */
    struct Moby *persuader; /* 0x6C */
    struct Moby *map_o_matic; /* 0x70 */
    struct Moby *bolt_grabber; /* 0x74 */
    struct Moby *drones[8]; /* 0x78: of the Drone Device */
    s32 pad_98[3]; /* 0x98 */
    u8 hidden_frames[MENU_PREVIEW_MOBYS]; /* 0xA4: not drawn for so long */
};

struct MenuItemPreviewData {
    s32 flags; /* 0x30 */
    s32 state; /* 0x34 */
    f32 rotation_angle; /* 0x38 */
    u8 pad_3C[8];
    struct Moby *moby; /* 0x44: preview moby (create_menu_preview_moby) */
    struct Moby *second_moby; /* 0x48: optional, drawn after moby */
};

/* MenuLabelData.flags: where a label takes its text from, and how it is drawn. */
enum MenuLabelFlags {
    LABEL_CENTER_X = 0x1,
    LABEL_CENTER_Y = 0x2,
    LABEL_TEXT = 0x4, /* always the text text_id */
    LABEL_LARGE_FONT = 0x8,
    LABEL_SMALL_FONT = 0x10,
    /* text_id is a table; its row is: */
    LABEL_OF_THIS_LEVEL = 0x20,
    LABEL_OF_SELECTED_LEVEL = 0x40,
    LABEL_OF_LIST_ENTRY = 0x80, /* the selected entry of the list with the focus */
    LABEL_OF_GRID_CELL = 0x100, /* the selected cell of the grid with the focus; without it, the item in that cell */
    LABEL_PLANET = 0x200, /* puts the word "planet" before the name */
    LABEL_SCROLLS = 0x400, /* set while the text is too high for its panel */
    LABEL_SKILL_POINT = 0x800, /* shows "???" until the skill point is done */
    LABEL_HELP = 0x1000, /* the help text of the selected entry */
    LABEL_NEVER_SCROLLS = 0x2000,
    LABEL_CENTER_WHEN_DONE = 0x4000, /* with LABEL_TEXT: "mission completed" is put in the middle */
    LABEL_BY_VIDEO_MODE = 0x8000, /* the table has a second column for 50 Hz */
    LABEL_FULL_HEIGHT = 0x10000,
    LABEL_PLAIN = 0x20000 /* no colour codes in the text */
};

/* MenuTextListData.flags */
enum MenuListFlags {
    LIST_ONLY_BUTTONS = 0x1, /* the arrow buttons move the choice, the stick does not */
    LIST_NO_HIGHLIGHT = 0x2,
    LIST_LARGE_FONT = 0x4,
    LIST_SMALL_FONT = 0x8,
    LIST_FIXED_ROWS = 0x10, /* the rows are as high as the font, not spread over the panel */
    LIST_CHOOSES_PLANET = 0x20, /* the entries are planets; leaving it means to stay on this one */
    LIST_LEFT = 0x40,
    LIST_PLAIN = 0x80, /* no colour codes in the text */
    LIST_L1_R1 = 0x100, /* L1 and R1 move the selection too */
    LIST_SKILL_POINTS = 0x200, /* a mark before each entry: is the skill point done? */
    LIST_CENTER = 0x400,
    LIST_LANGUAGES = 0x800, /* a mark before the language of the game */
    LIST_WRAPS = 0x1000,
    LIST_LEFT_IN_MIDDLE = 0x4000, /* every row starts where the widest one does */
    LIST_SCROLLS_AT_ONCE = 0x8000, /* for one frame: scrolls to the chosen entry without moving there */
    LIST_NEVER_SCROLLS = 0x10000,
    LIST_SMALL_IF_WIDE = 0x20000 /* with LIST_LEFT_IN_MIDDLE: the small font when a row does not fit */
};

/* MenuTextItem.action: what Cross does on the entry. */
enum MenuListAction {
    LIST_DOES_NOTHING = 0,
    LIST_REFUSES = 2, /* only a sound; its text is drawn as "???" */
    LIST_OPENS_PAGE = 3,
    LIST_SAVES = 4,
    LIST_LOADS = 5,
    LIST_PLAYS_SCENE = 6,
    LIST_PLAYS_MOVIE = 7,
    LIST_PLAYS_MOVIE_IN_LANGUAGE = 8,
    LIST_SETS_LANGUAGE = 9,
    LIST_PLAYS_MOVIE_LANGUAGE_0 = 10,
    LIST_PLAYS_SLIDESHOW = 11
};

/* MenuItemGridData.flags */
enum MenuGridFlags {
    GRID_ONLY_SHOWS = 0x1, /* Cross does nothing */
    GRID_FIXED_ROWS = 0x2,
    GRID_NEEDS_CLANK = 0x4, /* what Clank carries: a lock is drawn on it while MenuSystem.clank_is_away is set */
    GRID_OF_HEAD = 0x8, /* what goes on his head: the same with MenuSystem.head_is_locked */
    GRID_NO_FRAME = 0x20, /* no frame round the items in use */
    GRID_NO_WRAP = 0x8000
};

/* The sounds of the menu, for Moby_PlaySound with the moby of a panel. */
enum MenuSound {
    MENU_SOUND_CHOOSE = 0,
    MENU_SOUND_MOVE = 1, /* another entry */
    MENU_SOUND_REFUSE = 2,
    MENU_SOUND_SAME_PAGE = 3, /* the page turns to itself */
    MENU_SOUND_PAGE = 4
};
#define MENU_SOUND_FLAGS (VOICE_NO_PAN | VOICE_FULL_VOLUME)

/* The buttons that close the menu. */
#define PAD_MENU_CLOSE (PAD_START | PAD_R3 | PAD_SELECT)

/* Colours of the text of a menu. */
#define MENU_TEXT_COLOUR 0x80FFA888
#define MENU_SELECTED_COLOUR 0x8020FFFF
#define MENU_SHADOW_COLOUR 0x80000000L
#define MENU_OFF_COLOUR 0x80303030 /* an entry that does nothing */
#define MENU_OFF_SELECTED_COLOUR 0x80006060

struct MenuLabelData {
    s32 flags; /* 0x30: see above */
    s32 text_id; /* 0x34: help text id, or table of text ids per value */
    u32 text_stride; /* 0x38: byte stride of the text_id table */
    s32 scroll_offset; /* 0x3C: text scroll, 1/16 px */
    u8 pad_40[4];
    s32 fade_timer; /* 0x44: reset to scale_game_frames(menu_fade_duration) */
    s32 cached_value; /* 0x48: value shown while fading */
    s32 value_variant; /* 0x4C */
};

struct MenuTextBoxData {
    s32 flags; /* 0x30 */
    union {
        s32 text_id; /* 0x34: single text id */
        s32 *text_list; /* 0x34: -1-terminated list of text ids */
        char *page; /* 0x34: credits page pointer */
    };
    u8 pad_38[4]; /* 0x38 */
    s32 scroll; /* 0x3C: line scroll */
    s32 countdown; /* 0x40: scaled timer */
    u8 pad_44[12]; /* 0x44 */
    s32 step; /* 0x50: sequence state/step */
    s32 scroll_done; /* 0x54: flagged when text ends */
};

struct MenuScreen {
    s32 (*update)(struct MenuScreen *); /* 0x00 */
    s32 (*draw)(struct MenuScreen *); /* 0x04: per-frame draw callback */
    void (*enter)(struct MenuScreen *, s32); /* 0x08 */
    void (*leave)(struct MenuScreen *, s32); /* 0x0C */
    s32 flags; /* 0x10 */
    s32 moby; /* 0x14: its menu moby panel_slots[i]; menu sounds play on it */
    s32 x; /* 0x18: left edge */
    s32 y; /* 0x1C: top edge */
    s32 width; /* 0x20 */
    s32 height; /* 0x24 */
    u8 pad_28[8];
    union {
        struct MenuScreenWords raw; /* not understood yet */
        struct MenuPreviewSceneData scene; /* enter_menu_ratchet, HelperMobyMenu_Init */
        struct MenuOptionListData options; /* update_menu_option_list */
        struct MenuChoiceListData choices; /* update_menu_choice_list */
        struct MenuMissionListData missions; /* update_menu_mission_list */
        struct MenuItemGridData grid; /* draw_menu_item_grid */
        struct MenuIconListData icons; /* draw_menu_icon_list */
        struct MenuSaveSlotData save; /* saving_data_menu, update_menu_save_at_end */
        struct MenuItemSlotsData slots; /* update_menu_item_slots */
        struct MenuCycleData cycle; /* update_menu_cycle_selection */
        struct MenuTextListData list; /* draw_menu_text_list, update_menu_entry_actions */
        struct MenuStreamData stream; /* update_menu_resource_stream, update_menu_stream_image */
        struct MenuItemPreviewData preview; /* update_ammo_preview_moby */
        struct MenuLabelData label; /* draw_menu_label */
        struct MenuPromptData prompt; /* draw_prompt_box, enter_menu_prompt */
        struct MenuTextBoxData textbox; /* draw_menu_credits, update_menu_credits */
    } data; /* 0x30 */
};

typedef struct MenuScreen MenuScreen;

/* The screens in the data. Each is only as long as its kind needs, so it is shorter than a MenuScreen, and its draw function
   says the kind. The code sees them all as MenuScreen. */
struct MenuScreenHead {
    s32 (*update)(struct MenuScreen *); /* 0x00 */
    s32 (*draw)(struct MenuScreen *); /* 0x04 */
    void (*enter)(struct MenuScreen *, s32); /* 0x08 */
    void (*leave)(struct MenuScreen *, s32); /* 0x0C */
    s32 flags; /* 0x10 */
    s32 moby; /* 0x14 */
    s32 x; /* 0x18 */
    s32 y; /* 0x1C */
    s32 width; /* 0x20 */
    s32 height; /* 0x24 */
    u8 pad_28[8];
};

/* draw_menu_text_list, render_localized_ui_entry_list */
typedef struct MenuListScreen {
    struct MenuScreenHead head;
    struct MenuTextListData list; /* 0x30 */
    u8 pad_48[8]; /* zero in every one */
} MenuListScreen;

/* draw_menu_label */
typedef struct MenuLabelScreen {
    struct MenuScreenHead head;
    struct MenuLabelData label; /* 0x30 */
    u8 pad_50[8]; /* zero in every one */
} MenuLabelScreen;

/* draw_menu_resource_stream, draw_menu_stream_background */
typedef struct MenuStreamScreen {
    struct MenuScreenHead head;
    struct MenuStreamData stream; /* 0x30 */
    u8 pad_64[4]; /* zero in every one */
} MenuStreamScreen;

struct MenuPage {
    s32 moby_anims[14]; /* 0x00: animation per menu moby */
    struct MenuPage *back; /* 0x38: page for the back button (pad 0x10); 0 = none */
    s32 state; /* 0x3C: menu_system.state while this page is current */
    struct MenuScreen *focus; /* 0x40: screen with input focus */
    struct MenuScreen *screens[14]; /* 0x44 */
    u8 pad_7C[4];
    struct MenuScreen *pending_focus; /* 0x80: becomes focus at the end of the update */
    s32 confirmed; /* 0x84: confirm page answer, 1 = yes */
};

typedef struct MenuPage MenuPage;

/* MenuSystem.question: what the prompt box says. The first three have the same text. */
enum MenuQuestion {
    MENU_ASK_OVERWRITE = 0,
    MENU_ASK_OVERWRITE_AT_END = 1, /* after the game was won */
    MENU_ASK_OVERWRITE_FOR_CHALLENGE = 2, /* before the game starts again with all that the player has */
    MENU_SAYS_SAVING = 3
};

struct MenuSystem {
    /* Page switching (update_title_menu) */
    s32 state; /* 0x000: menu state, from page->state; MENU_OPEN_TITLE at init */
    struct MenuPage *current; /* 0x004: active page */
    struct MenuPage *next; /* 0x008: requested page */
    s32 close_request; /* 0x00C: nonzero closes the menu */
    s32 background; /* 0x010: copy of the screen, drawn behind the menu */
    s32 timer; /* 0x014: 12 on a switch, 2 on close; counts down */
    s32 saved_texture_start; /* 0x018: gs_texture_allocation_start to restore on close */
    s32 current_gadget; /* 0x01C: gadget of the queued preview animation, -1 none */
    u8 pad_20[16];
    s32 equipped[4]; /* 0x030: the item in the hand, on the feet, on the head and on the back */
    Vec4 saved_camera_pos; /* 0x040 the camera of the game, put back on close */
    Vec4 saved_camera_rot; /* 0x050 */
    u8 pad_60[64];

    /* Preview animation stream */
    s32 stream_buffer[2]; /* 0x0A0: double buffer */
    s32 first_binding; /* 0x0A8: the extra animations that are loaded now (load_preview_resource_bindings) */
    s32 binding_count; /* 0x0AC */
    s32 binding_buffer[3]; /* 0x0B0 */
    s32 read_offset; /* 0x0BC: offset of the data in the read buffer */
    s32 unk_C0; /* 0x0C0: only set to -1 */
    u8 pad_C4[4];
    u8 loaded_animation[2]; /* 0x0C8: animation held by each buffer, 0xFF none */
    u8 read_buffer_index; /* 0x0CA: buffer that is read now, or that the next read goes to */
    u8 pending_buffer; /* 0x0CB: buffer index + 1 while a read is in flight */
    u32 streamed_animation_base; /* 0x0CC: first animation id read from the stream archive */

    struct MenuPage *previous; /* 0x0D0: page left by the last switch */
    s32 question; /* 0x0D4: MenuQuestion */
    s32 has_goodies; /* 0x0D8: the page with the goodies (gold weapons, skill points and so on) is there */
    s32 credits_only; /* 0x0DC: opened with MENU_CREDITS */
    s32 kept_save; /* 0x0E0: the game as keep_game_in_buffer_once kept it at the start of the last level */
    s32 action_value; /* 0x0E4: movie, scene or level of close_request */
    f32 saved_tan_half_fov; /* 0x0E8 */
    s32 scene_moby; /* 0x0EC: address of the moby that is hidden while the scene of close_request plays, 0 none */
    struct MenuPage *return_page; /* 0x0F0: open here the next time, after a movie from the menu; 0 none */
    s32 return_state; /* 0x0F4: its MenuState */
    s32 goodies_always; /* 0x0F8: has_goodies is set before the first challenge mode too; nothing sets it */

    /* The memory that the menu takes from the two draw lists (initialize_title_menu) */
    s32 free_memory; /* 0x0FC: the rest of the first piece; the map takes its buffers from it */
    s32 free_memory_2; /* 0x100: the rest of the second piece */
    s32 memory; /* 0x104: the start of the first piece; the second starts with background */
    s32 help_text_buffer; /* 0x108: for the texts of the help, and the first of the stream buffers */
    s32 picture_buffer; /* 0x10C: the stream buffer in the second piece */

    s32 update_count; /* 0x110: update_title_menu updates */
    u8 pad_114[4];

    /* Preview moby resources */
    s32 resource_table_toggle; /* 0x118: alternates per resource table select */
    s32 hand_class; /* 0x11C: class of the item in his hand, -1 none */
    s32 preview_class; /* 0x120: class that was loaded for the item that turns round, -1 none */

    s32 close_locked; /* 0x124: nonzero blocks start/back closing the menu */
    s32 card_op_pending; /* 0x128: card save/load started, waiting for the card */
    s32 card_op_text; /* 0x12C: text shown while pending (0x4FB5 save, 0x4FB6 load) */
    s32 saved_decode_mode; /* 0x130: decode_mode from before a movie of the menu */
    s32 head_is_locked; /* 0x134: locks the grids with GRID_OF_HEAD. On Gemlik, where he must wear the O2 Mask;
                            also when the byte help_stats_base is not 0 (what that is, is not known) */
    s32 clank_is_away; /* 0x138: locks the grids with GRID_NEEDS_CLANK. On the first Veldin and on Oltanis */
    s32 card_icon_hidden; /* 0x13C: set by the page with the card; the level loop draws no turning icon then */
    s32 loaded_class; /* 0x140: the last class that the menu loaded */
    s32 last_resource_table_toggle; /* 0x144: resource_table_toggle at the last select */
    s32 select_cooldown; /* 0x148: PAL only, counts down to 0 */
    s32 loading_animation; /* 0x14C: the animation that is read from the disc now */
    s32 card_loads; /* 0x150: PAL only: the last page of the memory card was 0 to save, 1 to load */
    s32 card_idle_frames; /* 0x154: PAL only, updates since the memory card went idle */
};

typedef struct MenuSystem MenuSystem;

struct MenuGridCell {
    u16 icon; /* 0x0: get_icon_frame icon */
    s16 frame; /* 0x2: first frame */
    s16 kind; /* 0x4: 0 = item (owned: item_available[id]), else special item (gSpecialItems[id]) */
    s16 id; /* 0x6: item id */
    s16 stream_entry; /* 0x8: stream entry shown for this cell (update_menu_resource_stream) */
};

typedef struct MenuGridCell MenuGridCell;

/* PVars layout for the 14 panel mobys in panel_slots. */
typedef struct PanelMobyPvars {
    Vec4 frame_vectors[4]; /* 0x00..0x40: corner vectors */
    f32 width; /* 0x40 */
    f32 height; /* 0x44 */
    s32 noise_active; /* 0x48: the noise shows now (draw_menu_panel_glass) */
    s32 noise_time; /* 0x4C */
    s32 screen_x; /* 0x50 */
    s32 screen_y; /* 0x54 */
    s32 projected_width; /* 0x58 */
    s32 projected_height; /* 0x5C */
} PanelMobyPvars;

#endif /* MENU_H */
