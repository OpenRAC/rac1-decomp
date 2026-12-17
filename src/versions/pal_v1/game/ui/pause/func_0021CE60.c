extern int D_E1_001D5C94;
/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 DrawMapScreen(MenuScreen *screen) {
    s32 prev;
    s32 idx;
    s32 t;
    s32 id;
    s32 slot;
    s32 n;
    MapHdr *hdr;
    u8 *pal;
    u8 *pix;
    s32 buf;
    u8 *base;
    u8 *a;
    u8 *tex;
    u8 *tbase;
    u8 *b;
    u8 *c;
    s32 pick;
    s32 next;
    s32 k;
    struct MapEntry *e;

    update_map_zoom_and_pan();
    if (!(screen->data.raw.unk34 & 0x40)) {
        prev = level_map_selection.level;
        if (g_controller_state_r.pressed_unmasked & 0xD00) {
            if (D_E1_001D5C94 == 0) {
                return 1;
            }
        }
        if (g_controller_state_r.pressed_unmasked & 0x10) {
            if (menu_system_r4.current->back != 0) {
                menu_system_r4.next = menu_system_r4.current->back;
            } else if (menu_system_r4.close_locked == 0) {
                return -1;
            }
        }
        if (g_controller_state_r.pressed_unmasked & 0x40) {
            menu_system_r4.next = (MenuPage *)mission_menu_page;
        }
        if ((g_controller_state_r.pressed_unmasked & 0x20) && level_map_selection.level != 0) {
            menu_system_r4.return_page = (MenuPage *)map_menu_page;
            menu_system_r4.return_state = 11;
            menu_system_r4.close_request = 3;
            menu_system_r4.action_value = level_map_selection.level;
            Moby_PlaySound_r3(0, 17, screen->moby);
            return 0;
        }
        idx = find_id_in_terminated_table(level_map_selection.level);
        if (idx >= 0) {
            if (g_controller_state_r.pressed_unmasked & 8) {
                if (idx < 19) {
                    t = menu_level_indices_r[idx + 1];
                    if (t != 0) {
                        level_map_selection.level = t;
                    }
                }
            }
            if ((g_controller_state_r.pressed_unmasked & 4) && idx != 0) {
                if (menu_level_indices_r[idx - 1] != 0) {
                    level_map_selection.level = menu_level_indices_r[idx - 1];
                }
            }
        }
        if (level_map_selection.level != prev) {
            Moby_PlaySound_r3(1, 17, screen->moby);
            update_mission_list_r();
        }
    }

    id = level_map_selection.level;
    if (gHaveMapOMatic[0] != 0) {
        id += 0x100;
    }
    slot = find_map_entry_slot(id);
    if (level_map_selection.level != level_map_selection.loaded && slot != -1) {
        n = pick_map_slot_to_evict();
        if (level_map_selection.slot[0] != 0 && n > 0) {
            move_map_entry_slot(n, 0);
            if (slot == 0) {
                slot = n;
            }
        }
        fast_decompress_r(level_map_selection.slot[slot], level_map_selection.hdr);
        hdr = level_map_selection.hdr;
        pix = (u8 *)hdr + hdr->image_offset;
        pal = (u8 *)hdr + hdr->cover_offset;
        buf = acquire_menu_stream_buffer_r(0);
        if (buf != 0) {
            base = (u8 *)level_map_selection.hdr;
            a = base + hdr->unk0 + 8;
            if (level_map_selection.level == g_current_level_index_r) {
                compose_bitmap_from_mask(pal, pix, pal, level_map_selection.explored);
            } else {
                if (level_visit_state[level_map_selection.level] != 0) {
                    load_map_chunk(buf, level_map_coverage_r + (level_map_selection.level << 11),
                                   base + hdr->mask_offset);
                } else {
                    decode_map_mask(buf, a, a, base);
                }
                compose_bitmap_from_mask(pal, pix, pal, buf);
            }
        }
        if (!(screen->data.raw.unk34 & 0x80)) {
            tbase = (u8 *)level_map_selection.hdr;
            tex = tbase + hdr->picture_offset[0];
            b = tbase + hdr->picture_offset[1] + 0x420;
            c = tbase + hdr->picture_offset[2] + 0x420;
            level_map_selection.tex0 = register_8bit_texture_r(
                7, 7, tex + 0x20, tex + 0x420, level_map_selection.tex_clut_vram, level_map_selection.tex0_vram);
            level_map_selection.tex1 = register_8bit_texture_r(7, 7, tex + 0x20, b, level_map_selection.tex_clut_vram,
                                                               level_map_selection.tex1_vram);
            level_map_selection.tex2 = register_8bit_texture_r(7, 7, tex + 0x20, c, level_map_selection.tex_clut_vram,
                                                               level_map_selection.tex2_vram);
            if (buf != 0) {
                register_8bit_texture_r(9, 9, pal, pal, 0x3FF000, level_map_selection.map_image_vram);
            }
            flush_pending_texture_uploads_r();
        }
        if (buf != 0) {
            release_menu_stream_buffer_r(buf);
        }
        level_map_selection.slot[0] = (s32)pix;
        level_map_selection.loaded = level_map_selection.level;
        update_map_icons(level_map_selection.level, 0);
    }

    if (cd_read_state_r.unk8 == 0) {
        if (level_map_selection.filling_slot != -1) {
            menu_system_r4.pending_buffer = 0;
            level_map_selection.slot_id[level_map_selection.filling_slot] ^= MAP_SLOT_LOADING;
            level_map_selection.filling_slot = -1;
        }
    }
    pick = -1;
    if (cd_read_state_r.unk8 == 0) {
        pick = promote_first_available_map_entry();
        if (pick != -1) {
            next = pick_next_map();
            if (next != -1) {
                k = (g_current_level_index_r + level_map_selection.stash_level == 0) ? 0 : 0x100;
                if (k == next) {
                    stash_receive_data_r(level_map_selection.slot[pick], level_map_selection.stash_address, 0,
                                         level_map_selection.stash_size, 0);
                    level_map_selection.slot_size[pick] = level_map_selection.stash_size;
                } else {
                    if (next & 0x100) {
                        e = &map_screen_disc_entries_alt[next ^ 0x100];
                    } else {
                        e = &map_screen_disc_entries[next];
                    }
                    start_audio_stream_read_r(level_map_selection.slot[pick], e->a, e->b);
                    menu_system_r4.pending_buffer = 1;
                    level_map_selection.slot_size[pick] = (e->b << 11) >> 4;
                }
                level_map_selection.slot_id[pick] = next | MAP_SLOT_LOADING;
                level_map_selection.filling_slot = pick;
            }
        }
    }
    slot = find_map_entry_slot(id);
    if (level_map_selection.level != level_map_selection.loaded) {
        if (cd_read_state_r.unk8 == 0 && slot == -1 && pick == slot) {
            pick_map_slot_to_evict(level_map_selection.loaded);
        }
    }
    return 0;
}
