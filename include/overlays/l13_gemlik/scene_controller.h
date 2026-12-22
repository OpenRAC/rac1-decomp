#ifndef OVERLAYS_L13_GEMLIK_SCENE_CONTROLLER_H
#define OVERLAYS_L13_GEMLIK_SCENE_CONTROLLER_H

/* Functions defined in src/overlays/l13_gemlik/scene_controller.c. */

#include "common.h"

struct Moby;

extern struct Moby *spawn_poison_vessel_fragment(void *pos, void *velocity, int life, int trail);
extern struct Moby *spawn_hit_proxy(struct Moby *owner, void *position, float size);

#endif /* OVERLAYS_L13_GEMLIK_SCENE_CONTROLLER_H */
