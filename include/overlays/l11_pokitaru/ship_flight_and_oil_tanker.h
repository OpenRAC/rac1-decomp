#ifndef OVERLAYS_L11_POKITARU_SHIP_FLIGHT_AND_OIL_TANKER_H
#define OVERLAYS_L11_POKITARU_SHIP_FLIGHT_AND_OIL_TANKER_H

/* Functions defined in src/overlays/l11_pokitaru/ship_flight_and_oil_tanker.c. */

#include "common.h"

extern void emit_level11_layered_effect_batches_with_pair_offset(int);
extern int is_puffoid_unable_to_fight(void *);
extern void hold_energy_sphere(int, void *);
extern void throw_energy_sphere(void *, void *);
extern void *spawn_energy_sphere(void *, void *, int);

#endif /* OVERLAYS_L11_POKITARU_SHIP_FLIGHT_AND_OIL_TANKER_H */
