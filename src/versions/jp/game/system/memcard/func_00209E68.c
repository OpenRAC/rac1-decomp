/* The JP version. The shared one, in src/game/system/memcard.c, says what it does. */
void memcard_update_state(void) {
    union {
        char name[64];
        struct {
            s32 seen[5];
            char name[64] __attribute__((aligned(16)));
        } directory;
    } workspace;
    MemoryCardState *finished_card;

    if (memory_card_state_m.busy) {
        memory_card_state_m.busy = sce_mc_sync(1, &memory_card_state_m.cmd, &memory_card_state_m.result) == 0;
        return;
    }
    memory_card_state_m.busy = 1;

    switch (memory_card_state_m.state) {
        case CARD_GET_INFO:
            if (memory_card_state_m.cur < 0) {
                memory_card_state_m.cur = 0;
            }
            if (sce_mc_get_info(memory_card_state_m.card[memory_card_state_m.cur].port,
                                memory_card_state_m.card[memory_card_state_m.cur].slot,
                                &memory_card_state_m.card[memory_card_state_m.cur].type,
                                &memory_card_state_m.card[memory_card_state_m.cur].free,
                                &memory_card_state_m.card[memory_card_state_m.cur].format) == 0) {
                memory_card_state_m.state = CARD_GOT_INFO;
            }
            break;

        case CARD_GOT_INFO:
            if (memory_card_state_m.result != 0) {
                memory_card_state_m.card[memory_card_state_m.cur].x14 = CARD_ERROR;
                memory_card_state_m.card[memory_card_state_m.cur].result = memory_card_state_m.result;
                memory_card_state_m.card[memory_card_state_m.cur].outdated_parts = -1;
                memory_card_state_m.card[memory_card_state_m.cur].used_blocks = 0;
                if (memory_card_state_m.card[memory_card_state_m.cur].request == 1) {
                    if (memory_card_state_m.result == -1)
                        memory_card_state_m.card[memory_card_state_m.cur].request = 2;
                    else
                        memory_card_state_m.card[memory_card_state_m.cur].request = 0;
                }
            } else {
                if (memory_card_state_m.card[memory_card_state_m.cur].request == 1)
                    memory_card_state_m.card[memory_card_state_m.cur].request = 0;
            }
            if (++memory_card_state_m.cur < 1) {
                memory_card_state_m.state = CARD_GET_INFO;
            } else {
                memory_card_state_m.state = CARD_IDLE;
            }
            memory_card_state_m.busy = 0;
            break;

        case CARD_IDLE:
            if (memory_card_state_m.job >= 0 && memory_card_state_m.card[0].request != 3) {
                if (memory_card_state_m.card[0].result == 0) {
                    if (memory_card_state_m.job_card >= 0) {
                        memory_card_state_m.cur = memory_card_state_m.job_card;
                        memory_card_state_m.state = memory_card_state_m.job;
                        memory_card_state_m.error = 0;
                    } else {
                        memory_card_state_m.error = 10010;
                    }
                } else if (memory_card_state_m.job == 7) {
                    memory_card_state_m.card[0].request = 0;
                }
                memory_card_state_m.job = -1;
                memory_card_state_m.job_card = -1;
            } else {
                memory_card_state_m.cur++;
                if (memory_card_state_m.card[0].request == 3)
                    memory_card_state_m.card[0].request = 1;
                if (memory_card_state_m.cur >= 11 || memory_card_state_m.card[0].request == 1) {
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.state = CARD_GET_INFO;
                }
            }
            memory_card_state_m.busy = 0;
            break;

        case CARD_FORMAT:
            if (memory_card_state_m.card[memory_card_state_m.cur].format == 0) {
                if (sce_mc_format(memory_card_state_m.card[memory_card_state_m.cur].port,
                                  memory_card_state_m.card[memory_card_state_m.cur].slot) == 0) {
                    memory_card_state_m.state = CARD_FORMATTING;
                }
                break;
            }
            memory_card_state_m.busy = 0;
            memory_card_state_m.state = CARD_IDLE;
            break;

        case CARD_FORMATTING:
            if (memory_card_state_m.result != 0) {
                memory_card_state_m.error = 1;
                memory_card_state_m.error_card = memory_card_state_m.cur;
            }
            memory_card_state_m.state = CARD_GET_INFO;
            memory_card_state_m.cur = 0;
            memory_card_state_m.busy = 0;
            break;

        case CARD_UNFORMAT:
            if (memory_card_state_m.card[memory_card_state_m.cur].format == 0) {
                if (sce_mc_unformat(memory_card_state_m.card[memory_card_state_m.cur].port,
                                    memory_card_state_m.card[memory_card_state_m.cur].slot) == 0) {
                    memory_card_state_m.state = CARD_UNFORMATTING;
                }
                break;
            }
            memory_card_state_m.busy = 0;
            memory_card_state_m.state = CARD_IDLE;
            break;

        case CARD_UNFORMATTING:
            if (memory_card_state_m.result != 0) {
                memory_card_state_m.error = 2;
                memory_card_state_m.error_card = memory_card_state_m.cur;
            }
            memory_card_state_m.state = CARD_GET_INFO;
            memory_card_state_m.cur = 0;
            memory_card_state_m.busy = 0;
            break;

        case CARD_LOOK_FOR_SAVES:
            if (sce_mc_get_dir(memory_card_state_m.card[memory_card_state_m.cur].port,
                               memory_card_state_m.card[memory_card_state_m.cur].slot, memcard_dir_search_path, 0, 11,
                               mc_directory) == 0) {
                memory_card_state_m.sub = 0;
                memory_card_state_m.state = CARD_CHECK_SAVES;
            }
            break;

        case CARD_CHECK_SAVES:
            switch (memory_card_state_m.sub) {
                case 0:
                    if (memory_card_state_m.result > 0) {
                        s32 icon0;
                        s32 icon1;
                        s32 icon2;
                        s32 i;
                        s32 blocks;
                        icon0 = 0;
                        libc_memset(workspace.directory.seen, 0, 20);
                        icon1 = 0;
                        icon2 = 0;
                        blocks = 0;
                        for (i = 0; i < memory_card_state_m.result; i++) {
                            McDirEntry *entry = &mc_directory[i];
                            char *filename = (char *)((s32)mc_directory + i * 64 + 32);
                            s32 slot;
                            blocks += (entry->size + 1023U) >> 10;
                            if (libc_strcmp(filename, memcard_icon_path_a_filename) == 0)
                                icon0 = 1;
                            if (libc_strcmp(filename, memcard_icon_path_b_filename) == 0)
                                icon1 = 1;
                            if (libc_strcmp(filename, special_items_base) == 0)
                                icon2 = 1;
                            if (libc_strncmp(filename, memcard_slot_file_prefix, 4) == 0 &&
                                libc_strncmp(filename + 5, memcard_slot_file_suffix, 4) == 0) {
                                slot = (u8)entry->name[4] - '0';
                                if (slot < 0)
                                    continue;
                                if (slot < SAVE_SLOTS)
                                    workspace.directory.seen[slot] = 1;
                            }
                        }
                        blocks += (memory_card_state_m.result + 2) / 2;
                        if ((u32)(blocks - 351) < 2 && memory_card_state_m.result == SAVE_FILES && icon0 && icon1 &&
                            icon2 && workspace.directory.seen[0] && workspace.directory.seen[1] &&
                            workspace.directory.seen[2] && workspace.directory.seen[3] && workspace.directory.seen[4]) {
                            memory_card_state_m.card[memory_card_state_m.cur].used_blocks = 0;
                            memory_card_state_m.card[memory_card_state_m.cur].x14 = CARD_SLOT_NONE;
                            memory_card_state_m.sub = 1;
                            memory_card_state_m.busy = 0;
                        } else {
                            memory_card_state_m.card[memory_card_state_m.cur].used_blocks = blocks;
                            memory_card_state_m.card[memory_card_state_m.cur].x14 = CARD_NO_SAVES;
                            goto reset_request;
                        }
                    } else {
                        memory_card_state_m.card[memory_card_state_m.cur].x14 = CARD_NO_SAVES;
                        if (memory_card_state_m.result == MC_NO_FORMAT) {
                            memory_card_state_m.error = 3;
                            memory_card_state_m.error_card = memory_card_state_m.cur;
                        } else if (memory_card_state_m.result >= 0) {
                            memory_card_state_m.card[memory_card_state_m.cur].x14 = CARD_NO_SAVES;
                        } else if (memory_card_state_m.result != MC_NOT_FOUND) {
                            memory_card_state_m.error = 4;
                            memory_card_state_m.error_card = memory_card_state_m.cur;
                        }
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                        memory_card_state_m.busy = 0;
                        if (memory_card_state_m.card[0].request == 2)
                            memory_card_state_m.card[0].request = 0;
                    }
                    break;
                case 1:
                    sprintf(workspace.directory.name, memcard_slot_path_format, 0);
                    if (sce_mc_open(memory_card_state_m.card[memory_card_state_m.cur].port,
                                    memory_card_state_m.card[memory_card_state_m.cur].slot, workspace.directory.name,
                                    MC_READ) == 0) {
                        memory_card_state_m.sub++;
                    }
                    break;
                case 2:
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.fd = memory_card_state_m.result;
                        memory_card_state_m.sub = 3;
                    } else {
                        memory_card_state_m.card[memory_card_state_m.cur].x14 = CARD_NO_SAVES;
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        if (memory_card_state_m.result == MC_DENIED) {
                            memory_card_state_m.error = 10000;
                        } else if (memory_card_state_m.result == MC_NO_CARD) {
                            memory_card_state_m.error = 10001;
                        } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                            memory_card_state_m.error = 10002;
                        } else if (memory_card_state_m.result == MC_FULL) {
                            memory_card_state_m.error = 10003;
                        } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                            memory_card_state_m.error = 3;
                        } else {
                            memory_card_state_m.error = 4;
                        }
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                        if (memory_card_state_m.card[0].request == 2)
                            memory_card_state_m.card[0].request = 0;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                case 3:
                    memory_card_state_m.size = 8;
                    if (sce_mc_read(memory_card_state_m.fd,
                                    &memory_card_state_m.card[memory_card_state_m.cur].game_data_size, 8) == 0) {
                        memory_card_state_m.sub = 4;
                    }
                    break;
                case 4:
                    if (memory_card_state_m.result == memory_card_state_m.size) {
                        memory_card_state_m.card[memory_card_state_m.cur].outdated_parts = 0;
                        if (memory_card_state_m.card[memory_card_state_m.cur].game_data_size !=
                            memcard_GetDataSize(mc_gamedata)) {
                            memory_card_state_m.card[memory_card_state_m.cur].outdated_parts++;
                        }
                        if (memory_card_state_m.card[memory_card_state_m.cur].level_data_size !=
                            memcard_GetDataSize(mc_leveldata)) {
                            memory_card_state_m.card[memory_card_state_m.cur].outdated_parts++;
                        }
                        memory_card_state_m.busy = 0;
                        memory_card_state_m.sub = 5;
                    } else {
                        memory_card_state_m.card[memory_card_state_m.cur].x14 = CARD_NO_SAVES;
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        if (memory_card_state_m.result >= 0) {
                            memory_card_state_m.error = 10006;
                            if (sce_mc_close(memory_card_state_m.fd) == 0) {
                                memory_card_state_m.state = CARD_GET_INFO;
                                memory_card_state_m.cur = 0;
                                memory_card_state_m.busy = 0;
                                if (memory_card_state_m.card[0].request == 2)
                                    memory_card_state_m.card[0].request = 0;
                            }
                            break;
                        }
                        if (memory_card_state_m.result == MC_NO_CARD) {
                            memory_card_state_m.error = 10001;
                        } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                            memory_card_state_m.error = 10004;
                        } else if (memory_card_state_m.result == MC_FULL) {
                            memory_card_state_m.error = 10005;
                        } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                            memory_card_state_m.error = 3;
                        } else {
                            memory_card_state_m.error = 4;
                        }
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                        memory_card_state_m.busy = 0;
                        if (memory_card_state_m.card[0].request == 2)
                            memory_card_state_m.card[0].request = 0;
                    }
                    break;
                case 5:
                    if (sce_mc_close(memory_card_state_m.fd) == 0) {
                        memory_card_state_m.busy = 0;
                        memory_card_state_m.state = CARD_READ_SLOTS;
                    }
                    break;
            }
            break;

        case CARD_CREATE_SAVE:
            memory_card_state_m.state = CARD_CREATING;
            memory_card_state_m.sub = 0;
            memory_card_state_m.card[memory_card_state_m.cur].x14 = 0;
            /* fall through */
        case CARD_CREATING:
            switch (memory_card_state_m.sub) {
                case 0:
                    if (memory_card_state_m.card[memory_card_state_m.cur].free +
                            memory_card_state_m.card[memory_card_state_m.cur].used_blocks >=
                        351) {
                        memory_card_state_m.sub = 1;
                    } else {
                        memory_card_state_m.error = 7;
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                case 1:
                    if (sce_mc_mkdir(memory_card_state_m.card[memory_card_state_m.cur].port,
                                     memory_card_state_m.card[memory_card_state_m.cur].slot,
                                     memcard_save_dir_name) == 0) {
                        memory_card_state_m.sub = 2;
                    }
                    break;
                case 2:
                    if (memory_card_state_m.result == 0 || memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.sub = 3;
                        break;
                    }
                    memory_card_state_m.error_card = memory_card_state_m.cur;
                    if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = 7;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = 6;
                    } else {
                        memory_card_state_m.error = 13;
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    break;
                case 3: {
                    McTemplate *template;
                    s32 size;

                    calculate_ring_buffer_bounds_m(disc_table_m.memcard_data.size << SECTOR_LOG2, &template, &size);
                    start_audio_stream_read_m(template, disc_table_m.memcard_data.sector,
                                              disc_table_m.memcard_data.size);
                    memory_card_state_m.sub = 4;
                    memory_card_state_m.busy = 0;
                    break;
                }
                case 4:
                    if (cd_read_active[0] == 0) {
                        memory_card_state_m.sub = 5;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                case 5:
                case 9:
                case 13:
                case 18:
                    switch (memory_card_state_m.sub) {
                        case 5:
                            libc_strcpy(workspace.name, memcard_icon_path_a);
                            break;
                        case 9:
                            libc_strcpy(workspace.name, memcard_icon_path_b);
                            break;
                        case 18:
                            libc_strcpy(workspace.name, memcard_icon_path_c);
                            break;
                        case 13:
                            sprintf(workspace.name, memcard_slot_path_format,
                                    memory_card_state_m.card[memory_card_state_m.cur].x14);
                            break;
                    }
                    if (sce_mc_open(memory_card_state_m.card[memory_card_state_m.cur].port,
                                    memory_card_state_m.card[memory_card_state_m.cur].slot, workspace.name,
                                    MC_CREATE | MC_WRITE | MC_READ) == 0) {
                        memory_card_state_m.fd = -1;
                        memory_card_state_m.sub++;
                    }
                    break;
                case 6:
                case 10:
                case 14:
                case 19: {
                    McTemplate *template;
                    s32 size;

                    if (memory_card_state_m.result >= 0) {
                        if (memory_card_state_m.fd < 0) {
                            memory_card_state_m.fd = memory_card_state_m.result;
                        }
                        calculate_ring_buffer_bounds_m(memcard_data_size[0] << SECTOR_LOG2, &template, &size);
                        switch (memory_card_state_m.sub) {
                            case 6:
                                memory_card_state_m.size = 964;
                                memory_card_state_m.buf = (u8 *)template + template->icon_sys;
                                break;
                            case 10:
                                memory_card_state_m.size = template->icon_size;
                                memory_card_state_m.buf = (u8 *)template + template->icon;
                                break;
                            case 19:
                                if (pause_action_list_mode != 0) {
                                    memory_card_state_m.size = 0x3C00;
                                } else {
                                    memory_card_state_m.size = 0x3C04;
                                }
                                memory_card_state_m.buf = &g_current_level_index_s;
                                break;
                            case 14: {
                                s32 n = memcard_GetDataSize(mc_gamedata);
                                memory_card_state_m.size = n + memcard_GetDataSize(mc_leveldata) * 20 + 8;
                                memory_card_state_m.buf = (u8 *)template + template->empty_save;
                                break;
                            }
                        }
                        if (sce_mc_write_buffer(memory_card_state_m.fd, memory_card_state_m.buf,
                                                memory_card_state_m.size) == 0) {
                            memory_card_state_m.sub++;
                        }
                    } else {
                        memory_card_state_m.error = 10;
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                        memory_card_state_m.busy = 0;
                    }
                    break;
                }
                case 7:
                case 11:
                case 15:
                case 20:
                    if (memory_card_state_m.result == memory_card_state_m.size) {
                        if (sce_mc_close(memory_card_state_m.fd) == 0) {
                            memory_card_state_m.sub++;
                        }
                        break;
                    }
                    memory_card_state_m.error_card = memory_card_state_m.cur;
                    if (memory_card_state_m.result >= 0) {
                        finished_card = &memory_card_state_m;
                        finished_card->error = 11;
                        if (sce_mc_close(finished_card->fd) == 0) {
                            finished_card->busy = 0;
                            goto reset_state;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = 8;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = 7;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = 6;
                    } else {
                        memory_card_state_m.error = 13;
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    break;
                case 8:
                case 12:
                case 16:
                    if (memory_card_state_m.result == 0) {
                        memory_card_state_m.sub++;
                    } else {
                        memory_card_state_m.error = 12;
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                case 17:
                    if (++memory_card_state_m.card[memory_card_state_m.cur].x14 < 5) {
                        memory_card_state_m.sub = 13;
                    } else {
                        memory_card_state_m.sub++;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                case 21:
                    memory_card_state_m.card[0].x14 = CARD_SLOT_NONE;
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.card[0].outdated_parts = 0;
                    break;
            }
            break;

        case CARD_DELETE_SAVE:
            memory_card_state_m.state = CARD_DELETING;
            memory_card_state_m.sub = 0;
            memory_card_state_m.card[memory_card_state_m.cur].x14 = CARD_NO_SAVES;
            /* fall through */
        case CARD_DELETING:
            switch (memory_card_state_m.sub) {
                case 0:
                    if (sce_mc_get_dir(memory_card_state_m.card[memory_card_state_m.cur].port,
                                       memory_card_state_m.card[memory_card_state_m.cur].slot, memcard_dir_search_path,
                                       0, 1, mc_directory) == 0) {
                        memory_card_state_m.sub = 1;
                    }
                    break;
                case 1:
                    if (memory_card_state_m.result == 1) {
                        sprintf(workspace.name, fmt_memcard_path, memcard_save_dir_name, memcard_save_file_name_buffer);
                        STUB_printf(str_memcard_deleting_file, workspace.name);
                        if (sce_mc_delete(memory_card_state_m.card[memory_card_state_m.cur].port,
                                          memory_card_state_m.card[memory_card_state_m.cur].slot,
                                          workspace.name) == 0) {
                            memory_card_state_m.sub = 2;
                        }
                    } else {
                        if (memory_card_state_m.result == 0) {
                            memory_card_state_m.sub = 3;
                        } else {
                            memory_card_state_m.error_card = memory_card_state_m.cur;
                            if (memory_card_state_m.result == MC_NO_CARD) {
                                memory_card_state_m.error = 16;
                            } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                                memory_card_state_m.error = 15;
                            } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                                memory_card_state_m.error = 14;
                            } else {
                                memory_card_state_m.error = 18;
                            }
                            memory_card_state_m.state = CARD_GET_INFO;
                            memory_card_state_m.cur = 0;
                        }
                        memory_card_state_m.busy = 0;
                    }
                    break;
                case 2:
                    if (sce_mc_get_dir(memory_card_state_m.card[memory_card_state_m.cur].port,
                                       memory_card_state_m.card[memory_card_state_m.cur].slot, memcard_dir_search_path,
                                       1, 1, mc_directory) == 0) {
                        memory_card_state_m.sub = 1;
                    }
                    break;
                case 3:
                    if (sce_mc_delete(memory_card_state_m.card[memory_card_state_m.cur].port,
                                      memory_card_state_m.card[memory_card_state_m.cur].slot,
                                      memcard_save_dir_name) == 0) {
                        STUB_printf(str_memcard_deleting_folder, memcard_save_dir_name);
                        memory_card_state_m.sub = 4;
                    }
                    break;
                case 4:
                    if (memory_card_state_m.result != 0) {
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        if (memory_card_state_m.result == -6) {
                            memory_card_state_m.error = 17;
                        } else if (memory_card_state_m.result == MC_NO_CARD) {
                            memory_card_state_m.error = 16;
                        } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                            memory_card_state_m.error = 15;
                        } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                            memory_card_state_m.error = 14;
                        } else {
                            memory_card_state_m.error = 18;
                        }
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    break;
            }
            break;

        case CARD_READ_SLOTS:
            memory_card_state_m.state = CARD_NEXT_SLOT;
            memory_card_state_m.card[memory_card_state_m.cur].x18 = -1;
            memory_card_state_m.xD0 = 0;
            break;

        case CARD_NEXT_SLOT:
            memory_card_state_m.card[memory_card_state_m.cur].x18++;
            if (memory_card_state_m.card[memory_card_state_m.cur].x18 < SAVE_SLOTS) {
                memory_card_state_m.sub = 0;
                memory_card_state_m.state = CARD_READING_SLOT;
            } else {
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.busy = 0;
                memory_card_state_m.card[0].request = 0;
            }
            break;
        case CARD_JOB_LOAD:
            if (memory_card_state_m.card[memory_card_state_m.cur].x14 < 0) {
                memory_card_state_m.error = 19;
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.busy = 0;
                if (memory_card_state_m.card[0].request == 2)
                    memory_card_state_m.card[0].request = 0;
                break;
            }
            memory_card_state_m.xD0 = 0;
            memory_card_state_m.sub = 0;
            memory_card_state_m.state = CARD_LOADING;
            /* fall through */
        case CARD_LOADING:
        case CARD_READING_SLOT:
            switch (memory_card_state_m.sub) {
                case 0:
                    if (memory_card_state_m.state == CARD_READING_SLOT) {
                        sprintf(workspace.name, memcard_slot_path_format,
                                memory_card_state_m.card[memory_card_state_m.cur].x18);
                    } else {
                        sprintf(workspace.name, memcard_slot_path_format,
                                memory_card_state_m.card[memory_card_state_m.cur].x14);
                    }
                    if (sce_mc_open(memory_card_state_m.card[memory_card_state_m.cur].port,
                                    memory_card_state_m.card[memory_card_state_m.cur].slot, workspace.name,
                                    MC_READ) == 0) {
                        memory_card_state_m.sub++;
                    }
                    break;
                case 1:
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.fd = memory_card_state_m.result;
                        memory_card_state_m.sub = 2;
                    } else {
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        if (memory_card_state_m.result == MC_DENIED) {
                            memory_card_state_m.error = 20;
                        } else if (memory_card_state_m.result == MC_NO_CARD) {
                            memory_card_state_m.error = 21;
                        } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                            memory_card_state_m.error = 22;
                        } else if (memory_card_state_m.result == MC_FULL) {
                            memory_card_state_m.error = 23;
                        } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                            memory_card_state_m.error = 24;
                        } else {
                            memory_card_state_m.error = 28;
                        }
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                        if (memory_card_state_m.card[0].request == 2)
                            memory_card_state_m.card[0].request = 0;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                case 2:
                    memory_card_state_m.size = 8;
                    if (sce_mc_read(memory_card_state_m.fd,
                                    &memory_card_state_m.card[memory_card_state_m.cur].game_data_size, 8) == 0) {
                        memory_card_state_m.sub = 3;
                    }
                    break;
                case 3:
                    if (memory_card_state_m.result == memory_card_state_m.size) {
                        memory_card_state_m.busy = 0;
                        memory_card_state_m.sub = 4;
                        break;
                    }
                    memory_card_state_m.error_card = memory_card_state_m.cur;
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.error = 27;
                        if (sce_mc_close(memory_card_state_m.fd) == 0) {
                            memory_card_state_m.state = CARD_GET_INFO;
                            memory_card_state_m.cur = 0;
                            memory_card_state_m.busy = 0;
                            if (memory_card_state_m.card[0].request == 2)
                                memory_card_state_m.card[0].request = 0;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_NO_CARD) {
                        memory_card_state_m.error = 21;
                    } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = 25;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = 26;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = 24;
                    } else {
                        memory_card_state_m.error = 28;
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    if (memory_card_state_m.card[0].request == 2)
                        memory_card_state_m.card[0].request = 0;
                    break;
                case 4:
                    memory_card_state_m.size = memory_card_state_m.card[memory_card_state_m.cur].game_data_size;
                    if (memory_card_state_m.size > 0x1800) {
                        raise_kernel_trap();
                    }
                    if (sce_mc_read(memory_card_state_m.fd, memcard_game_data_buffer, memory_card_state_m.size) == 0) {
                        memory_card_state_m.sub = 5;
                    }
                    break;
                case 5:
                    if (memory_card_state_m.result == memory_card_state_m.size) {
                        if (memory_card_state_m.state == CARD_READING_SLOT) {
                            memcard_RestoreInfo_m(memcard_game_data_buffer, memory_card_state_m.cur,
                                                  memory_card_state_m.card[memory_card_state_m.cur].x18);
                            memory_card_state_m.sub = 8;
                        } else {
                            memory_card_state_m.card[memory_card_state_m.cur].outdated_parts =
                                memcard_RestoreData_m(memcard_game_data_buffer, 0, mc_gamedata);
                            memory_card_state_m.sub = 6;
                        }
                        memory_card_state_m.busy = 0;
                        break;
                    }
                    memory_card_state_m.error_card = memory_card_state_m.cur;
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.error = 27;
                        if (sce_mc_close(memory_card_state_m.fd) == 0) {
                            memory_card_state_m.state = CARD_GET_INFO;
                            memory_card_state_m.cur = 0;
                            memory_card_state_m.busy = 0;
                            if (memory_card_state_m.card[0].request == 2)
                                memory_card_state_m.card[0].request = 0;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_NO_CARD) {
                        memory_card_state_m.error = 21;
                    } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = 25;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = 26;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = 24;
                    } else {
                        memory_card_state_m.error = 28;
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    if (memory_card_state_m.card[0].request == 2)
                        memory_card_state_m.card[0].request = 0;
                    break;
                case 6:
                    memory_card_state_m.size = memory_card_state_m.card[memory_card_state_m.cur].level_data_size;
                    if (memory_card_state_m.size > 0x1000) {
                        raise_kernel_trap();
                    }
                    if (sce_mc_read(memory_card_state_m.fd, memcard_level_data_buffer, memory_card_state_m.size) == 0) {
                        memory_card_state_m.sub = 7;
                    }
                    break;
                case 7:
                    if (memory_card_state_m.result == memory_card_state_m.size) {
                        memory_card_state_m.card[memory_card_state_m.cur].outdated_parts +=
                            memcard_RestoreData_m(memcard_level_data_buffer, memory_card_state_m.xD0, mc_leveldata);
                        if (++memory_card_state_m.xD0 < 20) {
                            memory_card_state_m.sub = 6;
                        } else {
                            memory_card_state_m.sub = 8;
                        }
                        memory_card_state_m.busy = 0;
                        break;
                    }
                    memory_card_state_m.error_card = memory_card_state_m.cur;
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.error = 27;
                        if (sce_mc_close(memory_card_state_m.fd) == 0) {
                            memory_card_state_m.state = CARD_GET_INFO;
                            memory_card_state_m.cur = 0;
                            memory_card_state_m.busy = 0;
                            if (memory_card_state_m.card[0].request == 2)
                                memory_card_state_m.card[0].request = 0;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_NO_CARD) {
                        memory_card_state_m.error = 21;
                    } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = 25;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = 26;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = 24;
                    } else {
                        memory_card_state_m.error = 28;
                    }
                reset_request:
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    if (memory_card_state_m.card[0].request == 2)
                        memory_card_state_m.card[0].request = 0;
                    break;
                case 8:
                    if (sce_mc_close(memory_card_state_m.fd) == 0) {
                        if (memory_card_state_m.state == CARD_READING_SLOT) {
                            memory_card_state_m.busy = 0;
                            memory_card_state_m.state = CARD_NEXT_SLOT;
                        } else {
                            finished_card = &memory_card_state_m;
                            finished_card->card[0].request = 0;
                            goto reset_state;
                        }
                    }
                    break;
            }
            break;

        case CARD_SAVE_GAME:
            if (memory_card_state_m.card[memory_card_state_m.cur].outdated_parts != 0) {
                memory_card_state_m.busy = 0;
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.error = 10007;
                break;
            }
            if (memory_card_state_m.card[memory_card_state_m.cur].x14 < 0) {
                memory_card_state_m.busy = 0;
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.error = 29;
                break;
            }
            memory_card_state_m.sub = 0;
            memory_card_state_m.state = CARD_SAVING_GAME;
            /* fall through */
        case CARD_SAVING_GAME:
            switch (memory_card_state_m.sub) {
                case 0:
                    sprintf(workspace.name, memcard_slot_path_format,
                            memory_card_state_m.card[memory_card_state_m.cur].x14);
                    if (sce_mc_open(memory_card_state_m.card[memory_card_state_m.cur].port,
                                    memory_card_state_m.card[memory_card_state_m.cur].slot, workspace.name,
                                    MC_WRITE) == 0) {
                        memory_card_state_m.sub = 1;
                    }
                    break;
                case 1:
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.fd = memory_card_state_m.result;
                        memory_card_state_m.sub = 2;
                    } else {
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        if (memory_card_state_m.result == MC_DENIED) {
                            memory_card_state_m.error = 30;
                        } else if (memory_card_state_m.result == MC_NO_CARD) {
                            memory_card_state_m.error = 31;
                        } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                            memory_card_state_m.error = 32;
                        } else if (memory_card_state_m.result == MC_FULL) {
                            memory_card_state_m.error = 33;
                        } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                            memory_card_state_m.error = 34;
                        } else {
                            memory_card_state_m.error = 38;
                        }
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                case 2:
                    if (sce_mc_seek(memory_card_state_m.fd, 8, 0) == 0) {
                        memory_card_state_m.sub = 3;
                    }
                    break;
                case 3:
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.sub = 4;
                    } else {
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                        memory_card_state_m.busy = 0;
                    }
                    break;
                case 4:
                    if (sce_mc_write_buffer(memory_card_state_m.fd, memcard_game_data_buffer,
                                            memcard_GetDataSize(mc_gamedata)) == 0) {
                        memory_card_state_m.sub = 5;
                    }
                    break;
                case 5:
                    if (memory_card_state_m.result == memcard_GetDataSize(mc_gamedata)) {
                        memory_card_state_m.sub = 6;
                        break;
                    }
                    memory_card_state_m.error_card = memory_card_state_m.cur;
                    if (memory_card_state_m.result >= 0) {
                        finished_card = &memory_card_state_m;
                        finished_card->error = 37;
                        if (sce_mc_close(finished_card->fd) == 0) {
                            finished_card->busy = 0;
                            goto reset_state;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_NO_CARD) {
                        memory_card_state_m.error = 31;
                    } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = 35;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = 36;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = 34;
                    } else {
                        memory_card_state_m.error = 38;
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    break;
                case 6:
                    if (memory_card_state_m.xD0 == 0) {
                        memory_card_state_m.sub = 8;
                        break;
                    }
                    if (sce_mc_seek(memory_card_state_m.fd, memory_card_state_m.xD0 * memcard_GetDataSize(mc_leveldata),
                                    1) == 0) {
                        memory_card_state_m.sub = 7;
                    }
                    break;
                case 7:
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.sub = 8;
                    } else {
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                        memory_card_state_m.busy = 0;
                    }
                    break;
                case 8:
                    if (sce_mc_write_buffer(memory_card_state_m.fd, memcard_level_data_buffer,
                                            memcard_GetDataSize(mc_leveldata)) == 0) {
                        memory_card_state_m.sub = 9;
                    }
                    break;
                case 9:
                    if (memory_card_state_m.result == memcard_GetDataSize(mc_leveldata)) {
                        memory_card_state_m.sub = 10;
                        break;
                    }
                    memory_card_state_m.error_card = memory_card_state_m.cur;
                    if (memory_card_state_m.result >= 0) {
                        finished_card = &memory_card_state_m;
                        finished_card->error = 37;
                        if (sce_mc_close(finished_card->fd) == 0) {
                            finished_card->busy = 0;
                        reset_state:
                            finished_card->cur = 0;
                            finished_card->state = 0;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_NO_CARD) {
                        memory_card_state_m.error = 31;
                    } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = 35;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = 36;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = 24;
                    } else {
                        memory_card_state_m.error = 28;
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    break;
                case 10:
                    finished_card = &memory_card_state_m;
                    if (sce_mc_close(finished_card->fd) == 0) {
                        finished_card->state = 0;
                        finished_card->cur = 0;
                    }
                    break;
            }
            break;

        case CARD_READ_EMPTY_SAVE: {
            McTemplate *template;
            s32 size;

            calculate_ring_buffer_bounds_m(disc_table_m.memcard_data.size << SECTOR_LOG2, &template, &size);
            start_audio_stream_read_m(template, disc_table_m.memcard_data.sector, disc_table_m.memcard_data.size);
            memory_card_state_m.sub = 18;
            memory_card_state_m.busy = 0;
            break;
        }

        case CARD_EMPTY_SAVE_READ:
            if (cd_read_active[0] == 0) {
                McTemplate *template;
                s32 size;

                calculate_ring_buffer_bounds_m(memcard_data_size[0] << SECTOR_LOG2, &template, &size);
                memory_card_state_m.sub = 19;
                memory_card_state_m.buf = (u8 *)template + template->empty_save;
            }
            memory_card_state_m.busy = 0;
            break;

        case CARD_JOB_SAVE:
            if (memory_card_state_m.card[memory_card_state_m.cur].outdated_parts != 0) {
                memory_card_state_m.busy = 0;
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.error = 10008;
                break;
            }
            if (memory_card_state_m.card[memory_card_state_m.cur].x14 < 0) {
                memory_card_state_m.busy = 0;
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.error = 39;
                break;
            }
            memory_card_state_m.xD0 = 0;
            memory_card_state_m.sub = 0;
            memory_card_state_m.state = CARD_SAVING;
            /* fall through */
        case CARD_SAVING:
            switch (memory_card_state_m.sub) {
                case 0:
                    sprintf(workspace.name, memcard_slot_path_format,
                            memory_card_state_m.card[memory_card_state_m.cur].x14);
                    if (sce_mc_open(memory_card_state_m.card[memory_card_state_m.cur].port,
                                    memory_card_state_m.card[memory_card_state_m.cur].slot, workspace.name,
                                    MC_WRITE) == 0) {
                        memory_card_state_m.sub = 1;
                    }
                    break;
                case 1:
                    if (memory_card_state_m.result >= 0) {
                        s32 n;

                        memory_card_state_m.fd = memory_card_state_m.result;
                        n = memcard_GetDataSize(mc_gamedata);
                        memory_card_state_m.size = n + memcard_GetDataSize(mc_leveldata) * 20 + 8;
                        if (sce_mc_write_buffer(memory_card_state_m.fd, memory_card_state_m.buf,
                                                memory_card_state_m.size) == 0) {
                            memory_card_state_m.sub = 2;
                        }
                        break;
                    }
                    memory_card_state_m.error = 43;
                    memory_card_state_m.error_card = memory_card_state_m.cur;
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    break;
                case 2:
                    if (memory_card_state_m.result == memory_card_state_m.size) {
                        if (sce_mc_close(memory_card_state_m.fd) == 0) {
                            memory_card_state_m.sub = 3;
                        }
                        break;
                    }
                    memory_card_state_m.error_card = memory_card_state_m.cur;
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.error = 11;
                        if (sce_mc_close(memory_card_state_m.fd) == 0) {
                            memory_card_state_m.state = CARD_GET_INFO;
                            memory_card_state_m.cur = 0;
                            memory_card_state_m.busy = 0;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = 40;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = 41;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = 42;
                    } else {
                        memory_card_state_m.error = 45;
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    break;
                case 3:
                    if (memory_card_state_m.result != 0) {
                        memory_card_state_m.error = 44;
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    break;
            }
            break;
    }
}
