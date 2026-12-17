/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int draw_checking_memory_card_data_menu(MenuScreen *screen) {
    FontWindow window;
    FontWindow first_window;
    MenuGridCell *entry;
    char *text;
    int state = screen->data.stream.state;
    long texture;
    int first;

    if (state < STREAM_FIRST_READY) {
        if (!(screen->data.stream.flags & STREAM_OF_SAVE)) {
            return MENU_DRAW_NOTHING;
        }
        if (memory_card_state.card[0].type != 2) {
            goto done;
        }
        if (memory_card_state.state < 3 && memory_card_state.job < 0 && menu_system.card_idle_frames >= 11) {
            goto done;
        }
        SetupGifPaging(0);
        text = msg_string(menu_system.card_op_pending ? menu_system.card_op_text : TEXT_CARD_CHECKING);
        libc_memset(&first_window, 0, sizeof(first_window));
        first_window.bottom = screen->height + 1;
        first_window.top = 1;
        first_window.left = 1;
        first_window.right = screen->width + 1;
        first_window.x = screen->width >> 1;
        first_window.y = 5;
        first_window.line_height = 16;
        first_window.flags = FONT_WINDOW_CENTER_X | FONT_WINDOW_MEASURE;
        window = first_window;
        font_print_window_small(&window, MENU_SHADOW_COLOUR, text, -1);
        window.y = (screen->height - window.text_height) >> 1;
        window.flags ^= FONT_WINDOW_MEASURE;
        font_print_window_small(&window, MENU_SHADOW_COLOUR, text, -1);
        window.top--;
        window.bottom--;
        window.left--;
        window.right--;
        window.x--;
        window.y--;
        font_print_window_small(&window, MENU_TEXT_COLOUR, text, -1);
        DoGifPaging();
        goto done;
    }
    if (screen->data.stream.flags & STREAM_OF_CELL) {
        first = state < STREAM_SECOND_READY;
        entry = &menu_system.current->focus->data.grid.cells[screen->data.stream.loaded_entry[first ^ 1]];
        if (entry->kind == 0 && item_available[entry->id] == 0) {
            return MENU_DRAW_NOTHING;
        }
        if (entry->kind == 1 && gSpecialItems[entry->id] == 0) {
            return MENU_DRAW_NOTHING;
        }
    }
    SetupGifPaging(0);
    if (screen->data.stream.state < STREAM_SECOND_READY) {
        texture = load_texture_file_v(screen->data.stream.buffer[0]);
    } else {
        texture = load_texture_file_v(screen->data.stream.buffer[1]);
    }
    DrawTexturedQuad(0, 0, fs_aa_buffer.target_width, fs_aa_buffer.target_height, 0, 0,
                     screen->data.stream.texture_width, screen->data.stream.texture_height, 0x80808080L, texture);
    DoGifPaging();
    return MENU_DRAW_ALL;
done:
    return MENU_DRAW_CORNER;
}
