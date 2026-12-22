/*
 * Plays a film: makes the rings and the decoders, and moves the data from one to the next until the film ends or is
 * skipped. See docs/game/movie.md.
 */
#include "common.h"
#include "structs/pad.h"
#include "callees.h"
#include "structs/misc.h"
#include "structs/dma_regs.h"
#include "structs/movie.h"
#include "structs/voice.h"
#include "game/movie/movie.h"
#include "game/system/pad.h"
#include "asm_functions/executable.h"
#include "game/system/stub.h"
#include "core/sound/989snd.h"
#include "core/gs/put_draw_env.h"
#include "core/cdvd/callbacks.h"
#include "game/movie/videodec.h"
#include "game/movie/audiodec.h"
#include "game/movie/readbuf.h"
#include "game/movie/vobuf.h"
#include "game/movie/strfile.h"
#include "game/movie/disp.h"

extern int decoder_buffer_address MACRO_ADDR;
extern int movie_play_step MACRO_ADDR;
extern int movie_frame_count_gp SDATA(D_00161318);
extern MovieState *decoder_state MACRO_ADDR;
extern MovieState *decoder_state_gp SDATA(D_0016130C);

extern int initAll(int, int, int);
extern int read_mpeg(VideoDec *, ReadBuf *, StrFile *);
extern void termAll(void);
/* Plays a movie: `buffer` is for the unpacked pictures and what makes and sends them (MOVIE_PACKETS and on), `state`
   for everything else (MovieState). `language` says which sound.
   movie_play_step says how far it came, for when it hangs (assumed: nothing here reads it).
   KEPT: both names of the state. */
int play_mpeg_movie(int sector, int size, int buffer, char *state, int language) {
    decoder_buffer_address = buffer;
    decoder_state = (MovieState *)state;
    movie_play_step = 0;
    movie_frame_count_gp = 0;
    change_thread_priority(get_thread_id(), 1);
    movie_play_step = 1;
    if (initAll(sector, size, language)) {
        MovieState *movie = decoder_state_gp;
        movie_play_step = 2;
        read_mpeg(&movie->video, &movie->read, &movie->file);
    }
    termAll();
    decoder_buffer_address = 0;
    decoder_state = 0;
    return 0;
}

extern int movie_frame_count MACRO_ADDR;
extern int decode_mode MACRO_ADDR;
extern int challenge_mode MACRO_ADDR;
extern int challenge_mode_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern PadState g_controller_state;
extern SoundVoices voice_pool;

#define VOLUME_MOVIE 5 /* group of snd_SetMasterVolume */
#define READ_BYTES 65536 /* from the disc at once */

extern void proceedAudio(void);

extern int sce_mpeg_demux_pss_ring_buffer(char *, int, int, char *, int);

/* Plays the movie until it ends or the player skips it (decode_mode, enum MovieSkip says how). Returns 1 when it was
   skipped. */
int read_mpeg(VideoDec *video, ReadBuf *ring, StrFile *file) {
    int aborted = 0;
    int started = 0;
    int bytes_left = file->size;
    int bytes_to_read;
    int space;
    int bytes_read;
    int bytes_ready;
    int used;
    int write_at;
    int read_at;

    movie_play_step = 3;
    flush_cache(0);
    bytes_to_read = bytes_left;
    flush_cache(2);
    sce_gs_sync_v(0);
    movie_play_step = 4;

    while (bytes_left >= 5 && videoDecGetState(video) != VIDEO_DONE) {
        int is_skipped;

        movie_play_step = 5;
        movie_frame_count++;
        UpdatePad();
        movie_play_step = 6;
        if (decode_mode != MOVIE_NO_SKIP) {
            movie_play_step = 7;
            if (decode_mode == MOVIE_ANY_BUTTON && g_controller_state.pressed != 0) {
                is_skipped = 1;
            } else if ((challenge_mode || challenge_mode_count || decode_mode || g_current_level_index <= 0) &&
                       (g_controller_state.pressed & PAD_START)) {
                is_skipped = 1;
            } else if ((g_controller_state.held & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1)) ==
                           (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1) &&
                       (g_controller_state.pressed & PAD_START)) {
                is_skipped = 1;
            } else {
                is_skipped = 0;
            }
            if (is_skipped) {
                aborted = 1;
                videoDecAbort(&decoder_state->video);
            }
            movie_play_step = 8;
        }
        movie_play_step = 9;
        space = readBufBeginPut(ring, &write_at);
        movie_play_step = 10;
        if (bytes_to_read > 0 && space >= READ_BYTES) {
            movie_play_step = 11;
            bytes_read = read_cd_stream_sectors(file, write_at, READ_BYTES, 0);
            movie_play_step = 12;
            readBufEndPut(ring, bytes_read);
            bytes_to_read -= bytes_read;
            movie_play_step = 13;
        }
        movie_play_step = 14;
        proceedAudio();
        movie_play_step = 15;
        switchThread();
        movie_play_step = 16;
        bytes_ready = readBufBeginGet(ring, &read_at);
        movie_play_step = 17;
        if (bytes_ready > 0) {
            int size = ring->state.size;

            movie_play_step = 18;
            used = sce_mpeg_demux_pss_ring_buffer(video, read_at, bytes_ready, ring, size);
            movie_play_step = 19;
            readBufEndGet(ring, used);
            bytes_left -= used;
            movie_play_step = 20;
        }
        movie_play_step = 21;
        proceedAudio();
        movie_play_step = 22;
        if (!started && voBufIsFull(&decoder_state->output) && isAudioOK()) {
            movie_play_step = 23;
            started = 1;
            startDisplay(1);
            movie_play_step = 24;
            audioDecStart(&decoder_state->audio);
            movie_play_step = 25;
        }
    }

    while (!videoDecFlush(video)) {
        proceedAudio();
        switchThread();
    }
    while (!videoDecIsFlushed(video) && videoDecGetState(video) != VIDEO_DONE) {
        proceedAudio();
        switchThread();
    }
    endDisplay();
    audioDecReset(&decoder_state->audio);
    snd_SetMasterVolume(VOLUME_MOVIE, voice_pool.group_volume[VOLUME_MOVIE]);
    snd_FlushSoundCommands();
    movie_play_step = 0;
    movie_frame_count = 0;
    return aborted;
}

/* Lets the thread that unpacks the pictures go on. */
void switchThread(void) {
    rotate_thread_ready_queue(1);
}

/* Whether there is enough sound to start. */
int isAudioOK(void) {
    return audio_dec_is_preset(&decoder_state->audio);
}

/* What create_thread takes. */
typedef struct ThreadArgs {
    int status;
    void (*entry)();
    void *stack; /* 0x08 */
    int stack_size;
    void *gp; /* 0x10 */
    int priority;
    char pad18[8];
    int attributes; /* 0x20 */
    char pad24[12];
} ThreadArgs;

/* Where things are in the buffer for a movie. */
#define MOVIE_PACKETS 0x1A0000 /* after the two pictures */
#define MOVIE_TAGS 0x1C7180
#define MOVIE_AUDIO_BLOCK 0x1C8190
#define MOVIE_WORK 0x1C85C0
#define MOVIE_WORK_SIZE 0xEB768

#define INTERRUPT_VBLANK 2
#define DMA_CHANNEL_GIF 2

extern int decoder_thread MACRO_ADDR;
extern char movie_open_error_text[];
extern char gp_base[] MACRO_ADDR;
extern void sce_mpeg_init(void);

extern int enable_dmac_atomic(int);
extern void vblankHandler();
extern void handler_endimage();
extern void videoDecMain();
extern int videoCallback();
extern int pcmCallback();
/* Makes the rings, the decoders and the thread that unpacks the pictures, opens the film on the disc and starts the
   interrupts. Returns whether the film could be opened. */
int initAll(int sector, int size, int language) {
    ThreadArgs args;
    int thread_id;
    int is_open;
    *((volatile int *)DMA_CONTROL) |= 3 /* on, and it lets the CPU work too */;
    *((volatile int *)DMA_STATUS) = 1 << DMA_CHANNEL_GIF;
    readBufCreate(decoder_state_gp);
    sce_mpeg_init();
    videoDecCreate(&decoder_state->video, decoder_buffer_address + MOVIE_WORK, MOVIE_WORK_SIZE,
                   decoder_state->video_data, decoder_buffer_address + MOVIE_TAGS, VI_SLOTS, decoder_state->stamps,
                   512);
    audioDecCreate(&decoder_state->audio, decoder_state->audio_data, sizeof(decoder_state->audio_data),
                   decoder_buffer_address + MOVIE_AUDIO_BLOCK);
    videoDecSetStream(&decoder_state->video, 0, 0, videoCallback, decoder_state);
    videoDecSetStream(&decoder_state->video, 3, language, pcmCallback, decoder_state);
    voBufCreate(&decoder_state->output, UNCACHED(decoder_buffer_address), decoder_buffer_address + MOVIE_PACKETS,
                VO_FRAMES);
    args.stack = decoder_state->stack;
    args.entry = videoDecMain;
    args.stack_size = sizeof(decoder_state->stack);
    args.priority = 1;
    args.gp = gp_base;
    args.attributes = 0;
    thread_id = create_thread(&args);
    decoder_thread = thread_id;
    start_thread(thread_id, &decoder_state->video);
    if (mpeg_cd_stream_open(&decoder_state->file, sector, size) == 0) {
        is_open = 0;
        STUB_printf(movie_open_error_text);
    } else {
        is_open = 1;
    }
    decoder_state->intc_handler_id = add_intc_handler(INTERRUPT_VBLANK, vblankHandler, 0);
    enable_intc_atomic(INTERRUPT_VBLANK);
    decoder_state->dmac_handler_id = add_dmac_handler(DMA_CHANNEL_GIF, handler_endimage, 0);
    enable_dmac_atomic(DMA_CHANNEL_GIF);
    return is_open;
}

extern int decoder_thread_gp SDATA(D_00161310);

/* Ends all that initAll started, and waits for the disc. KEPT: both names of decoder_thread. */
void termAll(void) {
    sce_cd_sync(0);
    readBufDelete(decoder_state);
    voBufDelete(&decoder_state->output);
    terminate_thread(decoder_thread_gp);
    delete_thread(decoder_thread_gp);
    disable_dmac_atomic(DMA_CHANNEL_GIF);
    remove_dmac_handler(DMA_CHANNEL_GIF, decoder_state->dmac_handler_id);
    disable_intc_atomic(INTERRUPT_VBLANK);
    remove_intc_handler(INTERRUPT_VBLANK, decoder_state->intc_handler_id);
    videoDecDelete(&decoder_state->video);
    audioDecDelete(&decoder_state->audio);
    mpeg_cd_stream_close(&decoder_state->file);
    sce_cd_sync(0);
    HW_REG(DMA_CONTROL) &= ~2u;
}

extern char movie_error_message[];

/* Prints an error. */
void ErrMessage(char *message) {
    STUB_printf(movie_error_message, message);
}

/* Sends more of the sound to the IOP. */
void proceedAudio(void) {
    audioDecSend(&decoder_state->audio);
}
