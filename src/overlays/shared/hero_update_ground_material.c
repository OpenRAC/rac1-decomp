/* The hero's frame and movement on Novalis: this level has its own copies of functions that the other levels share, as
   it has no Clank to play as and no Giant Clank. Starts at 0x002274A8.

   The names with l01_ are the same functions as the ones without; what differs is said at each. The long comments are
   at the shared ones, in hero_idle_and_animation.c and hero_vehicle_and_collision.c. docs/game/hero_motion.md tells
   how it fits together. */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "enums/item_id.h"
#include "structs/pad.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/level_runtime_and_menus.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "game/math/fastfunc.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "enums/moby_class.h"
#include "structs/collision.h"
#include "structs/hit_message.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/l01_novalis/hero_idle_and_items.h"
#include "overlays/l01_novalis/hero_items_and_hud.h"
#include "game/moby/mobyutil.h"
#include "structs/hero_speed_step.h"
#include "structs/camera.h"
#include "structs/hero_views.h"
#include "enums/text_id.h"
#include "structs/help.h"
#include "enums/cheat.h"
#include "structs/voice.h"
#include "structs/hero_attack.h"
#include "structs/records.h"
#include "structs/usage_stats.h"
#include "pvars/swing_target.h"
#include "enums/ground_type.h"
#include "structs/item_def.h"
#include "structs/moby_anim.h"
#include "enums/hero_anim.h"
#include "structs/target_info.h"
#include "structs/moby_ride.h"
#include "enums/game_mode.h"
#include "enums/hero_motion.h"
#include "structs/music.h"

extern CollisionHit novalis_coll_hit;
extern Hero g_hero;
extern struct HeroEase novalis_hero_joint_eases[];
extern int pad_held;

extern unsigned char hero_globals_base[];
extern ItemDef novalis_item_defs[];

/* The animation for standing still: hurt with one health left, the one for the item in use (only when with_item is
   set), or HERO_ANIM_IDLE. There is no ice here; otherwise as hero_idle_sequence. */
int l01_hero_idle_sequence(int with_item) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define item_defs novalis_item_defs
#include "overlays/shared/hero_idle_sequence.inc"
#undef HERO_LEVEL
#undef item_defs
}

/* Plays a footstep when `on` is set. With the Magneboots on it is their sound. */
void l01_play_hero_footstep(int ground, int foot, int on) {
    if (on != 0) {
        struct Moby *boots = g_hero.items[1].moby;
        int magneboots = 0;
        if (boots != 0) {
            magneboots = boots->oclass == MOBY_CLASS_MAGNEBOOTS;
        }
        play_footstep(ground, foot, magneboots, 0, g_hero.moby);
    }
}
extern unsigned char gHaveMorphORay[];
extern unsigned char gCheats[] MACRO_ADDR;
extern int novalis_frame_count MACRO_ADDR;

extern int truncate_float_to_s32(float);

extern void l01_apply_hero_ground_effects(void);

/* The hero's frame in the Hologuise, the only other body on Novalis. As Ratchet it stops after the move. The glow of
   the Hologuise beats faster the more a Sentrybot is on alert (glow_pulse_level). Choosing another item takes the
   Hologuise off, and so does magnet ground when the Magneboots are owned. */
void l01_update_hero_in_vehicle_mode(void) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define apply_hero_ground_effects l01_apply_hero_ground_effects
#define hero_joint_eases novalis_hero_joint_eases
#define hero_update_transitions l01_hero_update_transitions
#define level_frame_count novalis_frame_count
#include "overlays/shared/hero_vehicle_frame.inc"
#undef HERO_LEVEL
#undef apply_hero_ground_effects
#undef hero_joint_eases
#undef hero_update_transitions
#undef level_frame_count
}

extern void l01_update_hero_in_vehicle_mode(void);

extern void l01_check_ledge_grab(void);

extern void l01_update_hero_color_and_item_tint(void);

/* The hero's whole frame, as coordinate_hero_frame_update but without the rails to grind on or hang from. Outside the
   map the screen fades to black and the hero starts again. */
void l01_coordinate_hero_frame_update(void) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define apply_hero_ground_effects l01_apply_hero_ground_effects
#define check_ledge_grab l01_check_ledge_grab
#define hero_update_transitions l01_hero_update_transitions
#define update_hero_color_and_item_tint l01_update_hero_color_and_item_tint
#define update_hero_in_vehicle_mode l01_update_hero_in_vehicle_mode
#include "overlays/shared/hero_frame.inc"
#undef HERO_LEVEL
#undef apply_hero_ground_effects
#undef check_ledge_grab
#undef hero_update_transitions
#undef update_hero_color_and_item_tint
#undef update_hero_in_vehicle_mode
}

extern float g_frame_time MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern unsigned char gold_weapon_purchased[];

/* Blinks the hero black and blue, three frames of four black, for the first half second of dying by electricity or
   under water, and while shocked in the water of Quartu and the Fleet (which never happens here). A gold weapon gets
   its shine.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00226f10.c, FUN_L01_00228e38. */
void l01_update_hero_color_and_item_tint(void) {
    /* three scalars, not an array: an int[3] changes the stack layout */
    int red, green, blue;
    int blink;

    blink = 0;
    if (g_hero.state.current == HERO_STATE_ELECTRIC_DEATH || g_hero.state.current == HERO_STATE_DYING_UNDERWATER)
        blink = g_hero.state_timer < scale_ticks(30);
    if (g_current_level_index == LEVEL_QUARTU || g_current_level_index == LEVEL_FLEET) {
        if (g_hero.state.current == HERO_STATE_SWIM_HURT && g_hero.state_timer < scale_ticks(20))
            blink = 1;
    }
    if (blink) {
        get_moby_color(g_hero.moby, &red, &green, &blue);
        if (g_hero.state_timer % 4 < 3) {
            red = 0;
            green = 0;
            blue = 0;
        } else {
            red = 144;
            green = 144;
            blue = 240;
        }
        set_moby_color(g_hero.moby, red, green, blue);
        copy_hero_color_to_item_mobys();
    }
    if (g_hero.items[0].item_id >= 0 && gold_weapon_purchased[g_hero.items[0].item_id] != 0 &&
        g_hero.items[0].moby != 0)
        update_item_tint_from_hero(g_hero.items[0].moby, g_hero.moby);
}

/* Acts on the kind of ground (ground_type) the hero is on: first a flag for it, then the states that such ground
   starts. Shorter than apply_hero_ground_effects of the other levels; sliding away, sinking,
   and on Gemlik the deadly ground. */
void l01_apply_hero_ground_effects(void) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState l01_HeroEnterMoveState
#include "overlays/shared/hero_ground_effects.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
}

/* Looks for an edge ahead that the hero can hang from, and stores where. As check_ledge_grab, which tells the steps,
   but without the sizes for Clank. */
void l01_check_ledge_grab(void) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define coll_hit_result novalis_coll_hit
#include "overlays/shared/hero_ledge_grab.inc"
#undef HERO_LEVEL
#undef coll_hit_result
}


/* Adds to v an xy offset of length 2r in direction ang. */
static inline void circle_offset(Vec4 *v, f32 ang, f32 r) {
    r += r;
    v->f[0] += FastCos(ang) * r;
    v->f[1] += FastSin(ang) * r;
}

/* Whether the hero would reach a ledge if they were at `pos` and faced *dir: the search of l01_check_ledge_grab from
   another place, which stores nothing. A wall that ends in a ledge is no wall to jump from. Constants live in locals
   because retail loads each one once.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00226f10.c, FUN_L01_0022d838. */
int l01_probe_hero_ledge_edge(Vec4 *pos, f32 *dir) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define coll_hit_result novalis_coll_hit
#include "overlays/shared/hero_ledge_edge.inc"
#undef HERO_LEVEL
#undef coll_hit_result
}

extern unsigned char hero_globals_base[] NOT_SDA;

extern void hero_update_items();

extern void l01_update_hero_collision_capsule_dimensions(void);

/* Makes the player somebody else than Ratchet: mode is HERO_AS_*, state the one to start in, and body the moby to
   play as, which takes the place of Ratchet's. Ratchet's own moby stays, hidden and without collision. */
void l01_enter_hero_vehicle_mode(int mode, int state, char *body) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState l01_HeroEnterMoveState
#define update_hero_collision_capsule_dimensions l01_update_hero_collision_capsule_dimensions
#include "overlays/shared/hero_enter_vehicle.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
#undef update_hero_collision_capsule_dimensions
}

extern int novalis_game_mode MACRO_ADDR;

/* Makes the hero Ratchet again, with his own moby, where they are. They stand still next, but not in a cutscene,
   which goes on with its own state. The body of the Hologuise is deleted. */
void l01_exit_hero_vehicle_mode(void) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState l01_HeroEnterMoveState
#define level_game_mode novalis_game_mode
#include "overlays/shared/hero_exit_vehicle.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
#undef level_game_mode
}

extern s32 novalis_game_mode MACRO_ADDR;
extern struct HitMessage novalis_moby_hits[];

extern s32 hero_hit_count MACRO_ADDR;
extern f32 g_frame_time MACRO_ADDR;

/* Takes the hit that is linked to the hero, if there is one and they can be hurt. With arg 0 it only counts the hit,
   takes the health of Giant Clank and says so. Else it starts the right hurt or dying state and pushes the hero away.
   Returns 1 when there was a hit, but 0 on a rail, where it only sets grind_hit.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00226f10.c, FUN_L01_00231580. */
s32 l01_hero_check_damage(s32 arg) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState l01_HeroEnterMoveState
#define level_game_mode novalis_game_mode
#define moby_hits novalis_moby_hits
#include "overlays/shared/hero_check_damage.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
#undef level_game_mode
#undef moby_hits
}

extern f32 frame_scale MACRO_ADDR;
extern f32 g_frame_scale_sq MACRO_ADDR;

f32 ApproachValue_v(f32, f32, f32 *) __asm__("func_00214D28");

/* Sets how large the hero's collision capsule should be, by body and by what they do, and eases to it: 0.2 lower at
   the bottom while falling, cut off at the top while crouching, without height while swimming. Not while a wall is
   nearer than half the radius, so that it does not grow into the wall (assumed).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00226f10.c, FUN_L01_00231ae0. */
void l01_update_hero_collision_capsule_dimensions(void){
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_capsule_size.inc"
#undef HERO_LEVEL
}

extern HeroSpeedStep novalis_hero_speed_steps[];
extern void stick_target_v(int, float) __asm__("func_L00_00211F80");

/* Sets target_speed from how far the stick is pushed: the speed of the walk or of the run (HeroSpeedStep). Wading is
   a fifth slower, but 2.5 units a second at least.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00226f10.c, FUN_L01_00232290. */
void l01_update_hero_target_speed_from_stick(void) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define hero_speed_steps novalis_hero_speed_steps
#include "overlays/shared/hero_stick_speed.inc"
#undef HERO_LEVEL
#undef hero_speed_steps
}

/* Looks for a wall ahead with two rays, one at 0.37 and one near the feet, and takes the speed into it out of the
   velocity, so that the hero slides along it. A wall is steeper than 50 degrees, or slippery ground
   (GROUND_SLIPPERY, GROUND_SLIPPERY_NO_LEDGE) at the feet. The rays go the way the hero moves, or with use_facing
   set the way they face. Not with the Magneboots at work. */
void l01_clip_hero_velocity_against_probed_surfaces(int use_facing) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define coll_hit_result novalis_coll_hit
#include "overlays/shared/hero_clip_velocity.inc"
#undef HERO_LEVEL
#undef coll_hit_result
}

/* Looks for the ground below the hero: how far it is, how steep, what kind, and which moby.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00226f10.c, FUN_L01_00232dc0. */
void l01_update_hero_ground_contact_and_surface_slopes(void) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define coll_hit_result novalis_coll_hit
#include "overlays/shared/hero_ground_contact.inc"
#undef HERO_LEVEL
#undef coll_hit_result
}

/* Pushes the hero out of what they are in, 8 times at most. Returns 1, or -1 when it moved them more than 1.5 radii of
   the capsule; with tries 15, the last call, it then moves them by one radius that way. */
int l01_resolve_hero_current_position_collisions(int tries) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define coll_hit_result novalis_coll_hit
#include "overlays/shared/hero_push_out.inc"
#undef HERO_LEVEL
#undef coll_hit_result
}

/* Steers the velocity toward move_yaw and target_speed, by step at most in a frame. Turning back is quicker: step
   times 1.5 across the way they go, up to 3 against it. In a jump against something that blocks them the hero only
   gets 2.1 units a second. Where down is not straight down only the length changes, and the velocity goes the way
   they face. */
void l01_steer_hero_planar_velocity(float step){
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_steer_velocity.inc"
#undef HERO_LEVEL
}

extern HeroFidgetTimer novalis_idle_fidget_wait_timers[];
extern u8 item_available[];

extern void l01_exit_hero_vehicle_mode(void);

extern struct PadState g_controller_state;
extern int level_game_mode_s SDATA(novalis_game_mode); /* KEPT: the same variable, read through the gp here */
/* The last part of hero_update: tilts the hero (update_hero_tilt), counts all their timers, and works out a few
   places that others use. A hero lower than 1 unit in the level starts again, after a fade to black. The Hologuise
   goes on or off when vehicle_toggle_timer runs out; a Square press in those 18 frames, when it comes off, puts the
   wrench in the hand. still_frames counts how long a falling hero has not really moved: stuck. reach_distance and
   reach_height are how far bolts and the like come to them, four times as far and 2.6 times as high with the Bolt
   Grabber.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00226f10.c, FUN_L01_0023c710. */
void l01_update_hero_timers_and_reach_state(void) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define enter_hero_vehicle_mode l01_enter_hero_vehicle_mode
#define exit_hero_vehicle_mode l01_exit_hero_vehicle_mode
#define gHaveBoltGrabber item_available[ITEM_BOLT_GRABBER]
#define hero_countdown_records novalis_idle_fidget_wait_timers
#include "overlays/shared/hero_timers.inc"
#undef HERO_LEVEL
#undef enter_hero_vehicle_mode
#undef exit_hero_vehicle_mode
#undef gHaveBoltGrabber
#undef hero_countdown_records
}

/* Lets the hero stand still, in the state that the body they are in has for it. */
void l01_set_hero_idle_state_for_vehicle_mode(void) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState l01_HeroEnterMoveState
#include "overlays/shared/hero_stand_still.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
}

extern int l01_hero_idle_sequence(int a);
extern int novalis_hero_run_step_start_frames_1 MACRO_ADDR;

/* What the hero does when a move ends on the ground: crouch while R1 or R2 is held, run when the stick is pushed,
   stop when they are still fast, or stand still once they have been on the ground for a while. Run and stop start
   with their own blend, so that the end of the move flows into them. */
void l01_update_hero_locomotion_state(void) {
#define HERO_LEVEL 1
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState l01_HeroEnterMoveState
#define g_frame_time_s g_frame_time
#define hero_idle_sequence l01_hero_idle_sequence
#define hero_run_step_start_frames_1 novalis_hero_run_step_start_frames_1
#include "overlays/shared/hero_stand_or_run.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
#undef g_frame_time_s
#undef hero_idle_sequence
#undef hero_run_step_start_frames_1
}

/* Hides the hero. */
void l01_hide_hero_moby(void) {
    g_hero.moby->flags |= MOBY_HIDDEN;
}

/* Shows the hero again.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00226f10.c, FUN_L01_00248900. */
void l01_show_hero_moby(void) {
    g_hero.moby->flags &= ~MOBY_HIDDEN;
}
