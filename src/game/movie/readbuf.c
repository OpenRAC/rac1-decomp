/*
 * The ring for what comes from the disc, before it is split.
 */
#include "common.h"
#include "structs/misc.h"

#include "structs/movie.h"

/* Makes an empty ring for what comes from the disc. */
void readBufCreate(char *buffer) {
    ReadBufState *state = &((ReadBuf *)buffer)->state;
    state->size = READ_BUF_SIZE;
    state->put = 0;
    state->count = 0;
}

/* Nothing to do. */
void readBufDelete(void *buffer) {
}

/* Gives the place for new bytes and how many are free; behind the end they go on at the start. */
int readBufBeginPut(char *buffer, char **out) {
    ReadBufState *state = &((ReadBuf *)buffer)->state;
    int free = state->size - state->count;
    if (free)
        *out = buffer + state->put;
    return free;
}

/* Says how many bytes were put there. */
int readBufEndPut(char *buffer, int bytes) {
    ReadBufState *state = &((ReadBuf *)buffer)->state;
    int size = state->size;
    int count = state->count;
    int put = state->put;
    int added = size - count;
    if (bytes < added)
        added = bytes;
    state->put = (put + added) % size;
    state->count = count + added;
    return added;
}

/* Gives the oldest bytes and how many there are; behind the end they go on at the start. */
int readBufBeginGet(char *buffer, char **out) {
    ReadBufState *state = &((ReadBuf *)buffer)->state;
    if (state->count)
        *out = buffer + ((state->put - state->count + state->size) % state->size);
    return state->count;
}

/* Says how many bytes were used. */
int readBufEndGet(char *buffer, int bytes) {
    ReadBufState *state = &((ReadBuf *)buffer)->state;
    int used = state->count;
    int count = used;
    if (used > bytes)
        used = bytes;
    state->count = count - used;
    return used;
}
