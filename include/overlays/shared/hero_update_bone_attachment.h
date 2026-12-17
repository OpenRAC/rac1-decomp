#ifndef OVERLAYS_SHARED_HERO_UPDATE_BONE_ATTACHMENT_H
#define OVERLAYS_SHARED_HERO_UPDATE_BONE_ATTACHMENT_H

/* Functions defined in src/overlays/shared/hero_update_bone_attachment.c. */

#include "common.h"

extern void l15_clip_hero_velocity_against_probed_surfaces(int);
extern void restore_saved_hero_moby_and_clear_vehicle_mode(void);
extern void l15_set_hero_idle_state_for_vehicle_mode(void);

#endif /* OVERLAYS_SHARED_HERO_UPDATE_BONE_ATTACHMENT_H */
