#ifndef OVERLAYS_SHARED_HERO_GADGET_USE_H
#define OVERLAYS_SHARED_HERO_GADGET_USE_H

/* Functions defined in src/overlays/shared/hero_gadget_use.c. */

#include "common.h"

extern void l05_hero_switch_item(int);
extern int compute_hero_hoverboard_respawn_transform(void *, void *);
extern int update_hero_hoverboard_crash(void);
extern int select_board_ground_anim(void);
extern int l05_process_hero_equipped_item_input(void);
extern void process_hero_race_object_interactions(void);
extern int select_hero_hoverboard_animation_variant(void);
extern void smooth_hoverboard_stick(float *, float *, float);
extern int l05_try_enter_hero_water_state(void);
extern void update_hero_hoverboard_race_progress(void);
extern void update_hero_hoverboard_trick_animations(void);
extern void update_hero_hoverboard_trick_score(void);

#endif /* OVERLAYS_SHARED_HERO_GADGET_USE_H */
