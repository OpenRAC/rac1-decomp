/*
 * The picture of a film: the library that unpacks it, what it calls, and the thread that it runs in.
 */
#include "common.h"
#include "structs/misc.h"
#include "structs/dma_regs.h"
#include "structs/movie.h"
#include "core/mpeg/demux.h"
#include "game/movie/movie.h"
#include "game/system/stub.h"
#include "game/movie/vibuf.h"
#include "game/movie/vobuf.h"
#include "game/movie/disp.h"
#include "game/movie/read.h"

extern int sce_mpeg_create(void *, unsigned char *, int);
extern int sce_mpeg_add_callback(void *, int, int, void *);
extern int mpegError(void *, int *, void *);
extern int mpegNodata(void *, void *, void *);
extern int mpeg_stop_dma(void);
extern int mpeg_restart_video_dma(void);
extern int get_mpeg_timestamp(int, char *);
extern void videoDecReset_r(void *) __asm__("func_0023E000");

/* What sce_mpeg_add_callback asks for (the numbers are those of the library). */
enum MpegCallback { MPEG_ERROR = 0, MPEG_NO_DATA = 1, MPEG_STOP_DMA = 2, MPEG_RESTART_DMA = 3, MPEG_TIME_STAMP = 5 };

/* Makes a decoder: `data` is what the library works with, `input` the ring for the IPU. */
int videoDecCreate(char *dec, unsigned char *data, int size, void *input, void *tags, int count, void *stamps,
                   int stamp_count) {
    sce_mpeg_create(dec, data, size);
    sce_mpeg_add_callback(dec, MPEG_ERROR, (int)mpegError, 0);
    sce_mpeg_add_callback(dec, MPEG_NO_DATA, (int)mpegNodata, 0);
    sce_mpeg_add_callback(dec, MPEG_STOP_DMA, (int)mpeg_stop_dma, 0);
    sce_mpeg_add_callback(dec, MPEG_RESTART_DMA, (int)mpeg_restart_video_dma, 0);
    sce_mpeg_add_callback(dec, MPEG_TIME_STAMP, (int)get_mpeg_timestamp, 0);
    videoDecReset_r(dec);
    viBufCreate(&((VideoDec *)dec)->input, input, tags, count, stamps, stamp_count);
    return 1;
}

LINKER_REMNANT("asm/remnants/text", func_0023DF98);
extern int sce_mpeg_add_str_callback(void *, int, int, int, int);

/* Says what to call for each part of a stream (type and number). */
int videoDecSetStream(VideoDec *dec, int type, int number, int (*callback)(void *, void *, void *), void *arg) {
    sce_mpeg_add_str_callback(dec, type, number, (int)callback, (int)arg);
    return 1;
}

/* Gives the two places for new bytes of the picture. */
void videoDecBeginPut(VideoDec *dec, unsigned char **first, int *first_size, unsigned char **second, int *second_size) {
    viBufBeginPut(&dec->input, first, first_size, second, second_size);
}

/* Says how many bytes were put there. */
void videoDecEndPut(VideoDec *dec, int size) {
    viBufEndPut(&dec->input, size);
}

/* The movie runs (again). */
void videoDecReset(VideoDec *dec) {
    dec->state = VIDEO_RUNS;
}

extern int sce_mpeg_delete(void *);

/* Gives everything back. */
int videoDecDelete(VideoDec *dec) {
    viBufDelete(&dec->input);
    sce_mpeg_delete(dec);
    return 1;
}

/* Stops the movie: the thread sees this before the next picture. */
void videoDecAbort(VideoDec *dec) {
    dec->state = VIDEO_ABORT;
}

/* Which state the movie is in (VIDEO_*). */
int videoDecGetState(VideoDec *dec) {
    return dec->state;
}

/* Sets the state and returns the old one. */
int videoDecSetState(VideoDec *dec, unsigned int state) {
    int old = dec->state;
    dec->state = state;
    return old;
}

extern MovieState *decoder_state MACRO_ADDR;

/* Adds a time stamp for a part of the ring. */
void videoDecPutTs(VideoDec *dec, long pts, long dts, int address, int len) {
    struct {
        long pts;
        long dts;
        int pos;
        int len;
    } stamp;
    stamp.pts = pts;
    stamp.dts = dts;
    stamp.pos = address - dec->input.data;
    stamp.len = len;
    viBufPutTs(&decoder_state->video.input, &stamp);
}

/* How many bytes wait for the IPU. */
int videoDecInputCount(VideoDec *dec) {
    return viBufCount(&dec->input);
}

LINKER_REMNANT("asm/remnants/text", func_0023E0D0);
/* The four bytes at the end of a movie. */
typedef struct EndCode {
    unsigned char bytes[4];
} EndCode;
typedef struct PutSpans {
    unsigned char *first;
    int firstSize;
    unsigned char *second;
    int secondSize;
} PutSpans;
extern EndCode video_dec_flush_code;

extern void videoDecEndPut_r(void *, int) __asm__("func_0023DFE0");

/* Nothing comes from the disc any more: adds the code for the end of a movie. Returns 0 when there is no room yet. */
int videoDecFlush(VideoDec *dec) {
    EndCode marker = video_dec_flush_code;
    PutSpans spans;
    videoDecBeginPut(dec, &spans.first, &spans.firstSize, &spans.second, &spans.secondSize);
    if (spans.firstSize + spans.secondSize < 4)
        return 0;
    {
        unsigned char *first = (unsigned char *)UNCACHED(spans.first);
        unsigned char *second = (unsigned char *)UNCACHED(spans.second);
        int copied = cpy2area(first, spans.firstSize, second, spans.secondSize, &marker, 4, 0, 0);
        videoDecEndPut_r(&decoder_state->video, copied);
    }
    viBufFlush(&dec->input);
    if (dec->state == VIDEO_RUNS)
        dec->state = VIDEO_ENDS;
    return 1;
}

extern int videoDecInputCount(VideoDec *);
extern unsigned int sce_mpeg_is_ref_buff_empty(void *);

/* Whether all pictures are unpacked. */
int videoDecIsFlushed(VideoDec *dec) {
    int is_empty = 0;
    if (videoDecInputCount(dec) == 0) {
        is_empty = sce_mpeg_is_ref_buff_empty(dec) > 0;
    }
    return is_empty;
}

extern int sceMpegGetPicture(VideoDec *);
/* The thread that unpacks the pictures. Waits until all of them are shown or the movie is stopped, and then says that
   it is done (VIDEO_DONE). */
void videoDecMain(VideoDec *dec) {
    viBufReset(&dec->input);
    voBufReset(&decoder_state->output);
    sceMpegGetPicture(dec);
    while (*(int *)&decoder_state->output.count != 0 && videoDecGetState(dec) != VIDEO_ABORT) {
    }
    videoDecSetState(dec, VIDEO_DONE);
}

extern MovieState *decoder_state_gp SDATA(D_0016130C);
extern char mpeg_get_picture_decode_error_message[], decode_thread_aborted_message[];

extern int sce_mpeg_get_picture(void *, void *, int);
extern int sce_mpeg_is_end(void *);

/* Unpacks all pictures. With the first one it makes the packets that send them to the GS. Returns -1 when the movie
   was stopped. KEPT: both names of the movie state. */
int sceMpegGetPicture(VideoDec *dec) {
    int result = 1;
    while (!sce_mpeg_is_end(dec)) {
        char *frame;
        if (videoDecGetState(dec) == VIDEO_ABORT) {
            result = -1;
            STUB_printf(decode_thread_aborted_message);
            break;
        }
        while ((frame = voBufGetData(&decoder_state->output)) == 0)
            switchThread();
        if (sce_mpeg_get_picture(dec, frame, VO_BLOCKS) < 0)
            ErrMessage(mpeg_get_picture_decode_error_message);
        {
            MovieState *movie;
            if (dec->frame_count == 0) {
                MovieState *state = decoder_state;
                int width = dec->width;
                int height = dec->height;
                int i = 0;
                for (i = 0; i < state->output.size; i++) {
                    setImageTag(VO_PACKET(&state->output, i) + 64, state->output.frames + i * VO_FRAME_SIZE, width,
                                height);
                    state = decoder_state;
                }
                movie = decoder_state;
            } else {
                movie = decoder_state_gp;
            }
            voBufIncCount(&movie->output);
        }
        switchThread();
    }
    sce_mpeg_reset(dec);
    return result;
}

extern char video_error_message[];
/* The library found an error. */
int mpegError(void *mpeg, int *data, void *unused) {
    STUB_printf(video_error_message, data[1]);
    return 1;
}

/* The IPU has nothing to read: lets the other thread go on, then gives it the new slots. */
int mpegNodata(void *mpeg, void *data, void *unused) {
    switchThread();
    viBufAddDMA(&decoder_state->video.input);
    return 1;
}

/* The library needs the IPU for itself. */
int mpeg_stop_dma(void) {
    viBufStopDMA(&decoder_state->video.input);
    return 1;
}

/* The library is done with that. */
int mpeg_restart_video_dma(void) {
    viBufRestartDMA(&decoder_state->video.input);
    return 1;
}

/* What the library wants to know of a picture (sceMpegCbDataTimeStamp). */
typedef struct {
    char pad0[8];
    long pts;
    long dts;
} PictureTime;

/* Gives the library the time stamp of this picture. */
int get_mpeg_timestamp(int mpeg, char *data) {
    /* KEPT: 8 bytes more than a TimeStamp. */
    struct {
        TimeStamp stamp;
        long pad;
    } ts;
    viBufGetTs(&decoder_state->video.input, &ts.stamp);
    ((PictureTime *)data)->pts = ts.stamp.pts;
    ((PictureTime *)data)->dts = ts.stamp.dts;
    return 1;
}
