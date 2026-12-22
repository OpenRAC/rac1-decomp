#ifndef GAME_RENDER_TIEFUNC_H
#define GAME_RENDER_TIEFUNC_H

/* Functions defined in src/game/render/tiefunc.c. */

#include "common.h"

extern void DrawTies_1(void);
extern void DrawTies_2(void);
extern void PatchTieGifs(void);
extern void patch_tie_gifs_both_halves(void);
extern void light_ties_both_halves(void);

#endif /* GAME_RENDER_TIEFUNC_H */
