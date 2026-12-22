/*
 * The ring of the unpacked pictures that wait to be shown.
 */
#include "common.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"

#include "structs/movie.h"

/* Makes an empty ring of pictures. */
void voBufCreate(VoBuf *buf, char *frames, char *packets, int size) {
    buf->count = 0;
    buf->frames = frames;
    buf->packets = packets;
    buf->size = size;
    buf->put = 0;
    if (size > 0) {
        int packet = 0;
        do {
            *(int *)(packet + (unsigned int)buf->packets) = 0;
            size--;
            packet += VO_PACKET_SIZE;
        } while (size != 0);
    }
}

/* Nothing to do. */
void voBufDelete(VoBuf *buf) {
}

/* Empties the ring. */
void voBufReset(VoBuf *buf) {
    buf->count = 0;
    buf->put = 0;
}

/* Whether all pictures wait to be shown. */
int voBufIsFull(VoBuf *buf) {
    return buf->count == buf->size;
}

/* A new picture is ready to be shown. */
void voBufIncCount(VoBuf *buf) {
    disable_interrupts();
    *(int *)(buf->packets + buf->put * VO_PACKET_SIZE) = VO_FRAME_READY;
    buf->count++;
    buf->put = (buf->put + 1) % buf->size;
    enable_interrupts();
}

/* Where the next picture goes; NULL when the ring is full. */
char *voBufGetData(VoBuf *buf) {
    if (voBufIsFull(buf)) {
        return 0;
    }
    return buf->frames + buf->put * VO_FRAME_SIZE;
}

/* Whether no picture waits. */
int voBufIsEmpty(VoBuf *buf) {
    return buf->count == 0;
}

/* The packet of the oldest picture that waits, or NULL. */
char *voBufGetTag(VoBuf *buf) {
    if (voBufIsEmpty(buf))
        return 0;
    return buf->packets + ((buf->put - buf->count + buf->size) % buf->size) * VO_PACKET_SIZE;
}

/* The oldest picture was shown. */
void voBufDecCount(VoBuf *buf) {
    if (buf->count > 0) {
        buf->count--;
    }
}
