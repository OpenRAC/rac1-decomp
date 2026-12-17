#ifndef OVERLAYS_SHARED_WALLOPER_AND_BEAM_EFFECTS_H
#define OVERLAYS_SHARED_WALLOPER_AND_BEAM_EFFECTS_H

/* Functions defined in src/overlays/shared/walloper_and_beam_effects.c. */

#include "common.h"
#include "pvars/doom_bot.h"
#include "structs/moby.h"
#include "structs/moby_motion.h"
#include "structs/vector.h"

extern int compute_moby_state_from_vertical_probe(Moby *);
extern void draw_tesla_beam(Moby *);
extern void draw_tesla_ribbon(Vec4 *, int, int, int, float, float, float);
extern void initialize_moby_hop_trajectory(Moby *, MobyHop *, void *);
extern void load_bot_hop(DoomBotVars *);
extern void load_bot_walk(DoomBotVars *);
extern int probe_moby_raised_sphere_collision(Moby *, int, Vec4 *);
extern Moby *select_doom_bot_target(Moby *, float *, float *, Moby *, int);
extern float select_moby_heading_by_collision_probes(Moby *, Vec4 *, float, float, float, float, float, float *,
                                                     float *, float);
extern Moby *spawn_doom_bot(Moby *, void *, void *);
extern Moby *spawn_trailing_flame(Moby *);
extern void store_bot_hop(DoomBotVars *);
extern void store_bot_walk(DoomBotVars *);
extern int try_start_moby_hop(Moby *, DoomBotVars *, void *, int);
extern void update_morphoray_beam(Moby *);
extern void update_tesla_beam(Moby *);

#endif /* OVERLAYS_SHARED_WALLOPER_AND_BEAM_EFFECTS_H */
