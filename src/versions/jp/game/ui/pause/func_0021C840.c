/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 update_menu_grid_selection(MenuScreen *grid) {
    s32 column_count;
    s32 row_count;
    s32 cursor;
    s32 row;
    s32 column_index;
    s32 column;
    s32 hidden;
    s32 next_rows;
    MenuPage *back_page;
    s32 total;
    s32 next_column_count;
    s32 next_columns;
    MenuScreen *next;
    MenuGridCell *entry;
    s32 slot;

    if (menu_system.current->focus != grid) {
        return 0;
    }
    if ((g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) && menu_system.close_locked == 0) {
        return 1;
    }
    if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
        back_page = menu_system.current->back;
        if (back_page != 0) {
            menu_system.next = back_page;
            return 0;
        } else if (menu_system.close_locked == 0) {
            return -1;
        }
    }

    column_count = grid->data.grid.cols;
    cursor = grid->data.grid.selected_cell;
    row_count = grid->data.grid.rows;
    row = cursor / column_count;
    column_index = cursor % column_count;
    column = column_index;

    /* Process every pressed direction in order; a page change can also adjust
       column before the following direction checks. */
    if (g_controller_state.pressed_unmasked & PAD_UP) {
        if (row != 0) {
            grid->data.grid.selected_cell -= column_count;
        } else if (grid->data.grid.up != 0) {
            next = grid;
            do {
                next = next->data.grid.up;
                next_rows = next->data.grid.rows;
                next_columns = next->data.grid.cols;
                hidden = 0;
                if (menu_system.head_is_locked != 0 && (next->data.grid.flags & GRID_OF_HEAD)) {
                    hidden = 1;
                }
                if (menu_system.clank_is_away != 0 && (next->data.grid.flags & GRID_NEEDS_CLANK)) {
                    hidden = 1;
                }
            } while (hidden);
            menu_system.current->pending_focus = next;
            if (next_columns == 5 && grid->data.grid.cols == 3) {
                column++;
            }
            if (next_columns == 3 && grid->data.grid.cols == 5) {
                column--;
                if (column > 2) {
                    column = 2;
                } else if (column < 0) {
                    column = 0;
                }
            }
            next->data.grid.selected_cell =
                (next_rows - 1) * next_columns + (column < next_columns - 1 ? column : next_columns - 1);
        } else if (!(grid->data.grid.flags & GRID_NO_WRAP)) {
            grid->data.grid.selected_cell = column_count * (row_count - 1) + cursor;
        }
    }

    if (g_controller_state.pressed_unmasked & PAD_DOWN) {
        if (row + 1 < row_count) {
            grid->data.grid.selected_cell = grid->data.grid.selected_cell + column_count;
        } else if (grid->data.grid.down != 0) {
            next = grid;
            do {
                next = next->data.grid.down;
                next_column_count = next->data.grid.cols;
                hidden = 0;
                if (menu_system.head_is_locked != 0 && (next->data.grid.flags & GRID_OF_HEAD)) {
                    hidden = 1;
                }
                if (menu_system.clank_is_away != 0 && (next->data.grid.flags & GRID_NEEDS_CLANK)) {
                    hidden = 1;
                }
            } while (hidden);
            menu_system.current->pending_focus = next;
            if (next_column_count == 5 && grid->data.grid.cols == 3) {
                column++;
            }
            if (next_column_count == 3 && grid->data.grid.cols == 5) {
                column--;
                if (column > 2) {
                    column = 2;
                } else if (column < 0) {
                    column = 0;
                }
            }
            next->data.grid.selected_cell = column < next_column_count - 1 ? column : next_column_count - 1;
        } else if (!(grid->data.grid.flags & GRID_NO_WRAP)) {
            grid->data.grid.selected_cell =
                grid->data.grid.selected_cell - grid->data.grid.cols * (grid->data.grid.rows - 1);
        }
    }

    if (g_controller_state.pressed_unmasked & PAD_LEFT) {
        if (column != 0) {
            grid->data.grid.selected_cell = grid->data.grid.selected_cell - 1;
        } else if (grid->data.grid.left != 0) {
            menu_system.current->pending_focus = grid->data.grid.left;
        } else if (!(grid->data.grid.flags & GRID_NO_WRAP)) {
            grid->data.grid.selected_cell += grid->data.grid.cols - 1;
        }
    }

    if (g_controller_state.pressed_unmasked & PAD_RIGHT) {
        if (column + 1 < column_count) {
            grid->data.grid.selected_cell = grid->data.grid.selected_cell + 1;
        } else if (grid->data.grid.right != 0) {
            menu_system.current->pending_focus = grid->data.grid.right;
        } else if (!(grid->data.grid.flags & GRID_NO_WRAP)) {
            grid->data.grid.selected_cell -= grid->data.grid.cols - 1;
        }
    }

    if (grid->data.grid.selected_cell != cursor || menu_system.current->pending_focus != 0) {
        Moby_PlaySound(1, 17, grid->moby);
    }

    if ((g_controller_state.pressed_unmasked & (PAD_CROSS | PAD_CIRCLE)) &&
        ((grid->data.grid.flags ^ GRID_ONLY_SHOWS) & GRID_ONLY_SHOWS)) {
        if (menu_system.select_cooldown != 0) {
            return 0;
        }
        entry = &grid->data.grid.cells[grid->data.grid.selected_cell];
        if (entry->id != 0 && item_available[entry->id] != 0) {
            slot = item_info_table[entry->id].slot;
            Moby_PlaySound(0, 17, grid->moby);
            menu_system.select_cooldown = 10;
            if (menu_system.equipped[slot] == entry->id && slot != ITEM_IN_HAND && slot != ITEM_ON_BACK) {
                menu_system.equipped[slot] = 0;
            } else if (entry->id == 24) {
                if (noop_callback_p(24) != 0 && menu_system.state == 3) {
                    next_columns = noop_callback_p(24);
                    g_hero.refill_drones = 1;
                    total = g_hero.drones_ready + next_columns;
                    if (total > 6) {
                        total = 6;
                    }
                    g_hero.drones_ready = total;
                }
            } else {
                menu_system.equipped[slot] = entry->id;
            }
        } else {
            Moby_PlaySound(2, 17, grid->moby);
        }
    }
    return 0;
}
