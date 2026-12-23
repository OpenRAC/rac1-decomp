/* McCard without used_blocks and request: these versions do not have the two. All behind them is 8 bytes lower. */
typedef struct {
    s32 port;
    s32 slot;
    s32 type;
    s32 free;
    s32 format;
    s32 save_index;
    s32 slot_being_read;
    s32 result;
    McSaveSlot slots[MEMORY_CARD_SLOTS];
    s32 outdated_parts;
    s32 game_data_size;
    s32 level_data_size;
} McCardV1;

typedef struct {
    McCardV1 card[1];
    s32 cmd;
    s32 result;
    s32 chosen_card;
    s32 cur;
    s32 level_index;
    s32 busy;
    s32 fd;
    s32 state;
    s32 sub;
    s32 job;
    s32 job_card;
    s32 error;
    s32 error_card;
    void *buf;
    s32 size;
    s32 save_requests;
} MemoryCardStateV1;

/* mc_change_dir, only in these versions (src/core/mc/memory_card.c), and three things of the shared file, each at its
   address here. */
#if defined(VERSION_US)
extern s32 mc_change_dir(s32, s32, char *, s32) __asm__("func_U_001240C0");
extern char path_format_v1[] __asm__("D_U_0015FE98");
extern char str_deleting_v1[] __asm__("D_U_0015FEA0");
extern char level_data_buffer_v1[] __asm__("D_U_001506D0");
#else
extern s32 mc_change_dir(s32, s32, char *, s32) __asm__("func_E1_001240C0");
extern char path_format_v1[] __asm__("D_E1_0015FE58");
extern char str_deleting_v1[] __asm__("D_E1_0015FE60");
extern char level_data_buffer_v1[] __asm__("D_E1_001506D0");
#endif

#define MC (*(MemoryCardStateV1 *)&memory_card_state_m)

/* The US and PAL v1.00 version. The shared one, in src/game/system/memcard.c, says what it does. */
void memcard_update_state(void) {
    char workspace[64];

    if (MC.busy) {
        MC.busy = sce_mc_sync(1, &MC.cmd, &MC.result) == 0;
        return;
    }
    MC.busy = 1;

    switch (MC.state) {
        case CARD_GET_INFO:
            if (MC.cur < 0) {
                MC.cur = 0;
            }
            if (sce_mc_get_info(MC.card[MC.cur].port, MC.card[MC.cur].slot, &MC.card[MC.cur].type,
                                &MC.card[MC.cur].free, &MC.card[MC.cur].format) == 0) {
                MC.state = CARD_GOT_INFO;
            }
            break;

        /* Did the call work? */
        case CARD_GOT_INFO:
            if (MC.result != 0) {
                MC.card[MC.cur].save_index = -3;
                MC.card[MC.cur].result = MC.result;
                MC.card[MC.cur].outdated_parts = -1;
            }
            if (++MC.cur < 1) {
                MC.state = CARD_GET_INFO;
            } else {
                MC.state = CARD_IDLE;
            }
            MC.busy = 0;
            break;

        /* Starts the job that is asked for, when there is a good card. Else counts frames in `cur`, and looks at the
           card again after 31 of them. */
        case CARD_IDLE:
            if (MC.job >= 0) {
                if (MC.card[0].result == 0) {
                    if (MC.job_card >= 0) {
                        MC.cur = MC.job_card;
                        MC.state = MC.job;
                        MC.error = 0;
                    } else {
                        MC.error = 10010;
                    }
                }
                MC.job = -1;
                MC.job_card = -1;
            } else {
                MC.cur++;
                if (MC.cur >= 31) {
                    MC.cur = 0;
                    MC.state = CARD_GET_INFO;
                }
            }
            MC.busy = 0;
            break;

        /* Formats a card that is not formatted; any other one is left as it is. */
        case CARD_FORMAT:
            if (MC.card[MC.cur].format == 0) {
                if (sce_mc_format(MC.card[MC.cur].port, MC.card[MC.cur].slot) == 0) {
                    MC.state = CARD_FORMATTING;
                }
                break;
            }
            MC.busy = 0;
            MC.state = CARD_IDLE;
            break;

        case CARD_FORMATTING:
            if (MC.result != 0) {
                MC.error = 1;
                MC.error_card = MC.cur;
            }
            MC.state = CARD_GET_INFO;
            MC.cur = 0;
            MC.busy = 0;
            break;

        /* The opposite, but with the same test, so nothing happens to a formatted card. */
        case CARD_UNFORMAT:
            if (MC.card[MC.cur].format == 0) {
                if (sce_mc_unformat(MC.card[MC.cur].port, MC.card[MC.cur].slot) == 0) {
                    MC.state = CARD_UNFORMATTING;
                }
                break;
            }
            MC.busy = 0;
            MC.state = CARD_IDLE;
            break;

        case CARD_UNFORMATTING:
            if (MC.result != 0) {
                MC.error = 2;
                MC.error_card = MC.cur;
            }
            MC.state = CARD_GET_INFO;
            MC.cur = 0;
            MC.busy = 0;
            break;

        /* Is there a save folder? */
        case CARD_LOOK_FOR_SAVES:
            if (mc_change_dir(MC.card[MC.cur].port, MC.card[MC.cur].slot, memcard_save_dir_name, 0) == 0) {
                MC.sub = LOOK_STEP_COUNT_FILES;
                MC.state = CARD_CHECK_SAVES;
            }
            break;

        /* Reads the sizes at the start of the first save, to see if the saves are from a version with other data, and
           goes on to CARD_READ_SLOTS. */
        case CARD_CHECK_SAVES:
            switch (MC.sub) {
                case LOOK_STEP_COUNT_FILES:
                    if (MC.result == 0) {
                        if (MC.card[MC.cur].save_index < 0) {
                            MC.card[MC.cur].save_index = CARD_SLOT_NONE;
                        }
                        MC.sub = LOOK_STEP_OPEN;
                        MC.busy = 0;
                    } else {
                        MC.card[MC.cur].save_index = CARD_NO_SAVES;
                        if (MC.result == MC_NO_FORMAT) {
                            MC.error = 3;
                            MC.error_card = MC.cur;
                        } else if (MC.result != MC_NOT_FOUND) {
                            MC.error = 4;
                            MC.error_card = MC.cur;
                        }
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                        MC.busy = 0;
                    }
                    break;
                case LOOK_STEP_OPEN:
                    sprintf(workspace, memcard_slot_path_format, 0);
                    if (sce_mc_open(MC.card[MC.cur].port, MC.card[MC.cur].slot, workspace, 1) == 0) {
                        MC.sub++;
                    }
                    break;
                case LOOK_STEP_OPENED:
                    if (MC.result >= 0) {
                        MC.fd = MC.result;
                        MC.sub = LOOK_STEP_READ_SIZES;
                    } else {
                        MC.card[MC.cur].save_index = CARD_NO_SAVES;
                        MC.error_card = MC.cur;
                        if (MC.result == MC_TOO_MANY_OPEN) {
                            MC.error = 10000;
                        } else if (MC.result == MC_DENIED) {
                            MC.error = 10001;
                        } else if (MC.result == MC_NOT_FOUND) {
                            MC.error = 10002;
                        } else if (MC.result == MC_FULL) {
                            MC.error = 10003;
                        } else if (MC.result == MC_NO_FORMAT) {
                            MC.error = 3;
                        } else {
                            MC.error = 4;
                        }
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                    }
                    MC.busy = 0;
                    break;
                case LOOK_STEP_READ_SIZES:
                    MC.size = 8;
                    if (sce_mc_read(MC.fd, &MC.card[MC.cur].game_data_size, 8) == 0) {
                        MC.sub = LOOK_STEP_SIZES_READ;
                    }
                    break;
                case LOOK_STEP_SIZES_READ:
                    if (MC.result == MC.size) {
                        MC.card[MC.cur].outdated_parts = 0;
                        if (MC.card[MC.cur].game_data_size != memcard_GetDataSize(mc_gamedata)) {
                            MC.card[MC.cur].outdated_parts++;
                        }
                        if (MC.card[MC.cur].level_data_size != memcard_GetDataSize(mc_leveldata)) {
                            MC.card[MC.cur].outdated_parts++;
                        }
                        MC.busy = 0;
                        MC.sub = LOOK_STEP_CLOSE;
                    } else {
                        MC.card[MC.cur].save_index = CARD_NO_SAVES;
                        MC.error_card = MC.cur;
                        if (MC.result >= 0) {
                            MC.error = 10006;
                            if (sce_mc_close(MC.fd) == 0) {
                                MC.state = CARD_GET_INFO;
                                MC.cur = 0;
                                MC.busy = 0;
                            }
                            break;
                        }
                        if (MC.result == MC_DENIED) {
                            MC.error = 10001;
                        } else if (MC.result == MC_NOT_FOUND) {
                            MC.error = 10004;
                        } else if (MC.result == MC_FULL) {
                            MC.error = 10005;
                        } else if (MC.result == MC_NO_FORMAT) {
                            MC.error = 3;
                        } else {
                            MC.error = 4;
                        }
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                        MC.busy = 0;
                    }
                    break;
                case LOOK_STEP_CLOSE:
                    if (sce_mc_close(MC.fd) == 0) {
                        MC.busy = 0;
                        MC.state = CARD_READ_SLOTS;
                    }
                    break;
            }
            break;

        /* Makes the folder with its icons and five empty saves; those come from the disc. */
        case CARD_CREATE_SAVE:
            MC.state = CARD_CREATING;
            MC.sub = CREATE_STEP_CHECK_ROOM;
            MC.card[MC.cur].save_index = 0;
            /* fall through */
        case CARD_CREATING:
            switch (MC.sub) {
                case CREATE_STEP_CHECK_ROOM:
                    if (MC.card[MC.cur].free >= CARD_SAVE_KB) {
                        MC.sub = CREATE_STEP_MAKE_FOLDER;
                    } else {
                        MC.error = 7;
                        MC.error_card = MC.cur;
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                    }
                    MC.busy = 0;
                    break;
                case CREATE_STEP_MAKE_FOLDER:
                    if (sce_mc_mkdir(MC.card[MC.cur].port, MC.card[MC.cur].slot, memcard_save_dir_name) == 0) {
                        MC.sub = CREATE_STEP_FOLDER_MADE;
                    }
                    break;
                case CREATE_STEP_FOLDER_MADE:
                    if (MC.result == 0 || MC.result == MC_NOT_FOUND) {
                        MC.sub = CREATE_STEP_READ_DISC;
                        break;
                    }
                    MC.error_card = MC.cur;
                    if (MC.result == MC_FULL) {
                        MC.error = 7;
                    } else if (MC.result == MC_NO_FORMAT) {
                        MC.error = 6;
                    } else {
                        MC.error = 13;
                    }
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.busy = 0;
                    break;
                case CREATE_STEP_READ_DISC: {
                    McTemplate *template;
                    s32 size;

                    calculate_ring_buffer_bounds_m(disc_table_m.memcard_data.size << SECTOR_LOG2, &template, &size);
                    start_audio_stream_read_m(template, disc_table_m.memcard_data.sector,
                                              disc_table_m.memcard_data.size);
                    MC.sub = CREATE_STEP_WAIT_FOR_DISC;
                    MC.busy = 0;
                    break;
                }
                case CREATE_STEP_WAIT_FOR_DISC:
                    if (cd_read_active[0] == 0) {
                        MC.sub = CREATE_STEP_OPEN_ICON_SYS;
                    }
                    MC.busy = 0;
                    break;
                /* Opens the next of the files; `sub` says which. */
                case CREATE_STEP_OPEN_ICON_SYS:
                case CREATE_STEP_OPEN_ICON:
                case CREATE_STEP_OPEN_SAVE:
                case CREATE_STEP_OPEN_LAST_FILE:
                    switch (MC.sub) {
                        case CREATE_STEP_OPEN_ICON_SYS:
                            libc_strcpy(workspace, memcard_icon_path_a);
                            break;
                        case CREATE_STEP_OPEN_ICON:
                            libc_strcpy(workspace, memcard_icon_path_b);
                            break;
                        case CREATE_STEP_OPEN_LAST_FILE:
                            libc_strcpy(workspace, memcard_folder_named_file_path);
                            break;
                        case CREATE_STEP_OPEN_SAVE:
                            sprintf(workspace, memcard_slot_path_format, MC.card[MC.cur].save_index);
                            break;
                    }
                    if (sce_mc_open(MC.card[MC.cur].port, MC.card[MC.cur].slot, workspace, 515) == 0) {
                        MC.fd = -1;
                        MC.sub++;
                    }
                    break;
                /* Writes it. The answer was the number of the file. */
                case CREATE_STEP_WRITE_ICON_SYS:
                case CREATE_STEP_WRITE_ICON:
                case CREATE_STEP_WRITE_SAVE:
                case CREATE_STEP_WRITE_LAST_FILE: {
                    McTemplate *template;
                    s32 size;

                    if (MC.result >= 0) {
                        if (MC.fd < 0) {
                            MC.fd = MC.result;
                        }
                        calculate_ring_buffer_bounds_m(memcard_data_size[0] << SECTOR_LOG2, &template, &size);
                        switch (MC.sub) {
                            case CREATE_STEP_WRITE_ICON_SYS:
                                MC.size = 964;
                                MC.buf = (u8 *)template + template->icon_sys;
                                break;
                            case CREATE_STEP_WRITE_ICON:
                                MC.size = template->icon_size;
                                MC.buf = (u8 *)template + template->icon;
                                break;
                            /* The third file: 15 KB of the memory from g_current_level_index on. No code here reads
                               it again. */
                            case CREATE_STEP_WRITE_LAST_FILE:
                                if (pause_action_list_mode != 0) {
                                    MC.size = 0x3C00;
                                } else {
                                    MC.size = 0x3C04;
                                }
                                MC.buf = &g_current_level_index_s;
                                break;
                            case CREATE_STEP_WRITE_SAVE: {
                                s32 n = memcard_GetDataSize(mc_gamedata);
                                MC.size = n + memcard_GetDataSize(mc_leveldata) * 20 + 8;
                                MC.buf = (u8 *)template + template->empty_save;
                                break;
                            }
                        }
                        if (sce_mc_write_buffer(MC.fd, MC.buf, MC.size) == 0) {
                            MC.sub++;
                        }
                    } else {
                        MC.error = 10;
                        MC.error_card = MC.cur;
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                        MC.busy = 0;
                    }
                    break;
                }
                /* All of it written? Then closes it. */
                case CREATE_STEP_CLOSE_ICON_SYS:
                case CREATE_STEP_CLOSE_ICON:
                case CREATE_STEP_CLOSE_SAVE:
                case CREATE_STEP_CLOSE_LAST_FILE:
                    if (MC.result == MC.size) {
                        if (sce_mc_close(MC.fd) == 0) {
                            MC.sub++;
                        }
                        break;
                    }
                    MC.error_card = MC.cur;
                    if (MC.result >= 0) {
                        MC.error = 11;
                        if (sce_mc_close(MC.fd) == 0) {
                            MC.state = CARD_GET_INFO;
                            MC.cur = 0;
                            MC.busy = 0;
                        }
                        break;
                    }
                    if (MC.result == MC_NOT_FOUND) {
                        MC.error = 8;
                    } else if (MC.result == MC_FULL) {
                        MC.error = 7;
                    } else if (MC.result == MC_NO_FORMAT) {
                        MC.error = 6;
                    } else {
                        MC.error = 13;
                    }
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.busy = 0;
                    break;
                /* Is it closed? Goes on to the next file, or to CREATE_STEP_NEXT_SAVE. */
                case CREATE_STEP_ICON_SYS_CLOSED:
                case CREATE_STEP_ICON_CLOSED:
                case CREATE_STEP_SAVE_CLOSED:
                    if (MC.result == 0) {
                        MC.sub++;
                    } else {
                        MC.error = 12;
                        MC.error_card = MC.cur;
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                    }
                    MC.busy = 0;
                    break;
                case CREATE_STEP_NEXT_SAVE:
                    if (++MC.card[MC.cur].save_index < 5) {
                        MC.sub = CREATE_STEP_OPEN_SAVE;
                    } else {
                        MC.sub++;
                    }
                    MC.busy = 0;
                    break;
                case CREATE_STEP_DONE:
                    MC.card[0].save_index = CARD_SLOT_NONE;
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.card[0].outdated_parts = 0;
                    break;
            }
            break;

        /* Deletes what is in the folder, one file after the other, then the folder. */
        case CARD_DELETE_SAVE:
            MC.state = CARD_DELETING;
            MC.sub = DELETE_STEP_FIND_FIRST;
            MC.card[MC.cur].save_index = CARD_NO_SAVES;
            /* fall through */
        case CARD_DELETING:
            switch (MC.sub) {
                case DELETE_STEP_FIND_FIRST:
                    if (sce_mc_get_dir(MC.card[MC.cur].port, MC.card[MC.cur].slot, memcard_dir_search_path, 0, 1,
                                       memcard_dir_entries_d) == 0) {
                        MC.sub = DELETE_STEP_DELETE_FILE;
                    }
                    break;
                case DELETE_STEP_DELETE_FILE:
                    if (MC.result == 1) {
                        sprintf(workspace, path_format_v1, memcard_save_dir_name, memcard_save_file_name_buffer);
                        STUB_printf(str_deleting_v1, workspace);
                        if (sce_mc_delete(MC.card[MC.cur].port, MC.card[MC.cur].slot, workspace) == 0) {
                            MC.sub = DELETE_STEP_FIND_NEXT;
                        }
                    } else {
                        if (MC.result == 0) {
                            MC.sub = DELETE_STEP_DELETE_FOLDER;
                        } else {
                            MC.error_card = MC.cur;
                            if (MC.result == MC_DENIED) {
                                MC.error = 16;
                            } else if (MC.result == MC_NOT_FOUND) {
                                MC.error = 15;
                            } else if (MC.result == MC_NO_FORMAT) {
                                MC.error = 14;
                            } else {
                                MC.error = 18;
                            }
                            MC.state = CARD_GET_INFO;
                            MC.cur = 0;
                        }
                        MC.busy = 0;
                    }
                    break;
                case DELETE_STEP_FIND_NEXT:
                    if (sce_mc_get_dir(MC.card[MC.cur].port, MC.card[MC.cur].slot, memcard_dir_search_path, 1, 1,
                                       memcard_dir_entries_d) == 0) {
                        MC.sub = DELETE_STEP_DELETE_FILE;
                    }
                    break;
                case DELETE_STEP_DELETE_FOLDER:
                    if (sce_mc_delete(MC.card[MC.cur].port, MC.card[MC.cur].slot, memcard_save_dir_name) == 0) {
                        STUB_printf(str_memcard_deleting_folder, memcard_save_dir_name);
                        MC.sub = DELETE_STEP_FOLDER_DELETED;
                    }
                    break;
                case DELETE_STEP_FOLDER_DELETED:
                    if (MC.result != 0) {
                        MC.error_card = MC.cur;
                        if (MC.result == -6) {
                            MC.error = 17;
                        } else if (MC.result == MC_DENIED) {
                            MC.error = 16;
                        } else if (MC.result == MC_NOT_FOUND) {
                            MC.error = 15;
                        } else if (MC.result == MC_NO_FORMAT) {
                            MC.error = 14;
                        } else {
                            MC.error = 18;
                        }
                    }
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.busy = 0;
                    break;
            }
            break;

        /* Reads the data of the game from each of the five saves, for the list in the menu. */
        case CARD_READ_SLOTS:
            MC.state = CARD_NEXT_SLOT;
            MC.card[MC.cur].slot_being_read = -1;
            MC.level_index = 0;
            break;

        case CARD_NEXT_SLOT:
            MC.card[MC.cur].slot_being_read++;
            if (MC.card[MC.cur].slot_being_read < MEMORY_CARD_SLOTS) {
                MC.sub = LOAD_STEP_OPEN;
                MC.state = CARD_READING_SLOT;
            } else {
                MC.state = CARD_GET_INFO;
                MC.cur = 0;
                MC.busy = 0;
            }
            break;
        /* Loads a save: the sizes, the data of the game, then that of each level. */
        case CARD_JOB_LOAD:
            if (MC.card[MC.cur].save_index < 0) {
                MC.error = 19;
                MC.state = CARD_GET_INFO;
                MC.cur = 0;
                MC.busy = 0;
                break;
            }
            MC.level_index = 0;
            MC.sub = LOAD_STEP_OPEN;
            MC.state = CARD_LOADING;
            /* fall through */
        /* Both read a save in the same way. CARD_READING_SLOT only takes what the menu shows, and stops after the
           data of the game. */
        case CARD_LOADING:
        case CARD_READING_SLOT:
            switch (MC.sub) {
                case LOAD_STEP_OPEN:
                    if (MC.state == CARD_READING_SLOT) {
                        sprintf(workspace, memcard_slot_path_format, MC.card[MC.cur].slot_being_read);
                    } else {
                        sprintf(workspace, memcard_slot_path_format, MC.card[MC.cur].save_index);
                    }
                    if (sce_mc_open(MC.card[MC.cur].port, MC.card[MC.cur].slot, workspace, 1) == 0) {
                        MC.sub++;
                    }
                    break;
                case LOAD_STEP_OPENED:
                    if (MC.result >= 0) {
                        MC.fd = MC.result;
                        MC.sub = LOAD_STEP_READ_SIZES;
                    } else {
                        MC.error_card = MC.cur;
                        if (MC.result == MC_TOO_MANY_OPEN) {
                            MC.error = 20;
                        } else if (MC.result == MC_DENIED) {
                            MC.error = 21;
                        } else if (MC.result == MC_NOT_FOUND) {
                            MC.error = 22;
                        } else if (MC.result == MC_FULL) {
                            MC.error = 23;
                        } else if (MC.result == MC_NO_FORMAT) {
                            MC.error = 24;
                        } else {
                            MC.error = 28;
                        }
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                    }
                    MC.busy = 0;
                    break;
                case LOAD_STEP_READ_SIZES:
                    MC.size = 8;
                    if (sce_mc_read(MC.fd, &MC.card[MC.cur].game_data_size, 8) == 0) {
                        MC.sub = LOAD_STEP_SIZES_READ;
                    }
                    break;
                case LOAD_STEP_SIZES_READ:
                    if (MC.result == MC.size) {
                        MC.busy = 0;
                        MC.sub = LOAD_STEP_READ_GAME;
                        break;
                    }
                    MC.error_card = MC.cur;
                    if (MC.result >= 0) {
                        MC.error = 27;
                        if (sce_mc_close(MC.fd) == 0) {
                            MC.state = CARD_GET_INFO;
                            MC.cur = 0;
                            MC.busy = 0;
                        }
                        break;
                    }
                    if (MC.result == MC_DENIED) {
                        MC.error = 21;
                    } else if (MC.result == MC_NOT_FOUND) {
                        MC.error = 25;
                    } else if (MC.result == MC_FULL) {
                        MC.error = 26;
                    } else if (MC.result == MC_NO_FORMAT) {
                        MC.error = 24;
                    } else {
                        MC.error = 28;
                    }
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.busy = 0;
                    break;
                case LOAD_STEP_READ_GAME:
                    MC.size = MC.card[MC.cur].game_data_size;
                    if (MC.size > 0x1800) {
                        raise_kernel_trap();
                    }
                    if (sce_mc_read(MC.fd, memcard_game_data_buffer, MC.size) == 0) {
                        MC.sub = LOAD_STEP_GAME_READ;
                    }
                    break;
                case LOAD_STEP_GAME_READ:
                    if (MC.result == MC.size) {
                        if (MC.state == CARD_READING_SLOT) {
                            memcard_RestoreInfo_m(memcard_game_data_buffer, MC.cur, MC.card[MC.cur].slot_being_read);
                            MC.sub = LOAD_STEP_CLOSE;
                        } else {
                            MC.card[MC.cur].outdated_parts =
                                memcard_RestoreData_m(memcard_game_data_buffer, 0, mc_gamedata);
                            MC.sub = LOAD_STEP_READ_LEVEL;
                        }
                        MC.busy = 0;
                        break;
                    }
                    MC.error_card = MC.cur;
                    if (MC.result >= 0) {
                        MC.error = 27;
                        if (sce_mc_close(MC.fd) == 0) {
                            MC.state = CARD_GET_INFO;
                            MC.cur = 0;
                            MC.busy = 0;
                        }
                        break;
                    }
                    if (MC.result == MC_DENIED) {
                        MC.error = 21;
                    } else if (MC.result == MC_NOT_FOUND) {
                        MC.error = 25;
                    } else if (MC.result == MC_FULL) {
                        MC.error = 26;
                    } else if (MC.result == MC_NO_FORMAT) {
                        MC.error = 24;
                    } else {
                        MC.error = 28;
                    }
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.busy = 0;
                    break;
                case LOAD_STEP_READ_LEVEL:
                    MC.size = MC.card[MC.cur].level_data_size;
                    if (MC.size > 0x1000) {
                        raise_kernel_trap();
                    }
                    if (sce_mc_read(MC.fd, (u8 *)level_data_buffer_v1, MC.size) == 0) {
                        MC.sub = LOAD_STEP_LEVEL_READ;
                    }
                    break;
                case LOAD_STEP_LEVEL_READ:
                    if (MC.result == MC.size) {
                        MC.card[MC.cur].outdated_parts +=
                            memcard_RestoreData_m((u8 *)level_data_buffer_v1, MC.level_index, mc_leveldata);
                        if (++MC.level_index < 20) {
                            MC.sub = LOAD_STEP_READ_LEVEL;
                        } else {
                            MC.sub = LOAD_STEP_CLOSE;
                        }
                        MC.busy = 0;
                        break;
                    }
                    MC.error_card = MC.cur;
                    if (MC.result >= 0) {
                        MC.error = 27;
                        if (sce_mc_close(MC.fd) == 0) {
                            MC.state = CARD_GET_INFO;
                            MC.cur = 0;
                            MC.busy = 0;
                        }
                        break;
                    }
                    if (MC.result == MC_DENIED) {
                        MC.error = 21;
                    } else if (MC.result == MC_NOT_FOUND) {
                        MC.error = 25;
                    } else if (MC.result == MC_FULL) {
                        MC.error = 26;
                    } else if (MC.result == MC_NO_FORMAT) {
                        MC.error = 24;
                    } else {
                        MC.error = 28;
                    }
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.busy = 0;
                    break;
                case LOAD_STEP_CLOSE:
                    if (sce_mc_close(MC.fd) == 0) {
                        if (MC.state == CARD_READING_SLOT) {
                            MC.busy = 0;
                            MC.state = CARD_NEXT_SLOT;
                        } else {
                            MC.state = CARD_GET_INFO;
                            MC.cur = 0;
                        }
                    }
                    break;
            }
            break;

        /* Writes the data of the game, and of one level, over those in the save. Not when the save has other sizes. */
        case CARD_SAVE_GAME:
            if (MC.card[MC.cur].outdated_parts != 0) {
                MC.busy = 0;
                MC.state = CARD_GET_INFO;
                MC.cur = 0;
                MC.error = 10007;
                break;
            }
            if (MC.card[MC.cur].save_index < 0) {
                MC.busy = 0;
                MC.state = CARD_GET_INFO;
                MC.cur = 0;
                MC.error = 29;
                break;
            }
            MC.sub = SAVE_STEP_OPEN;
            MC.state = CARD_SAVING_GAME;
            /* fall through */
        case CARD_SAVING_GAME:
            switch (MC.sub) {
                case SAVE_STEP_OPEN:
                    sprintf(workspace, memcard_slot_path_format, MC.card[MC.cur].save_index);
                    if (sce_mc_open(MC.card[MC.cur].port, MC.card[MC.cur].slot, workspace, 2) == 0) {
                        MC.sub = SAVE_STEP_OPENED;
                    }
                    break;
                case SAVE_STEP_OPENED:
                    if (MC.result >= 0) {
                        MC.fd = MC.result;
                        MC.sub = SAVE_STEP_SEEK_GAME;
                    } else {
                        MC.error_card = MC.cur;
                        if (MC.result == MC_TOO_MANY_OPEN) {
                            MC.error = 30;
                        } else if (MC.result == MC_DENIED) {
                            MC.error = 31;
                        } else if (MC.result == MC_NOT_FOUND) {
                            MC.error = 32;
                        } else if (MC.result == MC_FULL) {
                            MC.error = 33;
                        } else if (MC.result == MC_NO_FORMAT) {
                            MC.error = 34;
                        } else {
                            MC.error = 38;
                        }
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                    }
                    MC.busy = 0;
                    break;
                case SAVE_STEP_SEEK_GAME:
                    if (sce_mc_seek(MC.fd, 8, 0) == 0) {
                        MC.sub = SAVE_STEP_AT_GAME;
                    }
                    break;
                case SAVE_STEP_AT_GAME:
                    if (MC.result >= 0) {
                        MC.sub = SAVE_STEP_WRITE_GAME;
                    } else {
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                        MC.busy = 0;
                    }
                    break;
                case SAVE_STEP_WRITE_GAME:
                    if (sce_mc_write_buffer(MC.fd, memcard_game_data_buffer, memcard_GetDataSize(mc_gamedata)) == 0) {
                        MC.sub = SAVE_STEP_GAME_WRITTEN;
                    }
                    break;
                case SAVE_STEP_GAME_WRITTEN:
                    if (MC.result == memcard_GetDataSize(mc_gamedata)) {
                        MC.sub = SAVE_STEP_SEEK_LEVEL;
                        break;
                    }
                    MC.error_card = MC.cur;
                    if (MC.result >= 0) {
                        MC.error = 37;
                        if (sce_mc_close(MC.fd) == 0) {
                            MC.state = CARD_GET_INFO;
                            MC.cur = 0;
                            MC.busy = 0;
                        }
                        break;
                    }
                    if (MC.result == MC_DENIED) {
                        MC.error = 31;
                    } else if (MC.result == MC_NOT_FOUND) {
                        MC.error = 35;
                    } else if (MC.result == MC_FULL) {
                        MC.error = 36;
                    } else if (MC.result == MC_NO_FORMAT) {
                        MC.error = 34;
                    } else {
                        MC.error = 38;
                    }
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.busy = 0;
                    break;
                case SAVE_STEP_SEEK_LEVEL:
                    if (MC.level_index == 0) {
                        MC.sub = SAVE_STEP_WRITE_LEVEL;
                        break;
                    }
                    if (sce_mc_seek(MC.fd, MC.level_index * memcard_GetDataSize(mc_leveldata), 1) == 0) {
                        MC.sub = SAVE_STEP_AT_LEVEL;
                    }
                    break;
                case SAVE_STEP_AT_LEVEL:
                    if (MC.result >= 0) {
                        MC.sub = SAVE_STEP_WRITE_LEVEL;
                    } else {
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                        MC.busy = 0;
                    }
                    break;
                case SAVE_STEP_WRITE_LEVEL:
                    if (sce_mc_write_buffer(MC.fd, (u8 *)level_data_buffer_v1, memcard_GetDataSize(mc_leveldata)) ==
                        0) {
                        MC.sub = SAVE_STEP_LEVEL_WRITTEN;
                    }
                    break;
                case SAVE_STEP_LEVEL_WRITTEN:
                    if (MC.result == memcard_GetDataSize(mc_leveldata)) {
                        MC.sub = SAVE_STEP_CLOSE;
                        break;
                    }
                    MC.error_card = MC.cur;
                    if (MC.result >= 0) {
                        MC.error = 37;
                        if (sce_mc_close(MC.fd) == 0) {
                            MC.state = CARD_GET_INFO;
                            MC.cur = 0;
                            MC.busy = 0;
                        }
                        break;
                    }
                    if (MC.result == MC_DENIED) {
                        MC.error = 31;
                    } else if (MC.result == MC_NOT_FOUND) {
                        MC.error = 35;
                    } else if (MC.result == MC_FULL) {
                        MC.error = 36;
                    } else if (MC.result == MC_NO_FORMAT) {
                        MC.error = 24;
                    } else {
                        MC.error = 28;
                    }
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.busy = 0;
                    break;
                case SAVE_STEP_CLOSE:
                    if (sce_mc_close(MC.fd) == 0) {
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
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
            MC.sub = CARD_EMPTY_SAVE_READ;
            MC.busy = 0;
            break;
        }

        case CARD_EMPTY_SAVE_READ:
            if (cd_read_active[0] == 0) {
                McTemplate *template;
                s32 size;

                calculate_ring_buffer_bounds_m(memcard_data_size[0] << SECTOR_LOG2, &template, &size);
                MC.sub = CARD_JOB_SAVE;
                MC.buf = (u8 *)template + template->empty_save;
            }
            MC.busy = 0;
            break;

        /* Writes a whole save from MemoryCardState.buf. */
        case CARD_JOB_SAVE:
            if (MC.card[MC.cur].outdated_parts != 0) {
                MC.busy = 0;
                MC.state = CARD_GET_INFO;
                MC.cur = 0;
                MC.error = 10008;
                break;
            }
            if (MC.card[MC.cur].save_index < 0) {
                MC.busy = 0;
                MC.state = CARD_GET_INFO;
                MC.cur = 0;
                MC.error = 39;
                break;
            }
            MC.level_index = 0;
            MC.sub = WHOLE_STEP_OPEN;
            MC.state = CARD_SAVING;
            /* fall through */
        case CARD_SAVING:
            switch (MC.sub) {
                case WHOLE_STEP_OPEN:
                    sprintf(workspace, memcard_slot_path_format, MC.card[MC.cur].save_index);
                    if (sce_mc_open(MC.card[MC.cur].port, MC.card[MC.cur].slot, workspace, 2) == 0) {
                        MC.sub = WHOLE_STEP_WRITE;
                    }
                    break;
                case WHOLE_STEP_WRITE:
                    if (MC.result >= 0) {
                        s32 n;

                        MC.fd = MC.result;
                        n = memcard_GetDataSize(mc_gamedata);
                        MC.size = n + memcard_GetDataSize(mc_leveldata) * 20 + 8;
                        if (sce_mc_write_buffer(MC.fd, MC.buf, MC.size) == 0) {
                            MC.sub = WHOLE_STEP_CLOSE;
                        }
                        break;
                    }
                    MC.error = 43;
                    MC.error_card = MC.cur;
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.busy = 0;
                    break;
                case WHOLE_STEP_CLOSE:
                    if (MC.result == MC.size) {
                        if (sce_mc_close(MC.fd) == 0) {
                            MC.sub = WHOLE_STEP_CLOSED;
                        }
                        break;
                    }
                    MC.error_card = MC.cur;
                    if (MC.result >= 0) {
                        MC.error = 11;
                        if (sce_mc_close(MC.fd) == 0) {
                            MC.state = CARD_GET_INFO;
                            MC.cur = 0;
                            MC.busy = 0;
                        }
                        break;
                    }
                    if (MC.result == MC_NOT_FOUND) {
                        MC.error = 40;
                    } else if (MC.result == MC_FULL) {
                        MC.error = 41;
                    } else if (MC.result == MC_NO_FORMAT) {
                        MC.error = 42;
                    } else {
                        MC.error = 45;
                    }
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.busy = 0;
                    break;
                case WHOLE_STEP_CLOSED:
                    if (MC.result != 0) {
                        MC.error = 44;
                        MC.error_card = MC.cur;
                    }
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.busy = 0;
                    break;
            }
            break;
    }
}
