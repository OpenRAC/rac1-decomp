/*
 * What the library calls while it splits a film: each part of the picture or of the sound is copied to its ring.
 */
#include "common.h"
#include "structs/misc.h"
#include "structs/dma_regs.h"
#include "structs/movie.h"
#include "game/movie/videodec.h"
#include "game/movie/audiodec.h"
#include "game/movie/movie.h"

/* A part of the picture or of the sound that the demuxer found (sceMpegCbDataStr). It may go on at the start of the
   ring. */
typedef struct StreamPart {
    int type; /* 0x00 */
    char *header; /* 0x04 of the packet that the data came in (SceMpegCbData.header); not read here */
    char *data; /* 0x08 */
    int size; /* 0x0C */
    long pts; /* 0x10 */
    long dts; /* 0x18 */
} StreamPart;

#define SOUND_PREFIX 4 /* bytes before the sound in each part */

extern MovieState *decoder_state MACRO_ADDR;
extern char pts_buffer_overflow_message[];

extern int cpy2area(char *, int, char *, int, char *, int, char *, int);

/* A part of the picture came: copies it to the ring for the IPU, with its time stamp. */
int videoCallback(void *mpeg, char *part_at, char *ring) {
    struct {
        char *p1;
        int n1;
        char *p2;
        int n2;
    } spans;
    StreamPart *part = (StreamPart *)part_at;
    char *source = part->data;
    int total = part->size;
    int first = ring + ((ReadBuf *)ring)->state.size - source;
    int copied;
    int remaining;
    if (total < first)
        first = total;
    remaining = total - first;
    videoDecBeginPut(&decoder_state->video, &spans.p1, &spans.n1, &spans.p2, &spans.n2);
    copied = cpy2area((char *)UNCACHED(spans.p1), spans.n1, (char *)UNCACHED(spans.p2), spans.n2, source, first, ring,
                      remaining);
    if (copied > 0) {
        if (!videoDecPutTs(&decoder_state->video, part->pts, part->dts, spans.p1, copied)) {
            ErrMessage(pts_buffer_overflow_message);
        }
    }
    videoDecEndPut(&decoder_state->video, copied);
    return copied > 0;
}

/* A part of the sound came: copies it to the ring for the sound. */
int pcmCallback(void *mpeg, char *part_at, char *ring) {
    StreamPart *part = (StreamPart *)part_at;
    char *first_to, *second_to;
    int first_size, second_size;
    char *source;
    char *ring_start;
    int first, rest;
    int total;
    int copied;

    total = part->size - SOUND_PREFIX;
    source = part->data + SOUND_PREFIX;
    if (source >= ring + ((ReadBuf *)ring)->state.size)
        source -= ((ReadBuf *)ring)->state.size;
    first = ring + ((ReadBuf *)ring)->state.size - source;
    if (total < first)
        first = total;
    ring_start = ring;
    rest = total - first;
    audioDecBeginPut(&decoder_state->audio, &first_to, &first_size, &second_to, &second_size);
    copied = cpy2area(first_to, first_size, second_to, second_size, source, first, ring_start, rest);
    audioDecEndPut(&decoder_state->audio, copied);
    return copied > 0;
}

extern void *libc_memcpy(void *dest, const void *src, int n);

/* Copies two pieces to two places, as if each two were one. Returns how many bytes that is, or 0 when they do not
   fit. */
int cpy2area(char *first_to, int first_size, char *second_to, int second_size, char *first, int first_len, char *second,
             int second_len) {
    if (first_size + second_size < first_len + second_len) {
        return 0;
    }
    if (first_len >= first_size) {
        libc_memcpy(first_to, first, first_size);
        libc_memcpy(second_to, first + first_size, first_len - first_size);
        libc_memcpy(second_to + first_len - first_size, second, second_len);
    } else {
        int left = first_size - first_len;
        if (second_len >= left) {
            libc_memcpy(first_to, first, first_len);
            libc_memcpy(first_to + first_len, second, left);
            libc_memcpy(second_to, second + first_size - first_len, second_len - left);
        } else {
            libc_memcpy(first_to, first, first_len);
            libc_memcpy(first_to + first_len, second, second_len);
        }
    }
    return first_len + second_len;
}
