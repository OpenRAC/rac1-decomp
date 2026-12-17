/* The PAL v1.00 version. The shared one, in src/overlays/shared/weapon_hud_and_counters.c, says what it does. */
int draw_text_hud(HudElement *e) {
    int w1, picture, left1, y, i, width, left, w2, left2, alpha, color, text_color, level, time, score, minute, second,
        hundredths, seconds, minutes;
    float open;
    Vec4A starts[2];
    Vec4A start;
    char text[64];
    int text_y;
    void *start_pos;
    unsigned char *fade = e->fade;

    if (pal_mode != 0) {
        y = hud_text_panel_y + 10;
    } else {
        y = hud_text_panel_y + 18;
    }
    open = IntToFloat(*fade);
    open /= multiply_global_factor(8.0f);
    if (open < 0.0f)
        open = 0.0f;
    if (open > 1.0f)
        open = 1.0f;
    text_y = y + 8;
    i = 0;
    alpha = truncate_float_to_s32(open * 128.0f);
    color = (alpha << 24) | 0x40f040; /* light green */
    if (hud_text_panel_string[0] >= 2) {
        do {
            i++;
        } while (hud_text_panel_string[i] >= 2 && i < 128);
    }
    if (hud_text_panel_string[i] == 1) {
        hud_text_panel_string[i] = 0;
        w1 = measure_text_width_regular((const char *)hud_text_panel_string, -1);
        left1 = 224 - (w1 >> 1);
        w2 = measure_text_width_regular((const char *)&hud_text_panel_string[1] + i, -1);
        left2 = 224 - (w2 >> 1);
        if (left1 >= left2) {
            left = left2;
            width = w2;
        } else {
            left = left1;
            width = w1;
        }
        draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 0), left + 32, y, width, 54, alpha);
        text_color = color;
        draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 1), left, y, 32, 54, alpha);
        picture = GetIconFrame(HUD_ICON_TEXT_FRAME, 1);
        {
            int right = width + 32;
            draw_hud_sprite_flipped(picture, left + right, y, 32, 54, alpha);
        }
        FontPrintCenter(256, text_y, text_color, hud_text_panel_string, -1);
        FontPrintCenter(256, y + 27, text_color, &hud_text_panel_string[1] + i, -1);
    } else {
        int w, x;
        w = measure_text_width_regular((const char *)hud_text_panel_string, -1);
        x = 224 - (w >> 1);
        draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 1), x, y, 32, 32, alpha);
        draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 0), x + 32, y, w, 32, alpha);
        picture = GetIconFrame(HUD_ICON_TEXT_FRAME, 1);
        {
            int right = w + 32;
            draw_hud_sprite_flipped(picture, x + right, y, 32, 32, alpha);
        }
        FontPrintCenter(256, text_y, color, hud_text_panel_string, -1);
    }
    level = g_current_level_index;
    if (level == LEVEL_RILGAR || level == LEVEL_KALEBO3) {
        *(VecQuad *)&starts[0] = 0;
        *(VecQuad *)&starts[1] = 0;
        starts[0].x = 294.5f;
        starts[0].y = 225.4f;
        starts[0].z = 100.0f;
        starts[1].x = 115.7f;
        starts[1].y = 287.0f;
        starts[1].z = 119.5f;
        if (level == LEVEL_RILGAR) {
            qcopy(&start, &starts[0]);
        } else {
            qcopy(&start, &starts[1]);
        }
        start_pos = &start;
        if (fast_vec_dist(&hero_pos, start_pos) < 5.0f) {
            race_record_panel_end_y = y + 100;
            time = race_best_times[g_current_level_index == LEVEL_KALEBO3 ? 1 : 0];
            score = race_best_records[g_current_level_index == LEVEL_KALEBO3 ? 1 : 0];
            if (time != 0) {
                minute = pal_mode != 0 ? 50 * 60 : 60 * 60;
                second = minute / 60;
                minutes = time / minute;
                hundredths = time - minutes * minute;
                seconds = hundredths / second;
                hundredths = (hundredths - seconds * second) * 100 / second;
                sprintf(text, hud_text_panel_time_format, msg_string(TEXT_BEST_TIME), minutes, seconds, hundredths);
                draw_framed_text(256, y + 40, color, text);
                if (score != 0) {
                    sprintf(text, hud_text_panel_score_format, msg_string(TEXT_BEST_SCORE), score);
                    draw_framed_text(256, y + 72, color, text);
                }
            }
        }
    }
    return e->w;
}
