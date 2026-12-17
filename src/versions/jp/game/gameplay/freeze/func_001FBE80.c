extern unsigned char D_J_001DF1D0[];

/* The JP version. The shared one, in src/game/gameplay/freeze.c, says what it does. */
void draw_freeze_message_box(void) {
    char buf[512];

    emit_rgba_draw_packet(0, 0, 0, 48);
    if (((MessageBoxP *)mode_freeze_info)->unk2C != 0) {
        return;
    }
    SetupGifPaging(0);
    switch (((MessageBoxP *)mode_freeze_info)->state) {
        case 5: {
            f32 alpha;

            alpha = 1.0f - (f32)((MessageBoxP *)mode_freeze_info)->timer / (f32)scale_game_frame_count(30);
            DrawUIFrame(80, 340, 96, 416, (s32)(alpha * 80.0f));
            {
                struct TextRegionP box = freeze_info_text_region;
                u8 *p;
                s32 color;
                s32 tint;
                s32 y;
                s32 top;
                s32 mid;
                f32 pos;
                f32 angle;
                f32 pivot;

                color = FastTweenColor(freeze_text_fade_color_start, freeze_text_fade_color_end, alpha);
                libc_strncpy((void *)SCRATCHPAD, msg_string(HELP_SAVE_ICON), 0x400);
                p = (u8 *)SCRATCHPAD;
                while (*p >= 2) {
                    p++;
                }
                if (*p == 1) {
                    do {
                        *p++ = 0;
                    } while (*p == 1);
                }
                font_print_window_regular(&box, color, (char *)SCRATCHPAD, -1);
                pivot = 272.0f;
                box.flags |= 4;
                y = box.anchor_y;
                y += box.rendered_height;
                font_print_window_regular(&box, color, (char *)p, -1);
                box.flags ^= 4;
                box.anchor_y = 0x136 - box.rendered_height;
                font_print_window_regular(&box, color, (char *)p, -1);
                tint = FastTweenColor(0x20FFFF, 0x8020FFFF,
                                      1.0f - (f32)((MessageBoxP *)mode_freeze_info)->unk24 /
                                                 (f32)scale_game_frame_count(30));
                FontPrintCenter(0x100, 0x140, tint, msg_string(TEXT_CONTINUE_CIRCLE), -1);
                mid = (y + box.anchor_y) >> 1;
                VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4) | GS_DEPTH_ALWAYS);
                top = mid - 0x20;
                draw_hud_sprite(GetIconFrame(HUD_ICON_CONTINUE, 0), 224, top, 64, 64, 128);
                pos = (f32)(mid << 4);
                angle = (f32)(game_frame_counter % 55) * -DEG(360) / 55.0f;
                draw_rotated_sprite(4096.0f, pos, pivot, pivot, angle, 64, 64,
                                    GetFrameTex(GetIconFrame(HUD_ICON_CONTINUE, 1)));
            }
            break;
        }
        case 7: {
            char *text;
            u8 *p;

            if (((MessageBoxP *)mode_freeze_info)->unk20 <= 0) {
                break;
            }
            text = libc_strncpy((void *)SCRATCHPAD, msg_string(TEXT_CARD_REMOVED), 0x400);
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
            draw_box_p(text, 0, ((MessageBoxP *)mode_freeze_info)->timer != 0 ? 0 : TEXT_CONTINUE_CIRCLE, 0,
                       (struct TextRegionP){0, ((ScreenP *)g_screen_extent)->height, 96, 416, 0x100, 104, 0, 0, 16, 5});
            break;
        }
        case 8: {
            char *text;

            if (((MessageBoxP *)mode_freeze_info)->unk20 <= 0) {
                break;
            }
            text = msg_string(((MessageBoxP *)mode_freeze_info)->unk30 != 0 ? TEXT_CARD_AUTO_SAVE_FAILED
                                                                            : TEXT_CARD_SAVE_FAILED);
            draw_box_p(text, 0, ((MessageBoxP *)mode_freeze_info)->timer != 0 ? 0 : TEXT_CONTINUE_CIRCLE, 0,
                       (struct TextRegionP){0, ((ScreenP *)g_screen_extent)->height, 96, 416, 0x100, 104, 0, 0, 16, 5});
            break;
        }
        case 3: {
            char *text;
            s32 left;
            s32 right;
            s32 mid;
            s32 draw = 1;

            if (memory_card_request != 0) {
                break;
            }
            if (((MessageBoxP *)mode_freeze_info)->unk20 <= 0) {
                break;
            }
            text = freeze_prompt_default_text;
            left = 0;
            mid = 0;
            right = 0;
            switch (*(s32 *)&mode_freeze_state) {
                case CARD_MENU_ASK_FORMAT:
                    left = TEXT_YES_CIRCLE;
                    right = TEXT_NO_TRIANGLE;
                    text = msg_string(TEXT_CARD_UNFORMATTED_A);
                    break;
                case CARD_MENU_NO_SAVE:
                    if (freeze_prompt_override_flag != 0) {
                        mid = TEXT_GO_BACK;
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
                    mid = TEXT_CONTINUE_CIRCLE;
                    text = msg_string(TEXT_CARD_FORMAT_FAILED);
                    break;
                case CARD_MENU_CREATE_FAILED:
                    mid = TEXT_CONTINUE_CIRCLE;
                    text = msg_string(TEXT_CARD_SAVE_FAILED);
                    break;
                case CARD_MENU_REMOVED:
                    mid = TEXT_CONTINUE_CIRCLE;
                    text = msg_string(TEXT_CARD_REMOVED);
                    if (((MessageBoxP *)mode_freeze_info)->timer != 0) {
                        mid = 0;
                    }
                    break;
                case CARD_MENU_FULL:
                    if (freeze_prompt_override_flag != 0) {
                        mid = TEXT_GO_BACK;
                        text = msg_string(TEXT_CARD_INSERT_WITH_SAVE);
                    } else if (boot_level_active != 0) {
                        left = TEXT_YES_CIRCLE;
                        right = TEXT_NO_TRIANGLE;
                        sprintf(buf, freeze_prompt_number_format, msg_string(TEXT_CARD_FULL), 1, 1,
                                msg_string(TEXT_CONTINUE_ANYWAY));
                        text = buf;
                    } else {
                        mid = TEXT_GO_BACK;
                        text = msg_string(TEXT_CARD_FULL);
                    }
                    break;
                case CARD_MENU_SAVE_FAILED:
                    mid = TEXT_CONTINUE_CIRCLE;
                    text = msg_string(TEXT_CARD_AUTO_SAVE_FAILED);
                    break;
                case CARD_MENU_LOAD_FAILED:
                    mid = TEXT_CONTINUE_CIRCLE;
                    text = msg_string(TEXT_CARD_LOAD_FAILED);
                    break;
                case CARD_MENU_BEGIN_NO_SAVE:
                    left = TEXT_YES_CIRCLE;
                    right = TEXT_NO_TRIANGLE;
                    sprintf(buf, freeze_prompt_number_format, msg_string(TEXT_CARD_NO_SAVE_WARNING), 1, 1,
                            msg_string(TEXT_CONTINUE_ANYWAY));
                    text = buf;
                    break;
                case CARD_MENU_BEGIN_UNFORMATTED:
                    left = TEXT_YES_CIRCLE;
                    right = TEXT_NO_TRIANGLE;
                    text = msg_string(TEXT_CARD_UNFORMATTED_B);
                    break;
                case CARD_MENU_START:
                case CARD_MENU_CHECK_CARD:
                    if (boot_level_active != 0 && freeze_prompt_override_flag == 0) {
                        left = TEXT_YES_CIRCLE;
                        right = TEXT_NO_TRIANGLE;
                        text = msg_string(TEXT_CARD_MISSING_A);
                    } else if (pause_restart_reset_flag != 0) {
                        left = TEXT_YES_CIRCLE;
                        right = TEXT_NO_TRIANGLE;
                        text = msg_string(TEXT_CARD_MISSING_A);
                    } else if (freeze_prompt_override_flag != 0) {
                        mid = TEXT_GO_BACK;
                        text = msg_string(0x5289); /* a text we could not identify */
                    } else {
                        mid = TEXT_GO_BACK;
                        text = msg_string(TEXT_CARD_MISSING_B);
                    }
                    break;
                case CARD_MENU_UNFORMATTED:
                    mid = TEXT_GO_BACK;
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
                draw_box_p(
                    text, left, mid, right,
                    (struct TextRegionP){0, ((ScreenP *)g_screen_extent)->height, 96, 416, 0x100, 104, 0, 0, 16, 5});
            }
            break;
        }
        case 6: {
            struct TextRegionP box;
            s32 text_color;
            s32 button_color;
            s32 id;
            f32 alpha;

            box = freeze_choice_text_region;
            alpha = 1.0f - (f32)((MessageBoxP *)mode_freeze_info)->timer / (f32)scale_game_frame_count(30);
            DrawUIFrame(100, 300, 96, 416, (s32)(alpha * 80.0f));
            text_color = FastTweenColor(freeze_text_fade_color_start, freeze_text_fade_color_end, alpha);
            button_color = FastTweenColor(0x20FFFF, 0x8020FFFF, alpha);
            switch (((MessageBoxP *)mode_freeze_info)->choice) {
                case 0:
                case 1:
                    FontPrintCenter(202, 280, button_color, msg_string(TEXT_YES_CIRCLE), -1);
                    FontPrintCenter(309, 280, button_color, msg_string(TEXT_NO_TRIANGLE), -1);
                    id = TEXT_60HZ_WARNING;
                    break;
                case 2:
                    FontPrintCenter(202, 280, button_color, msg_string(TEXT_YES_CIRCLE), -1);
                    FontPrintCenter(309, 280, button_color, msg_string(TEXT_NO_TRIANGLE), -1);
                    id = TEXT_60HZ_KEEP;
                    break;
                case 3:
                    FontPrintCenter(0x100, 280, button_color, msg_string(TEXT_CONTINUE_CIRCLE), -1);
                    id = TEXT_50HZ_RESTORED;
                    break;
                default:
                    id = 0;
                    break;
            }
            if (id != 0) {
                ((void (*)(struct TextRegionP *, long, char *, s32, s32, u8 *))FontPrintWindow)(
                    &box, text_color, msg_string(id), -1, GetEffectTex(1), D_J_001DF1D0);
            }
            break;
        }
        case 0: {
            char line[64];
            s32 pulse;
            s32 c1;
            s32 c2;
            s32 c3;
            s32 best;
            s32 record;
            s32 unit;
            s32 rem;
            s32 per;
            s32 min;
            s32 sec;
            s32 hund;
            s32 sel;
            f32 scale;
            f32 f;

            pulse = FastTweenColor(freeze_box_pulse_color_a, freeze_box_pulse_color_b,
                                   FastSin((f32)(game_frame_counter % freeze_box_pulse_period) /
                                               IntToFloat(freeze_box_pulse_period) * 6.28318f -
                                           3.14159f) *
                                           0.5f +
                                       0.5f);
            scale = (f32)((MessageBoxP *)mode_freeze_info)->unk20 * 0.125f;
            if (scale > 1.0f) {
                scale = 1.0f;
            } else if (scale < 0.1f) {
                scale = 0.1f;
            }
            c1 = freeze_box_text_color;
            c2 = freeze_box_record_color;
            c3 = freeze_box_no_record_color;
            if (((MessageBoxP *)mode_freeze_info)->unk24 != 0) {
                f = (f32)((MessageBoxP *)mode_freeze_info)->unk24 * 0.125f;
                if (f > 1.0f) {
                    f = 1.0f;
                } else if (f < 0.0f) {
                    f = 0.0f;
                }
                c1 = FastTweenColor(freeze_box_text_color, freeze_box_text_flash_color, f);
                c2 = FastTweenColor(freeze_box_record_color, freeze_box_record_flash_color, f);
                c3 = FastTweenColor(freeze_box_no_record_color, freeze_box_no_record_flash_color, f);
            }
            if (((Hero *)g_hero)->race_lap < 3) {
                draw_outlined_rect(
                    freeze_short_box_center_y - truncate_float_to_s32((f32)freeze_short_box_half_height * scale),
                    freeze_short_box_center_y + truncate_float_to_s32((f32)freeze_short_box_half_height * scale),
                    freeze_short_box_center_x - truncate_float_to_s32((f32)freeze_short_box_half_width * scale),
                    freeze_short_box_center_x + truncate_float_to_s32((f32)freeze_short_box_half_width * scale), pulse);
                FontPrintCenter(0x100, freeze_short_box_text_y, c1, msg_string(TEXT_QUIT_RACE), -1);
                {
                    char *c = msg_string(TEXT_NO_TRIANGLE);
                    ((char *(*)(char *, void *))libc_strcpy)(buf, msg_string(TEXT_CONTINUE_CIRCLE));
                    buf[2] = *c;
                    FontPrintCenter(0x100, freeze_short_box_text_y + 0x18, c1, buf + 2, -1);
                    msg_string(TEXT_CONTINUE_CIRCLE);
                    libc_strcpy(buf + 2, msg_string(TEXT_QUIT_CROSS));
                    FontPrintCenter(0x100, freeze_short_box_text_y + 0x30, c1, buf, -1);
                }
            } else {
                draw_outlined_rect(
                    freeze_long_box_center_y - truncate_float_to_s32((f32)freeze_long_box_half_height * scale),
                    freeze_long_box_center_y + truncate_float_to_s32((f32)freeze_long_box_half_height * scale),
                    freeze_long_box_center_x - truncate_float_to_s32((f32)freeze_long_box_half_width * scale),
                    freeze_long_box_center_x + truncate_float_to_s32((f32)freeze_long_box_half_width * scale), pulse);
                sel = ((Hero *)g_hero)->race_position - 1;
                if (!(sel < 5)) {
                    sel = 4;
                }
                sprintf(line, freeze_rank_line_format, msg_string(sel + TEXT_PLACE_FIRST), msg_string(TEXT_PLACE));
                if (((Hero *)g_hero)->race_position == 1) {
                    FontPrintCenter(0x100, freeze_long_box_text_y, c2, line, -1);
                } else {
                    FontPrintCenter(0x100, freeze_long_box_text_y, c3, line, -1);
                }
                best = race_best_times[(g_current_level_index ^ 0x10) ? 0 : 1];
                if (best == ((Hero *)g_hero)->race_time_frames) {
                    unit = pal_mode ? 3000 : 3600;
                    per = unit / 60;
                    min = best / unit;
                    rem = best - min * unit;
                    sec = rem / per;
                    hund = (rem - sec * per) * 100 / per;
                    sprintf(line, freeze_text_line_format, msg_string(TEXT_NEW_BEST_TIME));
                    FontPrintCenter(0x100, freeze_long_box_text_y + 0x26, c2, line, -1);
                    sprintf(line, freeze_race_time_format, min, sec, hund);
                    FontPrintCenter(0x100, freeze_long_box_text_y + 0x3A, c2, line, -1);
                } else {
                    sprintf(line, freeze_text_line_format, msg_string(TEXT_NO_NEW_TIME));
                    FontPrintCenter(0x100, freeze_long_box_text_y + 0x30, c3, line, -1);
                }
                record = race_best_records[(g_current_level_index ^ 0x10) ? 0 : 1];
                if (record != 0 && record == ((Hero *)g_hero)->race_score) {
                    sprintf(line, freeze_text_line_format, msg_string(TEXT_NEW_HIGH_SCORE));
                    FontPrintCenter(0x100, freeze_long_box_text_y + 0x56, c2, line, -1);
                    sprintf(line, freeze_record_value_format, ((Hero *)g_hero)->race_score);
                    FontPrintCenter(0x100, freeze_long_box_text_y + 0x6A, c2, line, -1);
                } else {
                    sprintf(line, freeze_text_line_format, msg_string(TEXT_NO_NEW_SCORE));
                    FontPrintCenter(0x100, freeze_long_box_text_y + 0x60, c3, line, -1);
                }
                {
                    char *c = msg_string(TEXT_NO_TRIANGLE);
                    ((char *(*)(char *, void *))libc_strcpy)(buf, msg_string(TEXT_CONTINUE_CIRCLE));
                    buf[2] = *c;
                    FontPrintCenter(0x100, freeze_long_box_text_y + 0x90, c1, buf + 2, -1);
                    msg_string(TEXT_CONTINUE_CIRCLE);
                    libc_strcpy(buf + 2, msg_string(TEXT_QUIT_CROSS));
                    FontPrintCenter(0x100, freeze_long_box_text_y + 0xA8, c1, buf, -1);
                }
            }
            break;
        }
        case 2:
            draw_outlined_rect(100, 160, 176, 336,
                               FastTweenColor(freeze_box_pulse_color_a, freeze_box_pulse_color_b,
                                              FastSin((f32)(game_frame_counter % freeze_box_pulse_period) /
                                                          IntToFloat(freeze_box_pulse_period) * 6.28318f -
                                                      3.14159f) *
                                                      0.5f +
                                                  0.5f));
            FontPrintCenter(0x100, 122, 0x8000C0C0, ((MessageBoxP *)mode_freeze_info)->title, -1);
            break;
        default: {
            s32 pulse;

            pulse = FastTweenColor(freeze_box_pulse_color_a, freeze_box_pulse_color_b,
                                   FastSin((f32)(game_frame_counter % freeze_box_pulse_period) /
                                               IntToFloat(freeze_box_pulse_period) * 6.28318f -
                                           3.14159f) *
                                           0.5f +
                                       0.5f);
            draw_outlined_rect(80, freeze_box_line2_y + 0x1A, 176, 336, pulse);
            if (((MessageBoxP *)mode_freeze_info)->title != 0) {
                FontPrintCenter(0x100, 90, 0x8000C0C0, ((MessageBoxP *)mode_freeze_info)->title, -1);
            }
            if (((MessageBoxP *)mode_freeze_info)->line1 != 0) {
                FontPrintCenter(0x100, freeze_box_line1_y, 0x80FFA888, ((MessageBoxP *)mode_freeze_info)->line1, -1);
            }
            if (((MessageBoxP *)mode_freeze_info)->line2 != 0) {
                FontPrintCenter(0x100, freeze_box_line2_y, 0x80FFA888, ((MessageBoxP *)mode_freeze_info)->line2, -1);
            }
            break;
        }
    }
    DoGifPaging();
}
