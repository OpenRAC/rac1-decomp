#ifndef GAME_UI_VENDOR_H
#define GAME_UI_VENDOR_H

/* Functions defined in src/game/ui/vendor.c. */

#include "common.h"

struct Moby;

extern void configure_capture_target(int width_log2, int height_log2, float tan_half_fov);
extern void draw_vendor_screens(int);
extern void render_vendor_capture_texture_overlays_pass(int, float, float);
extern int get_water_height(void *, void *, float, float, float);
extern void update_instance_attachment_points_and_lengths(struct Moby *);

#endif /* GAME_UI_VENDOR_H */
