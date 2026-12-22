#include "common.h"
#include "structs/data/core_sound_989snd.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/cdvd/read.h"
#include "core/kernel/kprintf.h"
#include "asm_functions/executable.h"
#include "core/cdvd/callbacks.h"
#include "core/libc/printf_rand.h"

/* The commands the EE sends to the 989snd code on the IOP. */
enum SndIopCommand {
    SND_CMD_START_SOUND_SYSTEM = 0,
    SND_CMD_LOAD_BANK_BY_LOC = 3, /* snd_BankLoadByLoc */
    SND_CMD_UNLOAD_BANK = 6,
    SND_CMD_RESOLVE_BANK_XREFS = 8,
    SND_CMD_SET_MASTER_VOLUME = 9,
    SND_CMD_SET_PLAYBACK_MODE = 11,
    SND_CMD_SET_MIXER_MODE = 13,
    SND_CMD_AUTO_REVERB = 16,
    SND_CMD_PLAY_SOUND = 17,
    SND_CMD_STOP_SOUND = 21,
    SND_CMD_PAUSE_GROUPS = 22,
    SND_CMD_CONTINUE_GROUPS = 23,
    SND_CMD_STOP_ALL_SOUNDS = 24,
    SND_CMD_SOUND_IS_PLAYING = 25,
    SND_CMD_SET_SOUND_PARAMS = 33,
    SND_CMD_INIT_VAG_STREAMING = 42,
    SND_CMD_PLAY_VAG_STREAM = 44,
    SND_CMD_PAUSE_VAG_STREAM = 45,
    SND_CMD_CONTINUE_VAG_STREAM = 46,
    SND_CMD_VAG_STREAM_TIME_LEFT = 50,
    SND_CMD_STOP_ALL_STREAMS = 52,
    SND_CMD_CHECK_CD_IDLE = 54,
    SND_CMD_CD_BREAK = 55,
    SND_CMD_CD_READ = 56,
    SND_CMD_INIT_MOVIE_SOUND = 59,
    SND_CMD_CLOSE_MOVIE_SOUND = 60,
    SND_CMD_RESET_MOVIE_SOUND = 61,
    SND_CMD_START_MOVIE_SOUND = 62,
    SND_CMD_BATCH = 77, /* snd_SendCurrentBatch: more commands inside */
    SND_CMD_SET_GROUP_VOICE_RANGE = 78,
    SND_CMD_VAG_STREAM_BUFFERED = 79,
    SND_CMD_SET_REVERB = 80,
    SND_CMD_PREALLOC_REVERB = 81,
    SND_CMD_LOAD_BANK_FROM_EE = 87, /* snd_BankLoadFromEE_CB */
    SND_CMD_UPDATE_MOVIE_ADPCM = 90,
    SND_CMD_GET_MOVIE_NAX = 91
};


/*
 * 989snd.c (0x12DB68-0x12F308): 989 Studios' sound library, the EE half.
 * The path "/usr/local/989snd/ee/989snd.c" is in its messages. Name and
 * extent from the NTSC split, shifted +0x140.
 *
 * The other half runs on the IOP and makes the sound. Commands collect in a
 * batch that goes there once a frame, and the answers come back to callbacks
 * (docs/game/sound_driver.md). Offers: sound banks, sounds, volume groups,
 * reverb, streams from the disc, the sound of movies, and disc reads that
 * share the drive with the streams (snd_StreamSafeCd...).
 *
 * Users in the game: audio/sound.c, audio/music.c, audio/stream.c,
 * movie/audiodec.c, the loaders, space.c, and the pause and vendor menus.
 */

/* snd_StartSoundSystem. Ported from Lombyte's project (GPL-3.0); exact for the whole
 * 989snd object with retail ps2eeas and explicit small-data declarations.
 * The compiler output is assembled unchanged. */
struct StartSoundWork {
    volatile s32 read_active;
    u8 pad_4[12];
    volatile s32 read_error;
};
extern struct StartSoundWork sound_read_work_r __asm__("D_00137C00");
struct SifClientDataStartSound {
    u8 pad_0[36];
    void *volatile server;
};
extern u8 snd_command_buffer1[];
extern u8 snd_command_buffer2[];
extern u8 snd_batch_callbacks1[];
extern u8 snd_batch_callbacks2[];
extern u8 snd_return_buffer1[];
extern u8 snd_return_buffer2[];
extern u8 snd_sif_bind_rpc_error_string[];
extern u8 snd_989_snd_source_file[];
extern struct SifClientDataStartSound sound_command_client_r __asm__("D_0015ECC0");
extern struct SifClientDataStartSound snd_bank_load_client_r __asm__("D_0015ECE8");
extern short snd_batch_command_buffers;
extern short snd_batch_free_bytes;
extern s32 snd_batch1_free_bytes_macro MACRO_ADDR;
extern short snd_batch_callbacks;
extern short snd_batch_return_buffers;
extern short snd_bank_load_pending;
extern short snd_bank_load_callback;
extern s64 snd_bank_load_callback_data MACRO_ADDR;
extern s32 snd_bank_load_result_r __asm__("D_0015EE00") MACRO_ADDR;
extern void sceSifInitRpc(u32);
extern s32 sceSifBindRpc(struct SifClientDataStartSound *, u32, s32);
/* KEPT: libc_printf with its real type; its header gives it one argument. */
extern s32 libc_printf_v(const char *, ...) __asm__("func_00116078");
extern s32 snd_SendIOPCommandAndWait(s32, s32, void *);

/* Starts the 989snd driver: sets up the two halves of the command, return and stream buffers, connects to its two
   services on the IOP (one for commands, one that loads banks), and tells it to start. It waits until both answer, and
   hangs when a connection fails.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/audio/snd_start_sound_system.c, snd_start_sound_system. */
s32 snd_StartSoundSystem(void) {
    s32 bind_result;
    s32 command_arg;
    u8 *const command_buffer1 = snd_command_buffer2;
    u8 *const command_buffer0 = snd_command_buffer1;

    ((u8 **)&snd_batch_command_buffers)[0] = command_buffer0;
    ((u8 **)&snd_batch_command_buffers)[1] = command_buffer1;
    ((u8 **)&snd_batch_return_buffers)[0] = snd_return_buffer1;
    ((u8 **)&snd_batch_return_buffers)[1] = snd_return_buffer2;
    ((u8 **)&snd_batch_callbacks)[0] = snd_batch_callbacks1;
    ((u8 **)&snd_batch_callbacks)[1] = snd_batch_callbacks2;
    sceSifInitRpc(0);

    for (;;) {
        bind_result = sceSifBindRpc(&sound_command_client_r, 0x123456, 0);
        if (bind_result < 0) {
            libc_printf_v((const char *)snd_sif_bind_rpc_error_string, snd_989_snd_source_file, 0x73);
            for (;;) {
            }
        }
        command_arg = 10000;
        for (command_arg--; command_arg != -1; command_arg--) {
        }
        if (sound_command_client_r.server != 0) {
            break;
        }
    }

    (*(s32 *)&snd_bank_load_pending) = 0;
    (*(s32 *)&snd_bank_load_callback) = 0;
    snd_bank_load_callback_data = 0;
    snd_bank_load_result_r = 0;

    do {
        bind_result = sceSifBindRpc(&snd_bank_load_client_r, 0x123457, 0);
        if (bind_result < 0) {
            libc_printf_v((const char *)snd_sif_bind_rpc_error_string, snd_989_snd_source_file, 0x88);
            for (;;) {
            }
        }
        command_arg = 10000;
        for (command_arg--; command_arg != -1; command_arg--) {
        }
    } while (snd_bank_load_client_r.server == 0);

    *(s32 *)snd_command_buffer1 = 0;
    sound_read_work_r.read_active = 0;
    *(s32 *)snd_command_buffer2 = 0;
    sound_read_work_r.read_error = 0;
    (*(s32 *)&snd_batch_free_bytes) = 0xFFC;
    snd_batch1_free_bytes_macro = 0xFFC;
    command_arg = (s32)(u32)&sound_read_work_r.read_active;
    return snd_SendIOPCommandAndWait(SND_CMD_START_SOUND_SYSTEM, 4, &command_arg);
}

typedef void (*SndCallback)(int, long);
struct SndCommand {
    SndCallback fn;
    int pad4;
    long arg;
};
/* All SDA ($gp); read through casts like the rest of this file. */
extern short snd_current_buffer; /* the return buffer that is waited for */
extern short snd_cd_status_callback; /* called at the end of a stream-safe disc read */
extern short snd_cd_sync_pending; /* such a read is running */
extern short snd_cd_stream_end_pending;
extern short snd_return_callback_pending; /* the answer goes to snd_return_callback */
extern short snd_batch_command_buffers; /* int *count[2] */
extern short snd_batch_callbacks; /* struct SndCommand *cmd[2] */
extern short snd_batch_return_buffers; /* int *reply[2] */
extern short snd_batch_index; /* current buffer */
extern short snd_batches_held;
extern short snd_bank_load_pending; /* a bank is loading */
extern short snd_bank_load_callback; /* called when the bank is loaded */
extern short snd_return_callback; /* called with the answer of a single command */
extern short snd_return_callback_data; /* its argument (64-bit) */
/* volatile: retail's compiler keeps its 64-bit accesses out of delay
   slots, so they stay lui-based rather than going through $gp. */
extern volatile long snd_cd_callback_data_l __asm__("D_0015EDD8") MACRO_ADDR;
extern unsigned int snd_bank_load_result MACRO_ADDR;
extern int snd_iop_return_word[];
extern int snd_GotReturns(void);
extern void snd_SendCurrentBatch(void);
extern int snd_StreamSafeCdSync(int);

#define SDA_I(x) (*(int *)&(x))
#define SND_COUNT ((int **)&snd_batch_command_buffers)
#define SND_CMDS ((struct SndCommand **)&snd_batch_callbacks)
#define SND_REPLY ((int **)&snd_batch_return_buffers)

/* snd_FlushSoundCommands: moves everything on. When the answers of the last batch are there, runs its callbacks;
   finishes a load of a bank; sends the next batch unless they are held back; and looks whether a disc read has ended.
   Returns whether something is still on its way. Adapted from Lombyte's project
   (GPL-3.0) for PAL. */
int snd_FlushSoundCommands(void) {
    int i;
    int idx;
    SndCallback fn;
    long arg;

    if (SDA_I(snd_current_buffer) != 0 && snd_GotReturns() != 0) {
        if (SDA_I(snd_return_callback_pending) != 0) {
            if ((SndCallback)SDA_I(snd_return_callback) != 0) {
                ((SndCallback)SDA_I(snd_return_callback))(snd_iop_return_word[0], *(long *)&snd_return_callback_data);
            }
            SDA_I(snd_return_callback) = 0;
            SDA_I(snd_return_callback_pending) = 0;
        } else {
            idx = SDA_I(snd_batch_index) != 1;
            for (i = 0; i < *SND_COUNT[idx]; i++) {
                if (SND_CMDS[idx][i].fn != 0) {
                    SND_CMDS[idx][i].fn(SND_REPLY[idx][i + 1], SND_CMDS[idx][i].arg);
                }
            }
        }
    }
    if (SDA_I(snd_bank_load_pending) != 0) {
        flush_cache(0);
        if (snd_bank_load_result != 0xFFFFFFFF) {
            if ((SndCallback)SDA_I(snd_bank_load_callback) != 0) {
                arg = snd_cd_callback_data_l;
                fn = (SndCallback)SDA_I(snd_bank_load_callback);
                SDA_I(snd_bank_load_callback) = 0;
                snd_cd_callback_data_l = 0;
                fn(snd_bank_load_result, arg);
            }
            snd_bank_load_result = 0;
            SDA_I(snd_bank_load_pending) = 0;
        }
    }
    if (SDA_I(snd_current_buffer) == 0) {
        if (*SND_COUNT[SDA_I(snd_batch_index)] != 0 && SDA_I(snd_batches_held) == 0) {
            snd_SendCurrentBatch();
        }
    }
    if (SDA_I(snd_cd_sync_pending) != 0) {
        snd_StreamSafeCdSync(1);
        if (SDA_I(snd_cd_stream_end_pending) != 0) {
            SDA_I(snd_cd_sync_pending) = 0;
            SDA_I(snd_cd_stream_end_pending) = 0;
            if ((void (*)(int))SDA_I(snd_cd_status_callback) != 0) {
                ((void (*)(int))SDA_I(snd_cd_status_callback))(1);
            }
        }
    }
    return SDA_I(snd_current_buffer) != 0 || SDA_I(snd_bank_load_pending) != 0;
}

#undef SDA_I
#undef SND_COUNT
#undef SND_CMDS
#undef SND_REPLY

LINKER_REMNANT("asm/remnants/core_text", func_0012DFA0);

extern int sound_command_client;

extern char snd_no_return_error_string[];

extern short snd_current_buffer;
extern short snd_current_buffer_count;

/* snd_GotReturns: have the answers of the last batch arrived? True when none are awaited, or when the call is over and
 * the buffer starts and ends with -1; the mark at the end comes after snd_current_buffer_count answers. Complains when
 * the call is over without them. */
int snd_GotReturns(void) {
    int *p;

    flush_cache(0);
    if (*(int *)&snd_current_buffer == 0) {
        return 1;
    }
    if (sce_sif_check_stat_rpc(&sound_command_client) != 0) {
        return 0;
    }
    p = *(int **)&snd_current_buffer;
    if ((unsigned int)p[0] != 0xFFFFFFFFU) {
        libc_printf(snd_no_return_error_string);
        return 0;
    }
    if ((unsigned int)*(int *)((*(int *)&snd_current_buffer_count) * 4 + (char *)p + 4) != (unsigned int)p[0]) {
        libc_printf(snd_no_return_error_string);
        return 0;
    }
    *(int *)&snd_current_buffer = 0;
    return 1;
}

/* Makes BUFFER, with room for COUNT return words, the buffer the IOP writes the command returns to. */
void snd_PrepareReturnBuffer(void *buffer, int count) {
    int *p = (int *)buffer;
    *(int *)&snd_current_buffer_count = count;
    *(int *)&snd_current_buffer = (int)buffer;
    p[count + 1] = 0;
    p[0] = 0;
}

LINKER_REMNANT("asm/remnants/core_text", func_0012E058);

extern short snd_bank_load_pending;
extern short snd_cd_load_error;
extern int snd_cd_bank_load_request_a[] __asm__("D_00137C40");
extern int snd_bank_load_client;
extern char snd_bank_load_by_loc_progress_string[];
extern char snd_bank_load_by_loc_cd_busy_string[];
extern char snd_bank_load_by_loc_rpc_error_string[];
extern char snd_non_idle_error_string[];
extern int snd_FlushSoundCommands(void);

/* snd_BankLoadByLoc: loads the sound bank at SECTOR and OFFSET of the disc and waits for it. Returns the bank, or 0
   with a message when a load or a disc read is running or the call fails; only a failed call sets error 0x106. */
unsigned int snd_BankLoadByLoc(int sector, int offset) {
    *(int *)&snd_cd_load_error = 0;
    if (*(int *)&snd_bank_load_pending != 0) {
        libc_printf(snd_bank_load_by_loc_progress_string);
        return 0;
    }
    if (snd_StreamSafeCdSync(1) == 1) {
        libc_printf(snd_bank_load_by_loc_cd_busy_string);
        return 0;
    }
    snd_cd_bank_load_request_a[1] = offset;
    snd_bank_load_result = 0xFFFFFFFF;
    snd_cd_bank_load_request_a[0] = sector;
    while (sce_sif_check_stat_rpc(&snd_bank_load_client) != 0) {
        libc_printf(snd_non_idle_error_string);
        snd_FlushSoundCommands();
        flush_cache(0);
    }
    if (sif_call_rpc(&snd_bank_load_client, SND_CMD_LOAD_BANK_BY_LOC, 1, snd_cd_bank_load_request_a, 8,
                     &snd_bank_load_result, 4, 0, 0) < 0) {
        libc_printf(snd_bank_load_by_loc_rpc_error_string);
        *(int *)&snd_cd_load_error = 0x106;
        return 0;
    }
    if (snd_bank_load_result == 0xFFFFFFFF) {
        do {
            flush_cache(0);
        } while (snd_bank_load_result == 0xFFFFFFFF);
    }
    return snd_bank_load_result;
}

LINKER_REMNANT("asm/remnants/core_text", func_0012E1B8);

extern short snd_bank_load_callback;
extern long snd_bank_load_callback_data MACRO_ADDR;
extern int snd_cd_bank_load_request;
extern char snd_bank_load_from_ee_progress_string[];
extern char snd_bank_load_from_ee_cd_busy_string[];

/* snd_BankLoadFromEE_CB: loads the sound bank at BANK in EE memory; CALLBACK gets the loaded bank and DATA later, from
   snd_FlushSoundCommands. Does nothing while another load or a disc read is running. */
void snd_BankLoadFromEE_CB(int bank, int callback, long data) {
    *(int *)&snd_cd_load_error = 0;
    if (*(int *)&snd_bank_load_pending != 0) {
        libc_printf(snd_bank_load_from_ee_progress_string);
        return;
    }
    if (snd_StreamSafeCdSync(1) == 1) {
        libc_printf(snd_bank_load_from_ee_cd_busy_string);
        return;
    }
    snd_cd_bank_load_request = bank;
    snd_bank_load_result = 0xFFFFFFFF;
    *(int *)&snd_bank_load_callback = callback;
    snd_bank_load_callback_data = data;
    while (sce_sif_check_stat_rpc(&snd_bank_load_client) != 0) {
        libc_printf(snd_non_idle_error_string);
        snd_FlushSoundCommands();
        flush_cache(0);
    }
    *(int *)&snd_bank_load_pending = 1;
    sif_call_rpc(&snd_bank_load_client, SND_CMD_LOAD_BANK_FROM_EE, 1, &snd_cd_bank_load_request, 4,
                 &snd_bank_load_result, 4, 0, 0);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012E2D8);

/* Connects the sounds of the loaded banks that refer to sounds in other banks. */
void snd_ResolveBankXREFS(void) {
    snd_SendIOPCommandNoWait(SND_CMD_RESOLVE_BANK_XREFS, 0, 0, 0, 0);
}

/* Unloads sound bank BANK. */
void snd_UnloadBank(int bank) {
    int local = bank;
    snd_SendIOPCommandNoWait(SND_CMD_UNLOAD_BANK, 4, &local, 0, 0);
}

/* Sets the volume of a VOLUME_* group. */
void snd_SetMasterVolume(int group, int volume) {
    int local[2];
    local[0] = group;
    local[1] = volume;
    snd_SendIOPCommandNoWait(SND_CMD_SET_MASTER_VOLUME, 8, local, 0, 0);
}

/* Sets the playback mode (mono, stereo, ...). */
void snd_SetPlaybackMode(int mode) {
    int local = mode;
    snd_SendIOPCommandNoWait(SND_CMD_SET_PLAYBACK_MODE, 4, &local, 0, 0);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012E3B0);

/* Sets the mixer mode. The meaning of the two arguments is the one in the public PC port of Jak and Daxter
   (jak-project, sndshim.h), which uses the same library. */
void snd_set_mixer_mode(int channel_mode, int reverb_mode) {
    int local[2];
    local[0] = channel_mode;
    local[1] = reverb_mode;
    snd_SendIOPCommandNoWait(SND_CMD_SET_MIXER_MODE, 8, local, 0, 0);
}

/* Gives the sound group GROUP the voices FIRST_VOICE to LAST_VOICE. */
void snd_SetGroupVoiceRange(int group, int first_voice, int last_voice) {
    int local[3];
    local[0] = group;
    local[1] = first_voice;
    local[2] = last_voice;
    snd_SendIOPCommandNoWait(SND_CMD_SET_GROUP_VOICE_RANGE, 12, local, 0, 0);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012E438);

/* Plays sound SOUND of BANK with a volume, pan, pitch modifier and pitch bend; CALLBACK gets the handle. */
void snd_play_sound_vol_pan_pmpb(int bank, int sound, int volume, int pan, int pitch_mod, int pitch_bend, int callback,
                                 int data) {
    int local[6];
    local[0] = bank;
    local[1] = sound;
    local[2] = volume;
    local[3] = pan;
    local[4] = pitch_mod;
    local[5] = pitch_bend;
    snd_SendIOPCommandNoWait(SND_CMD_PLAY_SOUND, 24, local, callback, data);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012E490);

/* Stops the sound with HANDLE. */
void snd_stop_sound(int handle) {
    int local = handle;
    snd_SendIOPCommandNoWait(SND_CMD_STOP_SOUND, 4, &local, 0, 0);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012E4D8);

/* Stops every sound. */
void snd_StopAllSounds(void) {
    snd_SendIOPCommandNoWait(SND_CMD_STOP_ALL_SOUNDS, 0, 0, 0, 0);
}

/* Pauses every sound in GROUPS. */
void snd_PauseAllSoundsInGroup(int groups) {
    int local = groups;
    snd_SendIOPCommandNoWait(SND_CMD_PAUSE_GROUPS, 4, &local, 0, 0);
}

/* Lets every sound in GROUPS go on. */
void snd_ContinueAllSoundsInGroup(int groups) {
    int local = groups;
    snd_SendIOPCommandNoWait(SND_CMD_CONTINUE_GROUPS, 4, &local, 0, 0);
}

/* Asks whether the sound with HANDLE still plays; the answer goes to CALLBACK. */
void snd_SoundIsStillPlaying_CB(int handle, int callback, int data) {
    int local = handle;
    snd_SendIOPCommandNoWait(SND_CMD_SOUND_IS_PLAYING, 4, &local, callback, data);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012E5B8);

/* Changes what MASK says of the sound with HANDLE: volume, pan, pitch modifier, pitch bend. */
void snd_set_sound_params_cb(int handle, int mask, int volume, int pan, int pitch_mod, int pitch_bend, int callback,
                             int data) {
    int local[6];
    local[0] = handle;
    local[1] = mask;
    local[2] = volume;
    local[3] = pan;
    local[4] = pitch_mod;
    local[5] = pitch_bend;
    snd_SendIOPCommandNoWait(SND_CMD_SET_SOUND_PARAMS, 24, local, callback, data);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012E648);

extern unsigned char snd_sync_send_buffer[];
extern int snd_sync_buffer[];
extern int snd_PrepareReturnBuffer_s(int *, int) __asm__("func_0012E038");

/* snd_SendIOPCommandAndWait: sends one command by itself and waits for its answer, which it returns. A batch
   that is on its way is waited for first; commands that are still held back go later. Adapted
   from Lombyte's project (GPL-3.0) for PAL. */
int snd_SendIOPCommandAndWait(int cmd, int size, void *arg) {
    unsigned char *data = arg;
    int i;
    int result;

    for (i = 0; i < size; i++) {
        snd_sync_send_buffer[i] = data[i];
    }
    goto check;
    do {
        snd_FlushSoundCommands();
        flush_cache(0);
    check:;
    } while (*(int *)&snd_current_buffer != 0);
    snd_PrepareReturnBuffer_s(snd_sync_buffer, 1);
    while (sce_sif_check_stat_rpc(&sound_command_client) != 0) {
        libc_printf(snd_non_idle_error_string);
        snd_FlushSoundCommands();
        flush_cache(0);
    }
    if (size != 0) {
        sif_call_rpc(&sound_command_client, cmd, 1, snd_sync_send_buffer, size, snd_sync_buffer, 0xC, 0, 0);
    } else {
        sif_call_rpc(&sound_command_client, cmd, 1, 0, 0, snd_sync_buffer, 0xC, 0, 0);
    }
    while (snd_GotReturns() == 0) {
    }
    result = snd_sync_buffer[1];
    if (*((int **)&snd_batch_command_buffers)[*(int *)&snd_batch_index] != 0 && *(int *)&snd_batches_held == 0) {
        snd_SendCurrentBatch();
    }
    return result;
}

typedef struct {
    int func;
    int pad;
    long data;
} SndCb;

extern short snd_batch_index;
extern short snd_batch_command_buffers;
extern short snd_batch_free_bytes;
extern short snd_batch_callbacks;
extern char snd_send_iop_command_buffer_full_string[];
extern char snd_no_wait_continuing_string[];
extern void snd_PostMessage(void);

void func_0012E820_r(int cmd, int size, unsigned char *data, int cb, long cb_data) __asm__("func_0012E820");

/* snd_SendIOPCommandNoWait: sends a bare command at once when nothing is queued or pending; otherwise waits
   for room in the current batch, appends the command and its data, and records the callback for its reply.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/audio/rpc/snd_send_iop_command_no_wait.c,
   snd_send_iop_command_no_wait. */
void func_0012E820_r(int cmd, int size, unsigned char *data, int cb, long cb_data) {
    int need;
    int tries;
    int held;
    int i;
    int slot;
    unsigned char *p;

    held = 0;
    if (*(int *)&snd_batches_held == 0 && *(int *)&snd_current_buffer == 0 && size == 0 && cb == 0) {
        snd_PrepareReturnBuffer_s(snd_sync_buffer, 1);
        while (sce_sif_check_stat_rpc(&sound_command_client) != 0) {
            libc_printf_v(snd_non_idle_error_string);
            snd_FlushSoundCommands();
            flush_cache(0);
        }
        sif_call_rpc(&sound_command_client, cmd, 1, 0, 0, snd_sync_buffer, 0xC, 0, 0);
        return;
    }
    need = size + 4;
    tries = 0;
    if (need % 4 != 0) {
        need += 4 - need % 4;
    }
    while (*((int **)&snd_batch_command_buffers)[*(int *)&snd_batch_index] == 0x100 ||
           ((int *)&snd_batch_free_bytes)[*(int *)&snd_batch_index] < need) {
        if (*(int *)&snd_batches_held != 0) {
            *(int *)&snd_batches_held = 0;
            held = 1;
        }
        snd_FlushSoundCommands();
        if (tries == 1) {
            libc_printf_v(snd_send_iop_command_buffer_full_string, *(int *)&snd_batch_index,
                          *((int **)&snd_batch_command_buffers)[*(int *)&snd_batch_index]);
        }
        tries++;
    }
    if (tries != 0) {
        libc_printf_v(snd_no_wait_continuing_string, tries);
    }
    if (held != 0) {
        *(int *)&snd_batches_held = 1;
    }
    p = (unsigned char *)((int **)&snd_batch_command_buffers)[*(int *)&snd_batch_index] -
        (((int *)&snd_batch_free_bytes)[*(int *)&snd_batch_index] - 0x1000);
    *(short *)p = cmd;
    p += 2;
    *(short *)p = size;
    p += 2;
    for (i = 0; i < size; i++) {
        p[i] = data[i];
    }
    ((int *)&snd_batch_free_bytes)[*(int *)&snd_batch_index] -= need;
    slot = *(int *)&snd_batch_index;
    ((SndCb **)&snd_batch_callbacks)[slot][*((int **)&snd_batch_command_buffers)[slot]].func = cb;
    ((SndCb **)&snd_batch_callbacks)[slot][*((int **)&snd_batch_command_buffers)[slot]].data = cb_data;
    snd_PostMessage();
}


/* Counts one more message in the current batch and sends the batches. */
void snd_PostMessage(void) {
    int idx = *(int *)&snd_batch_index;
    int **base = (int **)&snd_batch_command_buffers;
    int *msg = base[idx];

    *msg = *msg + 1;
    snd_FlushSoundCommands();
}

extern s32 snd_batch_index_sb SDATA(D_0015EDC0);
extern s32 *snd_batch_command_buffers_sb[2] SDATA(D_0015EDA0);
extern s32 snd_batch_free_bytes_sb[2] SDATA(D_0015EDA8);
extern void *snd_batch_return_buffers_sb[2] SDATA(D_0015EDB8);
extern u8 sound_command_client_sb[] __asm__("D_0015ECC0");
extern char snd_non_idle_error_string_sb[] __asm__("D_00153E20");
extern void snd_PrepareReturnBuffer_sb(void *, s32, s32 *) __asm__("func_0012E038");
extern s32 sce_sif_check_stat_rpc(void *);
extern s32 libc_printf_sb(const char *, ...) __asm__("func_00116078");

extern s32 sif_call_rpc_sb(void *, u32, u32, void *, s32, void *, s32, void (*)(void *),
                           void *) __asm__("func_0011B4C8");

/* snd_SendCurrentBatch: sends the current batch once the IOP is free, with the buffer for its answers, and
   goes on with the other, empty batch.
   Adapted from Lombyte's project (GPL-3.0): src/audio/rpc/snd_send_current_batch.c, snd_send_current_batch. */
void snd_SendCurrentBatch(void) {
    s32 next;

    snd_PrepareReturnBuffer_sb(snd_batch_return_buffers_sb[snd_batch_index_sb],
                               *snd_batch_command_buffers_sb[snd_batch_index_sb],
                               snd_batch_command_buffers_sb[snd_batch_index_sb]);
    while (sce_sif_check_stat_rpc(sound_command_client_sb) != 0) {
        libc_printf_sb(snd_non_idle_error_string_sb);
        flush_cache(0);
    }
    sif_call_rpc_sb(sound_command_client_sb, SND_CMD_BATCH, 1, snd_batch_command_buffers_sb[snd_batch_index_sb],
                    0x1000 - snd_batch_free_bytes_sb[snd_batch_index_sb],
                    snd_batch_return_buffers_sb[snd_batch_index_sb],
                    (*snd_batch_command_buffers_sb[snd_batch_index_sb] << 2) + 8, 0, 0);
    next = snd_batch_index_sb != 1;
    snd_batch_index_sb = next;
    *snd_batch_command_buffers_sb[next] = 0;
    snd_batch_free_bytes_sb[next] = 0xFFC;
}


/* Holds the command batches back until snd_release_command_batches. The game does this at the end of each sound
   update, so the commands of a frame go together. */
void snd_hold_command_batches(void) {
    *(int *)&snd_batches_held = 1;
}

/* Lets the command batches go and sends them. */
void snd_release_command_batches(void) {
    *(int *)&snd_batches_held = 0;
    snd_FlushSoundCommands();
}

extern short snd_cd_stream_active;

extern int snd_StreamSafeCdSync(
    int); /* sceCdSync that also knows about reads the IOP stream code does for us: MODE 1 does not wait. */
extern int snd_SendIOPCommandAndWait(int, int, void *); /* snd_SendIOPCommandAndWait */

/* snd_InitVAGStreamingEx: starts the streaming part of the IOP code with STREAMS streams of BUFFER_SIZE bytes each.
 * From then on the disc belongs to that code. Waits first for everything that is on its way. Returns the answer, 0 also
 * when streaming is on already. The game passes MODE 0 and FLAGS 1. */
int snd_InitVAGStreamingEx(int streams, int buffer_size, int mode, int flags) {
    int hdr[4];
    int r;

    if (*(int *)&snd_cd_stream_active == 1) {
        return 0;
    }
    if (*(int *)&snd_bank_load_pending != 0) {
        while (snd_FlushSoundCommands() != 0) {
        }
    }
    snd_StreamSafeCdSync(0);
    hdr[0] = streams;
    hdr[1] = buffer_size;
    hdr[2] = mode;
    hdr[3] = flags;
    r = snd_SendIOPCommandAndWait(SND_CMD_INIT_VAG_STREAMING, 16, hdr);
    *(int *)&snd_cd_stream_active = r;
    return r;
}

/* Stops every VAG stream. */
void snd_StopAllStreams(void) {
    snd_SendIOPCommandNoWait(SND_CMD_STOP_ALL_STREAMS, 0, 0, 0, 0);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012ED40);

extern int snd_SendIOPCommandNoWait_l(int, int, void *, int, long) __asm__("func_0012E820");

/* Plays a VAG stream: seven words, the third and fourth each packing two 16-bit
   values; the last two arguments are passed through. AFTER_STREAM is the stream that
   plays now and that this one follows, 0 for none; unk_1, unk_2, unk_3 and unk_5 are 0 in all calls. */
void snd_PlayVAGStreamByLocEx_CB(int stream, int unk_1, int unk_2, int unk_3, int volume, int unk_5, int group,
                                 int after_stream, int flags, int callback, long data) {
    int local[7];
    local[0] = stream;
    local[1] = unk_1;
    local[2] = (volume << 16) | (unk_2 & 0xFFFF);
    local[3] = (unk_5 << 16) | (unk_3 & 0xFFFF);
    local[4] = group;
    local[5] = after_stream;
    local[6] = flags;
    snd_SendIOPCommandNoWait_l(SND_CMD_PLAY_VAG_STREAM, 28, local, callback, data);
}

/* Pauses VAG stream STREAM. */
void snd_PauseVAGStream(int stream) {
    int local = stream;
    snd_SendIOPCommandNoWait(SND_CMD_PAUSE_VAG_STREAM, 4, &local, 0, 0);
}

/* Lets VAG stream STREAM go on. */
void snd_ContinueVAGStream(int stream) {
    int local = stream;
    snd_SendIOPCommandNoWait(SND_CMD_CONTINUE_VAG_STREAM, 4, &local, 0, 0);
}

/* Asks how much of VAG stream STREAM is left; the answer goes to CALLBACK. */
void snd_GetVAGStreamTimeRemaining_CB(int stream, int callback, int data) {
    int local = stream;
    snd_SendIOPCommandNoWait(SND_CMD_VAG_STREAM_TIME_LEFT, 4, &local, callback, data);
}

/* Asks whether VAG stream STREAM is buffered; the answer goes to CALLBACK. */
void snd_IsVAGStreamBuffered_CB(int stream, int callback, int data) {
    int local = stream;
    snd_SendIOPCommandNoWait(SND_CMD_VAG_STREAM_BUFFERED, 4, &local, callback, data);
}

extern int snd_SendIOPCommandAndWait(int, int, void *);

/* Asks the IOP's stream code whether the disc is free (assumed: BLOCK says whether to wait). */
void snd_StreamSafeCheckCDIdle(int block) {
    int local = block;
    snd_SendIOPCommandAndWait(SND_CMD_CHECK_CD_IDLE, 4, &local);
}

extern short snd_cd_sync_pending;

extern CdSafeState sound_read_work;

extern int sce_cd_read_v(int, int, int, void *) __asm__("func_00121750");

/* Reads COUNT sectors from SECTOR into BUFFER; through the IOP's stream code when it owns the disc. Returns 0 when it
   cannot start. MODE is that of sceCdRead. */
int snd_StreamSafeCdRead(int sector, int count, int buffer, void *mode) {
    int local[3];

    if (*(int *)&snd_cd_stream_active == 0) {
        return sce_cd_read_v(sector, count, buffer, mode);
    }

    if (snd_StreamSafeCdSync(1) == 1) {
        return 0;
    }

    local[0] = sector;
    sound_read_work.count = 1;
    sound_read_work.error = 0;
    local[1] = count;
    local[2] = buffer;
    snd_SendIOPCommandNoWait(SND_CMD_CD_READ, 12, local, 0, 0);
    *(int *)&snd_cd_sync_pending = 1;
    *(int *)&snd_cd_stream_end_pending = 0;
    return 1;
}

/* sceCdSync that also knows about reads the IOP stream code does for us: MODE 1 does not wait. */
int snd_StreamSafeCdSync(int mode) {
    if (*(int *)&snd_cd_stream_active == 0) {
        return sce_cd_sync(mode);
    }

    flush_cache(0);
    *(int *)&snd_cd_stream_end_pending = sound_read_work.count == 0;
    if (*(int *)&snd_cd_stream_end_pending == 1) {
        return 0;
    }

    if (mode == 1) {
        return 1;
    }

    while (*(int *)&snd_cd_stream_end_pending == 0) {
        snd_FlushSoundCommands();
        flush_cache(0);
        *(int *)&snd_cd_stream_end_pending = sound_read_work.count == 0;
    }

    return 0;
}

/* sceCdBreak, through the IOP stream code when it owns the CD. */
int snd_StreamSafeCdBreak(void) {
    if (*(int *)&snd_cd_stream_active == 0) {
        return sce_cd_break();
    }
    snd_SendIOPCommandNoWait(SND_CMD_CD_BREAK, 0, 0, 0, 0);
    return 1;
}

/* snd_StreamSafeCdGetError: the error of the last read: the one the stream code gave when it owns the disc, else
 * sceCdGetError. */
int snd_StreamSafeCdGetError(void) {
    if (*(int *)&snd_cd_stream_active == 0) {
        return sce_cd_get_error();
    }
    return sound_read_work.error;
}

extern short snd_cd_status_callback;
extern int sce_cd_callback_v(void) __asm__("func_00120978");

/* Sets the function that is called at the end of a read and returns the old one. While the stream code owns the disc it
   is kept here, and snd_FlushSoundCommands calls it; else sceCdCallback gets it, in the register it came in. */
int snd_StreamSafeCdCallback(int callback) {
    int old;

    if (*(int *)&snd_cd_stream_active == 0) {
        return sce_cd_callback_v();
    }
    old = *(int *)&snd_cd_status_callback;
    *(int *)&snd_cd_status_callback = callback;
    return old;
}

LINKER_REMNANT("asm/remnants/core_text", func_0012F098);

/* Sets the reverb of CORE: type, depth, delay and feedback. */
void snd_set_reverb_ex(int core, int type, int depth, int delay, int feedback) {
    int local[5];
    local[0] = core;
    local[1] = type;
    local[2] = depth;
    local[3] = delay;
    local[4] = feedback;
    snd_SendIOPCommandNoWait(SND_CMD_SET_REVERB, 20, local, 0, 0);
}

/* Reserves SPU memory for reverb TYPE on CORE (assumed). */
void snd_PreAllocReverbWorkArea(int core, int type) {
    int local[2];
    local[0] = core;
    local[1] = type;
    snd_SendIOPCommandNoWait(SND_CMD_PREALLOC_REVERB, 8, local, 0, 0);
}

/* Turns on automatic reverb on CORE (assumed: depth, delay, channels). */
void snd_AutoReverb(int core, int depth, int delay, int channels) {
    int local[4];
    local[0] = core;
    local[1] = depth;
    local[2] = delay;
    local[3] = channels;
    snd_SendIOPCommandNoWait(SND_CMD_AUTO_REVERB, 16, local, 0, 0);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012F160);

/* Sets up the movie sound; returns what the IOP answers (the IOP buffer). */
int snd_init_movie_sound(int block_size, int iop_size, int block_size_2, int unk_3, int unk_4, int unk_5) {
    int local[6];
    local[0] = block_size;
    local[1] = iop_size;
    local[2] = block_size_2;
    local[3] = unk_3;
    local[4] = unk_4;
    local[5] = unk_5;
    return snd_SendIOPCommandAndWait(SND_CMD_INIT_MOVIE_SOUND, 24, local);
}

/* Resets the movie sound. */
void snd_ResetMovieSound(void) {
    snd_SendIOPCommandAndWait(SND_CMD_RESET_MOVIE_SOUND, 0, 0);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012F210);

/* Closes the movie sound; returns what the IOP answers. */
int snd_close_movie_sound(void) {
    return snd_SendIOPCommandAndWait(SND_CMD_CLOSE_MOVIE_SOUND, 0, 0);
}

/* Starts the sound of a movie from IOP_DATA, SIZE bytes, at RATE with CHANNELS. */
void snd_StartMovieSound(int iop_data, int size, int unk_2, int rate, int channels) {
    int local[5];
    local[0] = iop_data;
    local[1] = size;
    local[2] = unk_2;
    local[3] = rate;
    local[4] = channels;
    snd_SendIOPCommandAndWait(SND_CMD_START_MOVIE_SOUND, 20, local);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012F280);

/* Tells the IOP about SIZE new bytes of movie sound at PLACE; returns what the IOP answers. */
int snd_UpdateMovieADPCM(int size, int place) {
    int local[2];
    local[0] = size;
    local[1] = place;
    return snd_SendIOPCommandAndWait(SND_CMD_UPDATE_MOVIE_ADPCM, 8, local);
}

/* Asks the IOP where the movie sound is playing: NAX is the SPU's register for a voice's next address. */
void snd_GetMovieNAX(void) {
    snd_SendIOPCommandAndWait(SND_CMD_GET_MOVIE_NAX, 0, 0);
}

/* The pitch change for a doppler SPEED: SPEED * 1524 / 741. 1524 is 12 semitones of 127 steps, an octave (assumed). */
int snd_GetDopplerPitchMod(int speed) {
    return (speed * 1524) / 741;
}
