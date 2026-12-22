#ifndef OVERLAYS_SHARED_MOBY_DROPS_AND_DEATH_H
#define OVERLAYS_SHARED_MOBY_DROPS_AND_DEATH_H

/* Functions defined in src/overlays/shared/moby_drops_and_death.c. */

#include "common.h"

struct Moby;

/* The flags of SetDeathBits: how its bolts come out. */
#define DROP_MOVES_ALONG 0x100 /* with the speed that the moby had */
#define DROP_FLIES 0x200 /* to the hero at once */
#define DROP_CURVES 0x400 /* and in a curve */
#define DROP_FEW 0x800 /* in the fewest pieces */

extern int ChooseDropItem(struct Moby *, int *);
extern void SetDeathBits(struct Moby *, int, int);

#endif /* OVERLAYS_SHARED_MOBY_DROPS_AND_DEATH_H */
