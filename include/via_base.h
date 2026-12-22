#ifndef VIA_BASE_H
#define VIA_BASE_H

/*
 * Retail reaches some globals through a base: it keeps one address in a register and adds an offset for each of them. A
 * function that does so matches only when the C has the same base and offset. VIA_BASE(name) is that form of &name, so
 * the code still says which global it uses. The type is the one the file declares the base with, a byte array.
 *
 * Use the plain global where it matches (tools/tidy/fake_bases.py tries that).
 */
#define VIA_BASE(name) VIA_BASE_##name

/* Rows: tools/tidy/via_base.py */
#define VIA_BASE_chosen_items (help_stats_base + 0x45)
#define VIA_BASE_item_usage (help_stats_base + 0x65)
#define VIA_BASE_usage_stats (help_stats_base + 0x22D)
#define VIA_BASE_help_records (help_stats_base + 0x34D)
#define VIA_BASE_quick_select_items (help_stats_base + 0x885)
#define VIA_BASE_saved_mission_state (help_stats_base + 0xAA35)
#define VIA_BASE_level_moby_killed (help_stats_base + 0xAB75)
#define VIA_BASE_mission_death_counts (help_stats_base + 0xD875)
#define VIA_BASE_cd_read_state (help_stats_base + 0x100B5)
#define VIA_BASE_voice_pool (hero_globals_base + 0x1D)
#define VIA_BASE_voice_positions (hero_globals_base + 0xAD)
#define VIA_BASE_g_hero (hero_globals_base + 0xE1D)
#define VIA_BASE_hero_pos (hero_globals_base + 0xE9D)
#define VIA_BASE_hero_motion_rotation_for_local_pivot (hero_globals_base + 0xEAD)
#define VIA_BASE_g_hero_body_center (hero_globals_base + 0xEED)
#define VIA_BASE_g_hero_platform_carry (hero_globals_base + 0xF5D)
#define VIA_BASE_hero_gravity_dir (hero_globals_base + 0x10AD)
#define VIA_BASE_hero_joint_world_matrices (hero_globals_base + 0x18DD)
#define VIA_BASE_hero_idle_rotation_timers (hero_globals_base + 0x1E7D)
#define VIA_BASE_wrench_return_position (hero_globals_base + 0x1E8D)
#define VIA_BASE_hero_current_state (hero_globals_base + 0x2EA1)
#define VIA_BASE_hero_control_mode (hero_globals_base + 0x2EA9)
#define VIA_BASE_weapon_ammo_bought_totals (level_render_state_base + 0xA)
#define VIA_BASE_weapon_ammo_pickup_totals (level_render_state_base + 0xA2)
#define VIA_BASE_gSkillPoints (special_item_veldin2_red_lock_down + 0x1)
#define VIA_BASE_weapon_ammo_counts (special_item_veldin2_red_lock_down + 0x21)
#define VIA_BASE_item_available (special_item_veldin2_red_lock_down + 0xB9)
#define VIA_BASE_g_controller_state (pad_globals_base + 0x2460)
#define VIA_BASE_pad_held (pad_globals_base + 0x2600)
#define VIA_BASE_pad0_pressed (pad_globals_base + 0x2604)
#define VIA_BASE_global_map_points (items_acquired_from_21 + 0xB3)
#define VIA_BASE_level_available (items_acquired_from_21 + 0x843)
#define VIA_BASE_gold_weapon_purchased (screen_globals_base + 0x4C6)
#define VIA_BASE_gSpecialItems (special_items_base + 0x13B)

#endif /* VIA_BASE_H */
