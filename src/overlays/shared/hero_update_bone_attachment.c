/* The hero's frame and movement on Quartu: this level has its own copies of functions that the other levels share, as
   one can play as Giant Clank here but not as Clank. Starts at 0x001FFED0.

   The names with l15_ are the same functions as the ones without; what differs is said at each. The long comments are
   at the shared ones, in hero_idle_and_animation.c and hero_vehicle_and_collision.c. docs/game/hero_motion.md tells
   how it fits together. */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/pad.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/level_runtime_and_menus.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "data/level_15.h"
#include "game/ui/hud.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "structs/collision.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/l15_quartu/hero_idle_animation.h"
#include "overlays/l15_quartu/hero_movement.h"
#include "overlays/l15_quartu/hero_hud_and_actions.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyutil.h"
#include "enums/item_id.h"
#include "structs/moby_anim.h"
#include "structs/camera.h"
#include "structs/item_def.h"
#include "structs/hit_message.h"
#include "structs/hero_views.h"
#include "enums/moby_class.h"
#include "structs/hero_speed_step.h"
#include "enums/text_id.h"
#include "structs/help.h"
#include "enums/cheat.h"
#include "structs/voice.h"
#include "enums/hero_anim.h"
#include "structs/hero_attack.h"
#include "structs/records.h"
#include "structs/usage_stats.h"
#include "pvars/swing_target.h"
#include "enums/ground_type.h"
#include "structs/target_info.h"
#include "enums/hero_motion.h"
#include "enums/game_mode.h"

extern unsigned char screen_globals_base[];
extern unsigned char hero_globals_base[];
extern CollisionHit quartu_coll_hit;
extern Hero g_hero;
extern struct HeroEase quartu_hero_joint_eases[];

extern unsigned char gCheats[] MACRO_ADDR;
extern unsigned char gHaveMorphORay[];
extern int quartu_frame_count MACRO_ADDR;

extern int truncate_float_to_s32(float);

/* The hero's frame when the player is in the Hologuise or is Giant Clank. As update_hero_in_vehicle_mode, which
   tells the parts, but without Clank. */
void l15_update_hero_in_vehicle_mode(void) {
#define HERO_LEVEL 15
#include "overlays/shared/hero_features.h"
#define apply_hero_ground_effects l15_apply_hero_ground_effects
#define hero_joint_eases quartu_hero_joint_eases
#define hero_update_transitions l15_hero_update_transitions
#define level_frame_count quartu_frame_count
#include "overlays/shared/hero_vehicle_frame.inc"
#undef HERO_LEVEL
#undef apply_hero_ground_effects
#undef hero_joint_eases
#undef hero_update_transitions
#undef level_frame_count
}

/* Gives the item in the hand its shine when it is a gold weapon. */
void update_enabled_item_tint_from_hero(void) {
    int id = g_hero.items[0].item_id;
    if (id >= 0 && VIA_BASE(gold_weapon_purchased)[id] != 0) {
        Moby *item = g_hero.items[0].moby;
        if (item != 0) {
            update_item_tint_from_hero(item, g_hero.moby);
        }
    }
}

extern float g_frame_time MACRO_ADDR;

extern char quartu_hero_bob_attach_euler[];
extern void bob_moby_v(char *, float *, float *, float, float) __asm__("func_L00_00263B78");
/* Bobs the hero up and down on the hoverboard, while it is on the ground, and the board goes along. As
   apply_hero_vertical_oscillation, but without the part for freezing in ice water. */
void l15_apply_hero_vertical_oscillation(void) {
#define HERO_LEVEL 15
#include "overlays/shared/hero_features.h"
#define hero_bob_attach_euler quartu_hero_bob_attach_euler
#include "overlays/shared/hero_bob.inc"
#undef HERO_LEVEL
#undef hero_bob_attach_euler
}

extern int quartu_game_mode MACRO_ADDR;

/* Makes the hero Ratchet again, with his own moby, where they are. They stand still next, but not in a cutscene,
   which goes on with its own state. The body of the Hologuise is deleted. Giant Clank also loses his element of the
   HUD. */
void l15_exit_hero_vehicle_mode(void) {
#define HERO_LEVEL 15
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState l15_HeroEnterMoveState
#define level_game_mode quartu_game_mode
#include "overlays/shared/hero_exit_vehicle.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
#undef level_game_mode
}

extern f32 frame_scale MACRO_ADDR;
extern f32 g_frame_scale_sq MACRO_ADDR;
extern f32 g_frame_time MACRO_ADDR;

f32 ApproachValue_v(f32, f32, f32 *) __asm__("func_00214D28");

/* Sets how large the hero's collision capsule should be, by body and by what they do, and eases to it: 0.2 lower at
   the bottom while falling, cut off at the top while crouching, without height while swimming. Not while a wall is
   nearer than half the radius, so that it does not grow into the wall (assumed). Giant Clank is about 6.5 times as
   high as Ratchet and 8 times as wide.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_001ff938.c, FUN_L15_00209450. */
void l15_update_hero_collision_capsule_dimensions(void){
#define HERO_LEVEL 15
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_capsule_size.inc"
#undef HERO_LEVEL
}

/* Looks for a wall ahead with two rays, one at 0.37 and one near the feet, and takes the speed into it out of the
   velocity, so that the hero slides along it. A wall is steeper than 50 degrees, or slippery ground
   (GROUND_SLIPPERY, GROUND_SLIPPERY_NO_LEDGE) at the feet. The rays go the way the hero moves, or with use_facing
   set the way they face. Not with the Magneboots at work. Giant Clank looks from 1.5 high and 5 units ahead. */
void l15_clip_hero_velocity_against_probed_surfaces(int use_facing) {
#define HERO_LEVEL 15
#include "overlays/shared/hero_features.h"
#define coll_hit_result quartu_coll_hit
#include "overlays/shared/hero_clip_velocity.inc"
#undef HERO_LEVEL
#undef coll_hit_result
}

extern int g_current_level_index MACRO_ADDR;
/* Looks for the ground below the hero: how far it is, how steep, what kind, and which moby.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_001fe778.c, FUN_L15_0020a7a0. */
void l15_update_hero_ground_contact_and_surface_slopes(void) {
#define HERO_LEVEL 15
#include "overlays/shared/hero_features.h"
#define coll_hit_result quartu_coll_hit
#include "overlays/shared/hero_ground_contact.inc"
#undef HERO_LEVEL
#undef coll_hit_result
}

extern HeroFidgetTimer quartu_idle_fidget_wait_timers[];
extern u8 gHaveBoltGrabber NOT_SDA;

extern void l15_exit_hero_vehicle_mode(void);

extern struct PadState g_controller_state;
extern int level_game_mode_s SDATA(quartu_game_mode); /* KEPT: the same variable, read through the gp here */
/* The last part of hero_update: tilts the hero (update_hero_tilt), counts all their timers, and works out a few
   places that others use. A hero lower than 1 unit in the level starts again, after a fade to black. As
   l01_update_hero_timers_and_reach_state, with the larger body and reach of Giant Clank, and the pause between two of
   their Triangle attacks.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/001ff938.c, FUN_L15_00215e58. */
void l15_update_hero_timers_and_reach_state(void) {
#define HERO_LEVEL 15
#include "overlays/shared/hero_features.h"
#define exit_hero_vehicle_mode l15_exit_hero_vehicle_mode
#define hero_countdown_records quartu_idle_fidget_wait_timers
#include "overlays/shared/hero_timers.inc"
#undef HERO_LEVEL
#undef exit_hero_vehicle_mode
#undef hero_countdown_records
}

/* Lets the hero stand still, in the state that the body they are in has for it. */
void l15_set_hero_idle_state_for_vehicle_mode(void) {
#define HERO_LEVEL 15
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState l15_HeroEnterMoveState
#include "overlays/shared/hero_stand_still.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
}
