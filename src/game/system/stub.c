/*
 * Functions of the original that are empty in the disc build. The game still calls them: STUB_printf where the
 * authors printed a message, Profile_Mark between the parts of a frame of a level (assumed: a time measurement), and
 * the others where only the levels do something. Profile_Mark is also what is left of calls that had another purpose:
 * some give it a camera, or two places in the level. In the level programs most of these places have real code
 * (space.c, camera.c and draw.c call them).
 *
 * stub.cpp in the original source; text 0x1E9730-0x1E9808. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/misc.h"

/* Prints nothing. `format` is the address of a message, so the calls show what the authors wanted to know. */
void STUB_printf(int format, ...) {
}

/* Does nothing. */
void Profile_Mark(void) {
}

/* Does nothing. */
void noop_callback_a(void) {
}

/* Does nothing. */
void noop_callback_b(void) {
}

/* Does nothing. */
void noop_callback_c(void) {
}

/* Does nothing. */
void noop_callback_d(void) {
}

/* Does nothing. */
void noop_callback_e(void) {
}

/* Does nothing. */
void noop_callback_f(void) {
}

/* Does nothing. */
void noop_callback_g(void) {
}

/* Does nothing. */
void noop_callback_h(void) {
}

/* Does nothing. */
void noop_callback_i(void) {
}

/* Does nothing. */
void noop_callback_j(void) {
}

/* Does nothing. */
void noop_callback_k(void) {
}

/* Does nothing with its argument; returns 0. */
int noop_callback_l(void *unused) {
    return 0;
}

/* Does nothing. */
void noop_callback_m(void) {
}

/* Does nothing. */
void noop_callback_n(void) {
}

/* Does nothing. */
void noop_callback_o(void) {
}

/* Does nothing; returns 0. */
int noop_callback_p(void) {
    return 0;
}

/* Does nothing. */
void noop_callback_q(void) {
}

/* Does nothing. */
void noop_callback_r(void) {
}

/* Does nothing. */
void noop_callback_s(void) {
}
