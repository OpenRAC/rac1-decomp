#ifndef OVERLAYS_L13_GEMLIK_MOBY_GROUP_SWITCHES_H
#define OVERLAYS_L13_GEMLIK_MOBY_GROUP_SWITCHES_H

/* Functions defined in src/overlays/l13_gemlik/moby_group_switches.c. */

#include "common.h"

extern void set_state_of_class(int a_class, int state);
extern void switch_base_classes(short *classes, int updates, int shows, int collides);

#endif /* OVERLAYS_L13_GEMLIK_MOBY_GROUP_SWITCHES_H */
