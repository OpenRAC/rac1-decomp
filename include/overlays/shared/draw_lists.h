#ifndef OVERLAYS_SHARED_DRAW_LISTS_H
#define OVERLAYS_SHARED_DRAW_LISTS_H

/* The code of a level has four functions that take a draw callback, one for each list of draw.c. They differ only in
   addresses, so the project counts them as one function and gives them one symbol. These names say which one the game
   calls; the byte check cannot tell them apart. AddDrawCallback is the first list: after the mobys, before the
   particles. */
#include "game/render/draw.h"

#define add_draw_callback_before_shrubs AddDrawCallback /* after the ties */
#define add_draw_callback_before_mobys AddDrawCallback /* after the shrubs */
/* after the particles; add_draw_callback_after_particles is the one of the main program */
#define add_late_draw_callback AddDrawCallback

#endif /* OVERLAYS_SHARED_DRAW_LISTS_H */
