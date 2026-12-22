/* What happens to the hero when something hits them, as Batalia has it. Starts at 0x00222E18.

   The mobys that hit leave a HitMessage for the hero's moby; this turns it into a state, a push and lost health.
   docs/game/hero_motion.md tells more. */
#include "common.h"
#include "structs/moby.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/vector.h"
#include "data/executable.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "enums/moby_class.h"
#include "structs/hit_message.h"
#include "asm_functions/executable.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/l08_batalia/hero_idle_and_items.h"

extern Hero g_hero;
extern s32 batalia_game_mode MACRO_ADDR;
extern struct HitMessage l08_moby_hit_records[];
extern s32 g_current_level_index MACRO_ADDR;

extern s32 hero_hit_count MACRO_ADDR;
extern f32 g_frame_time MACRO_ADDR;

/* Takes the hit that is linked to the hero, if there is one and they can be hurt.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00222800.c, FUN_L08_00222800. */
s32 l08_hero_check_damage(s32 arg) {
#define HERO_LEVEL 8
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState Hero_TryMoveStateL08
#define level_game_mode batalia_game_mode
#define moby_hits l08_moby_hit_records
#include "overlays/shared/hero_check_damage.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
#undef level_game_mode
#undef moby_hits
}
