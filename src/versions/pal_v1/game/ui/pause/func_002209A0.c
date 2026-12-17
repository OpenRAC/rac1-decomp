/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 update_menu_stream_image(MenuScreen *screen) {
    s32 flags;
    s32 index;
    s32 started;
    s32 width;
    s32 height;
    u8 *address;
    struct ClutImage *image;
    u8 *clut;
    u8 *pixels;

    flags = screen->data.stream.flags;
    if (flags & STREAM_FIXED) {
        index = screen->data.stream.fixed_entry;
        if (index == -1) {
            return 0;
        }
    } else if (flags & STREAM_OF_PLANET) {
        index = selected_level_index;
    } else if (flags & STREAM_OF_CELL) {
        index = menu_system.current->focus->data.grid.selected_cell;
    } else if (flags & STREAM_OF_SAVE) {
        index = menu_system.current->focus->data.save.slot;
        if (index < 0) {
            index = 0;
        }
        if (index >= MEMORY_CARD_SLOTS) {
            index = MEMORY_CARD_SLOTS - 1;
        }
        if (memory_card_state.state < 3 && memory_card_state.job < 0) {
            if (screen->data.stream.state == STREAM_FAILED) {
                screen->data.stream.state = STREAM_START;
            }
            index = memory_card_state.card[0].slots[index].level;
        } else {
            screen->data.stream.state = STREAM_FAILED;
        }
    } else {
        index = menu_system.current->focus->data.list.selected;
        if (index < 0) {
            index = 0;
        }
    }

    switch (screen->data.stream.state) {
        case STREAM_START:
        case STREAM_FIRST_READY:
            if (index == screen->data.stream.loaded_entry[0]) {
                break;
            }
            if (screen->data.stream.buffer[0] == 0) {
                break;
            }
            if (cd_read_active[0] != 0) {
                break;
            }
            if (screen->data.stream.entries[index].sector_count == 0) {
                break;
            }
            address = (u8 *)screen->data.stream.buffer[0];
            if (screen->data.stream.flags & STREAM_PACKED) {
                started = get_menu_stream_buffer_size(screen->data.stream.buffer[0]) -
                          (screen->data.stream.entries[index].sector_count << 11);
                screen->data.stream.read_offset = started;
                address += started;
            }
            /* KEPT: both are the same in the game too. */
            if (screen->data.stream.flags & STREAM_FLAG_10) {
                started = start_audio_stream_read(address, screen->data.stream.entries[index].sector,
                                                  screen->data.stream.entries[index].sector_count);
            } else {
                started = start_audio_stream_read(address, screen->data.stream.entries[index].sector,
                                                  screen->data.stream.entries[index].sector_count);
            }
            if (started != 0) {
                mark_menu_stream_buffer_read_active(screen->data.stream.buffer[0]);
                screen->data.stream.loaded_entry[0] = index;
                screen->data.stream.state++;
            } else {
                screen->data.stream.state = STREAM_FAILED;
            }
            break;
        case STREAM_FIRST_READS:
        case STREAM_SECOND_READS:
            if (cd_read_active[0] != 0) {
                break;
            }
            clear_menu_stream_buffer_read_active(screen->data.stream.buffer[0]);
            if (screen->data.stream.flags & STREAM_PACKED) {
                fast_decompress((u8 *)screen->data.stream.buffer[0] + screen->data.stream.read_offset,
                                screen->data.stream.buffer[0]);
                screen->data.stream.read_offset = 0;
            }
            image = (struct ClutImage *)screen->data.stream.buffer[0];
            clut = image->clut;
            pixels = image->pixels;
            width = log2dim(image->width);
            height = log2dim(image->height);
            level_map_selection.tex0 = register_8bit_texture(
                width, height, clut, pixels, level_map_selection.tex_clut_vram, level_map_selection.tex0_vram);
            flush_pending_texture_uploads();
            screen->data.stream.state = STREAM_FIRST_READY;
            break;
    }
    return 0;
}
