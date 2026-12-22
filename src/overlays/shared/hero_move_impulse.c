/* Two of the hero's functions as Hoven has them: the animation for standing still, and the speed and turning of each
   state. Neither Clank can be played there. Starts at 0x002284A8.

   docs/game/hero_motion.md tells how it fits together. */
#include "common.h"
#include "include_asm.h"
#include "enums/item_id.h"
#include "structs/hero.h"
#include "structs/vector.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "enums/hero_anim.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyutil.h"
#include "structs/hero_speed_step.h"
#include "enums/text_id.h"
#include "structs/item_def.h"
#include "structs/help.h"
#include "structs/collision.h"
#include "enums/cheat.h"
#include "structs/moby.h"
#include "enums/moby_class.h"
#include "structs/voice.h"
#include "structs/pad.h"
#include "structs/camera.h"

extern Hero g_hero;
extern ItemDef hoven_item_defs[] NOT_SDA;

/* The animation for standing still: hurt with one health left, on ice, the one for the item in use (only when
   with_item is set), or HERO_ANIM_IDLE. As hero_idle_sequence, for Ratchet and the Hologuise only. */
int l12_hero_idle_sequence(int with_item) {
#define HERO_LEVEL 12
#include "overlays/shared/hero_features.h"
#define item_defs hoven_item_defs
#include "overlays/shared/hero_idle_sequence.inc"
#undef HERO_LEVEL
#undef item_defs
}

extern float g_frame_scale_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern HeroSpeedStep hoven_hero_speed_steps[];

extern void stick_target_v(int, float) __asm__("func_L00_00211F80");

extern int g_current_level_index MACRO_ADDR;

/* The speed over the ground and the turning, for each kind of jump and fall that has its own.
   (help_002284A8.c, adapted from Lombyte's project (GPL-3.0), FUN_L12_00235c08.) Without the state 0x4C arm, the jump
   of Clank from a ledge, which hero_move_state_velocity has. Lombyte's own version of that is FUN_L00_00214658.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/ui_help_00227f10.c, FUN_L12_00235c08. */
void l12_hero_move_state_velocity(void) {
#define HERO_LEVEL 12
#include "overlays/shared/hero_features.h"
#define hero_speed_steps hoven_hero_speed_steps
#include "overlays/shared/hero_move_velocity.inc"
#undef HERO_LEVEL
#undef hero_speed_steps
}
