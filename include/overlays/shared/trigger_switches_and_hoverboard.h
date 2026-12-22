#ifndef OVERLAYS_SHARED_TRIGGER_SWITCHES_AND_HOVERBOARD_H
#define OVERLAYS_SHARED_TRIGGER_SWITCHES_AND_HOVERBOARD_H

/* Functions defined in src/overlays/shared/trigger_switches_and_hoverboard.c. */

#include "common.h"

struct Camera;
struct Moby;

extern int advance_taxi_on_route(struct Moby *);
extern struct Moby *find_taxi_at_stop(struct Moby *, int);
extern void boost_racer_at_rings_and_pads(struct Moby *);
extern void sway_taxi(struct Moby *);
extern void attach_big_head_cheat_manipulator(struct Moby *);
extern struct Moby *create_rocket_1475_moby(struct Moby *, void *, struct Moby *, float, float);
extern void launch_flying_piece(struct Moby *, struct Moby *, void *, void *, int);
extern void ask_taxi_destination(struct Moby *);
extern void reset_hoverboard_camera(struct Camera *);
extern void move_hidden_taxi_to_free_stop(struct Moby *);
extern void lay_taxi_barrier_path(struct Moby *);

#endif /* OVERLAYS_SHARED_TRIGGER_SWITCHES_AND_HOVERBOARD_H */
