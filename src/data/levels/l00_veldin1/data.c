/* Level 00 (Veldin), its data records
   data: 0x00166100 to 0x001EA630
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/burst_colors.h"
#include "structs/camera.h"
#include "structs/data/game_ui_pause.h"
#include "structs/dialog.h"
#include "structs/hero.h"
#include "structs/hero_attack.h"
#include "structs/hero_views.h"
#include "structs/hit_message.h"
#include "structs/hud.h"
#include "structs/level_file.h"
#include "structs/map.h"
#include "structs/menu.h"
#include "structs/mission.h"
#include "structs/moby.h"
#include "structs/moby_anim.h"
#include "structs/point_light.h"
#include "structs/records.h"
#include "structs/slideshow.h"
#include "structs/small_records.h"
#include "structs/suck_record.h"
#include "structs/vector.h"
#include "structs/wind.h"

float pulse_waveform_slots[] DATA_SECTION(D_L00_00166100) = {
#include "data_inc/l00/D_L00_00166100.inc"
};

u32 gCameraLvl[80] DATA_SECTION(D_L00_00166D80) = {0};

u32 level_camera_pos[2] DATA_SECTION(D_L00_00166EC0) = {0};

float D_L00_00166EC8[2] DATA_SECTION(D_L00_00166EC8) = {0};

u32 level_camera_rot[2] DATA_SECTION(D_L00_00166ED0) = {0};

float camera_yaw[2] DATA_SECTION(D_L00_00166ED8) = {0};

u32 D_L00_00166EE0[8] DATA_SECTION(D_L00_00166EE0) = {0};

Camera *g_current_follow_cam DATA_SECTION(D_L00_00166F00) = 0;

u32 level_previous_camera[3] DATA_SECTION(D_L00_00166F04) = {0};

u32 level_camera_follow[8] DATA_SECTION(D_L00_00166F10) = {0};

u32 camera_view_up_axis[4] DATA_SECTION(D_L00_00166F30) = {0};

float camera_view_vertical_axis[29] DATA_SECTION(D_L00_00166F40) = {0};

float camera_hero_side_dist[14] DATA_SECTION(D_L00_00166FB4) = {0};

float camera_ground_dz DATA_SECTION(D_L00_00166FEC) = 0;

short camera_blend_phase[112] DATA_SECTION(D_L00_00166FF0) = {0};

u32 level_camera_matrix[4] DATA_SECTION(D_L00_001670D0) = {0};

u32 camera_lateral_axis[4] DATA_SECTION(D_L00_001670E0) = {0};

u32 player_camera_up_axis[4] DATA_SECTION(D_L00_001670F0) = {0};

u32 D_L00_00167100[5] DATA_SECTION(D_L00_00167100) = {0};

u32 camera_is_underwater_lvl[79] DATA_SECTION(D_L00_00167114) = {0};

u32 gCameraSlotsLvl[1948] DATA_SECTION(D_L00_00167250) = {0};

u32 follow_cam_defaults_ptr[12] DATA_SECTION(D_L00_001690C0) = {0};

u32 gCamPostUpdFuncsLvl[20] DATA_SECTION(D_L00_001690F0) = {0};

int l00_reticle_submission_queue[52] DATA_SECTION(D_L00_00169140) = {0};

u32 active_camera_saved_state_storage[160] DATA_SECTION(D_L00_00169210) = {0};

u32 gCamPrevStateLvl[320] DATA_SECTION(D_L00_00169490) = {0};

int level_camera_present_flags[60] DATA_SECTION(D_L00_00169990) = {0};

int debug_font_glyph_texture_coordinates[] DATA_SECTION(D_L00_00169A80) = {
#include "data_inc/l00/D_L00_00169A80.inc"
};

int debug_font_glyph_advances[] DATA_SECTION(D_L00_00169C00) = {
#include "data_inc/l00/D_L00_00169C00.inc"
};

u32 frame_roll_counters_base[222] DATA_SECTION(D_L00_00169D80) = {0};

int level_draw_globals_live[18] DATA_SECTION(D_L00_0016A0F8) = {0};

u32 debug_text_queue_buffer[512] DATA_SECTION(D_L00_0016A140) = {0};

u32 l00_debug_text_queue_entries[] DATA_SECTION(D_L00_0016A940) = {
#include "data_inc/l00/D_L00_0016A940.inc"
};

u32 gDebugFreeCamLvl[5] DATA_SECTION(D_L00_0016C158) = {0};

u32 D_L00_0016C16C[] DATA_SECTION(D_L00_0016C16C) = {
#include "data_inc/l00/D_L00_0016C16C.inc"
};

int level_render_setup_packet_default[] DATA_SECTION(D_L00_0016C880) = {
#include "data_inc/l00/D_L00_0016C880.inc"
};

u32 level_render_setup_packet_alt[] DATA_SECTION(D_L00_0016C8B0) = {
#include "data_inc/l00/D_L00_0016C8B0.inc"
};

u32 cutscene_state[4] DATA_SECTION(D_L00_0016C960) = {0};

u32 cutscene_hero_pos[8] DATA_SECTION(D_L00_0016C970) = {0};

s32 level_cutscene_scene[8] DATA_SECTION(D_L00_0016C990) = {0};

u32 D_L00_0016C9B0[100] DATA_SECTION(D_L00_0016C9B0) = {0};

u32 render_view_params[44] DATA_SECTION(D_L00_0016CB40) = {0};

u32 render_view_tan_half_fov[116] DATA_SECTION(D_L00_0016CBF0) = {0};

u32 D_L00_0016CDC0[48] DATA_SECTION(D_L00_0016CDC0) = {0};

u32 D_L00_0016CE80[1216] DATA_SECTION(D_L00_0016CE80) = {0};

u32 ground_shadow_entries[256] DATA_SECTION(D_L00_0016E180) = {0};

int D_L00_0016E580[] DATA_SECTION(D_L00_0016E580) = {
#include "data_inc/l00/D_L00_0016E580.inc"
};

u32 glints[1328] DATA_SECTION(D_L00_0016EB40) = {0};

u8 D_L00_00170000 DATA_SECTION(D_L00_00170000) = 0;

u8 D_L00_00170001[2] DATA_SECTION(D_L00_00170001) = {0};

u8 D_L00_00170003[4] DATA_SECTION(D_L00_00170003) = {0};

u8 D_L00_00170007[8] DATA_SECTION(D_L00_00170007) = {0};

u8 D_L00_0017000F[3] DATA_SECTION(D_L00_0017000F) = {0};

u8 D_L00_00170012[3] DATA_SECTION(D_L00_00170012) = {0};

u8 D_L00_00170015[2] DATA_SECTION(D_L00_00170015) = {0};

u8 D_L00_00170017[2] DATA_SECTION(D_L00_00170017) = {0};

u8 D_L00_00170019[9] DATA_SECTION(D_L00_00170019) = {0};

u8 D_L00_00170022[31] DATA_SECTION(D_L00_00170022) = {0};

u8 D_L00_00170041[12563] DATA_SECTION(D_L00_00170041) = {0};

u32 freeze_mode_before[] DATA_SECTION(D_L00_00173154) = {
#include "data_inc/l00/D_L00_00173154.inc"
};

TimedText timed_text_records[] DATA_SECTION(D_L00_00173180) = {
#include "data_inc/l00/D_L00_00173180.inc"
};

char slideshow_image_end_times[16] DATA_SECTION(D_L00_00173CF0) =
#include "data_inc/l00/D_L00_00173CF0.inc"
    ;

int slideshow_slide_end_times[] DATA_SECTION(D_L00_00173D00) = {
#include "data_inc/l00/D_L00_00173D00.inc"
};

u32 D_L00_00173E00[64] DATA_SECTION(D_L00_00173E00) = {0};

u32 lvl_resource_buffers DATA_SECTION(D_L00_00173F00) = 0;

int movie_work_buffer DATA_SECTION(D_L00_00173F04) = {0};

int lvl_load_scratch_buffer[6] DATA_SECTION(D_L00_00173F08) = {0};

u32 g_occlusion_samples[8] DATA_SECTION(D_L00_00173F20) = {0};

u32 coll_hit_result[6] DATA_SECTION(D_L00_00173F40) = {0};

Moby *g_coll_hit_moby DATA_SECTION(D_L00_00173F58) = 0;

u32 coll_hit_type DATA_SECTION(D_L00_00173F5C) = 0;

u32 level_coll_hit_point[2] DATA_SECTION(D_L00_00173F60) = {0};

float level_coll_hit_point_z[2] DATA_SECTION(D_L00_00173F68) = {0};

u32 level_coll_resolved_pos[4] DATA_SECTION(D_L00_00173F70) = {0};

u32 coll_hit_normal[16] DATA_SECTION(D_L00_00173F80) = {0};

u32 coll_hit_moby_record[16] DATA_SECTION(D_L00_00173FC0) = {0};

u32 coll_hit_vector_buffer[4096] DATA_SECTION(D_L00_00174000) = {0};

u32 coll_sphere_moby_hits[128] DATA_SECTION(D_L00_00178000) = {0};

HitMessage moby_hits[64] DATA_SECTION(D_L00_00178200) = {0};

u32 active_scene_trigger[2] DATA_SECTION(D_L00_00179200) = {0};

u32 active_scene_trigger_target[4] DATA_SECTION(D_L00_00179208) = {0};

u32 level_banner_text[40] DATA_SECTION(D_L00_00179218) = {0};

int level_point_mobys[] DATA_SECTION(D_L00_001792B8) = {
#include "data_inc/l00/D_L00_001792B8.inc"
};

u32 help_popup_state[] DATA_SECTION(D_L00_00179510) = {
#include "data_inc/l00/D_L00_00179510.inc"
};

u32 jet_camera_mode_setup_latch[2] DATA_SECTION(D_L00_00179548) = {0};

u32 help_id_pair_table[] DATA_SECTION(D_L00_00179550) = {
#include "data_inc/l00/D_L00_00179550.inc"
};

u32 cheat_input_sequences[] DATA_SECTION(D_L00_00179800) = {
#include "data_inc/l00/D_L00_00179800.inc"
};

float hero_scale_sequence_table[] DATA_SECTION(D_L00_001798D8) = {
#include "data_inc/l00/D_L00_001798D8.inc"
};

u32 idle_fidgets[] DATA_SECTION(D_L00_00179990) = {
#include "data_inc/l00/D_L00_00179990.inc"
};

HeroFidgetTimer idle_fidget_wait_timers[] DATA_SECTION(D_L00_001799F0) = {
#include "data_inc/l00/D_L00_001799F0.inc"
};

u32 idle_fidgets_field_220[4] DATA_SECTION(D_L00_00179BB0) = {0};

u32 item_defs[] DATA_SECTION(D_L00_00179BC0) = {
#include "data_inc/l00/D_L00_00179BC0.inc"
};

u32 D_L00_00179C1C[] DATA_SECTION(D_L00_00179C1C) = {
#include "data_inc/l00/D_L00_00179C1C.inc"
};

u32 D_L00_0017A59C[] DATA_SECTION(D_L00_0017A59C) = {
#include "data_inc/l00/D_L00_0017A59C.inc"
};

u32 D_L00_0017A5E8[] DATA_SECTION(D_L00_0017A5E8) = {
#include "data_inc/l00/D_L00_0017A5E8.inc"
};

u32 D_L00_0017A634[] DATA_SECTION(D_L00_0017A634) = {
#include "data_inc/l00/D_L00_0017A634.inc"
};

u32 hero_glove_joints[] DATA_SECTION(D_L00_0017A6C0) = {
#include "data_inc/l00/D_L00_0017A6C0.inc"
};

u32 sonic_summoner_joints[] DATA_SECTION(D_L00_0017A708) = {
#include "data_inc/l00/D_L00_0017A708.inc"
};

u32 hero_boot_joints[] DATA_SECTION(D_L00_0017A750) = {
#include "data_inc/l00/D_L00_0017A750.inc"
};

u32 hero_other_boot_joints[] DATA_SECTION(D_L00_0017A768) = {
#include "data_inc/l00/D_L00_0017A768.inc"
};

u32 hero_joint_eases[16] DATA_SECTION(D_L00_0017A780) = {0};

u32 hero_bob_attach_euler[8] DATA_SECTION(D_L00_0017A7C0) = {0};

u32 hero_lean_angles[] DATA_SECTION(D_L00_0017A7E0) = {
#include "data_inc/l00/D_L00_0017A7E0.inc"
};

u32 hero_joint_ease_foot_scale3[] DATA_SECTION(D_L00_0017AA60) = {
#include "data_inc/l00/D_L00_0017AA60.inc"
};

u32 weapon_aim_mode1_launch_pitch[] DATA_SECTION(D_L00_0017ADF4) = {
#include "data_inc/l00/D_L00_0017ADF4.inc"
};

u32 hero_joint_ease_11_scale[] DATA_SECTION(D_L00_0017AFBC) = {
#include "data_inc/l00/D_L00_0017AFBC.inc"
};

u32 hero_joint_ease_pack_scale[] DATA_SECTION(D_L00_0017B48C) = {
#include "data_inc/l00/D_L00_0017B48C.inc"
};

u32 clank_joint_ease_head_scale[] DATA_SECTION(D_L00_0017B95C) = {
#include "data_inc/l00/D_L00_0017B95C.inc"
};

u32 clank_joint_ease_big_head_scale[] DATA_SECTION(D_L00_0017BB6C) = {
#include "data_inc/l00/D_L00_0017BB6C.inc"
};

float hologuise_joint_ease_head_scale DATA_SECTION(D_L00_0017BCCC) =
#include "data_inc/l00/D_L00_0017BCCC.inc"
    ;

u32 thruster_pack_hero_anims[] DATA_SECTION(D_L00_0017BCD0) = {
#include "data_inc/l00/D_L00_0017BCD0.inc"
};

u32 heli_pack_hero_anims[] DATA_SECTION(D_L00_0017BCF0) = {
#include "data_inc/l00/D_L00_0017BCF0.inc"
};

HeroAttack attack_records[] DATA_SECTION(D_L00_0017BD28) = {
#include "data_inc/l00/D_L00_0017BD28.inc"
};
DATA_ALIGNMENT(D_L00_0017BD28, u32);

float hero_speed_steps[] DATA_SECTION(D_L00_0017BEB8) = {
#include "data_inc/l00/D_L00_0017BEB8.inc"
};

float hero_speed_steps_3[] DATA_SECTION(D_L00_0017BEC4) = {
#include "data_inc/l00/D_L00_0017BEC4.inc"
};

float hero_speed_steps_6[] DATA_SECTION(D_L00_0017BED0) = {
#include "data_inc/l00/D_L00_0017BED0.inc"
};

u32 hero_run_jump_anim_ids[] DATA_SECTION(D_L00_0017BED8) = {
#include "data_inc/l00/D_L00_0017BED8.inc"
};

float hero_anim_blend_curves[] DATA_SECTION(D_L00_0017BEF0) = {
#include "data_inc/l00/D_L00_0017BEF0.inc"
};

HeroVelocityKey hero_state_d_jump_velocity_keys[] DATA_SECTION(D_L00_0017C020) = {
#include "data_inc/l00/D_L00_0017C020.inc"
};
DATA_ALIGNMENT(D_L00_0017C020, u32);

HeroVelocityKey hero_state_12_jump_velocity_keys[] DATA_SECTION(D_L00_0017C060) = {
#include "data_inc/l00/D_L00_0017C060.inc"
};

float hero_swim_speed_by_frame[] DATA_SECTION(D_L00_0017C0C0) = {
#include "data_inc/l00/D_L00_0017C0C0.inc"
};

float hero_blink_quaternions[] DATA_SECTION(D_L00_0017C140) = {
#include "data_inc/l00/D_L00_0017C140.inc"
};

float hero_blink_scales[] DATA_SECTION(D_L00_0017C1B0) = {
#include "data_inc/l00/D_L00_0017C1B0.inc"
};

float hero_blink_translations[] DATA_SECTION(D_L00_0017C220) = {
#include "data_inc/l00/D_L00_0017C220.inc"
};

float hero_blink_blend_by_frame[] DATA_SECTION(D_L00_0017C290) = {
#include "data_inc/l00/D_L00_0017C290.inc"
};

s32 hero_blink_joints[] DATA_SECTION(D_L00_0017C2C0) = {
#include "data_inc/l00/D_L00_0017C2C0.inc"
};

float clank_blink_quaternions[] DATA_SECTION(D_L00_0017C2E0) = {
#include "data_inc/l00/D_L00_0017C2E0.inc"
};

float clank_blink_scales[] DATA_SECTION(D_L00_0017C320) = {
#include "data_inc/l00/D_L00_0017C320.inc"
};

float clank_blink_translations[] DATA_SECTION(D_L00_0017C360) = {
#include "data_inc/l00/D_L00_0017C360.inc"
};

float clank_blink_blend_by_frame[] DATA_SECTION(D_L00_0017C3A0) = {
#include "data_inc/l00/D_L00_0017C3A0.inc"
};

Vec4f l00_hero_height_probe_offsets[] DATA_SECTION(D_L00_0017C400) = {
#include "data_inc/l00/D_L00_0017C400.inc"
};

u32 hero_scale_manipulator[16] DATA_SECTION(D_L00_0017C440) = {0};

u32 cheat_scale_manipulator[16] DATA_SECTION(D_L00_0017C480) = {0};

u32 cheat_scale_manipulator_giant_clank[16] DATA_SECTION(D_L00_0017C4C0) = {0};

u32 clank_cheat_scale_manipulator[16] DATA_SECTION(D_L00_0017C500) = {0};

u32 level_big_head_manipulator[16] DATA_SECTION(D_L00_0017C540) = {0};

u32 hero_glove_packed_pose[128] DATA_SECTION(D_L00_0017C580) = {0};

u32 hero_headgear_packed_pose[128] DATA_SECTION(D_L00_0017C780) = {0};

u32 hero_boot_packed_pose[64] DATA_SECTION(D_L00_0017C980) = {0};

u32 hero_other_boot_packed_pose[64] DATA_SECTION(D_L00_0017CA80) = {0};

u32 hero_item_blend_pose_buffers[] DATA_SECTION(D_L00_0017CB80) = {
#include "data_inc/l00/D_L00_0017CB80.inc"
};

HudRingSlot quick_select_slots[] DATA_SECTION(D_L00_0017DBC0) = {
#include "data_inc/l00/D_L00_0017DBC0.inc"
};

u32 D_L00_0017DCA0[] DATA_SECTION(D_L00_0017DCA0) = {
#include "data_inc/l00/D_L00_0017DCA0.inc"
};

int quick_select_first_left_slot DATA_SECTION(D_L00_0017DD18) = {
#include "data_inc/l00/D_L00_0017DD18.inc"
};

int quick_select_first_right_slot DATA_SECTION(D_L00_0017DD1C) = {
#include "data_inc/l00/D_L00_0017DD1C.inc"
};

int quick_select_first_up_slot DATA_SECTION(D_L00_0017DD20) = {0};

u32 quick_select_first_down_slot[] DATA_SECTION(D_L00_0017DD24) = {
#include "data_inc/l00/D_L00_0017DD24.inc"
};

int gadgebot_selector_first_left_slot DATA_SECTION(D_L00_0017DD38) = {
#include "data_inc/l00/D_L00_0017DD38.inc"
};

int gadgebot_selector_first_right_slot DATA_SECTION(D_L00_0017DD3C) = {
#include "data_inc/l00/D_L00_0017DD3C.inc"
};

int gadgebot_selector_first_up_slot DATA_SECTION(D_L00_0017DD40) = {0};

u32 gadgebot_selector_first_down_slot[] DATA_SECTION(D_L00_0017DD44) = {
#include "data_inc/l00/D_L00_0017DD44.inc"
};

u32 hud_elements[] DATA_SECTION(D_L00_0017DD50) = {
#include "data_inc/l00/D_L00_0017DD50.inc"
};

float hud_slide_timer_active_scales[] DATA_SECTION(D_L00_0017E4A0) = {
#include "data_inc/l00/D_L00_0017E4A0.inc"
};

float hud_slide_timer_inactive_scales[] DATA_SECTION(D_L00_0017E500) = {
#include "data_inc/l00/D_L00_0017E500.inc"
};

short health_hud_bubble_places_5[] DATA_SECTION(D_L00_0017E560) = {
#include "data_inc/l00/D_L00_0017E560.inc"
};

short health_hud_bubble_places_8[] DATA_SECTION(D_L00_0017E578) = {
#include "data_inc/l00/D_L00_0017E578.inc"
};

u32 hud_state_lvl[7] DATA_SECTION(D_L00_0017E5D8) = {0};

u32 hud_icons_lvl[4] DATA_SECTION(D_L00_0017E5F4) = {0};

int gadgebot_commands_enabled DATA_SECTION(D_L00_0017E604) = {0};

int level_hud_skip_update[2] DATA_SECTION(D_L00_0017E608) = {0};

int hud_bank_1_packed_size[2] DATA_SECTION(D_L00_0017E610) = {0};

int hud_bank_3_packed_size DATA_SECTION(D_L00_0017E618) = {0};

int hud_bank_4_packed_size DATA_SECTION(D_L00_0017E61C) = {0};

int hud_bank_5_packed_size[4] DATA_SECTION(D_L00_0017E620) = {0};

u32 hud_text_panel_string[76] DATA_SECTION(D_L00_0017E630) = {0};

u32 hud_bubbles[] DATA_SECTION(D_L00_0017E760) = {
#include "data_inc/l00/D_L00_0017E760.inc"
};

u32 env_zone_spheres[128] DATA_SECTION(D_L00_0017EDC0) = {0};

u32 env_zone_lights[1024] DATA_SECTION(D_L00_0017EFC0) = {0};

u32 level_directional_lights[16] DATA_SECTION(D_L00_0017FFC0) = {0};

u8 D_L00_00180000[5] DATA_SECTION(D_L00_00180000) = {0};

u8 D_L00_00180005[3] DATA_SECTION(D_L00_00180005) = {0};

u32 D_L00_00180008 DATA_SECTION(D_L00_00180008) = 0;

u16 D_L00_0018000C DATA_SECTION(D_L00_0018000C) = 0;

u8 D_L00_0018000E[5] DATA_SECTION(D_L00_0018000E) = {0};

u8 D_L00_00180013[5] DATA_SECTION(D_L00_00180013) = {0};

u16 D_L00_00180018 DATA_SECTION(D_L00_00180018) = 0;

u16 D_L00_0018001A[4] DATA_SECTION(D_L00_0018001A) = {0};

u16 D_L00_00180022[11] DATA_SECTION(D_L00_00180022) = {0};

u32 D_L00_00180038 DATA_SECTION(D_L00_00180038) = 0;

u8 D_L00_0018003C DATA_SECTION(D_L00_0018003C) = 0;

u8 D_L00_0018003D[659] DATA_SECTION(D_L00_0018003D) = {0};

u32 level_moby_lights_12_direction[32] DATA_SECTION(D_L00_001802D0) = {0};

Vec4 level_moby_lights_14_direction DATA_SECTION(D_L00_00180350) = {0};

Vec4 level_moby_lights_14_field_20[6] DATA_SECTION(D_L00_00180360) = {0};

u32 level_point_lights[4] DATA_SECTION(D_L00_001803C0) = {0};

u32 D_L00_001803D0[124] DATA_SECTION(D_L00_001803D0) = {0};

PointLightTargets level_point_light_data[8] DATA_SECTION(D_L00_001805C0) = {0};

u32 l00_point_light_slot_buffers[2048] DATA_SECTION(D_L00_00180740) = {0};

unsigned long vis_gif_tex_regs_table[48] DATA_SECTION(D_L00_00182740) = {0};

unsigned long level_mirror_1_gs_regs[3] DATA_SECTION(D_L00_001828C0) = {0};

unsigned long level_mirror_2_gs_regs[3] DATA_SECTION(D_L00_001828D8) = {0};

long level_mirror_3_gs_regs[] DATA_SECTION(D_L00_001828F0) = {
#include "data_inc/l00/D_L00_001828F0.inc"
};

MapPoints map_points[] DATA_SECTION(D_L00_00182910) = {
#include "data_inc/l00/D_L00_00182910.inc"
};

MapScale map_coefficients[] DATA_SECTION(D_L00_00182B70) = {
#include "data_inc/l00/D_L00_00182B70.inc"
};

u32 map_filter_range_table DATA_SECTION(D_L00_00182CA0) = 0;

u32 D_L00_00182CA4 DATA_SECTION(D_L00_00182CA4) = 0;

u32 D_L00_00182CA8[] DATA_SECTION(D_L00_00182CA8) = {
#include "data_inc/l00/D_L00_00182CA8.inc"
};

int map_parameter_pair_defaults[] DATA_SECTION(D_L00_00183FF0) = {
#include "data_inc/l00/D_L00_00183FF0.inc"
};

u32 map_filter_callback_table DATA_SECTION(D_L00_00184090) = 0;

u32 D_L00_00184094 DATA_SECTION(D_L00_00184094) = 0;

u32 D_L00_00184098 DATA_SECTION(D_L00_00184098) = 0;

u32 D_L00_0018409C DATA_SECTION(D_L00_0018409C) = 0;

u32 D_L00_001840A0 DATA_SECTION(D_L00_001840A0) = 0;

u32 D_L00_001840A4 DATA_SECTION(D_L00_001840A4) = 0;

u32 D_L00_001840A8 DATA_SECTION(D_L00_001840A8) = 0;

u32 D_L00_001840AC[] DATA_SECTION(D_L00_001840AC) = {
#include "data_inc/l00/D_L00_001840AC.inc"
};

u32 map_menu_state[9] DATA_SECTION(D_L00_001842F0) = {0};

int map_menu_available DATA_SECTION(D_L00_00184314) = {0};

s32 map_menu_has_map[2] DATA_SECTION(D_L00_00184318) = {0};

u32 D_L00_00184320[93] DATA_SECTION(D_L00_00184320) = {0};

u32 l00_map_outside_circle_mask[32] DATA_SECTION(D_L00_00184494) = {0};

u32 map_menu_state_target_level[21] DATA_SECTION(D_L00_00184514) = {0};

int map_menu_slots[16] DATA_SECTION(D_L00_00184568) = {0};

s32 map_filter_unlocked_flags[4] DATA_SECTION(D_L00_001845A8) = {0};

int map_menu_filter_flag_4[2] DATA_SECTION(D_L00_001845B8) = {0};

int map_menu_filter_flag_6[] DATA_SECTION(D_L00_001845C0) = {
#include "data_inc/l00/D_L00_001845C0.inc"
};

Mission D_L00_00184D40[] DATA_SECTION(D_L00_00184D40) = {
#include "data_inc/l00/D_L00_00184D40.inc"
};

MapIcon D_L00_00184D90[] DATA_SECTION(D_L00_00184D90) = {
#include "data_inc/l00/D_L00_00184D90.inc"
};

Mission D_L00_00184DE0[] DATA_SECTION(D_L00_00184DE0) = {
#include "data_inc/l00/D_L00_00184DE0.inc"
};

MapIcon D_L00_00184EA8[] DATA_SECTION(D_L00_00184EA8) = {
#include "data_inc/l00/D_L00_00184EA8.inc"
};

Mission D_L00_00184F70[] DATA_SECTION(D_L00_00184F70) = {
#include "data_inc/l00/D_L00_00184F70.inc"
};

MapIcon D_L00_00185060[] DATA_SECTION(D_L00_00185060) = {
#include "data_inc/l00/D_L00_00185060.inc"
};

Mission D_L00_00185178[] DATA_SECTION(D_L00_00185178) = {
#include "data_inc/l00/D_L00_00185178.inc"
};

MapIcon D_L00_001852E0[] DATA_SECTION(D_L00_001852E0) = {
#include "data_inc/l00/D_L00_001852E0.inc"
};

Mission D_L00_001854E8[] DATA_SECTION(D_L00_001854E8) = {
#include "data_inc/l00/D_L00_001854E8.inc"
};

MapIcon D_L00_00185560[] DATA_SECTION(D_L00_00185560) = {
#include "data_inc/l00/D_L00_00185560.inc"
};

Mission D_L00_00185600[] DATA_SECTION(D_L00_00185600) = {
#include "data_inc/l00/D_L00_00185600.inc"
};

MapIcon D_L00_001856F0[] DATA_SECTION(D_L00_001856F0) = {
#include "data_inc/l00/D_L00_001856F0.inc"
};

Mission D_L00_00185808[] DATA_SECTION(D_L00_00185808) = {
#include "data_inc/l00/D_L00_00185808.inc"
};

MapIcon D_L00_00185948[] DATA_SECTION(D_L00_00185948) = {
#include "data_inc/l00/D_L00_00185948.inc"
};

Mission D_L00_00185A60[] DATA_SECTION(D_L00_00185A60) = {
#include "data_inc/l00/D_L00_00185A60.inc"
};

MapIcon D_L00_00185B00[] DATA_SECTION(D_L00_00185B00) = {
#include "data_inc/l00/D_L00_00185B00.inc"
};

Mission D_L00_00185BA0[] DATA_SECTION(D_L00_00185BA0) = {
#include "data_inc/l00/D_L00_00185BA0.inc"
};

MapIcon D_L00_00185CE0[] DATA_SECTION(D_L00_00185CE0) = {
#include "data_inc/l00/D_L00_00185CE0.inc"
};

Mission D_L00_00185E48[] DATA_SECTION(D_L00_00185E48) = {
#include "data_inc/l00/D_L00_00185E48.inc"
};

MapIcon D_L00_00185E98[] DATA_SECTION(D_L00_00185E98) = {
#include "data_inc/l00/D_L00_00185E98.inc"
};

Mission D_L00_00185F10[] DATA_SECTION(D_L00_00185F10) = {
#include "data_inc/l00/D_L00_00185F10.inc"
};

MapIcon D_L00_001860A0[] DATA_SECTION(D_L00_001860A0) = {
#include "data_inc/l00/D_L00_001860A0.inc"
};

Mission D_L00_001861E0[] DATA_SECTION(D_L00_001861E0) = {
#include "data_inc/l00/D_L00_001861E0.inc"
};

MapIcon D_L00_00186348[] DATA_SECTION(D_L00_00186348) = {
#include "data_inc/l00/D_L00_00186348.inc"
};

Mission D_L00_001864D8[] DATA_SECTION(D_L00_001864D8) = {
#include "data_inc/l00/D_L00_001864D8.inc"
};

MapIcon D_L00_001865C8[] DATA_SECTION(D_L00_001865C8) = {
#include "data_inc/l00/D_L00_001865C8.inc"
};

Mission D_L00_001866B8[] DATA_SECTION(D_L00_001866B8) = {
#include "data_inc/l00/D_L00_001866B8.inc"
};

MapIcon D_L00_00186730[] DATA_SECTION(D_L00_00186730) = {
#include "data_inc/l00/D_L00_00186730.inc"
};

Mission D_L00_001867D0[] DATA_SECTION(D_L00_001867D0) = {
#include "data_inc/l00/D_L00_001867D0.inc"
};

MapIcon D_L00_00186910[] DATA_SECTION(D_L00_00186910) = {
#include "data_inc/l00/D_L00_00186910.inc"
};

Mission D_L00_00186A28[] DATA_SECTION(D_L00_00186A28) = {
#include "data_inc/l00/D_L00_00186A28.inc"
};

MapIcon D_L00_00186B40[] DATA_SECTION(D_L00_00186B40) = {
#include "data_inc/l00/D_L00_00186B40.inc"
};

Mission D_L00_00186C30[] DATA_SECTION(D_L00_00186C30) = {
#include "data_inc/l00/D_L00_00186C30.inc"
};

MapIcon D_L00_00186D48[] DATA_SECTION(D_L00_00186D48) = {
#include "data_inc/l00/D_L00_00186D48.inc"
};

Mission D_L00_00186E10[] DATA_SECTION(D_L00_00186E10) = {
#include "data_inc/l00/D_L00_00186E10.inc"
};

MapIcon D_L00_00186E88[] DATA_SECTION(D_L00_00186E88) = {
#include "data_inc/l00/D_L00_00186E88.inc"
};

Mission D_L00_00186F28[] DATA_SECTION(D_L00_00186F28) = {
#include "data_inc/l00/D_L00_00186F28.inc"
};

u32 D_L00_00186F78[] DATA_SECTION(D_L00_00186F78) = {
#include "data_inc/l00/D_L00_00186F78.inc"
};

u32 mission_node_list[] DATA_SECTION(D_L00_001870A0) = {
#include "data_inc/l00/D_L00_001870A0.inc"
};

u32 moby_animation_pose_buffers[8064] DATA_SECTION(D_L00_001870C0) = {0};

MobyAnimSlot moby_animation_slots[6] DATA_SECTION(D_L00_0018EEC0) = {0};

u32 debug_font_pif_buffer[1008] DATA_SECTION(D_L00_0018F040) = {0};

u16 D_L00_00190000 DATA_SECTION(D_L00_00190000) = 0;

u8 D_L00_00190002[3] DATA_SECTION(D_L00_00190002) = {0};

u8 D_L00_00190005 DATA_SECTION(D_L00_00190005) = 0;

u16 D_L00_00190006[2] DATA_SECTION(D_L00_00190006) = {0};

u8 D_L00_0019000A[3] DATA_SECTION(D_L00_0019000A) = {0};

u8 D_L00_0019000D[7] DATA_SECTION(D_L00_0019000D) = {0};

u8 D_L00_00190014[3] DATA_SECTION(D_L00_00190014) = {0};

u8 D_L00_00190017[2] DATA_SECTION(D_L00_00190017) = {0};

u8 D_L00_00190019[8] DATA_SECTION(D_L00_00190019) = {0};

u8 D_L00_00190021[15] DATA_SECTION(D_L00_00190021) = {0};

u8 D_L00_00190030[9] DATA_SECTION(D_L00_00190030) = {0};

u8 D_L00_00190039[28679] DATA_SECTION(D_L00_00190039) = {0};

Moby *kept_pose_owners[16] DATA_SECTION(D_L00_00197040) = {0};

u32 hero_anim_slot_positions[384] DATA_SECTION(D_L00_00197080) = {0};

u32 moby_class_headers[448] DATA_SECTION(D_L00_00197680) = {0};

s16 moby_class_ids[224] DATA_SECTION(D_L00_00197D80) = {0};

u32 g_class_slot[3] DATA_SECTION(D_L00_00197F40) = {0};

u32 g_class_slot_12[1965] DATA_SECTION(D_L00_00197F4C) = {0};

u32 moby_texture_addrs[512] DATA_SECTION(D_L00_00199E00) = {0};

u32 moby_class_slot_flags[448] DATA_SECTION(D_L00_0019A600) = {0};

u32 moby_class_slot_records[920] DATA_SECTION(D_L00_0019AD00) = {0};

u32 coll_cell_grid[4392] DATA_SECTION(D_L00_0019BB60) = {0};

u16 D_L00_001A0000[3] DATA_SECTION(D_L00_001A0000) = {0};

u8 D_L00_001A0006[3] DATA_SECTION(D_L00_001A0006) = {0};

u8 D_L00_001A0009[8] DATA_SECTION(D_L00_001A0009) = {0};

u8 D_L00_001A0011[9] DATA_SECTION(D_L00_001A0011) = {0};

u16 D_L00_001A001A DATA_SECTION(D_L00_001A001A) = 0;

u32 D_L00_001A001C[2] DATA_SECTION(D_L00_001A001C) = {0};

u8 D_L00_001A0024 DATA_SECTION(D_L00_001A0024) = 0;

u8 D_L00_001A0025[10] DATA_SECTION(D_L00_001A0025) = {0};

u8 D_L00_001A002F[17] DATA_SECTION(D_L00_001A002F) = {0};

u8 D_L00_001A0040 DATA_SECTION(D_L00_001A0040) = 0;

u8 D_L00_001A0041[47903] DATA_SECTION(D_L00_001A0041) = {0};

u32 coll_cell_slot_bitmap[24] DATA_SECTION(D_L00_001ABB60) = {0};

int level_moby_groups[112] DATA_SECTION(D_L00_001ABBC0) = {0};

int active_mobies[512] DATA_SECTION(D_L00_001ABD80) = {0};

u32 D_L00_001AC580[256] DATA_SECTION(D_L00_001AC580) = {0};

u32 D_L00_001AC980[96] DATA_SECTION(D_L00_001AC980) = {0};

short gameplay_moby_index_remap[4608] DATA_SECTION(D_L00_001ACB00) = {0};

u32 D_L00_001AEF00[4] DATA_SECTION(D_L00_001AEF00) = {0};

Vec4 l00_hero_height_probe_direction[3] DATA_SECTION(D_L00_001AEF10) = {0};

LevelTextureRow moby_texture_table[256] DATA_SECTION(D_L00_001AEF40) = {0};

s32 swap_class_ids[24] DATA_SECTION(D_L00_001AFF40) = {0};

char *swap_class_data[24] DATA_SECTION(D_L00_001AFFA0) = {0};

u16 swap_class_packed_sizes DATA_SECTION(D_L00_001B0000) = 0;

u8 D_L00_001B0002[5] DATA_SECTION(D_L00_001B0002) = {0};

u8 D_L00_001B0007[4] DATA_SECTION(D_L00_001B0007) = {0};

u8 D_L00_001B000B[14] DATA_SECTION(D_L00_001B000B) = {0};

u8 D_L00_001B0019[2] DATA_SECTION(D_L00_001B0019) = {0};

u8 D_L00_001B001B[5] DATA_SECTION(D_L00_001B001B) = {0};

u16 D_L00_001B0020[3] DATA_SECTION(D_L00_001B0020) = {0};

u16 D_L00_001B0026[29] DATA_SECTION(D_L00_001B0026) = {0};

u32 swap_class_texture_maps[96] DATA_SECTION(D_L00_001B0060) = {0};

unsigned short swap_class_sound_ids[400] DATA_SECTION(D_L00_001B01E0) = {0};

u32 hit_response_table_lvl[] DATA_SECTION(D_L00_001B0500) = {
#include "data_inc/l00/D_L00_001B0500.inc"
};

float hit_push_scales_lvl[] DATA_SECTION(D_L00_001B0548) = {
#include "data_inc/l00/D_L00_001B0548.inc"
};

u32 explosion_flash[] DATA_SECTION(D_L00_001B05D0) = {
#include "data_inc/l00/D_L00_001B05D0.inc"
};

u32 explosion_flash_other_color[] DATA_SECTION(D_L00_001B0620) = {
#include "data_inc/l00/D_L00_001B0620.inc"
};

u32 small_explosion_flash[] DATA_SECTION(D_L00_001B0670) = {
#include "data_inc/l00/D_L00_001B0670.inc"
};

int item_pickup_banner_ids[] DATA_SECTION(D_L00_001B06C0) = {
#include "data_inc/l00/D_L00_001B06C0.inc"
};

float camera_glow_corners[] DATA_SECTION(D_L00_001B07F0) = {
#include "data_inc/l00/D_L00_001B07F0.inc"
};

u32 level_paths[176] DATA_SECTION(D_L00_001B0830) = {0};

short active_homing_missiles[32] DATA_SECTION(D_L00_001B0AF0) = {0};

short thrown_mine_list[64] DATA_SECTION(D_L00_001B0B30) = {0};

short decoy_list[32] DATA_SECTION(D_L00_001B0BB0) = {0};

DialogStep D_L00_001B0BF0[] DATA_SECTION(D_L00_001B0BF0) = {
#include "data_inc/l00/D_L00_001B0BF0.inc"
};
DATA_ALIGNMENT(D_L00_001B0BF0, u32);

DialogStep D_L00_001B0C80[] DATA_SECTION(D_L00_001B0C80) = {
#include "data_inc/l00/D_L00_001B0C80.inc"
};
DATA_ALIGNMENT(D_L00_001B0C80, u32);

DialogStep D_L00_001B0D10[] DATA_SECTION(D_L00_001B0D10) = {
#include "data_inc/l00/D_L00_001B0D10.inc"
};
DATA_ALIGNMENT(D_L00_001B0D10, u32);

DialogStep D_L00_001B0D68[] DATA_SECTION(D_L00_001B0D68) = {
#include "data_inc/l00/D_L00_001B0D68.inc"
};
DATA_ALIGNMENT(D_L00_001B0D68, u32);

DialogStep D_L00_001B0DC0[] DATA_SECTION(D_L00_001B0DC0) = {
#include "data_inc/l00/D_L00_001B0DC0.inc"
};
DATA_ALIGNMENT(D_L00_001B0DC0, u32);

DialogStep D_L00_001B0E18[] DATA_SECTION(D_L00_001B0E18) = {
#include "data_inc/l00/D_L00_001B0E18.inc"
};
DATA_ALIGNMENT(D_L00_001B0E18, u32);

DialogStep D_L00_001B0E70[] DATA_SECTION(D_L00_001B0E70) = {
#include "data_inc/l00/D_L00_001B0E70.inc"
};

DialogStep D_L00_001B0EE0[] DATA_SECTION(D_L00_001B0EE0) = {
#include "data_inc/l00/D_L00_001B0EE0.inc"
};

DialogStep D_L00_001B0F50[] DATA_SECTION(D_L00_001B0F50) = {
#include "data_inc/l00/D_L00_001B0F50.inc"
};
DATA_ALIGNMENT(D_L00_001B0F50, u32);

DialogStep D_L00_001B0FE0[] DATA_SECTION(D_L00_001B0FE0) = {
#include "data_inc/l00/D_L00_001B0FE0.inc"
};

DialogStep D_L00_001B1088[] DATA_SECTION(D_L00_001B1088) = {
#include "data_inc/l00/D_L00_001B1088.inc"
};
DATA_ALIGNMENT(D_L00_001B1088, u32);

DialogStep D_L00_001B1118[] DATA_SECTION(D_L00_001B1118) = {
#include "data_inc/l00/D_L00_001B1118.inc"
};
DATA_ALIGNMENT(D_L00_001B1118, u32);

DialogStep D_L00_001B1170[] DATA_SECTION(D_L00_001B1170) = {
#include "data_inc/l00/D_L00_001B1170.inc"
};

DialogStep D_L00_001B11E0[] DATA_SECTION(D_L00_001B11E0) = {
#include "data_inc/l00/D_L00_001B11E0.inc"
};
DATA_ALIGNMENT(D_L00_001B11E0, u32);

DialogStep D_L00_001B1270[] DATA_SECTION(D_L00_001B1270) = {
#include "data_inc/l00/D_L00_001B1270.inc"
};
DATA_ALIGNMENT(D_L00_001B1270, u32);

DialogStep D_L00_001B1300[] DATA_SECTION(D_L00_001B1300) = {
#include "data_inc/l00/D_L00_001B1300.inc"
};
DATA_ALIGNMENT(D_L00_001B1300, u32);

DialogStep D_L00_001B1358[] DATA_SECTION(D_L00_001B1358) = {
#include "data_inc/l00/D_L00_001B1358.inc"
};
DATA_ALIGNMENT(D_L00_001B1358, u32);

DialogStep D_L00_001B13B0[] DATA_SECTION(D_L00_001B13B0) = {
#include "data_inc/l00/D_L00_001B13B0.inc"
};
DATA_ALIGNMENT(D_L00_001B13B0, u32);

DialogStep D_L00_001B1408[] DATA_SECTION(D_L00_001B1408) = {
#include "data_inc/l00/D_L00_001B1408.inc"
};
DATA_ALIGNMENT(D_L00_001B1408, u32);

DialogStep D_L00_001B1460 DATA_SECTION(D_L00_001B1460) = {
#include "data_inc/l00/D_L00_001B1460.inc"
};
DATA_ALIGNMENT(D_L00_001B1460, u32);

DialogStep D_L00_001B1480[] DATA_SECTION(D_L00_001B1480) = {
#include "data_inc/l00/D_L00_001B1480.inc"
};
DATA_ALIGNMENT(D_L00_001B1480, u32);

DialogStep D_L00_001B1510[] DATA_SECTION(D_L00_001B1510) = {
#include "data_inc/l00/D_L00_001B1510.inc"
};
DATA_ALIGNMENT(D_L00_001B1510, u32);

DialogStep D_L00_001B15A0[] DATA_SECTION(D_L00_001B15A0) = {
#include "data_inc/l00/D_L00_001B15A0.inc"
};

DialogStep D_L00_001B15D8 DATA_SECTION(D_L00_001B15D8) = {
#include "data_inc/l00/D_L00_001B15D8.inc"
};
DATA_ALIGNMENT(D_L00_001B15D8, u32);

DialogStep D_L00_001B15F8[] DATA_SECTION(D_L00_001B15F8) = {
#include "data_inc/l00/D_L00_001B15F8.inc"
};
DATA_ALIGNMENT(D_L00_001B15F8, u32);

DialogStep D_L00_001B1688[] DATA_SECTION(D_L00_001B1688) = {
#include "data_inc/l00/D_L00_001B1688.inc"
};
DATA_ALIGNMENT(D_L00_001B1688, u32);

DialogStep D_L00_001B16E0[] DATA_SECTION(D_L00_001B16E0) = {
#include "data_inc/l00/D_L00_001B16E0.inc"
};
DATA_ALIGNMENT(D_L00_001B16E0, u32);

DialogStep D_L00_001B1738[] DATA_SECTION(D_L00_001B1738) = {
#include "data_inc/l00/D_L00_001B1738.inc"
};
DATA_ALIGNMENT(D_L00_001B1738, u32);

DialogStep D_L00_001B1790[] DATA_SECTION(D_L00_001B1790) = {
#include "data_inc/l00/D_L00_001B1790.inc"
};
DATA_ALIGNMENT(D_L00_001B1790, u32);

DialogStep D_L00_001B17E8[] DATA_SECTION(D_L00_001B17E8) = {
#include "data_inc/l00/D_L00_001B17E8.inc"
};
DATA_ALIGNMENT(D_L00_001B17E8, u32);

DialogStep D_L00_001B1840[] DATA_SECTION(D_L00_001B1840) = {
#include "data_inc/l00/D_L00_001B1840.inc"
};
DATA_ALIGNMENT(D_L00_001B1840, u32);

DialogStep D_L00_001B1898[] DATA_SECTION(D_L00_001B1898) = {
#include "data_inc/l00/D_L00_001B1898.inc"
};
DATA_ALIGNMENT(D_L00_001B1898, u32);

DialogStep D_L00_001B18F0[] DATA_SECTION(D_L00_001B18F0) = {
#include "data_inc/l00/D_L00_001B18F0.inc"
};
DATA_ALIGNMENT(D_L00_001B18F0, u32);

DialogStep D_L00_001B1948[] DATA_SECTION(D_L00_001B1948) = {
#include "data_inc/l00/D_L00_001B1948.inc"
};
DATA_ALIGNMENT(D_L00_001B1948, u32);

DialogStep D_L00_001B19A0[] DATA_SECTION(D_L00_001B19A0) = {
#include "data_inc/l00/D_L00_001B19A0.inc"
};
DATA_ALIGNMENT(D_L00_001B19A0, u32);

u32 l00_moby_dialogue_entry_lists[] DATA_SECTION(D_L00_001B19F8) = {
#include "data_inc/l00/D_L00_001B19F8.inc"
};

u32 particle_slot_bitmap[128] DATA_SECTION(D_L00_001B1C00) = {0};

s32 particle_texture_ranges[256] DATA_SECTION(D_L00_001B1E00) = {0};

void *effect_handlers[128] DATA_SECTION(D_L00_001B2200) = {0};

unsigned char *part_type_textures DATA_SECTION(D_L00_001B2400) = 0;

u32 part_type01_textures[3] DATA_SECTION(D_L00_001B2404) = {0};

u32 part_type04_textures DATA_SECTION(D_L00_001B2410) = 0;

u32 part_type05_textures[3] DATA_SECTION(D_L00_001B2414) = {0};

u32 part_type08_textures[3] DATA_SECTION(D_L00_001B2420) = {0};

u32 part_type11_textures DATA_SECTION(D_L00_001B242C) = 0;

u32 part_type12_textures DATA_SECTION(D_L00_001B2430) = 0;

u32 part_type13_textures[2] DATA_SECTION(D_L00_001B2434) = {0};

u32 part_type15_textures DATA_SECTION(D_L00_001B243C) = 0;

u32 part_type16_textures[2] DATA_SECTION(D_L00_001B2440) = {0};

u32 part_type18_textures DATA_SECTION(D_L00_001B2448) = 0;

u32 part_type19_textures[2] DATA_SECTION(D_L00_001B244C) = {0};

u32 part_type21_textures DATA_SECTION(D_L00_001B2454) = 0;

u32 part_type22_textures DATA_SECTION(D_L00_001B2458) = 0;

void *part_type23_textures DATA_SECTION(D_L00_001B245C) = 0;

u32 part_type24_textures DATA_SECTION(D_L00_001B2460) = 0;

u32 part_type25_textures DATA_SECTION(D_L00_001B2464) = 0;

u32 part_type26_textures DATA_SECTION(D_L00_001B2468) = 0;

u32 part_type27_textures DATA_SECTION(D_L00_001B246C) = 0;

u32 part_type28_textures DATA_SECTION(D_L00_001B2470) = 0;

u32 part_type29_textures[5] DATA_SECTION(D_L00_001B2474) = {0};

u32 part_type34_textures DATA_SECTION(D_L00_001B2488) = 0;

u32 part_type35_textures[4] DATA_SECTION(D_L00_001B248C) = {0};

u32 part_type39_textures[5] DATA_SECTION(D_L00_001B249C) = {0};

u32 part_type44_textures DATA_SECTION(D_L00_001B24B0) = 0;

u32 part_type45_textures DATA_SECTION(D_L00_001B24B4) = 0;

u32 part_type46_textures DATA_SECTION(D_L00_001B24B8) = 0;

u32 part_type47_textures[3] DATA_SECTION(D_L00_001B24BC) = {0};

u32 part_type50_textures[3] DATA_SECTION(D_L00_001B24C8) = {0};

u32 part_type53_textures[2] DATA_SECTION(D_L00_001B24D4) = {0};

u32 part_type55_textures[3] DATA_SECTION(D_L00_001B24DC) = {0};

u32 part_type58_textures[3] DATA_SECTION(D_L00_001B24E8) = {0};

u32 part_type61_textures DATA_SECTION(D_L00_001B24F4) = 0;

u32 part_type62_textures[2] DATA_SECTION(D_L00_001B24F8) = {0};

u32 part_type64_textures[2] DATA_SECTION(D_L00_001B2500) = {0};

u32 part_type66_textures DATA_SECTION(D_L00_001B2508) = 0;

u32 part_type67_textures[2] DATA_SECTION(D_L00_001B250C) = {0};

u32 part_type69_textures DATA_SECTION(D_L00_001B2514) = 0;

u32 part_type70_textures[2] DATA_SECTION(D_L00_001B2518) = {0};

u32 part_type72_textures[6] DATA_SECTION(D_L00_001B2520) = {0};

u32 part_type78_textures[130] DATA_SECTION(D_L00_001B2538) = {0};

int pause_menu_page_render_enabled[] DATA_SECTION(D_L00_001B2740) = {
#include "data_inc/l00/D_L00_001B2740.inc"
};

u32 D_L00_001B2778[] DATA_SECTION(D_L00_001B2778) = {
#include "data_inc/l00/D_L00_001B2778.inc"
};

MenuTextItem D_L00_001B27F8[] DATA_SECTION(D_L00_001B27F8) = {
#include "data_inc/l00/D_L00_001B27F8.inc"
};
DATA_ALIGNMENT(D_L00_001B27F8, u32);

MenuListScreen D_L00_001B2820 DATA_SECTION(D_L00_001B2820) = {
#include "data_inc/l00/D_L00_001B2820.inc"
};

char D_L00_001B2870[24] DATA_SECTION(D_L00_001B2870) =
#include "data_inc/l00/D_L00_001B2870.inc"
    ;

MenuTextItem D_L00_001B2888[] DATA_SECTION(D_L00_001B2888) = {
#include "data_inc/l00/D_L00_001B2888.inc"
};

MenuListScreen D_L00_001B28B8 DATA_SECTION(D_L00_001B28B8) = {
#include "data_inc/l00/D_L00_001B28B8.inc"
};

MenuPage pause_menu_default_page DATA_SECTION(D_L00_001B2908) = {
#include "data_inc/l00/D_L00_001B2908.inc"
};

MenuTextItem D_L00_001B2990[] DATA_SECTION(D_L00_001B2990) = {
#include "data_inc/l00/D_L00_001B2990.inc"
};

MenuTextItem D_L00_001B29A8[] DATA_SECTION(D_L00_001B29A8) = {
#include "data_inc/l00/D_L00_001B29A8.inc"
};

MenuTextItem D_L00_001B29C0[] DATA_SECTION(D_L00_001B29C0) = {
#include "data_inc/l00/D_L00_001B29C0.inc"
};

MenuTextItem D_L00_001B29D8[] DATA_SECTION(D_L00_001B29D8) = {
#include "data_inc/l00/D_L00_001B29D8.inc"
};

MenuTextItem D_L00_001B29F0[] DATA_SECTION(D_L00_001B29F0) = {
#include "data_inc/l00/D_L00_001B29F0.inc"
};

MenuTextItem D_L00_001B2A08[] DATA_SECTION(D_L00_001B2A08) = {
#include "data_inc/l00/D_L00_001B2A08.inc"
};

MenuTextItem D_L00_001B2A20[] DATA_SECTION(D_L00_001B2A20) = {
#include "data_inc/l00/D_L00_001B2A20.inc"
};

MenuListScreen D_L00_001B2A38 DATA_SECTION(D_L00_001B2A38) = {
#include "data_inc/l00/D_L00_001B2A38.inc"
};

MenuListScreen D_L00_001B2A88 DATA_SECTION(D_L00_001B2A88) = {
#include "data_inc/l00/D_L00_001B2A88.inc"
};

MenuListScreen D_L00_001B2AD8 DATA_SECTION(D_L00_001B2AD8) = {
#include "data_inc/l00/D_L00_001B2AD8.inc"
};

MenuListScreen D_L00_001B2B28 DATA_SECTION(D_L00_001B2B28) = {
#include "data_inc/l00/D_L00_001B2B28.inc"
};

MenuListScreen D_L00_001B2B78 DATA_SECTION(D_L00_001B2B78) = {
#include "data_inc/l00/D_L00_001B2B78.inc"
};

MenuListScreen D_L00_001B2BC8 DATA_SECTION(D_L00_001B2BC8) = {
#include "data_inc/l00/D_L00_001B2BC8.inc"
};

MenuListScreen D_L00_001B2C18 DATA_SECTION(D_L00_001B2C18) = {
#include "data_inc/l00/D_L00_001B2C18.inc"
};

MenuPage D_L00_001B2C68 DATA_SECTION(D_L00_001B2C68) = {
#include "data_inc/l00/D_L00_001B2C68.inc"
};

MenuLabelScreen D_L00_001B2CF0 DATA_SECTION(D_L00_001B2CF0) = {
#include "data_inc/l00/D_L00_001B2CF0.inc"
};

MenuLabelScreen D_L00_001B2D48 DATA_SECTION(D_L00_001B2D48) = {
#include "data_inc/l00/D_L00_001B2D48.inc"
};

MenuLabelScreen D_L00_001B2DA0 DATA_SECTION(D_L00_001B2DA0) = {
#include "data_inc/l00/D_L00_001B2DA0.inc"
};

MenuLabelScreen D_L00_001B2DF8 DATA_SECTION(D_L00_001B2DF8) = {
#include "data_inc/l00/D_L00_001B2DF8.inc"
};

MenuLabelScreen D_L00_001B2E50 DATA_SECTION(D_L00_001B2E50) = {
#include "data_inc/l00/D_L00_001B2E50.inc"
};

MenuLabelScreen D_L00_001B2EA8 DATA_SECTION(D_L00_001B2EA8) = {
#include "data_inc/l00/D_L00_001B2EA8.inc"
};

u32 D_L00_001B2F00[] DATA_SECTION(D_L00_001B2F00) = {
#include "data_inc/l00/D_L00_001B2F00.inc"
};

u32 D_L00_001B2F68[] DATA_SECTION(D_L00_001B2F68) = {
#include "data_inc/l00/D_L00_001B2F68.inc"
};

u32 D_L00_001B2FD0[] DATA_SECTION(D_L00_001B2FD0) = {
#include "data_inc/l00/D_L00_001B2FD0.inc"
};

u32 D_L00_001B3038[] DATA_SECTION(D_L00_001B3038) = {
#include "data_inc/l00/D_L00_001B3038.inc"
};

MenuGridCell D_L00_001B30A0[] DATA_SECTION(D_L00_001B30A0) = {
#include "data_inc/l00/D_L00_001B30A0.inc"
};
DATA_ALIGNMENT(D_L00_001B30A0, u32);

MenuGridCell D_L00_001B30E0[] DATA_SECTION(D_L00_001B30E0) = {
#include "data_inc/l00/D_L00_001B30E0.inc"
};
DATA_ALIGNMENT(D_L00_001B30E0, u16);

MenuGridCell D_L00_001B3100[] DATA_SECTION(D_L00_001B3100) = {
#include "data_inc/l00/D_L00_001B3100.inc"
};
DATA_ALIGNMENT(D_L00_001B3100, u16);

MenuGridCell D_L00_001B3120[] DATA_SECTION(D_L00_001B3120) = {
#include "data_inc/l00/D_L00_001B3120.inc"
};
DATA_ALIGNMENT(D_L00_001B3120, u32);

MenuPage D_L00_001B3138 DATA_SECTION(D_L00_001B3138) = {
#include "data_inc/l00/D_L00_001B3138.inc"
};

MenuLabelScreen D_L00_001B31C0 DATA_SECTION(D_L00_001B31C0) = {
#include "data_inc/l00/D_L00_001B31C0.inc"
};

u32 D_L00_001B3218[] DATA_SECTION(D_L00_001B3218) = {
#include "data_inc/l00/D_L00_001B3218.inc"
};

u32 D_L00_001B32D8[] DATA_SECTION(D_L00_001B32D8) = {
#include "data_inc/l00/D_L00_001B32D8.inc"
};

u32 D_L00_001B3400[] DATA_SECTION(D_L00_001B3400) = {
#include "data_inc/l00/D_L00_001B3400.inc"
};

u32 D_L00_001B34C0[] DATA_SECTION(D_L00_001B34C0) = {
#include "data_inc/l00/D_L00_001B34C0.inc"
};

MenuTextItem D_L00_001B3528[] DATA_SECTION(D_L00_001B3528) = {
#include "data_inc/l00/D_L00_001B3528.inc"
};
DATA_ALIGNMENT(D_L00_001B3528, u32);

MenuListScreen D_L00_001B3550 DATA_SECTION(D_L00_001B3550) = {
#include "data_inc/l00/D_L00_001B3550.inc"
};

MenuGridCell D_L00_001B35A0[] DATA_SECTION(D_L00_001B35A0) = {
#include "data_inc/l00/D_L00_001B35A0.inc"
};
DATA_ALIGNMENT(D_L00_001B35A0, u16);

MenuPage D_L00_001B3638 DATA_SECTION(D_L00_001B3638) = {
#include "data_inc/l00/D_L00_001B3638.inc"
};

MenuLabelScreen D_L00_001B36C0 DATA_SECTION(D_L00_001B36C0) = {
#include "data_inc/l00/D_L00_001B36C0.inc"
};

u32 D_L00_001B3718[] DATA_SECTION(D_L00_001B3718) = {
#include "data_inc/l00/D_L00_001B3718.inc"
};

u32 D_L00_001B3780[] DATA_SECTION(D_L00_001B3780) = {
#include "data_inc/l00/D_L00_001B3780.inc"
};

u32 D_L00_001B37E8[] DATA_SECTION(D_L00_001B37E8) = {
#include "data_inc/l00/D_L00_001B37E8.inc"
};

MenuPage pause_menu_map_page DATA_SECTION(D_L00_001B3898) = {
#include "data_inc/l00/D_L00_001B3898.inc"
};

MenuLabelScreen D_L00_001B3920 DATA_SECTION(D_L00_001B3920) = {
#include "data_inc/l00/D_L00_001B3920.inc"
};

MenuLabelScreen D_L00_001B3978 DATA_SECTION(D_L00_001B3978) = {
#include "data_inc/l00/D_L00_001B3978.inc"
};

u32 D_L00_001B39D0[] DATA_SECTION(D_L00_001B39D0) = {
#include "data_inc/l00/D_L00_001B39D0.inc"
};

u32 D_L00_001B3A38[] DATA_SECTION(D_L00_001B3A38) = {
#include "data_inc/l00/D_L00_001B3A38.inc"
};

u32 D_L00_001B3AA0[] DATA_SECTION(D_L00_001B3AA0) = {
#include "data_inc/l00/D_L00_001B3AA0.inc"
};

MenuStreamScreen D_L00_001B3B80 DATA_SECTION(D_L00_001B3B80) = {
#include "data_inc/l00/D_L00_001B3B80.inc"
};

MenuLabelScreen D_L00_001B3BE8 DATA_SECTION(D_L00_001B3BE8) = {
#include "data_inc/l00/D_L00_001B3BE8.inc"
};

u32 D_L00_001B3C40[] DATA_SECTION(D_L00_001B3C40) = {
#include "data_inc/l00/D_L00_001B3C40.inc"
};

MenuLabelScreen D_L00_001B3CC0 DATA_SECTION(D_L00_001B3CC0) = {
#include "data_inc/l00/D_L00_001B3CC0.inc"
};

MenuPage D_L00_001B3D18 DATA_SECTION(D_L00_001B3D18) = {
#include "data_inc/l00/D_L00_001B3D18.inc"
};

MenuStreamScreen D_L00_001B3DA0 DATA_SECTION(D_L00_001B3DA0) = {
#include "data_inc/l00/D_L00_001B3DA0.inc"
};

MenuLabelScreen D_L00_001B3E08 DATA_SECTION(D_L00_001B3E08) = {
#include "data_inc/l00/D_L00_001B3E08.inc"
};

MenuTextItem D_L00_001B3E60[] DATA_SECTION(D_L00_001B3E60) = {
#include "data_inc/l00/D_L00_001B3E60.inc"
};

u32 D_L00_001B3EA8[] DATA_SECTION(D_L00_001B3EA8) = {
#include "data_inc/l00/D_L00_001B3EA8.inc"
};

MenuLabelScreen D_L00_001B3EC0 DATA_SECTION(D_L00_001B3EC0) = {
#include "data_inc/l00/D_L00_001B3EC0.inc"
};

MenuListScreen D_L00_001B3F18 DATA_SECTION(D_L00_001B3F18) = {
#include "data_inc/l00/D_L00_001B3F18.inc"
};

MenuTextItem D_L00_001B3F68[] DATA_SECTION(D_L00_001B3F68) = {
#include "data_inc/l00/D_L00_001B3F68.inc"
};
DATA_ALIGNMENT(D_L00_001B3F68, u32);

MenuListScreen D_L00_001B3F90 DATA_SECTION(D_L00_001B3F90) = {
#include "data_inc/l00/D_L00_001B3F90.inc"
};

MenuPage D_L00_001B3FE0 DATA_SECTION(D_L00_001B3FE0) = {
#include "data_inc/l00/D_L00_001B3FE0.inc"
};

MenuLabelScreen D_L00_001B4068 DATA_SECTION(D_L00_001B4068) = {
#include "data_inc/l00/D_L00_001B4068.inc"
};

MenuTextItem D_L00_001B40C0[] DATA_SECTION(D_L00_001B40C0) = {
#include "data_inc/l00/D_L00_001B40C0.inc"
};
DATA_ALIGNMENT(D_L00_001B40C0, u32);

MenuListScreen D_L00_001B47D8 DATA_SECTION(D_L00_001B47D8) = {
#include "data_inc/l00/D_L00_001B47D8.inc"
};

MenuLabelScreen D_L00_001B4828 DATA_SECTION(D_L00_001B4828) = {
#include "data_inc/l00/D_L00_001B4828.inc"
};

MenuPage D_L00_001B4880 DATA_SECTION(D_L00_001B4880) = {
#include "data_inc/l00/D_L00_001B4880.inc"
};

MenuLabelScreen D_L00_001B4908 DATA_SECTION(D_L00_001B4908) = {
#include "data_inc/l00/D_L00_001B4908.inc"
};

u32 D_L00_001B4960[] DATA_SECTION(D_L00_001B4960) = {
#include "data_inc/l00/D_L00_001B4960.inc"
};

MenuPage D_L00_001B49C8 DATA_SECTION(D_L00_001B49C8) = {
#include "data_inc/l00/D_L00_001B49C8.inc"
};

MenuLabelScreen D_L00_001B4A50 DATA_SECTION(D_L00_001B4A50) = {
#include "data_inc/l00/D_L00_001B4A50.inc"
};

u32 D_L00_001B4AA8[] DATA_SECTION(D_L00_001B4AA8) = {
#include "data_inc/l00/D_L00_001B4AA8.inc"
};

MenuListScreen D_L00_001B4BC0 DATA_SECTION(D_L00_001B4BC0) = {
#include "data_inc/l00/D_L00_001B4BC0.inc"
};

MenuStreamScreen D_L00_001B4C10 DATA_SECTION(D_L00_001B4C10) = {
#include "data_inc/l00/D_L00_001B4C10.inc"
};

MenuLabelScreen D_L00_001B4C78 DATA_SECTION(D_L00_001B4C78) = {
#include "data_inc/l00/D_L00_001B4C78.inc"
};

MenuPage D_L00_001B4CD0 DATA_SECTION(D_L00_001B4CD0) = {
#include "data_inc/l00/D_L00_001B4CD0.inc"
};

MenuLabelScreen D_L00_001B4D58 DATA_SECTION(D_L00_001B4D58) = {
#include "data_inc/l00/D_L00_001B4D58.inc"
};

MenuStreamScreen D_L00_001B4DB0 DATA_SECTION(D_L00_001B4DB0) = {
#include "data_inc/l00/D_L00_001B4DB0.inc"
};

MenuTextItem D_L00_001B4E18[] DATA_SECTION(D_L00_001B4E18) = {
#include "data_inc/l00/D_L00_001B4E18.inc"
};

MenuListScreen D_L00_001B4E78 DATA_SECTION(D_L00_001B4E78) = {
#include "data_inc/l00/D_L00_001B4E78.inc"
};

u32 D_L00_001B4EC8[] DATA_SECTION(D_L00_001B4EC8) = {
#include "data_inc/l00/D_L00_001B4EC8.inc"
};

MenuLabelScreen D_L00_001B4EE8 DATA_SECTION(D_L00_001B4EE8) = {
#include "data_inc/l00/D_L00_001B4EE8.inc"
};

MenuPage D_L00_001B4F40 DATA_SECTION(D_L00_001B4F40) = {
#include "data_inc/l00/D_L00_001B4F40.inc"
};

MenuLabelScreen D_L00_001B4FC8 DATA_SECTION(D_L00_001B4FC8) = {
#include "data_inc/l00/D_L00_001B4FC8.inc"
};

u32 D_L00_001B5020[] DATA_SECTION(D_L00_001B5020) = {
#include "data_inc/l00/D_L00_001B5020.inc"
};

u32 D_L00_001B5060[] DATA_SECTION(D_L00_001B5060) = {
#include "data_inc/l00/D_L00_001B5060.inc"
};

MenuPage D_L00_001B50A0 DATA_SECTION(D_L00_001B50A0) = {
#include "data_inc/l00/D_L00_001B50A0.inc"
};

MenuLabelScreen D_L00_001B5128 DATA_SECTION(D_L00_001B5128) = {
#include "data_inc/l00/D_L00_001B5128.inc"
};

u32 D_L00_001B5180[] DATA_SECTION(D_L00_001B5180) = {
#include "data_inc/l00/D_L00_001B5180.inc"
};

MenuStreamScreen D_L00_001B51E8 DATA_SECTION(D_L00_001B51E8) = {
#include "data_inc/l00/D_L00_001B51E8.inc"
};

MenuLabelScreen D_L00_001B5250 DATA_SECTION(D_L00_001B5250) = {
#include "data_inc/l00/D_L00_001B5250.inc"
};

u32 D_L00_001B52A8[] DATA_SECTION(D_L00_001B52A8) = {
#include "data_inc/l00/D_L00_001B52A8.inc"
};

u32 D_L00_001B5368[] DATA_SECTION(D_L00_001B5368) = {
#include "data_inc/l00/D_L00_001B5368.inc"
};

MenuPage D_L00_001B5428 DATA_SECTION(D_L00_001B5428) = {
#include "data_inc/l00/D_L00_001B5428.inc"
};

MenuLabelScreen D_L00_001B54B0 DATA_SECTION(D_L00_001B54B0) = {
#include "data_inc/l00/D_L00_001B54B0.inc"
};

u32 D_L00_001B5508[] DATA_SECTION(D_L00_001B5508) = {
#include "data_inc/l00/D_L00_001B5508.inc"
};

MenuStreamScreen D_L00_001B5570 DATA_SECTION(D_L00_001B5570) = {
#include "data_inc/l00/D_L00_001B5570.inc"
};

MenuLabelScreen D_L00_001B55D8 DATA_SECTION(D_L00_001B55D8) = {
#include "data_inc/l00/D_L00_001B55D8.inc"
};

MenuLabelScreen D_L00_001B5630 DATA_SECTION(D_L00_001B5630) = {
#include "data_inc/l00/D_L00_001B5630.inc"
};

MenuPage D_L00_001B5688 DATA_SECTION(D_L00_001B5688) = {
#include "data_inc/l00/D_L00_001B5688.inc"
};

MenuLabelScreen D_L00_001B5710 DATA_SECTION(D_L00_001B5710) = {
#include "data_inc/l00/D_L00_001B5710.inc"
};

MenuTextItem D_L00_001B5768[] DATA_SECTION(D_L00_001B5768) = {
#include "data_inc/l00/D_L00_001B5768.inc"
};
DATA_ALIGNMENT(D_L00_001B5768, u32);

u32 D_L00_001B5790[] DATA_SECTION(D_L00_001B5790) = {
#include "data_inc/l00/D_L00_001B5790.inc"
};

MenuLabelScreen D_L00_001B5858 DATA_SECTION(D_L00_001B5858) = {
#include "data_inc/l00/D_L00_001B5858.inc"
};

u32 D_L00_001B58B0[] DATA_SECTION(D_L00_001B58B0) = {
#include "data_inc/l00/D_L00_001B58B0.inc"
};

u32 D_L00_001B58D8[] DATA_SECTION(D_L00_001B58D8) = {
#include "data_inc/l00/D_L00_001B58D8.inc"
};

MenuPage D_L00_001B5918 DATA_SECTION(D_L00_001B5918) = {
#include "data_inc/l00/D_L00_001B5918.inc"
};

MenuLabelScreen D_L00_001B59A0 DATA_SECTION(D_L00_001B59A0) = {
#include "data_inc/l00/D_L00_001B59A0.inc"
};

u32 D_L00_001B59F8[] DATA_SECTION(D_L00_001B59F8) = {
#include "data_inc/l00/D_L00_001B59F8.inc"
};

MenuPage D_L00_001B5A48 DATA_SECTION(D_L00_001B5A48) = {
#include "data_inc/l00/D_L00_001B5A48.inc"
};

u32 D_L00_001B5AD0[] DATA_SECTION(D_L00_001B5AD0) = {
#include "data_inc/l00/D_L00_001B5AD0.inc"
};

MenuLabelScreen D_L00_001B5B58 DATA_SECTION(D_L00_001B5B58) = {
#include "data_inc/l00/D_L00_001B5B58.inc"
};

MenuLabelScreen D_L00_001B5BB0 DATA_SECTION(D_L00_001B5BB0) = {
#include "data_inc/l00/D_L00_001B5BB0.inc"
};

u32 D_L00_001B5C08[] DATA_SECTION(D_L00_001B5C08) = {
#include "data_inc/l00/D_L00_001B5C08.inc"
};

u32 D_L00_001B5C60[] DATA_SECTION(D_L00_001B5C60) = {
#include "data_inc/l00/D_L00_001B5C60.inc"
};

u32 D_L00_001B5CB0[] DATA_SECTION(D_L00_001B5CB0) = {
#include "data_inc/l00/D_L00_001B5CB0.inc"
};

MenuTextItem D_L00_001B5D00[] DATA_SECTION(D_L00_001B5D00) = {
#include "data_inc/l00/D_L00_001B5D00.inc"
};
DATA_ALIGNMENT(D_L00_001B5D00, u32);

MenuListScreen D_L00_001B5D28 DATA_SECTION(D_L00_001B5D28) = {
#include "data_inc/l00/D_L00_001B5D28.inc"
};

MenuStreamScreen D_L00_001B5D78 DATA_SECTION(D_L00_001B5D78) = {
#include "data_inc/l00/D_L00_001B5D78.inc"
};

MenuPage D_L00_001B5DE0 DATA_SECTION(D_L00_001B5DE0) = {
#include "data_inc/l00/D_L00_001B5DE0.inc"
};

MenuLabelScreen D_L00_001B5E68 DATA_SECTION(D_L00_001B5E68) = {
#include "data_inc/l00/D_L00_001B5E68.inc"
};

u32 D_L00_001B5EC0[] DATA_SECTION(D_L00_001B5EC0) = {
#include "data_inc/l00/D_L00_001B5EC0.inc"
};

u32 D_L00_001B5F20[] DATA_SECTION(D_L00_001B5F20) = {
#include "data_inc/l00/D_L00_001B5F20.inc"
};

MenuPage D_L00_001B5F60 DATA_SECTION(D_L00_001B5F60) = {
#include "data_inc/l00/D_L00_001B5F60.inc"
};

u32 D_L00_001B5FE8[] DATA_SECTION(D_L00_001B5FE8) = {
#include "data_inc/l00/D_L00_001B5FE8.inc"
};

MenuPage D_L00_001B6038 DATA_SECTION(D_L00_001B6038) = {
#include "data_inc/l00/D_L00_001B6038.inc"
};

MenuLabelScreen D_L00_001B60C0 DATA_SECTION(D_L00_001B60C0) = {
#include "data_inc/l00/D_L00_001B60C0.inc"
};

MenuStreamScreen D_L00_001B6118 DATA_SECTION(D_L00_001B6118) = {
#include "data_inc/l00/D_L00_001B6118.inc"
};

u32 D_L00_001B6180[] DATA_SECTION(D_L00_001B6180) = {
#include "data_inc/l00/D_L00_001B6180.inc"
};

u32 D_L00_001B61E0[] DATA_SECTION(D_L00_001B61E0) = {
#include "data_inc/l00/D_L00_001B61E0.inc"
};

u32 D_L00_001B6248[] DATA_SECTION(D_L00_001B6248) = {
#include "data_inc/l00/D_L00_001B6248.inc"
};

u32 D_L00_001B6308[] DATA_SECTION(D_L00_001B6308) = {
#include "data_inc/l00/D_L00_001B6308.inc"
};

MenuLabelScreen D_L00_001B6330 DATA_SECTION(D_L00_001B6330) = {
#include "data_inc/l00/D_L00_001B6330.inc"
};

u32 D_L00_001B6388[] DATA_SECTION(D_L00_001B6388) = {
#include "data_inc/l00/D_L00_001B6388.inc"
};

MenuLabelScreen D_L00_001B63B0 DATA_SECTION(D_L00_001B63B0) = {
#include "data_inc/l00/D_L00_001B63B0.inc"
};

MenuPage pause_menu_planets_page DATA_SECTION(D_L00_001B6408) = {
#include "data_inc/l00/D_L00_001B6408.inc"
};

MenuStreamScreen D_L00_001B6490 DATA_SECTION(D_L00_001B6490) = {
#include "data_inc/l00/D_L00_001B6490.inc"
};

u32 D_L00_001B64F8[] DATA_SECTION(D_L00_001B64F8) = {
#include "data_inc/l00/D_L00_001B64F8.inc"
};

u32 D_L00_001B6638[] DATA_SECTION(D_L00_001B6638) = {
#include "data_inc/l00/D_L00_001B6638.inc"
};

u32 D_L00_001B66E0[] DATA_SECTION(D_L00_001B66E0) = {
#include "data_inc/l00/D_L00_001B66E0.inc"
};

u32 D_L00_001B6710[] DATA_SECTION(D_L00_001B6710) = {
#include "data_inc/l00/D_L00_001B6710.inc"
};

MenuPage pause_menu_planet_chosen_page DATA_SECTION(D_L00_001B6778) = {
#include "data_inc/l00/D_L00_001B6778.inc"
};

MenuListScreen D_L00_001B6800 DATA_SECTION(D_L00_001B6800) = {
#include "data_inc/l00/D_L00_001B6800.inc"
};

u32 D_L00_001B6850[] DATA_SECTION(D_L00_001B6850) = {
#include "data_inc/l00/D_L00_001B6850.inc"
};

u32 D_L00_001B68D0[] DATA_SECTION(D_L00_001B68D0) = {
#include "data_inc/l00/D_L00_001B68D0.inc"
};

u32 D_L00_001B6938[] DATA_SECTION(D_L00_001B6938) = {
#include "data_inc/l00/D_L00_001B6938.inc"
};

u32 D_L00_001B6A80[] DATA_SECTION(D_L00_001B6A80) = {
#include "data_inc/l00/D_L00_001B6A80.inc"
};

u32 D_L00_001B6AD0[] DATA_SECTION(D_L00_001B6AD0) = {
#include "data_inc/l00/D_L00_001B6AD0.inc"
};

MenuTextItem D_L00_001B6B28[] DATA_SECTION(D_L00_001B6B28) = {
#include "data_inc/l00/D_L00_001B6B28.inc"
};
DATA_ALIGNMENT(D_L00_001B6B28, u32);

MenuListScreen D_L00_001B6B50 DATA_SECTION(D_L00_001B6B50) = {
#include "data_inc/l00/D_L00_001B6B50.inc"
};

MenuPage pause_menu_goodies_page DATA_SECTION(D_L00_001B6BA0) = {
#include "data_inc/l00/D_L00_001B6BA0.inc"
};

MenuLabelScreen D_L00_001B6C28 DATA_SECTION(D_L00_001B6C28) = {
#include "data_inc/l00/D_L00_001B6C28.inc"
};

MenuTextItem D_L00_001B6C80[] DATA_SECTION(D_L00_001B6C80) = {
#include "data_inc/l00/D_L00_001B6C80.inc"
};

int D_L00_001B6CF8[] DATA_SECTION(D_L00_001B6CF8) = {
#include "data_inc/l00/D_L00_001B6CF8.inc"
};

MenuLabelScreen D_L00_001B6D20 DATA_SECTION(D_L00_001B6D20) = {
#include "data_inc/l00/D_L00_001B6D20.inc"
};

MenuListScreen D_L00_001B6D78 DATA_SECTION(D_L00_001B6D78) = {
#include "data_inc/l00/D_L00_001B6D78.inc"
};

u32 D_L00_001B6DC8[] DATA_SECTION(D_L00_001B6DC8) = {
#include "data_inc/l00/D_L00_001B6DC8.inc"
};

MenuPage pause_menu_credits_page DATA_SECTION(D_L00_001B6EB8) = {
#include "data_inc/l00/D_L00_001B6EB8.inc"
};

MenuLabelScreen D_L00_001B6F40 DATA_SECTION(D_L00_001B6F40) = {
#include "data_inc/l00/D_L00_001B6F40.inc"
};

u32 D_L00_001B6F98[] DATA_SECTION(D_L00_001B6F98) = {
#include "data_inc/l00/D_L00_001B6F98.inc"
};

MenuStreamScreen D_L00_001B6FF0 DATA_SECTION(D_L00_001B6FF0) = {
#include "data_inc/l00/D_L00_001B6FF0.inc"
};

MenuStreamScreen D_L00_001B7058 DATA_SECTION(D_L00_001B7058) = {
#include "data_inc/l00/D_L00_001B7058.inc"
};

MenuPage D_L00_001B70C0 DATA_SECTION(D_L00_001B70C0) = {
#include "data_inc/l00/D_L00_001B70C0.inc"
};

MenuLabelScreen D_L00_001B7148 DATA_SECTION(D_L00_001B7148) = {
#include "data_inc/l00/D_L00_001B7148.inc"
};

u32 D_L00_001B71A0[] DATA_SECTION(D_L00_001B71A0) = {
#include "data_inc/l00/D_L00_001B71A0.inc"
};

MenuStreamScreen D_L00_001B71F8 DATA_SECTION(D_L00_001B71F8) = {
#include "data_inc/l00/D_L00_001B71F8.inc"
};

MenuTextItem D_L00_001B7260[] DATA_SECTION(D_L00_001B7260) = {
#include "data_inc/l00/D_L00_001B7260.inc"
};
DATA_ALIGNMENT(D_L00_001B7260, u32);

u32 D_L00_001B73D8[] DATA_SECTION(D_L00_001B73D8) = {
#include "data_inc/l00/D_L00_001B73D8.inc"
};

MenuLabelScreen D_L00_001B74C8 DATA_SECTION(D_L00_001B74C8) = {
#include "data_inc/l00/D_L00_001B74C8.inc"
};

MenuListScreen D_L00_001B7520 DATA_SECTION(D_L00_001B7520) = {
#include "data_inc/l00/D_L00_001B7520.inc"
};

MenuPage pause_menu_game_won_page DATA_SECTION(D_L00_001B7570) = {
#include "data_inc/l00/D_L00_001B7570.inc"
};

u32 D_L00_001B75F8[] DATA_SECTION(D_L00_001B75F8) = {
#include "data_inc/l00/D_L00_001B75F8.inc"
};

MenuTextItem D_L00_001B76B8[] DATA_SECTION(D_L00_001B76B8) = {
#include "data_inc/l00/D_L00_001B76B8.inc"
};
DATA_ALIGNMENT(D_L00_001B76B8, u32);

u32 D_L00_001B76E0[] DATA_SECTION(D_L00_001B76E0) = {
#include "data_inc/l00/D_L00_001B76E0.inc"
};

u32 D_L00_001B77E0[] DATA_SECTION(D_L00_001B77E0) = {
#include "data_inc/l00/D_L00_001B77E0.inc"
};

u32 D_L00_001B7838[] DATA_SECTION(D_L00_001B7838) = {
#include "data_inc/l00/D_L00_001B7838.inc"
};

u32 D_L00_001B78C0[] DATA_SECTION(D_L00_001B78C0) = {
#include "data_inc/l00/D_L00_001B78C0.inc"
};

u32 D_L00_001B7918[] DATA_SECTION(D_L00_001B7918) = {
#include "data_inc/l00/D_L00_001B7918.inc"
};

int D_L00_001B796C DATA_SECTION(D_L00_001B796C) = {0};

MenuStreamScreen D_L00_001B7970 DATA_SECTION(D_L00_001B7970) = {
#include "data_inc/l00/D_L00_001B7970.inc"
};

u32 D_L00_001B79D8[] DATA_SECTION(D_L00_001B79D8) = {
#include "data_inc/l00/D_L00_001B79D8.inc"
};

MenuStreamScreen D_L00_001B7A60 DATA_SECTION(D_L00_001B7A60) = {
#include "data_inc/l00/D_L00_001B7A60.inc"
};

MenuLabelScreen D_L00_001B7AC8 DATA_SECTION(D_L00_001B7AC8) = {
#include "data_inc/l00/D_L00_001B7AC8.inc"
};

MenuTextItem D_L00_001B7B20[] DATA_SECTION(D_L00_001B7B20) = {
#include "data_inc/l00/D_L00_001B7B20.inc"
};

MenuListScreen D_L00_001B7B50 DATA_SECTION(D_L00_001B7B50) = {
#include "data_inc/l00/D_L00_001B7B50.inc"
};

u32 D_L00_001B7BA0[] DATA_SECTION(D_L00_001B7BA0) = {
#include "data_inc/l00/D_L00_001B7BA0.inc"
};

MenuLabelScreen D_L00_001B7C18 DATA_SECTION(D_L00_001B7C18) = {
#include "data_inc/l00/D_L00_001B7C18.inc"
};

MenuPage pause_menu_no_toggle_page_3 DATA_SECTION(D_L00_001B7C70) = {
#include "data_inc/l00/D_L00_001B7C70.inc"
};

MenuLabelScreen D_L00_001B7CF8 DATA_SECTION(D_L00_001B7CF8) = {
#include "data_inc/l00/D_L00_001B7CF8.inc"
};

MenuTextItem D_L00_001B7D50[] DATA_SECTION(D_L00_001B7D50) = {
#include "data_inc/l00/D_L00_001B7D50.inc"
};

MenuListScreen D_L00_001B7D80 DATA_SECTION(D_L00_001B7D80) = {
#include "data_inc/l00/D_L00_001B7D80.inc"
};

MenuStreamScreen D_L00_001B7DD0 DATA_SECTION(D_L00_001B7DD0) = {
#include "data_inc/l00/D_L00_001B7DD0.inc"
};

MenuTextItem D_L00_001B7E38[] DATA_SECTION(D_L00_001B7E38) = {
#include "data_inc/l00/D_L00_001B7E38.inc"
};
DATA_ALIGNMENT(D_L00_001B7E38, u32);

MenuListScreen D_L00_001B7E60 DATA_SECTION(D_L00_001B7E60) = {
#include "data_inc/l00/D_L00_001B7E60.inc"
};

MenuPage D_L00_001B7EB0 DATA_SECTION(D_L00_001B7EB0) = {
#include "data_inc/l00/D_L00_001B7EB0.inc"
};

MenuLabelScreen D_L00_001B7F38 DATA_SECTION(D_L00_001B7F38) = {
#include "data_inc/l00/D_L00_001B7F38.inc"
};

MenuOption D_L00_001B7F90[13] DATA_SECTION(D_L00_001B7F90) = {0};
DATA_ALIGNMENT(D_L00_001B7F90, u32);

u32 D_L00_001B8098[] DATA_SECTION(D_L00_001B8098) = {
#include "data_inc/l00/D_L00_001B8098.inc"
};

MenuTextItem D_L00_001B80D8[] DATA_SECTION(D_L00_001B80D8) = {
#include "data_inc/l00/D_L00_001B80D8.inc"
};
DATA_ALIGNMENT(D_L00_001B80D8, u32);

MenuListScreen D_L00_001B8100 DATA_SECTION(D_L00_001B8100) = {
#include "data_inc/l00/D_L00_001B8100.inc"
};

MenuPage pause_menu_no_toggle_page_4 DATA_SECTION(D_L00_001B8150) = {
#include "data_inc/l00/D_L00_001B8150.inc"
};

MenuLabelScreen D_L00_001B81D8 DATA_SECTION(D_L00_001B81D8) = {
#include "data_inc/l00/D_L00_001B81D8.inc"
};

MenuTextItem D_L00_001B8230[] DATA_SECTION(D_L00_001B8230) = {
#include "data_inc/l00/D_L00_001B8230.inc"
};
DATA_ALIGNMENT(D_L00_001B8230, u32);

MenuListScreen D_L00_001B8258 DATA_SECTION(D_L00_001B8258) = {
#include "data_inc/l00/D_L00_001B8258.inc"
};

MenuTextItem D_L00_001B82A8[] DATA_SECTION(D_L00_001B82A8) = {
#include "data_inc/l00/D_L00_001B82A8.inc"
};

MenuListScreen D_L00_001B8410 DATA_SECTION(D_L00_001B8410) = {
#include "data_inc/l00/D_L00_001B8410.inc"
};

MenuPage pause_menu_no_toggle_page_5 DATA_SECTION(D_L00_001B8460) = {
#include "data_inc/l00/D_L00_001B8460.inc"
};

MenuLabelScreen D_L00_001B84E8 DATA_SECTION(D_L00_001B84E8) = {
#include "data_inc/l00/D_L00_001B84E8.inc"
};

MenuTextItem D_L00_001B8540[] DATA_SECTION(D_L00_001B8540) = {
#include "data_inc/l00/D_L00_001B8540.inc"
};

MenuTextItem D_L00_001B8570[] DATA_SECTION(D_L00_001B8570) = {
#include "data_inc/l00/D_L00_001B8570.inc"
};
DATA_ALIGNMENT(D_L00_001B8570, u32);

MenuTextItem D_L00_001B85C8[] DATA_SECTION(D_L00_001B85C8) = {
#include "data_inc/l00/D_L00_001B85C8.inc"
};
DATA_ALIGNMENT(D_L00_001B85C8, u32);

MenuTextItem D_L00_001B8608[] DATA_SECTION(D_L00_001B8608) = {
#include "data_inc/l00/D_L00_001B8608.inc"
};

MenuTextItem D_L00_001B8668[] DATA_SECTION(D_L00_001B8668) = {
#include "data_inc/l00/D_L00_001B8668.inc"
};
DATA_ALIGNMENT(D_L00_001B8668, u32);

MenuTextItem D_L00_001B8690[] DATA_SECTION(D_L00_001B8690) = {
#include "data_inc/l00/D_L00_001B8690.inc"
};

MenuTextItem D_L00_001B86D8[] DATA_SECTION(D_L00_001B86D8) = {
#include "data_inc/l00/D_L00_001B86D8.inc"
};
DATA_ALIGNMENT(D_L00_001B86D8, u32);

MenuTextItem D_L00_001B8700[] DATA_SECTION(D_L00_001B8700) = {
#include "data_inc/l00/D_L00_001B8700.inc"
};
DATA_ALIGNMENT(D_L00_001B8700, u32);

MenuTextItem D_L00_001B8740[] DATA_SECTION(D_L00_001B8740) = {
#include "data_inc/l00/D_L00_001B8740.inc"
};

MenuTextItem D_L00_001B87A0[] DATA_SECTION(D_L00_001B87A0) = {
#include "data_inc/l00/D_L00_001B87A0.inc"
};
DATA_ALIGNMENT(D_L00_001B87A0, u32);

MenuTextItem D_L00_001B87C8[] DATA_SECTION(D_L00_001B87C8) = {
#include "data_inc/l00/D_L00_001B87C8.inc"
};
DATA_ALIGNMENT(D_L00_001B87C8, u32);

MenuTextItem D_L00_001B8820[] DATA_SECTION(D_L00_001B8820) = {
#include "data_inc/l00/D_L00_001B8820.inc"
};
DATA_ALIGNMENT(D_L00_001B8820, u32);

MenuTextItem D_L00_001B8860[] DATA_SECTION(D_L00_001B8860) = {
#include "data_inc/l00/D_L00_001B8860.inc"
};
DATA_ALIGNMENT(D_L00_001B8860, u32);

MenuTextItem D_L00_001B88A0[] DATA_SECTION(D_L00_001B88A0) = {
#include "data_inc/l00/D_L00_001B88A0.inc"
};

MenuTextItem D_L00_001B88E8[] DATA_SECTION(D_L00_001B88E8) = {
#include "data_inc/l00/D_L00_001B88E8.inc"
};

MenuTextItem D_L00_001B8930[] DATA_SECTION(D_L00_001B8930) = {
#include "data_inc/l00/D_L00_001B8930.inc"
};

u32 D_L00_001B8960[] DATA_SECTION(D_L00_001B8960) = {
#include "data_inc/l00/D_L00_001B8960.inc"
};

MenuListScreen D_L00_001B89F8 DATA_SECTION(D_L00_001B89F8) = {
#include "data_inc/l00/D_L00_001B89F8.inc"
};

MenuPage pause_menu_title_page DATA_SECTION(D_L00_001B8A48) = {
#include "data_inc/l00/D_L00_001B8A48.inc"
};

MenuTextItem D_L00_001B8AD0[] DATA_SECTION(D_L00_001B8AD0) = {
#include "data_inc/l00/D_L00_001B8AD0.inc"
};

MenuTextItem D_L00_001B8AE8[] DATA_SECTION(D_L00_001B8AE8) = {
#include "data_inc/l00/D_L00_001B8AE8.inc"
};

MenuTextItem D_L00_001B8B00[] DATA_SECTION(D_L00_001B8B00) = {
#include "data_inc/l00/D_L00_001B8B00.inc"
};

MenuListScreen D_L00_001B8B18 DATA_SECTION(D_L00_001B8B18) = {
#include "data_inc/l00/D_L00_001B8B18.inc"
};

MenuListScreen D_L00_001B8B68 DATA_SECTION(D_L00_001B8B68) = {
#include "data_inc/l00/D_L00_001B8B68.inc"
};

MenuListScreen D_L00_001B8BB8 DATA_SECTION(D_L00_001B8BB8) = {
#include "data_inc/l00/D_L00_001B8BB8.inc"
};

u32 D_L00_001B8C08[] DATA_SECTION(D_L00_001B8C08) = {
#include "data_inc/l00/D_L00_001B8C08.inc"
};

MenuListScreen D_L00_001B8CE8 DATA_SECTION(D_L00_001B8CE8) = {
#include "data_inc/l00/D_L00_001B8CE8.inc"
};

MenuPage D_L00_001B8D38 DATA_SECTION(D_L00_001B8D38) = {
#include "data_inc/l00/D_L00_001B8D38.inc"
};

MenuPage D_L00_001B8DC0 DATA_SECTION(D_L00_001B8DC0) = {
#include "data_inc/l00/D_L00_001B8DC0.inc"
};

MenuLabelScreen D_L00_001B8E48 DATA_SECTION(D_L00_001B8E48) = {
#include "data_inc/l00/D_L00_001B8E48.inc"
};

MenuTextItem D_L00_001B8EA0[] DATA_SECTION(D_L00_001B8EA0) = {
#include "data_inc/l00/D_L00_001B8EA0.inc"
};

MenuListScreen D_L00_001B8EE8 DATA_SECTION(D_L00_001B8EE8) = {
#include "data_inc/l00/D_L00_001B8EE8.inc"
};

MenuPage D_L00_001B8F38 DATA_SECTION(D_L00_001B8F38) = {
#include "data_inc/l00/D_L00_001B8F38.inc"
};

MenuLabelScreen D_L00_001B8FC0 DATA_SECTION(D_L00_001B8FC0) = {
#include "data_inc/l00/D_L00_001B8FC0.inc"
};

u32 D_L00_001B9018[] DATA_SECTION(D_L00_001B9018) = {
#include "data_inc/l00/D_L00_001B9018.inc"
};

u32 D_L00_001B9040[] DATA_SECTION(D_L00_001B9040) = {
#include "data_inc/l00/D_L00_001B9040.inc"
};

u32 D_L00_001B9080[] DATA_SECTION(D_L00_001B9080) = {
#include "data_inc/l00/D_L00_001B9080.inc"
};

MenuPage D_L00_001B9108 DATA_SECTION(D_L00_001B9108) = {
#include "data_inc/l00/D_L00_001B9108.inc"
};

MenuLabelScreen D_L00_001B9190 DATA_SECTION(D_L00_001B9190) = {
#include "data_inc/l00/D_L00_001B9190.inc"
};

u32 D_L00_001B91E8[] DATA_SECTION(D_L00_001B91E8) = {
#include "data_inc/l00/D_L00_001B91E8.inc"
};

u32 D_L00_001B9238[] DATA_SECTION(D_L00_001B9238) = {
#include "data_inc/l00/D_L00_001B9238.inc"
};

u32 D_L00_001B9268[] DATA_SECTION(D_L00_001B9268) = {
#include "data_inc/l00/D_L00_001B9268.inc"
};

MenuPage D_L00_001B9340 DATA_SECTION(D_L00_001B9340) = {
#include "data_inc/l00/D_L00_001B9340.inc"
};

u32 D_L00_001B93C8[] DATA_SECTION(D_L00_001B93C8) = {
#include "data_inc/l00/D_L00_001B93C8.inc"
};

u32 unlock_code_key_table[] DATA_SECTION(D_L00_001B9F20) = {
#include "data_inc/l00/D_L00_001B9F20.inc"
};

u32 level_menu_system[16] DATA_SECTION(D_L00_001BA070) = {0};

u32 D_L00_001BA0B0[43] DATA_SECTION(D_L00_001BA0B0) = {0};

Moby *level_menu_system_target DATA_SECTION(D_L00_001BA15C) = 0;

int level_menu_system_return_page[48] DATA_SECTION(D_L00_001BA160) = {0};

u32 pause_menu_panel_mobys[76] DATA_SECTION(D_L00_001BA220) = {0};

PreviewAnimationRequest level_preview_animation_requests[9] DATA_SECTION(D_L00_001BA350) = {0};

MenuStreamBuffer stream_slots[5] DATA_SECTION(D_L00_001BA548) = {0};

MenuGridCell D_L00_001BA570[15] DATA_SECTION(D_L00_001BA570) = {0};
DATA_ALIGNMENT(D_L00_001BA570, u16);

int D_L00_001BA608[16] DATA_SECTION(D_L00_001BA608) = {0};

MenuGridCell D_L00_001BA648[14] DATA_SECTION(D_L00_001BA648) = {0};
DATA_ALIGNMENT(D_L00_001BA648, u32);

int D_L00_001BA6D8[14] DATA_SECTION(D_L00_001BA6D8) = {0};

int D_L00_001BA710[14] DATA_SECTION(D_L00_001BA710) = {0};

MenuTextItem D_L00_001BA748[20] DATA_SECTION(D_L00_001BA748) = {0};

short unlock_code_input[20] DATA_SECTION(D_L00_001BA838) = {0};

int session_moby_killed[64] DATA_SECTION(D_L00_001BA860) = {0};

u32 current_level_state[20] DATA_SECTION(D_L00_001BA960) = {0};

u32 current_moby_states[772] DATA_SECTION(D_L00_001BA9B0) = {0};

u32 checkpoint_level_state[20] DATA_SECTION(D_L00_001BB5C0) = {0};

u32 checkpoint_moby_states[257] DATA_SECTION(D_L00_001BB610) = {0};

u32 checkpoint_level_state_killed[] DATA_SECTION(D_L00_001BBA14) = {
#include "data_inc/l00/D_L00_001BBA14.inc"
};

u32 shrub_class_table[96] DATA_SECTION(D_L00_001BC3C0) = {0};

u32 shrub_class_slot_by_id[256] DATA_SECTION(D_L00_001BC540) = {0};

s32 shrub_packed_texture_refs[512] DATA_SECTION(D_L00_001BC940) = {0};

u32 shrub_class_slot_flags[384] DATA_SECTION(D_L00_001BD140) = {0};

u32 shrub_class_slot_records[256] DATA_SECTION(D_L00_001BD740) = {0};

float sky_pair_particle_positions[] DATA_SECTION(D_L00_001BDB40) = {
#include "data_inc/l00/D_L00_001BDB40.inc"
};

u32 sky_shell_matrix[16] DATA_SECTION(D_L00_001BDB70) = {0};

u32 footstep_sounds_by_level[] DATA_SECTION(D_L00_001BDBB0) = {
#include "data_inc/l00/D_L00_001BDBB0.inc"
};

float ship_entry_point_offsets[] DATA_SECTION(D_L00_001BDC10) = {
#include "data_inc/l00/D_L00_001BDC10.inc"
};

float ship_flame_uvs[] DATA_SECTION(D_L00_001BDD20) = {
#include "data_inc/l00/D_L00_001BDD20.inc"
};

float ship_flame_offsets[] DATA_SECTION(D_L00_001BDD40) = {
#include "data_inc/l00/D_L00_001BDD40.inc"
};

float ship_flame_offsets_1[] DATA_SECTION(D_L00_001BDDC0) = {
#include "data_inc/l00/D_L00_001BDDC0.inc"
};

float ship_flame_offsets_2[] DATA_SECTION(D_L00_001BDDE0) = {
#include "data_inc/l00/D_L00_001BDDE0.inc"
};

u32 ship_flame_corners[] DATA_SECTION(D_L00_001BDE00) = {
#include "data_inc/l00/D_L00_001BDE00.inc"
};

float D_L00_001BE170[] DATA_SECTION(D_L00_001BE170) = {
#include "data_inc/l00/D_L00_001BE170.inc"
};

u32 D_L00_001BE7D0[] DATA_SECTION(D_L00_001BE7D0) = {
#include "data_inc/l00/D_L00_001BE7D0.inc"
};

float D_L00_001BEC70[] DATA_SECTION(D_L00_001BEC70) = {
#include "data_inc/l00/D_L00_001BEC70.inc"
};

float D_L00_001BF2D0[] DATA_SECTION(D_L00_001BF2D0) = {
#include "data_inc/l00/D_L00_001BF2D0.inc"
};

u32 D_L00_001BF540[] DATA_SECTION(D_L00_001BF540) = {
#include "data_inc/l00/D_L00_001BF540.inc"
};

float D_L00_001BF6C0[] DATA_SECTION(D_L00_001BF6C0) = {
#include "data_inc/l00/D_L00_001BF6C0.inc"
};

float D_L00_001BF930[] DATA_SECTION(D_L00_001BF930) = {
#include "data_inc/l00/D_L00_001BF930.inc"
};

u32 D_L00_001BFC40[] DATA_SECTION(D_L00_001BFC40) = {
#include "data_inc/l00/D_L00_001BFC40.inc"
};

float D_L00_001BFF40[] DATA_SECTION(D_L00_001BFF40) = {
#include "data_inc/l00/D_L00_001BFF40.inc"
};

u8 D_L00_001C0000[] DATA_SECTION(D_L00_001C0000) = {
#include "data_inc/l00/D_L00_001C0000.inc"
};

u8 D_L00_001C0003[] DATA_SECTION(D_L00_001C0003) = {
#include "data_inc/l00/D_L00_001C0003.inc"
};

u8 D_L00_001C0005[] DATA_SECTION(D_L00_001C0005) = {
#include "data_inc/l00/D_L00_001C0005.inc"
};

u8 D_L00_001C000E[] DATA_SECTION(D_L00_001C000E) = {
#include "data_inc/l00/D_L00_001C000E.inc"
};

u8 D_L00_001C0017[] DATA_SECTION(D_L00_001C0017) = {
#include "data_inc/l00/D_L00_001C0017.inc"
};

u8 D_L00_001C001C[] DATA_SECTION(D_L00_001C001C) = {
#include "data_inc/l00/D_L00_001C001C.inc"
};

u8 D_L00_001C001F[] DATA_SECTION(D_L00_001C001F) = {
#include "data_inc/l00/D_L00_001C001F.inc"
};

u8 D_L00_001C0025[] DATA_SECTION(D_L00_001C0025) = {
#include "data_inc/l00/D_L00_001C0025.inc"
};

u32 D_L00_001C0044[] DATA_SECTION(D_L00_001C0044) = {
#include "data_inc/l00/D_L00_001C0044.inc"
};

float D_L00_001C0250[] DATA_SECTION(D_L00_001C0250) = {
#include "data_inc/l00/D_L00_001C0250.inc"
};

u32 D_L00_001C04F0[] DATA_SECTION(D_L00_001C04F0) = {
#include "data_inc/l00/D_L00_001C04F0.inc"
};

float D_L00_001C06D0[] DATA_SECTION(D_L00_001C06D0) = {
#include "data_inc/l00/D_L00_001C06D0.inc"
};

u32 l00_stash_slots[] DATA_SECTION(D_L00_001C1668) = {
#include "data_inc/l00/D_L00_001C1668.inc"
};

char D_L00_001C21CC[4] DATA_SECTION(D_L00_001C21CC) =
#include "data_inc/l00/D_L00_001C21CC.inc"
    ;

u32 D_L00_001C21D0[] DATA_SECTION(D_L00_001C21D0) = {
#include "data_inc/l00/D_L00_001C21D0.inc"
};

u32 vendor_item_info[] DATA_SECTION(D_L00_001C2488) = {
#include "data_inc/l00/D_L00_001C2488.inc"
};

float D_L00_001C27A0[] DATA_SECTION(D_L00_001C27A0) = {
#include "data_inc/l00/D_L00_001C27A0.inc"
};

float D_L00_001C27C0[] DATA_SECTION(D_L00_001C27C0) = {
#include "data_inc/l00/D_L00_001C27C0.inc"
};

u32 D_L00_001C2800[] DATA_SECTION(D_L00_001C2800) = {
#include "data_inc/l00/D_L00_001C2800.inc"
};

u32 D_L00_001C2A90[] DATA_SECTION(D_L00_001C2A90) = {
#include "data_inc/l00/D_L00_001C2A90.inc"
};

u32 D_L00_001C2B20[] DATA_SECTION(D_L00_001C2B20) = {
#include "data_inc/l00/D_L00_001C2B20.inc"
};

u32 D_L00_001C30B0[] DATA_SECTION(D_L00_001C30B0) = {
#include "data_inc/l00/D_L00_001C30B0.inc"
};

u32 D_L00_001C3240[] DATA_SECTION(D_L00_001C3240) = {
#include "data_inc/l00/D_L00_001C3240.inc"
};

u32 D_L00_001C32B0[] DATA_SECTION(D_L00_001C32B0) = {
#include "data_inc/l00/D_L00_001C32B0.inc"
};

u32 effect3_font_metrics[] DATA_SECTION(D_L00_001C3C10) = {
#include "data_inc/l00/D_L00_001C3C10.inc"
};

u32 hero_ledge_shimmy_speeds[] DATA_SECTION(D_L00_001C3FB0) = {
#include "data_inc/l00/D_L00_001C3FB0.inc"
};

u32 clank_ledge_shimmy_speeds[] DATA_SECTION(D_L00_001C3FF0) = {
#include "data_inc/l00/D_L00_001C3FF0.inc"
};

char *debug_menu_profiler_mode_texts[] DATA_SECTION(D_L00_001C4128) = {
#include "data_inc/l00/D_L00_001C4128.inc"
};

int level_item_ids[] DATA_SECTION(D_L00_001C4198) = {
#include "data_inc/l00/D_L00_001C4198.inc"
};

u32 D_L00_001C4320[] DATA_SECTION(D_L00_001C4320) = {
#include "data_inc/l00/D_L00_001C4320.inc"
};

VendorItemPrice item_price_table[] DATA_SECTION(D_L00_001C43B0) = {
#include "data_inc/l00/D_L00_001C43B0.inc"
};

int level_point_starts[] DATA_SECTION(D_L00_001C47B8) = {
#include "data_inc/l00/D_L00_001C47B8.inc"
};

s32 tfrag_packed_texture_refs[192] DATA_SECTION(D_L00_001C4D00) = {0};

u32 D_L00_001C5000[704] DATA_SECTION(D_L00_001C5000) = {0};

u32 level_tie_classes[192] DATA_SECTION(D_L00_001C5B00) = {0};

u32 tie_class_slot_by_id[768] DATA_SECTION(D_L00_001C5E00) = {0};

s32 tie_packed_texture_refs[512] DATA_SECTION(D_L00_001C6A00) = {0};

u32 tie_class_slot_flags[512] DATA_SECTION(D_L00_001C7200) = {0};

u32 tie_class_slot_records[1152] DATA_SECTION(D_L00_001C7A00) = {0};

u32 vendor_item_screen_placement[8] DATA_SECTION(D_L00_001C8C00) = {0};

u32 vendor_item_screen_placement_offset[] DATA_SECTION(D_L00_001C8C20) = {
#include "data_inc/l00/D_L00_001C8C20.inc"
};

float vendor_ammo_hologram_placement[] DATA_SECTION(D_L00_001C92F0) = {
#include "data_inc/l00/D_L00_001C92F0.inc"
};

u32 D_L00_001C9310[] DATA_SECTION(D_L00_001C9310) = {
#include "data_inc/l00/D_L00_001C9310.inc"
};

u32 vendor_item_hologram_placement[8] DATA_SECTION(D_L00_001C9C30) = {0};

float D_L00_001C9C50[] DATA_SECTION(D_L00_001C9C50) = {
#include "data_inc/l00/D_L00_001C9C50.inc"
};

s32 vendor_exit_cutscene_ids_by_item[] DATA_SECTION(D_L00_001CA320) = {
#include "data_inc/l00/D_L00_001CA320.inc"
};

float vendor_glass_insets[] DATA_SECTION(D_L00_001CA618) = {
#include "data_inc/l00/D_L00_001CA618.inc"
};

float vendor_hologram_vertex_offsets[] DATA_SECTION(D_L00_001CA680) = {
#include "data_inc/l00/D_L00_001CA680.inc"
};

float vendor_hologram_vertex_uvs[] DATA_SECTION(D_L00_001CA710) = {
#include "data_inc/l00/D_L00_001CA710.inc"
};

int vendor_hologram_cone_colors[] DATA_SECTION(D_L00_001CA758) = {
#include "data_inc/l00/D_L00_001CA758.inc"
};

int vendor_hologram_cone_quads[] DATA_SECTION(D_L00_001CA780) = {
#include "data_inc/l00/D_L00_001CA780.inc"
};

u32 vendor_menu[16] DATA_SECTION(D_L00_001CA7C0) = {0};

int vendor_menu_is_portable[16] DATA_SECTION(D_L00_001CA800) = {0};

u32 D_L00_001CA840[104] DATA_SECTION(D_L00_001CA840) = {0};

u32 vendor_extra[32] DATA_SECTION(D_L00_001CA9E0) = {0};

int walker_gait_animation_index_by_state[] DATA_SECTION(D_L00_001CAA60) = {
#include "data_inc/l00/D_L00_001CAA60.inc"
};

u32 l00_pool_height_grid_layout[] DATA_SECTION(D_L00_001CAB80) = {
#include "data_inc/l00/D_L00_001CAB80.inc"
};

LevelWind level_wind_state DATA_SECTION(D_L00_001CBAC0) = {0};

u8 smoke_particle_unit_positions[17695] DATA_SECTION(D_L00_001CBAE0) = {0};

u8 D_L00_001CFFFF DATA_SECTION(D_L00_001CFFFF) = 0;

u8 D_L00_001D0000 DATA_SECTION(D_L00_001D0000) = 0;

u8 D_L00_001D0001[7] DATA_SECTION(D_L00_001D0001) = {0};

u8 D_L00_001D0008[13] DATA_SECTION(D_L00_001D0008) = {0};

u8 D_L00_001D0015[6] DATA_SECTION(D_L00_001D0015) = {0};

u8 D_L00_001D001B[2] DATA_SECTION(D_L00_001D001B) = {0};

u8 D_L00_001D001D[6] DATA_SECTION(D_L00_001D001D) = {0};

u8 D_L00_001D0023 DATA_SECTION(D_L00_001D0023) = 0;

u16 D_L00_001D0024[5] DATA_SECTION(D_L00_001D0024) = {0};

u16 D_L00_001D002E[729] DATA_SECTION(D_L00_001D002E) = {0};

float smoke_particle_width[1200] DATA_SECTION(D_L00_001D05E0) = {0};

float smoke_particle_height[1200] DATA_SECTION(D_L00_001D18A0) = {0};

u32 l00_smoke_fire_particle_facing_flip_flags[300] DATA_SECTION(D_L00_001D2B60) = {0};

u32 smoke_particle_is_mesh[300] DATA_SECTION(D_L00_001D3010) = {0};

float smoke_particle_scroll[1200] DATA_SECTION(D_L00_001D34C0) = {0};

float smoke_particle_scroll_speed[1200] DATA_SECTION(D_L00_001D4780) = {0};

s16 smoke_particle_fade_in_timer[1200] DATA_SECTION(D_L00_001D5A40) = {0};

s16 smoke_particle_fade_out_timer[1200] DATA_SECTION(D_L00_001D63A0) = {0};

s16 smoke_particle_stay_timer[1200] DATA_SECTION(D_L00_001D6D00) = {0};

float l00_vendor_sparkle_local_vertices[] DATA_SECTION(D_L00_001D7660) = {
#include "data_inc/l00/D_L00_001D7660.inc"
};

float l00_bolt_glint_local_offsets_by_class[] DATA_SECTION(D_L00_001D76D0) = {
#include "data_inc/l00/D_L00_001D76D0.inc"
};

float l00_vendor_sparkle_base_uvs DATA_SECTION(D_L00_001D76F0) = 0;

float D_L00_001D76F4[] DATA_SECTION(D_L00_001D76F4) = {
#include "data_inc/l00/D_L00_001D76F4.inc"
};

int vendor_sparkle_colors[] DATA_SECTION(D_L00_001D7738) = {
#include "data_inc/l00/D_L00_001D7738.inc"
};

int vendor_sparkle_quad_corners[] DATA_SECTION(D_L00_001D7760) = {
#include "data_inc/l00/D_L00_001D7760.inc"
};

float D_L00_001D77E0[] DATA_SECTION(D_L00_001D77E0) = {
#include "data_inc/l00/D_L00_001D77E0.inc"
};

u32 D_L00_001D7BC0[] DATA_SECTION(D_L00_001D7BC0) = {
#include "data_inc/l00/D_L00_001D7BC0.inc"
};

float D_L00_001D7DA0[] DATA_SECTION(D_L00_001D7DA0) = {
#include "data_inc/l00/D_L00_001D7DA0.inc"
};

float D_L00_001D7F90[] DATA_SECTION(D_L00_001D7F90) = {
#include "data_inc/l00/D_L00_001D7F90.inc"
};

u32 D_L00_001D83B0[] DATA_SECTION(D_L00_001D83B0) = {
#include "data_inc/l00/D_L00_001D83B0.inc"
};

float D_L00_001D85B0[] DATA_SECTION(D_L00_001D85B0) = {
#include "data_inc/l00/D_L00_001D85B0.inc"
};

float D_L00_001D87C0[] DATA_SECTION(D_L00_001D87C0) = {
#include "data_inc/l00/D_L00_001D87C0.inc"
};

u32 D_L00_001D8BE0[] DATA_SECTION(D_L00_001D8BE0) = {
#include "data_inc/l00/D_L00_001D8BE0.inc"
};

float D_L00_001D8DE0[] DATA_SECTION(D_L00_001D8DE0) = {
#include "data_inc/l00/D_L00_001D8DE0.inc"
};

float D_L00_001D8FF0[] DATA_SECTION(D_L00_001D8FF0) = {
#include "data_inc/l00/D_L00_001D8FF0.inc"
};

u32 D_L00_001D92C0[] DATA_SECTION(D_L00_001D92C0) = {
#include "data_inc/l00/D_L00_001D92C0.inc"
};

float D_L00_001D9480[] DATA_SECTION(D_L00_001D9480) = {
#include "data_inc/l00/D_L00_001D9480.inc"
};

u32 wrench_swing_trails[] DATA_SECTION(D_L00_001D95E8) = {
#include "data_inc/l00/D_L00_001D95E8.inc"
};

float thruster_flame_ring_points[] DATA_SECTION(D_L00_001D9770) = {
#include "data_inc/l00/D_L00_001D9770.inc"
};

QuadUv thruster_flame_ribbon_uvs[] DATA_SECTION(D_L00_001DA3B0) = {
#include "data_inc/l00/D_L00_001DA3B0.inc"
};

int thruster_flame_ribbon_colors[] DATA_SECTION(D_L00_001DA9D0) = {
#include "data_inc/l00/D_L00_001DA9D0.inc"
};

float thruster_flame_quad_a_corners[] DATA_SECTION(D_L00_001DACE0) = {
#include "data_inc/l00/D_L00_001DACE0.inc"
};

float thruster_flame_quad_b_corners[] DATA_SECTION(D_L00_001DAD20) = {
#include "data_inc/l00/D_L00_001DAD20.inc"
};

float thruster_flame_quad_uvs[] DATA_SECTION(D_L00_001DAD60) = {
#include "data_inc/l00/D_L00_001DAD60.inc"
};

u32 thruster_flame_world_points[] DATA_SECTION(D_L00_001DAD80) = {
#include "data_inc/l00/D_L00_001DAD80.inc"
};

float taunter_effect_quad_corners[] DATA_SECTION(D_L00_001DB700) = {
#include "data_inc/l00/D_L00_001DB700.inc"
};

float taunter_effect_slots[] DATA_SECTION(D_L00_001DB740) = {
#include "data_inc/l00/D_L00_001DB740.inc"
};

float tesla_glow_corners[] DATA_SECTION(D_L00_001DB860) = {
#include "data_inc/l00/D_L00_001DB860.inc"
};

QuadUv tesla_glow_uvs[] DATA_SECTION(D_L00_001DB8A0) = {
#include "data_inc/l00/D_L00_001DB8A0.inc"
};

float l00_tesla_beam_previous_point_window[] DATA_SECTION(D_L00_001DB8B0) = {
#include "data_inc/l00/D_L00_001DB8B0.inc"
};

Vec4 tesla_beam_points[19] DATA_SECTION(D_L00_001DB8C0) = {0};

u32 D_L00_001DB9F0[84] DATA_SECTION(D_L00_001DB9F0) = {0};

u32 tesla_beam_waves[20] DATA_SECTION(D_L00_001DBB40) = {0};

Vec4 tesla_side_offsets[20] DATA_SECTION(D_L00_001DBB90) = {0};

u32 tesla_side_waves[16] DATA_SECTION(D_L00_001DBCD0) = {0};

u32 D_L00_001DBD10[4] DATA_SECTION(D_L00_001DBD10) = {0};

u32 tesla_arc_points[4] DATA_SECTION(D_L00_001DBD20) = {0};

u32 D_L00_001DBD30[76] DATA_SECTION(D_L00_001DBD30) = {0};

float walloper_glow_quad_corners[] DATA_SECTION(D_L00_001DBE60) = {
#include "data_inc/l00/D_L00_001DBE60.inc"
};

float walloper_arc_previous_points[] DATA_SECTION(D_L00_001DBE90) = {
#include "data_inc/l00/D_L00_001DBE90.inc"
};

u32 walloper_arc_points[200] DATA_SECTION(D_L00_001DBEA0) = {0};

short walloper_arc_timers[12] DATA_SECTION(D_L00_001DC1C0) = {0};

short walloper_arc_alphas[12] DATA_SECTION(D_L00_001DC1D8) = {0};

short walloper_arc_state_a[12] DATA_SECTION(D_L00_001DC1F0) = {0};

short walloper_arc_state_b[12] DATA_SECTION(D_L00_001DC208) = {0};

float morphoray_quad_corners[] DATA_SECTION(D_L00_001DC220) = {
#include "data_inc/l00/D_L00_001DC220.inc"
};

float morphoray_previous_nodes[] DATA_SECTION(D_L00_001DC250) = {
#include "data_inc/l00/D_L00_001DC250.inc"
};

u32 morphoray_nodes[4] DATA_SECTION(D_L00_001DC260) = {0};

u32 D_L00_001DC270[44] DATA_SECTION(D_L00_001DC270) = {0};

u32 morphoray_rail_a_points[16] DATA_SECTION(D_L00_001DC320) = {0};

u32 morphoray_previous_ring_vertices[32] DATA_SECTION(D_L00_001DC360) = {0};

u32 morphoray_rail_b_points[48] DATA_SECTION(D_L00_001DC3E0) = {0};

u32 morphoray_ring_vertices[960] DATA_SECTION(D_L00_001DC4A0) = {0};

u32 morphoray_pulse_positions[12] DATA_SECTION(D_L00_001DD3A0) = {0};

u32 morphoray_pulse_directions[12] DATA_SECTION(D_L00_001DD3D0) = {0};

int glove_of_doom_ring[20] DATA_SECTION(D_L00_001DD400) = {0};

Moby *morphoray_chicken_slots[20] DATA_SECTION(D_L00_001DD450) = {0};

SuckRecord morphoray_chicken_suck_records[20] DATA_SECTION(D_L00_001DD4A0) = {0};

u32 morphoray_chicken_knockbacks[] DATA_SECTION(D_L00_001DE260) = {
#include "data_inc/l00/D_L00_001DE260.inc"
};

float crate_debris_piece_offsets[] DATA_SECTION(D_L00_001DEA40) = {
#include "data_inc/l00/D_L00_001DEA40.inc"
};

float crate_debris_piece_rotations[] DATA_SECTION(D_L00_001DEAA0) = {
#include "data_inc/l00/D_L00_001DEAA0.inc"
};

float ship_vertices[] DATA_SECTION(D_L00_001DEB00) = {
#include "data_inc/l00/D_L00_001DEB00.inc"
};

s16 ship_quad_indices[] DATA_SECTION(D_L00_001DF160) = {
#include "data_inc/l00/D_L00_001DF160.inc"
};

float ship_normals[] DATA_SECTION(D_L00_001DFCF0) = {
#include "data_inc/l00/D_L00_001DFCF0.inc"
};

u16 D_L00_001E0000 DATA_SECTION(D_L00_001E0000) =
#include "data_inc/l00/D_L00_001E0000.inc"
    ;

u8 D_L00_001E0002[] DATA_SECTION(D_L00_001E0002) = {
#include "data_inc/l00/D_L00_001E0002.inc"
};

u8 D_L00_001E001D DATA_SECTION(D_L00_001E001D) = 0;

u8 D_L00_001E001E[] DATA_SECTION(D_L00_001E001E) = {
#include "data_inc/l00/D_L00_001E001E.inc"
};

u8 D_L00_001E0021[] DATA_SECTION(D_L00_001E0021) = {
#include "data_inc/l00/D_L00_001E0021.inc"
};

u8 D_L00_001E0024[] DATA_SECTION(D_L00_001E0024) = {
#include "data_inc/l00/D_L00_001E0024.inc"
};

u8 D_L00_001E0027[] DATA_SECTION(D_L00_001E0027) = {
#include "data_inc/l00/D_L00_001E0027.inc"
};

float D_L00_001E002C DATA_SECTION(D_L00_001E002C) =
#include "data_inc/l00/D_L00_001E002C.inc"
    ;

float D_L00_001E0030[] DATA_SECTION(D_L00_001E0030) = {
#include "data_inc/l00/D_L00_001E0030.inc"
};

u32 ship_world_vertices[408] DATA_SECTION(D_L00_001E07F0) = {0};

float ship_reflection_uvs[204] DATA_SECTION(D_L00_001E0E50) = {0};

float ship_previous_uvs[204] DATA_SECTION(D_L00_001E1180) = {0};

u32 metal_detector_manipulator[4] DATA_SECTION(D_L00_001E14B0) = {0};

Vec4 metal_detector_manipulator_rot[3] DATA_SECTION(D_L00_001E14C0) = {0};

float smoke_fire_particle_quad_local_positions[] DATA_SECTION(D_L00_001E14F0) = {
#include "data_inc/l00/D_L00_001E14F0.inc"
};

float smoke_fire_particle_quad_texture_coordinates[] DATA_SECTION(D_L00_001E1530) = {
#include "data_inc/l00/D_L00_001E1530.inc"
};

float smoke_fire_base_mesh_local_positions[] DATA_SECTION(D_L00_001E1550) = {
#include "data_inc/l00/D_L00_001E1550.inc"
};

float smoke_fire_mesh_particle_local_positions[] DATA_SECTION(D_L00_001E1610) = {
#include "data_inc/l00/D_L00_001E1610.inc"
};

int smoke_fire_mesh_quad_vertex_indices[] DATA_SECTION(D_L00_001E16D0) = {
#include "data_inc/l00/D_L00_001E16D0.inc"
};

float smoke_fire_base_mesh_v_coordinates DATA_SECTION(D_L00_001E1730) = 0;

float smoke_fire_base_mesh_u_coordinates[] DATA_SECTION(D_L00_001E1734) = {
#include "data_inc/l00/D_L00_001E1734.inc"
};

float smoke_fire_mesh_particle_v_coordinates DATA_SECTION(D_L00_001E1790) = 0;

float smoke_fire_mesh_particle_u_coordinates[] DATA_SECTION(D_L00_001E1794) = {
#include "data_inc/l00/D_L00_001E1794.inc"
};

float nanotech_orbit_pulse_speeds[] DATA_SECTION(D_L00_001E17F0) = {
#include "data_inc/l00/D_L00_001E17F0.inc"
};

u32 nanotech_mesh_vertices[] DATA_SECTION(D_L00_001E1810) = {
#include "data_inc/l00/D_L00_001E1810.inc"
};

float nanotech_mesh_uvs[] DATA_SECTION(D_L00_001E2A30) = {
#include "data_inc/l00/D_L00_001E2A30.inc"
};

u32 nanotech_mesh_colors[] DATA_SECTION(D_L00_001E3340) = {
#include "data_inc/l00/D_L00_001E3340.inc"
};

u32 nanotech_halo_vertices[] DATA_SECTION(D_L00_001E37D0) = {
#include "data_inc/l00/D_L00_001E37D0.inc"
};

u32 nanotech_halo_quads[] DATA_SECTION(D_L00_001E3DD0) = {
#include "data_inc/l00/D_L00_001E3DD0.inc"
};

float nanotech_glass_vertices[] DATA_SECTION(D_L00_001E3ED0) = {
#include "data_inc/l00/D_L00_001E3ED0.inc"
};

u32 nanotech_glass_quads[] DATA_SECTION(D_L00_001E3FD0) = {
#include "data_inc/l00/D_L00_001E3FD0.inc"
};

u32 nanotech_orbit_offsets[24] DATA_SECTION(D_L00_001E3FF0) = {0};

u32 D_L00_001E4050[8] DATA_SECTION(D_L00_001E4050) = {0};

u32 nanotech_orbit_axes[32] DATA_SECTION(D_L00_001E4070) = {0};

u32 nanotech_mesh_turned_vertices[872] DATA_SECTION(D_L00_001E40F0) = {0};

u32 suck_beam_circle[] DATA_SECTION(D_L00_001E4E90) = {
#include "data_inc/l00/D_L00_001E4E90.inc"
};

u32 suck_beam_particles DATA_SECTION(D_L00_001E4FD0) = 0;

u32 D_L00_001E4FD4[3] DATA_SECTION(D_L00_001E4FD4) = {0};

u32 D_L00_001E4FE0 DATA_SECTION(D_L00_001E4FE0) = 0;

u32 D_L00_001E4FE4[1171] DATA_SECTION(D_L00_001E4FE4) = {0};

u32 suck_beam_ring_vertices_prev[20] DATA_SECTION(D_L00_001E6230) = {0};

u32 suck_beam_points_prev[4] DATA_SECTION(D_L00_001E6280) = {0};

u32 suck_beam_points[40] DATA_SECTION(D_L00_001E6290) = {0};

float suck_beam_turn_speeds[10] DATA_SECTION(D_L00_001E6330) = {0};

short suck_beam_segment_alpha[12] DATA_SECTION(D_L00_001E6358) = {0};

u32 suck_beam_ring_vertices[800] DATA_SECTION(D_L00_001E6370) = {0};

float l00_veldin_robot_effect_quad_template_corners[] DATA_SECTION(D_L00_001E6FF0) = {
#include "data_inc/l00/D_L00_001E6FF0.inc"
};

float beam_endpoint_quad_local_vertices[] DATA_SECTION(D_L00_001E7030) = {
#include "data_inc/l00/D_L00_001E7030.inc"
};

u32 beam_transforms[4] DATA_SECTION(D_L00_001E7070) = {0};

u32 beam_transforms_from_row_1[8] DATA_SECTION(D_L00_001E7080) = {0};

Vec4 beam_origins[9] DATA_SECTION(D_L00_001E70A0) = {0};

Vec4 beam_endpoints[3] DATA_SECTION(D_L00_001E7130) = {0};

Vec4 beam_tip_positions[3] DATA_SECTION(D_L00_001E7160) = {0};

Vec4 beam_strands[18] DATA_SECTION(D_L00_001E7190) = {0};

u32 D_L00_001E72B0[408] DATA_SECTION(D_L00_001E72B0) = {0};

Moby *follow_cam_hidden_collision_mobies[128] DATA_SECTION(D_L00_001E7910) = {0};

float orbit_camera_initial_values[] DATA_SECTION(D_L00_001E7B10) = {
#include "data_inc/l00/D_L00_001E7B10.inc"
};

float orbit_camera_stiffness[] DATA_SECTION(D_L00_001E7B28) = {
#include "data_inc/l00/D_L00_001E7B28.inc"
};

u32 orbit_camera_damping[] DATA_SECTION(D_L00_001E7B40) = {
#include "data_inc/l00/D_L00_001E7B40.inc"
};

u32 D_L00_001E7B78[] DATA_SECTION(D_L00_001E7B78) = {
#include "data_inc/l00/D_L00_001E7B78.inc"
};

u32 camera_collision_grid_out_of_bounds_warning[] DATA_SECTION(D_L00_001E7C00) = {
#include "data_inc/l00/D_L00_001E7C00.inc"
};

u32 l00_debug_menu_column_row_counts[] DATA_SECTION(D_L00_001E7C70) = {
#include "data_inc/l00/D_L00_001E7C70.inc"
};

char level_directory[32] DATA_SECTION(D_L00_001E7C88) =
#include "data_inc/l00/D_L00_001E7C88.inc"
    ;

char occlusion_deltas_file_name[24] DATA_SECTION(D_L00_001E7CA8) =
#include "data_inc/l00/D_L00_001E7CA8.inc"
    ;

char add_sample_format[32] DATA_SECTION(D_L00_001E7CC0) =
#include "data_inc/l00/D_L00_001E7CC0.inc"
    ;

char start_point_format[32] DATA_SECTION(D_L00_001E7CE0) =
#include "data_inc/l00/D_L00_001E7CE0.inc"
    ;

u32 D_L00_001E7D18[2] DATA_SECTION(D_L00_001E7D18) = {0};

u32 D_L00_001E7D4C[] DATA_SECTION(D_L00_001E7D4C) = {
#include "data_inc/l00/D_L00_001E7D4C.inc"
};

u32 D_L00_001E7F44[] DATA_SECTION(D_L00_001E7F44) = {
#include "data_inc/l00/D_L00_001E7F44.inc"
};

u32 l00_hero_world_matrix_selection_indices[] DATA_SECTION(D_L00_001E7F90) = {
#include "data_inc/l00/D_L00_001E7F90.inc"
};

u32 D_L00_001E810C DATA_SECTION(D_L00_001E810C) = 0;

u32 D_L00_001E814C DATA_SECTION(D_L00_001E814C) = 0;

u32 D_L00_001E8198[2] DATA_SECTION(D_L00_001E8198) = {0};

u32 D_L00_001E83AC DATA_SECTION(D_L00_001E83AC) = 0;

u32 D_L00_001E85BC DATA_SECTION(D_L00_001E85BC) = 0;

u32 D_L00_001E8624[3] DATA_SECTION(D_L00_001E8624) = {0};

u32 D_L00_001E883C DATA_SECTION(D_L00_001E883C) = 0;

u32 hud_text_panel_time_format[] DATA_SECTION(D_L00_001E8840) = {
#include "data_inc/l00/D_L00_001E8840.inc"
};

u32 D_L00_001E8950[] DATA_SECTION(D_L00_001E8950) = {
#include "data_inc/l00/D_L00_001E8950.inc"
};

char moby_class_size_format[24] DATA_SECTION(D_L00_001E89C0) =
#include "data_inc/l00/D_L00_001E89C0.inc"
    ;

char too_many_moby_lights_msg[] DATA_SECTION(D_L00_001E89D8) =
#include "data_inc/l00/D_L00_001E89D8.inc"
    ;

char occlusion_moby_mismatch_fmt[56] DATA_SECTION(D_L00_001E8A28) =
#include "data_inc/l00/D_L00_001E8A28.inc"
    ;

char occlusion_tfrag_mismatch_msg[] DATA_SECTION(D_L00_001E8A60) =
#include "data_inc/l00/D_L00_001E8A60.inc"
    ;

char occlusion_tie_mismatch_fmt[56] DATA_SECTION(D_L00_001E8A88) =
#include "data_inc/l00/D_L00_001E8A88.inc"
    ;

u32 no_occlusion_data_msg[] DATA_SECTION(D_L00_001E8AC0) = {
#include "data_inc/l00/D_L00_001E8AC0.inc"
};

char sound_slot_out_of_range_msg[32] DATA_SECTION(D_L00_001E8B00) =
#include "data_inc/l00/D_L00_001E8B00.inc"
    ;

char class_sound_count_mismatch_fmt[48] DATA_SECTION(D_L00_001E8B20) =
#include "data_inc/l00/D_L00_001E8B20.inc"
    ;

char mem_report_header_msg[24] DATA_SECTION(D_L00_001E8B50) =
#include "data_inc/l00/D_L00_001E8B50.inc"
    ;

char mem_report_low_mem_fmt[24] DATA_SECTION(D_L00_001E8B68) =
#include "data_inc/l00/D_L00_001E8B68.inc"
    ;

char mem_report_code_fmt[24] DATA_SECTION(D_L00_001E8B80) =
#include "data_inc/l00/D_L00_001E8B80.inc"
    ;

char mem_report_dead_space_fmt[24] DATA_SECTION(D_L00_001E8B98) =
#include "data_inc/l00/D_L00_001E8B98.inc"
    ;

char mem_report_vu_chain_fmt[24] DATA_SECTION(D_L00_001E8BB0) =
#include "data_inc/l00/D_L00_001E8BB0.inc"
    ;

char mem_report_hud_fmt[24] DATA_SECTION(D_L00_001E8BC8) =
#include "data_inc/l00/D_L00_001E8BC8.inc"
    ;

char mem_report_gadget_buffer_fmt[24] DATA_SECTION(D_L00_001E8BE0) =
#include "data_inc/l00/D_L00_001E8BE0.inc"
    ;

char mem_report_tfrag_geom_fmt[24] DATA_SECTION(D_L00_001E8BF8) =
#include "data_inc/l00/D_L00_001E8BF8.inc"
    ;

char mem_report_no_tfrag_geom_msg[32] DATA_SECTION(D_L00_001E8C10) =
#include "data_inc/l00/D_L00_001E8C10.inc"
    ;

char mem_report_occlusion_fmt[24] DATA_SECTION(D_L00_001E8C30) =
#include "data_inc/l00/D_L00_001E8C30.inc"
    ;

char mem_report_sky_fmt[24] DATA_SECTION(D_L00_001E8C48) =
#include "data_inc/l00/D_L00_001E8C48.inc"
    ;

char mem_report_collision_fmt[24] DATA_SECTION(D_L00_001E8C60) =
#include "data_inc/l00/D_L00_001E8C60.inc"
    ;

char mem_report_texture_data_fmt[24] DATA_SECTION(D_L00_001E8C78) =
#include "data_inc/l00/D_L00_001E8C78.inc"
    ;

char mem_report_particle_vram_fmt[24] DATA_SECTION(D_L00_001E8C90) =
#include "data_inc/l00/D_L00_001E8C90.inc"
    ;

char mem_report_effects_vram_fmt[24] DATA_SECTION(D_L00_001E8CA8) =
#include "data_inc/l00/D_L00_001E8CA8.inc"
    ;

char mem_report_moby_classes_fmt[24] DATA_SECTION(D_L00_001E8CC0) =
#include "data_inc/l00/D_L00_001E8CC0.inc"
    ;

char mem_report_tie_classes_fmt[24] DATA_SECTION(D_L00_001E8CD8) =
#include "data_inc/l00/D_L00_001E8CD8.inc"
    ;

char mem_report_shrub_classes_fmt[24] DATA_SECTION(D_L00_001E8CF0) =
#include "data_inc/l00/D_L00_001E8CF0.inc"
    ;

char mem_report_moby_seqs_fmt[24] DATA_SECTION(D_L00_001E8D08) =
#include "data_inc/l00/D_L00_001E8D08.inc"
    ;

char mem_report_tie_instances_fmt[24] DATA_SECTION(D_L00_001E8D20) =
#include "data_inc/l00/D_L00_001E8D20.inc"
    ;

char mem_report_shrub_instances_fmt[24] DATA_SECTION(D_L00_001E8D38) =
#include "data_inc/l00/D_L00_001E8D38.inc"
    ;

char mem_report_mobys_fmt[24] DATA_SECTION(D_L00_001E8D50) =
#include "data_inc/l00/D_L00_001E8D50.inc"
    ;

char mem_report_moby_pvars_fmt[24] DATA_SECTION(D_L00_001E8D68) =
#include "data_inc/l00/D_L00_001E8D68.inc"
    ;

char mem_report_paths_fmt[24] DATA_SECTION(D_L00_001E8D80) =
#include "data_inc/l00/D_L00_001E8D80.inc"
    ;

char mem_report_particles_fmt[24] DATA_SECTION(D_L00_001E8D98) =
#include "data_inc/l00/D_L00_001E8D98.inc"
    ;

char mem_report_particle_pool_end_fmt[24] DATA_SECTION(D_L00_001E8DB0) =
#include "data_inc/l00/D_L00_001E8DB0.inc"
    ;

u32 mem_report_total_used_fmt[] DATA_SECTION(D_L00_001E8DC8) = {
#include "data_inc/l00/D_L00_001E8DC8.inc"
};

u32 D_L00_001E8E74[3] DATA_SECTION(D_L00_001E8E74) = {0};

u32 map_archive_stash_tag[] DATA_SECTION(D_L00_001E8E80) = {
#include "data_inc/l00/D_L00_001E8E80.inc"
};

char D_L00_001E8EF0[24] DATA_SECTION(D_L00_001E8EF0) =
#include "data_inc/l00/D_L00_001E8EF0.inc"
    ;

char D_L00_001E8F08[24] DATA_SECTION(D_L00_001E8F08) =
#include "data_inc/l00/D_L00_001E8F08.inc"
    ;

char D_L00_001E8F20[24] DATA_SECTION(D_L00_001E8F20) =
#include "data_inc/l00/D_L00_001E8F20.inc"
    ;

char D_L00_001E8F38[24] DATA_SECTION(D_L00_001E8F38) =
#include "data_inc/l00/D_L00_001E8F38.inc"
    ;

char D_L00_001E8F50[24] DATA_SECTION(D_L00_001E8F50) =
#include "data_inc/l00/D_L00_001E8F50.inc"
    ;

char D_L00_001E8F68[24] DATA_SECTION(D_L00_001E8F68) =
#include "data_inc/l00/D_L00_001E8F68.inc"
    ;

char D_L00_001E8F80[24] DATA_SECTION(D_L00_001E8F80) =
#include "data_inc/l00/D_L00_001E8F80.inc"
    ;

char D_L00_001E8F98[24] DATA_SECTION(D_L00_001E8F98) =
#include "data_inc/l00/D_L00_001E8F98.inc"
    ;

char D_L00_001E8FB0[24] DATA_SECTION(D_L00_001E8FB0) =
#include "data_inc/l00/D_L00_001E8FB0.inc"
    ;

char D_L00_001E8FC8[32] DATA_SECTION(D_L00_001E8FC8) =
#include "data_inc/l00/D_L00_001E8FC8.inc"
    ;

u32 D_L00_001E8FE8[] DATA_SECTION(D_L00_001E8FE8) = {
#include "data_inc/l00/D_L00_001E8FE8.inc"
};

char no_environment_sample_message[40] DATA_SECTION(D_L00_001E9258) =
#include "data_inc/l00/D_L00_001E9258.inc"
    ;

char death_bits_moby_debug_format[40] DATA_SECTION(D_L00_001E9280) =
#include "data_inc/l00/D_L00_001E9280.inc"
    ;

char death_bits_bolt_amount_debug_format[24] DATA_SECTION(D_L00_001E92A8) =
#include "data_inc/l00/D_L00_001E92A8.inc"
    ;

u32 D_L00_001E9340[] DATA_SECTION(D_L00_001E9340) = {
#include "data_inc/l00/D_L00_001E9340.inc"
};

BurstColors burst_first_color_palette DATA_SECTION(D_L00_001E93B0) = {
#include "data_inc/l00/D_L00_001E93B0.inc"
};

BurstColors burst_second_color_palette DATA_SECTION(D_L00_001E93C8) = {
#include "data_inc/l00/D_L00_001E93C8.inc"
};

u32 l00_planet_unlock_dialogue_message_ids[] DATA_SECTION(D_L00_001E93E0) = {
#include "data_inc/l00/D_L00_001E93E0.inc"
};

u32 level_transition_target_fmt[] DATA_SECTION(D_L00_001E9530) = {
#include "data_inc/l00/D_L00_001E9530.inc"
};

u32 D_L00_001E9724[] DATA_SECTION(D_L00_001E9724) = {
#include "data_inc/l00/D_L00_001E9724.inc"
};

u32 mpeg_memory_alloc_error_format[] DATA_SECTION(D_L00_001E9800) = {
#include "data_inc/l00/D_L00_001E9800.inc"
};

u32 D_L00_001E9A44[3] DATA_SECTION(D_L00_001E9A44) = {0};

u32 D_L00_001E9A7C[] DATA_SECTION(D_L00_001E9A7C) = {
#include "data_inc/l00/D_L00_001E9A7C.inc"
};

u32 D_L00_001E9B24[] DATA_SECTION(D_L00_001E9B24) = {
#include "data_inc/l00/D_L00_001E9B24.inc"
};

u32 mine_flash[] DATA_SECTION(D_L00_001E9BB0) = {
#include "data_inc/l00/D_L00_001E9BB0.inc"
};

u32 gold_mine_flash[] DATA_SECTION(D_L00_001E9C00) = {
#include "data_inc/l00/D_L00_001E9C00.inc"
};

u32 bomb_flash[] DATA_SECTION(D_L00_001E9C50) = {
#include "data_inc/l00/D_L00_001E9C50.inc"
};

u32 bomb_blast_colors[] DATA_SECTION(D_L00_001E9CA0) = {
#include "data_inc/l00/D_L00_001E9CA0.inc"
};

u32 bomb_blast_fade_colors[] DATA_SECTION(D_L00_001E9CB8) = {
#include "data_inc/l00/D_L00_001E9CB8.inc"
};

u32 devastator_flash[] DATA_SECTION(D_L00_001E9CD0) = {
#include "data_inc/l00/D_L00_001E9CD0.inc"
};

u32 gold_devastator_flash[] DATA_SECTION(D_L00_001E9D20) = {
#include "data_inc/l00/D_L00_001E9D20.inc"
};

u32 l00_devastator_missile_impact_color_palette[] DATA_SECTION(D_L00_001E9D70) = {
#include "data_inc/l00/D_L00_001E9D70.inc"
};

u32 l00_devastator_missile_impact_fade_palette[] DATA_SECTION(D_L00_001E9D88) = {
#include "data_inc/l00/D_L00_001E9D88.inc"
};

float D_L00_001E9DB4[] DATA_SECTION(D_L00_001E9DB4) = {
#include "data_inc/l00/D_L00_001E9DB4.inc"
};

IntVec6 glow_burst_spark_colors_a DATA_SECTION(D_L00_001E9DD8) = {
#include "data_inc/l00/D_L00_001E9DD8.inc"
};

u32 glow_burst_spark_colors_b[] DATA_SECTION(D_L00_001E9DF0) = {
#include "data_inc/l00/D_L00_001E9DF0.inc"
};

u32 D_L00_001E9E28[2] DATA_SECTION(D_L00_001E9E28) = {0};

u32 morphoray_spark_colors[] DATA_SECTION(D_L00_001E9E30) = {
#include "data_inc/l00/D_L00_001E9E30.inc"
};

u32 D_L00_001E9E88[2] DATA_SECTION(D_L00_001E9E88) = {0};

char D_L00_001E9EC8[40] DATA_SECTION(D_L00_001E9EC8) =
#include "data_inc/l00/D_L00_001E9EC8.inc"
    ;

char D_L00_001E9EF0[48] DATA_SECTION(D_L00_001E9EF0) =
#include "data_inc/l00/D_L00_001E9EF0.inc"
    ;

u32 D_L00_001E9F7C DATA_SECTION(D_L00_001E9F7C) = 0;

u32 D_L00_001E9F9C DATA_SECTION(D_L00_001E9F9C) = 0;

u32 D_L00_001E9FD8[2] DATA_SECTION(D_L00_001E9FD8) = {0};

u32 D_L00_001EA014[3] DATA_SECTION(D_L00_001EA014) = {0};

u32 D_L00_001EA09C DATA_SECTION(D_L00_001EA09C) = 0;

u32 D_L00_001EA0D8[2] DATA_SECTION(D_L00_001EA0D8) = {0};

u32 D_L00_001EA0F8[2] DATA_SECTION(D_L00_001EA0F8) = {0};

u32 D_L00_001EA118[2] DATA_SECTION(D_L00_001EA118) = {0};

u32 D_L00_001EA158[2] DATA_SECTION(D_L00_001EA158) = {0};

u32 D_L00_001EA184[3] DATA_SECTION(D_L00_001EA184) = {0};

u32 D_L00_001EA1AC DATA_SECTION(D_L00_001EA1AC) = 0;

u32 l00_crate_drop_unused_stack_copy_source[] DATA_SECTION(D_L00_001EA1B0) = {
#include "data_inc/l00/D_L00_001EA1B0.inc"
};

IntVec6 crate_spark_start_colors DATA_SECTION(D_L00_001EA200) = {
#include "data_inc/l00/D_L00_001EA200.inc"
};

IntVec6 crate_spark_end_colors DATA_SECTION(D_L00_001EA218) = {
#include "data_inc/l00/D_L00_001EA218.inc"
};

u32 D_L00_001EA27C DATA_SECTION(D_L00_001EA27C) = 0;

u32 D_L00_001EA294[3] DATA_SECTION(D_L00_001EA294) = {0};

u32 D_L00_001EA2D4[3] DATA_SECTION(D_L00_001EA2D4) = {0};

u32 D_L00_001EA324[3] DATA_SECTION(D_L00_001EA324) = {0};

u32 D_L00_001EA364 DATA_SECTION(D_L00_001EA364) = 0;

char suck_cannon_cleaned_up_moby_fmt[40] DATA_SECTION(D_L00_001EA368) =
#include "data_inc/l00/D_L00_001EA368.inc"
    ;

u32 D_L00_001EA3AC DATA_SECTION(D_L00_001EA3AC) = 0;

char suck_cannon_no_record_msg[48] DATA_SECTION(D_L00_001EA3B0) =
#include "data_inc/l00/D_L00_001EA3B0.inc"
    ;

u32 D_L00_001EA3FC DATA_SECTION(D_L00_001EA3FC) = 0;

u32 D_L00_001EA428[2] DATA_SECTION(D_L00_001EA428) = {0};

u32 suck_blast_flash[] DATA_SECTION(D_L00_001EA430) = {
#include "data_inc/l00/D_L00_001EA430.inc"
};

BurstColors suck_blast_colors_a DATA_SECTION(D_L00_001EA480) = {
#include "data_inc/l00/D_L00_001EA480.inc"
};

BurstColors suck_blast_colors_b DATA_SECTION(D_L00_001EA498) = {
#include "data_inc/l00/D_L00_001EA498.inc"
};

char suckstate_death_obsolete_msg[64] DATA_SECTION(D_L00_001EA4B0) =
#include "data_inc/l00/D_L00_001EA4B0.inc"
    ;

u32 D_L00_001EA528[2] DATA_SECTION(D_L00_001EA528) = {0};

char pilots_helmet_missing_cutscene_format[40] DATA_SECTION(D_L00_001EA530) =
#include "data_inc/l00/D_L00_001EA530.inc"
    ;

char pilots_helmet_already_owned_message[40] DATA_SECTION(D_L00_001EA558) =
#include "data_inc/l00/D_L00_001EA558.inc"
    ;

u32 pilots_helmet_missing_segment_switch_format[] DATA_SECTION(D_L00_001EA580) = {
#include "data_inc/l00/D_L00_001EA580.inc"
};

u32 D_L00_001EA5D4[3] DATA_SECTION(D_L00_001EA5D4) = {0};

u32 D_L00_001EA604[3] DATA_SECTION(D_L00_001EA604) = {0};

u32 D_L00_001EA62C DATA_SECTION(D_L00_001EA62C) = 0;
