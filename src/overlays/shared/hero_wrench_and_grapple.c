/* The hero on Aridia, which has its own copies (l02_) of what the other levels share: the speed that the stick asks
   for, moving with collisions, the speed in each kind of jump and fall, and what the button of the item in hand does.
   The last one has the Wrench and the Swingshot, that give the file its name. docs/game/hero_items.md tells how these
   work.
   Starts at 0x0021A2E0 (was help_0021A2E0.c). */
#include "common.h"
#include "include_asm.h"
#include "enums/item_id.h"
#include "structs/moby.h"
#include "structs/pad.h"
#include "structs/vector.h"
#include "pvars/blaster.h"
#include "structs/hero.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/hero_update_ground_material.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/vendor_menu.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/audio/sound.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/l02_aridia/hero_idle_and_item_input.h"
#include "overlays/l02_aridia/hero_movement.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyutil.h"
#include "enums/moby_class.h"
#include "structs/hero_speed_step.h"
#include "structs/moby_anim.h"
#include "structs/camera.h"
#include "structs/item_def.h"
#include "structs/hit_message.h"
#include "structs/collision.h"
#include "structs/hero_views.h"
#include "enums/cheat.h"
#include "enums/hero_anim.h"
#include "structs/hero_attack.h"
#include "structs/records.h"
#include "structs/usage_stats.h"
#include "pvars/swing_target.h"
#include "enums/ground_type.h"

extern Hero g_hero;
LINKER_REMNANT("asm/overlays", func_L02_0021A2E0);

extern float g_frame_time MACRO_ADDR;
extern HeroSpeedStep aridia_hero_speed_steps[];
extern void stick_target_v(int, float) __asm__("func_L00_00211F80");

/* The speed the stick asks for, as update_hero_target_speed_from_stick but without the speed for wading: in magnet
   boots 3.5 a second times the stick, at least 2; else that of a walk or a run, by how far the stick is pushed.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00220b80.c, FUN_L02_00220b80. */
void l02_update_hero_target_speed_from_stick(void) {
#define HERO_LEVEL 2
#include "overlays/shared/hero_features.h"
#define hero_speed_steps aridia_hero_speed_steps
#include "overlays/shared/hero_stick_speed.inc"
#undef HERO_LEVEL
#undef hero_speed_steps
}

/* Moves the hero by their velocity, and then by the platform they stand on. After the last of these steps it pushes
   them out of walls and puts them on the ground. Between the two steps it measures what was left of the velocity
   (resolved_velocity, full_speed, flat_speed, forward_speed), and at the end how far they really went (displacement,
   move_slope). */
void l02_apply_hero_motion_and_resolve_collisions(void) {
#define HERO_LEVEL 2
#include "overlays/shared/hero_features.h"
#define update_hero_ground_contact_and_surface_slopes l02_update_hero_ground_contact_and_surface_slopes
#include "overlays/shared/hero_move_and_collide.inc"
#undef HERO_LEVEL
#undef update_hero_ground_contact_and_surface_slopes
}

extern float g_frame_scale_sq MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;

/* The speed over the ground and the turning, for each kind of jump and fall that has its own.
   l12_hero_move_state_velocity (help_002284A8.c, adapted from Lombyte's project (GPL-3.0), FUN_L12_00235c08)
   instruction for instruction. Lombyte's own version is FUN_L00_00214658. */
void l02_hero_move_state_velocity(void) {
#define HERO_LEVEL 2
#include "overlays/shared/hero_features.h"
#define hero_speed_steps aridia_hero_speed_steps
#define steer_hero_planar_velocity l01_steer_hero_planar_velocity
#include "overlays/shared/hero_move_velocity.inc"
#undef HERO_LEVEL
#undef hero_speed_steps
#undef steer_hero_planar_velocity
}

extern int chosen_items;
extern unsigned char item_available[];
extern HeroAttack aridia_attack_records[];
extern int aridia_hero_hover_start_tap_timer SDATA(aridia_hero_hover_start_tap_timer);

extern int truncate_float_to_s32(float);

extern struct PadState g_controller_state;
/* Gadget and weapon input for the current hero state: starts the matching move and returns 1 when the state changed. */
int l02_process_hero_equipped_item_input(void) {
#define HERO_LEVEL 2
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState l02_HeroEnterMoveState
#define attack_records aridia_attack_records
#define hero_hover_start_tap_timer aridia_hero_hover_start_tap_timer
#include "overlays/shared/hero_item_input.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
#undef attack_records
#undef hero_hover_start_tap_timer
}
