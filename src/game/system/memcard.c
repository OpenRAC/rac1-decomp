/*
 * The memory card. The save folder has five saves (save0.bin to save4.bin), icon.sys, an icon, and a file that is not
 * read again. A save has the data of the game, then the data of 20 levels; mc_gamedata and mc_leveldata list what goes
 * in.
 *
 * memcard_update_state runs once a frame. The menus ask for a job (MemoryCardState.job), the step it is at is in
 * MemoryCardState.state (enum CardStep), and the menu of the card is in ui/menu.c. See docs/game/system.md.
 *
 * memcard.cpp in the original source; text 0x209A60-0x20C210. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 *
 * In this file, in order:
 *   Start, and taking a save into the game: memcard_get_name
 *   One step each frame: memcard_update_state
 *   The data of a save: memcard_MakeWholeSave
 *   Asking for a save: memcard_Save
 */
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

extern int memory_card_state[];

extern char memcard_save_dir_name[];
extern char memcard_dir_search_path[];
extern char memcard_icon_path_a[];
extern char memcard_icon_path_b[];
extern char memcard_folder_named_file_path[];
extern char memcard_slot_path_format[];

/* ---- Start, and taking a save into the game ---- */

/* Fills in the name of the save folder, "/BESCES-50916RATCHET", from the file SYSTEM.CNF of the disc (`record`), where
   the number of the game (SCES_509.16) is at byte 16. The third letter of that number says the region: E, P (Japan,
   written as I), or else A stays (America). The other names are files in that folder. */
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
    libc_strncpy(memcard_folder_named_file_path, memcard_save_dir_name, 13);
    libc_strncpy(memcard_folder_named_file_path + 0x14, memcard_save_dir_name, 13);
    libc_strncpy(memcard_slot_path_format, memcard_save_dir_name, 13);
}

extern char memcard_save_dir_name[];

/* KEPT: MemoryCardState as an array of int. */
#define CARD_PORT memory_card_state[0]
#define CARD_SLOT memory_card_state[1]
#define CARD_COMMAND memory_card_state[48]
#define CARD_RESULT memory_card_state[49]

/* The check at the start of the game, which waits for the card. Returns CARD_CHECK_NO_CARD when there is no
   memory card for the PS2, CARD_CHECK_FULL when it has no save folder and no room for one, else CARD_CHECK_OK, also
   for a card that is not formatted. `t` is there for the match: without it the 2 is made another way. */
int check_memory_card_at_start(void) {
    int type, free, format, cmd, result;

    result = sce_mc_get_info(CARD_PORT, CARD_SLOT, &type, &free, &format);
    while (sce_mc_sync(1, &CARD_COMMAND, &CARD_RESULT) == 0) {
        sce_gs_sync_v(0);
    }
    if (CARD_RESULT == MC_DENIED || CARD_RESULT < -9 || type != CARD_TYPE_PS2) {
        return CARD_CHECK_NO_CARD;
    }
    if (CARD_RESULT != MC_NO_FORMAT && format != 0) {
        result = sce_mc_get_dir(CARD_PORT, CARD_SLOT, memcard_save_dir_name, 0, -1, 0);
        while (sce_mc_sync(1, &cmd, &result) == 0) {
            sce_gs_sync_v(0);
        }
        if (result <= 0) {
            int t = free < CARD_SAVE_KB;
            return t << 1; /* CARD_CHECK_FULL */
        }
    }
    return CARD_CHECK_OK;
}

#define SAVE_SIZES 8 /* a save starts with the sizes of the two kinds of data */

extern int mc_gamedata[];
extern int mc_leveldata[];
extern int memcard_GetDataSize(int *p);
extern int memcard_RestoreData(void *src, int i, int *table);

extern char out_of_date_save_message[];

/* Reads a whole save from memory, as memcard_MakeWholeSave makes it: the two sizes, the data of the game, and that
   of 20 levels. A save with other sizes is from another version of the game and is ignored. */
void memcard_RestoreGame(int save) {
    char *p = (char *)save;
    int game_size;
    int level_size;
    int i;

    game_size = memcard_GetDataSize(mc_gamedata);
    level_size = memcard_GetDataSize(mc_leveldata);
    if (*(int *)p != game_size || *(int *)(p + 4) != level_size) {
        STUB_printf(out_of_date_save_message);
        return;
    }
    p += SAVE_SIZES;
    memcard_RestoreData(p, 0, mc_gamedata);
    p += game_size;
    for (i = 0; i < SAVED_LEVELS; i++) {
        memcard_RestoreData(p, i, mc_leveldata);
        p += level_size;
    }
}

extern struct DiscTable disc_table;

extern void update_audio_stream_until_idle(int);

extern void memcard_RestoreGame(int);
extern int playback_mode MACRO_ADDR;
extern int music_volume MACRO_ADDR;
extern int sound_volume MACRO_ADDR;
/* KEPT: its address is made in another way here. */
extern int g_current_level_index_m __asm__("D_0015EE84") MACRO_ADDR;

extern int Load(int, int, int);

/* The file on the disc with what a new save folder gets. */
typedef struct {
    s32 icon_sys; /* 0x00 offset of icon.sys */
    s32 x4;
    s32 icon; /* 0x08 offset of the icon */
    s32 icon_size; /* 0x0C */
    s32 empty_save; /* 0x10 offset of a whole save of a new game */
} McTemplate;

/* Starts a new game: takes everything from the empty save on the disc, but keeps the options for the sound.
   PAL v1.00 does not keep stereo or mono, and the US version keeps none of them. */
void memcard_restore_new_game(void) {
    McTemplate *template;
    int end;
#if !defined(VERSION_US)
#if !defined(VERSION_PAL_V1)
    int playback;
#endif
    int music;
    int sound;
#endif

    calculate_ring_buffer_bounds(disc_table.memcard_data.size << SECTOR_LOG2, &template, &end);
    update_audio_stream_until_idle(1);
    Load((int)template, disc_table.memcard_data.sector, disc_table.memcard_data.size);
#if !defined(VERSION_US)
    sound = sound_volume;
    music = music_volume;
#if !defined(VERSION_PAL_V1)
    playback = playback_mode;
#endif
#endif
    memcard_RestoreGame((int)template + template->empty_save);
#if !defined(VERSION_US)
    sound_volume = sound;
    music_volume = music;
#if !defined(VERSION_PAL_V1)
    playback_mode = playback;
#endif
#endif
    g_current_level_index_m = 0;
}

/* ---- One step each frame ---- */

/* An entry of the folder on the card. */
typedef struct {
    u8 pad0[16];
    u32 size; /* 0x10 */
    u8 pad14[12];
    char name[32]; /* 0x20 */
} McDirEntry;
extern McDirEntry memcard_dir_entries_d[] __asm__("D_001A0980"); /* memcard_dir_entries */
extern char memcard_icon_path_a_filename[], memcard_icon_path_b_filename[], special_items_base[],
    memcard_slot_file_prefix[], memcard_slot_file_suffix[];
extern void libc_memset(void *, s32, s32);

extern MemoryCardState memory_card_state_m __asm__("D_0013D390"); /* KEPT: char[] for the other functions */
/* KEPT: disc_table, for the functions below. */
extern struct DiscTable disc_table_m __asm__("D_00137C80");
extern s32 memcard_data_size[] __asm__("D_00137C94"); /* KEPT: disc_table.memcard_data.size, as an array */
extern char memcard_save_dir_name[];
extern char memcard_dir_search_path[];
extern char memcard_icon_path_a[];
extern char memcard_icon_path_b[];
extern char memcard_folder_named_file_path[];
extern char memcard_slot_path_format[];
extern char memcard_game_data_buffer[];
extern char memcard_level_data_buffer[];
extern s16 cd_read_active[];
/* KEPT: its address is made in another way here. */
extern s32 g_current_level_index_s __asm__("D_0015EE84") MACRO_ADDR;
extern s32 pause_action_list_mode MACRO_ADDR;
extern char fmt_memcard_path[];
extern char str_memcard_deleting_file[];
extern int mc_gamedata[];
extern int mc_leveldata[];
extern char memcard_save_file_name_buffer[];
extern char str_memcard_deleting_folder[];

extern int memcard_GetDataSize(int *p);
/* KEPT: the names with _m are second names that the code of the other versions (src/versions) also uses. */
extern void calculate_ring_buffer_bounds_m(s32, McTemplate **, s32 *) __asm__("func_001FDF10");
extern void memcard_RestoreInfo_m(char *, s32, s32) __asm__("func_0020BCB0");
extern s32 memcard_RestoreData_m(char *, s32, int *) __asm__("func_0020BD70");
extern s32 start_audio_stream_read_m(McTemplate *, s32, s32) __asm__("func_00217628");

#define CARD_CHECK_FRAMES 11 /* how often it looks at the card when there is no job */

/* The memory card, a step each frame: waits for the call to the card before, then goes on with the job. Between
   jobs it looks at the card again and again. After each job it goes back to the first step. `sub` counts the parts of a
   step. There is code for more than one card, but only the first is used.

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
                    if (memory_card_state_m.result == MC_NEW_CARD)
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
            if (memory_card_state_m.job >= 0 && memory_card_state_m.card[0].request != CARD_REQUEST_CHECK_NEXT) {
                if (memory_card_state_m.card[0].result == 0) {
                    if (memory_card_state_m.job_card >= 0) {
                        memory_card_state_m.cur = memory_card_state_m.job_card;
                        memory_card_state_m.state = memory_card_state_m.job;
                        memory_card_state_m.error = 0;
                    } else {
                        memory_card_state_m.error = CARD_ERROR_NO_JOB_CARD;
                    }
                } else if (memory_card_state_m.job == CARD_LOOK_FOR_SAVES) {
                    memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                }
                memory_card_state_m.job = CARD_NO_JOB;
                memory_card_state_m.job_card = -1;
            } else {
                memory_card_state_m.cur++;
                if (memory_card_state_m.card[0].request == CARD_REQUEST_CHECK_NEXT)
                    memory_card_state_m.card[0].request = CARD_REQUEST_CHECK;
                if (memory_card_state_m.cur >= CARD_CHECK_FRAMES ||
                    memory_card_state_m.card[0].request == CARD_REQUEST_CHECK) {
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
                memory_card_state_m.error = CARD_ERROR_OF_FORMAT;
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
                memory_card_state_m.error = CARD_ERROR_OF_UNFORMAT;
                memory_card_state_m.error_card = memory_card_state_m.cur;
            }
            memory_card_state_m.state = CARD_GET_INFO;
            memory_card_state_m.cur = 0;
            memory_card_state_m.busy = 0;
            break;

        /* Lists the files in the save folder. */
        case CARD_LOOK_FOR_SAVES:
            if (sce_mc_get_dir(memory_card_state_m.card[memory_card_state_m.cur].port,
                               memory_card_state_m.card[memory_card_state_m.cur].slot, memcard_dir_search_path, 0,
                               SAVE_FILES + 1, memcard_dir_entries_d) == 0) {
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
                        if ((u32)(blocks - CARD_SAVE_KB) < 2 && memory_card_state_m.result == SAVE_FILES && icon0 &&
                            icon1 && icon2 && workspace.directory.seen[0] && workspace.directory.seen[1] &&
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
                            memory_card_state_m.error = CARD_ERROR_LOOK_NO_FORMAT;
                            memory_card_state_m.error_card = memory_card_state_m.cur;
                        } else if (memory_card_state_m.result >= 0) {
                            memory_card_state_m.card[memory_card_state_m.cur].save_index = CARD_NO_SAVES;
                        } else if (memory_card_state_m.result != MC_NOT_FOUND) {
                            memory_card_state_m.error = CARD_ERROR_LOOK;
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
                            memory_card_state_m.error = CARD_ERROR_SIZES_TOO_MANY_OPEN;
                        } else if (memory_card_state_m.result == MC_DENIED) {
                            memory_card_state_m.error = CARD_ERROR_SIZES_DENIED;
                        } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                            memory_card_state_m.error = CARD_ERROR_SIZES_OPEN_NOT_FOUND;
                        } else if (memory_card_state_m.result == MC_FULL) {
                            memory_card_state_m.error = CARD_ERROR_SIZES_OPEN_FULL;
                        } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                            memory_card_state_m.error = CARD_ERROR_LOOK_NO_FORMAT;
                        } else {
                            memory_card_state_m.error = CARD_ERROR_LOOK;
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
                            memory_card_state_m.error = CARD_ERROR_SIZES_PART;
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
                            memory_card_state_m.error = CARD_ERROR_SIZES_DENIED;
                        } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                            memory_card_state_m.error = CARD_ERROR_SIZES_NOT_FOUND;
                        } else if (memory_card_state_m.result == MC_FULL) {
                            memory_card_state_m.error = CARD_ERROR_SIZES_FULL;
                        } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                            memory_card_state_m.error = CARD_ERROR_LOOK_NO_FORMAT;
                        } else {
                            memory_card_state_m.error = CARD_ERROR_LOOK;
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
                        CARD_SAVE_KB) {
                        memory_card_state_m.sub = CREATE_STEP_MAKE_FOLDER;
                    } else {
                        memory_card_state_m.error = CARD_ERROR_CREATE_FULL;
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
                        memory_card_state_m.error = CARD_ERROR_CREATE_FULL;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = CARD_ERROR_CREATE_NO_FORMAT;
                    } else {
                        memory_card_state_m.error = CARD_ERROR_CREATE;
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
                                memory_card_state_m.size =
                                    n + memcard_GetDataSize(mc_leveldata) * SAVED_LEVELS + SAVE_SIZES;
                                memory_card_state_m.buf = (u8 *)template + template->empty_save;
                                break;
                            }
                        }
                        if (sce_mc_write_buffer(memory_card_state_m.fd, memory_card_state_m.buf,
                                                memory_card_state_m.size) == 0) {
                            memory_card_state_m.sub++;
                        }
                    } else {
                        memory_card_state_m.error = CARD_ERROR_CREATE_OPEN;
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
                        finished_card->error = CARD_ERROR_CREATE_PART;
                        if (sce_mc_close(finished_card->fd) == 0) {
                            finished_card->busy = 0;
                            goto reset_state;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = CARD_ERROR_CREATE_NOT_FOUND;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = CARD_ERROR_CREATE_FULL;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = CARD_ERROR_CREATE_NO_FORMAT;
                    } else {
                        memory_card_state_m.error = CARD_ERROR_CREATE;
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
                        memory_card_state_m.error = CARD_ERROR_CREATE_CLOSE;
                        memory_card_state_m.error_card = memory_card_state_m.cur;
                        memory_card_state_m.state = CARD_GET_INFO;
                        memory_card_state_m.cur = 0;
                    }
                    memory_card_state_m.busy = 0;
                    break;
                case CREATE_STEP_NEXT_SAVE:
                    if (++memory_card_state_m.card[memory_card_state_m.cur].save_index < MEMORY_CARD_SLOTS) {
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
                                memory_card_state_m.error = CARD_ERROR_DELETE_DENIED;
                            } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                                memory_card_state_m.error = CARD_ERROR_DELETE_NOT_FOUND;
                            } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                                memory_card_state_m.error = CARD_ERROR_DELETE_NO_FORMAT;
                            } else {
                                memory_card_state_m.error = CARD_ERROR_DELETE;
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
                        if (memory_card_state_m.result == MC_NOT_EMPTY) {
                            memory_card_state_m.error = CARD_ERROR_DELETE_NOT_EMPTY;
                        } else if (memory_card_state_m.result == MC_DENIED) {
                            memory_card_state_m.error = CARD_ERROR_DELETE_DENIED;
                        } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                            memory_card_state_m.error = CARD_ERROR_DELETE_NOT_FOUND;
                        } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                            memory_card_state_m.error = CARD_ERROR_DELETE_NO_FORMAT;
                        } else {
                            memory_card_state_m.error = CARD_ERROR_DELETE;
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
                memory_card_state_m.error = CARD_ERROR_LOAD_NO_SLOT;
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
                            memory_card_state_m.error = CARD_ERROR_LOAD_TOO_MANY_OPEN;
                        } else if (memory_card_state_m.result == MC_DENIED) {
                            memory_card_state_m.error = CARD_ERROR_LOAD_DENIED;
                        } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                            memory_card_state_m.error = CARD_ERROR_LOAD_OPEN_NOT_FOUND;
                        } else if (memory_card_state_m.result == MC_FULL) {
                            memory_card_state_m.error = CARD_ERROR_LOAD_OPEN_FULL;
                        } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                            memory_card_state_m.error = CARD_ERROR_LOAD_NO_FORMAT;
                        } else {
                            memory_card_state_m.error = CARD_ERROR_LOAD;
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
                        memory_card_state_m.error = CARD_ERROR_LOAD_PART;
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
                        memory_card_state_m.error = CARD_ERROR_LOAD_DENIED;
                    } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = CARD_ERROR_LOAD_NOT_FOUND;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = CARD_ERROR_LOAD_FULL;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = CARD_ERROR_LOAD_NO_FORMAT;
                    } else {
                        memory_card_state_m.error = CARD_ERROR_LOAD;
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                        memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                    break;
                case LOAD_STEP_READ_GAME:
                    memory_card_state_m.size = memory_card_state_m.card[memory_card_state_m.cur].game_data_size;
                    if (memory_card_state_m.size > GAME_DATA_MAX) {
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
                        memory_card_state_m.error = CARD_ERROR_LOAD_PART;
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
                        memory_card_state_m.error = CARD_ERROR_LOAD_DENIED;
                    } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = CARD_ERROR_LOAD_NOT_FOUND;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = CARD_ERROR_LOAD_FULL;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = CARD_ERROR_LOAD_NO_FORMAT;
                    } else {
                        memory_card_state_m.error = CARD_ERROR_LOAD;
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    if (memory_card_state_m.card[0].request == CARD_REQUEST_CHANGED)
                        memory_card_state_m.card[0].request = CARD_REQUEST_NONE;
                    break;
                case LOAD_STEP_READ_LEVEL:
                    memory_card_state_m.size = memory_card_state_m.card[memory_card_state_m.cur].level_data_size;
                    if (memory_card_state_m.size > LEVEL_DATA_MAX) {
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
                        if (++memory_card_state_m.level_index < SAVED_LEVELS) {
                            memory_card_state_m.sub = LOAD_STEP_READ_LEVEL;
                        } else {
                            memory_card_state_m.sub = LOAD_STEP_CLOSE;
                        }
                        memory_card_state_m.busy = 0;
                        break;
                    }
                    memory_card_state_m.error_card = memory_card_state_m.cur;
                    if (memory_card_state_m.result >= 0) {
                        memory_card_state_m.error = CARD_ERROR_LOAD_PART;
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
                        memory_card_state_m.error = CARD_ERROR_LOAD_DENIED;
                    } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = CARD_ERROR_LOAD_NOT_FOUND;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = CARD_ERROR_LOAD_FULL;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = CARD_ERROR_LOAD_NO_FORMAT;
                    } else {
                        memory_card_state_m.error = CARD_ERROR_LOAD;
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
                memory_card_state_m.error = CARD_ERROR_SAVE_OUTDATED;
                break;
            }
            if (memory_card_state_m.card[memory_card_state_m.cur].save_index < 0) {
                memory_card_state_m.busy = 0;
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.error = CARD_ERROR_SAVE_NO_SLOT;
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
                            memory_card_state_m.error = CARD_ERROR_SAVE_TOO_MANY_OPEN;
                        } else if (memory_card_state_m.result == MC_DENIED) {
                            memory_card_state_m.error = CARD_ERROR_SAVE_DENIED;
                        } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                            memory_card_state_m.error = CARD_ERROR_SAVE_OPEN_NOT_FOUND;
                        } else if (memory_card_state_m.result == MC_FULL) {
                            memory_card_state_m.error = CARD_ERROR_SAVE_OPEN_FULL;
                        } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                            memory_card_state_m.error = CARD_ERROR_SAVE_NO_FORMAT;
                        } else {
                            memory_card_state_m.error = CARD_ERROR_SAVE;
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
                        finished_card->error = CARD_ERROR_SAVE_PART;
                        if (sce_mc_close(finished_card->fd) == 0) {
                            finished_card->busy = 0;
                            goto reset_state;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_DENIED) {
                        memory_card_state_m.error = CARD_ERROR_SAVE_DENIED;
                    } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = CARD_ERROR_SAVE_NOT_FOUND;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = CARD_ERROR_SAVE_FULL;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = CARD_ERROR_SAVE_NO_FORMAT;
                    } else {
                        memory_card_state_m.error = CARD_ERROR_SAVE;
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
                        finished_card->error = CARD_ERROR_SAVE_PART;
                        if (sce_mc_close(finished_card->fd) == 0) {
                            finished_card->busy = 0;
                        reset_state:
                            finished_card->cur = 0;
                            finished_card->state = CARD_GET_INFO;
                        }
                        break;
                    }
                    /* BUG: 24 and 28 are the numbers for loading; 34 and 38 above are those for saving. */
                    if (memory_card_state_m.result == MC_DENIED) {
                        memory_card_state_m.error = CARD_ERROR_SAVE_DENIED;
                    } else if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = CARD_ERROR_SAVE_NOT_FOUND;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = CARD_ERROR_SAVE_FULL;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = CARD_ERROR_LOAD_NO_FORMAT;
                    } else {
                        memory_card_state_m.error = CARD_ERROR_LOAD;
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    break;
                case SAVE_STEP_CLOSE:
                    finished_card = &memory_card_state_m;
                    if (sce_mc_close(finished_card->fd) == 0) {
                        finished_card->state = CARD_GET_INFO;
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
                memory_card_state_m.error = CARD_ERROR_WHOLE_OUTDATED;
                break;
            }
            if (memory_card_state_m.card[memory_card_state_m.cur].save_index < 0) {
                memory_card_state_m.busy = 0;
                memory_card_state_m.state = CARD_GET_INFO;
                memory_card_state_m.cur = 0;
                memory_card_state_m.error = CARD_ERROR_WHOLE_NO_SLOT;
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
                        memory_card_state_m.size = n + memcard_GetDataSize(mc_leveldata) * SAVED_LEVELS + SAVE_SIZES;
                        if (sce_mc_write_buffer(memory_card_state_m.fd, memory_card_state_m.buf,
                                                memory_card_state_m.size) == 0) {
                            memory_card_state_m.sub = WHOLE_STEP_CLOSE;
                        }
                        break;
                    }
                    memory_card_state_m.error = CARD_ERROR_WHOLE_OPEN;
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
                        memory_card_state_m.error = CARD_ERROR_CREATE_PART;
                        if (sce_mc_close(memory_card_state_m.fd) == 0) {
                            memory_card_state_m.state = CARD_GET_INFO;
                            memory_card_state_m.cur = 0;
                            memory_card_state_m.busy = 0;
                        }
                        break;
                    }
                    if (memory_card_state_m.result == MC_NOT_FOUND) {
                        memory_card_state_m.error = CARD_ERROR_WHOLE_NOT_FOUND;
                    } else if (memory_card_state_m.result == MC_FULL) {
                        memory_card_state_m.error = CARD_ERROR_WHOLE_FULL;
                    } else if (memory_card_state_m.result == MC_NO_FORMAT) {
                        memory_card_state_m.error = CARD_ERROR_WHOLE_NO_FORMAT;
                    } else {
                        memory_card_state_m.error = CARD_ERROR_WHOLE;
                    }
                    memory_card_state_m.state = CARD_GET_INFO;
                    memory_card_state_m.cur = 0;
                    memory_card_state_m.busy = 0;
                    break;
                case WHOLE_STEP_CLOSED:
                    if (memory_card_state_m.result != 0) {
                        memory_card_state_m.error = CARD_ERROR_WHOLE_CLOSE;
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

/* ---- The data of a save ---- */

extern int mc_gamedata[];
extern int mc_leveldata[];
extern int memcard_GetDataSize(int *p);
extern int memcard_PrepData(void *dst, int i, int *table);

/* Makes a whole save in memory: the sizes of the two kinds of data, the data of the game, and that of 20 levels. */
void memcard_MakeWholeSave(char *out) {
    int i;

    *(int *)out = memcard_GetDataSize(mc_gamedata);
    *(int *)(out + 4) = memcard_GetDataSize(mc_leveldata);
    out += SAVE_SIZES;
    out += memcard_PrepData(out, 0, mc_gamedata);
    for (i = 0; i < SAVED_LEVELS; i++) {
        out += memcard_PrepData(out, i, mc_leveldata);
    }
}

extern char memcard_error_message[];

/* Starts the library for the memory card. */
void memcard_Init(void) {
    if (sce_mc_init()) {
        STUB_printf(memcard_error_message);
    }
}

/* How many bytes memcard_PrepData makes for a list: 8 for its header, 8 and the data for each row, filled up to 4
   bytes, and 8 for the end. */
int memcard_GetDataSize(int *row) {
    int size = 8;
    while (row[0] != 0) {
        size += 8;
        size += row[1];
        row += 4;
        size = (size + 3) & ~3;
    }
    return size + 8;
}

/* A CRC of 16 bits with the polynomial 0x1F45, or 0 for more than 0x1800 bytes. It starts from the polynomial of
   CRC-32, of which only the low half counts. */
int memcard_Checksum(void *data, int len) {
    unsigned char *p = data;
    unsigned char *end;
    int crc;
    int j;

    if (len > GAME_DATA_MAX) {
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

/* Whether the data of a save is whole. A checksum of 0 is always wrong. The match needs `len` to be read before the
   test. */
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

/* A row of mc_gamedata or mc_leveldata: some data that is saved. The last row has no `data`. */
struct SavedData {
    unsigned char *data;
    int size; /* for one level, in mc_leveldata */
    int id;
    int status; /* what memcard_RestoreData found */
};

/* SavedData.status */
#define SAVED_GOOD 1
#define SAVED_HAS_LESS (-1) /* the save has less than this game */
#define SAVED_HAS_MORE (-2)

/* The start of the data that memcard_PrepData makes. */
struct SaveHeader {
    int size; /* without this header */
    int checksum;
};

/* Copies everything that a list names into one piece, and returns its size: a header, then for each row its id, its
   size and its data, filled up to 4 bytes, and an id of -1 at the end. `slot` is the level for mc_leveldata, else
   0.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
int memcard_PrepData(void *dst, int slot, int *table) {
    struct SaveHeader *out = dst;
    struct SavedData *blk = table;
    unsigned char *p;
    int total;
    unsigned char *src;

    total = 0;
    p = (unsigned char *)(out + 1);
    if (blk->data != 0) {
        struct SavedData *block = blk;
        int mask = -4;

        do {
            src = block->data + slot * block->size;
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
        } while (block->data != 0);
    }
    total += 8;
    ((int *)p)[1] = 0;
    ((int *)p)[0] = -1;
    out->checksum = memcard_Checksum(out + 1, total);
    out->size = total;
    return total + 8;
}

extern McCard memory_card_state_s[] __asm__("D_0013D390"); /* MemoryCardState.card */
extern int memcard_TestChecksum(char *);

/* Takes what the menu shows of a save from its data: the level, the bolts, the challenge mode count, the time
   played, and the date. It counts on them being the first five rows of mc_gamedata, 4 bytes each and 8 for the
   date. For the match each value is stored through the
   whole path, and `buf` moves on. */
void memcard_RestoreInfo(char *buf, int slot, int idx) {
    memory_card_state_s[slot].slots[idx].is_broken = memcard_TestChecksum(buf) == 0;
    buf += 16;
    memory_card_state_s[slot].slots[idx].level = *(int *)buf;
    buf += 12;
    memory_card_state_s[slot].slots[idx].bolts = *(int *)buf;
    buf += 12;
    memory_card_state_s[slot].slots[idx].challenge_mode_count = *(int *)buf;
    buf += 12;
    memory_card_state_s[slot].slots[idx].time = *(int *)buf;
    buf += 12;
    memcpy(memory_card_state_s[slot].slots[idx].name.bytes, buf, 8);
}

/* A piece of a save: SavedData.id, and its data. */
struct RestoreBlock {
    int id;
    int size;
    unsigned char data[1];
};
extern int memcard_restore_mismatch_count SDATA(memcard_restore_mismatch_count);

/* Puts the data of a save back where it came from, by the ids of the rows, and returns how many things were wrong:
   rows that are missing, unknown, or of another size. A row of another size is still copied, as far as it goes.
   Each row of the list gets a status. With a wrong checksum nothing
   is copied and the result is 1. Adapted from Lombyte's project (GPL-3.0) for PAL. */
int memcard_RestoreData(void *src, int slot, int *table) {
    unsigned char *buf = src;
    struct SavedData *tbl = (struct SavedData *)table;
    struct SavedData *e;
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
        e = (struct SavedData *)(((unsigned int)i << 4) + (unsigned int)tbl);
        if (e->data != 0) {
            int bsize = ((struct RestoreBlock *)buf)->size;

            dst = e->data + slot * e->size;
            if (bsize == e->size) {
                n = e->size;
                e->status = SAVED_GOOD;
            } else if (bsize < e->size) {
                n = bsize;
                e->status = SAVED_HAS_LESS;
            } else {
                n = e->size;
                e->status = SAVED_HAS_MORE;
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
    ((MemoryCardState *)memory_card_state)->card[((MemoryCardState *)memory_card_state)->cur].outdated_parts = errors;
    return errors;
}

/* ---- Asking for a save ---- */

extern char save_clock_time[] MACRO_ADDR;

extern unsigned char level_visit_state[];
extern int gBolts MACRO_ADDR;
extern int game_clock_ticks MACRO_ADDR;
extern int challenge_mode_count MACRO_ADDR;
extern int mode_freeze_flags MACRO_ADDR;
extern char memcard_game_data_buffer[];
extern char memcard_level_data_buffer[];

/* Starts to save the game: collects the data of the game and of this level, and asks for the job CARD_SAVE_GAME.
   Returns 1 when that job is set.

   slot: always 0 in the callers seen, the automatic save after something was done. Other values are added to
   save_requests. That is 1 once the player has saved or loaded (ui/pause.c); while it is 0 nothing is saved.
   flags: the level that the save shall start in, or below 0 for this one. It counts as visited in the save.

   With no save chosen on the card it returns 1 for slot 0. For the match memory_card_state is read through a
   pointer of its own in each block. */
int memcard_Save(int slot, int flags) {
    unsigned char visited;

    sce_cd_read_clock(save_clock_time);
    sce_scf_get_local_time_from_rtc(save_clock_time);
    copy_level_object_positions();
    save_map_coverage(map_coverage_pages + (g_current_level_index_m << 11));
    {
        MemoryCardState *card = memory_card_state;
        int active = card->chosen_card;
        int requests;

        if (active == -1 || card->card[active].save_index < 0) {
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
        card->level_index = g_current_level_index_m;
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
        MemoryCardState *card = memory_card_state;
        /* KEPT: the name from a base of its own */
        char *names = card->card[0].slots[0].name.bytes;

        card->card[0].slots[card->card[0].save_index].bolts = gBolts;
        card->card[0].slots[card->card[0].save_index].level = g_current_level_index_m;
        card->card[0].slots[card->card[0].save_index].time = game_clock_ticks;
        memcpy(names + card->card[0].save_index * sizeof(McSaveSlot), save_clock_time, 8);
        card->card[0].slots[card->card[0].save_index].challenge_mode_count = challenge_mode_count;
        memcard_PrepData(memcard_game_data_buffer, 0, mc_gamedata);
        memcard_PrepData(memcard_level_data_buffer, card->level_index, mc_leveldata);
        if (flags >= 0) {
            level_visit_state[g_current_level_index_m] = visited;
            g_current_level_index_m = card->level_index;
        }
        if (card->job < 0) {
            card->job = CARD_SAVE_GAME;
            card->job_card = card->chosen_card;
        }
    }
done: {
    MemoryCardState *card = memory_card_state;
    return card->job == CARD_SAVE_GAME;
}
}
__asm__(".section .text\n\tnop\n");
