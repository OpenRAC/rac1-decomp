#include "common.h"
#include "structs/memcard.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "core/cdvd/read.h"
#include "core/mc/memory_card.h"
#include "core/mpeg/ipu.h"
#include "game/ui/menu.h"
#include "data/executable.h"
#include "asm_functions/executable.h"
#include "game/system/stub.h"
#include "game/ui/help.h"
#include "core/gs/put_draw_env.h"
#include "core/libc/sprintf.h"
#include "enums/card_menu.h"
#include "structs/disc.h"

/*
 * memcard.cpp in the original source; text 0x209A60-0x20C210.
 * Name and boundary from the NTSC split of this game, mapped to PAL by matching function
 * sizes -- see docs/history/decomp-progress.md. Compiled as C for now.
 */

extern char memory_card_state[];

extern char memcard_save_dir_name[];
extern char memcard_dir_search_path[];
extern char memcard_icon_path_a[];
extern char memcard_icon_path_b[];
extern char memcard_icon_path_c[];
extern char memcard_slot_path_format[];

/* Builds a 13-byte name/version stamp in memcard_save_dir_name from the record's
   region byte (record[18]) and the record's date/version fields, then
   copies that stamp into the six on-disk name buffers. */
void memcard_get_name(void *record) {
    unsigned char *a = (unsigned char *)record;
    unsigned char region = a[0x12];
    int i;

    if (region == 'E') {
        memcard_save_dir_name[2] = region;
    } else if (region == 'P') {
        memcard_save_dir_name[2] = 'I';
    }
    for (i = 3; i < 7; i++) {
        memcard_save_dir_name[i] = a[i + 0xD];
    }
    for (i = 8; i < 11; i++) {
        memcard_save_dir_name[i] = a[i + 0xD];
    }
    for (i = 11; i < 13; i++) {
        memcard_save_dir_name[i] = a[i + 0xE];
    }
    libc_strncpy(memcard_dir_search_path, memcard_save_dir_name, 13);
    libc_strncpy(memcard_icon_path_a, memcard_save_dir_name, 13);
    libc_strncpy(memcard_icon_path_b, memcard_save_dir_name, 13);
    libc_strncpy(memcard_icon_path_c, memcard_save_dir_name, 13);
    libc_strncpy(memcard_icon_path_c + 0x14, memcard_save_dir_name, 13);
    libc_strncpy(memcard_slot_path_format, memcard_save_dir_name, 13);
}

extern char memcard_save_dir_name[];
extern int memory_card_state_i[] __asm__("D_0013D390");

/* The comparison is bound to a local before the shift:
   `(a < b) << 1` folds into `a < b ? 2 : 0` (li/slt/movn), not retail's
   slti/sll. */
int check_memory_card(void) {
    int type, free, format, cmd, result;

    result = sce_mc_get_info(memory_card_state_i[0], memory_card_state_i[1], &type, &free, &format);
    while (sce_mc_sync(1, &memory_card_state_i[0x30], &memory_card_state_i[0x31]) == 0) {
        sce_gs_sync_v(0);
    }
    if (memory_card_state_i[0x31] == -5 || memory_card_state_i[0x31] < -9 || type != 2) {
        return 1;
    }
    if (memory_card_state_i[0x31] != -2 && format != 0) {
        result = sce_mc_get_dir(memory_card_state_i[0], memory_card_state_i[1], memcard_save_dir_name, 0, -1, 0);
        while (sce_mc_sync(1, &cmd, &result) == 0) {
            sce_gs_sync_v(0);
        }
        if (result <= 0) {
            int t = free < 350;
            return t << 1;
        }
    }
    return 0;
}

extern int mc_gamedata[];
extern int mc_leveldata[];
extern int memcard_GetDataSize(int *p);
extern int memcard_RestoreData(void *src, int i, int *table);

extern char out_of_date_save_message[];

/* The counterpart of memcard_MakeWholeSave below: both descriptor sizes are
   recomputed and checked against the ones stored in the blob, then the
   blobs are read back in the same order they were written. The read
   cursor is the parameter, which retail keeps in $s2. */
/* memcard_RestoreGame */
void memcard_RestoreGame(int save) {
    char *p = (char *)save;
    int a;
    int b;
    int i;

    a = memcard_GetDataSize(mc_gamedata);
    b = memcard_GetDataSize(mc_leveldata);
    if (*(int *)p != a || *(int *)(p + 4) != b) {
        STUB_printf(out_of_date_save_message);
        return;
    }
    p += 8;
    memcard_RestoreData(p, 0, mc_gamedata);
    p += a;
    for (i = 0; i < 20; i++) {
        memcard_RestoreData(p, i, mc_leveldata);
        p += b;
    }
}

extern int disc_table[];

extern void update_audio_stream_until_idle(int);

extern void memcard_RestoreGame(int);
extern int playback_mode MACRO_ADDR;
extern int music_volume MACRO_ADDR;
extern int sound_volume MACRO_ADDR;
extern int g_current_level_index_m __asm__("D_0015EE84") MACRO_ADDR;

extern int Load(int, int, int);

/* Load returns int and takes three arguments (stream.c). */
void load_and_initialize_level_chunk(void) {
    int a;
    int b;
    int s0;
    int s1;
    int s2;

    calculate_ring_buffer_bounds(disc_table[5] << 11, &a, &b);
    update_audio_stream_until_idle(1);
    Load(a, disc_table[4], disc_table[5]);
    s2 = sound_volume;
    s1 = music_volume;
    s0 = playback_mode;
    memcard_RestoreGame(a + *(int *)(a + 0x10));
    sound_volume = s2;
    music_volume = s1;
    playback_mode = s0;
    g_current_level_index_m = 0;
}

/* An entry of the folder on the card. */
typedef struct {
    u8 pad0[16];
    u32 size; /* 0x10 */
    u8 pad14[12];
    char name[32]; /* 0x20 */
} McDirEntry;
extern McDirEntry mc_directory[] __asm__("D_001A0980"); /* memcard_dir_entries */
extern char memcard_icon_path_a_filename[], memcard_icon_path_b_filename[], special_items_base[],
    memcard_slot_file_prefix[], memcard_slot_file_suffix[];
extern void libc_memset(void *, s32, s32);

/* The file on the disc with what a new save folder gets. */
typedef struct {
    s32 icon_sys; /* 0x00 offset of icon.sys */
    s32 x4;
    s32 icon; /* 0x08 offset of the icon */
    s32 icon_size; /* 0x0C */
    s32 empty_save; /* 0x10 offset of a whole save of a new game */
} McTemplate;

#if defined(VERSION_US)
/* KEPT: the US build of memcard_update_state has cmd and result in MemoryCardState too, as the PAL one. */
typedef struct {
    McCard card[1];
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
} MemoryCardStateUs;
#define MemoryCardState MemoryCardStateUs
#endif
extern MemoryCardState memory_card_state_m __asm__("D_0013D390"); /* KEPT: char[] for the other functions */
extern struct DiscTable disc_table_m __asm__("D_00137C80");
extern s32 memcard_data_size[] __asm__("D_00137C94"); /* KEPT: disc_table.memcard_data.size, as an array */
extern char memcard_save_dir_name[];
extern char memcard_dir_search_path[];
extern char memcard_icon_path_a[];
extern char memcard_icon_path_b[];
extern char memcard_icon_path_c[];
extern char memcard_slot_path_format[];
extern char memcard_game_data_buffer[];
extern char memcard_level_data_buffer[];
extern s16 cd_read_active[];
extern s32 g_current_level_index_s __asm__("D_0015EE84") MACRO_ADDR;
extern s32 pause_action_list_mode MACRO_ADDR;
extern char fmt_memcard_path[];
extern char str_memcard_deleting_file[];
extern int mc_gamedata[];
extern int mc_leveldata[];
extern char memcard_save_file_name_buffer[];
extern char str_memcard_deleting_folder[];

extern int memcard_GetDataSize(int *p);
extern void calculate_ring_buffer_bounds_m(s32, McTemplate **, s32 *) __asm__("func_001FDF10");
extern void memcard_RestoreInfo_m(char *, s32, s32) __asm__("func_0020BCB0");
extern s32 memcard_RestoreData_m(char *, s32, int *) __asm__("func_0020BD70");
extern s32 start_audio_stream_read_m(McTemplate *, s32, s32) __asm__("func_00217628");

/* The memory card, a step each frame: waits for the call to the card before, then goes on with the job. Between
   jobs it looks at the cards again and again.

   error: where it went wrong, a number for each place (10000 and up: where a read failed). 0: nothing went wrong.
   Adapted from Lombyte's project (GPL-3.0): src/storage/memory_card/memcard_update_state.c; PAL directory validation
   reconstructed from assembly. */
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
                        if ((u32)(blocks - CARD_SAVE_KB) < 2 && memory_card_state_m.result == SAVE_FILES && icon0 &&
                            icon1 && icon2 && workspace.directory.seen[0] && workspace.directory.seen[1] &&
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
                        350) {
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
#if defined(VERSION_US)
#undef MemoryCardState
#endif

extern int mc_gamedata[];
extern int mc_leveldata[];
extern int memcard_GetDataSize(int *p);
extern int memcard_PrepData(void *dst, int i, int *table);

/* Serialise both descriptor tables into the caller's buffer: the two
   sizes first, then one blob for mc_gamedata and twenty for mc_leveldata,
   each call returning how far to advance. The write cursor is the
   parameter itself -- retail keeps both in $s2. */
/* memcard_MakeWholeSave */
void memcard_MakeWholeSave(char *out) {
    int i;

    *(int *)out = memcard_GetDataSize(mc_gamedata);
    *(int *)(out + 4) = memcard_GetDataSize(mc_leveldata);
    out += 8;
    out += memcard_PrepData(out, 0, mc_gamedata);
    for (i = 0; i < 20; i++) {
        out += memcard_PrepData(out, i, mc_leveldata);
    }
}

/* Unprototyped deliberately: this is the varargs function, so callers
   legitimately pass different argument counts/types, and two agents
   declared it incompatibly. Both callers are byte-exact and must not
   be edited; an unprototyped declaration satisfies all call sites
   with identical codegen. (Only varargs *definitions* need stdarg.h;
   calling one is fine.) */

extern char memcard_error_message[];

/* memcard_Init */
void memcard_Init(void) {
    if (sce_mc_init()) {
        STUB_printf(memcard_error_message);
    }
}

/* memcard_GetDataSize */
int memcard_GetDataSize(int *p) {
    int n = 8;
    while (p[0] != 0) {
        n += 8;
        n += p[1];
        p += 4;
        n = (n + 3) & ~3;
    }
    return n + 8;
}

/* memcard_Checksum: 0 for more than 0x1800 bytes, else a 16-bit
   shift-register checksum (polynomial 0x1F45). Only the low half of
   the 0xEDB88320 seed (the CRC-32 polynomial) reaches the result. */
int memcard_Checksum(void *data, int len) {
    unsigned char *p = data;
    unsigned char *end;
    int crc;
    int j;

    if (len > 0x1800) {
        return 0;
    }
    end = p + len;
    crc = 0xEDB88320;
    while (p < end) {
        crc ^= *p++ << 8;
        for (j = 0; j < 8; j++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1F45;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc & 0xFFFF;
}

/* memcard_TestChecksum. `len` is read before the test: retail's load sits
   in the beqz slot, and a load that may trap is never taken from the
   fall-through. */
int memcard_TestChecksum(char *buf) {
    int *p = (int *)buf;
    int len = p[0];
    int sum = p[1];
    int result = 0;
    if (sum != 0)
        result = memcard_Checksum(p + 2, len) == sum;
    return result;
}

extern int memcard_Checksum(void *data, int len);

/* Walks a descriptor table (four words per entry: base, element size,
   tag, unused) and writes one { tag, size, data } record per entry into
   the caller's buffer, four-byte aligned, terminated by { -1, 0 }. The
   header it leaves at the front is { payload length, checksum }, and the
   return value is the total including that header. */
/*
 * Byte mismatch, correct size (0x E8), 39 of 232 bytes: the allocator puts
 * the table cursor in $s1 and the write cursor in $s0, where retail has
 * them the other way round, and it initialises the cursor before the
 * `table[0] != 0` test instead of after it. Everything else is retail's
 * instruction sequence.
 *
 * Spellings tried, all identical output: a separate `int *t = table` local
 * versus advancing the parameter itself; the source address computed at
 * the call versus in a local. That local IS load-bearing for the rest --
 * computing it before the two header stores is what makes the compiler
 * reload table[1] for them, as retail does (1807 -> 517 differing words).
 * The remaining residual is allocator destination choice, the recorded
 * dead end.
 */
struct SaveBlock {
    unsigned char *base;
    int size;
    int id;
    int pad;
};

struct SaveHeader {
    int size;
    int checksum;
};

/* memcard_PrepData: pack the save blocks (id, size, data, 4-aligned) after
   an 8-byte header, end with an id -1 record, checksum it. Adapted from
   Lombyte's project (GPL-3.0) for PAL. */
int memcard_PrepData(void *dst, int slot, int *table) {
    struct SaveHeader *out = dst;
    struct SaveBlock *blk = table;
    unsigned char *p;
    int total;
    unsigned char *src;

    total = 0;
    p = (unsigned char *)(out + 1);
    if (blk->base != 0) {
        struct SaveBlock *block = blk;
        int mask = -4;

        do {
            src = block->base + slot * block->size;
            total += 8;
            ((int *)p)[0] = block->id;
            ((int *)p)[1] = block->size;
            p += 8;
            copy_memory_aligned(p, src, block->size);
            p += block->size;
            total += block->size;
            p = (unsigned char *)(((int)p + 3) & mask);
            total = (total + 3) & mask;
            block++;
        } while (block->base != 0);
    }
    total += 8;
    ((int *)p)[1] = 0;
    ((int *)p)[0] = -1;
    out->checksum = memcard_Checksum(out + 1, total);
    out->size = total;
    return total + 8;
}

typedef struct {
    int a; /* 0x00 */
    int b; /* 0x04 */
    int c; /* 0x08 */
    int d; /* 0x0C */
    char name[8]; /* 0x10 */
    int valid; /* 0x18 */
} McEntry; /* 0x1C */
typedef struct {
    char hdr[32];
    McEntry e[5];
    char pad[20];
} McSlot; /* 0xC0 */
extern McSlot memory_card_state_s[] __asm__("D_0013D390");
extern int memcard_TestChecksum(char *); /* memcard_TestChecksum */

/* memcard_RestoreInfo(char *, int, int). Advancing the buf parameter
   itself and copying the name with memcpy both matter for retail's
   registers; re-indexing the entry per store keeps its daddu copies. */
void memcard_RestoreInfo(char *buf, int slot, int idx) {
    memory_card_state_s[slot].e[idx].valid = memcard_TestChecksum(buf) == 0;
    buf += 16;
    memory_card_state_s[slot].e[idx].a = *(int *)buf;
    buf += 12;
    memory_card_state_s[slot].e[idx].b = *(int *)buf;
    buf += 12;
    memory_card_state_s[slot].e[idx].c = *(int *)buf;
    buf += 12;
    memory_card_state_s[slot].e[idx].d = *(int *)buf;
    buf += 12;
    memcpy(memory_card_state_s[slot].e[idx].name, buf, 8);
}

struct RestoreEntry {
    unsigned char *data;
    int size;
    int id;
    int status;
};
struct RestoreBlock {
    int id;
    int size;
    unsigned char data[1];
};
typedef struct {
    char pad0[180];
    int errors; /* 0xB4 */
    char padB8[8];
} RestoreCardSlot;
typedef struct {
    RestoreCardSlot slot[1];
    char padC0[12];
    int cur; /* 0xCC */
} RestoreCardState;
extern RestoreCardState memory_card_state_c __asm__("D_0013D390");
extern int memcard_restore_mismatch_count SDATA(memcard_restore_mismatch_count); /* mismatch count */

/* memcard_RestoreData: unpack the save blocks after buf's 8-byte header
   into the table entries with the same id (slot selects the element),
   marking each entry 1 (same size), -1 (block shorter) or -2 (longer),
   and count blocks with no entry, a wrong total and entries left
   unrestored as errors, stored in the current card slot. Adapted from
   Lombyte's project (GPL-3.0) for PAL. */
int memcard_RestoreData(void *src, int slot, int *table) {
    unsigned char *buf = src;
    struct RestoreEntry *tbl = (struct RestoreEntry *)table;
    struct RestoreEntry *e;
    int errors;
    int total;
    int i;
    int n;
    unsigned char *dst;

    if (memcard_TestChecksum((char *)buf) == 0) {
        return 1;
    }
    buf += 8;
    errors = 0;
    total = 8;
    for (i = 0; tbl[i].data != 0; i++) {
        tbl[i].status = 0;
    }
    while (((struct RestoreBlock *)buf)->id != -1) {
        i = 0;
        if (tbl[0].data == 0) {
            goto missing;
        }
        while (tbl[i].id != ((struct RestoreBlock *)buf)->id) {
            i++;
            if (tbl[i].data == 0) {
                goto missing;
            }
        }
        e = (struct RestoreEntry *)(((unsigned int)i << 4) + (unsigned int)tbl);
        if (e->data != 0) {
            int bsize = ((struct RestoreBlock *)buf)->size;

            dst = e->data + slot * e->size;
            if (bsize == e->size) {
                n = e->size;
                e->status = 1;
            } else if (bsize < e->size) {
                n = bsize;
                e->status = -1;
            } else {
                n = e->size;
                e->status = -2;
            }
            if (libc_memcmp(dst, ((struct RestoreBlock *)buf)->data, n) != 0) {
                memcard_restore_mismatch_count++;
            }
            copy_memory_aligned(dst, ((struct RestoreBlock *)buf)->data, n);
            total += ((n + 3) & ~3) + 8;
        } else {
        missing:
            errors++;
        }
        buf += ((((struct RestoreBlock *)buf)->size + 3) & ~3) + 8;
    }
    total += 8;
    if (total != memcard_GetDataSize((int *)tbl)) {
        errors++;
    }
    buf += 8;
    for (i = 0; tbl[i].data != 0 && tbl[i].id != ((struct RestoreBlock *)buf)->id; i++) {
        if (tbl[i].status <= 0) {
            errors++;
        }
    }
    memory_card_state_c.slot[memory_card_state_c.cur].errors = errors;
    return errors;
}

extern char save_clock_time[] MACRO_ADDR;

extern unsigned char level_visit_state[];
extern int gBolts MACRO_ADDR;
extern int game_clock_ticks MACRO_ADDR;
extern int challenge_mode_count MACRO_ADDR;
extern int mode_freeze_flags MACRO_ADDR;
extern char memcard_game_data_buffer[];
extern char memcard_level_data_buffer[];

/* memcard_Save(slot, flags): starts the save (sce_cd_read_clock/sce_scf_get_local_time_from_rtc
   on save_clock_time, copy_level_object_positions, save_map_coverage on the map_coverage_pages page for
   g_current_level_index). With no valid card slot (memory_card_state+0xC8, its record's
   +0x14) it returns whether `slot` is 0. Otherwise it ORs `slot` into the
   pending mask (+0xFC); unless nothing is pending, a save is running
   (+0xDC >= 3) or a result is waiting (+0xE4 >= 0), it stamps +0xD0 with
   g_current_level_index (temporarily switching g_current_level_index to `flags` and setting that
   level_visit_state byte), fills entry e[+0x14] (four globals and the 8-byte
   name), serialises both tables (memcard_PrepData), restores the byte and
   g_current_level_index, and sets result 0xF. Returns whether the result is 0xF.
   save_clock_time is MACRO_ADDR (retail rebuilds its address at each use), the
   name field is reached from a `q + 0x30` base, and each block reads
   memory_card_state through its own `char *` local (retail keeps only the %hi). */
int memcard_Save(int slot, int flags) {
    unsigned char visited;

    sce_cd_read_clock(save_clock_time);
    sce_scf_get_local_time_from_rtc(save_clock_time);
    copy_level_object_positions();
    save_map_coverage(map_coverage_pages + (g_current_level_index_m << 11));
    {
        MemoryCardState *card = (MemoryCardState *)memory_card_state;
        int active = card->xC8;
        int requests;

        if (active == -1 || card->card[active].x14 < 0) {
            return slot == 0;
        }
        requests = card->save_requests | slot;
        card->save_requests = requests;
        if (requests == 0) {
            goto done;
        }
        if (slot == 0) {
            mode_freeze_flags |= CARD_FLAG_AUTO_SAVE;
        }
        if (card->state >= CARD_FORMAT) {
            goto done;
        }
        if (card->job >= 0) {
            goto done;
        }
        card->xD0 = g_current_level_index_m;
        visited = 0;
        if (flags >= 0) {
            g_current_level_index_m = flags;
            visited = level_visit_state[flags];
            if (visited == 0) {
                level_visit_state[flags] = 1;
            }
        }
    }
    {
        MemoryCardState *card = (MemoryCardState *)memory_card_state;
        /* KEPT: the name from a base of its own */
        char *names = card->card[0].slots[0].name.bytes;

        card->card[0].slots[card->card[0].x14].bolts = gBolts;
        card->card[0].slots[card->card[0].x14].level = g_current_level_index_m;
        card->card[0].slots[card->card[0].x14].time = game_clock_ticks;
        memcpy(names + card->card[0].x14 * sizeof(McSaveSlot), save_clock_time, 8);
        card->card[0].slots[card->card[0].x14].challenge_mode_count = challenge_mode_count;
        memcard_PrepData(memcard_game_data_buffer, 0, mc_gamedata);
        memcard_PrepData(memcard_level_data_buffer, card->xD0, mc_leveldata);
        if (flags >= 0) {
            level_visit_state[g_current_level_index_m] = visited;
            g_current_level_index_m = card->xD0;
        }
        if (card->job < 0) {
            card->job = CARD_SAVE_GAME;
            card->job_card = card->xC8;
        }
    }
done: {
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    return card->job == CARD_SAVE_GAME;
}
}
__asm__(".section .text\n\tnop\n");
