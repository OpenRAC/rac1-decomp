/* The hero's frame and movement on Blarg: this level has its own copies of functions that the other levels share, as
   one can play as Clank here but not as Giant Clank. Starts at 0x0021D6B8.

   The names with l06_ are the same functions as the ones without; what differs is said at each. The long comments are
   at the shared ones, in hero_idle_and_animation.c and hero_vehicle_and_collision.c. docs/game/hero_motion.md tells
   how it fits together. */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/pad.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/level_runtime_and_menus.h"
#include "asm_functions/shared_levels.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/hero_state.h"
#include "enums/hero_motion.h"
#include "enums/game_mode.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/math/fastfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/hero_update_ground_material.h"
#include "overlays/l06_blarg/hero_idle_and_items.h"
#include "overlays/l06_blarg/hero_movement.h"
#include "overlays/l06_blarg/hero_items_and_hud.h"
#include "structs/collision.h"
#include "enums/item_id.h"
#include "structs/moby_anim.h"
#include "structs/camera.h"
#include "structs/item_def.h"
#include "structs/hit_message.h"
#include "structs/hero_views.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "structs/hero_speed_step.h"
#include "enums/text_id.h"
#include "structs/help.h"
#include "enums/cheat.h"
#include "structs/voice.h"
#include "structs/records.h"
#include "structs/cutscene.h"
#include "enums/hero_anim.h"
#include "structs/hero_attack.h"
#include "structs/usage_stats.h"
#include "pvars/swing_target.h"
#include "enums/ground_type.h"

extern unsigned char hero_globals_base[];
extern CollisionHit blarg_coll_hit;
extern Hero g_hero;
extern struct HeroEase blarg_hero_joint_eases[];

extern ItemDef blarg_item_defs[] NOT_SDA;

/* The animation for standing still: hurt with one health left, the one for the item in use (only when with_item is
   set), or HERO_ANIM_IDLE. There is no ice here; otherwise as hero_idle_sequence. Clank and the Hologuise always get
   0, which is theirs too.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/0021d0a0.c, FUN_L06_0021d0a0. */
int l06_hero_idle_sequence(int with_item) {
#define HERO_LEVEL 6
#include "overlays/shared/hero_features.h"
#define item_defs blarg_item_defs
#include "overlays/shared/hero_idle_sequence.inc"
#undef HERO_LEVEL
#undef item_defs
}

extern int truncate_float_to_s32(float);

extern unsigned char gHaveMorphORay[];
extern unsigned char gCheats[] MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern f32 frame_scale MACRO_ADDR;
extern int blarg_frame_count MACRO_ADDR;


extern float sound_volume[] MACRO_ADDR;
/* The hero's frame when the player is Clank or in the Hologuise. As update_hero_in_vehicle_mode, which tells the
   parts, but without Giant Clank. */
void l06_update_hero_in_vehicle_mode(void) {
#define HERO_LEVEL 6
#include "overlays/shared/hero_features.h"
#define apply_hero_ground_effects l06_apply_hero_ground_effects
#define hero_joint_eases blarg_hero_joint_eases
#define hero_update_transitions l06_hero_update_transitions
#define level_frame_counter blarg_frame_count
#define sound_volumes sound_volume
#include "overlays/shared/hero_vehicle_frame.inc"
#undef HERO_LEVEL
#undef apply_hero_ground_effects
#undef hero_joint_eases
#undef hero_update_transitions
#undef level_frame_counter
#undef sound_volumes
}

extern s32 level_game_mode_q MACRO_ADDR;

/* Makes the hero Ratchet again, with his own moby, where they are. They stand still next, but not in a cutscene,
   which goes on with its own state. The body of the Hologuise is deleted. Clank and Ratchet each have their own
   health, which change places here, and the two mobys of Clank go.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_0021d0a0.c, FUN_L06_00227cf8. */
void l06_exit_hero_vehicle_mode(void) {
#define HERO_LEVEL 6
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState HeroL06_TrySetMoveState
#define level_game_mode level_game_mode_q
#include "overlays/shared/hero_exit_vehicle.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
#undef level_game_mode
}

/* Looks for a wall ahead with two rays, one at 0.37 and one near the feet, and takes the speed into it out of the
   velocity, so that the hero slides along it. A wall is steeper than 50 degrees, or slippery ground
   (GROUND_SLIPPERY, GROUND_SLIPPERY_NO_LEDGE) at the feet. The rays go the way the hero moves, or with use_facing
   set the way they face. Not with the Magneboots at work. Clank is smaller, so his upper ray is a little lower and
   shorter. */
void l06_clip_hero_velocity_against_probed_surfaces(int use_facing) {
#define HERO_LEVEL 6
#include "overlays/shared/hero_features.h"
#define coll_hit_result blarg_coll_hit
#include "overlays/shared/hero_clip_velocity.inc"
#undef HERO_LEVEL
#undef coll_hit_result
}

extern s32 coll_sphere_v(void *, s32, s32, f32) __asm__("func_L00_001F10E0");
extern s32 coll_capsule_v(void *, s32, f32, s32, f32) __asm__("func_L00_001F1D20");
extern s32 coll_sphere_hero_groups_v(void *, f32) __asm__("func_L00_001F34F0");

/* Pushes the hero out of what they are in, 8 times at most. Returns 1 when that worked, and -1 when it moved them
   too far; with tries 15, the last call, it then moves them by one radius that way.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/0021d0a0.c, FUN_L06_0022a1d0. */
s32 l06_resolve_hero_current_position_collisions(s32 tries) {
#define HERO_LEVEL 6
#include "overlays/shared/hero_features.h"
#define coll_hit_result blarg_coll_hit
#define coll_sphere(radius, pos, mask, ignore) coll_sphere_v(pos, mask, (s32)(ignore), radius)
#define coll_sphere_hero_groups(radius, pos) coll_sphere_hero_groups_v(pos, radius)
#define rig_probe(radius, height, pos, mask, ignore) coll_capsule_v(pos, mask, radius, (s32)(ignore), height)
#include "overlays/shared/hero_push_out.inc"
#undef HERO_LEVEL
#undef coll_hit_result
#undef coll_sphere
#undef coll_sphere_hero_groups
#undef rig_probe
}

struct Moby;
struct Manip;
struct GifEntry;
struct AnimSeq;
extern HeroFidgetTimer l06_idle_fidget_wait_timers[];
extern u8 gHaveBoltGrabber NOT_SDA;
extern f32 g_frame_time MACRO_ADDR;

extern void l06_exit_hero_vehicle_mode(void);

extern struct PadState g_controller_state;
extern int level_game_mode_s SDATA(level_game_mode_q); /* KEPT: the same variable, read through the gp here */
/* The last part of hero_update: tilts the hero (update_hero_tilt), counts all their timers, and works out a few
   places that others use. A hero lower than 1 unit in the level starts again, after a fade to black. As
   l01_update_hero_timers_and_reach_state, with the smaller body and reach of Clank.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/0021d0a0.c, FUN_L06_002348d0. */
void l06_update_hero_timers_and_reach_state(void) {
#define HERO_LEVEL 6
#include "overlays/shared/hero_features.h"
#define enter_hero_vehicle_mode l01_enter_hero_vehicle_mode
#define exit_hero_vehicle_mode l06_exit_hero_vehicle_mode
#define hero_countdown_records l06_idle_fidget_wait_timers
#include "overlays/shared/hero_timers.inc"
#undef HERO_LEVEL
#undef enter_hero_vehicle_mode
#undef exit_hero_vehicle_mode
#undef hero_countdown_records
}

/* Lets the hero stand still, in the state that the body they are in has for it. */
void l06_set_hero_idle_state_for_vehicle_mode(void){
#define HERO_LEVEL 6
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState HeroL06_TrySetMoveState
#include "overlays/shared/hero_stand_still.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
}

/* In how many frames the hero lands. a: how many frames ahead to look for ground, and the answer when there is none.
   b: the gravity per frame. c: the height of the ground, or -1 to look for it; with gravity that is not down it
   always looks. Ground steeper than 50 degrees does not count, but only while gravity is straight down. Solves
   height + speed * n - b * (n * n - n) / 2 = ground; the ray goes to n * n + n.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00242950.c, FUN_L06_00242950. */
f32 l06_predict_hero_trajectory_intercept_time(f32 a, f32 b, f32 c) {
#define HERO_LEVEL 6
#include "overlays/shared/hero_features.h"
#define coll_hit_result blarg_coll_hit
#include "overlays/shared/hero_landing_time.inc"
#undef HERO_LEVEL
#undef coll_hit_result
}
