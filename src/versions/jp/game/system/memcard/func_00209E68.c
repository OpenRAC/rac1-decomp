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

    /* Each case starts one call to the card, and the next step looks at its answer. When a call fails the error and
       the card are noted, and the next step is CARD_GET_INFO. A file that was only read or written in part is closed
       first. */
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

        /* Did the call work, is it another card than before? The menu learns that from `request`. */
        case CARD_GOT_INFO:
            if (memory_card_state_m.result != 0) {
                memory_card_state_m.card[memory_card_state_m.cur].save_index = CARD_ERROR;
                memory_card_state_m.card[memory_card_state_m.cur].result = memory_card_state_m.result;
                memory_card_state_m.card[memory_card_state_m.cur].outdated_parts = -1;
                memory_card_state_m.card[memory_card_state_m.cur].used_blocks = 0;
                if (memory_card_state_m.card[memory_card_state_m.cur].request == CARD_REQUEST_CHECK) {
                    if (memory_card_state_m.result == -1)
                        memory_card_state_m.card[memory_card_state_m.cur].request = CARD_REQUEST_CHANGED;
                    else
                        memory_card_state_m.card[memory_card_state_m.cur].request = CARD_REQUEST_NONE;
                }
            } else {
                if (memory_card_state_m.card[memory_card_state_m.cur].request == CARD_REQUEST_CHECK)
                    memory_card_state_m.card[memory_card_state_m.cur].request = CARD_REQUEST_NONE;
            }
            if (++memory_card_state_m.cur < 1) {
                memory_card_state_m.state = CARD_GET_INFO;
            } else {
                memory_card_state_m.state = CARD_IDLE;
            }
            memory_card_state_m.busy = 0;
            break;

        /* Starts the job that is asked for, when there is a good card. Else counts frames in `cur`, and looks at the
           card again after CARD_CHECK_FRAMES of them, or at once when that is asked for. */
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
                    memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                }
                memory_card_state_m.job = -1;
                memory_card_state_m.job_card = -1;
            } else {
                memory_card_state_m.cur++;
                if (memory_card_state_m.card[0].request == 3)
                    memory_card_state_m.card[0].request = CARD_REQUEST_CHECK;
                if (memory_card_state_m.cur >= 11 || memory_card_state_m.card[0].request == CARD_REQUEST_CHECK) {
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.state = CARD_GET_INFO;
                }
            }
            memory_card_state_m.busy = 0;
            break;

        /* Formats a card that is not formatted; any other one is left as it is. */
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

        /* The opposite, but with the same test, so nothing happens to a formatted card. */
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

        /* Lists the files in the save folder. */
        case CARD_LOOK_FOR_SAVES:
            if (sce_mc_get_dir(memory_card_state_m.card[memory_card_state_m.cur].port,
                               memory_card_state_m.card[memory_card_state_m.cur].slot, memcard_dir_search_path, 0, 11,
                               memcard_dir_entries_d) == 0) {
                memory_card_state_m.sub = LOOK_STEP_COUNT_FILES;
                memory_card_state_m.state = CARD_CHECK_SAVES;
            }
            break;

        /* A save folder counts only when all its files are there and together have the right size. Then reads the
           sizes at the start of the first save, to see if the saves are from a version with other data, and goes on
           to CARD_READ_SLOTS. */
        case CARD_CHECK_SAVES:
            switch (memory_card_state_m.sub) {
                case LOOK_STEP_COUNT_FILES:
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
                            McDirEntry *entry = &memcard_dir_entries_d[i];
                            char *filename = (char *)((s32)memcard_dir_entries_d + i * 64 + 32);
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
                                if (slot < MEMORY_CARD_SLOTS)
                                    workspace.directory.seen[slot] = 1;
                            }
                        }
                        blocks += (memory_card_state_m.result + 2) / 2;
                        if ((u32)(blocks - 351) < 2 && memory_card_state_m.result == SAVE_FILES && icon0 && icon1 &&
                            icon2 && workspace.directory.seen[0] && workspace.directory.seen[1] &&
                            workspace.directory.seen[2] && workspace.directory.seen[3] && workspace.directory.seen[4]) {
                            memory_card_state_m.card[memory_card_state_m.cur].used_blocks = 0;
                            memory_card_state_m.card[memory_card_state_m.cur].save_index = CARD_SLOT_NONE;
                            memory_card_state_m.sub = LOOK_STEP_OPEN;
                            memory_card_state_m.busy = 0;
                        } else {
                            memory_card_state_m.card[memory_card_state_m.cur].used_blocks = blocks;
                            memory_card_state_m.card[memory_card_state_m.cur].save_index = CARD_NO_SAVES;
                            goto reset_request;
                        }
                    } else {
                        memory_card_state_m.card[memory_card_state_m.cur].save_index = CARD_NO_SAVES;
                        if (memory_card_state_m.result == MC_NO_FORMAT) {
                            memory_card_state_m.error = 3;
                            memory_card_state_m.error_card = memory_card_state_m.cur;
                        } else if (memory_card_state_m.result >= 0) {
                            memory_card_state_m.card[memory_card_state_m.cur].save_index = CARD_NO_SAVES;
                        } else if (memory_card_state_m.result != MC_NOT_FOUND) {
                            memory_card_state_m.error = 4;
                            memory_card_state_m.error_card = memory_card_state_m.cur;
                        }
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                        memory_card_state_m.busy = 0;
                        if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                            memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                    }
                    break;
                case LOOK_STEP_OPEN:
                    sprintf(workspace.directory.name, memcard_slot_path_format, 0);
                    if (sce_mc_open(memory_card_state_m.card[memory_card_state_m.cur].port,
                                    memory_card_state_m.card[memory_card_state_m.cur].slot, workspace.directory.name,
                                    MC_READ) == 0) {
                        memory_card_state_m.sub++;
                    }
                    break;
                case LOOK_STEP_OPENED:
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.fd = memory_card_state_m.result;
                        memory_card_state_m.sub = LOOK_STEP_READ_SIZES;
                    } else {
                        memory_card_state_m.card[memory_card_state_m.cur].save_index = CARD_NO_SAVES;
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        if (memory_card_state_m.result == MC_TOO_MANY_OPEN) {
                            memory_card_state_m.error = 10000;
                        } else if (memory_card_state_m.result == MC_DENIED) {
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
                        if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                            memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                case LOOK_STEP_READ_SIZES:
                    memory_card_state_m.size = 8;
                    if (sce_mc_read(memory_card_state_m.fd,
                                    &memory_card_state_m.card[memory_card_state_m.cur].game_data_size, 8) == 0) {
                        memory_card_state_m.sub = LOOK_STEP_SIZES_READ;
                    }
                    break;
                case LOOK_STEP_SIZES_READ:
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
                        memory_card_state_m.sub = LOOK_STEP_CLOSE;
                    } else {
                        memory_card_state_m.card[memory_card_state_m.cur].save_index = CARD_NO_SAVES;
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        if (memory_card_state_m.result >= 0) {
                            memory_card_state_m.error = 10006;
                            if (sce_mc_close(memory_card_state_m.fd) == 0) {
                                memory_card_state_m.state = CARD_GET_INFO;
                                memory_card_state_m.cur = 0;
                                memory_card_state_m.busy = 0;
                                if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                                    memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                            }
                            break;
                        }
                        if (memory_card_state_m.result == MC_DENIED) {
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
                        if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                            memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                    }
                    break;
                case LOOK_STEP_CLOSE:
                    if (sce_mc_close(memory_card_state_m.fd) == 0) {
                        memory_card_state_m.busy = 0;
                        memory_card_state_m.state = CARD_READ_SLOTS;
                    }
                    break;
            }
            break;

        /* Makes the folder with its icons and five empty saves; those come from the disc. */
        case CARD_CREATE_SAVE:
            memory_card_state_m.state = CARD_CREATING;
            memory_card_state_m.sub = CREATE_STEP_CHECK_ROOM;
            memory_card_state_m.card[memory_card_state_m.cur].save_index = 0;
            /* fall through */
        case CARD_CREATING:
            switch (memory_card_state_m.sub) {
                case CREATE_STEP_CHECK_ROOM:
                    if (memory_card_state_m.card[memory_card_state_m.cur].free +
                            memory_card_state_m.card[memory_card_state_m.cur].used_blocks >=
                        351) {
                        memory_card_state_m.sub = CREATE_STEP_MAKE_FOLDER;
                    } else {
                        memory_card_state_m.error = 7;
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                case CREATE_STEP_MAKE_FOLDER:
                    if (sce_mc_mkdir(memory_card_state_m.card[memory_card_state_m.cur].port,
                                     memory_card_state_m.card[memory_card_state_m.cur].slot,
                                     memcard_save_dir_name) == 0) {
                        memory_card_state_m.sub = CREATE_STEP_FOLDER_MADE;
                    }
                    break;
                case CREATE_STEP_FOLDER_MADE:
                    if (memory_card_state_m.result == 0 || memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.sub = CREATE_STEP_READ_DISC;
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
                case CREATE_STEP_READ_DISC: {
                    McTemplate *template;
                    s32 size;

                    calculate_ring_buffer_bounds_m(disc_table_m.memcard_data.size << SECTOR_LOG2, &template, &size);
                    start_audio_stream_read_m(template, disc_table_m.memcard_data.sector,
                                              disc_table_m.memcard_data.size);
                    memory_card_state_m.sub = CREATE_STEP_WAIT_FOR_DISC;
                    memory_card_state_m.busy = 0;
                    break;
                }
                case CREATE_STEP_WAIT_FOR_DISC:
                    if (cd_read_active[0] == 0) {
                        memory_card_state_m.sub = CREATE_STEP_OPEN_ICON_SYS;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                /* Opens the next of the files; `sub` says which. */
                case CREATE_STEP_OPEN_ICON_SYS:
                case CREATE_STEP_OPEN_ICON:
                case CREATE_STEP_OPEN_SAVE:
                case CREATE_STEP_OPEN_LAST_FILE:
                    switch (memory_card_state_m.sub) {
                        case CREATE_STEP_OPEN_ICON_SYS:
                            libc_strcpy(workspace.name, memcard_icon_path_a);
                            break;
                        case CREATE_STEP_OPEN_ICON:
                            libc_strcpy(workspace.name, memcard_icon_path_b);
                            break;
                        case CREATE_STEP_OPEN_LAST_FILE:
                            libc_strcpy(workspace.name, memcard_folder_named_file_path);
                            break;
                        case CREATE_STEP_OPEN_SAVE:
                            sprintf(workspace.name, memcard_slot_path_format,
                                    memory_card_state_m.card[memory_card_state_m.cur].save_index);
                            break;
                    }
                    if (sce_mc_open(memory_card_state_m.card[memory_card_state_m.cur].port,
                                    memory_card_state_m.card[memory_card_state_m.cur].slot, workspace.name,
                                    MC_CREATE | MC_WRITE | MC_READ) == 0) {
                        memory_card_state_m.fd = -1;
                        memory_card_state_m.sub++;
                    }
                    break;
                /* Writes it. The answer was the number of the file. */
                case CREATE_STEP_WRITE_ICON_SYS:
                case CREATE_STEP_WRITE_ICON:
                case CREATE_STEP_WRITE_SAVE:
                case CREATE_STEP_WRITE_LAST_FILE: {
                    McTemplate *template;
                    s32 size;

                    if (memory_card_state_m.result >= 0) {
                        if (memory_card_state_m.fd < 0) {
                            memory_card_state_m.fd = memory_card_state_m.result;
                        }
                        calculate_ring_buffer_bounds_m(memcard_data_size[0] << SECTOR_LOG2, &template, &size);
                        switch (memory_card_state_m.sub) {
                            case CREATE_STEP_WRITE_ICON_SYS:
                                memory_card_state_m.size = 964;
                                memory_card_state_m.buf = (u8 *)template + template->icon_sys;
                                break;
                            case CREATE_STEP_WRITE_ICON:
                                memory_card_state_m.size = template->icon_size;
                                memory_card_state_m.buf = (u8 *)template + template->icon;
                                break;
                            /* The third file: 15 KB of the memory from g_current_level_index on. No code here reads
                               it again. */
                            case CREATE_STEP_WRITE_LAST_FILE:
                                if (pause_action_list_mode != 0) {
                                    memory_card_state_m.size = 0x3C00;
                                } else {
                                    memory_card_state_m.size = 0x3C04;
                                }
                                memory_card_state_m.buf = &g_current_level_index_s;
                                break;
                            case CREATE_STEP_WRITE_SAVE: {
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
                /* All of it written? Then closes it. */
                case CREATE_STEP_CLOSE_ICON_SYS:
                case CREATE_STEP_CLOSE_ICON:
                case CREATE_STEP_CLOSE_SAVE:
                case CREATE_STEP_CLOSE_LAST_FILE:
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
                /* Is it closed? Goes on to the next file, or to CREATE_STEP_NEXT_SAVE. */
                case CREATE_STEP_ICON_SYS_CLOSED:
                case CREATE_STEP_ICON_CLOSED:
                case CREATE_STEP_SAVE_CLOSED:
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
                case CREATE_STEP_NEXT_SAVE:
                    if (++memory_card_state_m.card[memory_card_state_m.cur].save_index < 5) {
                        memory_card_state_m.sub = CREATE_STEP_OPEN_SAVE;
                    } else {
                        memory_card_state_m.sub++;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                case CREATE_STEP_DONE:
                    memory_card_state_m.card[0].save_index = CARD_SLOT_NONE;
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.card[0].outdated_parts = 0;
                    break;
            }
            break;

        /* Deletes what is in the folder, one file after the other, then the folder. */
        case CARD_DELETE_SAVE:
            memory_card_state_m.state = CARD_DELETING;
            memory_card_state_m.sub = DELETE_STEP_FIND_FIRST;
            memory_card_state_m.card[memory_card_state_m.cur].save_index = CARD_NO_SAVES;
            /* fall through */
        case CARD_DELETING:
            switch (memory_card_state_m.sub) {
                case DELETE_STEP_FIND_FIRST:
                    if (sce_mc_get_dir(memory_card_state_m.card[memory_card_state_m.cur].port,
                                       memory_card_state_m.card[memory_card_state_m.cur].slot, memcard_dir_search_path,
                                       0, 1, memcard_dir_entries_d) == 0) {
                        memory_card_state_m.sub = DELETE_STEP_DELETE_FILE;
                    }
                    break;
                case DELETE_STEP_DELETE_FILE:
                    if (memory_card_state_m.result == 1) {
                        sprintf(workspace.name, fmt_memcard_path, memcard_save_dir_name, memcard_save_file_name_buffer);
                        STUB_printf(str_memcard_deleting_file, workspace.name);
                        if (sce_mc_delete(memory_card_state_m.card[memory_card_state_m.cur].port,
                                          memory_card_state_m.card[memory_card_state_m.cur].slot,
                                          workspace.name) == 0) {
                            memory_card_state_m.sub = DELETE_STEP_FIND_NEXT;
                        }
                    } else {
                        if (memory_card_state_m.result == 0) {
                            memory_card_state_m.sub = DELETE_STEP_DELETE_FOLDER;
                        } else {
                            memory_card_state_m.error_card = memory_card_state_m.cur;
                            if (memory_card_state_m.result == MC_DENIED) {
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
                case DELETE_STEP_FIND_NEXT:
                    if (sce_mc_get_dir(memory_card_state_m.card[memory_card_state_m.cur].port,
                                       memory_card_state_m.card[memory_card_state_m.cur].slot, memcard_dir_search_path,
                                       1, 1, memcard_dir_entries_d) == 0) {
                        memory_card_state_m.sub = DELETE_STEP_DELETE_FILE;
                    }
                    break;
                case DELETE_STEP_DELETE_FOLDER:
                    if (sce_mc_delete(memory_card_state_m.card[memory_card_state_m.cur].port,
                                      memory_card_state_m.card[memory_card_state_m.cur].slot,
                                      memcard_save_dir_name) == 0) {
                        STUB_printf(str_memcard_deleting_folder, memcard_save_dir_name);
                        memory_card_state_m.sub = DELETE_STEP_FOLDER_DELETED;
                    }
                    break;
                case DELETE_STEP_FOLDER_DELETED:
                    if (memory_card_state_m.result != 0) {
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        if (memory_card_state_m.result == -6) {
                            memory_card_state_m.error = 17;
                        } else if (memory_card_state_m.result == MC_DENIED) {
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

        /* Reads the data of the game from each of the five saves, for the list in the menu. */
        case CARD_READ_SLOTS:
            memory_card_state_m.state = CARD_NEXT_SLOT;
            memory_card_state_m.card[memory_card_state_m.cur].slot_being_read = -1;
            memory_card_state_m.level_index = 0;
            break;

        case CARD_NEXT_SLOT:
            memory_card_state_m.card[memory_card_state_m.cur].slot_being_read++;
            if (memory_card_state_m.card[memory_card_state_m.cur].slot_being_read < MEMORY_CARD_SLOTS) {
                memory_card_state_m.sub = LOAD_STEP_OPEN;
                memory_card_state_m.state = CARD_READING_SLOT;
            } else {
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.busy = 0;
                memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
            }
            break;
        /* Loads a save: the sizes, the data of the game, then that of each level. */
        case CARD_JOB_LOAD:
            if (memory_card_state_m.card[memory_card_state_m.cur].save_index < 0) {
                memory_card_state_m.error = 19;
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.busy = 0;
                if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                    memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                break;
            }
            memory_card_state_m.level_index = 0;
            memory_card_state_m.sub = LOAD_STEP_OPEN;
            memory_card_state_m.state = CARD_LOADING;
            /* fall through */
        /* Both read a save in the same way. CARD_READING_SLOT only takes what the menu shows, and stops after the
           data of the game. */
        case CARD_LOADING:
        case CARD_READING_SLOT:
            switch (memory_card_state_m.sub) {
                case LOAD_STEP_OPEN:
                    if (memory_card_state_m.state == CARD_READING_SLOT) {
                        sprintf(workspace.name, memcard_slot_path_format,
                                memory_card_state_m.card[memory_card_state_m.cur].slot_being_read);
                    } else {
                        sprintf(workspace.name, memcard_slot_path_format,
                                memory_card_state_m.card[memory_card_state_m.cur].save_index);
                    }
                    if (sce_mc_open(memory_card_state_m.card[memory_card_state_m.cur].port,
                                    memory_card_state_m.card[memory_card_state_m.cur].slot, workspace.name,
                                    MC_READ) == 0) {
                        memory_card_state_m.sub++;
                    }
                    break;
                case LOAD_STEP_OPENED:
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.fd = memory_card_state_m.result;
                        memory_card_state_m.sub = LOAD_STEP_READ_SIZES;
                    } else {
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        if (memory_card_state_m.result == MC_TOO_MANY_OPEN) {
                            memory_card_state_m.error = 20;
                        } else if (memory_card_state_m.result == MC_DENIED) {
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
                        if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                            memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                case LOAD_STEP_READ_SIZES:
                    memory_card_state_m.size = 8;
                    if (sce_mc_read(memory_card_state_m.fd,
                                    &memory_card_state_m.card[memory_card_state_m.cur].game_data_size, 8) == 0) {
                        memory_card_state_m.sub = LOAD_STEP_SIZES_READ;
                    }
                    break;
                case LOAD_STEP_SIZES_READ:
                    if (memory_card_state_m.result == memory_card_state_m.size) {
                        memory_card_state_m.busy = 0;
                        memory_card_state_m.sub = LOAD_STEP_READ_GAME;
                        break;
                    }
                    memory_card_state_m.error_card = memory_card_state_m.cur;
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.error = 27;
                        if (sce_mc_close(memory_card_state_m.fd) == 0) {
                            memory_card_state_m.state = CARD_GET_INFO;
                            memory_card_state_m.cur = 0;
                            memory_card_state_m.busy = 0;
                            if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                                memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_DENIED) {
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
                    if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                        memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                    break;
                case LOAD_STEP_READ_GAME:
                    memory_card_state_m.size = memory_card_state_m.card[memory_card_state_m.cur].game_data_size;
                    if (memory_card_state_m.size > 0x1800) {
                        raise_kernel_trap();
                    }
                    if (sce_mc_read(memory_card_state_m.fd, memcard_game_data_buffer, memory_card_state_m.size) == 0) {
                        memory_card_state_m.sub = LOAD_STEP_GAME_READ;
                    }
                    break;
                case LOAD_STEP_GAME_READ:
                    if (memory_card_state_m.result == memory_card_state_m.size) {
                        if (memory_card_state_m.state == CARD_READING_SLOT) {
                            memcard_RestoreInfo_m(memcard_game_data_buffer, memory_card_state_m.cur,
                                                  memory_card_state_m.card[memory_card_state_m.cur].slot_being_read);
                            memory_card_state_m.sub = LOAD_STEP_CLOSE;
                        } else {
                            memory_card_state_m.card[memory_card_state_m.cur].outdated_parts =
                                memcard_RestoreData_m(memcard_game_data_buffer, 0, mc_gamedata);
                            memory_card_state_m.sub = LOAD_STEP_READ_LEVEL;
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
                            if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                                memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_DENIED) {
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
                    if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                        memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                    break;
                case LOAD_STEP_READ_LEVEL:
                    memory_card_state_m.size = memory_card_state_m.card[memory_card_state_m.cur].level_data_size;
                    if (memory_card_state_m.size > 0x1000) {
                        raise_kernel_trap();
                    }
                    if (sce_mc_read(memory_card_state_m.fd, memcard_level_data_buffer, memory_card_state_m.size) == 0) {
                        memory_card_state_m.sub = LOAD_STEP_LEVEL_READ;
                    }
                    break;
                case LOAD_STEP_LEVEL_READ:
                    if (memory_card_state_m.result == memory_card_state_m.size) {
                        memory_card_state_m.card[memory_card_state_m.cur].outdated_parts += memcard_RestoreData_m(
                            memcard_level_data_buffer, memory_card_state_m.level_index, mc_leveldata);
                        if (++memory_card_state_m.level_index < 20) {
                            memory_card_state_m.sub = LOAD_STEP_READ_LEVEL;
                        } else {
                            memory_card_state_m.sub = LOAD_STEP_CLOSE;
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
                            if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                                memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_DENIED) {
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
                    if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                        memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                    break;
                case LOAD_STEP_CLOSE:
                    if (sce_mc_close(memory_card_state_m.fd) == 0) {
                        if (memory_card_state_m.state == CARD_READING_SLOT) {
                            memory_card_state_m.busy = 0;
                            memory_card_state_m.state = CARD_NEXT_SLOT;
                        } else {
                            finished_card = &memory_card_state_m;
                            finished_card->card[0].request = CARD_REQUEST_NONE;
                            goto reset_state;
                        }
                    }
                    break;
            }
            break;

        /* Writes the data of the game, and of one level, over those in the save. Not when the save has other sizes. */
        case CARD_SAVE_GAME:
            if (memory_card_state_m.card[memory_card_state_m.cur].outdated_parts != 0) {
                memory_card_state_m.busy = 0;
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.error = 10007;
                break;
            }
            if (memory_card_state_m.card[memory_card_state_m.cur].save_index < 0) {
                memory_card_state_m.busy = 0;
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.error = 29;
                break;
            }
            memory_card_state_m.sub = SAVE_STEP_OPEN;
            memory_card_state_m.state = CARD_SAVING_GAME;
            /* fall through */
        case CARD_SAVING_GAME:
            switch (memory_card_state_m.sub) {
                case SAVE_STEP_OPEN:
                    sprintf(workspace.name, memcard_slot_path_format,
                            memory_card_state_m.card[memory_card_state_m.cur].save_index);
                    if (sce_mc_open(memory_card_state_m.card[memory_card_state_m.cur].port,
                                    memory_card_state_m.card[memory_card_state_m.cur].slot, workspace.name,
                                    MC_WRITE) == 0) {
                        memory_card_state_m.sub = SAVE_STEP_OPENED;
                    }
                    break;
                case SAVE_STEP_OPENED:
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.fd = memory_card_state_m.result;
                        memory_card_state_m.sub = SAVE_STEP_SEEK_GAME;
                    } else {
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        if (memory_card_state_m.result == MC_TOO_MANY_OPEN) {
                            memory_card_state_m.error = 30;
                        } else if (memory_card_state_m.result == MC_DENIED) {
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
                case SAVE_STEP_SEEK_GAME:
                    if (sce_mc_seek(memory_card_state_m.fd, 8, 0) == 0) {
                        memory_card_state_m.sub = SAVE_STEP_AT_GAME;
                    }
                    break;
                case SAVE_STEP_AT_GAME:
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.sub = SAVE_STEP_WRITE_GAME;
                    } else {
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                        memory_card_state_m.busy = 0;
                    }
                    break;
                case SAVE_STEP_WRITE_GAME:
                    if (sce_mc_write_buffer(memory_card_state_m.fd, memcard_game_data_buffer,
                                            memcard_GetDataSize(mc_gamedata)) == 0) {
                        memory_card_state_m.sub = SAVE_STEP_GAME_WRITTEN;
                    }
                    break;
                case SAVE_STEP_GAME_WRITTEN:
                    if (memory_card_state_m.result == memcard_GetDataSize(mc_gamedata)) {
                        memory_card_state_m.sub = SAVE_STEP_SEEK_LEVEL;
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
                    if (memory_card_state_m.result == MC_DENIED) {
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
                case SAVE_STEP_SEEK_LEVEL:
                    if (memory_card_state_m.level_index == 0) {
                        memory_card_state_m.sub = SAVE_STEP_WRITE_LEVEL;
                        break;
                    }
                    if (sce_mc_seek(memory_card_state_m.fd,
                                    memory_card_state_m.level_index * memcard_GetDataSize(mc_leveldata), 1) == 0) {
                        memory_card_state_m.sub = SAVE_STEP_AT_LEVEL;
                    }
                    break;
                case SAVE_STEP_AT_LEVEL:
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.sub = SAVE_STEP_WRITE_LEVEL;
                    } else {
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                        memory_card_state_m.busy = 0;
                    }
                    break;
                case SAVE_STEP_WRITE_LEVEL:
                    if (sce_mc_write_buffer(memory_card_state_m.fd, memcard_level_data_buffer,
                                            memcard_GetDataSize(mc_leveldata)) == 0) {
                        memory_card_state_m.sub = SAVE_STEP_LEVEL_WRITTEN;
                    }
                    break;
                case SAVE_STEP_LEVEL_WRITTEN:
                    if (memory_card_state_m.result == memcard_GetDataSize(mc_leveldata)) {
                        memory_card_state_m.sub = SAVE_STEP_CLOSE;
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
                    /* BUG: 24 and 28 are the numbers for loading; 34 and 38 above are those for saving. */
                    if (memory_card_state_m.result == MC_DENIED) {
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
                case SAVE_STEP_CLOSE:
                    finished_card = &memory_card_state_m;
                    if (sce_mc_close(finished_card->fd) == 0) {
                        finished_card->state = 0;
                        finished_card->cur = 0;
                    }
                    break;
            }
            break;

        /* BUG: this step and the next set `sub` to the number of the step that follows, not `state`. So this one would
           read the file again each frame. No code asks for it (MemoryCardState.job). */
        case CARD_READ_EMPTY_SAVE: {
            McTemplate *template;
            s32 size;

            calculate_ring_buffer_bounds_m(disc_table_m.memcard_data.size << SECTOR_LOG2, &template, &size);
            start_audio_stream_read_m(template, disc_table_m.memcard_data.sector, disc_table_m.memcard_data.size);
            memory_card_state_m.sub = CARD_EMPTY_SAVE_READ;
            memory_card_state_m.busy = 0;
            break;
        }

        case CARD_EMPTY_SAVE_READ:
            if (cd_read_active[0] == 0) {
                McTemplate *template;
                s32 size;

                calculate_ring_buffer_bounds_m(memcard_data_size[0] << SECTOR_LOG2, &template, &size);
                memory_card_state_m.sub = CARD_JOB_SAVE;
                memory_card_state_m.buf = (u8 *)template + template->empty_save;
            }
            memory_card_state_m.busy = 0;
            break;

        /* Writes a whole save from MemoryCardState.buf. */
        case CARD_JOB_SAVE:
            if (memory_card_state_m.card[memory_card_state_m.cur].outdated_parts != 0) {
                memory_card_state_m.busy = 0;
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.error = 10008;
                break;
            }
            if (memory_card_state_m.card[memory_card_state_m.cur].save_index < 0) {
                memory_card_state_m.busy = 0;
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.error = 39;
                break;
            }
            memory_card_state_m.level_index = 0;
            memory_card_state_m.sub = WHOLE_STEP_OPEN;
            memory_card_state_m.state = CARD_SAVING;
            /* fall through */
        case CARD_SAVING:
            switch (memory_card_state_m.sub) {
                case WHOLE_STEP_OPEN:
                    sprintf(workspace.name, memcard_slot_path_format,
                            memory_card_state_m.card[memory_card_state_m.cur].save_index);
                    if (sce_mc_open(memory_card_state_m.card[memory_card_state_m.cur].port,
                                    memory_card_state_m.card[memory_card_state_m.cur].slot, workspace.name,
                                    MC_WRITE) == 0) {
                        memory_card_state_m.sub = WHOLE_STEP_WRITE;
                    }
                    break;
                case WHOLE_STEP_WRITE:
                    if (memory_card_state_m.result >= 0) {
                        s32 n;

                        memory_card_state_m.fd = memory_card_state_m.result;
                        n = memcard_GetDataSize(mc_gamedata);
                        memory_card_state_m.size = n + memcard_GetDataSize(mc_leveldata) * 20 + 8;
                        if (sce_mc_write_buffer(memory_card_state_m.fd, memory_card_state_m.buf,
                                                memory_card_state_m.size) == 0) {
                            memory_card_state_m.sub = WHOLE_STEP_CLOSE;
                        }
                        break;
                    }
                    memory_card_state_m.error = 43;
                    memory_card_state_m.error_card = memory_card_state_m.cur;
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    break;
                case WHOLE_STEP_CLOSE:
                    if (memory_card_state_m.result == memory_card_state_m.size) {
                        if (sce_mc_close(memory_card_state_m.fd) == 0) {
                            memory_card_state_m.sub = WHOLE_STEP_CLOSED;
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
                case WHOLE_STEP_CLOSED:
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
