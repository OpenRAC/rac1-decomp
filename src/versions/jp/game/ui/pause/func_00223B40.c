extern void func_J_001F6EE8(s32, s32, u64, char *, s32, s64, u8 *);

/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 DrawEndScreenMenuMaybe(struct ThreeOptionMenu *menu) {
    char text_buffer[80];
    u8 *glyphs;
    s32 line_spacing;
    s32 draw_y;

    SetupGifPaging(0);
    line_spacing = menu->height / 5;
    draw_y = menu->height / 5 - 8;
    sprintf_r(text_buffer, msg_string_r5(TEXT_COUNT_GOLD_BOLTS), count_gold_bolts(), 40);
    measure_text_width_regular_r(text_buffer, -1);
    sprintf_r(text_buffer, msg_string_r5(TEXT_COUNT_GOLD_WEAPONS), count_gold_weapons(), 10);
    measure_text_width_regular_r(text_buffer, -1);
    sprintf_r(text_buffer, msg_string_r5(TEXT_COUNT_SKILL_POINTS), count_skill_points(), 30);
    measure_text_width_regular_r(text_buffer, -1);
    glyphs = normal_font_metrics_r;
    disable_font_color_codes();
    FontPrintCenter_r(menu->menu_width >> 1, draw_y, 0x80FFA888, msg_string_r5(TEXT_YOU_HAVE), -1);
    draw_y += line_spacing;
    draw_menu_selection_marker_r(11, draw_y + 9, count_gold_bolts() == 40);
    sprintf_r(text_buffer, msg_string_r5(TEXT_COUNT_GOLD_BOLTS), count_gold_bolts(), 40);
    func_J_001F6EE8(20, draw_y, 0x80FFA888, text_buffer, -1, GetEffectTex_r(1), glyphs);
    draw_y += line_spacing;
    draw_menu_selection_marker_r(11, draw_y + 9, count_gold_weapons() == 10);
    sprintf_r(text_buffer, msg_string_r5(TEXT_COUNT_GOLD_WEAPONS), count_gold_weapons(), 10);
    func_J_001F6EE8(20, draw_y, 0x80FFA888, text_buffer, -1, GetEffectTex_r(1), glyphs);
    draw_y += line_spacing;
    draw_menu_selection_marker_r(11, draw_y + 9, count_skill_points() == 30);
    sprintf_r(text_buffer, msg_string_r5(TEXT_COUNT_SKILL_POINTS), count_skill_points(), 30);
    func_J_001F6EE8(20, draw_y, 0x80FFA888, text_buffer, -1, GetEffectTex_r(1), glyphs);
    enable_font_color_codes();
    DoGifPaging();
    return 2;
}
