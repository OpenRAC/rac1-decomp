/* The hero's whole frame on Kerwan. Starts at 0x00200890.

   docs/game/hero_motion.md tells what the steps are for. */
#include "common.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/hero_update_ground_material.h"
#include "overlays/shared/level_runtime_and_menus.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/system/stub.h"
#include "overlays/l03_kerwan/hero_items_and_hud.h"
#include "enums/hero_state.h"
#include "enums/hero_motion.h"

extern Hero g_hero;
/* The hero's whole frame, as coordinate_hero_frame_update: read the pad and move, act on the ground, change state,
   then turn the joints, the items and the lights to match. Kerwan has the ledges and the ground of Novalis, and rails
   to grab with the hands, but none to grind on (find_grind_rail is not called). Outside the map the screen fades to
   black and the hero starts again. */
void l03_coordinate_hero_frame_update(void) {
#define HERO_LEVEL 3
#include "overlays/shared/hero_features.h"
#define apply_hero_ground_effects l01_apply_hero_ground_effects
#define check_ledge_grab l01_check_ledge_grab
#define hero_update_transitions HeroL03_UpdateStateTransitions
#define update_hero_color_and_item_tint update_hero_blink_and_gold_weapon_tint
#define update_hero_in_vehicle_mode l01_update_hero_in_vehicle_mode
#include "overlays/shared/hero_frame.inc"
#undef HERO_LEVEL
#undef apply_hero_ground_effects
#undef check_ledge_grab
#undef hero_update_transitions
#undef update_hero_color_and_item_tint
#undef update_hero_in_vehicle_mode
}
