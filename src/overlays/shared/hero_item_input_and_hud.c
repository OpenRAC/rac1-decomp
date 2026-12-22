/* One function: hero_update_transitions, which decides each frame what the hero does next, from the buttons, the
   stick and what is around them. It also opens the item selector, goes back to the weapon before this one on two
   presses of Triangle, and shows the HUD for it; docs/game/hero_items.md tells how that fits with the rest. This is
   the copy of levels 00, 04, 07, 09, 10 and 13. Starts at 0x0022A340 (was help_0022A340.c). */
#include "common.h"
#include "include_asm.h"
#include "enums/moby_class.h"
#include "enums/item_id.h"
#include "structs/usage_stats.h"
#include "structs/pad.h"
#include "structs/hero.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_high_jump_input.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "structs/hero_views.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/sound_playback.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/frame_counts.h"
#include "game/ui/hud.h"
#include "structs/hero_speed_step.h"
#include "structs/moby.h"
#include "structs/moby_anim.h"
#include "enums/hero_anim.h"
#include "structs/hero_attack.h"
#include "structs/item_def.h"
#include "structs/camera.h"
#include "structs/records.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/hit_message.h"
#include "enums/ground_type.h"

extern int gameplay_event_frame_count MACRO_ADDR;
extern Hero g_hero;
typedef int u128 __attribute__((mode(TI)));
extern PadState g_controller_state;
extern char voice_pool[];
extern MoveUsage usage_stats[];

extern unsigned char item_available[];
extern int gBolts MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern int quick_swap_item MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern float level_death_height MACRO_ADDR;
extern int level_help_message_owner MACRO_ADDR;
extern int hero_run_step_start_frames_1 MACRO_ADDR;
extern int hero_hover_end_tap_timer SDATA(hero_hover_end_tap_timer);
extern CameraSystem gCameraLvl;
extern float camera_yaw;
extern int level_render_setup_packet_default;
extern struct HeroEase hero_joint_eases[];
extern HeroIdleFidget idle_fidgets[];
extern ItemDef item_defs[];
extern HeroAttack attack_records[];
extern HeroSpeedStep hero_speed_steps[];

extern void stick_target_v(int, float) __asm__("func_L00_00211F80");

extern int truncate_float_to_s32(float);

/* Looks whether the state the hero is in ends, and which one comes next. */
void hero_update_transitions(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_update_transitions.inc"
#undef HERO_LEVEL
}
