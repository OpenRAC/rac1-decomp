#ifndef OVERLAYS_SHARED_SCOUTBOT_AND_PARATROOPER_H
#define OVERLAYS_SHARED_SCOUTBOT_AND_PARATROOPER_H

/* Functions defined in src/overlays/shared/scoutbot_and_paratrooper.c. */

#include "common.h"

extern void draw_eleven_entry_scrolled_texture_batch(int);
extern void advance_scroll_entry(int);
extern void advance_scroll_offsets(int);
extern void advance_wrapped_sine_pair(void *, float, float, float, void *);
extern void spawn_turret_shell(void *, void *, void *, int);
extern void draw_scrolled_mesh_batch(int);
extern void draw_eight_entry_scrolled_texture_batch(int);
extern void scale_rgba_tables(void *, int, void *, float, float, float, float, int);
extern void snap_scripted_camera_to_pose(void);

#endif /* OVERLAYS_SHARED_SCOUTBOT_AND_PARATROOPER_H */
