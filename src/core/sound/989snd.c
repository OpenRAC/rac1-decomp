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
    SND_CMD_SET_GROUP_VOICE_RANGE = 78,
    SND_CMD_VAG_STREAM_BUFFERED = 79,
    SND_CMD_SET_REVERB = 80,
    SND_CMD_PREALLOC_REVERB = 81,
    SND_CMD_UPDATE_MOVIE_ADPCM = 90,
    SND_CMD_GET_MOVIE_NAX = 91
};


/*
 * 989snd.c (0x12DB68-0x12F308): 989 Studios' sound library. The
 * "/usr/local/989snd/ee/989snd.c" path string is used from 0x12DBE0 on.
 * Name and extent from the NTSC split, shifted +0x140.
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
extern u8 snd_stream_buffer1[];
extern u8 snd_stream_buffer2[];
extern u8 snd_return_buffer1[];
extern u8 snd_return_buffer2[];
extern u8 snd_sif_bind_rpc_error_string[];
extern u8 snd_989_snd_source_file[];
extern struct SifClientDataStartSound sound_command_client_r __asm__("D_0015ECC0");
extern struct SifClientDataStartSound sound_stream_client_r __asm__("D_0015ECE8");
extern short snd_batch_command_buffers;
extern short snd_batch_free_bytes;
extern s32 snd_batch1_free_bytes_macro MACRO_ADDR;
extern short snd_stream_buffers;
extern short snd_batch_return_buffers;
extern short snd_cd_callback_pending;
extern short snd_cd_callback_fn;
extern s64 snd_cd_callback_data MACRO_ADDR;
extern s32 snd_cd_callback_arg_r __asm__("D_0015EE00") MACRO_ADDR;
extern void sceSifInitRpc(u32);
extern s32 sceSifBindRpc(struct SifClientDataStartSound *, u32, s32);
extern s32 func_00116078_2DB68(const char *, ...) __asm__("func_00116078");
extern s32 snd_SendIOPCommandAndWait(s32, s32, void *);

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/textbin/audio/snd_start_sound_system.c, snd_start_sound_system. */
s32 snd_StartSoundSystem(void) {
    s32 bind_result;
    s32 command_arg;
    u8 *const command_buffer1 = snd_command_buffer2;
    u8 *const command_buffer0 = snd_command_buffer1;

    ((u8 **)&snd_batch_command_buffers)[0] = command_buffer0;
    ((u8 **)&snd_batch_command_buffers)[1] = command_buffer1;
    ((u8 **)&snd_batch_return_buffers)[0] = snd_return_buffer1;
    ((u8 **)&snd_batch_return_buffers)[1] = snd_return_buffer2;
    ((u8 **)&snd_stream_buffers)[0] = snd_stream_buffer1;
    ((u8 **)&snd_stream_buffers)[1] = snd_stream_buffer2;
    sceSifInitRpc(0);

    for (;;) {
        bind_result = sceSifBindRpc(&sound_command_client_r, 0x123456, 0);
        if (bind_result < 0) {
            func_00116078_2DB68((const char *)snd_sif_bind_rpc_error_string, snd_989_snd_source_file, 0x73);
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

    (*(s32 *)&snd_cd_callback_pending) = 0;
    (*(s32 *)&snd_cd_callback_fn) = 0;
    snd_cd_callback_data = 0;
    snd_cd_callback_arg_r = 0;

    do {
        bind_result = sceSifBindRpc(&sound_stream_client_r, 0x123457, 0);
        if (bind_result < 0) {
            func_00116078_2DB68((const char *)snd_sif_bind_rpc_error_string, snd_989_snd_source_file, 0x88);
            for (;;) {
            }
        }
        command_arg = 10000;
        for (command_arg--; command_arg != -1; command_arg--) {
        }
    } while (sound_stream_client_r.server == 0);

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
extern short snd_current_buffer; /* pending RPC record */
extern short snd_cd_status_callback; /* stop callback */
extern short snd_cd_sync_pending; /* stop requested */
extern short snd_cd_stream_end_pending;
extern short snd_return_callback_pending; /* abort */
extern short snd_batch_command_buffers; /* int *count[2] */
extern short snd_stream_buffers; /* struct SndCommand *cmd[2] */
extern short snd_batch_return_buffers; /* int *reply[2] */
extern short snd_batch_index; /* current buffer */
extern short snd_batches_held;
extern short snd_cd_callback_pending; /* CD read pending */
extern short snd_cd_callback_fn; /* CD read callback */
extern short snd_return_callback; /* abort callback */
extern short snd_return_callback_data; /* its argument (64-bit) */
/* volatile: retail's compiler keeps its 64-bit accesses out of delay
   slots, so they stay lui-based rather than going through $gp. */
extern volatile long snd_cd_callback_data_l __asm__("D_0015EDD8") MACRO_ADDR;
extern unsigned int snd_cd_callback_arg MACRO_ADDR;
extern int snd_iop_return_word[];
extern int snd_GotReturns(void);
extern void snd_SendCurrentBatch(void);
extern int snd_StreamSafeCdSync(int);

#define SDA_I(x) (*(int *)&(x))
#define SND_COUNT ((int **)&D_0015EDA0)
#define SND_CMDS ((struct SndCommand **)&D_0015EDB0)
#define SND_REPLY ((int **)&D_0015EDB8)

/* snd_FlushSoundCommands: once the pending RPC completes, run the
   callbacks queued with the other command buffer (or the abort callback);
   finish a CD read (FlushCache, then its callback with the reply word);
   send the next batch when idle; and poll a stop request. Returns
   whether an RPC or a CD read is still in flight. Adapted from Lombyte's project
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
    if (SDA_I(snd_cd_callback_pending) != 0) {
        flush_cache(0);
        if (snd_cd_callback_arg != 0xFFFFFFFF) {
            if ((SndCallback)SDA_I(snd_cd_callback_fn) != 0) {
                arg = snd_cd_callback_data_l;
                fn = (SndCallback)SDA_I(snd_cd_callback_fn);
                SDA_I(snd_cd_callback_fn) = 0;
                snd_cd_callback_data_l = 0;
                fn(snd_cd_callback_arg, arg);
            }
            snd_cd_callback_arg = 0;
            SDA_I(snd_cd_callback_pending) = 0;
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
    return SDA_I(snd_current_buffer) != 0 || SDA_I(snd_cd_callback_pending) != 0;
}

#undef SDA_I
#undef SND_COUNT
#undef SND_CMDS
#undef SND_REPLY

LINKER_REMNANT("asm/remnants/core_text", func_0012DFA0);

extern int sound_command_client;

extern char snd_no_return_error_string[];

extern short snd_current_buffer;
extern short snd_current_buffer_index;

/* snd_GotReturns: true once the pending IOP reply record's sentinel word
 * and its per-slot echo both read back -1, after taking the returns
 * semaphore (sound_command_client). snd_current_buffer is a pointer to that record, not a
 * plain flag; snd_current_buffer_index is the slot index within it. The slot address
 * is left as one inlined expression (no separate idx/slot locals) --
 * that is what gets retail's addu operand order and epilogue merge. */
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
        func_00116078(snd_no_return_error_string);
        return 0;
    }
    if ((unsigned int)*(int *)((*(int *)&snd_current_buffer_index) * 4 + (char *)p + 4) != (unsigned int)p[0]) {
        func_00116078(snd_no_return_error_string);
        return 0;
    }
    *(int *)&snd_current_buffer = 0;
    return 1;
}

/* Makes BUFFER, with room for COUNT return words, the buffer the IOP writes the command returns to. */
void snd_PrepareReturnBuffer(void *buffer, int count) {
    int *p = (int *)buffer;
    *(int *)&snd_current_buffer_index = count;
    *(int *)&snd_current_buffer = (int)buffer;
    p[count + 1] = 0;
    p[0] = 0;
}

LINKER_REMNANT("asm/remnants/core_text", func_0012E058);

extern short snd_cd_callback_pending;
extern short snd_cd_load_error;
extern int snd_cd_bank_load_request_a[] __asm__("D_00137C40");
extern int sound_stream_client;
extern char snd_bank_load_by_loc_progress_string[];
extern char snd_bank_load_by_loc_cd_busy_string[];
extern char snd_bank_load_by_loc_rpc_error_string[];
extern char snd_non_idle_error_string[];
extern int snd_FlushSoundCommands(void);

/* IOP command 3 with two words, waiting for the reply word in
   snd_cd_callback_arg; 0 (and a message) when a stream is pending, the CD is
   busy or the RPC fails (error 0x106 in snd_cd_load_error). */
unsigned int snd_BankLoadByLoc(int sector, int offset) {
    *(int *)&snd_cd_load_error = 0;
    if (*(int *)&snd_cd_callback_pending != 0) {
        func_00116078(snd_bank_load_by_loc_progress_string);
        return 0;
    }
    if (snd_StreamSafeCdSync(1) == 1) {
        func_00116078(snd_bank_load_by_loc_cd_busy_string);
        return 0;
    }
    snd_cd_bank_load_request_a[1] = offset;
    snd_cd_callback_arg = 0xFFFFFFFF;
    snd_cd_bank_load_request_a[0] = sector;
    while (sce_sif_check_stat_rpc(&sound_stream_client) != 0) {
        func_00116078(snd_non_idle_error_string);
        snd_FlushSoundCommands();
        flush_cache(0);
    }
    if (sif_call_rpc(&sound_stream_client, 3, 1, snd_cd_bank_load_request_a, 8, &snd_cd_callback_arg, 4, 0, 0) < 0) {
        func_00116078(snd_bank_load_by_loc_rpc_error_string);
        *(int *)&snd_cd_load_error = 0x106;
        return 0;
    }
    if (snd_cd_callback_arg == 0xFFFFFFFF) {
        do {
            flush_cache(0);
        } while (snd_cd_callback_arg == 0xFFFFFFFF);
    }
    return snd_cd_callback_arg;
}

LINKER_REMNANT("asm/remnants/core_text", func_0012E1B8);

extern short snd_cd_callback_fn;
extern long snd_cd_callback_data MACRO_ADDR;
extern int snd_cd_bank_load_request;
extern char snd_bank_load_from_ee_progress_string[];
extern char snd_bank_load_from_ee_cd_busy_string[];

/* Start an IOP stream (command 0x57) for arg0, unless one is already
   pending (snd_cd_callback_pending) or the CD is busy (snd_StreamSafeCdSync); the reply word
   lands in snd_cd_callback_arg. */
void snd_BankLoadFromEE_CB(int bank, int callback, long data) {
    *(int *)&snd_cd_load_error = 0;
    if (*(int *)&snd_cd_callback_pending != 0) {
        func_00116078(snd_bank_load_from_ee_progress_string);
        return;
    }
    if (snd_StreamSafeCdSync(1) == 1) {
        func_00116078(snd_bank_load_from_ee_cd_busy_string);
        return;
    }
    snd_cd_bank_load_request = bank;
    snd_cd_callback_arg = 0xFFFFFFFF;
    *(int *)&snd_cd_callback_fn = callback;
    snd_cd_callback_data = data;
    while (sce_sif_check_stat_rpc(&sound_stream_client) != 0) {
        func_00116078(snd_non_idle_error_string);
        snd_FlushSoundCommands();
        flush_cache(0);
    }
    *(int *)&snd_cd_callback_pending = 1;
    sif_call_rpc(&sound_stream_client, 0x57, 1, &snd_cd_bank_load_request, 4, &snd_cd_callback_arg, 4, 0, 0);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012E2D8);

/* Command 8 with no data. */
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

/* Sets the mixer mode (assumed: channel mode and reverb mode). */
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

/* snd_SendIOPCommandAndWait: copy the command data into the send buffer,
   flush pending commands, wait for the RPC server, call command cmd and
   wait for its reply; the reply's second word is the result. Adapted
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
        func_00116078(snd_non_idle_error_string);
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
extern short snd_stream_buffers;
extern char snd_send_iop_command_buffer_full_string[];
extern char snd_no_wait_continuing_string[];
extern void snd_PostMessage(void);
extern int func_00116078_p(const char *, ...) __asm__("func_00116078");

void func_0012E820_r(int cmd, int size, unsigned char *data, int cb, long cb_data) __asm__("func_0012E820");

/* snd_SendIOPCommandNoWait: sends a bare command at once when nothing is queued or pending; otherwise waits
   for room in the current batch, appends the command and its data, and records the callback for its reply.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/audio/rpc/snd_send_iop_command_no_wait.c, snd_send_iop_command_no_wait. */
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
            func_00116078_p(snd_non_idle_error_string);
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
            func_00116078_p(snd_send_iop_command_buffer_full_string, *(int *)&snd_batch_index,
                            *((int **)&snd_batch_command_buffers)[*(int *)&snd_batch_index]);
        }
        tries++;
    }
    if (tries != 0) {
        func_00116078_p(snd_no_wait_continuing_string, tries);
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
    ((SndCb **)&snd_stream_buffers)[slot][*((int **)&snd_batch_command_buffers)[slot]].func = cb;
    ((SndCb **)&snd_stream_buffers)[slot][*((int **)&snd_batch_command_buffers)[slot]].data = cb_data;
    snd_PostMessage();
}

/* gp-relative, no retail symbol: gp 0x166D00 - 0x7F40 = 0x15EDC0
   (message-queue index) and gp 0x166D00 - 0x7F60 = 0x15EDA0 (array of
   pointers to the per-queue message-count int). */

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
extern void StoreObjectIndex_sb(void *, s32, s32 *) __asm__("func_0012E038");
extern s32 sce_sif_check_stat_rpc(void *);
extern s32 printf_sb(const char *, ...) __asm__("func_00116078");

extern s32 sceSifCallRpc_sb(void *, u32, u32, void *, s32, void *, s32, void (*)(void *),
                            void *) __asm__("func_0011B4C8");

/* snd_SendCurrentBatch: store the reply size into the current batch,
   wait until the sound RPC client is idle (complaining and flushing the
   cache while it is not), send the batch (command 0x4D) with its return
   buffer, then flip to the other batch and reset it.
   Adapted from Lombyte's project (GPL-3.0): src/audio/rpc/snd_send_current_batch.c, snd_send_current_batch. */
void snd_SendCurrentBatch(void) {
    s32 next;

    StoreObjectIndex_sb(snd_batch_return_buffers_sb[snd_batch_index_sb],
                        *snd_batch_command_buffers_sb[snd_batch_index_sb],
                        snd_batch_command_buffers_sb[snd_batch_index_sb]);
    while (sce_sif_check_stat_rpc(sound_command_client_sb) != 0) {
        printf_sb(snd_non_idle_error_string_sb);
        flush_cache(0);
    }
    sceSifCallRpc_sb(sound_command_client_sb, 0x4D, 1, snd_batch_command_buffers_sb[snd_batch_index_sb],
                     0x1000 - snd_batch_free_bytes_sb[snd_batch_index_sb],
                     snd_batch_return_buffers_sb[snd_batch_index_sb],
                     (*snd_batch_command_buffers_sb[snd_batch_index_sb] << 2) + 8, 0, 0);
    next = snd_batch_index_sb != 1;
    snd_batch_index_sb = next;
    *snd_batch_command_buffers_sb[next] = 0;
    snd_batch_free_bytes_sb[next] = 0xFFC;
}

/* gp-relative: declared small so -G2 places it in the small-data area,
   accessed as the word it really is. gp 0x166D00 - 0x7F3C = 0x15EDC4. */

/* Holds the command batches back: snd_FlushSoundCommands does not send them. */
void snd_reenable_command_flush(void) {
    *(int *)&snd_batches_held = 1;
}

/*
 * Close, not exact (2/32), same size. Retail saves/restores $ra with
 * sq/lq here; v1.36 (correctly for core_text overall) emits sd/ld, so
 * the two spill instructions differ and nothing else does. This is one
 * of the ~14 core_text functions on the sq side of that split -- the
 * still-open half of the sq/lq question, not a source-shape problem.
 */
/* Lets the command batches go and sends them. */
void snd_reset_state_and_flush_commands(void) {
    *(int *)&snd_batches_held = 0;
    snd_FlushSoundCommands();
}

/* gp-relative, no retail symbol: gp 0x166D00 - 0x7F74 = 0x15ED8C
   (streaming-enabled flag, same as snd_StreamSafeCdGetError/snd_StreamSafeCdCallback's) and
   gp 0x166D00 - 0x7F38 = 0x15EDC8 (drain-commands-first flag). */
extern short snd_cd_stream_active;

extern int snd_StreamSafeCdSync(
    int); /* sceCdSync that also knows about reads the IOP stream code does for us: MODE 1 does not wait. */
extern int snd_SendIOPCommandAndWait(int, int, void *); /* snd_SendIOPCommandAndWait */

/* snd_InitVAGStreamingEx: no-op (returns 0) if VAG streaming is already
 * enabled; otherwise drains any pending sound commands, syncs the CD
 * stream, and sends the "init streaming" IOP command with the four
 * arguments packed into a header, storing (and returning) its result as
 * the streaming-enabled flag. */
int snd_InitVAGStreamingEx(int streams, int buffer_size, int mode, int flags) {
    int hdr[4];
    int r;

    if (*(int *)&snd_cd_stream_active == 1) {
        return 0;
    }
    if (*(int *)&snd_cd_callback_pending != 0) {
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

/* Plays a VAG stream: seven words, the middle two each packing two 16-bit
   values; the last two arguments are passed through. */
void snd_PlayVAGStreamByLocEx_CB(int stream, int unk_1, int unk_2, int unk_3, int volume, int unk_5, int group,
                                 int unk_7, int flags, int callback, long data) {
    int local[7];
    local[0] = stream;
    local[1] = unk_1;
    local[2] = (volume << 16) | (unk_2 & 0xFFFF);
    local[3] = (unk_5 << 16) | (unk_3 & 0xFFFF);
    local[4] = group;
    local[5] = unk_7;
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

/* Waits until the IOP stream code is done with the CD (assumed: BLOCK says whether to wait). */
void snd_StreamSafeCheckCDIdle(int block) {
    int local = block;
    snd_SendIOPCommandAndWait(SND_CMD_CHECK_CD_IDLE, 4, &local);
}

/* gp-relative, no retail symbol: gp 0x166D00 - 0x7F74 = 0x15ED8C
   (streaming-enabled flag, see snd_StreamSafeCdGetError/snd_StreamSafeCdCallback). */
extern short snd_cd_sync_pending;

extern CdSafeState sound_read_work;

extern int sce_cd_read_v(int, int, int) __asm__("func_00121750");

/* Reads COUNT sectors from SECTOR into BUFFER; through the IOP stream code when it owns the CD. */
int snd_StreamSafeCdRead(int sector, int count, int buffer) {
    int local[3];

    if (*(int *)&snd_cd_stream_active == 0) {
        return sce_cd_read_v(sector, count, buffer);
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
        return sce_cd_sync_s(mode);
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

/* snd_StreamSafeCdGetError: returns the last CD error while VAG streaming
 * owns the drive (the cached value at sound_read_work.error), otherwise defers
 * to sceCdGetError. The field access (not a byte-offset cast) plus
 * volatile is what makes retail's separate lui+addiu base and its
 * duplicated epilogue restore come out of this compiler. */
int snd_StreamSafeCdGetError(void) {
    if (*(int *)&snd_cd_stream_active == 0) {
        return sce_cd_get_error();
    }
    return sound_read_work.error;
}

/* gp-relative, no retail symbol: gp 0x166D00 - 0x7F74 = 0x15ED8C
   (streaming-enabled flag, same as snd_StreamSafeCdGetError's) and
   gp 0x166D00 - 0x7F70 = 0x15ED90 (cached callback value). */
extern short snd_cd_status_callback;
extern int sce_cd_callback_v(void) __asm__("func_00120978");

/* Sets the CD callback and returns the old one; while streaming, it is only kept here. */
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

/* Reserves the reverb work area of CORE for reverb TYPE (assumed). */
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

/* Asks the IOP for the movie sound's NAX (assumed: next address). */
void snd_GetMovieNAX(void) {
    snd_SendIOPCommandAndWait(SND_CMD_GET_MOVIE_NAX, 0, 0);
}

/* The pitch change for a doppler SPEED: SPEED * 1524 / 741. */
int snd_GetDopplerPitchMod(int speed) {
    return (speed * 1524) / 741;
}
