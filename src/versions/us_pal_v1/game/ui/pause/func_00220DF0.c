/* The US and PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 update_menu_resource_stream(MenuScreen *screen) {
    LanguageResourceOffsets language_offsets;
    s32 index;
    s32 flags;

    flags = screen->data.stream.flags;
    screen->data.stream.elapsed_frames = screen->data.stream.elapsed_frames + 1;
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
            if (index == -1) {
                screen->data.stream.state = index;
            }
            if (memory_card_state.card[0].type != 2) {
                screen->data.stream.state = STREAM_FAILED;
            }
        } else {
            screen->data.stream.state = STREAM_FAILED;
        }
    } else if (flags & STREAM_OF_CELL_ENTRY) {
        MenuScreen *focus = menu_system.current->focus;
        index = focus->data.grid.cells[focus->data.grid.selected_cell].stream_entry;
        if (focus->data.grid.rows == 0) {
            screen->data.stream.state = STREAM_FAILED;
        }
    } else if (flags & STREAM_CYCLES) {
        index = screen->data.stream.elapsed_frames / scale_game_frame_count(300) % 19;
    } else if (flags & STREAM_OF_LANGUAGE) {
        language_offsets = language_resource_offsets;
        index = *screen->data.stream.language_base + language_offsets.values[g_game_language];
    } else {
        MenuScreen *focus = menu_system.current->focus;
        index = focus->data.list.selected;
        if (index < 0) {
            index = 0;
        }
        if (flags & STREAM_OF_CHEAT) {
            struct MenuTextItem *item = focus->data.list.items;
            item += index;
            index = item->action == LIST_REFUSES ? 9 : index;
        }
    }
    if (screen->data.stream.flags & STREAM_OF_SKILL_POINT) {
        index = gSkillPoints[index] == 0 ? 30 : index;
    }
    switch (screen->data.stream.state) {
        case STREAM_START: {
            s32 buffer = screen->data.stream.buffer[0];
            if (buffer != 0 && cd_read_active[0] == 0 && screen->data.stream.entries[index].sector_count != 0) {
                s32 address = buffer;
                s32 started;
                if (screen->data.stream.flags & STREAM_PACKED) {
                    /* At the end of the buffer, so that it can be unpacked to the start. */
                    s32 offset =
                        get_menu_stream_buffer_size(buffer) - (screen->data.stream.entries[index].sector_count << 11);
                    screen->data.stream.read_offset = offset;
                    address += offset;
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
                    screen->data.stream.state = screen->data.stream.state + 1;
                } else {
                    screen->data.stream.state = STREAM_FAILED;
                }
            }
            break;
        }
        case STREAM_FIRST_READS:
        case STREAM_SECOND_READS:
        case STREAM_FIRST_READS_AGAIN:
            if (cd_read_active[0] == 0) {
                if (screen->data.stream.flags & STREAM_PACKED) {
                    s32 *slot = &screen->data.stream.buffer[0];
                    s32 buffer;
                    s32 second = screen->data.stream.state == STREAM_SECOND_READS;
                    slot += second;
                    clear_menu_stream_buffer_read_active(*slot);
                    buffer = *slot;
                    fast_decompress(buffer + screen->data.stream.read_offset, buffer);
                    screen->data.stream.read_offset = 0;
                }
                screen->data.stream.state = screen->data.stream.state + 1;
            }
            break;
        case STREAM_FIRST_READY_AGAIN:
            screen->data.stream.state = STREAM_FIRST_READY;
            /* fallthrough */
        case STREAM_FIRST_READY:
            if (index != screen->data.stream.loaded_entry[0]) {
                if (index == screen->data.stream.loaded_entry[1]) {
                    screen->data.stream.state = STREAM_SECOND_READY;
                } else {
                    s32 buffer = screen->data.stream.buffer[1];
                    if (buffer == 0) {
                        screen->data.stream.state = STREAM_START;
                    } else if (cd_read_active[0] == 0 && screen->data.stream.entries[index].sector_count != 0) {
                        s32 address = buffer;
                        s32 started;
                        if (screen->data.stream.flags & STREAM_PACKED) {
                            /* At the end of the buffer, so that it can be unpacked to the start. */
                            s32 offset = get_menu_stream_buffer_size(buffer) -
                                         (screen->data.stream.entries[index].sector_count << 11);
                            screen->data.stream.read_offset = offset;
                            address += offset;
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
                            mark_menu_stream_buffer_read_active(screen->data.stream.buffer[1]);
                            screen->data.stream.loaded_entry[1] = index;
                            screen->data.stream.state = screen->data.stream.state + 1;
                        } else {
                            screen->data.stream.state = STREAM_FAILED;
                        }
                    }
                }
            }
            break;
        case STREAM_SECOND_READY:
            if (index != screen->data.stream.loaded_entry[1]) {
                if (index == screen->data.stream.loaded_entry[0]) {
                    screen->data.stream.state = STREAM_FIRST_READY;
                } else {
                    s32 buffer = screen->data.stream.buffer[0];
                    if (buffer == 0) {
                        screen->data.stream.state = STREAM_FAILED;
                    } else if (cd_read_active[0] == 0 && screen->data.stream.entries[index].sector_count != 0) {
                        s32 address = buffer;
                        s32 started;
                        if (screen->data.stream.flags & STREAM_PACKED) {
                            /* At the end of the buffer, so that it can be unpacked to the start. */
                            s32 offset = get_menu_stream_buffer_size(buffer) -
                                         (screen->data.stream.entries[index].sector_count << 11);
                            screen->data.stream.read_offset = offset;
                            address += offset;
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
                            screen->data.stream.state = screen->data.stream.state + 1;
                        } else {
                            screen->data.stream.state = STREAM_FAILED;
                        }
                    }
                }
            }
            break;
        default:
            break;
    }
    return 0;
}
