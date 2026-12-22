#ifndef OVERLAYS_SHARED_CAMERA_MODES_AND_SCRIPTS_H
#define OVERLAYS_SHARED_CAMERA_MODES_AND_SCRIPTS_H

/* Functions defined in src/overlays/shared/camera_modes_and_scripts.c. */

#include "common.h"

extern void pose_camera_start(void *, void *, int, int, int);
extern void pose_camera_end(int);
extern int start_orbit_camera(void *);
extern void select_camera_mode_by_hero_alignment_and_distance(int);
extern void set_camera_position(void *);
extern void set_camera_rotation(void *);
extern int update_orbit_camera_from_target_moby(void *, void *);

#endif /* OVERLAYS_SHARED_CAMERA_MODES_AND_SCRIPTS_H */
