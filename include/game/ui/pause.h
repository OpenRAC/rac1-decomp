#ifndef GAME_UI_PAUSE_H
#define GAME_UI_PAUSE_H

/* Functions defined in src/game/ui/pause.c. */

#include "common.h"

extern void open_pause_menu(int);
extern int acquire_menu_stream_buffer(int);
extern void clear_level_moby_states(void);
extern void *create_menu_preview_moby(int);
extern int delete_moby(int);
extern void open_title_menu(void);
extern void start_challenge_mode(int);
extern void draw_title_menu_pages(void);
extern void reset_active_camera_position_and_basis(void);
extern void draw_shadow_volumes(u8 *);
extern void count_play_time(void);
extern void update_title_menu(void);

#endif /* GAME_UI_PAUSE_H */
