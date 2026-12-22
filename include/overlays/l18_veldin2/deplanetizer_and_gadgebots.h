#ifndef OVERLAYS_L18_VELDIN2_DEPLANETIZER_AND_GADGEBOTS_H
#define OVERLAYS_L18_VELDIN2_DEPLANETIZER_AND_GADGEBOTS_H

/* Functions defined in src/overlays/l18_veldin2/deplanetizer_and_gadgebots.c. */

#include "common.h"

extern int count_gadgebots_out(int);
extern int throw_gadgebot(int, void *, void *, float);
extern void remove_arena_link(void *);
extern void tell_arena_links_piece_is_broken(int, int);

#endif /* OVERLAYS_L18_VELDIN2_DEPLANETIZER_AND_GADGEBOTS_H */
