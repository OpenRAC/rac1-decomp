#ifndef DATA_EXECUTABLE_H
#define DATA_EXECUTABLE_H

/* Data declared the same way by several files: executable. */

#include "common.h"

extern int SbrkErrno;
extern int __malloc_current_mallinfo;
extern char *__malloc_sbrk_base;
extern unsigned char active_message_records[];
extern int camera_position_publication_suppressed;
extern char camera_rows[];
extern int cd_debug;
extern int cd_read_pending;
extern char cd_ncmd_client[];
extern int cd_ncmd_sema;
extern int cd_scmd_result;
extern char cd_scmd_client[];
extern int cd_scmd_sema;
extern char coll_hit_pos[];
extern unsigned char debug_font_buffer[];
extern int draw_config[];
extern short draw_enable_mask;
extern char draw_environment[];
extern char first_clear_packet[];
extern char fs_aa_clear_packet[];
extern char fs_aa_draw_packet[];
extern char fs_aa_resample_packet[];
extern char fs_aa_transfer_packet[];
extern int gGalaxyList[];
extern char g_help_state[];
extern f32 g_hero_capsule_top[];
extern int hero_current_state;
extern unsigned char large_font_metrics[];
extern int chosen_items;
extern s32 level_bolts[];
extern s32 level_hero_hit_counts[];
extern char map_coverage_pages[];
extern char level_render_state_base[];
extern char moby_vu1_data[];
extern unsigned char normal_font_metrics[];
extern int quick_select_items[];
extern int gadgebot_command_chosen[];
extern int resident_class_original_field_2c[];
extern int moby_class_updates[];
extern char sif_lib_version_string[];
extern unsigned char small_font_metrics[];
extern float big_head_clank_scale SDATA(big_head_clank_scale);
extern float tfrag_render_ranges[3];
#include "structs/vendor.h"
extern VendorState vendor_state;

#endif /* DATA_EXECUTABLE_H */
