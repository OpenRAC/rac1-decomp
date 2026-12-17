#ifndef OVERLAYS_SHARED_NANOTECH_BALL_AND_SUCK_CANNON_H
#define OVERLAYS_SHARED_NANOTECH_BALL_AND_SUCK_CANNON_H

/* Functions defined in src/overlays/shared/nanotech_ball_and_suck_cannon.c. */

#include "common.h"
#include "structs/moby.h"
#include "structs/suck_record.h"

extern int CarriedMobyUpdate(Moby *, void *);
extern int cancel_suck_cannon_suction(Moby *);
extern Moby *create_linked_nanotech_ball(Moby *);
extern void collect_drop_in_suck_beam(Moby *);
extern SuckRecord *get_moby_suck_cannon_record(Moby *);
extern int is_nanotech_ball_in_crate(Moby *);
extern int launch_suck_cannon_projectile(Moby *, float *, Moby *, float);
extern int process_moby_suck_cannon_suction(Moby *, u8 *, Moby *, float);
extern void quad_moby_update(Moby *);
extern void refresh_suck_cannon_slots(void);
extern char *spawn_blast_glow(void *, void *, void *, float, int, unsigned char, unsigned char, unsigned char,
                              unsigned char);
extern int store_moby_in_suck_cannon(Moby *, void *, Moby *, float);
extern void stop_suck_cannon_suction_effect(int);
extern void suck_beam_queue_draw(int);
extern void suck_beam_update(Moby *, void *);
extern void suck_reset(Moby *);

#endif /* OVERLAYS_SHARED_NANOTECH_BALL_AND_SUCK_CANNON_H */
