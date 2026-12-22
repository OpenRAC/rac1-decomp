extern int D_E1_001D5C94;
/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 DrawMapScreen(MenuScreen *screen) {
    s32 old;
    s32 place;
    s32 level;
    s32 id;
    s32 slot;
    s32 free_slot;
    MapHdr *hdr;
    u8 *map_image;
    u8 *unseen;
    s32 buffer;
    u8 *base;
    u8 *a;
    u8 *tex;
    u8 *tbase;
    u8 *b;
    u8 *c;
    s32 pick;
    s32 next;
    s32 stashed;
    struct DiscFile *map;

    update_map_zoom_and_pan();
    if (!(screen->data.raw.map_flags & MAP_SCREEN_NO_BUTTONS)) {
        old = level_map_selection.level;
        if (g_controller_state.pressed_unmasked & PAD_MENU_CLOSE) {
            if (D_E1_001D5C94 == 0) {
                return 1;
            }
        }
        if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
            if (menu_system.current->back != 0) {
                menu_system.next = menu_system.current->back;
            } else if (menu_system.close_locked == 0) {
                return -1;
            }
        }
        if (g_controller_state.pressed_unmasked & PAD_CROSS) {
            menu_system.next = (MenuPage *)mission_menu_page;
        }
        if ((g_controller_state.pressed_unmasked & PAD_CIRCLE) && level_map_selection.level != 0) {
            menu_system.return_page = (MenuPage *)map_menu_page;
            menu_system.return_state = MENU_MAP;
            menu_system.close_request = MENU_CLOSE_MOVIE;
            menu_system.action_value = level_map_selection.level;
            Moby_PlaySound(0, 17, screen->moby);
            return 0;
        }
        place = find_level_in_map_order(level_map_selection.level);
        if (place >= 0) {
            if (g_controller_state.pressed_unmasked & PAD_R1) {
                if (place < 19) {
                    level = menu_level_indices[place + 1];
                    if (level != 0) {
                        level_map_selection.level = level;
                    }
                }
            }
            if ((g_controller_state.pressed_unmasked & PAD_L1) && place != 0) {
                if (menu_level_indices[place - 1] != 0) {
                    level_map_selection.level = menu_level_indices[place - 1];
                }
            }
        }
        if (level_map_selection.level != old) {
            Moby_PlaySound(1, 17, screen->moby);
            update_mission_list_r();
        }
    }

    id = level_map_selection.level;
    if (gHaveMapOMatic[0] != 0) {
        id += MAP_WITH_SECRETS;
    }
    slot = find_map_entry_slot(id);
    if (level_map_selection.level != level_map_selection.loaded && slot != -1) {
        free_slot = pick_map_slot_to_evict();
        if (level_map_selection.slot[0] != 0 && free_slot > 0) {
            move_map_entry_slot(free_slot, 0);
            if (slot == 0) {
                slot = free_slot;
            }
        }
        fast_decompress(level_map_selection.slot[slot], level_map_selection.hdr);
        hdr = level_map_selection.hdr;
        unseen = (u8 *)hdr + hdr->unseen_offset;
        map_image = (u8 *)hdr + hdr->map_offset;
        buffer = acquire_menu_stream_buffer(0);
        if (buffer != 0) {
            base = (u8 *)level_map_selection.hdr;
            a = base + hdr->codes_offset + 8;
            if (level_map_selection.level == g_current_level_index) {
                compose_bitmap_from_mask(map_image, unseen, map_image, level_map_selection.hidden);
            } else {
                if (level_visit_state[level_map_selection.level] != 0) {
                    load_map_chunk(buffer, map_coverage_pages + (level_map_selection.level << 11),
                                   base + hdr->mask_offset);
                } else {
                    decode_map_mask(buffer, a, a, base);
                }
                compose_bitmap_from_mask(map_image, unseen, map_image, buffer);
            }
        }
        if (!(screen->data.raw.map_flags & MAP_SCREEN_NO_TEXTURES)) {
            tbase = (u8 *)level_map_selection.hdr;
            tex = tbase + hdr->picture_offset[0];
            b = tbase + hdr->picture_offset[1] + 1056;
            c = tbase + hdr->picture_offset[2] + 1056;
            level_map_selection.tex0 = register_8bit_texture(
                7, 7, tex + 0x20, tex + 0x420, level_map_selection.tex_clut_vram, level_map_selection.tex0_vram);
            level_map_selection.tex1 = register_8bit_texture(7, 7, tex + 0x20, b, level_map_selection.tex_clut_vram,
                                                             level_map_selection.tex1_vram);
            level_map_selection.tex2 = register_8bit_texture(7, 7, tex + 0x20, c, level_map_selection.tex_clut_vram,
                                                             level_map_selection.tex2_vram);
            if (buffer != 0) {
                register_8bit_texture(9, 9, map_image, map_image, 0x3FF000, level_map_selection.map_image_vram);
            }
            flush_pending_texture_uploads();
        }
        if (buffer != 0) {
            release_menu_stream_buffer(buffer);
        }
        level_map_selection.slot[0] = (s32)unseen;
        level_map_selection.loaded = level_map_selection.level;
        update_map_icons(level_map_selection.level, 0);
    }

    if (cd_read_state.read_state == 0) {
        if (level_map_selection.filling_slot != -1) {
            menu_system.pending_buffer = 0;
            level_map_selection.slot_id[level_map_selection.filling_slot] ^= MAP_SLOT_LOADING;
            level_map_selection.filling_slot = -1;
        }
    }
    pick = -1;
    if (cd_read_state.read_state == 0) {
        pick = promote_first_available_map_entry();
        if (pick != -1) {
            next = pick_next_map();
            if (next != -1) {
                stashed = (g_current_level_index + level_map_selection.stash_has_secrets == 0) ? 0 : MAP_WITH_SECRETS;
                if (stashed == next) {
                    stash_receive_data(level_map_selection.slot[pick], level_map_selection.stash_address, 0,
                                       level_map_selection.stash_size, 0);
                    level_map_selection.slot_size[pick] = level_map_selection.stash_size;
                } else {
                    if (next & MAP_WITH_SECRETS) {
                        map = &map_screen_disc_entries_alt[next ^ MAP_WITH_SECRETS];
                    } else {
                        map = &map_screen_disc_entries[next];
                    }
                    start_audio_stream_read(level_map_selection.slot[pick], map->sector, map->size);
                    menu_system.pending_buffer = 1;
                    level_map_selection.slot_size[pick] = (map->size << 11) >> 4;
                }
                level_map_selection.slot_id[pick] = next | MAP_SLOT_LOADING;
                level_map_selection.filling_slot = pick;
            }
        }
    }
    slot = find_map_entry_slot(id);
    if (level_map_selection.level != level_map_selection.loaded) {
        if (cd_read_state.read_state == 0 && slot == -1 && pick == slot) {
            pick_map_slot_to_evict(level_map_selection.loaded);
        }
    }
    return 0;
}
