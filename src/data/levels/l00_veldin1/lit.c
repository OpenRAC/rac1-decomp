/* Level 00 (Veldin), its data records
   lit: 0x0015F000 to 0x00161EC0
   Each block runs from an address the level's code names, or its own data points at,
   to the next; the jump tables come with their functions. A block takes its name from
   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */
#include "common.h"
#include "structs/cuboid.h"
#include "structs/level_geometry.h"
#include "structs/level_rail.h"
#include "structs/menu.h"
#include "structs/moby.h"

u32 D_L00_0015F000[] DATA_SECTION(D_L00_0015F000) = {
#include "data_inc/l00/D_L00_0015F000.inc"
};

float follow_cam_turn_blend_weight DATA_SECTION(D_L00_0015F040) =
#include "data_inc/l00/D_L00_0015F040.inc"
    ;

float follow_camera_yaw_speed[] DATA_SECTION(D_L00_0015F044) = {
#include "data_inc/l00/D_L00_0015F044.inc"
};

int gCamPostUpdCountLvl DATA_SECTION(D_L00_0015F04C) = {0};

u32 camera_descriptors DATA_SECTION(D_L00_0015F050) = 0;

int gCameraDefCountLvl DATA_SECTION(D_L00_0015F054) = {0};

int camera_collision_mask DATA_SECTION(D_L00_0015F058) = {0};

int gCamSphereMaskLvl DATA_SECTION(D_L00_0015F05C) = {0};

int gCamSphereMaskBaseLvl[8] DATA_SECTION(D_L00_0015F060) = {0};

u32 camera_collision_grid[16] DATA_SECTION(D_L00_0015F080) = {0};

u32 debug_text_queue_cursor DATA_SECTION(D_L00_0015F0C0) =
#include "data_inc/l00/D_L00_0015F0C0.inc"
    ;

u32 debug_text_queue_count[] DATA_SECTION(D_L00_0015F0C4) = {
#include "data_inc/l00/D_L00_0015F0C4.inc"
};

short debug_menu_item_ids[] DATA_SECTION(D_L00_0015F0D0) = {
#include "data_inc/l00/D_L00_0015F0D0.inc"
};

char level_file_path_format[16] DATA_SECTION(D_L00_0015F0E0) =
#include "data_inc/l00/D_L00_0015F0E0.inc"
    ;

char iso_version_suffix[8] DATA_SECTION(D_L00_0015F0F0) =
#include "data_inc/l00/D_L00_0015F0F0.inc"
    ;

char occlusion_samples_file_name[16] DATA_SECTION(D_L00_0015F0F8) =
#include "data_inc/l00/D_L00_0015F0F8.inc"
    ;

char debug_menu_title_text[8] DATA_SECTION(D_L00_0015F108) =
#include "data_inc/l00/D_L00_0015F108.inc"
    ;

char debug_menu_title_underline[16] DATA_SECTION(D_L00_0015F110) =
#include "data_inc/l00/D_L00_0015F110.inc"
    ;

char debug_menu_update_heading[8] DATA_SECTION(D_L00_0015F120) =
#include "data_inc/l00/D_L00_0015F120.inc"
    ;

char debug_menu_update_heading_underline[8] DATA_SECTION(D_L00_0015F128) =
#include "data_inc/l00/D_L00_0015F128.inc"
    ;

char debug_menu_ratchet_update_label[16] DATA_SECTION(D_L00_0015F130) =
#include "data_inc/l00/D_L00_0015F130.inc"
    ;

char debug_menu_mobys_update_label[8] DATA_SECTION(D_L00_0015F140) =
#include "data_inc/l00/D_L00_0015F140.inc"
    ;

char debug_menu_parts_update_label[8] DATA_SECTION(D_L00_0015F148) =
#include "data_inc/l00/D_L00_0015F148.inc"
    ;

char debug_menu_camera_update_label[8] DATA_SECTION(D_L00_0015F150) =
#include "data_inc/l00/D_L00_0015F150.inc"
    ;

char debug_menu_step_update_label[8] DATA_SECTION(D_L00_0015F158) =
#include "data_inc/l00/D_L00_0015F158.inc"
    ;

char debug_menu_selection_marker[8] DATA_SECTION(D_L00_0015F160) =
#include "data_inc/l00/D_L00_0015F160.inc"
    ;

char debug_menu_mode_heading[8] DATA_SECTION(D_L00_0015F168) =
#include "data_inc/l00/D_L00_0015F168.inc"
    ;

char debug_menu_section_heading_underline[8] DATA_SECTION(D_L00_0015F170) =
#include "data_inc/l00/D_L00_0015F170.inc"
    ;

char debug_menu_control_mode_label[] DATA_SECTION(D_L00_0015F178) =
#include "data_inc/l00/D_L00_0015F178.inc"
    ;

char debug_menu_profiler_mode_label[] DATA_SECTION(D_L00_0015F180) =
#include "data_inc/l00/D_L00_0015F180.inc"
    ;

char debug_menu_occlusion_mode_label[8] DATA_SECTION(D_L00_0015F188) =
#include "data_inc/l00/D_L00_0015F188.inc"
    ;

char debug_menu_bookmark_label[16] DATA_SECTION(D_L00_0015F190) =
#include "data_inc/l00/D_L00_0015F190.inc"
    ;

char debug_menu_invincibility_label[8] DATA_SECTION(D_L00_0015F1A0) =
#include "data_inc/l00/D_L00_0015F1A0.inc"
    ;

char debug_menu_draw_distance_override_label[16] DATA_SECTION(D_L00_0015F1A8) =
#include "data_inc/l00/D_L00_0015F1A8.inc"
    ;

char debug_menu_collision_mode_label[8] DATA_SECTION(D_L00_0015F1B8) =
#include "data_inc/l00/D_L00_0015F1B8.inc"
    ;

char debug_menu_television_mode_label[] DATA_SECTION(D_L00_0015F1C0) =
#include "data_inc/l00/D_L00_0015F1C0.inc"
    ;

char debug_menu_screen_mode_label[8] DATA_SECTION(D_L00_0015F1C8) =
#include "data_inc/l00/D_L00_0015F1C8.inc"
    ;

char debug_menu_scene_label[8] DATA_SECTION(D_L00_0015F1D0) =
#include "data_inc/l00/D_L00_0015F1D0.inc"
    ;

char debug_menu_integer_format[8] DATA_SECTION(D_L00_0015F1D8) =
#include "data_inc/l00/D_L00_0015F1D8.inc"
    ;

char debug_menu_no_scene_text[8] DATA_SECTION(D_L00_0015F1E0) =
#include "data_inc/l00/D_L00_0015F1E0.inc"
    ;

char debug_menu_segment_label[] DATA_SECTION(D_L00_0015F1E8) =
#include "data_inc/l00/D_L00_0015F1E8.inc"
    ;

char debug_menu_segment_visited_format[] DATA_SECTION(D_L00_0015F1F0) =
#include "data_inc/l00/D_L00_0015F1F0.inc"
    ;

char debug_menu_draw_heading[8] DATA_SECTION(D_L00_0015F1F8) =
#include "data_inc/l00/D_L00_0015F1F8.inc"
    ;

char debug_menu_darken_draw_label[8] DATA_SECTION(D_L00_0015F200) =
#include "data_inc/l00/D_L00_0015F200.inc"
    ;

char debug_menu_environment_collision_draw_label[16] DATA_SECTION(D_L00_0015F208) =
#include "data_inc/l00/D_L00_0015F208.inc"
    ;

char debug_menu_moby_collision_draw_label[16] DATA_SECTION(D_L00_0015F218) =
#include "data_inc/l00/D_L00_0015F218.inc"
    ;

char debug_menu_hero_collision_draw_label[16] DATA_SECTION(D_L00_0015F228) =
#include "data_inc/l00/D_L00_0015F228.inc"
    ;

char debug_menu_bounding_spheres_draw_label[16] DATA_SECTION(D_L00_0015F238) =
#include "data_inc/l00/D_L00_0015F238.inc"
    ;

char debug_menu_cameras_draw_label[] DATA_SECTION(D_L00_0015F248) =
#include "data_inc/l00/D_L00_0015F248.inc"
    ;

char debug_menu_cuboids_draw_label[] DATA_SECTION(D_L00_0015F250) =
#include "data_inc/l00/D_L00_0015F250.inc"
    ;

char debug_menu_samples_draw_label[] DATA_SECTION(D_L00_0015F258) =
#include "data_inc/l00/D_L00_0015F258.inc"
    ;

char debug_menu_text_draw_label[8] DATA_SECTION(D_L00_0015F260) =
#include "data_inc/l00/D_L00_0015F260.inc"
    ;

char debug_menu_ammo_heading[8] DATA_SECTION(D_L00_0015F268) =
#include "data_inc/l00/D_L00_0015F268.inc"
    ;

char debug_menu_suck_cannon_label[16] DATA_SECTION(D_L00_0015F270) =
#include "data_inc/l00/D_L00_0015F270.inc"
    ;

char debug_menu_morph_ray_label[16] DATA_SECTION(D_L00_0015F280) =
#include "data_inc/l00/D_L00_0015F280.inc"
    ;

char debug_menu_inflato_r_label[16] DATA_SECTION(D_L00_0015F290) =
#include "data_inc/l00/D_L00_0015F290.inc"
    ;

char debug_menu_ryno_label[16] DATA_SECTION(D_L00_0015F2A0) =
#include "data_inc/l00/D_L00_0015F2A0.inc"
    ;

char debug_menu_droids_label[16] DATA_SECTION(D_L00_0015F2B0) =
#include "data_inc/l00/D_L00_0015F2B0.inc"
    ;

char debug_menu_bomb_label[8] DATA_SECTION(D_L00_0015F2C0) =
#include "data_inc/l00/D_L00_0015F2C0.inc"
    ;

char debug_menu_devastator_label[16] DATA_SECTION(D_L00_0015F2C8) =
#include "data_inc/l00/D_L00_0015F2C8.inc"
    ;

char debug_menu_visibomb_label[16] DATA_SECTION(D_L00_0015F2D8) =
#include "data_inc/l00/D_L00_0015F2D8.inc"
    ;

char debug_menu_agents_label[8] DATA_SECTION(D_L00_0015F2E8) =
#include "data_inc/l00/D_L00_0015F2E8.inc"
    ;

char debug_menu_pyrocitor_label[16] DATA_SECTION(D_L00_0015F2F0) =
#include "data_inc/l00/D_L00_0015F2F0.inc"
    ;

char debug_menu_tesla_label[16] DATA_SECTION(D_L00_0015F300) =
#include "data_inc/l00/D_L00_0015F300.inc"
    ;

char debug_menu_mine_glove_label[16] DATA_SECTION(D_L00_0015F310) =
#include "data_inc/l00/D_L00_0015F310.inc"
    ;

char debug_menu_blaster_label[] DATA_SECTION(D_L00_0015F320) =
#include "data_inc/l00/D_L00_0015F320.inc"
    ;

char debug_menu_bolts_label[8] DATA_SECTION(D_L00_0015F328) =
#include "data_inc/l00/D_L00_0015F328.inc"
    ;

char debug_menu_fog_heading[8] DATA_SECTION(D_L00_0015F330) =
#include "data_inc/l00/D_L00_0015F330.inc"
    ;

char debug_menu_fog_heading_underline[8] DATA_SECTION(D_L00_0015F338) =
#include "data_inc/l00/D_L00_0015F338.inc"
    ;

char debug_menu_fog_near_distance_label[] DATA_SECTION(D_L00_0015F340) =
#include "data_inc/l00/D_L00_0015F340.inc"
    ;

char debug_menu_fog_float_format[8] DATA_SECTION(D_L00_0015F348) =
#include "data_inc/l00/D_L00_0015F348.inc"
    ;

char debug_menu_fog_near_intensity_label[] DATA_SECTION(D_L00_0015F350) =
#include "data_inc/l00/D_L00_0015F350.inc"
    ;

char debug_menu_fog_far_distance_label[8] DATA_SECTION(D_L00_0015F358) =
#include "data_inc/l00/D_L00_0015F358.inc"
    ;

char debug_menu_fog_far_intensity_label[8] DATA_SECTION(D_L00_0015F360) =
#include "data_inc/l00/D_L00_0015F360.inc"
    ;

char debug_menu_fog_red_label[] DATA_SECTION(D_L00_0015F368) =
#include "data_inc/l00/D_L00_0015F368.inc"
    ;

char debug_menu_fog_green_label[] DATA_SECTION(D_L00_0015F370) =
#include "data_inc/l00/D_L00_0015F370.inc"
    ;

char debug_menu_fog_blue_label[] DATA_SECTION(D_L00_0015F378) =
#include "data_inc/l00/D_L00_0015F378.inc"
    ;

char debug_menu_misc_heading[8] DATA_SECTION(D_L00_0015F380) =
#include "data_inc/l00/D_L00_0015F380.inc"
    ;

char debug_menu_battle_camera_label[16] DATA_SECTION(D_L00_0015F388) =
#include "data_inc/l00/D_L00_0015F388.inc"
    ;

char debug_menu_actuator_label[16] DATA_SECTION(D_L00_0015F398) =
#include "data_inc/l00/D_L00_0015F398.inc"
    ;

char debug_menu_sample_capture_label[16] DATA_SECTION(D_L00_0015F3A8) =
#include "data_inc/l00/D_L00_0015F3A8.inc"
    ;

char debug_menu_start_capture_label[16] DATA_SECTION(D_L00_0015F3B8) =
#include "data_inc/l00/D_L00_0015F3B8.inc"
    ;

char D_L00_0015F3C8[] DATA_SECTION(D_L00_0015F3C8) =
#include "data_inc/l00/D_L00_0015F3C8.inc"
    ;

char D_L00_0015F3D0[] DATA_SECTION(D_L00_0015F3D0) =
#include "data_inc/l00/D_L00_0015F3D0.inc"
    ;

char D_L00_0015F3D8[] DATA_SECTION(D_L00_0015F3D8) =
#include "data_inc/l00/D_L00_0015F3D8.inc"
    ;

char D_L00_0015F3E0[] DATA_SECTION(D_L00_0015F3E0) =
#include "data_inc/l00/D_L00_0015F3E0.inc"
    ;

char D_L00_0015F3E8[] DATA_SECTION(D_L00_0015F3E8) =
#include "data_inc/l00/D_L00_0015F3E8.inc"
    ;

int level_reset_counter_3f0 DATA_SECTION(D_L00_0015F3F0) = {0};

u32 level_reset_counter_3f4[6] DATA_SECTION(D_L00_0015F3F4) = {0};

int visibomb_render_override_active DATA_SECTION(D_L00_0015F40C) = {0};

char *level_render_setup_packet_copy[] DATA_SECTION(D_L00_0015F410) = {
#include "data_inc/l00/D_L00_0015F410.inc"
};

char *level_render_setup_packet[2] DATA_SECTION(D_L00_0015F418) = {0};

int level_screen_fade_on DATA_SECTION(D_L00_0015F420) = {0};

int level_screen_fade_rgba DATA_SECTION(D_L00_0015F424) = {0};

long level_screen_fade_gs_reg DATA_SECTION(D_L00_0015F428) = {0};

int level_screen_overlay_on DATA_SECTION(D_L00_0015F430) = {0};

int level_screen_overlay_rgba DATA_SECTION(D_L00_0015F434) = {0};

u32 level_screen_overlay_gs_reg[] DATA_SECTION(D_L00_0015F438) = {
#include "data_inc/l00/D_L00_0015F438.inc"
};

int level_draw_enable_mask DATA_SECTION(D_L00_0015F4F4) = {0};

int rendered_frame_count DATA_SECTION(D_L00_0015F4F8) = {0};

u32 gFadeLvl DATA_SECTION(D_L00_0015F4FC) = 0;

int level_white_fade_level DATA_SECTION(D_L00_0015F500) = {0};

int level_letterbox_enabled DATA_SECTION(D_L00_0015F504) = {0};

int level_letterbox_bar_height DATA_SECTION(D_L00_0015F508) = {0};

u32 level_texture_data_base[3] DATA_SECTION(D_L00_0015F50C) = {0};

u32 D_L00_0015F518[2] DATA_SECTION(D_L00_0015F518) = {0};

char *effect_texture_data_base DATA_SECTION(D_L00_0015F520) = 0;

int level_reset_counter_524 DATA_SECTION(D_L00_0015F524) = {0};

int level_reset_counter_528 DATA_SECTION(D_L00_0015F528) = {0};

int level_reset_counter_52c DATA_SECTION(D_L00_0015F52C) = {0};

int level_reset_counter_530 DATA_SECTION(D_L00_0015F530) = {0};

int ground_shadow_count DATA_SECTION(D_L00_0015F534) = {0};

s32 level_textured_sphere_count DATA_SECTION(D_L00_0015F538) = {0};

u32 level_textured_spheres DATA_SECTION(D_L00_0015F53C) = 0;

u32 level_textured_sphere_textures DATA_SECTION(D_L00_0015F540) = 0;

u8 level_fog_color_red DATA_SECTION(D_L00_0015F544) = 0;

u8 level_fog_color_green DATA_SECTION(D_L00_0015F545) = 0;

u16 level_fog_color_blue DATA_SECTION(D_L00_0015F546) = 0;

float level_fog_near_distance DATA_SECTION(D_L00_0015F548) = 0;

float level_fog_far_distance DATA_SECTION(D_L00_0015F54C) = 0;

float level_fog_near_intensity DATA_SECTION(D_L00_0015F550) = 0;

float level_fog_far_intensity DATA_SECTION(D_L00_0015F554) = 0;

int visibomb_missile_cam_flag[] DATA_SECTION(D_L00_0015F558) = {
#include "data_inc/l00/D_L00_0015F558.inc"
};

int level_loop_exit_requested DATA_SECTION(D_L00_0015F650) = {0};

int footstep_sounds_base DATA_SECTION(D_L00_0015F654) = {
#include "data_inc/l00/D_L00_0015F654.inc"
};

int level_vu1_chain_reserved_bytes[] DATA_SECTION(D_L00_0015F658) = {
#include "data_inc/l00/D_L00_0015F658.inc"
};

u32 veldin1_zero_vec[4] DATA_SECTION(D_L00_0015F660) = {0};

int help_message_frames_left DATA_SECTION(D_L00_0015F670) = {0};

int level_help_message_owner DATA_SECTION(D_L00_0015F674) = {0};

int current_moby_mission_complete DATA_SECTION(D_L00_0015F678) = {0};

float big_head_cutscene_fov_scale DATA_SECTION(D_L00_0015F67C) =
#include "data_inc/l00/D_L00_0015F67C.inc"
    ;

float big_head_cutscene_camera_pullback DATA_SECTION(D_L00_0015F680) = 0;

s32 level_mine_77_killed_hero DATA_SECTION(D_L00_0015F684) = {0};

int memcard_menu_alt_route DATA_SECTION(D_L00_0015F688) = {0};

int pause_menu_game_won_opened DATA_SECTION(D_L00_0015F68C) = {0};

int level_game_clock_paused[5] DATA_SECTION(D_L00_0015F690) = {0};

int memcard_last_save_level DATA_SECTION(D_L00_0015F6A4) = {0};

int level_game_mode DATA_SECTION(D_L00_0015F6A8) = {0};

int level_game_mode_frames DATA_SECTION(D_L00_0015F6AC) = {0};

int level_frame_count DATA_SECTION(D_L00_0015F6B0) = {0};

float cpu_frame_load DATA_SECTION(D_L00_0015F6B4) = 0;

u32 level_draw_frame_load DATA_SECTION(D_L00_0015F6B8) = 0;

u32 skip_frame[5] DATA_SECTION(D_L00_0015F6BC) = {0};

int level_sound_slot_count DATA_SECTION(D_L00_0015F6D0) = {0};

u32 level_sound_slots[3] DATA_SECTION(D_L00_0015F6D4) = {0};

int occlusion_grid DATA_SECTION(D_L00_0015F6E0) = {0};

float *level_occl_oct DATA_SECTION(D_L00_0015F6E4) = 0;

int level_occl_fallback_mode[3] DATA_SECTION(D_L00_0015F6E8) = {0};

s32 occlusion_sample_count DATA_SECTION(D_L00_0015F6F4) = {0};

u32 level_collision_row_list[2] DATA_SECTION(D_L00_0015F6F8) = {0};

u16 slideshow DATA_SECTION(D_L00_0015F700) = 0;

u16 D_L00_0015F702 DATA_SECTION(D_L00_0015F702) = 0;

u16 D_L00_0015F704 DATA_SECTION(D_L00_0015F704) = 0;

u16 D_L00_0015F706 DATA_SECTION(D_L00_0015F706) = 0;

u32 D_L00_0015F708 DATA_SECTION(D_L00_0015F708) = 0;

u32 D_L00_0015F70C DATA_SECTION(D_L00_0015F70C) = 0;

int ship_level_exit_requested[2] DATA_SECTION(D_L00_0015F710) = {0};

float level_death_height DATA_SECTION(D_L00_0015F718) = 0;

int nanotech_main_ball DATA_SECTION(D_L00_0015F71C) = {0};

u32 banner_frames_left[2] DATA_SECTION(D_L00_0015F720) = {0};

int race_record_panel_end_y[] DATA_SECTION(D_L00_0015F728) = {
#include "data_inc/l00/D_L00_0015F728.inc"
};

float help_text_entries[] DATA_SECTION(D_L00_0015F740) = {
#include "data_inc/l00/D_L00_0015F740.inc"
};

int hero_hover_start_tap_timer DATA_SECTION(D_L00_0015F754) = {0};

int hero_hover_end_tap_timer DATA_SECTION(D_L00_0015F758) = {0};

float screen_fade_step DATA_SECTION(D_L00_0015F75C) =
#include "data_inc/l00/D_L00_0015F75C.inc"
    ;

int screen_fade_active DATA_SECTION(D_L00_0015F760) = {0};

int screen_fade_phase DATA_SECTION(D_L00_0015F764) = {0};

int look_stat_timer DATA_SECTION(D_L00_0015F768) = {0};

int look_stat_count DATA_SECTION(D_L00_0015F76C) = {0};

short steady_held_items[] DATA_SECTION(D_L00_0015F770) = {
#include "data_inc/l00/D_L00_0015F770.inc"
};

u32 hero_item_history_delay_target[] DATA_SECTION(D_L00_0015F774) = {
#include "data_inc/l00/D_L00_0015F774.inc"
};

short hero_hand_joint_lists[] DATA_SECTION(D_L00_0015F780) = {
#include "data_inc/l00/D_L00_0015F780.inc"
};

u32 hero_headgear_joints[] DATA_SECTION(D_L00_0015F788) = {
#include "data_inc/l00/D_L00_0015F788.inc"
};

u32 hydro_pack_hero_anims[] DATA_SECTION(D_L00_0015F798) = {
#include "data_inc/l00/D_L00_0015F798.inc"
};

short l00_hero_speed_step_animation_frame_offsets[] DATA_SECTION(D_L00_0015F7A8) = {
#include "data_inc/l00/D_L00_0015F7A8.inc"
};

short hero_run_step_start_frames[] DATA_SECTION(D_L00_0015F7B8) = {
#include "data_inc/l00/D_L00_0015F7B8.inc"
};

int hero_run_step_start_frames_1 DATA_SECTION(D_L00_0015F7BC) = {0};

short hero_blend_curve_frame_counts[] DATA_SECTION(D_L00_0015F7C0) = {
#include "data_inc/l00/D_L00_0015F7C0.inc"
};

short hero_state_f_jump_velocity_keys[] DATA_SECTION(D_L00_0015F7C8) = {
#include "data_inc/l00/D_L00_0015F7C8.inc"
};

short clank_blink_joints[] DATA_SECTION(D_L00_0015F7D8) = {
#include "data_inc/l00/D_L00_0015F7D8.inc"
};

u32 D_L00_0015F7E8 DATA_SECTION(D_L00_0015F7E8) =
#include "data_inc/l00/D_L00_0015F7E8.inc"
    ;

LevelRail *level_rails DATA_SECTION(D_L00_0015F7EC) = 0;

int level_rail_count[2] DATA_SECTION(D_L00_0015F7F0) = {0};

char quick_select_width[4] DATA_SECTION(D_L00_0015F7F8) =
#include "data_inc/l00/D_L00_0015F7F8.inc"
    ;

char quick_select_height[4] DATA_SECTION(D_L00_0015F7FC) =
#include "data_inc/l00/D_L00_0015F7FC.inc"
    ;

char quick_select_center_x[4] DATA_SECTION(D_L00_0015F800) =
#include "data_inc/l00/D_L00_0015F800.inc"
    ;

char quick_select_center_y[4] DATA_SECTION(D_L00_0015F804) =
#include "data_inc/l00/D_L00_0015F804.inc"
    ;

int l00_active_moby_context_selector DATA_SECTION(D_L00_0015F808) = {0};

u32 quick_select_page[] DATA_SECTION(D_L00_0015F80C) = {
#include "data_inc/l00/D_L00_0015F80C.inc"
};

u32 gadgebot_selector_slot_tables[] DATA_SECTION(D_L00_0015F820) = {
#include "data_inc/l00/D_L00_0015F820.inc"
};

float hud_bubble_radius_big DATA_SECTION(D_L00_0015F830) =
#include "data_inc/l00/D_L00_0015F830.inc"
    ;

float hud_bubble_radius_middle DATA_SECTION(D_L00_0015F834) =
#include "data_inc/l00/D_L00_0015F834.inc"
    ;

float hud_bubble_radius_small DATA_SECTION(D_L00_0015F838) =
#include "data_inc/l00/D_L00_0015F838.inc"
    ;

int hud_bubble_rows DATA_SECTION(D_L00_0015F83C) = {
#include "data_inc/l00/D_L00_0015F83C.inc"
};

char hud_meter_width[4] DATA_SECTION(D_L00_0015F840) =
#include "data_inc/l00/D_L00_0015F840.inc"
    ;

char hud_meter_height[4] DATA_SECTION(D_L00_0015F844) =
#include "data_inc/l00/D_L00_0015F844.inc"
    ;

float hud_meter_tube_scale_x DATA_SECTION(D_L00_0015F848) =
#include "data_inc/l00/D_L00_0015F848.inc"
    ;

float hud_meter_tube_scale_y DATA_SECTION(D_L00_0015F84C) =
#include "data_inc/l00/D_L00_0015F84C.inc"
    ;

char hud_text_panel_y[8] DATA_SECTION(D_L00_0015F850) =
#include "data_inc/l00/D_L00_0015F850.inc"
    ;

char hud_text_panel_score_format[8] DATA_SECTION(D_L00_0015F858) =
#include "data_inc/l00/D_L00_0015F858.inc"
    ;

int hud_selector_fade_steps DATA_SECTION(D_L00_0015F860) = {
#include "data_inc/l00/D_L00_0015F860.inc"
};

float quick_select_slot_angle_offset DATA_SECTION(D_L00_0015F864) = 0;

float quick_select_snap_margin DATA_SECTION(D_L00_0015F868) =
#include "data_inc/l00/D_L00_0015F868.inc"
    ;

float quick_select_ring_radius DATA_SECTION(D_L00_0015F86C) =
#include "data_inc/l00/D_L00_0015F86C.inc"
    ;

int quick_select_title_color_from DATA_SECTION(D_L00_0015F870) = {
#include "data_inc/l00/D_L00_0015F870.inc"
};

int quick_select_title_color_to DATA_SECTION(D_L00_0015F874) = {
#include "data_inc/l00/D_L00_0015F874.inc"
};

int quick_select_shadow_color_from DATA_SECTION(D_L00_0015F878) = {0};

int quick_select_shadow_color_to DATA_SECTION(D_L00_0015F87C) = {
#include "data_inc/l00/D_L00_0015F87C.inc"
};

char quick_select_no_ammo_color_from[] DATA_SECTION(D_L00_0015F880) =
#include "data_inc/l00/D_L00_0015F880.inc"
    ;

int quick_select_no_ammo_color_to DATA_SECTION(D_L00_0015F884) = {
#include "data_inc/l00/D_L00_0015F884.inc"
};

char quick_select_ammo_color_from[] DATA_SECTION(D_L00_0015F888) =
#include "data_inc/l00/D_L00_0015F888.inc"
    ;

int quick_select_ammo_color_to DATA_SECTION(D_L00_0015F88C) = {
#include "data_inc/l00/D_L00_0015F88C.inc"
};

int quick_select_pulse_period DATA_SECTION(D_L00_0015F890) = {
#include "data_inc/l00/D_L00_0015F890.inc"
};

int quick_select_title_y_with_ammo DATA_SECTION(D_L00_0015F894) = {
#include "data_inc/l00/D_L00_0015F894.inc"
};

int quick_select_title_y_two_lines DATA_SECTION(D_L00_0015F898) = {
#include "data_inc/l00/D_L00_0015F898.inc"
};

int quick_select_title_y_one_line DATA_SECTION(D_L00_0015F89C) = {0};

float quick_select_unselected_alpha_scale DATA_SECTION(D_L00_0015F8A0) =
#include "data_inc/l00/D_L00_0015F8A0.inc"
    ;

float quick_select_ring_aspect DATA_SECTION(D_L00_0015F8A4) =
#include "data_inc/l00/D_L00_0015F8A4.inc"
    ;

u32 hud_ammo_format[] DATA_SECTION(D_L00_0015F8A8) = {
#include "data_inc/l00/D_L00_0015F8A8.inc"
};

char gadgebot_selector_label_color_from[] DATA_SECTION(D_L00_0015F8B4) =
#include "data_inc/l00/D_L00_0015F8B4.inc"
    ;

int gadgebot_selector_label_color_to DATA_SECTION(D_L00_0015F8B8) = {
#include "data_inc/l00/D_L00_0015F8B8.inc"
};

int gadgebot_selector_label_y_offset DATA_SECTION(D_L00_0015F8BC) = {
#include "data_inc/l00/D_L00_0015F8BC.inc"
};

u32 gadgebot_selector_label_texts[] DATA_SECTION(D_L00_0015F8C0) = {
#include "data_inc/l00/D_L00_0015F8C0.inc"
};

int hud_panel_fade_steps[] DATA_SECTION(D_L00_0015F8D0) = {
#include "data_inc/l00/D_L00_0015F8D0.inc"
};

short health_hud_bubble_places_4[] DATA_SECTION(D_L00_0015F8D8) = {
#include "data_inc/l00/D_L00_0015F8D8.inc"
};

int health_hud_base_y_offset DATA_SECTION(D_L00_0015F8E8) = {
#include "data_inc/l00/D_L00_0015F8E8.inc"
};

int health_hud_panel_row_y_step DATA_SECTION(D_L00_0015F8EC) = {
#include "data_inc/l00/D_L00_0015F8EC.inc"
};

int health_hud_panel_y_offset[] DATA_SECTION(D_L00_0015F8F0) = {
#include "data_inc/l00/D_L00_0015F8F0.inc"
};

char health_hud_panel_cap_size[4] DATA_SECTION(D_L00_0015F8FC) =
#include "data_inc/l00/D_L00_0015F8FC.inc"
    ;

int health_hud_panel_max_alpha DATA_SECTION(D_L00_0015F900) = {
#include "data_inc/l00/D_L00_0015F900.inc"
};

int bolt_panel_open_steps_gp DATA_SECTION(D_L00_0015F904) = {
#include "data_inc/l00/D_L00_0015F904.inc"
};

int bolt_text_fade_steps_gp DATA_SECTION(D_L00_0015F908) = {
#include "data_inc/l00/D_L00_0015F908.inc"
};

s32 bolt_text_color_clear DATA_SECTION(D_L00_0015F90C) = {
#include "data_inc/l00/D_L00_0015F90C.inc"
};

s32 bolt_text_color_opaque DATA_SECTION(D_L00_0015F910) = {
#include "data_inc/l00/D_L00_0015F910.inc"
};

s32 bolt_count_text_x DATA_SECTION(D_L00_0015F914) = {
#include "data_inc/l00/D_L00_0015F914.inc"
};

s32 bolt_count_text_y DATA_SECTION(D_L00_0015F918) = {
#include "data_inc/l00/D_L00_0015F918.inc"
};

s32 bolt_separator_x DATA_SECTION(D_L00_0015F91C) = {
#include "data_inc/l00/D_L00_0015F91C.inc"
};

s32 bolt_separator_y DATA_SECTION(D_L00_0015F920) = {
#include "data_inc/l00/D_L00_0015F920.inc"
};

s32 bolt_separator_alt_x DATA_SECTION(D_L00_0015F924) = {
#include "data_inc/l00/D_L00_0015F924.inc"
};

char bolt_separator_alt_y[4] DATA_SECTION(D_L00_0015F928) =
#include "data_inc/l00/D_L00_0015F928.inc"
    ;

s32 bolt_count_digit_width DATA_SECTION(D_L00_0015F92C) = {
#include "data_inc/l00/D_L00_0015F92C.inc"
};

char bolt_count_format[8] DATA_SECTION(D_L00_0015F930) =
#include "data_inc/l00/D_L00_0015F930.inc"
    ;

char bolt_separator_string[8] DATA_SECTION(D_L00_0015F938) =
#include "data_inc/l00/D_L00_0015F938.inc"
    ;

u32 bolt_separator_alt_string[] DATA_SECTION(D_L00_0015F940) = {
#include "data_inc/l00/D_L00_0015F940.inc"
};

char bolt_exclamation_panel_alpha[4] DATA_SECTION(D_L00_0015F9CC) =
#include "data_inc/l00/D_L00_0015F9CC.inc"
    ;

int bolt_exclamation_panel_width DATA_SECTION(D_L00_0015F9D0) = {
#include "data_inc/l00/D_L00_0015F9D0.inc"
};

int bolt_exclamation_panel_right_x DATA_SECTION(D_L00_0015F9D4) = {
#include "data_inc/l00/D_L00_0015F9D4.inc"
};

int bolt_exclamation_text_x DATA_SECTION(D_L00_0015F9D8) = {
#include "data_inc/l00/D_L00_0015F9D8.inc"
};

int bolt_exclamation_text_y DATA_SECTION(D_L00_0015F9DC) = {
#include "data_inc/l00/D_L00_0015F9DC.inc"
};

char bolt_exclamation_color_from[4] DATA_SECTION(D_L00_0015F9E0) =
#include "data_inc/l00/D_L00_0015F9E0.inc"
    ;

int bolt_exclamation_color_to DATA_SECTION(D_L00_0015F9E4) = {
#include "data_inc/l00/D_L00_0015F9E4.inc"
};

char bolt_exclamation_pulse_ticks[8] DATA_SECTION(D_L00_0015F9E8) =
#include "data_inc/l00/D_L00_0015F9E8.inc"
    ;

char bolt_exclamation_label_format[4] DATA_SECTION(D_L00_0015F9F0) =
#include "data_inc/l00/D_L00_0015F9F0.inc"
    ;

int weapon_hud_open_steps DATA_SECTION(D_L00_0015F9F4) = {
#include "data_inc/l00/D_L00_0015F9F4.inc"
};

int weapon_hud_text_fade_steps DATA_SECTION(D_L00_0015F9F8) = {
#include "data_inc/l00/D_L00_0015F9F8.inc"
};

char ammo_hud_frame_width_below_100[4] DATA_SECTION(D_L00_0015F9FC) =
#include "data_inc/l00/D_L00_0015F9FC.inc"
    ;

char ammo_hud_frame_width_at_least_100[4] DATA_SECTION(D_L00_0015FA00) =
#include "data_inc/l00/D_L00_0015FA00.inc"
    ;

int ammo_hud_nonzero_text_color_blend_start DATA_SECTION(D_L00_0015FA04) = {
#include "data_inc/l00/D_L00_0015FA04.inc"
};

int ammo_hud_nonzero_text_color_blend_end DATA_SECTION(D_L00_0015FA08) = {
#include "data_inc/l00/D_L00_0015FA08.inc"
};

int ammo_hud_zero_text_color_blend_start DATA_SECTION(D_L00_0015FA0C) = {
#include "data_inc/l00/D_L00_0015FA0C.inc"
};

int ammo_hud_zero_text_color_blend_end DATA_SECTION(D_L00_0015FA10) = {
#include "data_inc/l00/D_L00_0015FA10.inc"
};

int ammo_hud_text_right_x_offset DATA_SECTION(D_L00_0015FA14) = {
#include "data_inc/l00/D_L00_0015FA14.inc"
};

int ammo_hud_text_y_offset[] DATA_SECTION(D_L00_0015FA18) = {
#include "data_inc/l00/D_L00_0015FA18.inc"
};

int weapon_hud_suspended DATA_SECTION(D_L00_0015FA40) = {0};

int weapon_hud_item DATA_SECTION(D_L00_0015FA44) = {0};

int weapon_hud_handle[] DATA_SECTION(D_L00_0015FA48) = {
#include "data_inc/l00/D_L00_0015FA48.inc"
};

int l00_inactive_moby_array_start DATA_SECTION(D_L00_0015FB28) = {0};

int l00_inactive_loaded_moby_end DATA_SECTION(D_L00_0015FB2C) = {0};

int l00_inactive_moby_pool_last_slot DATA_SECTION(D_L00_0015FB30) = {0};

u32 l00_inactive_moby_pool_end[5] DATA_SECTION(D_L00_0015FB34) = {0};

int quick_select_slot_count DATA_SECTION(D_L00_0015FB48) = {0};

int quick_select_close_frame DATA_SECTION(D_L00_0015FB4C) = {0};

int quick_select_last_state DATA_SECTION(D_L00_0015FB50) = {0};

u32 quick_select_last_slot[5] DATA_SECTION(D_L00_0015FB54) = {0};

u16 health_hud_wobble DATA_SECTION(D_L00_0015FB68) = 0;

u16 D_L00_0015FB6A DATA_SECTION(D_L00_0015FB6A) = 0;

u16 D_L00_0015FB6C DATA_SECTION(D_L00_0015FB6C) = 0;

u16 D_L00_0015FB6E DATA_SECTION(D_L00_0015FB6E) = 0;

u32 bolt_hud_tick[2] DATA_SECTION(D_L00_0015FB70) = {0};

u32 hud_selector_slot_tables[] DATA_SECTION(D_L00_0015FB78) = {
#include "data_inc/l00/D_L00_0015FB78.inc"
};

u32 glow_quad_z_offset[] DATA_SECTION(D_L00_0015FBC0) = {
#include "data_inc/l00/D_L00_0015FBC0.inc"
};

int level_circle_zone_count[12] DATA_SECTION(D_L00_0015FC10) = {0};

u32 level_circle_zones[16] DATA_SECTION(D_L00_0015FC40) = {0};

char *level_circle_zone_grid DATA_SECTION(D_L00_0015FC80) = 0;

u32 env_zone_count[15] DATA_SECTION(D_L00_0015FC84) = {0};

u16 ship_texture[] DATA_SECTION(D_L00_0015FCC0) = {
#include "data_inc/l00/D_L00_0015FCC0.inc"
};

u16 first_record_fields DATA_SECTION(D_L00_0015FCCA) = 0;

u16 D_L00_0015FCCC DATA_SECTION(D_L00_0015FCCC) = 0;

u16 D_L00_0015FCCE DATA_SECTION(D_L00_0015FCCE) = 0;

u16 ship_part_texture[] DATA_SECTION(D_L00_0015FCD0) = {
#include "data_inc/l00/D_L00_0015FCD0.inc"
};

u16 second_record_fields[3] DATA_SECTION(D_L00_0015FCDA) = {0};

u32 ship_texture_number[] DATA_SECTION(D_L00_0015FCE0) = {
#include "data_inc/l00/D_L00_0015FCE0.inc"
};

char mem_report_separator_msg[8] DATA_SECTION(D_L00_0015FD40) =
#include "data_inc/l00/D_L00_0015FD40.inc"
    ;

u32 mission_state[4] DATA_SECTION(D_L00_0015FD48) = {0};

int height_map_width DATA_SECTION(D_L00_0015FD58) = {0};

int height_map_rows DATA_SECTION(D_L00_0015FD5C) = {0};

u32 height_map_min_height DATA_SECTION(D_L00_0015FD60) = 0;

u32 height_map_max_height DATA_SECTION(D_L00_0015FD64) = 0;

s32 height_map_data[2] DATA_SECTION(D_L00_0015FD68) = {0};

char level_bss_unaligned_msg[8] DATA_SECTION(D_L00_0015FD70) =
#include "data_inc/l00/D_L00_0015FD70.inc"
    ;

char level_main_loop_profile_label[16] DATA_SECTION(D_L00_0015FD78) =
#include "data_inc/l00/D_L00_0015FD78.inc"
    ;

char D_L00_0015FD88[16] DATA_SECTION(D_L00_0015FD88) =
#include "data_inc/l00/D_L00_0015FD88.inc"
    ;

char D_L00_0015FD98[16] DATA_SECTION(D_L00_0015FD98) =
#include "data_inc/l00/D_L00_0015FD98.inc"
    ;

char D_L00_0015FDA8[16] DATA_SECTION(D_L00_0015FDA8) =
#include "data_inc/l00/D_L00_0015FDA8.inc"
    ;

char D_L00_0015FDB8[16] DATA_SECTION(D_L00_0015FDB8) =
#include "data_inc/l00/D_L00_0015FDB8.inc"
    ;

char D_L00_0015FDC8[16] DATA_SECTION(D_L00_0015FDC8) =
#include "data_inc/l00/D_L00_0015FDC8.inc"
    ;

char D_L00_0015FDD8[16] DATA_SECTION(D_L00_0015FDD8) =
#include "data_inc/l00/D_L00_0015FDD8.inc"
    ;

char D_L00_0015FDE8[16] DATA_SECTION(D_L00_0015FDE8) =
#include "data_inc/l00/D_L00_0015FDE8.inc"
    ;

char D_L00_0015FDF8[16] DATA_SECTION(D_L00_0015FDF8) =
#include "data_inc/l00/D_L00_0015FDF8.inc"
    ;

char D_L00_0015FE08[16] DATA_SECTION(D_L00_0015FE08) =
#include "data_inc/l00/D_L00_0015FE08.inc"
    ;

char D_L00_0015FE18[16] DATA_SECTION(D_L00_0015FE18) =
#include "data_inc/l00/D_L00_0015FE18.inc"
    ;

char D_L00_0015FE28[16] DATA_SECTION(D_L00_0015FE28) =
#include "data_inc/l00/D_L00_0015FE28.inc"
    ;

char D_L00_0015FE38[16] DATA_SECTION(D_L00_0015FE38) =
#include "data_inc/l00/D_L00_0015FE38.inc"
    ;

char D_L00_0015FE48[16] DATA_SECTION(D_L00_0015FE48) =
#include "data_inc/l00/D_L00_0015FE48.inc"
    ;

char D_L00_0015FE58[16] DATA_SECTION(D_L00_0015FE58) =
#include "data_inc/l00/D_L00_0015FE58.inc"
    ;

char D_L00_0015FE68[16] DATA_SECTION(D_L00_0015FE68) =
#include "data_inc/l00/D_L00_0015FE68.inc"
    ;

char D_L00_0015FE78[16] DATA_SECTION(D_L00_0015FE78) =
#include "data_inc/l00/D_L00_0015FE78.inc"
    ;

char D_L00_0015FE88[16] DATA_SECTION(D_L00_0015FE88) =
#include "data_inc/l00/D_L00_0015FE88.inc"
    ;

char D_L00_0015FE98[16] DATA_SECTION(D_L00_0015FE98) =
#include "data_inc/l00/D_L00_0015FE98.inc"
    ;

char D_L00_0015FEA8[16] DATA_SECTION(D_L00_0015FEA8) =
#include "data_inc/l00/D_L00_0015FEA8.inc"
    ;

s32 rotated_map_transform_enabled[2] DATA_SECTION(D_L00_0015FEB8) = {0};

u32 map_source_file_name[] DATA_SECTION(D_L00_0015FEC0) = {
#include "data_inc/l00/D_L00_0015FEC0.inc"
};

char D_L00_0015FF10[] DATA_SECTION(D_L00_0015FF10) =
#include "data_inc/l00/D_L00_0015FF10.inc"
    ;

char D_L00_0015FF18[16] DATA_SECTION(D_L00_0015FF18) =
#include "data_inc/l00/D_L00_0015FF18.inc"
    ;

char D_L00_0015FF28[16] DATA_SECTION(D_L00_0015FF28) =
#include "data_inc/l00/D_L00_0015FF28.inc"
    ;

char D_L00_0015FF38[16] DATA_SECTION(D_L00_0015FF38) =
#include "data_inc/l00/D_L00_0015FF38.inc"
    ;

char D_L00_0015FF48[16] DATA_SECTION(D_L00_0015FF48) =
#include "data_inc/l00/D_L00_0015FF48.inc"
    ;

char D_L00_0015FF58[16] DATA_SECTION(D_L00_0015FF58) =
#include "data_inc/l00/D_L00_0015FF58.inc"
    ;

char D_L00_0015FF68[16] DATA_SECTION(D_L00_0015FF68) =
#include "data_inc/l00/D_L00_0015FF68.inc"
    ;

char D_L00_0015FF78[16] DATA_SECTION(D_L00_0015FF78) =
#include "data_inc/l00/D_L00_0015FF78.inc"
    ;

char D_L00_0015FF88[16] DATA_SECTION(D_L00_0015FF88) =
#include "data_inc/l00/D_L00_0015FF88.inc"
    ;

char D_L00_0015FF98[16] DATA_SECTION(D_L00_0015FF98) =
#include "data_inc/l00/D_L00_0015FF98.inc"
    ;

char D_L00_0015FFA8[16] DATA_SECTION(D_L00_0015FFA8) =
#include "data_inc/l00/D_L00_0015FFA8.inc"
    ;

char D_L00_0015FFB8[16] DATA_SECTION(D_L00_0015FFB8) =
#include "data_inc/l00/D_L00_0015FFB8.inc"
    ;

char D_L00_0015FFC8[16] DATA_SECTION(D_L00_0015FFC8) =
#include "data_inc/l00/D_L00_0015FFC8.inc"
    ;

u32 D_L00_0015FFD8[] DATA_SECTION(D_L00_0015FFD8) = {
#include "data_inc/l00/D_L00_0015FFD8.inc"
};

u8 D_L00_00160000[] DATA_SECTION(D_L00_00160000) = {
#include "data_inc/l00/D_L00_00160000.inc"
};

u8 D_L00_00160005[] DATA_SECTION(D_L00_00160005) = {
#include "data_inc/l00/D_L00_00160005.inc"
};

u16 D_L00_0016000A[] DATA_SECTION(D_L00_0016000A) = {
#include "data_inc/l00/D_L00_0016000A.inc"
};

char D_L00_00160012[4] DATA_SECTION(D_L00_00160012) =
#include "data_inc/l00/D_L00_00160012.inc"
    ;

u16 D_L00_00160016 DATA_SECTION(D_L00_00160016) = 0;

u8 D_L00_00160018[] DATA_SECTION(D_L00_00160018) = {
#include "data_inc/l00/D_L00_00160018.inc"
};

u8 D_L00_00160031[] DATA_SECTION(D_L00_00160031) = {
#include "data_inc/l00/D_L00_00160031.inc"
};

u8 D_L00_00160038 DATA_SECTION(D_L00_00160038) =
#include "data_inc/l00/D_L00_00160038.inc"
    ;

u8 D_L00_00160039[] DATA_SECTION(D_L00_00160039) = {
#include "data_inc/l00/D_L00_00160039.inc"
};

u32 D_L00_00160040[] DATA_SECTION(D_L00_00160040) = {
#include "data_inc/l00/D_L00_00160040.inc"
};

int free_moby_slot_count DATA_SECTION(D_L00_0016007C) = {0};

s32 moby_class_count[2] DATA_SECTION(D_L00_00160080) = {0};

s32 moby_texture_count[4] DATA_SECTION(D_L00_00160088) = {0};

u32 moby_array_start DATA_SECTION(D_L00_00160098) = 0;

s32 level_mobys_end DATA_SECTION(D_L00_0016009C) = {0};

int moby_array_last DATA_SECTION(D_L00_001600A0) = {0};

Moby *updated_mobys DATA_SECTION(D_L00_001600A4) = 0;

int level_moby_memory_end[2] DATA_SECTION(D_L00_001600A8) = {0};

int moby_draw_distance DATA_SECTION(D_L00_001600B0) = {0};

u32 moby_group_count[4] DATA_SECTION(D_L00_001600B4) = {0};

s32 saved_sound_bank_handle DATA_SECTION(D_L00_001600C4) = {0};

s32 swap_class_row_count DATA_SECTION(D_L00_001600C8) = {0};

int loaded_swap_moby_class_set DATA_SECTION(D_L00_001600CC) = {0};

s32 swap_moby_class_block_field_8 DATA_SECTION(D_L00_001600D0) = {0};

u32 environment_sample_count[11] DATA_SECTION(D_L00_001600D4) = {0};

u32 environment_samples[16] DATA_SECTION(D_L00_00160100) = {0};

short blaster_damage_by_weight_lvl[] DATA_SECTION(D_L00_00160140) = {
#include "data_inc/l00/D_L00_00160140.inc"
};

char bolt_drop_scale_five_message[16] DATA_SECTION(D_L00_00160160) =
#include "data_inc/l00/D_L00_00160160.inc"
    ;

char bolt_drop_integer_scale_format[16] DATA_SECTION(D_L00_00160170) =
#include "data_inc/l00/D_L00_00160170.inc"
    ;

u32 bolt_drop_float_scale_format[] DATA_SECTION(D_L00_00160180) = {
#include "data_inc/l00/D_L00_00160180.inc"
};

u32 level_clip_volumes DATA_SECTION(D_L00_001601A4) = 0;

int level_clip_volume_count DATA_SECTION(D_L00_001601A8) = {0};

LevelCuboid *level_cuboids DATA_SECTION(D_L00_001601AC) = 0;

int level_cuboid_count DATA_SECTION(D_L00_001601B0) = {0};

int level_spheres DATA_SECTION(D_L00_001601B4) = {0};

int level_sphere_count DATA_SECTION(D_L00_001601B8) = {0};

LevelCuboid *level_cylinders DATA_SECTION(D_L00_001601BC) = 0;

int level_cylinder_count DATA_SECTION(D_L00_001601C0) = {0};

int level_path_count DATA_SECTION(D_L00_001601C4) = {0};

char *level_path_data DATA_SECTION(D_L00_001601C8) = 0;

unsigned short *moby_group_entry_cursor DATA_SECTION(D_L00_001601CC) = 0;

short moby_group_iter_index[2] DATA_SECTION(D_L00_001601D0) = {0};

u32 moby_group_iter_moby[] DATA_SECTION(D_L00_001601D4) = {
#include "data_inc/l00/D_L00_001601D4.inc"
};

char dialog_text_hud_item[8] DATA_SECTION(D_L00_001601F0) =
#include "data_inc/l00/D_L00_001601F0.inc"
    ;

char D_L00_001601F8[8] DATA_SECTION(D_L00_001601F8) =
#include "data_inc/l00/D_L00_001601F8.inc"
    ;

u32 D_L00_00160200[] DATA_SECTION(D_L00_00160200) = {
#include "data_inc/l00/D_L00_00160200.inc"
};

void *particle_pool DATA_SECTION(D_L00_0016022C) = 0;

int particle_pool_field_4 DATA_SECTION(D_L00_00160230) = {0};

int particle_pool_field_8 DATA_SECTION(D_L00_00160234) = {0};

int level_particle_count DATA_SECTION(D_L00_00160238) = {0};

u32 level_particle_clip_dist[] DATA_SECTION(D_L00_0016023C) = {
#include "data_inc/l00/D_L00_0016023C.inc"
};

int rotating_gray_particle_fade_ticks DATA_SECTION(D_L00_00160264) = {
#include "data_inc/l00/D_L00_00160264.inc"
};

int flame_particle_start_color_from DATA_SECTION(D_L00_00160268) = {
#include "data_inc/l00/D_L00_00160268.inc"
};

int flame_particle_start_color_to DATA_SECTION(D_L00_0016026C) = {
#include "data_inc/l00/D_L00_0016026C.inc"
};

int flame_particle_end_color_from DATA_SECTION(D_L00_00160270) = {
#include "data_inc/l00/D_L00_00160270.inc"
};

int flame_particle_end_color_to DATA_SECTION(D_L00_00160274) = {
#include "data_inc/l00/D_L00_00160274.inc"
};

float flame_particle_start_size DATA_SECTION(D_L00_00160278) =
#include "data_inc/l00/D_L00_00160278.inc"
    ;

float flame_particle_end_size DATA_SECTION(D_L00_0016027C) =
#include "data_inc/l00/D_L00_0016027C.inc"
    ;

int flame_particle_life_min DATA_SECTION(D_L00_00160280) = {
#include "data_inc/l00/D_L00_00160280.inc"
};

int flame_particle_life_max DATA_SECTION(D_L00_00160284) = {
#include "data_inc/l00/D_L00_00160284.inc"
};

int flame_particle_alt_start_color_from DATA_SECTION(D_L00_00160288) = {
#include "data_inc/l00/D_L00_00160288.inc"
};

int flame_particle_alt_start_color_to DATA_SECTION(D_L00_0016028C) = {
#include "data_inc/l00/D_L00_0016028C.inc"
};

int flame_particle_alt_end_color_from DATA_SECTION(D_L00_00160290) = {
#include "data_inc/l00/D_L00_00160290.inc"
};

int flame_particle_alt_end_color_to DATA_SECTION(D_L00_00160294) = {
#include "data_inc/l00/D_L00_00160294.inc"
};

float flame_particle_alt_start_size DATA_SECTION(D_L00_00160298) =
#include "data_inc/l00/D_L00_00160298.inc"
    ;

float flame_particle_alt_end_size DATA_SECTION(D_L00_0016029C) =
#include "data_inc/l00/D_L00_0016029C.inc"
    ;

int flame_particle_alt_life_min DATA_SECTION(D_L00_001602A0) = {
#include "data_inc/l00/D_L00_001602A0.inc"
};

char flame_particle_alt_life_max[4] DATA_SECTION(D_L00_001602A4) =
#include "data_inc/l00/D_L00_001602A4.inc"
    ;

float flame_particle_speed_decay DATA_SECTION(D_L00_001602A8) =
#include "data_inc/l00/D_L00_001602A8.inc"
    ;

u32 flame_particle_rise_speed[] DATA_SECTION(D_L00_001602AC) = {
#include "data_inc/l00/D_L00_001602AC.inc"
};

float pulled_streak_head_pull DATA_SECTION(D_L00_001602B4) =
#include "data_inc/l00/D_L00_001602B4.inc"
    ;

char pulled_streak_tail_pull[8] DATA_SECTION(D_L00_001602B8) =
#include "data_inc/l00/D_L00_001602B8.inc"
    ;

float animated_on_moby_particle_size DATA_SECTION(D_L00_001602C0) =
#include "data_inc/l00/D_L00_001602C0.inc"
    ;

int animated_on_moby_particle_color DATA_SECTION(D_L00_001602C4) = {
#include "data_inc/l00/D_L00_001602C4.inc"
};

float animated_on_moby_particle_camera_offset DATA_SECTION(D_L00_001602C8) = 0;

u32 animated_on_moby_particle_spin_step DATA_SECTION(D_L00_001602CC) =
#include "data_inc/l00/D_L00_001602CC.inc"
    ;

u32 chip_particle_growth[] DATA_SECTION(D_L00_001602D0) = {
#include "data_inc/l00/D_L00_001602D0.inc"
};

u32 ember_bounce_chance[] DATA_SECTION(D_L00_001602E8) = {
#include "data_inc/l00/D_L00_001602E8.inc"
};

u32 timed_fading_particle_alpha_step[] DATA_SECTION(D_L00_00160300) = {
#include "data_inc/l00/D_L00_00160300.inc"
};

float glow_around_moby_circling_step DATA_SECTION(D_L00_0016030C) =
#include "data_inc/l00/D_L00_0016030C.inc"
    ;

u32 particle_drift[2] DATA_SECTION(D_L00_00160310) = {0};

u32 particle_clearance[2] DATA_SECTION(D_L00_00160318) = {0};

u32 particle_min_ground[4] DATA_SECTION(D_L00_00160320) = {0};

int pause_menu_panel_bg_color[] DATA_SECTION(D_L00_00160330) = {
#include "data_inc/l00/D_L00_00160330.inc"
};

float pause_menu_light_direction[] DATA_SECTION(D_L00_00160340) = {
#include "data_inc/l00/D_L00_00160340.inc"
};

float pause_menu_light_color[] DATA_SECTION(D_L00_00160350) = {
#include "data_inc/l00/D_L00_00160350.inc"
};

int *selection_values[] DATA_SECTION(D_L00_00160360) = {
#include "data_inc/l00/D_L00_00160360.inc"
};

int D_L00_00160368[2] DATA_SECTION(D_L00_00160368) = {0};

MenuTextItem D_L00_00160370 DATA_SECTION(D_L00_00160370) = {0};
DATA_ALIGNMENT(D_L00_00160370, u32);

MenuTextItem D_L00_00160380 DATA_SECTION(D_L00_00160380) = {0};
DATA_ALIGNMENT(D_L00_00160380, u32);

int misc_animation_stash_tag[] DATA_SECTION(D_L00_00160390) = {
#include "data_inc/l00/D_L00_00160390.inc"
};

int unlock_code_input_count[] DATA_SECTION(D_L00_001604B8) = {
#include "data_inc/l00/D_L00_001604B8.inc"
};

int D_L00_001604CC DATA_SECTION(D_L00_001604CC) = {0};

int level_preview_animation_request_count[] DATA_SECTION(D_L00_001604D0) = {
#include "data_inc/l00/D_L00_001604D0.inc"
};

char D_L00_00160540[16] DATA_SECTION(D_L00_00160540) =
#include "data_inc/l00/D_L00_00160540.inc"
    ;

int level_shrub_count DATA_SECTION(D_L00_00160550) = {0};

ShrubInstance *level_shrub_instances DATA_SECTION(D_L00_00160554) = 0;

ShrubInstance *shrub_instances_end DATA_SECTION(D_L00_00160558) = 0;

ShrubMatrix *shrub_matrices DATA_SECTION(D_L00_0016055C) = 0;

unsigned char *shrub_vertex_colors DATA_SECTION(D_L00_00160560) = 0;

float shrub_draw_distance[2] DATA_SECTION(D_L00_00160564) = {0};

u32 shrub_texture_ref_count[5] DATA_SECTION(D_L00_0016056C) = {0};

u32 sky_shell_rotation_phase_step[] DATA_SECTION(D_L00_00160580) = {
#include "data_inc/l00/D_L00_00160580.inc"
};

short sky_type2_base_colors[] DATA_SECTION(D_L00_001605B0) = {
#include "data_inc/l00/D_L00_001605B0.inc"
};

short sky_star_colors[] DATA_SECTION(D_L00_001605C0) = {
#include "data_inc/l00/D_L00_001605C0.inc"
};

s32 sky_data DATA_SECTION(D_L00_001605DC) = {0};

u32 sky_shell_origin[8] DATA_SECTION(D_L00_001605E0) = {0};

int ship_level_entry_active[2] DATA_SECTION(D_L00_00160600) = {0};

int ship_class_ids[] DATA_SECTION(D_L00_00160608) = {
#include "data_inc/l00/D_L00_00160608.inc"
};

int ship_part_class_ids[] DATA_SECTION(D_L00_00160618) = {
#include "data_inc/l00/D_L00_00160618.inc"
};

int ship_loaded_flag_624 DATA_SECTION(D_L00_00160624) = {
#include "data_inc/l00/D_L00_00160624.inc"
};

int ship_loaded_flag_628 DATA_SECTION(D_L00_00160628) = {
#include "data_inc/l00/D_L00_00160628.inc"
};

int ship_loaded_flag_62c DATA_SECTION(D_L00_0016062C) = {0};

short ship_exit_scene_frames[] DATA_SECTION(D_L00_00160630) = {
#include "data_inc/l00/D_L00_00160630.inc"
};

int ship_flame_counts[] DATA_SECTION(D_L00_00160640) = {
#include "data_inc/l00/D_L00_00160640.inc"
};

float devastator_default_surface_motion[] DATA_SECTION(D_L00_00160720) = {
#include "data_inc/l00/D_L00_00160720.inc"
};

float devastator_default_normal[] DATA_SECTION(D_L00_00160740) = {
#include "data_inc/l00/D_L00_00160740.inc"
};

char D_L00_00160750[16] DATA_SECTION(D_L00_00160750) =
#include "data_inc/l00/D_L00_00160750.inc"
    ;

char D_L00_00160760[16] DATA_SECTION(D_L00_00160760) =
#include "data_inc/l00/D_L00_00160760.inc"
    ;

char D_L00_00160770[16] DATA_SECTION(D_L00_00160770) =
#include "data_inc/l00/D_L00_00160770.inc"
    ;

char D_L00_00160780[16] DATA_SECTION(D_L00_00160780) =
#include "data_inc/l00/D_L00_00160780.inc"
    ;

char D_L00_00160790[] DATA_SECTION(D_L00_00160790) =
#include "data_inc/l00/D_L00_00160790.inc"
    ;

char D_L00_001607A0[16] DATA_SECTION(D_L00_001607A0) =
#include "data_inc/l00/D_L00_001607A0.inc"
    ;

char D_L00_001607B0[16] DATA_SECTION(D_L00_001607B0) =
#include "data_inc/l00/D_L00_001607B0.inc"
    ;

char D_L00_001607C0[16] DATA_SECTION(D_L00_001607C0) =
#include "data_inc/l00/D_L00_001607C0.inc"
    ;

char D_L00_001607D0[16] DATA_SECTION(D_L00_001607D0) =
#include "data_inc/l00/D_L00_001607D0.inc"
    ;

u32 D_L00_001607E0[] DATA_SECTION(D_L00_001607E0) = {
#include "data_inc/l00/D_L00_001607E0.inc"
};

int bomb_hit_skip_update_fn[] DATA_SECTION(D_L00_00160830) = {
#include "data_inc/l00/D_L00_00160830.inc"
};

int shrub_color_buffer_descriptor[] DATA_SECTION(D_L00_00160C30) = {
#include "data_inc/l00/D_L00_00160C30.inc"
};

char D_L00_00160CC8[8] DATA_SECTION(D_L00_00160CC8) =
#include "data_inc/l00/D_L00_00160CC8.inc"
    ;

char D_L00_00160CD0[8] DATA_SECTION(D_L00_00160CD0) =
#include "data_inc/l00/D_L00_00160CD0.inc"
    ;

char *debug_menu_toggle_value_texts[] DATA_SECTION(D_L00_00160CD8) = {
#include "data_inc/l00/D_L00_00160CD8.inc"
};

char D_L00_00160CE0[8] DATA_SECTION(D_L00_00160CE0) =
#include "data_inc/l00/D_L00_00160CE0.inc"
    ;

char D_L00_00160CE8[8] DATA_SECTION(D_L00_00160CE8) =
#include "data_inc/l00/D_L00_00160CE8.inc"
    ;

char D_L00_00160CF0[] DATA_SECTION(D_L00_00160CF0) =
#include "data_inc/l00/D_L00_00160CF0.inc"
    ;

char D_L00_00160CF8[8] DATA_SECTION(D_L00_00160CF8) =
#include "data_inc/l00/D_L00_00160CF8.inc"
    ;

char *debug_menu_control_mode_texts[] DATA_SECTION(D_L00_00160D00) = {
#include "data_inc/l00/D_L00_00160D00.inc"
};

char D_L00_00160D10[8] DATA_SECTION(D_L00_00160D10) =
#include "data_inc/l00/D_L00_00160D10.inc"
    ;

char D_L00_00160D18[8] DATA_SECTION(D_L00_00160D18) =
#include "data_inc/l00/D_L00_00160D18.inc"
    ;

char D_L00_00160D20[8] DATA_SECTION(D_L00_00160D20) =
#include "data_inc/l00/D_L00_00160D20.inc"
    ;

char D_L00_00160D28[8] DATA_SECTION(D_L00_00160D28) =
#include "data_inc/l00/D_L00_00160D28.inc"
    ;

char D_L00_00160D30[8] DATA_SECTION(D_L00_00160D30) =
#include "data_inc/l00/D_L00_00160D30.inc"
    ;

char D_L00_00160D38[8] DATA_SECTION(D_L00_00160D38) =
#include "data_inc/l00/D_L00_00160D38.inc"
    ;

char D_L00_00160D40[] DATA_SECTION(D_L00_00160D40) =
#include "data_inc/l00/D_L00_00160D40.inc"
    ;

u32 D_L00_00160D48[] DATA_SECTION(D_L00_00160D48) = {
#include "data_inc/l00/D_L00_00160D48.inc"
};

char D_L00_00160D60[8] DATA_SECTION(D_L00_00160D60) =
#include "data_inc/l00/D_L00_00160D60.inc"
    ;

char *debug_menu_draw_distance_override_texts[] DATA_SECTION(D_L00_00160D68) = {
#include "data_inc/l00/D_L00_00160D68.inc"
};

char D_L00_00160D70[8] DATA_SECTION(D_L00_00160D70) =
#include "data_inc/l00/D_L00_00160D70.inc"
    ;

char D_L00_00160D78[8] DATA_SECTION(D_L00_00160D78) =
#include "data_inc/l00/D_L00_00160D78.inc"
    ;

char *debug_menu_collision_mode_texts[] DATA_SECTION(D_L00_00160D80) = {
#include "data_inc/l00/D_L00_00160D80.inc"
};

char D_L00_00160D90[8] DATA_SECTION(D_L00_00160D90) =
#include "data_inc/l00/D_L00_00160D90.inc"
    ;

char D_L00_00160D98[8] DATA_SECTION(D_L00_00160D98) =
#include "data_inc/l00/D_L00_00160D98.inc"
    ;

char *debug_menu_television_mode_texts[] DATA_SECTION(D_L00_00160DA0) = {
#include "data_inc/l00/D_L00_00160DA0.inc"
};

char D_L00_00160DA8[8] DATA_SECTION(D_L00_00160DA8) =
#include "data_inc/l00/D_L00_00160DA8.inc"
    ;

char *debug_menu_screen_mode_texts[] DATA_SECTION(D_L00_00160DB0) = {
#include "data_inc/l00/D_L00_00160DB0.inc"
};

char D_L00_00160DB8[8] DATA_SECTION(D_L00_00160DB8) =
#include "data_inc/l00/D_L00_00160DB8.inc"
    ;

char D_L00_00160DC0[8] DATA_SECTION(D_L00_00160DC0) =
#include "data_inc/l00/D_L00_00160DC0.inc"
    ;

char *debug_menu_occlusion_mode_texts[] DATA_SECTION(D_L00_00160DC8) = {
#include "data_inc/l00/D_L00_00160DC8.inc"
};

u32 D_L00_00160DD8[2] DATA_SECTION(D_L00_00160DD8) = {0};

char D_L00_00160DE0[8] DATA_SECTION(D_L00_00160DE0) =
#include "data_inc/l00/D_L00_00160DE0.inc"
    ;

u32 D_L00_00160DE8[] DATA_SECTION(D_L00_00160DE8) = {
#include "data_inc/l00/D_L00_00160DE8.inc"
};

char D_L00_00160E00[16] DATA_SECTION(D_L00_00160E00) =
#include "data_inc/l00/D_L00_00160E00.inc"
    ;

char D_L00_00160E10[16] DATA_SECTION(D_L00_00160E10) =
#include "data_inc/l00/D_L00_00160E10.inc"
    ;

char D_L00_00160E20[16] DATA_SECTION(D_L00_00160E20) =
#include "data_inc/l00/D_L00_00160E20.inc"
    ;

char D_L00_00160E30[16] DATA_SECTION(D_L00_00160E30) =
#include "data_inc/l00/D_L00_00160E30.inc"
    ;

char D_L00_00160E40[16] DATA_SECTION(D_L00_00160E40) =
#include "data_inc/l00/D_L00_00160E40.inc"
    ;

char D_L00_00160E50[16] DATA_SECTION(D_L00_00160E50) =
#include "data_inc/l00/D_L00_00160E50.inc"
    ;

char D_L00_00160E60[16] DATA_SECTION(D_L00_00160E60) =
#include "data_inc/l00/D_L00_00160E60.inc"
    ;

char D_L00_00160E70[16] DATA_SECTION(D_L00_00160E70) =
#include "data_inc/l00/D_L00_00160E70.inc"
    ;

char D_L00_00160E80[16] DATA_SECTION(D_L00_00160E80) =
#include "data_inc/l00/D_L00_00160E80.inc"
    ;

char D_L00_00160E90[16] DATA_SECTION(D_L00_00160E90) =
#include "data_inc/l00/D_L00_00160E90.inc"
    ;

char D_L00_00160EA0[16] DATA_SECTION(D_L00_00160EA0) =
#include "data_inc/l00/D_L00_00160EA0.inc"
    ;

char D_L00_00160EB0[16] DATA_SECTION(D_L00_00160EB0) =
#include "data_inc/l00/D_L00_00160EB0.inc"
    ;

char D_L00_00160EC0[16] DATA_SECTION(D_L00_00160EC0) =
#include "data_inc/l00/D_L00_00160EC0.inc"
    ;

char D_L00_00160ED0[16] DATA_SECTION(D_L00_00160ED0) =
#include "data_inc/l00/D_L00_00160ED0.inc"
    ;

char D_L00_00160EE0[16] DATA_SECTION(D_L00_00160EE0) =
#include "data_inc/l00/D_L00_00160EE0.inc"
    ;

char D_L00_00160EF0[16] DATA_SECTION(D_L00_00160EF0) =
#include "data_inc/l00/D_L00_00160EF0.inc"
    ;

char D_L00_00160F00[8] DATA_SECTION(D_L00_00160F00) =
#include "data_inc/l00/D_L00_00160F00.inc"
    ;

char D_L00_00160F08[] DATA_SECTION(D_L00_00160F08) =
#include "data_inc/l00/D_L00_00160F08.inc"
    ;

char D_L00_00160F18[] DATA_SECTION(D_L00_00160F18) =
#include "data_inc/l00/D_L00_00160F18.inc"
    ;

char D_L00_00160F20[16] DATA_SECTION(D_L00_00160F20) =
#include "data_inc/l00/D_L00_00160F20.inc"
    ;

char D_L00_00160F30[8] DATA_SECTION(D_L00_00160F30) =
#include "data_inc/l00/D_L00_00160F30.inc"
    ;

char D_L00_00160F38[8] DATA_SECTION(D_L00_00160F38) =
#include "data_inc/l00/D_L00_00160F38.inc"
    ;

char D_L00_00160F40[8] DATA_SECTION(D_L00_00160F40) =
#include "data_inc/l00/D_L00_00160F40.inc"
    ;

u32 D_L00_00160F48[] DATA_SECTION(D_L00_00160F48) = {
#include "data_inc/l00/D_L00_00160F48.inc"
};

char D_L00_00160F60[8] DATA_SECTION(D_L00_00160F60) =
#include "data_inc/l00/D_L00_00160F60.inc"
    ;

u32 D_L00_00160F68[] DATA_SECTION(D_L00_00160F68) = {
#include "data_inc/l00/D_L00_00160F68.inc"
};

u32 D_L00_00160F80[] DATA_SECTION(D_L00_00160F80) = {
#include "data_inc/l00/D_L00_00160F80.inc"
};

u32 D_L00_00160FA0[] DATA_SECTION(D_L00_00160FA0) = {
#include "data_inc/l00/D_L00_00160FA0.inc"
};

u32 D_L00_00160FC0[] DATA_SECTION(D_L00_00160FC0) = {
#include "data_inc/l00/D_L00_00160FC0.inc"
};

TfragRecord *tfrag_records DATA_SECTION(D_L00_0016100C) = 0;

int tfrag_count DATA_SECTION(D_L00_00161010) = {0};

u32 tfrag_texture_ref_count[11] DATA_SECTION(D_L00_00161014) = {0};

u32 level_tfrag_draw_distance[] DATA_SECTION(D_L00_00161040) = {
#include "data_inc/l00/D_L00_00161040.inc"
};

TieInstance *level_tie_instances DATA_SECTION(D_L00_00161080) = 0;

TieInstance *tie_instances_end DATA_SECTION(D_L00_00161084) = 0;

TieMatrix *level_tie_matrices DATA_SECTION(D_L00_00161088) = 0;

u32 tie_instance_count[2] DATA_SECTION(D_L00_0016108C) = {0};

u32 tie_texture_ref_count[3] DATA_SECTION(D_L00_00161094) = {0};

float level_tie_draw_distance[4] DATA_SECTION(D_L00_001610A0) = {0};

int controller_idle_frames_gp[2] DATA_SECTION(D_L00_001610B0) = {0};

char level_profile_mark_after_mobys[16] DATA_SECTION(D_L00_001610B8) =
#include "data_inc/l00/D_L00_001610B8.inc"
    ;

char level_profile_mark_after_hero[16] DATA_SECTION(D_L00_001610C8) =
#include "data_inc/l00/D_L00_001610C8.inc"
    ;

char level_profile_mark_after_parts[16] DATA_SECTION(D_L00_001610D8) =
#include "data_inc/l00/D_L00_001610D8.inc"
    ;

char level_profile_mark_after_camera[16] DATA_SECTION(D_L00_001610E8) =
#include "data_inc/l00/D_L00_001610E8.inc"
    ;

char level_profile_mark_after_sound[16] DATA_SECTION(D_L00_001610F8) =
#include "data_inc/l00/D_L00_001610F8.inc"
    ;

int queued_movie_request DATA_SECTION(D_L00_00161108) = {0};

int movie_request_size DATA_SECTION(D_L00_0016110C) = {0};

int movie_request_language DATA_SECTION(D_L00_00161110) = {0};

int movie_request_decoder_buffer DATA_SECTION(D_L00_00161114) = {0};

int movie_request_decoder_memory[2] DATA_SECTION(D_L00_00161118) = {0};

char vendor_camera_eye_local_offset[8] DATA_SECTION(D_L00_00161120) =
#include "data_inc/l00/D_L00_00161120.inc"
    ;

float vendor_camera_eye_local_offset_z[] DATA_SECTION(D_L00_00161128) = {
#include "data_inc/l00/D_L00_00161128.inc"
};

float vendor_close_hero_local_offset_gp[] DATA_SECTION(D_L00_00161130) = {
#include "data_inc/l00/D_L00_00161130.inc"
};

float shopkeeper_offset[] DATA_SECTION(D_L00_00161140) = {
#include "data_inc/l00/D_L00_00161140.inc"
};

float vendor_selected_item_local_offset_gp[] DATA_SECTION(D_L00_00161150) = {
#include "data_inc/l00/D_L00_00161150.inc"
};

float vendor_item_display_local_offset[] DATA_SECTION(D_L00_00161160) = {
#include "data_inc/l00/D_L00_00161160.inc"
};

float vendor_price_bolt_local_offset[] DATA_SECTION(D_L00_00161170) = {
#include "data_inc/l00/D_L00_00161170.inc"
};

float vendor_buy_bolt_local_offset[] DATA_SECTION(D_L00_00161180) = {
#include "data_inc/l00/D_L00_00161180.inc"
};

float vendor_light_local_direction[] DATA_SECTION(D_L00_00161190) = {
#include "data_inc/l00/D_L00_00161190.inc"
};

float vendor_light_color[] DATA_SECTION(D_L00_001611A0) = {
#include "data_inc/l00/D_L00_001611A0.inc"
};

float vendor_exit_cutscene_local_offset_gp[] DATA_SECTION(D_L00_001611B0) = {
#include "data_inc/l00/D_L00_001611B0.inc"
};

short vendor_exit_hero_local_offset_gp[] DATA_SECTION(D_L00_001611C0) = {
#include "data_inc/l00/D_L00_001611C0.inc"
};

char vendor_profile_mark_after_mobys[16] DATA_SECTION(D_L00_001611E8) =
#include "data_inc/l00/D_L00_001611E8.inc"
    ;

char vendor_profile_mark_after_hero[16] DATA_SECTION(D_L00_001611F8) =
#include "data_inc/l00/D_L00_001611F8.inc"
    ;

u32 vendor_profile_mark_after_parts[] DATA_SECTION(D_L00_00161208) = {
#include "data_inc/l00/D_L00_00161208.inc"
};

char vendor_purchase_decimal_format[8] DATA_SECTION(D_L00_00161220) =
#include "data_inc/l00/D_L00_00161220.inc"
    ;

char vendor_quantity_left_label[8] DATA_SECTION(D_L00_00161228) =
#include "data_inc/l00/D_L00_00161228.inc"
    ;

char vendor_quantity_right_label[8] DATA_SECTION(D_L00_00161230) =
#include "data_inc/l00/D_L00_00161230.inc"
    ;

u32 vendor_purchase_panel_joint_ids[] DATA_SECTION(D_L00_00161238) = {
#include "data_inc/l00/D_L00_00161238.inc"
};

float vendor_hologram_cone_uv_scroll DATA_SECTION(D_L00_00161244) = 0;

int shopkeeper_active DATA_SECTION(D_L00_00161248) = {0};

s32 shopkeeper_load_pending DATA_SECTION(D_L00_0016124C) = {0};

int vendor_auxiliary_reaction_started DATA_SECTION(D_L00_00161250) = {0};

u32 vendor_auxiliary_reaction_reset_flag[3] DATA_SECTION(D_L00_00161254) = {0};

s32 debug_text_flush_wait_flag[] DATA_SECTION(D_L00_00161260) = {
#include "data_inc/l00/D_L00_00161260.inc"
};

u32 dma_packet_cursor[2] DATA_SECTION(D_L00_00161280) = {0};

int lvl_vu_chain_buffer_size_base DATA_SECTION(D_L00_00161288) = {0};

u32 lvl_vu_chain_buffer_size[5] DATA_SECTION(D_L00_0016128C) = {0};

u32 walker_jump_distance_debug_format[] DATA_SECTION(D_L00_001612A0) = {
#include "data_inc/l00/D_L00_001612A0.inc"
};

int l00_pool_height_write_bank_index[] DATA_SECTION(D_L00_001612D8) = {
#include "data_inc/l00/D_L00_001612D8.inc"
};

int l00_pool_height_additive_read_bank_index[] DATA_SECTION(D_L00_001612E0) = {
#include "data_inc/l00/D_L00_001612E0.inc"
};

int level_pool_draw_tiles DATA_SECTION(D_L00_00161390) = {0};

int level_pool_draw_places DATA_SECTION(D_L00_00161394) = {0};

int level_pool_draw_count DATA_SECTION(D_L00_00161398) = {0};

u32 water_patches_field_c[] DATA_SECTION(D_L00_0016139C) = {
#include "data_inc/l00/D_L00_0016139C.inc"
};

char smoke_stagger_ticks_gp[4] DATA_SECTION(D_L00_00161430) =
#include "data_inc/l00/D_L00_00161430.inc"
    ;

char smoke_fade_in_ticks_gp[4] DATA_SECTION(D_L00_00161434) =
#include "data_inc/l00/D_L00_00161434.inc"
    ;

char smoke_fade_out_ticks_gp[4] DATA_SECTION(D_L00_00161438) =
#include "data_inc/l00/D_L00_00161438.inc"
    ;

float smoke_scroll_offset DATA_SECTION(D_L00_0016143C) = 0;

float smoke_scroll_speed_gp DATA_SECTION(D_L00_00161440) =
#include "data_inc/l00/D_L00_00161440.inc"
    ;

int smoke_particle_stagger_ticks DATA_SECTION(D_L00_00161444) = {0};

unsigned short smoke_fade_in_ticks[2] DATA_SECTION(D_L00_00161448) = {0};

float smoke_fade_in_ticks_inv DATA_SECTION(D_L00_0016144C) = 0;

int smoke_fade_out_ticks DATA_SECTION(D_L00_00161450) = {0};

float smoke_fade_out_ticks_inv DATA_SECTION(D_L00_00161454) = 0;

int smoke_particle_count DATA_SECTION(D_L00_00161458) = {0};

float vendor_sparkle_uv_scroll DATA_SECTION(D_L00_0016145C) = 0;

float vendor_glow_phase DATA_SECTION(D_L00_00161460) = 0;

float vendor_ring_a_angle DATA_SECTION(D_L00_00161464) = 0;

float vendor_ring_b_angle DATA_SECTION(D_L00_00161468) = 0;

float vendor_glow_pulse_phase DATA_SECTION(D_L00_0016146C) = 0;

float bolt_spin_angle_limit_degrees_gp DATA_SECTION(D_L00_00161470) =
#include "data_inc/l00/D_L00_00161470.inc"
    ;

u32 last_bolt_attraction_sound_frame_gp[] DATA_SECTION(D_L00_00161474) = {
#include "data_inc/l00/D_L00_00161474.inc"
};

float wrench_trail_uv_scale DATA_SECTION(D_L00_00161484) =
#include "data_inc/l00/D_L00_00161484.inc"
    ;

int wrench_trail_last_frame DATA_SECTION(D_L00_00161488) = {0};

float l00_missile_spawn_scale_multiplier DATA_SECTION(D_L00_0016148C) =
#include "data_inc/l00/D_L00_0016148C.inc"
    ;

u32 giant_clank_charged_blast_moby[] DATA_SECTION(D_L00_00161490) = {
#include "data_inc/l00/D_L00_00161490.inc"
};

int mine_force_burst DATA_SECTION(D_L00_001614A0) = {0};

float mine_bounce_ramp_duration[] DATA_SECTION(D_L00_001614A4) = {
#include "data_inc/l00/D_L00_001614A4.inc"
};

float impact_marker_euler DATA_SECTION(D_L00_001614B0) = 0;

float D_L00_001614B4 DATA_SECTION(D_L00_001614B4) = 0;

u32 D_L00_001614B8 DATA_SECTION(D_L00_001614B8) = 0;

u32 D_L00_001614BC DATA_SECTION(D_L00_001614BC) = 0;

float bomb_trail_spark_gravity DATA_SECTION(D_L00_001614C0) =
#include "data_inc/l00/D_L00_001614C0.inc"
    ;

float bomb_trail_spark_speed_scale DATA_SECTION(D_L00_001614C4) =
#include "data_inc/l00/D_L00_001614C4.inc"
    ;

float bomb_trail_spark_jitter DATA_SECTION(D_L00_001614C8) =
#include "data_inc/l00/D_L00_001614C8.inc"
    ;

int bomb_trail_spark_in_ticks DATA_SECTION(D_L00_001614CC) = {
#include "data_inc/l00/D_L00_001614CC.inc"
};

int bomb_trail_spark_mid_ticks DATA_SECTION(D_L00_001614D0) = {
#include "data_inc/l00/D_L00_001614D0.inc"
};

char bomb_trail_spark_out_ticks[4] DATA_SECTION(D_L00_001614D4) =
#include "data_inc/l00/D_L00_001614D4.inc"
    ;

float bomb_trail_spark_time_jitter DATA_SECTION(D_L00_001614D8) =
#include "data_inc/l00/D_L00_001614D8.inc"
    ;

float bomb_trail_spark_start_size_min DATA_SECTION(D_L00_001614DC) =
#include "data_inc/l00/D_L00_001614DC.inc"
    ;

float bomb_trail_spark_start_size_max DATA_SECTION(D_L00_001614E0) =
#include "data_inc/l00/D_L00_001614E0.inc"
    ;

float bomb_trail_spark_end_size_min DATA_SECTION(D_L00_001614E4) =
#include "data_inc/l00/D_L00_001614E4.inc"
    ;

float bomb_trail_spark_end_size_max DATA_SECTION(D_L00_001614E8) =
#include "data_inc/l00/D_L00_001614E8.inc"
    ;

int bomb_trail_spark_start_color_a DATA_SECTION(D_L00_001614EC) = {
#include "data_inc/l00/D_L00_001614EC.inc"
};

int bomb_trail_spark_start_color_b DATA_SECTION(D_L00_001614F0) = {
#include "data_inc/l00/D_L00_001614F0.inc"
};

int bomb_trail_spark_end_color_a DATA_SECTION(D_L00_001614F4) = {
#include "data_inc/l00/D_L00_001614F4.inc"
};

int bomb_trail_spark_end_color_b DATA_SECTION(D_L00_001614F8) = {
#include "data_inc/l00/D_L00_001614F8.inc"
};

int bomb_trail_spark_count DATA_SECTION(D_L00_001614FC) = {
#include "data_inc/l00/D_L00_001614FC.inc"
};

int bomb_trail_spark_texture[] DATA_SECTION(D_L00_00161500) = {
#include "data_inc/l00/D_L00_00161500.inc"
};

u32 debris_spark_colors[] DATA_SECTION(D_L00_00161508) = {
#include "data_inc/l00/D_L00_00161508.inc"
};

float crate_fragment_spin_min_degrees_gp DATA_SECTION(D_L00_00161518) = 0;

float crate_fragment_spin_max_degrees_gp[] DATA_SECTION(D_L00_0016151C) = {
#include "data_inc/l00/D_L00_0016151C.inc"
};

float crate_fragment_shrink_factor_gp DATA_SECTION(D_L00_00161540) =
#include "data_inc/l00/D_L00_00161540.inc"
    ;

int crate_fragment_fade_step_gp DATA_SECTION(D_L00_00161544) = {
#include "data_inc/l00/D_L00_00161544.inc"
};

int linked_moby_selection_delay_gp[2] DATA_SECTION(D_L00_00161548) = {0};

int linked_moby_hit_cooldown_gp[2] DATA_SECTION(D_L00_00161550) = {0};

u32 thruster_flame_alt_joint_ids[] DATA_SECTION(D_L00_00161558) = {
#include "data_inc/l00/D_L00_00161558.inc"
};

u32 thruster_flame_joint_ids[] DATA_SECTION(D_L00_00161560) = {
#include "data_inc/l00/D_L00_00161560.inc"
};

float visibomb_missile_pitch_range DATA_SECTION(D_L00_00161568) =
#include "data_inc/l00/D_L00_00161568.inc"
    ;

float visibomb_missile_default_speed_gp DATA_SECTION(D_L00_0016156C) =
#include "data_inc/l00/D_L00_0016156C.inc"
    ;

float visibomb_missile_boost_speed DATA_SECTION(D_L00_00161570) =
#include "data_inc/l00/D_L00_00161570.inc"
    ;

float visibomb_missile_speed_blend DATA_SECTION(D_L00_00161574) =
#include "data_inc/l00/D_L00_00161574.inc"
    ;

u32 visibomb_missile_speed_follow[] DATA_SECTION(D_L00_00161578) = {
#include "data_inc/l00/D_L00_00161578.inc"
};

char taunter_effect_spawn_interval_frames_gp[4] DATA_SECTION(D_L00_00161580) =
#include "data_inc/l00/D_L00_00161580.inc"
    ;

float taunter_effect_travel_distance_gp DATA_SECTION(D_L00_00161584) =
#include "data_inc/l00/D_L00_00161584.inc"
    ;

float taunter_effect_travel_speed_gp DATA_SECTION(D_L00_00161588) =
#include "data_inc/l00/D_L00_00161588.inc"
    ;

int taunter_effect_alpha DATA_SECTION(D_L00_0016158C) = {
#include "data_inc/l00/D_L00_0016158C.inc"
};

int taunter_effect_quad_rgb_gp DATA_SECTION(D_L00_00161590) = {
#include "data_inc/l00/D_L00_00161590.inc"
};

float taunter_effect_quad_initial_scale_gp DATA_SECTION(D_L00_00161594) =
#include "data_inc/l00/D_L00_00161594.inc"
    ;

float taunter_effect_quad_final_scale_gp DATA_SECTION(D_L00_00161598) =
#include "data_inc/l00/D_L00_00161598.inc"
    ;

s32 taunter_effect_reset_pending DATA_SECTION(D_L00_0016159C) = {0};

int taunter_effect_spawn_timer DATA_SECTION(D_L00_001615A0) = {0};

s32 taunter_effect_emission_disabled DATA_SECTION(D_L00_001615A4) = {0};

int taunter_effect_lifetime_frames DATA_SECTION(D_L00_001615A8) = {0};

float taunter_effect_inv_lifetime DATA_SECTION(D_L00_001615AC) = 0;

float taunter_effect_origin[4] DATA_SECTION(D_L00_001615B0) = {0};

float pyrocitor_light_color_start_x_gp[] DATA_SECTION(D_L00_001615C0) = {
#include "data_inc/l00/D_L00_001615C0.inc"
};

float pyrocitor_light_color_end_x_gp[] DATA_SECTION(D_L00_001615D0) = {
#include "data_inc/l00/D_L00_001615D0.inc"
};

float pyrocitor_glow_size DATA_SECTION(D_L00_001615E0) =
#include "data_inc/l00/D_L00_001615E0.inc"
    ;

float pyrocitor_flame_maximum_speed_gp DATA_SECTION(D_L00_001615E4) =
#include "data_inc/l00/D_L00_001615E4.inc"
    ;

int pyrocitor_flame_primary_particle_count_gp DATA_SECTION(D_L00_001615E8) = {
#include "data_inc/l00/D_L00_001615E8.inc"
};

int pyrocitor_flame_extra_particle_count_gp DATA_SECTION(D_L00_001615EC) = {
#include "data_inc/l00/D_L00_001615EC.inc"
};

float pyrocitor_flame_base_range_gp DATA_SECTION(D_L00_001615F0) =
#include "data_inc/l00/D_L00_001615F0.inc"
    ;

float pyrocitor_flame_full_length_random_range_gp DATA_SECTION(D_L00_001615F4) =
#include "data_inc/l00/D_L00_001615F4.inc"
    ;

float pyrocitor_flame_zero_length_random_range_gp DATA_SECTION(D_L00_001615F8) =
#include "data_inc/l00/D_L00_001615F8.inc"
    ;

int pyrocitor_spark_texture_gp DATA_SECTION(D_L00_001615FC) = {
#include "data_inc/l00/D_L00_001615FC.inc"
};

int pyrocitor_ammo_use_interval_frames_gp[] DATA_SECTION(D_L00_00161600) = {
#include "data_inc/l00/D_L00_00161600.inc"
};

float pyrocitor_spark_random_vector_magnitude_scale_gp DATA_SECTION(D_L00_00161608) =
#include "data_inc/l00/D_L00_00161608.inc"
    ;

float pyrocitor_spark_start_size DATA_SECTION(D_L00_0016160C) =
#include "data_inc/l00/D_L00_0016160C.inc"
    ;

float pyrocitor_spark_end_size DATA_SECTION(D_L00_00161610) =
#include "data_inc/l00/D_L00_00161610.inc"
    ;

int pyrocitor_spark_initial_color_start_gp DATA_SECTION(D_L00_00161614) = {
#include "data_inc/l00/D_L00_00161614.inc"
};

int pyrocitor_spark_initial_color_end_gp DATA_SECTION(D_L00_00161618) = {
#include "data_inc/l00/D_L00_00161618.inc"
};

int pyrocitor_spark_second_color_start_gp DATA_SECTION(D_L00_0016161C) = {
#include "data_inc/l00/D_L00_0016161C.inc"
};

int pyrocitor_spark_second_color_end_gp DATA_SECTION(D_L00_00161620) = {
#include "data_inc/l00/D_L00_00161620.inc"
};

char pyrocitor_spark_random_frame_count_min_gp[4] DATA_SECTION(D_L00_00161624) =
#include "data_inc/l00/D_L00_00161624.inc"
    ;

int pyrocitor_spark_random_frame_count_max_gp DATA_SECTION(D_L00_00161628) = {
#include "data_inc/l00/D_L00_00161628.inc"
};

u32 pyrocitor_spark_burst_count_gp[] DATA_SECTION(D_L00_0016162C) = {
#include "data_inc/l00/D_L00_0016162C.inc"
};

int tesla_beam_start_pending DATA_SECTION(D_L00_00161660) = {
#include "data_inc/l00/D_L00_00161660.inc"
};

float tesla_beam_length DATA_SECTION(D_L00_00161664) =
#include "data_inc/l00/D_L00_00161664.inc"
    ;

float tesla_target_max_hero_angle_diff DATA_SECTION(D_L00_00161668) =
#include "data_inc/l00/D_L00_00161668.inc"
    ;

float tesla_target_max_camera_angle_diff DATA_SECTION(D_L00_0016166C) =
#include "data_inc/l00/D_L00_0016166C.inc"
    ;

float tesla_beam_wave_phase_step DATA_SECTION(D_L00_00161670) =
#include "data_inc/l00/D_L00_00161670.inc"
    ;

float tesla_beam_wave_amplitude_start DATA_SECTION(D_L00_00161674) =
#include "data_inc/l00/D_L00_00161674.inc"
    ;

float tesla_beam_wave_amplitude_end DATA_SECTION(D_L00_00161678) =
#include "data_inc/l00/D_L00_00161678.inc"
    ;

u32 tesla_wave_phase DATA_SECTION(D_L00_0016167C) = 0;

float tesla_wave_speed DATA_SECTION(D_L00_00161680) =
#include "data_inc/l00/D_L00_00161680.inc"
    ;

u32 tesla_side_phase DATA_SECTION(D_L00_00161684) = 0;

float tesla_side_speed DATA_SECTION(D_L00_00161688) =
#include "data_inc/l00/D_L00_00161688.inc"
    ;

float tesla_beam_side_phase_step DATA_SECTION(D_L00_0016168C) =
#include "data_inc/l00/D_L00_0016168C.inc"
    ;

float tesla_beam_side_wave_amplitude DATA_SECTION(D_L00_00161690) =
#include "data_inc/l00/D_L00_00161690.inc"
    ;

float tesla_beam_side_offset_scale DATA_SECTION(D_L00_00161694) =
#include "data_inc/l00/D_L00_00161694.inc"
    ;

u32 tesla_side_size_phase DATA_SECTION(D_L00_00161698) = 0;

float tesla_side_size_speed DATA_SECTION(D_L00_0016169C) =
#include "data_inc/l00/D_L00_0016169C.inc"
    ;

float tesla_beam_side_amplitude_phase_step DATA_SECTION(D_L00_001616A0) =
#include "data_inc/l00/D_L00_001616A0.inc"
    ;

u32 tesla_outer_alpha[] DATA_SECTION(D_L00_001616A4) = {
#include "data_inc/l00/D_L00_001616A4.inc"
};

u32 tesla_inner_alpha[] DATA_SECTION(D_L00_001616AC) = {
#include "data_inc/l00/D_L00_001616AC.inc"
};

float tesla_beam_wave_jitter_min DATA_SECTION(D_L00_001616B4) = 0;

float tesla_beam_wave_jitter_max DATA_SECTION(D_L00_001616B8) =
#include "data_inc/l00/D_L00_001616B8.inc"
    ;

float tesla_scroll DATA_SECTION(D_L00_001616BC) = 0;

float tesla_scroll_speed DATA_SECTION(D_L00_001616C0) =
#include "data_inc/l00/D_L00_001616C0.inc"
    ;

int tesla_outer_color DATA_SECTION(D_L00_001616C4) = {
#include "data_inc/l00/D_L00_001616C4.inc"
};

int tesla_color DATA_SECTION(D_L00_001616C8) = {
#include "data_inc/l00/D_L00_001616C8.inc"
};

float tesla_outer_half_width DATA_SECTION(D_L00_001616CC) =
#include "data_inc/l00/D_L00_001616CC.inc"
    ;

float tesla_inner_half_width DATA_SECTION(D_L00_001616D0) =
#include "data_inc/l00/D_L00_001616D0.inc"
    ;

int tesla_side_outer_alpha DATA_SECTION(D_L00_001616D4) = {
#include "data_inc/l00/D_L00_001616D4.inc"
};

char tesla_side_inner_alpha[4] DATA_SECTION(D_L00_001616D8) =
#include "data_inc/l00/D_L00_001616D8.inc"
    ;

float tesla_side_outer_half_width DATA_SECTION(D_L00_001616DC) =
#include "data_inc/l00/D_L00_001616DC.inc"
    ;

u32 tesla_side_inner_half_width[] DATA_SECTION(D_L00_001616E0) = {
#include "data_inc/l00/D_L00_001616E0.inc"
};

char tesla_beam_initial_frame_count_gp[4] DATA_SECTION(D_L00_001616F4) =
#include "data_inc/l00/D_L00_001616F4.inc"
    ;

float tesla_spark_speed DATA_SECTION(D_L00_001616F8) =
#include "data_inc/l00/D_L00_001616F8.inc"
    ;

float tesla_target_angle_score_weight DATA_SECTION(D_L00_001616FC) =
#include "data_inc/l00/D_L00_001616FC.inc"
    ;

float tesla_inner_overlap DATA_SECTION(D_L00_00161700) =
#include "data_inc/l00/D_L00_00161700.inc"
    ;

float tesla_side_inner_overlap DATA_SECTION(D_L00_00161704) =
#include "data_inc/l00/D_L00_00161704.inc"
    ;

int tesla_outer_texture DATA_SECTION(D_L00_00161708) = {
#include "data_inc/l00/D_L00_00161708.inc"
};

int tesla_inner_texture DATA_SECTION(D_L00_0016170C) = {
#include "data_inc/l00/D_L00_0016170C.inc"
};

int tesla_glow_color[] DATA_SECTION(D_L00_00161710) = {
#include "data_inc/l00/D_L00_00161710.inc"
};

float tesla_glow_outer_size DATA_SECTION(D_L00_00161718) =
#include "data_inc/l00/D_L00_00161718.inc"
    ;

char tesla_glow_inner_size[12] DATA_SECTION(D_L00_0016171C) =
#include "data_inc/l00/D_L00_0016171C.inc"
    ;

u16 tesla_arc_timers[3] DATA_SECTION(D_L00_00161728) = {0};

u16 D_L00_0016172E DATA_SECTION(D_L00_0016172E) = 0;

u16 tesla_arc_alpha_0 DATA_SECTION(D_L00_00161730) = 0;

u16 tesla_arc_alpha_1 DATA_SECTION(D_L00_00161732) = 0;

u16 tesla_arc_alpha_2 DATA_SECTION(D_L00_00161734) = 0;

u16 tesla_arc_alpha_3 DATA_SECTION(D_L00_00161736) = 0;

u16 tesla_arc_lifetimes DATA_SECTION(D_L00_00161738) = 0;

u16 tesla_arc_lifetimes_1 DATA_SECTION(D_L00_0016173A) = 0;

u16 tesla_arc_lifetimes_2 DATA_SECTION(D_L00_0016173C) = 0;

u16 tesla_arc_lifetimes_3 DATA_SECTION(D_L00_0016173E) = 0;

u16 tesla_arc_bright_times DATA_SECTION(D_L00_00161740) = 0;

u16 tesla_arc_bright_times_1 DATA_SECTION(D_L00_00161742) = 0;

u16 tesla_arc_bright_times_2 DATA_SECTION(D_L00_00161744) = 0;

u16 tesla_arc_bright_times_3 DATA_SECTION(D_L00_00161746) = 0;

int tesla_beam_scaled_initial_frame_count DATA_SECTION(D_L00_00161748) = {0};

int tesla_beam_reset_word DATA_SECTION(D_L00_0016174C) = {0};

char walloper_arc_outer_color[] DATA_SECTION(D_L00_00161750) =
#include "data_inc/l00/D_L00_00161750.inc"
    ;

u32 walloper_arc_inner_color[] DATA_SECTION(D_L00_00161754) = {
#include "data_inc/l00/D_L00_00161754.inc"
};

float walloper_arc_outer_half_width DATA_SECTION(D_L00_00161760) =
#include "data_inc/l00/D_L00_00161760.inc"
    ;

u32 walloper_arc_inner_half_width[] DATA_SECTION(D_L00_00161764) = {
#include "data_inc/l00/D_L00_00161764.inc"
};

float walloper_arc_step DATA_SECTION(D_L00_00161774) =
#include "data_inc/l00/D_L00_00161774.inc"
    ;

int walloper_fade_in_time DATA_SECTION(D_L00_00161778) = {
#include "data_inc/l00/D_L00_00161778.inc"
};

int walloper_fade_out_time DATA_SECTION(D_L00_0016177C) = {
#include "data_inc/l00/D_L00_0016177C.inc"
};

int walloper_arc_outer_texture DATA_SECTION(D_L00_00161780) = {
#include "data_inc/l00/D_L00_00161780.inc"
};

int walloper_arc_inner_texture DATA_SECTION(D_L00_00161784) = {
#include "data_inc/l00/D_L00_00161784.inc"
};

float walloper_glow_size DATA_SECTION(D_L00_00161788) =
#include "data_inc/l00/D_L00_00161788.inc"
    ;

float walloper_glow_offset DATA_SECTION(D_L00_0016178C) =
#include "data_inc/l00/D_L00_0016178C.inc"
    ;

int walloper_glow_color DATA_SECTION(D_L00_00161790) = {
#include "data_inc/l00/D_L00_00161790.inc"
};

int walloper_glow_flash_color DATA_SECTION(D_L00_00161794) = {
#include "data_inc/l00/D_L00_00161794.inc"
};

int walloper_glow_texture DATA_SECTION(D_L00_00161798) = {
#include "data_inc/l00/D_L00_00161798.inc"
};

int walloper_fade_in_timer DATA_SECTION(D_L00_0016179C) = {0};

int walloper_fade_out_timer DATA_SECTION(D_L00_001617A0) = {0};

float walloper_brightness DATA_SECTION(D_L00_001617A4) = 0;

float morphoray_aim_angle DATA_SECTION(D_L00_001617A8) =
#include "data_inc/l00/D_L00_001617A8.inc"
    ;

float morphoray_range DATA_SECTION(D_L00_001617AC) =
#include "data_inc/l00/D_L00_001617AC.inc"
    ;

float morphoray_drain_rate[] DATA_SECTION(D_L00_001617B0) = {
#include "data_inc/l00/D_L00_001617B0.inc"
};

int morphoray_meter DATA_SECTION(D_L00_001617BC) = {0};

float morphoray_segment_ratio DATA_SECTION(D_L00_001617C0) =
#include "data_inc/l00/D_L00_001617C0.inc"
    ;

int morphoray_straight_segments DATA_SECTION(D_L00_001617C4) = {
#include "data_inc/l00/D_L00_001617C4.inc"
};

float morphoray_rail_turn_speed DATA_SECTION(D_L00_001617C8) =
#include "data_inc/l00/D_L00_001617C8.inc"
    ;

float morphoray_rail_angle_step[] DATA_SECTION(D_L00_001617CC) = {
#include "data_inc/l00/D_L00_001617CC.inc"
};

float morphoray_ring_angle_step DATA_SECTION(D_L00_001617D4) =
#include "data_inc/l00/D_L00_001617D4.inc"
    ;

float morphoray_ring_start_radius DATA_SECTION(D_L00_001617D8) =
#include "data_inc/l00/D_L00_001617D8.inc"
    ;

float morphoray_ring_end_radius DATA_SECTION(D_L00_001617DC) =
#include "data_inc/l00/D_L00_001617DC.inc"
    ;

float morphoray_ring_u_step DATA_SECTION(D_L00_001617E0) =
#include "data_inc/l00/D_L00_001617E0.inc"
    ;

float morphoray_ring_v_step DATA_SECTION(D_L00_001617E4) =
#include "data_inc/l00/D_L00_001617E4.inc"
    ;

short morphoray_ring_u_scroll[2] DATA_SECTION(D_L00_001617E8) = {0};

float morphoray_ring_u_speed DATA_SECTION(D_L00_001617EC) =
#include "data_inc/l00/D_L00_001617EC.inc"
    ;

short morphoray_ring_v_scroll_a[2] DATA_SECTION(D_L00_001617F0) = {0};

u32 morphoray_ring_v_scroll_b DATA_SECTION(D_L00_001617F4) = 0;

float morphoray_ring_v_speed DATA_SECTION(D_L00_001617F8) =
#include "data_inc/l00/D_L00_001617F8.inc"
    ;

float morphoray_rail_start_radius DATA_SECTION(D_L00_001617FC) =
#include "data_inc/l00/D_L00_001617FC.inc"
    ;

float morphoray_rail_end_radius DATA_SECTION(D_L00_00161800) =
#include "data_inc/l00/D_L00_00161800.inc"
    ;

char morphoray_spark_speed[8] DATA_SECTION(D_L00_00161804) =
#include "data_inc/l00/D_L00_00161804.inc"
    ;

float morphoray_spark_spread DATA_SECTION(D_L00_0016180C) =
#include "data_inc/l00/D_L00_0016180C.inc"
    ;

float morphoray_spark_offset DATA_SECTION(D_L00_00161810) =
#include "data_inc/l00/D_L00_00161810.inc"
    ;

char morphoray_pulse_interval[4] DATA_SECTION(D_L00_00161814) =
#include "data_inc/l00/D_L00_00161814.inc"
    ;

float morphoray_pulse_speed DATA_SECTION(D_L00_00161818) =
#include "data_inc/l00/D_L00_00161818.inc"
    ;

char morphoray_pulse_lifetime[4] DATA_SECTION(D_L00_0016181C) =
#include "data_inc/l00/D_L00_0016181C.inc"
    ;

int morphoray_pulse_fade_time[] DATA_SECTION(D_L00_00161820) = {
#include "data_inc/l00/D_L00_00161820.inc"
};

float morphoray_pulse_end_size DATA_SECTION(D_L00_00161828) =
#include "data_inc/l00/D_L00_00161828.inc"
    ;

float morphoray_pulse_start_size DATA_SECTION(D_L00_0016182C) =
#include "data_inc/l00/D_L00_0016182C.inc"
    ;

u8 morphoray_pulse_color[] DATA_SECTION(D_L00_00161830) = {
#include "data_inc/l00/D_L00_00161830.inc"
};

u8 morphoray_pulse_start_alpha DATA_SECTION(D_L00_00161833) =
#include "data_inc/l00/D_L00_00161833.inc"
    ;

int morphoray_gold_pulse_color DATA_SECTION(D_L00_00161834) = {
#include "data_inc/l00/D_L00_00161834.inc"
};

float morphoray_pulse_fade_step DATA_SECTION(D_L00_00161838) =
#include "data_inc/l00/D_L00_00161838.inc"
    ;

int morphoray_rail_outer_alpha DATA_SECTION(D_L00_0016183C) = {
#include "data_inc/l00/D_L00_0016183C.inc"
};

char morphoray_rail_inner_alpha[4] DATA_SECTION(D_L00_00161840) =
#include "data_inc/l00/D_L00_00161840.inc"
    ;

float morphoray_rail_outer_half_width DATA_SECTION(D_L00_00161844) =
#include "data_inc/l00/D_L00_00161844.inc"
    ;

float morphoray_rail_inner_half_width DATA_SECTION(D_L00_00161848) =
#include "data_inc/l00/D_L00_00161848.inc"
    ;

float morphoray_rail_inner_overlap DATA_SECTION(D_L00_0016184C) =
#include "data_inc/l00/D_L00_0016184C.inc"
    ;

int morphoray_rail_outer_color DATA_SECTION(D_L00_00161850) = {
#include "data_inc/l00/D_L00_00161850.inc"
};

int morphoray_rail_a_color DATA_SECTION(D_L00_00161854) = {
#include "data_inc/l00/D_L00_00161854.inc"
};

int morphoray_rail_b_color DATA_SECTION(D_L00_00161858) = {
#include "data_inc/l00/D_L00_00161858.inc"
};

float morphoray_rail_scroll DATA_SECTION(D_L00_0016185C) = 0;

float morphoray_rail_scroll_speed DATA_SECTION(D_L00_00161860) =
#include "data_inc/l00/D_L00_00161860.inc"
    ;

float morphoray_ring_color DATA_SECTION(D_L00_00161864) =
#include "data_inc/l00/D_L00_00161864.inc"
    ;

int morphoray_gold_ring_color DATA_SECTION(D_L00_00161868) = {
#include "data_inc/l00/D_L00_00161868.inc"
};

u32 morphoray_ring_texture[] DATA_SECTION(D_L00_0016186C) = {
#include "data_inc/l00/D_L00_0016186C.inc"
};

int morphoray_rail_outer_texture DATA_SECTION(D_L00_00161874) = {
#include "data_inc/l00/D_L00_00161874.inc"
};

int morphoray_rail_inner_texture DATA_SECTION(D_L00_00161878) = {
#include "data_inc/l00/D_L00_00161878.inc"
};

float morphoray_glow_outer_size DATA_SECTION(D_L00_0016187C) =
#include "data_inc/l00/D_L00_0016187C.inc"
    ;

float morphoray_glow_inner_size DATA_SECTION(D_L00_00161880) =
#include "data_inc/l00/D_L00_00161880.inc"
    ;

float morphoray_glow_offset DATA_SECTION(D_L00_00161884) =
#include "data_inc/l00/D_L00_00161884.inc"
    ;

int morphoray_glow_color DATA_SECTION(D_L00_00161888) = {
#include "data_inc/l00/D_L00_00161888.inc"
};

int morphoray_beam_is_new DATA_SECTION(D_L00_0016188C) = {0};

int morphoray_light_slot DATA_SECTION(D_L00_00161890) = {0};

int morphoray_light_fade_timer DATA_SECTION(D_L00_00161894) = {0};

int morphoray_beam_voice DATA_SECTION(D_L00_00161898) = {0};

float morphoray_segment_length DATA_SECTION(D_L00_0016189C) = 0;

float morphoray_rail_angle[2] DATA_SECTION(D_L00_001618A0) = {0};

int morphoray_pulse_timers[4] DATA_SECTION(D_L00_001618A8) = {0};

float morphoray_pulse_alphas[4] DATA_SECTION(D_L00_001618B8) = {0};

float morphoray_pulse_distances[4] DATA_SECTION(D_L00_001618C8) = {0};

float morphoray_pulse_sizes[4] DATA_SECTION(D_L00_001618D8) = {0};

int morphoray_pulse_active[3] DATA_SECTION(D_L00_001618E8) = {0};

int morphoray_pulse_spawn_timer DATA_SECTION(D_L00_001618F4) = {0};

char l00_trespasser_pickup_initial_height_offset[8] DATA_SECTION(D_L00_001618F8) =
#include "data_inc/l00/D_L00_001618F8.inc"
    ;

float trespasser_pickup_z_rotation_step_gp[2] DATA_SECTION(D_L00_00161900) = {0};

int ammo_pickup_sound_frame DATA_SECTION(D_L00_00161908) = {0};

int glove_of_doom_ring_index DATA_SECTION(D_L00_0016190C) = {0};

u32 morphoray_chicken_suck_anims[] DATA_SECTION(D_L00_00161910) = {
#include "data_inc/l00/D_L00_00161910.inc"
};

int chicken_head_joint DATA_SECTION(D_L00_00161920) = {0};

int morphoray_chicken_next_slot DATA_SECTION(D_L00_00161924) = {0};

float morphoray_chicken_feather_pitch_spread_degrees DATA_SECTION(D_L00_00161928) =
#include "data_inc/l00/D_L00_00161928.inc"
    ;

float morphoray_chicken_feather_speed_min DATA_SECTION(D_L00_0016192C) =
#include "data_inc/l00/D_L00_0016192C.inc"
    ;

float morphoray_chicken_feather_speed_max DATA_SECTION(D_L00_00161930) =
#include "data_inc/l00/D_L00_00161930.inc"
    ;

float morphoray_chicken_feather_lift DATA_SECTION(D_L00_00161934) =
#include "data_inc/l00/D_L00_00161934.inc"
    ;

float morphoray_chicken_feather_radius_min DATA_SECTION(D_L00_00161938) = 0;

float morphoray_chicken_feather_radius_max DATA_SECTION(D_L00_0016193C) =
#include "data_inc/l00/D_L00_0016193C.inc"
    ;

float homing_shot_trail_initial_size_min DATA_SECTION(D_L00_00161940) =
#include "data_inc/l00/D_L00_00161940.inc"
    ;

float homing_shot_trail_initial_size_max DATA_SECTION(D_L00_00161944) =
#include "data_inc/l00/D_L00_00161944.inc"
    ;

float homing_shot_trail_size_blend_target DATA_SECTION(D_L00_00161948) =
#include "data_inc/l00/D_L00_00161948.inc"
    ;

float homing_shot_trail_jitter DATA_SECTION(D_L00_0016194C) =
#include "data_inc/l00/D_L00_0016194C.inc"
    ;

float homing_shot_trail_gap DATA_SECTION(D_L00_00161950) =
#include "data_inc/l00/D_L00_00161950.inc"
    ;

float homing_shot_trail_gap_factor DATA_SECTION(D_L00_00161954) =
#include "data_inc/l00/D_L00_00161954.inc"
    ;

float homing_shot_attached_particle_size[] DATA_SECTION(D_L00_00161958) = {
#include "data_inc/l00/D_L00_00161958.inc"
};

float homing_shot_look_up_angles DATA_SECTION(D_L00_00161960) = 0;

float homing_shot_pitch_bias[] DATA_SECTION(D_L00_00161964) = {
#include "data_inc/l00/D_L00_00161964.inc"
};

float feather_scale_multiplier_gp DATA_SECTION(D_L00_00161970) =
#include "data_inc/l00/D_L00_00161970.inc"
    ;

char feather_base_lifetime_gp[4] DATA_SECTION(D_L00_00161974) =
#include "data_inc/l00/D_L00_00161974.inc"
    ;

float feather_side_speed_kept[] DATA_SECTION(D_L00_00161978) = {
#include "data_inc/l00/D_L00_00161978.inc"
};

float crate_drop_horizontal_launch_speed_max_gp DATA_SECTION(D_L00_00161998) =
#include "data_inc/l00/D_L00_00161998.inc"
    ;

float crate_drop_vertical_launch_speed_min_gp DATA_SECTION(D_L00_0016199C) =
#include "data_inc/l00/D_L00_0016199C.inc"
    ;

float crate_drop_vertical_launch_speed_max_gp DATA_SECTION(D_L00_001619A0) =
#include "data_inc/l00/D_L00_001619A0.inc"
    ;

int crate_break_sound_frame DATA_SECTION(D_L00_001619A4) = {0};

int crate_break_effect_frame DATA_SECTION(D_L00_001619A8) = {0};

s32 veldin_ship_glow_alpha_a DATA_SECTION(D_L00_001619AC) = {0};

s32 veldin_ship_glow_alpha_b DATA_SECTION(D_L00_001619B0) = {
#include "data_inc/l00/D_L00_001619B0.inc"
};

s32 veldin_ship_glow_alpha_c DATA_SECTION(D_L00_001619B4) = {0};

s32 veldin_ship_glow_alpha_d DATA_SECTION(D_L00_001619B8) = {
#include "data_inc/l00/D_L00_001619B8.inc"
};

s32 veldin_ship_glow_alpha_fix DATA_SECTION(D_L00_001619BC) = {
#include "data_inc/l00/D_L00_001619BC.inc"
};

s32 veldin_ship_glow_texture DATA_SECTION(D_L00_001619C0) = {
#include "data_inc/l00/D_L00_001619C0.inc"
};

u32 veldin_ship_glow_color[] DATA_SECTION(D_L00_001619C4) = {
#include "data_inc/l00/D_L00_001619C4.inc"
};

int metal_detector_trail_blend_minuend_selector_gp DATA_SECTION(D_L00_001619D0) = {0};

int metal_detector_trail_blend_subtrahend_selector_gp DATA_SECTION(D_L00_001619D4) = {
#include "data_inc/l00/D_L00_001619D4.inc"
};

int metal_detector_trail_blend_alpha_factor_selector_gp DATA_SECTION(D_L00_001619D8) = {0};

int metal_detector_trail_blend_addend_selector_gp DATA_SECTION(D_L00_001619DC) = {
#include "data_inc/l00/D_L00_001619DC.inc"
};

int metal_detector_trail_blend_fixed_alpha_gp DATA_SECTION(D_L00_001619E0) = {
#include "data_inc/l00/D_L00_001619E0.inc"
};

char metal_detector_trail_initial_quad_color_gp[] DATA_SECTION(D_L00_001619E4) =
#include "data_inc/l00/D_L00_001619E4.inc"
    ;

int metal_detector_trail_texture_selector_gp DATA_SECTION(D_L00_001619E8) = {
#include "data_inc/l00/D_L00_001619E8.inc"
};

s32 metal_detector_aim_perpendicular_cross_direction_row_index_gp DATA_SECTION(D_L00_001619EC) = {
#include "data_inc/l00/D_L00_001619EC.inc"
};

s32 metal_detector_aim_direction_row_index_gp DATA_SECTION(D_L00_001619F0) = {0};

u32 metal_detector_aim_perpendicular_row_index_gp[] DATA_SECTION(D_L00_001619F4) = {
#include "data_inc/l00/D_L00_001619F4.inc"
};

s32 metal_detector_aim_direction_normalization_length_gp DATA_SECTION(D_L00_001619FC) = {
#include "data_inc/l00/D_L00_001619FC.inc"
};

char metal_detector_aim_perpendicular_normalization_length_gp[16] DATA_SECTION(D_L00_00161A00) =
#include "data_inc/l00/D_L00_00161A00.inc"
    ;

float metal_detector_aim_cross_reference_x_gp[] DATA_SECTION(D_L00_00161A10) = {
#include "data_inc/l00/D_L00_00161A10.inc"
};

float metal_detector_aim_yaw_limit_degrees_gp DATA_SECTION(D_L00_00161A20) =
#include "data_inc/l00/D_L00_00161A20.inc"
    ;

float metal_detector_aim_pitch_limit_degrees_gp[] DATA_SECTION(D_L00_00161A24) = {
#include "data_inc/l00/D_L00_00161A24.inc"
};

u32 horny_toad_suck_anims[] DATA_SECTION(D_L00_00161A30) = {
#include "data_inc/l00/D_L00_00161A30.inc"
};

float horny_toad_scale DATA_SECTION(D_L00_00161A3C) =
#include "data_inc/l00/D_L00_00161A3C.inc"
    ;

float l00_horny_toad_knockback_gravity DATA_SECTION(D_L00_00161A40) =
#include "data_inc/l00/D_L00_00161A40.inc"
    ;

float l00_horny_toad_knockback_horizontal_deceleration DATA_SECTION(D_L00_00161A44) =
#include "data_inc/l00/D_L00_00161A44.inc"
    ;

float l00_horny_toad_knockback_horizontal_speed DATA_SECTION(D_L00_00161A48) =
#include "data_inc/l00/D_L00_00161A48.inc"
    ;

float l00_horny_toad_knockback_vertical_speed DATA_SECTION(D_L00_00161A4C) =
#include "data_inc/l00/D_L00_00161A4C.inc"
    ;

float horny_toad_bite_distance DATA_SECTION(D_L00_00161A50) =
#include "data_inc/l00/D_L00_00161A50.inc"
    ;

float horny_toad_bite_start_frame DATA_SECTION(D_L00_00161A54) =
#include "data_inc/l00/D_L00_00161A54.inc"
    ;

float l00_horny_toad_knockback_landing_animation_frame DATA_SECTION(D_L00_00161A58) =
#include "data_inc/l00/D_L00_00161A58.inc"
    ;

float l00_horny_toad_knockback_apex_animation_frame DATA_SECTION(D_L00_00161A5C) =
#include "data_inc/l00/D_L00_00161A5C.inc"
    ;

u32 infobot_lowest_speed[] DATA_SECTION(D_L00_00161A60) = {
#include "data_inc/l00/D_L00_00161A60.inc"
};

int smoke_fire_particle_steady_alpha_gp DATA_SECTION(D_L00_00161A68) = {
#include "data_inc/l00/D_L00_00161A68.inc"
};

float k_smoke_alpha_scale DATA_SECTION(D_L00_00161A6C) =
#include "data_inc/l00/D_L00_00161A6C.inc"
    ;

u32 smoke_quad_vertex_alpha_mask[] DATA_SECTION(D_L00_00161A70) = {
#include "data_inc/l00/D_L00_00161A70.inc"
};

u32 smoke_mesh_vertex_alpha_mask[] DATA_SECTION(D_L00_00161A78) = {
#include "data_inc/l00/D_L00_00161A78.inc"
};

float smoke_spark_spread DATA_SECTION(D_L00_00161A84) =
#include "data_inc/l00/D_L00_00161A84.inc"
    ;

float smoke_spark_growth DATA_SECTION(D_L00_00161A88) =
#include "data_inc/l00/D_L00_00161A88.inc"
    ;

int smoke_sparks_per_frame DATA_SECTION(D_L00_00161A8C) = {
#include "data_inc/l00/D_L00_00161A8C.inc"
};

int smoke_spark_spin_min DATA_SECTION(D_L00_00161A90) = {0};

int smoke_spark_spin_max DATA_SECTION(D_L00_00161A94) = {
#include "data_inc/l00/D_L00_00161A94.inc"
};

int smoke_fire_emitted_particle_base_color_gp[] DATA_SECTION(D_L00_00161A98) = {
#include "data_inc/l00/D_L00_00161A98.inc"
};

u32 smoke_fire_far_culling_distance_gp[] DATA_SECTION(D_L00_00161AB0) = {
#include "data_inc/l00/D_L00_00161AB0.inc"
};

float nanotech_orbit_speed DATA_SECTION(D_L00_00161AC0) =
#include "data_inc/l00/D_L00_00161AC0.inc"
    ;

u32 nanotech_dot_spin DATA_SECTION(D_L00_00161AC4) =
#include "data_inc/l00/D_L00_00161AC4.inc"
    ;

float nanotech_trail_size DATA_SECTION(D_L00_00161AC8) =
#include "data_inc/l00/D_L00_00161AC8.inc"
    ;

float nanotech_dot_size DATA_SECTION(D_L00_00161ACC) =
#include "data_inc/l00/D_L00_00161ACC.inc"
    ;

int nanotech_dot_color[] DATA_SECTION(D_L00_00161AD0) = {
#include "data_inc/l00/D_L00_00161AD0.inc"
};

float nanotech_bob_speed DATA_SECTION(D_L00_00161ADC) =
#include "data_inc/l00/D_L00_00161ADC.inc"
    ;

float nanotech_bob_height DATA_SECTION(D_L00_00161AE0) =
#include "data_inc/l00/D_L00_00161AE0.inc"
    ;

u32 nanotech_orbit_radius[] DATA_SECTION(D_L00_00161AE4) = {
#include "data_inc/l00/D_L00_00161AE4.inc"
};

int nanotech_collect_time DATA_SECTION(D_L00_00161B0C) = {
#include "data_inc/l00/D_L00_00161B0C.inc"
};

char nanotech_invincible_time[4] DATA_SECTION(D_L00_00161B10) =
#include "data_inc/l00/D_L00_00161B10.inc"
    ;

int nanotech_flight_time_min DATA_SECTION(D_L00_00161B14) = {
#include "data_inc/l00/D_L00_00161B14.inc"
};

int nanotech_flight_time_max[] DATA_SECTION(D_L00_00161B18) = {
#include "data_inc/l00/D_L00_00161B18.inc"
};

float nanotech_curve_radius DATA_SECTION(D_L00_00161B20) =
#include "data_inc/l00/D_L00_00161B20.inc"
    ;

float nanotech_target_height DATA_SECTION(D_L00_00161B24) =
#include "data_inc/l00/D_L00_00161B24.inc"
    ;

char nanotech_ring_fade_ticks[4] DATA_SECTION(D_L00_00161B28) =
#include "data_inc/l00/D_L00_00161B28.inc"
    ;

float nanotech_orbit_pulse DATA_SECTION(D_L00_00161B2C) =
#include "data_inc/l00/D_L00_00161B2C.inc"
    ;

float nanotech_spark_speed_min DATA_SECTION(D_L00_00161B30) =
#include "data_inc/l00/D_L00_00161B30.inc"
    ;

float nanotech_spark_speed_max DATA_SECTION(D_L00_00161B34) =
#include "data_inc/l00/D_L00_00161B34.inc"
    ;

char nanotech_spark_life[4] DATA_SECTION(D_L00_00161B38) =
#include "data_inc/l00/D_L00_00161B38.inc"
    ;

int nanotech_spark_color_a DATA_SECTION(D_L00_00161B3C) = {
#include "data_inc/l00/D_L00_00161B3C.inc"
};

float nanotech_spark_color_b DATA_SECTION(D_L00_00161B40) =
#include "data_inc/l00/D_L00_00161B40.inc"
    ;

float nanotech_spark_size_a DATA_SECTION(D_L00_00161B44) =
#include "data_inc/l00/D_L00_00161B44.inc"
    ;

float nanotech_spark_size_b DATA_SECTION(D_L00_00161B48) =
#include "data_inc/l00/D_L00_00161B48.inc"
    ;

float nanotech_ring_color_a DATA_SECTION(D_L00_00161B4C) =
#include "data_inc/l00/D_L00_00161B4C.inc"
    ;

s32 nanotech_ring_color_b DATA_SECTION(D_L00_00161B50) = {
#include "data_inc/l00/D_L00_00161B50.inc"
};

s32 nanotech_ring_blends DATA_SECTION(D_L00_00161B54) = {0};

char nanotech_ring_texture[8] DATA_SECTION(D_L00_00161B58) =
#include "data_inc/l00/D_L00_00161B58.inc"
    ;

float nanotech_ring_spins[] DATA_SECTION(D_L00_00161B60) = {
#include "data_inc/l00/D_L00_00161B60.inc"
};

float nanotech_ring_sizes[] DATA_SECTION(D_L00_00161B70) = {
#include "data_inc/l00/D_L00_00161B70.inc"
};

float nanotech_ring_heights[] DATA_SECTION(D_L00_00161B80) = {
#include "data_inc/l00/D_L00_00161B80.inc"
};

int nanotech_blend_a DATA_SECTION(D_L00_00161B90) = {0};

int nanotech_blend_b DATA_SECTION(D_L00_00161B94) = {
#include "data_inc/l00/D_L00_00161B94.inc"
};

int nanotech_blend_c DATA_SECTION(D_L00_00161B98) = {0};

int nanotech_blend_d DATA_SECTION(D_L00_00161B9C) = {
#include "data_inc/l00/D_L00_00161B9C.inc"
};

int nanotech_blend_fixed DATA_SECTION(D_L00_00161BA0) = {
#include "data_inc/l00/D_L00_00161BA0.inc"
};

int nanotech_mesh_texture DATA_SECTION(D_L00_00161BA4) = {
#include "data_inc/l00/D_L00_00161BA4.inc"
};

u32 nanotech_quad_color DATA_SECTION(D_L00_00161BA8) =
#include "data_inc/l00/D_L00_00161BA8.inc"
    ;

float nanotech_halo_size DATA_SECTION(D_L00_00161BAC) =
#include "data_inc/l00/D_L00_00161BAC.inc"
    ;

u32 nanotech_halo_color DATA_SECTION(D_L00_00161BB0) =
#include "data_inc/l00/D_L00_00161BB0.inc"
    ;

int nanotech_glass_texture DATA_SECTION(D_L00_00161BB4) = {
#include "data_inc/l00/D_L00_00161BB4.inc"
};

float nanotech_glass_uv_size DATA_SECTION(D_L00_00161BB8) =
#include "data_inc/l00/D_L00_00161BB8.inc"
    ;

float nanotech_halo_outer_scale DATA_SECTION(D_L00_00161BBC) =
#include "data_inc/l00/D_L00_00161BBC.inc"
    ;

u32 nanotech_center_offset[8] DATA_SECTION(D_L00_00161BC0) = {0};

int nanotech_halo_alpha[4] DATA_SECTION(D_L00_00161BE0) = {0};

float suck_store_angles[] DATA_SECTION(D_L00_00161BF0) = {
#include "data_inc/l00/D_L00_00161BF0.inc"
};

float suck_fire_angles[] DATA_SECTION(D_L00_00161C00) = {
#include "data_inc/l00/D_L00_00161C00.inc"
};

int suck_beam_rebuild DATA_SECTION(D_L00_00161C10) = {
#include "data_inc/l00/D_L00_00161C10.inc"
};

int suck_beam_clear_particles DATA_SECTION(D_L00_00161C14) = {
#include "data_inc/l00/D_L00_00161C14.inc"
};

float suck_beam_u DATA_SECTION(D_L00_00161C18) = 0;

float suck_beam_v DATA_SECTION(D_L00_00161C1C) = 0;

float suck_beam_scroll_speed DATA_SECTION(D_L00_00161C20) =
#include "data_inc/l00/D_L00_00161C20.inc"
    ;

int suck_beam_wobble_frames DATA_SECTION(D_L00_00161C24) = {0};

short suck_beam_wave[4] DATA_SECTION(D_L00_00161C28) = {0};

u32 suck_beam_wobble_from[4] DATA_SECTION(D_L00_00161C30) = {0};

u32 suck_beam_wobble_to[4] DATA_SECTION(D_L00_00161C40) = {0};

float suck_beam_wobble_angle DATA_SECTION(D_L00_00161C50) = 0;

float suck_beam_segment_length[3] DATA_SECTION(D_L00_00161C54) = {0};

char red_orb_color_a[] DATA_SECTION(D_L00_00161C60) =
#include "data_inc/l00/D_L00_00161C60.inc"
    ;

char red_orb_color_b[] DATA_SECTION(D_L00_00161C64) =
#include "data_inc/l00/D_L00_00161C64.inc"
    ;

u32 red_orb_pulse_speed[] DATA_SECTION(D_L00_00161C68) = {
#include "data_inc/l00/D_L00_00161C68.inc"
};

float vendor_orb_turn_speed DATA_SECTION(D_L00_00161C80) =
#include "data_inc/l00/D_L00_00161C80.inc"
    ;

u32 hydrodisplacer_pad_wait_time[] DATA_SECTION(D_L00_00161C84) = {
#include "data_inc/l00/D_L00_00161C84.inc"
};

char pilots_helmet_acquired_message[] DATA_SECTION(D_L00_00161C90) =
#include "data_inc/l00/D_L00_00161C90.inc"
    ;

float veldin1_robot_target_range DATA_SECTION(D_L00_00161CA0) =
#include "data_inc/l00/D_L00_00161CA0.inc"
    ;

float veldin_robot_knockback_gravity_gp DATA_SECTION(D_L00_00161CA4) =
#include "data_inc/l00/D_L00_00161CA4.inc"
    ;

float veldin_robot_knockback_xy_speed_step_gp DATA_SECTION(D_L00_00161CA8) =
#include "data_inc/l00/D_L00_00161CA8.inc"
    ;

float veldin1_robot_hit_knock_speed DATA_SECTION(D_L00_00161CAC) =
#include "data_inc/l00/D_L00_00161CAC.inc"
    ;

float veldin1_robot_hit_knock_lift DATA_SECTION(D_L00_00161CB0) =
#include "data_inc/l00/D_L00_00161CB0.inc"
    ;

float veldin1_robot_beam_length DATA_SECTION(D_L00_00161CB4) =
#include "data_inc/l00/D_L00_00161CB4.inc"
    ;

u32 veldin1_robot_beam_loops DATA_SECTION(D_L00_00161CB8) =
#include "data_inc/l00/D_L00_00161CB8.inc"
    ;

float veldin1_robot_beam_sweep_angle DATA_SECTION(D_L00_00161CBC) =
#include "data_inc/l00/D_L00_00161CBC.inc"
    ;

float beam_endpoint_light_radius_gp[] DATA_SECTION(D_L00_00161CC0) = {
#include "data_inc/l00/D_L00_00161CC0.inc"
};

int beam_slot_state[4] DATA_SECTION(D_L00_00161CC8) = {0};

s32 beam_amplitude_phase[4] DATA_SECTION(D_L00_00161CD8) = {0};

s32 beam_twist_phase[4] DATA_SECTION(D_L00_00161CE8) = {0};

s32 beam_swell_phase[4] DATA_SECTION(D_L00_00161CF8) = {0};

s32 beam_origin_light[4] DATA_SECTION(D_L00_00161D08) = {0};

s32 beam_tip_light[4] DATA_SECTION(D_L00_00161D18) = {0};

s32 beam_endpoint_effect_flags[4] DATA_SECTION(D_L00_00161D28) = {0};

s32 beam_endpoint_spark_tag_mode[4] DATA_SECTION(D_L00_00161D38) = {0};

s32 beam_texture_scroll[4] DATA_SECTION(D_L00_00161D48) = {0};

int beam_slot_id[4] DATA_SECTION(D_L00_00161D58) = {0};

float pterodactyl_path_speed_gp DATA_SECTION(D_L00_00161D68) =
#include "data_inc/l00/D_L00_00161D68.inc"
    ;

float pterodactyl_scale_multiplier_gp DATA_SECTION(D_L00_00161D6C) =
#include "data_inc/l00/D_L00_00161D6C.inc"
    ;

float follow_cam_target_stiffness[] DATA_SECTION(D_L00_00161D70) = {
#include "data_inc/l00/D_L00_00161D70.inc"
};

float follow_cam_turn_stiffness DATA_SECTION(D_L00_00161D7C) =
#include "data_inc/l00/D_L00_00161D7C.inc"
    ;

float follow_cam_turn_damping[] DATA_SECTION(D_L00_00161D80) = {
#include "data_inc/l00/D_L00_00161D80.inc"
};

float follow_cam_collision_pull_in_speed DATA_SECTION(D_L00_00161D88) =
#include "data_inc/l00/D_L00_00161D88.inc"
    ;

float follow_camera_pitch_input_tracking_step_limit DATA_SECTION(D_L00_00161D8C) =
#include "data_inc/l00/D_L00_00161D8C.inc"
    ;

float follow_camera_pitch_input_return_step_limit DATA_SECTION(D_L00_00161D90) =
#include "data_inc/l00/D_L00_00161D90.inc"
    ;

float follow_camera_pitch_angle_step_limit DATA_SECTION(D_L00_00161D94) =
#include "data_inc/l00/D_L00_00161D94.inc"
    ;

float follow_cam_min_eye_distance[] DATA_SECTION(D_L00_00161D98) = {
#include "data_inc/l00/D_L00_00161D98.inc"
};

float follow_cam_moby_min_distance[] DATA_SECTION(D_L00_00161DA0) = {
#include "data_inc/l00/D_L00_00161DA0.inc"
};

float follow_cam_min_distance_gp DATA_SECTION(D_L00_00161DA8) =
#include "data_inc/l00/D_L00_00161DA8.inc"
    ;

float l00_follow_camera_probe_scale DATA_SECTION(D_L00_00161DAC) =
#include "data_inc/l00/D_L00_00161DAC.inc"
    ;

float l00_follow_camera_probe_steps DATA_SECTION(D_L00_00161DB0) =
#include "data_inc/l00/D_L00_00161DB0.inc"
    ;

float l00_follow_camera_probe_step_growth[] DATA_SECTION(D_L00_00161DB4) = {
#include "data_inc/l00/D_L00_00161DB4.inc"
};

float orbit_distance_default_stiffness_gp DATA_SECTION(D_L00_00161DBC) =
#include "data_inc/l00/D_L00_00161DBC.inc"
    ;

float orbit_distance_default_damping_gp DATA_SECTION(D_L00_00161DC0) =
#include "data_inc/l00/D_L00_00161DC0.inc"
    ;

float orbit_yaw_spring_stiffness_gp DATA_SECTION(D_L00_00161DC4) =
#include "data_inc/l00/D_L00_00161DC4.inc"
    ;

float orbit_yaw_spring_damping_gp DATA_SECTION(D_L00_00161DC8) =
#include "data_inc/l00/D_L00_00161DC8.inc"
    ;

float orbit_pitch_spring_stiffness_gp DATA_SECTION(D_L00_00161DCC) =
#include "data_inc/l00/D_L00_00161DCC.inc"
    ;

float orbit_pitch_spring_damping_gp DATA_SECTION(D_L00_00161DD0) =
#include "data_inc/l00/D_L00_00161DD0.inc"
    ;

float follow_cam_distance_goal_damping DATA_SECTION(D_L00_00161DD4) =
#include "data_inc/l00/D_L00_00161DD4.inc"
    ;

float follow_cam_height_goal_damping DATA_SECTION(D_L00_00161DD8) =
#include "data_inc/l00/D_L00_00161DD8.inc"
    ;

float follow_camera_ground_focus_angle_upper_bound_gp DATA_SECTION(D_L00_00161DDC) =
#include "data_inc/l00/D_L00_00161DDC.inc"
    ;

float follow_camera_ground_focus_angle_lower_bound_gp DATA_SECTION(D_L00_00161DE0) =
#include "data_inc/l00/D_L00_00161DE0.inc"
    ;

float orbit_distance_pull_back_stiffness_gp DATA_SECTION(D_L00_00161DE4) =
#include "data_inc/l00/D_L00_00161DE4.inc"
    ;

float orbit_distance_pull_back_damping_gp DATA_SECTION(D_L00_00161DE8) =
#include "data_inc/l00/D_L00_00161DE8.inc"
    ;

float follow_cam_default_pull_back_distance DATA_SECTION(D_L00_00161DEC) =
#include "data_inc/l00/D_L00_00161DEC.inc"
    ;

char follow_cam_slide_time[4] DATA_SECTION(D_L00_00161DF0) =
#include "data_inc/l00/D_L00_00161DF0.inc"
    ;

char follow_cam_view_blend_time[4] DATA_SECTION(D_L00_00161DF4) =
#include "data_inc/l00/D_L00_00161DF4.inc"
    ;

float follow_camera_position_default_stiffness_gp DATA_SECTION(D_L00_00161DF8) =
#include "data_inc/l00/D_L00_00161DF8.inc"
    ;

float follow_camera_position_default_damping_gp DATA_SECTION(D_L00_00161DFC) =
#include "data_inc/l00/D_L00_00161DFC.inc"
    ;

float follow_camera_position_transition_end_stiffness_gp DATA_SECTION(D_L00_00161E00) =
#include "data_inc/l00/D_L00_00161E00.inc"
    ;

float follow_camera_position_transition_end_damping_gp DATA_SECTION(D_L00_00161E04) =
#include "data_inc/l00/D_L00_00161E04.inc"
    ;

short follow_camera_ground_aware_focus_transition_frames_gp[] DATA_SECTION(D_L00_00161E08) = {
#include "data_inc/l00/D_L00_00161E08.inc"
};

char l00_follow_camera_ground_focus_exit_transition_frames_gp[4] DATA_SECTION(D_L00_00161E0C) =
#include "data_inc/l00/D_L00_00161E0C.inc"
    ;

int follow_cam_high_jump_move_time[] DATA_SECTION(D_L00_00161E10) = {
#include "data_inc/l00/D_L00_00161E10.inc"
};

float follow_camera_high_jump_offset_gp DATA_SECTION(D_L00_00161E18) =
#include "data_inc/l00/D_L00_00161E18.inc"
    ;

char follow_camera_heli_jump_move_ticks_gp[4] DATA_SECTION(D_L00_00161E1C) =
#include "data_inc/l00/D_L00_00161E1C.inc"
    ;

short follow_camera_focus_blend_transition_frames_gp[] DATA_SECTION(D_L00_00161E20) = {
#include "data_inc/l00/D_L00_00161E20.inc"
};

u32 l00_follow_camera_post_blend_focus_transition_frames_gp DATA_SECTION(D_L00_00161E24) =
#include "data_inc/l00/D_L00_00161E24.inc"
    ;

float follow_camera_heli_jump_offset_gp DATA_SECTION(D_L00_00161E28) =
#include "data_inc/l00/D_L00_00161E28.inc"
    ;

char follow_camera_double_jump_move_ticks_gp[4] DATA_SECTION(D_L00_00161E2C) =
#include "data_inc/l00/D_L00_00161E2C.inc"
    ;

short follow_camera_hold_focus_transition_frames_gp[] DATA_SECTION(D_L00_00161E30) = {
#include "data_inc/l00/D_L00_00161E30.inc"
};

int follow_camera_hold_focus_exit_base_frames_gp DATA_SECTION(D_L00_00161E34) = {
#include "data_inc/l00/D_L00_00161E34.inc"
};

float follow_camera_double_jump_offset_gp DATA_SECTION(D_L00_00161E38) =
#include "data_inc/l00/D_L00_00161E38.inc"
    ;

u32 follow_cam_wrench_slam_move_time[] DATA_SECTION(D_L00_00161E3C) = {
#include "data_inc/l00/D_L00_00161E3C.inc"
};

short follow_camera_slam_end_blend_frames_gp[] DATA_SECTION(D_L00_00161E48) = {
#include "data_inc/l00/D_L00_00161E48.inc"
};

float follow_camera_slam_offset_gp DATA_SECTION(D_L00_00161E4C) =
#include "data_inc/l00/D_L00_00161E4C.inc"
    ;

float follow_camera_slam_height_blend_gp DATA_SECTION(D_L00_00161E50) =
#include "data_inc/l00/D_L00_00161E50.inc"
    ;

float follow_camera_rotation_slide_trigger_threshold_gp DATA_SECTION(D_L00_00161E54) =
#include "data_inc/l00/D_L00_00161E54.inc"
    ;

float follow_camera_rotation_slide_lateral_spring_target_gp DATA_SECTION(D_L00_00161E58) =
#include "data_inc/l00/D_L00_00161E58.inc"
    ;

int follow_cam_manual_turn_frames DATA_SECTION(D_L00_00161E5C) = {0};

int follow_cam_manual_turn_counted DATA_SECTION(D_L00_00161E60) = {0};

s32 follow_camera_rotation_slide_enabled_gp DATA_SECTION(D_L00_00161E64) = {0};

float follow_cam_giant_clank_look_height DATA_SECTION(D_L00_00161E68) =
#include "data_inc/l00/D_L00_00161E68.inc"
    ;

float follow_cam_giant_clank_distance DATA_SECTION(D_L00_00161E6C) =
#include "data_inc/l00/D_L00_00161E6C.inc"
    ;

float follow_cam_giant_clank_height DATA_SECTION(D_L00_00161E70) =
#include "data_inc/l00/D_L00_00161E70.inc"
    ;

float follow_camera_giant_clank_probe_scale_gp DATA_SECTION(D_L00_00161E74) =
#include "data_inc/l00/D_L00_00161E74.inc"
    ;

float follow_camera_giant_clank_probe_step_growth_gp[] DATA_SECTION(D_L00_00161E78) = {
#include "data_inc/l00/D_L00_00161E78.inc"
};

float follow_camera_yaw_rate_table[] DATA_SECTION(D_L00_00161E80) = {
#include "data_inc/l00/D_L00_00161E80.inc"
};

float hero_aligned_camera_rotation_gain_at_zero_input_gp DATA_SECTION(D_L00_00161E90) = 0;

float hero_aligned_camera_rotation_gain_at_unit_input_gp DATA_SECTION(D_L00_00161E94) =
#include "data_inc/l00/D_L00_00161E94.inc"
    ;

float hero_aligned_camera_input_stiffness_gp DATA_SECTION(D_L00_00161E98) =
#include "data_inc/l00/D_L00_00161E98.inc"
    ;

float hero_aligned_camera_input_damping_gp DATA_SECTION(D_L00_00161E9C) =
#include "data_inc/l00/D_L00_00161E9C.inc"
    ;

float hero_aligned_camera_input_step_limit_gp DATA_SECTION(D_L00_00161EA0) = 0;

u32 orbit_cam_target_offset_x DATA_SECTION(D_L00_00161EA4) =
#include "data_inc/l00/D_L00_00161EA4.inc"
    ;

float target_tracking_camera_turn_spring_gp[] DATA_SECTION(D_L00_00161EA8) = {
#include "data_inc/l00/D_L00_00161EA8.inc"
};
