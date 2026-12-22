#ifndef OVERLAYS_L04_EUDORA_POLYGON_EDGE_COLLISION_H
#define OVERLAYS_L04_EUDORA_POLYGON_EDGE_COLLISION_H

/* Functions defined in src/overlays/l04_eudora/polygon_edge_collision.c. */

#include "common.h"

struct Moby;
struct SwarmMember;
struct SwarmGains;

extern void steer_swarm_member(struct Moby **, int, struct Moby *, struct SwarmMember *, struct SwarmGains *);
extern void move_swarm_member(struct Moby *, struct SwarmMember *, struct SwarmGains *, float);

#endif /* OVERLAYS_L04_EUDORA_POLYGON_EDGE_COLLISION_H */
