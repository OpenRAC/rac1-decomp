#if defined(VERSION_US)
extern char freeze_place_line_format[] __asm__("D_U_0015F560");
extern char freeze_place_first_format[] __asm__("D_U_0015F568");
extern char freeze_place_second_format[] __asm__("D_U_0015F570");
extern char freeze_place_third_format[] __asm__("D_U_0015F578");
extern char freeze_place_other_format[] __asm__("D_U_0015F580");
/* The tools do not find the place of this one here. */
#undef freeze_prompt_number_format
#define freeze_prompt_number_format D_U_0015F550
extern char freeze_prompt_number_format[];
/* Where the text goes: of the message about the save icon, and of the question about the video mode. */
extern FontWindow freeze_save_icon_window __asm__("D_U_001E78F0");
extern FontWindow freeze_video_mode_window __asm__("D_U_001E7908");
#else
extern FontWindow freeze_save_icon_window __asm__("D_E1_001E77F0");
extern FontWindow freeze_video_mode_window __asm__("D_E1_001E7808");
#endif
/* The US and PAL v1.00 version. The shared one, in src/game/gameplay/freeze.c, says what it does. */
void draw_freeze_message_box(void) {
    char buf[512];

    SetupGifPaging(0);
    switch (mode_freeze_info.reason) {
        /* Two parts of one text, with the turning icon between them. */
        case FREEZE_SAVE_ICON: {
            f32 alpha;

            alpha = 1.0f - (f32)mode_freeze_info.open_timer / (f32)scale_game_frame_count(30);
            DrawUIFrame(80, 340, 96, 416, (s32)(alpha * 80.0f));
            {
                FontWindow box = freeze_save_icon_window;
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
                ((void (*)(FontWindow *, long, char *, s32, s32, u8 *))FontPrintWindow)(
                    &box, colour, (char *)SCRATCHPAD, -1, GetEffectTex(1), normal_font_metrics);
                pivot = 272.0f;
                box.flags |= FONT_WINDOW_MEASURE;
                y = box.y;
                y += box.text_height;
                ((void (*)(FontWindow *, long, char *, s32, s32, u8 *))FontPrintWindow)(
                    &box, colour, (char *)p, -1, GetEffectTex(1), normal_font_metrics);
                box.flags ^= FONT_WINDOW_MEASURE;
                box.y = 310 - box.text_height;
                ((void (*)(FontWindow *, long, char *, s32, s32, u8 *))FontPrintWindow)(
                    &box, colour, (char *)p, -1, GetEffectTex(1), normal_font_metrics);
                button_colour =
                    FastTweenColor(MENU_SELECTED_COLOUR_CLEAR, MENU_SELECTED_COLOUR,
                                   1.0f - (f32)mode_freeze_info.button_timer / (f32)scale_game_frame_count(30));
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
        /* Which text and which answers go with the question. */
        case FREEZE_CARD: {
            char *text;
            s32 left;
            s32 right;
            s32 middle;
            s32 f;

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
                    if (!(mode_freeze_flags & CARD_FLAG_SAVE)) {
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
                case CARD_MENU_LOOK_FOR_SAVE:
                case CARD_MENU_LOOKING:
                    text = msg_string(TEXT_CARD_READING);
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
                    if (mode_freeze_flags & CARD_FLAG_LOAD) {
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
#if defined(VERSION_US)
                    if (boot_level_active != 0 && (mode_freeze_flags & CARD_FLAG_SAVE)) {
                        left = TEXT_YES_CROSS;
                        right = TEXT_NO_TRIANGLE;
                        text = msg_string(TEXT_CARD_MISSING_A);
                    } else {
                        middle = TEXT_GO_BACK;
                        text = msg_string(TEXT_CARD_MISSING_B);
                    }
#else
                    f = mode_freeze_flags;
                    if (boot_level_active != 0 && (f & CARD_FLAG_SAVE)) {
                        left = TEXT_YES_CROSS;
                        right = TEXT_NO_TRIANGLE;
                        text = msg_string(TEXT_CARD_MISSING_A);
                    } else if (f & CARD_FLAG_LOAD) {
                        middle = TEXT_GO_BACK;
                        text = msg_string(TEXT_CARD_INSERT_WITH_SAVE);
                    } else {
                        middle = TEXT_GO_BACK;
                        text = msg_string(TEXT_CARD_MISSING_B);
                    }
#endif
                    break;
                case CARD_MENU_UNFORMATTED:
                    middle = TEXT_GO_BACK;
                    sprintf(buf, freeze_prompt_number_format, msg_string(TEXT_CARD_UNFORMATTED), 1, 1,
                            msg_string(TEXT_CARD_INSERT_WITH_SAVE));
                    text = buf;
                    break;
            }
            draw_message_box(text, left, middle, right,
                             (FontWindow){0, g_screen_extent.height, 96, 416, 256, 104, 0, 0, 16,
                                          FONT_WINDOW_CENTER_X | FONT_WINDOW_MEASURE});
            break;
        }
        /* The text and the answers of the step. */
        case FREEZE_VIDEO_MODE: {
            FontWindow box;
            s32 text_colour;
            s32 button_colour;
            s32 id;
            f32 alpha;

            box = freeze_video_mode_window;
            alpha = 1.0f - (f32)mode_freeze_info.open_timer / (f32)scale_game_frame_count(30);
            DrawUIFrame(100, 300, 96, 416, (s32)(alpha * 80.0f));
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
                    &box, text_colour, msg_string(id), -1, GetEffectTex(1), normal_font_metrics);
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
            scale = (f32)mode_freeze_info.box_size * 0.125f;
            if (scale > 1.0f) {
                scale = 1.0f;
            } else if (scale < 0.1f) {
                scale = 0.1f;
            }
            text_colour = freeze_box_text_color;
            record_colour = freeze_box_record_color;
            no_record_colour = freeze_box_no_record_color;
            if (mode_freeze_info.text_flash != 0) {
                flash = (f32)mode_freeze_info.text_flash * 0.125f;
                if (flash > 1.0f) {
                    flash = 1.0f;
                } else if (flash < 0.0f) {
                    flash = 0.0f;
                }
                text_colour = FastTweenColor(freeze_box_text_color, freeze_box_text_flash_color, flash);
                record_colour = FastTweenColor(freeze_box_record_color, freeze_box_record_flash_color, flash);
                no_record_colour = FastTweenColor(freeze_box_no_record_color, freeze_box_no_record_flash_color, flash);
            }
            if (g_hero.race_lap < 3) {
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
#if defined(VERSION_US)
                /* four spaces and "place", and the "1st" goes over its start; then a space over the 0 behind that */
                sprintf(line, freeze_place_line_format, msg_string(TEXT_PLACE));
                if (g_hero.race_position == 1) {
                    sprintf(line, freeze_place_first_format, 1);
                } else if (g_hero.race_position == 2) {
                    sprintf(line, freeze_place_second_format, 2);
                } else if (g_hero.race_position == 3) {
                    sprintf(line, freeze_place_third_format, 3);
                } else {
                    sprintf(line, freeze_place_other_format, g_hero.race_position);
                }
                line[3] = ' ';
#else
                place = g_hero.race_position - 1;
                if (!(place < 5)) {
                    place = 4;
                }
                sprintf(line, freeze_rank_line_format, msg_string(place + TEXT_PLACE_FIRST), msg_string(TEXT_PLACE));
#endif
                if (g_hero.race_position == 1) {
                    FontPrintCenter(256, freeze_long_box_text_y, record_colour, line, -1);
                } else {
                    FontPrintCenter(256, freeze_long_box_text_y, no_record_colour, line, -1);
                }
                best_time = race_best_times[(g_current_level_index ^ LEVEL_KALEBO3) ? 0 : 1];
                if (best_time == g_hero.race_time_frames) {
                    minute = pal_mode ? 3000 : 3600;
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
