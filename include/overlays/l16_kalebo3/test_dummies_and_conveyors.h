#ifndef OVERLAYS_L16_KALEBO3_TEST_DUMMIES_AND_CONVEYORS_H
#define OVERLAYS_L16_KALEBO3_TEST_DUMMIES_AND_CONVEYORS_H

/* Functions defined in src/overlays/l16_kalebo3/test_dummies_and_conveyors.c. */

#include "common.h"
#include "structs/moby.h"

extern void challenge_set_layout_param(float);
extern int get_teleporter_release_status(void *);
extern int is_chicken_gone(Moby *);
extern void let_chicken_out(Moby *, void *);
extern void open_teleporter_to_release(Moby *);

#endif /* OVERLAYS_L16_KALEBO3_TEST_DUMMIES_AND_CONVEYORS_H */
