typedef struct {
    s32 port;
    s32 slot;
    s32 type;
    s32 free;
    s32 format;
    s32 x14;
    s32 x18;
    s32 result;
    u8 pad_20[140];
    s32 outdated_parts;
    s32 game_data_size;
    s32 level_data_size;
} McCardV1;

typedef struct {
    McCardV1 card[1];
    s32 cmd;
    s32 result;
    s32 xC8;
    s32 cur;
    s32 xD0;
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
} MemoryCardStateV1;

extern s32 func_E1_001240C0(s32, s32, char *, s32);
extern char D_E1_0015FE58[];
extern char D_E1_0015FE60[];
extern char D_E1_001506D0[];

#define MC (*(MemoryCardStateV1 *)&memory_card_state_m)

/* The PAL v1.00 version. The shared one, in src/game/system/memcard.c, says what it does. */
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

        case CARD_GOT_INFO:
            if (MC.result != 0) {
                MC.card[MC.cur].x14 = -3;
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

        case CARD_LOOK_FOR_SAVES:
            if (func_E1_001240C0(MC.card[MC.cur].port, MC.card[MC.cur].slot, memcard_save_dir_name, 0) == 0) {
                MC.sub = 0;
                MC.state = CARD_CHECK_SAVES;
            }
            break;

        case CARD_CHECK_SAVES:
            switch (MC.sub) {
                case 0:
                    if (MC.result == 0) {
                        if (MC.card[MC.cur].x14 < 0) {
                            MC.card[MC.cur].x14 = CARD_SLOT_NONE;
                        }
                        MC.sub = 1;
                        MC.busy = 0;
                    } else {
                        MC.card[MC.cur].x14 = CARD_NO_SAVES;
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
                case 1:
                    sprintf(workspace, memcard_slot_path_format, 0);
                    if (sce_mc_open(MC.card[MC.cur].port, MC.card[MC.cur].slot, workspace, 1) == 0) {
                        MC.sub++;
                    }
                    break;
                case 2:
                    if (MC.result >= 0) {
                        MC.fd = MC.result;
                        MC.sub = 3;
                    } else {
                        MC.card[MC.cur].x14 = CARD_NO_SAVES;
                        MC.error_card = MC.cur;
                        if (MC.result == MC_DENIED) {
                            MC.error = 10000;
                        } else if (MC.result == MC_NO_CARD) {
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
                case 3:
                    MC.size = 8;
                    if (sce_mc_read(MC.fd, &MC.card[MC.cur].game_data_size, 8) == 0) {
                        MC.sub = 4;
                    }
                    break;
                case 4:
                    if (MC.result == MC.size) {
                        MC.card[MC.cur].outdated_parts = 0;
                        if (MC.card[MC.cur].game_data_size != memcard_GetDataSize(mc_gamedata)) {
                            MC.card[MC.cur].outdated_parts++;
                        }
                        if (MC.card[MC.cur].level_data_size != memcard_GetDataSize(mc_leveldata)) {
                            MC.card[MC.cur].outdated_parts++;
                        }
                        MC.busy = 0;
                        MC.sub = 5;
                    } else {
                        MC.card[MC.cur].x14 = CARD_NO_SAVES;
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
                        if (MC.result == MC_NO_CARD) {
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
                case 5:
                    if (sce_mc_close(MC.fd) == 0) {
                        MC.busy = 0;
                        MC.state = CARD_READ_SLOTS;
                    }
                    break;
            }
            break;

        case CARD_CREATE_SAVE:
            MC.state = CARD_CREATING;
            MC.sub = 0;
            MC.card[MC.cur].x14 = 0;
            /* fall through */
        case CARD_CREATING:
            switch (MC.sub) {
                case 0:
                    if (MC.card[MC.cur].free >= CARD_SAVE_KB) {
                        MC.sub = 1;
                    } else {
                        MC.error = 7;
                        MC.error_card = MC.cur;
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                    }
                    MC.busy = 0;
                    break;
                case 1:
                    if (sce_mc_mkdir(MC.card[MC.cur].port, MC.card[MC.cur].slot, memcard_save_dir_name) == 0) {
                        MC.sub = 2;
                    }
                    break;
                case 2:
                    if (MC.result == 0 || MC.result == MC_NOT_FOUND) {
                        MC.sub = 3;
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
                case 3: {
                    McTemplate *template;
                    s32 size;

                    calculate_ring_buffer_bounds_m(disc_table_m.memcard_data.size << SECTOR_LOG2, &template, &size);
                    start_audio_stream_read_m(template, disc_table_m.memcard_data.sector,
                                              disc_table_m.memcard_data.size);
                    MC.sub = 4;
                    MC.busy = 0;
                    break;
                }
                case 4:
                    if (cd_read_active[0] == 0) {
                        MC.sub = 5;
                    }
                    MC.busy = 0;
                    break;
                case 5:
                case 9:
                case 13:
                case 18:
                    switch (MC.sub) {
                        case 5:
                            libc_strcpy(workspace, memcard_icon_path_a);
                            break;
                        case 9:
                            libc_strcpy(workspace, memcard_icon_path_b);
                            break;
                        case 18:
                            libc_strcpy(workspace, memcard_icon_path_c);
                            break;
                        case 13:
                            sprintf(workspace, memcard_slot_path_format, MC.card[MC.cur].x14);
                            break;
                    }
                    if (sce_mc_open(MC.card[MC.cur].port, MC.card[MC.cur].slot, workspace, 515) == 0) {
                        MC.fd = -1;
                        MC.sub++;
                    }
                    break;
                case 6:
                case 10:
                case 14:
                case 19: {
                    McTemplate *template;
                    s32 size;

                    if (MC.result >= 0) {
                        if (MC.fd < 0) {
                            MC.fd = MC.result;
                        }
                        calculate_ring_buffer_bounds_m(memcard_data_size[0] << SECTOR_LOG2, &template, &size);
                        switch (MC.sub) {
                            case 6:
                                MC.size = 964;
                                MC.buf = (u8 *)template + template->icon_sys;
                                break;
                            case 10:
                                MC.size = template->icon_size;
                                MC.buf = (u8 *)template + template->icon;
                                break;
                            case 19:
                                if (pause_action_list_mode != 0) {
                                    MC.size = 0x3C00;
                                } else {
                                    MC.size = 0x3C04;
                                }
                                MC.buf = &g_current_level_index_s;
                                break;
                            case 14: {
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
                case 7:
                case 11:
                case 15:
                case 20:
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
                case 8:
                case 12:
                case 16:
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
                case 17:
                    if (++MC.card[MC.cur].x14 < 5) {
                        MC.sub = 13;
                    } else {
                        MC.sub++;
                    }
                    MC.busy = 0;
                    break;
                case 21:
                    MC.card[0].x14 = CARD_SLOT_NONE;
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.card[0].outdated_parts = 0;
                    break;
            }
            break;

        case CARD_DELETE_SAVE:
            MC.state = CARD_DELETING;
            MC.sub = 0;
            MC.card[MC.cur].x14 = CARD_NO_SAVES;
            /* fall through */
        case CARD_DELETING:
            switch (MC.sub) {
                case 0:
                    if (sce_mc_get_dir(MC.card[MC.cur].port, MC.card[MC.cur].slot, memcard_dir_search_path, 0, 1,
                                       mc_directory) == 0) {
                        MC.sub = 1;
                    }
                    break;
                case 1:
                    if (MC.result == 1) {
                        sprintf(workspace, D_E1_0015FE58, memcard_save_dir_name, memcard_save_file_name_buffer);
                        STUB_printf(D_E1_0015FE60, workspace);
                        if (sce_mc_delete(MC.card[MC.cur].port, MC.card[MC.cur].slot, workspace) == 0) {
                            MC.sub = 2;
                        }
                    } else {
                        if (MC.result == 0) {
                            MC.sub = 3;
                        } else {
                            MC.error_card = MC.cur;
                            if (MC.result == MC_NO_CARD) {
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
                case 2:
                    if (sce_mc_get_dir(MC.card[MC.cur].port, MC.card[MC.cur].slot, memcard_dir_search_path, 1, 1,
                                       mc_directory) == 0) {
                        MC.sub = 1;
                    }
                    break;
                case 3:
                    if (sce_mc_delete(MC.card[MC.cur].port, MC.card[MC.cur].slot, memcard_save_dir_name) == 0) {
                        STUB_printf(str_memcard_deleting_folder, memcard_save_dir_name);
                        MC.sub = 4;
                    }
                    break;
                case 4:
                    if (MC.result != 0) {
                        MC.error_card = MC.cur;
                        if (MC.result == -6) {
                            MC.error = 17;
                        } else if (MC.result == MC_NO_CARD) {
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

        case CARD_READ_SLOTS:
            MC.state = CARD_NEXT_SLOT;
            MC.card[MC.cur].x18 = -1;
            MC.xD0 = 0;
            break;

        case CARD_NEXT_SLOT:
            MC.card[MC.cur].x18++;
            if (MC.card[MC.cur].x18 < SAVE_SLOTS) {
                MC.sub = 0;
                MC.state = CARD_READING_SLOT;
            } else {
                MC.state = CARD_GET_INFO;
                MC.cur = 0;
                MC.busy = 0;
            }
            break;
        case CARD_JOB_LOAD:
            if (MC.card[MC.cur].x14 < 0) {
                MC.error = 19;
                MC.state = CARD_GET_INFO;
                MC.cur = 0;
                MC.busy = 0;
                break;
            }
            MC.xD0 = 0;
            MC.sub = 0;
            MC.state = CARD_LOADING;
            /* fall through */
        case CARD_LOADING:
        case CARD_READING_SLOT:
            switch (MC.sub) {
                case 0:
                    if (MC.state == CARD_READING_SLOT) {
                        sprintf(workspace, memcard_slot_path_format, MC.card[MC.cur].x18);
                    } else {
                        sprintf(workspace, memcard_slot_path_format, MC.card[MC.cur].x14);
                    }
                    if (sce_mc_open(MC.card[MC.cur].port, MC.card[MC.cur].slot, workspace, 1) == 0) {
                        MC.sub++;
                    }
                    break;
                case 1:
                    if (MC.result >= 0) {
                        MC.fd = MC.result;
                        MC.sub = 2;
                    } else {
                        MC.error_card = MC.cur;
                        if (MC.result == MC_DENIED) {
                            MC.error = 20;
                        } else if (MC.result == MC_NO_CARD) {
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
                case 2:
                    MC.size = 8;
                    if (sce_mc_read(MC.fd, &MC.card[MC.cur].game_data_size, 8) == 0) {
                        MC.sub = 3;
                    }
                    break;
                case 3:
                    if (MC.result == MC.size) {
                        MC.busy = 0;
                        MC.sub = 4;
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
                    if (MC.result == MC_NO_CARD) {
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
                case 4:
                    MC.size = MC.card[MC.cur].game_data_size;
                    if (MC.size > 0x1800) {
                        raise_kernel_trap();
                    }
                    if (sce_mc_read(MC.fd, memcard_game_data_buffer, MC.size) == 0) {
                        MC.sub = 5;
                    }
                    break;
                case 5:
                    if (MC.result == MC.size) {
                        if (MC.state == CARD_READING_SLOT) {
                            memcard_RestoreInfo_m(memcard_game_data_buffer, MC.cur, MC.card[MC.cur].x18);
                            MC.sub = 8;
                        } else {
                            MC.card[MC.cur].outdated_parts =
                                memcard_RestoreData_m(memcard_game_data_buffer, 0, mc_gamedata);
                            MC.sub = 6;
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
                    if (MC.result == MC_NO_CARD) {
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
                case 6:
                    MC.size = MC.card[MC.cur].level_data_size;
                    if (MC.size > 0x1000) {
                        raise_kernel_trap();
                    }
                    if (sce_mc_read(MC.fd, (u8 *)D_E1_001506D0, MC.size) == 0) {
                        MC.sub = 7;
                    }
                    break;
                case 7:
                    if (MC.result == MC.size) {
                        MC.card[MC.cur].outdated_parts +=
                            memcard_RestoreData_m((u8 *)D_E1_001506D0, MC.xD0, mc_leveldata);
                        if (++MC.xD0 < 20) {
                            MC.sub = 6;
                        } else {
                            MC.sub = 8;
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
                    if (MC.result == MC_NO_CARD) {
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
                case 8:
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

        case CARD_SAVE_GAME:
            if (MC.card[MC.cur].outdated_parts != 0) {
                MC.busy = 0;
                MC.state = CARD_GET_INFO;
                MC.cur = 0;
                MC.error = 10007;
                break;
            }
            if (MC.card[MC.cur].x14 < 0) {
                MC.busy = 0;
                MC.state = CARD_GET_INFO;
                MC.cur = 0;
                MC.error = 29;
                break;
            }
            MC.sub = 0;
            MC.state = CARD_SAVING_GAME;
            /* fall through */
        case CARD_SAVING_GAME:
            switch (MC.sub) {
                case 0:
                    sprintf(workspace, memcard_slot_path_format, MC.card[MC.cur].x14);
                    if (sce_mc_open(MC.card[MC.cur].port, MC.card[MC.cur].slot, workspace, 2) == 0) {
                        MC.sub = 1;
                    }
                    break;
                case 1:
                    if (MC.result >= 0) {
                        MC.fd = MC.result;
                        MC.sub = 2;
                    } else {
                        MC.error_card = MC.cur;
                        if (MC.result == MC_DENIED) {
                            MC.error = 30;
                        } else if (MC.result == MC_NO_CARD) {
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
                case 2:
                    if (sce_mc_seek(MC.fd, 8, 0) == 0) {
                        MC.sub = 3;
                    }
                    break;
                case 3:
                    if (MC.result >= 0) {
                        MC.sub = 4;
                    } else {
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                        MC.busy = 0;
                    }
                    break;
                case 4:
                    if (sce_mc_write_buffer(MC.fd, memcard_game_data_buffer, memcard_GetDataSize(mc_gamedata)) == 0) {
                        MC.sub = 5;
                    }
                    break;
                case 5:
                    if (MC.result == memcard_GetDataSize(mc_gamedata)) {
                        MC.sub = 6;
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
                    if (MC.result == MC_NO_CARD) {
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
                case 6:
                    if (MC.xD0 == 0) {
                        MC.sub = 8;
                        break;
                    }
                    if (sce_mc_seek(MC.fd, MC.xD0 * memcard_GetDataSize(mc_leveldata), 1) == 0) {
                        MC.sub = 7;
                    }
                    break;
                case 7:
                    if (MC.result >= 0) {
                        MC.sub = 8;
                    } else {
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                        MC.busy = 0;
                    }
                    break;
                case 8:
                    if (sce_mc_write_buffer(MC.fd, (u8 *)D_E1_001506D0, memcard_GetDataSize(mc_leveldata)) == 0) {
                        MC.sub = 9;
                    }
                    break;
                case 9:
                    if (MC.result == memcard_GetDataSize(mc_leveldata)) {
                        MC.sub = 10;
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
                    if (MC.result == MC_NO_CARD) {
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
                case 10:
                    if (sce_mc_close(MC.fd) == 0) {
                        MC.state = CARD_GET_INFO;
                        MC.cur = 0;
                    }
                    break;
            }
            break;

        case CARD_READ_EMPTY_SAVE: {
            McTemplate *template;
            s32 size;

            calculate_ring_buffer_bounds_m(disc_table_m.memcard_data.size << SECTOR_LOG2, &template, &size);
            start_audio_stream_read_m(template, disc_table_m.memcard_data.sector, disc_table_m.memcard_data.size);
            MC.sub = 18;
            MC.busy = 0;
            break;
        }

        case CARD_EMPTY_SAVE_READ:
            if (cd_read_active[0] == 0) {
                McTemplate *template;
                s32 size;

                calculate_ring_buffer_bounds_m(memcard_data_size[0] << SECTOR_LOG2, &template, &size);
                MC.sub = 19;
                MC.buf = (u8 *)template + template->empty_save;
            }
            MC.busy = 0;
            break;

        case CARD_JOB_SAVE:
            if (MC.card[MC.cur].outdated_parts != 0) {
                MC.busy = 0;
                MC.state = CARD_GET_INFO;
                MC.cur = 0;
                MC.error = 10008;
                break;
            }
            if (MC.card[MC.cur].x14 < 0) {
                MC.busy = 0;
                MC.state = CARD_GET_INFO;
                MC.cur = 0;
                MC.error = 39;
                break;
            }
            MC.xD0 = 0;
            MC.sub = 0;
            MC.state = CARD_SAVING;
            /* fall through */
        case CARD_SAVING:
            switch (MC.sub) {
                case 0:
                    sprintf(workspace, memcard_slot_path_format, MC.card[MC.cur].x14);
                    if (sce_mc_open(MC.card[MC.cur].port, MC.card[MC.cur].slot, workspace, 2) == 0) {
                        MC.sub = 1;
                    }
                    break;
                case 1:
                    if (MC.result >= 0) {
                        s32 n;

                        MC.fd = MC.result;
                        n = memcard_GetDataSize(mc_gamedata);
                        MC.size = n + memcard_GetDataSize(mc_leveldata) * 20 + 8;
                        if (sce_mc_write_buffer(MC.fd, MC.buf, MC.size) == 0) {
                            MC.sub = 2;
                        }
                        break;
                    }
                    MC.error = 43;
                    MC.error_card = MC.cur;
                    MC.state = CARD_GET_INFO;
                    MC.cur = 0;
                    MC.busy = 0;
                    break;
                case 2:
                    if (MC.result == MC.size) {
                        if (sce_mc_close(MC.fd) == 0) {
                            MC.sub = 3;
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
                case 3:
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
