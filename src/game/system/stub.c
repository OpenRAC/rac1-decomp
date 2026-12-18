#include "common.h"
#include "structs/misc.h"

/*
 * stub.cpp in the original source; text 0x1E9730-0x1E9808.
 * Name and boundary from the NTSC split of this game, mapped to PAL by matching function
 * sizes -- see docs/history/decomp-progress.md. Compiled as C for now.
 */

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

/* Takes an argument (callers pass one, e.g. Camera_handleCollWithHero) and ignores
   it -- the unused parameter costs no codegen, still 0/8. */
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
