/*
 * The screens that stop the game with a message or a question: after a hoverboard race, when the player wants to
 * leave a flight, for the memory card, and for the 60 Hz picture. mode_freeze_info says which one is open.
 *
 * mode_freeze_init opens one and sets the game mode to GAME_MODE_MESSAGE; from then on the main loop calls
 * update_mode_freeze and draw_freeze_message_box instead of the game. See docs/game/gameplay.md.
 *
 * freeze.cpp in the original source; text 0x1FBC80-0x1FDF10. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "enums/text_id.h"
#include "structs/memcard.h"
#include "structs/hero.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "core/sound/989snd.h"
#include "game/ui/help.h"
#include "game/ui/hud.h"
#include "game/system/memcard.h"
#include "game/audio/music.h"
#include "game/ui/pause.h"
#include "asm_functions/executable.h"
#include "data/executable.h"
#include "game/render/draw.h"
#include "game/system/space.h"
#include "enums/level.h"
#include "game/math/fastfunc.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "core/libc/sprintf.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/gs_packet.h"
#include "enums/card_menu.h"
#include "enums/game_mode.h"
#include "structs/display.h"
#include "structs/draw.h"
#include "structs/font_window.h"
#include "structs/freeze_screen.h"
#include "structs/menu.h"
#include "structs/pad.h"
#include "enums/occlusion.h"
#include "pvars/hoverboard.h"

/* The colour of the buttons while they come, and of the title of a message. */
#define MENU_SELECTED_COLOUR_CLEAR 0x20FFFF
#define MESSAGE_TITLE_COLOUR 0x8000C0C0
#define BOX_ALPHA 80.0f
#define OPEN_FRAMES 30 /* at 60 Hz: until a box is there, and until its buttons are */
#define RACE_BOX_STEPS 8 /* frames in which the box of the race grows, and then its text flashes */

extern FreezeScreen mode_freeze_info;

extern int g_game_mode MACRO_ADDR;
extern int memory_card_request;
extern int mode_freeze_state MACRO_ADDR;
extern int mode_freeze_flags MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern int boot_level_active MACRO_ADDR;
extern int pause_restart_reset_flag MACRO_ADDR;
extern int freeze_prompt_override_flag;

/* Stops the game and shows a message or a question. The level stays on the screen behind it.
   page: the page of the menu to open when the card is good. auto_save: which text FREEZE_SAVE_FAILED shows.
   KEPT: each case has its own pointer to the screen, and its last store is at the start of the box. */
void mode_freeze_init(int reason, int page, int auto_save) {
    FreezeScreen *screen = &mode_freeze_info;

    screen->auto_save = auto_save;
    if (g_game_mode != GAME_MODE_MENU) {
        snd_PauseAllSoundsInGroup(29);
        music_Pause(0);
    }
    screen->page = page;
    screen->mode_before = g_game_mode;
    g_game_mode = GAME_MODE_MESSAGE;
    screen->reason = reason;
    screen->card_timer = 0;
    switch (reason) {
        case FREEZE_RACE: {
            FreezeScreen *screen = &mode_freeze_info;
            screen->title = msg_string(TEXT_QUIT_RACE);
            screen->line1 = msg_string(TEXT_QUIT_CROSS);
            screen->line2 = msg_string(TEXT_CONTINUE_CIRCLE);
            screen->open_timer = 0;
            screen->step = RACE_BOX_OPENS;
            screen->box_size = 0;
            screen->text_flash = 0;
            screen->unk_28 = 0;
            break;
        }
        case FREEZE_TITLE_ONLY: {
            int text = msg_string(TEXT_CONTINUE_CROSS);
            FreezeScreen *screen = &mode_freeze_info;
            screen->title = text;
            screen->line1 = 0;
            screen->open_timer = 0;
            break;
        }
        case FREEZE_LEAVE_FLIGHT:
        case FREEZE_LEAVE_GIANT_CLANK: {
            FreezeScreen *screen = &mode_freeze_info;
            screen->title = msg_string(TEXT_QUIT_QUESTION);
            screen->line1 = msg_string(TEXT_EXIT);
            screen->line2 = msg_string(TEXT_CONTINUE_CROSS);
            screen->open_timer = 0;
            break;
        }
        case FREEZE_SAVE_ICON: {
            FreezeScreen *screen = &mode_freeze_info;
            push_help_history(HELP_SAVE_ICON);
            screen->open_timer = scale_game_frame_count(OPEN_FRAMES);
            screen->frames = 0;
            screen->button_timer = scale_game_frame_count(OPEN_FRAMES);
            break;
        }
        case FREEZE_CARD_REMOVED:
        case FREEZE_SAVE_FAILED: {
            FreezeScreen *screen = &mode_freeze_info;
            screen->open_timer = scale_game_frame_count(OPEN_FRAMES);
            screen->frames = -1;
            screen->button_timer = scale_game_frame_count(OPEN_FRAMES);
            break;
        }
        case FREEZE_CARD: {
            FreezeScreen *screen = &mode_freeze_info;
            screen->open_timer = scale_game_frame_count(OPEN_FRAMES);
            screen->frames = -1;
            screen->button_timer = scale_game_frame_count(OPEN_FRAMES);
            memory_card_request = CARD_MENU_START;
            screen->card_timer = scale_game_frame_count(10);
            break;
        }
        case FREEZE_VIDEO_MODE: {
            int frames = scale_game_frame_count(OPEN_FRAMES);
            FreezeScreen *screen = &mode_freeze_info;
            screen->open_timer = frames;
            screen->step = VIDEO_BOX_OPENS;
            break;
        }
        default:
            screen->open_timer = 120;
            screen->line1 = 0;
            screen->line2 = 0;
            screen->title = 0;
            break;
    }
}
__asm__(".section .text\n\tnop\n");

extern s32 freeze_box_pulse_period SDATA(freeze_box_pulse_period);
extern s32 freeze_box_line1_y SDATA(freeze_box_line1_y);
extern s32 freeze_box_line2_y SDATA(freeze_box_line2_y);
extern s32 freeze_text_fade_color_start SDATA(freeze_text_fade_color_start);
extern s32 freeze_text_fade_color_end SDATA(freeze_text_fade_color_end);
extern s32 freeze_short_box_center_x SDATA(freeze_short_box_center_x);
extern s32 freeze_short_box_center_y SDATA(freeze_short_box_center_y);
extern s32 freeze_short_box_half_width SDATA(freeze_short_box_half_width);
extern s32 freeze_short_box_half_height SDATA(freeze_short_box_half_height);
extern s32 freeze_short_box_text_y SDATA(freeze_short_box_text_y);
extern s32 freeze_long_box_center_x SDATA(freeze_long_box_center_x);
extern s32 freeze_long_box_center_y SDATA(freeze_long_box_center_y);
extern s32 freeze_long_box_half_width SDATA(freeze_long_box_half_width);
extern s32 freeze_long_box_half_height SDATA(freeze_long_box_half_height);
extern s32 freeze_long_box_text_y SDATA(freeze_long_box_text_y);
extern s32 freeze_box_pulse_color_a SDATA(freeze_box_pulse_color_a);
extern s32 freeze_box_pulse_color_b SDATA(freeze_box_pulse_color_b);
extern s32 freeze_box_text_color SDATA(freeze_box_text_color);
extern s32 freeze_box_text_flash_color SDATA(freeze_box_text_flash_color);
extern s32 freeze_box_record_color SDATA(freeze_box_record_color);
extern s32 freeze_box_record_flash_color SDATA(freeze_box_record_flash_color);
extern s32 freeze_box_no_record_color SDATA(freeze_box_no_record_color);
extern s32 freeze_box_no_record_flash_color SDATA(freeze_box_no_record_flash_color);
extern s32 pal_mode MACRO_ADDR;
extern s32 game_frame_counter MACRO_ADDR;
extern char freeze_prompt_default_text[];
extern char freeze_prompt_number_format[];
extern char freeze_rank_line_format[];
extern char freeze_text_line_format[];
extern char freeze_race_time_format[];
extern char freeze_record_value_format[];
extern s32 race_best_times[] MACRO_ADDR;
extern s32 race_best_records[] MACRO_ADDR;
extern FontWindow freeze_info_text_region;
extern FontWindow freeze_choice_text_region;

extern Hero g_hero;
extern ScreenExtent g_screen_extent;

extern s32 truncate_float_to_s32(f32);

/* Draws a box round the text, in the middle of the screen, with up to three buttons (text ids) at its bottom.
   box: where the text goes, with FONT_WINDOW_MEASURE: the text is measured first. */
static __inline__ void draw_message_box(char *text, s32 left, s32 middle, s32 right, FontWindow box) {
    s32 button_colour;
    s32 y;
    s32 height;
    f32 alpha;

    font_print_window_regular(&box, 0, text, -1);
    height = box.text_height + 40;
    y = (g_screen_extent.height - height) >> 1;
    box.bottom = y + height;
    box.y = y + 4;
    box.top = y;
    alpha = 1.0f - (f32)mode_freeze_info.open_timer / (f32)scale_game_frame_count(OPEN_FRAMES);
    DrawUIFrame(box.top, box.bottom, 96, 416, (s32)(alpha * BOX_ALPHA));
    box.flags ^= FONT_WINDOW_MEASURE;
    font_print_window_regular(&box, FastTweenColor(freeze_text_fade_color_start, freeze_text_fade_color_end, alpha),
                              text, -1);
    button_colour =
        FastTweenColor(MENU_SELECTED_COLOUR_CLEAR, MENU_SELECTED_COLOUR,
                       1.0f - (f32)mode_freeze_info.button_timer / (f32)scale_game_frame_count(OPEN_FRAMES));
    if (left != 0) {
        FontPrintCenter(202, box.bottom - 20, button_colour, msg_string(left), -1);
    }
    if (right != 0) {
        FontPrintCenter(309, box.bottom - 20, button_colour, msg_string(right), -1);
    }
    if (middle != 0) {
        FontPrintCenter(256, box.bottom - 20, button_colour, msg_string(middle), -1);
    }
}

/* The colour of a box that has no text of the memory card: it goes from one colour to another and back. */
static __inline__ s32 box_pulse_colour(void) {
    return FastTweenColor(
        freeze_box_pulse_color_a, freeze_box_pulse_color_b,
        FastSin((f32)(game_frame_counter % freeze_box_pulse_period) / IntToFloat(freeze_box_pulse_period) * 6.28318f -
                3.14159f) *
                0.5f +
            0.5f);
}

/* Draws the message of mode_freeze_info. The picture behind it gets darker.
   A text in two parts has bytes 1 between them; one below 2 ends a part. */
void draw_freeze_message_box(void) {
    char buf[512];

    emit_rgba_draw_packet(0, 0, 0, 48);
    if (mode_freeze_info.card_timer != 0) {
        return;
    }
    SetupGifPaging(0);
    switch (mode_freeze_info.reason) {
        /* Two parts of one text, with the turning icon between them. */
        case FREEZE_SAVE_ICON: {
            f32 alpha;

            alpha = 1.0f - (f32)mode_freeze_info.open_timer / (f32)scale_game_frame_count(OPEN_FRAMES);
            DrawUIFrame(80, 340, 96, 416, (s32)(alpha * BOX_ALPHA));
            {
                FontWindow box = freeze_info_text_region;
                u8 *p;
                s32 colour;
                s32 button_colour;
                s32 y;
                s32 top;
                s32 middle;
                f32 pos;
                f32 angle;
                f32 pivot;

                colour = FastTweenColor(freeze_text_fade_color_start, freeze_text_fade_color_end, alpha);
                libc_strncpy((void *)SCRATCHPAD, msg_string(HELP_SAVE_ICON), 1024);
                p = (u8 *)SCRATCHPAD;
                while (*p >= 2) {
                    p++;
                }
                if (*p == 1) {
                    do {
                        *p++ = 0;
                    } while (*p == 1);
                }
                font_print_window_regular(&box, colour, (char *)SCRATCHPAD, -1);
                pivot = 272.0f;
                box.flags |= FONT_WINDOW_MEASURE;
                y = box.y;
                y += box.text_height;
                font_print_window_regular(&box, colour, (char *)p, -1);
                box.flags ^= FONT_WINDOW_MEASURE;
                box.y = 310 - box.text_height;
                font_print_window_regular(&box, colour, (char *)p, -1);
                button_colour = FastTweenColor(MENU_SELECTED_COLOUR_CLEAR, MENU_SELECTED_COLOUR,
                                               1.0f - (f32)mode_freeze_info.button_timer /
                                                          (f32)scale_game_frame_count(OPEN_FRAMES));
                FontPrintCenter(256, 320, button_colour, msg_string(TEXT_CONTINUE_CROSS), -1);
                middle = (y + box.y) >> 1;
                VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_ALWAYS);
                top = middle - 32;
                draw_hud_sprite(GetIconFrame(HUD_ICON_CONTINUE, 0), 224, top, 64, 64, 128);
                pos = (f32)(middle << 4);
                angle = (f32)(game_frame_counter % 55) * -DEG(360) / 55.0f;
                draw_rotated_sprite(4096.0f, pos, pivot, pivot, angle, 64, 64,
                                    (long)GetFrameTex(GetIconFrame(HUD_ICON_CONTINUE, 1)));
            }
            break;
        }
        /* Only the second part of its text: what is after the bytes 1. */
        case FREEZE_CARD_REMOVED: {
            char *text;
            u8 *p;

            if (mode_freeze_info.frames <= 0) {
                break;
            }
            text = libc_strncpy((void *)SCRATCHPAD, msg_string(TEXT_CARD_REMOVED), 1024);
            p = (u8 *)SCRATCHPAD;
            while (*p >= 2) {
                p++;
            }
            if (*p == 1) {
                do {
                    *p++ = 0;
                } while (*p == 1);
            }
            text = (char *)p;
            draw_message_box(text, 0, mode_freeze_info.open_timer != 0 ? 0 : TEXT_CONTINUE_CROSS, 0,
                             (FontWindow){0, g_screen_extent.height, 96, 416, 256, 104, 0, 0, 16,
                                          FONT_WINDOW_CENTER_X | FONT_WINDOW_MEASURE});
            break;
        }
        case FREEZE_SAVE_FAILED: {
            char *text;

            if (mode_freeze_info.frames <= 0) {
                break;
            }
            text = msg_string(mode_freeze_info.auto_save != 0 ? TEXT_CARD_AUTO_SAVE_FAILED : TEXT_CARD_SAVE_FAILED);
            draw_message_box(text, 0, mode_freeze_info.open_timer != 0 ? 0 : TEXT_CONTINUE_CROSS, 0,
                             (FontWindow){0, g_screen_extent.height, 96, 416, 256, 104, 0, 0, 16,
                                          FONT_WINDOW_CENTER_X | FONT_WINDOW_MEASURE});
            break;
        }
        /* Which text and which answers go with the question. Nothing is drawn while the card is being read. */
        case FREEZE_CARD: {
            char *text;
            s32 left;
            s32 right;
            s32 middle;
            s32 draw = 1;

            if (memory_card_request != 0) {
                break;
            }
            if (mode_freeze_info.frames <= 0) {
                break;
            }
            text = freeze_prompt_default_text;
            left = 0;
            middle = 0;
            right = 0;
            switch (mode_freeze_state) {
                case CARD_MENU_ASK_FORMAT:
                    left = TEXT_YES_CIRCLE;
                    right = TEXT_NO_TRIANGLE;
                    text = msg_string(TEXT_CARD_UNFORMATTED_A);
                    break;
                case CARD_MENU_NO_SAVE:
                    if (freeze_prompt_override_flag != 0) {
                        middle = TEXT_GO_BACK;
                        text = msg_string(TEXT_CARD_INSERT_WITH_SAVE);
                        break;
                    }
                    /* fall through */
                case CARD_MENU_ASK_CREATE:
                    left = TEXT_YES_CIRCLE;
                    right = TEXT_NO_TRIANGLE;
                    text = msg_string(TEXT_CARD_CREATE_SAVE);
                    break;
                case CARD_MENU_START_FORMAT:
                case CARD_MENU_FORMATTING:
                    text = msg_string(TEXT_CARD_FORMATTING);
                    break;
                case CARD_MENU_START_CREATE:
                case CARD_MENU_CREATING:
                    text = msg_string(TEXT_CARD_CREATING_SAVE);
                    break;
                case CARD_MENU_FORMAT_FAILED:
                    middle = TEXT_CONTINUE_CROSS;
                    text = msg_string(TEXT_CARD_FORMAT_FAILED);
                    break;
                case CARD_MENU_CREATE_FAILED:
                    middle = TEXT_CONTINUE_CROSS;
                    text = msg_string(TEXT_CARD_SAVE_FAILED);
                    break;
                case CARD_MENU_REMOVED:
                    middle = TEXT_CONTINUE_CROSS;
                    text = msg_string(TEXT_CARD_REMOVED);
                    if (mode_freeze_info.open_timer != 0) {
                        middle = 0;
                    }
                    break;
                case CARD_MENU_FULL:
                    if (freeze_prompt_override_flag != 0) {
                        middle = TEXT_GO_BACK;
                        text = msg_string(TEXT_CARD_INSERT_WITH_SAVE);
                    } else if (boot_level_active != 0) {
                        left = TEXT_YES_CROSS;
                        right = TEXT_NO_TRIANGLE;
                        sprintf(buf, freeze_prompt_number_format, msg_string(TEXT_CARD_FULL), 1, 1,
                                msg_string(TEXT_CONTINUE_ANYWAY));
                        text = buf;
                    } else {
                        middle = TEXT_GO_BACK;
                        text = msg_string(TEXT_CARD_FULL);
                    }
                    break;
                case CARD_MENU_SAVE_FAILED:
                    middle = TEXT_CONTINUE_CROSS;
                    text = msg_string(TEXT_CARD_AUTO_SAVE_FAILED);
                    break;
                case CARD_MENU_LOAD_FAILED:
                    middle = TEXT_CONTINUE_CROSS;
                    text = msg_string(TEXT_CARD_LOAD_FAILED);
                    break;
                case CARD_MENU_BEGIN_NO_SAVE:
                    left = TEXT_YES_CROSS;
                    right = TEXT_NO_TRIANGLE;
                    sprintf(buf, freeze_prompt_number_format, msg_string(TEXT_CARD_NO_SAVE_WARNING), 1, 1,
                            msg_string(TEXT_CONTINUE_ANYWAY));
                    text = buf;
                    break;
                case CARD_MENU_BEGIN_UNFORMATTED:
                    left = TEXT_YES_CROSS;
                    right = TEXT_NO_TRIANGLE;
                    text = msg_string(TEXT_CARD_UNFORMATTED_B);
                    break;
                case CARD_MENU_START:
                case CARD_MENU_CHECK_CARD:
                    if (boot_level_active != 0 && freeze_prompt_override_flag == 0) {
                        left = TEXT_YES_CROSS;
                        right = TEXT_NO_TRIANGLE;
                        text = msg_string(TEXT_CARD_MISSING_A);
                    } else if (pause_restart_reset_flag != 0) {
                        left = TEXT_YES_CIRCLE;
                        right = TEXT_NO_TRIANGLE;
                        text = msg_string(TEXT_CARD_MISSING_A);
                    } else if (freeze_prompt_override_flag == 0) {
                        middle = TEXT_GO_BACK;
                        text = msg_string(TEXT_CARD_MISSING_B);
                    } else {
                        middle = TEXT_GO_BACK;
                        text = msg_string(TEXT_CARD_INSERT_WITH_SAVE);
                    }
                    break;
                case CARD_MENU_UNFORMATTED:
                    middle = TEXT_GO_BACK;
                    text = msg_string(TEXT_CARD_INSERT_WITH_SAVE);
                    break;
                case CARD_MENU_FORMATTED:
                case CARD_MENU_LOOK_FOR_SAVE:
                case CARD_MENU_LOOKING:
                case CARD_MENU_HAS_SAVE:
                    draw = 0;
                    break;
            }
            if (draw) {
                draw_message_box(text, left, middle, right,
                                 (FontWindow){0, g_screen_extent.height, 96, 416, 256, 104, 0, 0, 16,
                                              FONT_WINDOW_CENTER_X | FONT_WINDOW_MEASURE});
            }
            break;
        }
        /* The text and the answers of the step. */
        case FREEZE_VIDEO_MODE: {
            FontWindow box;
            s32 text_colour;
            s32 button_colour;
            s32 id;
            f32 alpha;

            box = freeze_choice_text_region;
            alpha = 1.0f - (f32)mode_freeze_info.open_timer / (f32)scale_game_frame_count(OPEN_FRAMES);
            DrawUIFrame(100, 300, 96, 416, (s32)(alpha * BOX_ALPHA));
            text_colour = FastTweenColor(freeze_text_fade_color_start, freeze_text_fade_color_end, alpha);
            button_colour = FastTweenColor(MENU_SELECTED_COLOUR_CLEAR, MENU_SELECTED_COLOUR, alpha);
            switch (mode_freeze_info.step) {
                case VIDEO_BOX_OPENS:
                case VIDEO_ASKS_TO_TRY:
                    FontPrintCenter(202, 280, button_colour, msg_string(TEXT_YES_CROSS), -1);
                    FontPrintCenter(309, 280, button_colour, msg_string(TEXT_NO_TRIANGLE), -1);
                    id = TEXT_60HZ_WARNING;
                    break;
                case VIDEO_ASKS_TO_KEEP:
                    FontPrintCenter(202, 280, button_colour, msg_string(TEXT_YES_CROSS), -1);
                    FontPrintCenter(309, 280, button_colour, msg_string(TEXT_NO_TRIANGLE), -1);
                    id = TEXT_60HZ_KEEP;
                    break;
                case VIDEO_IS_BACK:
                    FontPrintCenter(256, 280, button_colour, msg_string(TEXT_CONTINUE_CROSS), -1);
                    id = TEXT_50HZ_RESTORED;
                    break;
                default:
                    id = 0;
                    break;
            }
            if (id != 0) {
                ((void (*)(FontWindow *, long, char *, s32, s32, u8 *))FontPrintWindow)(
                    &box, text_colour, msg_string(id), -1, GetEffectTex(EFFECT_TEXTURE_FONT), normal_font_metrics);
            }
            break;
        }
        /* The box grows, then its text gets its colour. A small box asks whether to quit; the large one after the
           last lap tells the place, the time and the score. */
        case FREEZE_RACE: {
            char line[64];
            s32 pulse;
            s32 text_colour;
            s32 record_colour;
            s32 no_record_colour;
            s32 best_time;
            s32 best_score;
            s32 minute;
            s32 rest;
            s32 second;
            s32 minutes;
            s32 seconds;
            s32 hundredths;
            s32 place;
            f32 scale;
            f32 flash;

            pulse = box_pulse_colour();
            scale = (f32)mode_freeze_info.box_size * (1.0f / RACE_BOX_STEPS);
            if (scale > 1.0f) {
                scale = 1.0f;
            } else if (scale < 0.1f) {
                scale = 0.1f;
            }
            text_colour = freeze_box_text_color;
            record_colour = freeze_box_record_color;
            no_record_colour = freeze_box_no_record_color;
            if (mode_freeze_info.text_flash != 0) {
                flash = (f32)mode_freeze_info.text_flash * (1.0f / RACE_BOX_STEPS);
                if (flash > 1.0f) {
                    flash = 1.0f;
                } else if (flash < 0.0f) {
                    flash = 0.0f;
                }
                text_colour = FastTweenColor(freeze_box_text_color, freeze_box_text_flash_color, flash);
                record_colour = FastTweenColor(freeze_box_record_color, freeze_box_record_flash_color, flash);
                no_record_colour = FastTweenColor(freeze_box_no_record_color, freeze_box_no_record_flash_color, flash);
            }
            if (g_hero.race_lap < RACE_LAPS) {
                draw_outlined_rect(
                    freeze_short_box_center_y - truncate_float_to_s32((f32)freeze_short_box_half_height * scale),
                    freeze_short_box_center_y + truncate_float_to_s32((f32)freeze_short_box_half_height * scale),
                    freeze_short_box_center_x - truncate_float_to_s32((f32)freeze_short_box_half_width * scale),
                    freeze_short_box_center_x + truncate_float_to_s32((f32)freeze_short_box_half_width * scale), pulse);
                FontPrintCenter(256, freeze_short_box_text_y, text_colour, msg_string(TEXT_QUIT_RACE), -1);
                FontPrintCenter(256, freeze_short_box_text_y + 24, text_colour, msg_string(TEXT_CONTINUE_CIRCLE), -1);
                FontPrintCenter(256, freeze_short_box_text_y + 48, text_colour, msg_string(TEXT_QUIT_CROSS), -1);
            } else {
                draw_outlined_rect(
                    freeze_long_box_center_y - truncate_float_to_s32((f32)freeze_long_box_half_height * scale),
                    freeze_long_box_center_y + truncate_float_to_s32((f32)freeze_long_box_half_height * scale),
                    freeze_long_box_center_x - truncate_float_to_s32((f32)freeze_long_box_half_width * scale),
                    freeze_long_box_center_x + truncate_float_to_s32((f32)freeze_long_box_half_width * scale), pulse);
                place = g_hero.race_position - 1;
                if (!(place < 5)) {
                    place = 4;
                }
                sprintf(line, freeze_rank_line_format, msg_string(place + TEXT_PLACE_FIRST), msg_string(TEXT_PLACE));
                if (g_hero.race_position == 1) {
                    FontPrintCenter(256, freeze_long_box_text_y, record_colour, line, -1);
                } else {
                    FontPrintCenter(256, freeze_long_box_text_y, no_record_colour, line, -1);
                }
                best_time = race_best_times[(g_current_level_index ^ LEVEL_KALEBO3) ? 0 : 1];
                if (best_time == g_hero.race_time_frames) {
                    minute = pal_mode ? 60 * 50 : 60 * 60;
                    second = minute / 60;
                    minutes = best_time / minute;
                    rest = best_time - minutes * minute;
                    seconds = rest / second;
                    hundredths = (rest - seconds * second) * 100 / second;
                    sprintf(line, freeze_text_line_format, msg_string(TEXT_NEW_BEST_TIME));
                    FontPrintCenter(256, freeze_long_box_text_y + 38, record_colour, line, -1);
                    sprintf(line, freeze_race_time_format, minutes, seconds, hundredths);
                    FontPrintCenter(256, freeze_long_box_text_y + 58, record_colour, line, -1);
                } else {
                    sprintf(line, freeze_text_line_format, msg_string(TEXT_NO_NEW_TIME));
                    FontPrintCenter(256, freeze_long_box_text_y + 48, no_record_colour, line, -1);
                }
                best_score = race_best_records[(g_current_level_index ^ LEVEL_KALEBO3) ? 0 : 1];
                if (best_score != 0 && best_score == g_hero.race_score) {
                    sprintf(line, freeze_text_line_format, msg_string(TEXT_NEW_HIGH_SCORE));
                    FontPrintCenter(256, freeze_long_box_text_y + 86, record_colour, line, -1);
                    sprintf(line, freeze_record_value_format, g_hero.race_score);
                    FontPrintCenter(256, freeze_long_box_text_y + 106, record_colour, line, -1);
                } else {
                    sprintf(line, freeze_text_line_format, msg_string(TEXT_NO_NEW_SCORE));
                    FontPrintCenter(256, freeze_long_box_text_y + 96, no_record_colour, line, -1);
                }
                FontPrintCenter(256, freeze_long_box_text_y + 144, text_colour, msg_string(TEXT_CONTINUE_CIRCLE), -1);
                FontPrintCenter(256, freeze_long_box_text_y + 168, text_colour, msg_string(TEXT_QUIT_CROSS), -1);
            }
            break;
        }
        /* Only the title. */
        case FREEZE_TITLE_ONLY:
            draw_outlined_rect(100, 160, 176, 336, box_pulse_colour());
            FontPrintCenter(256, 122, MESSAGE_TITLE_COLOUR, mode_freeze_info.title, -1);
            break;
        /* The title and two lines. */
        default: {
            s32 pulse;

            pulse = box_pulse_colour();
            draw_outlined_rect(80, freeze_box_line2_y + 26, 176, 336, pulse);
            if (mode_freeze_info.title != 0) {
                FontPrintCenter(256, 90, MESSAGE_TITLE_COLOUR, mode_freeze_info.title, -1);
            }
            if (mode_freeze_info.line1 != 0) {
                FontPrintCenter(256, freeze_box_line1_y, MENU_TEXT_COLOUR, mode_freeze_info.line1, -1);
            }
            if (mode_freeze_info.line2 != 0) {
                FontPrintCenter(256, freeze_box_line2_y, MENU_TEXT_COLOUR, mode_freeze_info.line2, -1);
            }
            break;
        }
    }
    DoGifPaging();
}

extern int pad0_pressed;
extern int menu_system_next_page;
extern int occl_fallback_mode MACRO_ADDR;
extern int rilgar_hoverboard_races_finished MACRO_ADDR;
extern int kalebo3_hoverboard_races_finished MACRO_ADDR;
extern int memory_card_save_requests;
extern int space_load_level MACRO_ADDR;
extern int space_load_pending MACRO_ADDR;
extern int frame_drawing_stops MACRO_ADDR;
extern short screen_globals_base[];
extern unsigned char requested_video_mode[4] MACRO_ADDR;
extern MemoryCardState memory_card_state;
extern PadState g_controller_state;
extern u8 race_quit_noop_vectors[];

/* The player neither saves nor loads any more. */
static __inline__ void forget_card_request(void) {
    int flags = mode_freeze_flags;
    flags &= ~CARD_FLAG_SAVE;
    flags &= ~CARD_FLAG_LOAD;
    mode_freeze_flags = flags;
}

/* The player said no to a question of the memory card. */
static __inline__ void refuse_card_question(void) {
    int flags = mode_freeze_flags;
    flags |= CARD_FLAG_NO;
    flags &= ~CARD_FLAG_SAVE;
    flags &= ~CARD_FLAG_LOAD;
    mode_freeze_flags = flags;
}

/* KEPT: the same as refuse_card_question in another order, for the new game that starts without a save. */
static __inline__ void forget_and_refuse(void) {
    int flags = mode_freeze_flags;
    flags &= ~CARD_FLAG_SAVE;
    flags &= ~CARD_FLAG_LOAD;
    flags |= CARD_FLAG_NO;
    mode_freeze_flags = flags;
}

/* The player has read the message that something went wrong with the card. */
static __inline__ void close_card_message(void) {
    int flags = mode_freeze_flags;
    flags &= ~CARD_FLAG_MESSAGE;
    flags &= ~CARD_FLAG_AUTO_SAVE_FAILED;
    flags &= ~CARD_FLAG_SAVE;
    flags &= ~CARD_FLAG_LOAD;
    mode_freeze_flags = flags;
}

/* One step of the screen while the game stands still: counts its timers and reacts to the buttons.
   KEPT: each case has its own variable for the buttons; with one for all the game uses other registers. */
void update_mode_freeze(void) {
    FreezeScreen *screen;
    FreezeScreen *opened;
    int frames;
    int value; /* KEPT: the step of the race box, and then the handle of a number on the screen. */

    ((int (*)(void))sound_update)();
    screen = &mode_freeze_info;
    if (screen->open_timer != 0) {
        screen->open_timer--;
    }
    if (screen->card_timer != 0) {
        screen->card_timer--;
    }
    switch (mode_freeze_info.reason) {
        /* Cross goes on after 120 frames; the text for that shows up from 90 on. On Novalis the game saves then. */
        case FREEZE_SAVE_ICON:
            mode_freeze_info.frames++;
            frames = scale_game_frame_count(90);
            if (frames < mode_freeze_info.frames && mode_freeze_info.button_timer != 0) {
                mode_freeze_info.button_timer--;
            }
            opened = &mode_freeze_info;
            frames = scale_game_frame_count(120);
            if (frames < opened->frames && (pad0_pressed & PAD_CROSS)) {
                g_game_mode = GAME_MODE_PLAY;
                if (g_current_level_index == LEVEL_NOVALIS) {
                    memcard_Save(0, -1);
                }
            }
            break;
        /* Cross goes on to challenge mode without a save. */
        case FREEZE_SAVE_FAILED:
            mode_freeze_info.frames++;
            frames = scale_game_frame_count(OPEN_FRAMES);
            if (frames < mode_freeze_info.frames && mode_freeze_info.button_timer != 0) {
                mode_freeze_info.button_timer--;
            }
            if (mode_freeze_info.button_timer == 0 && (pad0_pressed & PAD_CROSS)) {
                mode_freeze_flags &= ~CARD_FLAG_MESSAGE;
                memory_card_save_requests = 0;
                start_challenge_mode(-1);
                request_space_load(0);
                screen_globals_base[0] = 1;
            }
            break;
        /* The same when the card is gone. */
        case FREEZE_CARD_REMOVED:
            mode_freeze_info.frames++;
            frames = scale_game_frame_count(OPEN_FRAMES);
            if (frames < mode_freeze_info.frames && mode_freeze_info.button_timer != 0) {
                mode_freeze_info.button_timer--;
            }
            if (mode_freeze_info.button_timer == 0 && (pad0_pressed & PAD_CROSS)) {
                memory_card_save_requests = 0;
                start_challenge_mode(-1);
                request_space_load(0);
                screen_globals_base[0] = 1;
            }
            break;
        /* Triangle leaves Giant Clank, Cross goes on. */
        case FREEZE_LEAVE_GIANT_CLANK: {
            int pressed = pad0_pressed;
            if (pressed & PAD_TRIANGLE) {
                Hero *hero = &g_hero;
                Moby *moby = hero->moby;
                moby->visible = 0;
                moby->collision = 0;
                moby->flags |= MOBY_HIDDEN;
                Profile_Mark();
                noop_callback_k(hero->saved_pos_rot, hero->saved_pos_rot + 16, 0, 1);
                g_game_mode = GAME_MODE_PLAY;
            } else if (pressed & PAD_CROSS) {
                g_game_mode = GAME_MODE_PLAY;
            }
            break;
        }
        /* 60 Hz, or back to 50. The first question may be refused. Without an answer to the second one within 600
           frames the picture goes back to 50 Hz. */
        case FREEZE_VIDEO_MODE:
            switch (mode_freeze_info.step) {
                case VIDEO_BOX_OPENS:
                    if (mode_freeze_info.open_timer == 0) {
                        mode_freeze_info.step = VIDEO_ASKS_TO_TRY;
                    }
                    break;
                case VIDEO_ASKS_TO_TRY: {
                    int pressed = pad0_pressed;
                    if (pressed & PAD_TRIANGLE) {
                        g_game_mode = mode_freeze_info.mode_before;
                    } else if (pressed & PAD_CROSS) {
                        FadeToBlack(4);
                        requested_video_mode[0] = 0;
                        mode_freeze_info.step = VIDEO_ASKS_TO_KEEP;
                        mode_freeze_info.frames = scale_game_frame_count(600);
                    }
                    break;
                }
                case VIDEO_ASKS_TO_KEEP: {
                    int pressed;
                    if (mode_freeze_info.frames == 0 || --mode_freeze_info.frames == 0) {
                        mode_freeze_info.step = VIDEO_IS_BACK;
                        requested_video_mode[0] = 1;
                        break;
                    }
                    pressed = pad0_pressed;
                    if (pressed & PAD_TRIANGLE) {
                        FadeToBlack(4);
                        g_game_mode = mode_freeze_info.mode_before;
                        requested_video_mode[0] = 1;
                    } else if (pressed & PAD_CROSS) {
                        g_game_mode = mode_freeze_info.mode_before;
                        requested_video_mode[0] = 0;
                    }
                    break;
                }
                case VIDEO_IS_BACK:
                    if (pad0_pressed & PAD_CROSS) {
                        g_game_mode = mode_freeze_info.mode_before;
                    }
                    break;
                default:
                    g_game_mode = mode_freeze_info.mode_before;
                    break;
            }
            break;
        /* Triangle leaves the flight, Cross goes on. */
        case FREEZE_LEAVE_FLIGHT: {
            int pressed = pad0_pressed;
            occl_fallback_mode = OCCL_FALLBACK_OCTANT;
            if (pressed & PAD_TRIANGLE) {
                g_game_mode = GAME_MODE_PLAY;
                g_hero.ship_flags |= SHIP_IS_LEFT;
            } else if (pressed & PAD_CROSS) {
                g_game_mode = GAME_MODE_PLAY;
            }
            break;
        }
        case FREEZE_TITLE_ONLY: {
            int pressed = pad0_pressed;
            occl_fallback_mode = OCCL_FALLBACK_OCTANT;
            if (pressed & PAD_CROSS) {
                g_game_mode = GAME_MODE_PLAY;
            }
            break;
        }
        /* The box opens, waits for an answer and closes: first the text, then the box. Cross quits, Circle goes on;
           after the last lap that is a new race. */
        case FREEZE_RACE:
            switch (mode_freeze_info.step) {
                case RACE_BOX_OPENS:
                    if (mode_freeze_info.box_size < RACE_BOX_STEPS) {
                        mode_freeze_info.box_size++;
                    } else if (mode_freeze_info.text_flash < RACE_BOX_STEPS) {
                        mode_freeze_info.text_flash++;
                    } else {
                        mode_freeze_info.step = RACE_BOX_WAITS;
                    }
                    break;
                case RACE_BOX_WAITS: {
                    int pressed = pad0_pressed;
                    if (pressed & PAD_CROSS) {
                        mode_freeze_info.step = RACE_BOX_QUITS;
                    } else if (pressed & (PAD_START | PAD_CIRCLE)) {
                        mode_freeze_info.step = RACE_BOX_CONTINUES;
                    }
                    break;
                }
                case RACE_BOX_QUITS:
                case RACE_BOX_CONTINUES:
                    if (mode_freeze_info.text_flash != 0) {
                        mode_freeze_info.text_flash--;
                        break;
                    }
                    if (mode_freeze_info.box_size != 0) {
                        mode_freeze_info.box_size--;
                        break;
                    }
                    value = mode_freeze_info.step;
                    if (value == RACE_BOX_QUITS) {
                        Hero *hero = &g_hero;
                        value = hero->trick_hud_handle;
                        if (value != -1) {
                            set_hud_element_flags(value, 0);
                            hero->trick_hud_handle = -1;
                        }
                        decrement_resource_counter();
                        frames = scale_game_frame_count(4200);
                        if (frames < hero->control_mode_timer) {
                            if (g_current_level_index == LEVEL_RILGAR) {
                                rilgar_hoverboard_races_finished++;
                            } else if (g_current_level_index == LEVEL_KALEBO3) {
                                kalebo3_hoverboard_races_finished++;
                            }
                        }
                        g_game_mode = GAME_MODE_PLAY;
                        Music_QueueTrack(0, 8);
                        noop_callback_k(race_quit_noop_vectors, race_quit_noop_vectors + 16, 0, 1);
                        break;
                    }
                    g_game_mode = GAME_MODE_PLAY;
                    {
                        Hero *hero = &g_hero;
                        if (hero->race_lap >= RACE_LAPS) {
                            hero->race_lap--;
                            hero->race_prize_giver->command = RACE_AGAIN;
                        }
                    }
                    break;
            }
            break;
        /* Not while the game looks at the card. The buttons count when button_timer is over; the no to the first two
           questions as soon as the box is open. The questions come from memcard_update_state. */
        case FREEZE_CARD:
            if (memory_card_state.card[0].request == CARD_REQUEST_CHECK) {
                break;
            }
            mode_freeze_info.frames++;
            frames = scale_game_frame_count(OPEN_FRAMES);
            if (frames < mode_freeze_info.frames && mode_freeze_info.button_timer != 0) {
                mode_freeze_info.button_timer--;
            }
            switch (mode_freeze_state) {
                /* Cross: read. */
                case CARD_MENU_REMOVED:
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & PAD_CROSS)) {
                        mode_freeze_flags &= ~CARD_FLAG_REMOVED;
                        g_game_mode = mode_freeze_info.mode_before;
                    }
                    break;
                /* Circle: format it. Triangle: no. */
                case CARD_MENU_ASK_FORMAT:
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & PAD_CIRCLE)) {
                        mode_freeze_flags |= CARD_FLAG_FORMAT;
                        break;
                    }
                    if (mode_freeze_info.open_timer == 0 && (pad0_pressed & PAD_TRIANGLE)) {
                        refuse_card_question();
                        if (boot_level_active == 0) {
                            g_game_mode = mode_freeze_info.mode_before;
                        }
                    }
                    break;
                /* Circle: make a save. Triangle: no. */
                case CARD_MENU_ASK_CREATE:
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & PAD_CIRCLE)) {
                        mode_freeze_flags |= CARD_FLAG_CREATE;
                        break;
                    }
                    if (mode_freeze_info.open_timer == 0 && (pad0_pressed & PAD_TRIANGLE)) {
                        refuse_card_question();
                        if (boot_level_active == 0) {
                            g_game_mode = mode_freeze_info.mode_before;
                        }
                    }
                    break;
                /* Cross: read. In a level the game starts again from the boot level. */
                case CARD_MENU_LOAD_FAILED:
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & PAD_CROSS)) {
                        close_card_message();
                        if (boot_level_active != 0) {
                            g_game_mode = mode_freeze_info.mode_before;
                        } else {
                            memory_card_state.save_requests = 0;
                            space_load_level = -1;
                            space_load_pending = 1;
                            frame_drawing_stops = 1;
                        }
                    }
                    break;
                case CARD_MENU_FORMAT_FAILED:
                case CARD_MENU_CREATE_FAILED:
                case CARD_MENU_SAVE_FAILED:
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & PAD_CROSS)) {
                        g_game_mode = mode_freeze_info.mode_before;
                        close_card_message();
                    }
                    break;
                /* Done: on to the page of the menu that was asked for. */
                case CARD_MENU_READY:
                case CARD_MENU_HAS_SAVE:
                    g_game_mode = mode_freeze_info.mode_before;
                    menu_system_next_page = mode_freeze_info.page;
                    break;
                case CARD_MENU_NO_SAVE:
                    if (freeze_prompt_override_flag == 0) {
                        break;
                    }
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & PAD_TRIANGLE)) {
                        forget_card_request();
                        g_game_mode = mode_freeze_info.mode_before;
                    }
                    break;
                /* At the start of the game Cross plays without a save. Else as below. */
                case CARD_MENU_FULL: {
                    int pressed;
                    if (boot_level_active != 0 && freeze_prompt_override_flag == 0) {
                        if (mode_freeze_info.button_timer != 0) {
                            break;
                        }
                        pressed = pad0_pressed;
                        if (pressed & PAD_CROSS) {
                            memcard_restore_new_game();
                            forget_and_refuse();
                            request_space_load(0);
                            screen_globals_base[0] = 1;
                            break;
                        }
                        if (pressed & PAD_TRIANGLE) {
                            forget_card_request();
                            g_game_mode = mode_freeze_info.mode_before;
                        }
                        break;
                    }
                    /* fall through */
                }
                /* Triangle goes back. */
                case CARD_MENU_START:
                case CARD_MENU_UNFORMATTED:
                    if (mode_freeze_info.button_timer == 0 && (pad0_pressed & PAD_TRIANGLE)) {
                        forget_card_request();
                        g_game_mode = mode_freeze_info.mode_before;
                    }
                    break;
                /* Cross plays without a save, Triangle goes back. */
                case CARD_MENU_BEGIN_UNFORMATTED:
                case CARD_MENU_BEGIN_NO_SAVE: {
                    int pressed;
                    if (mode_freeze_info.button_timer != 0) {
                        break;
                    }
                    pressed = pad0_pressed;
                    if (pressed & PAD_CROSS) {
                        memcard_restore_new_game();
                        forget_and_refuse();
                        request_space_load(0);
                        screen_globals_base[0] = 1;
                        break;
                    }
                    if (pressed & PAD_TRIANGLE) {
                        mode_freeze_flags |= CARD_FLAG_NO;
                        g_game_mode = mode_freeze_info.mode_before;
                    }
                    break;
                }
                /* No card. At the start of the game Cross plays without a save; before challenge mode Circle starts
                   it without one. Triangle goes back. */
                case CARD_MENU_CHECK_CARD:
                    if (boot_level_active != 0) {
                        if (freeze_prompt_override_flag == 0) {
                            PadState *pad;

                            if (mode_freeze_info.button_timer != 0) {
                                break;
                            }
                            pad = &g_controller_state;
                            if (pad->pressed & PAD_CROSS) {
                                memcard_restore_new_game();
                                forget_card_request();
                                request_space_load(0);
                                screen_globals_base[0] = 1;
                            }
                            if (mode_freeze_info.button_timer != 0) {
                                break;
                            }
                            if (pad->pressed & PAD_TRIANGLE) {
                                refuse_card_question();
                                g_game_mode = mode_freeze_info.mode_before;
                            }
                            break;
                        }
                    } else if (pause_restart_reset_flag != 0) {
                        int pressed;

                        if (mode_freeze_info.button_timer != 0) {
                            break;
                        }
                        pressed = pad0_pressed;
                        if (pressed & PAD_TRIANGLE) {
                            g_game_mode = mode_freeze_info.mode_before;
                            refuse_card_question();
                        }
                        if (pressed & PAD_CIRCLE) {
                            start_challenge_mode(-1);
                            request_space_load(0);
                            screen_globals_base[0] = 1;
                        }
                        break;
                    }
                    if (mode_freeze_info.button_timer != 0) {
                        break;
                    }
                    if (pad0_pressed & PAD_TRIANGLE) {
                        refuse_card_question();
                        g_game_mode = mode_freeze_info.mode_before;
                    }
                    break;
                /* At the start of the game there is nothing more to ask. */
                case CARD_MENU_FORMATTED:
                    if (boot_level_active == 0 || (mode_freeze_flags & (CARD_FLAG_SAVE | CARD_FLAG_LOAD)) != 0) {
                        break;
                    }
                    g_game_mode = mode_freeze_info.mode_before;
                    break;
            }
            break;
    }
    /* The menu is over: the sounds and the music go on. */
    if ((unsigned int)(g_game_mode - GAME_MODE_MENU) >= 2) {
        snd_ContinueAllSoundsInGroup(29);
        music_Unpause();
        snd_FlushSoundCommands();
    }
}
