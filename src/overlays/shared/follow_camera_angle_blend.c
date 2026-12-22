/*
 * One function of the follow camera (follow_camera.c), in a file of its own because it is built with
 * -fno-schedule-insns (config/file_cflags.txt). GCC 2.95 takes options per file, and the functions around it do not
 * build with this one (docs/build/build-fidelity.md, "Flags"). Starts at 0x002E9D78 (was vendor_002E9D78.c).
 */
#include "common.h"
#include "include_asm.h"
#include "asm_functions/executable.h"
#include "overlays/shared/follow_camera.h"

/* Turns the follow camera until it looks along the way from its target to a point; the limit is that of
   update_follow_camera_angle_blend_from_direction. */
void update_follow_camera_angle_blend_from_position(char *camera, int point, float limit) {
    float direction[4];
    char *state = *(char **)(camera + 112); /* Camera.state_buf, a FollowCameraState; 64 is its target.pos */
    update_follow_camera_angle_blend_from_direction(
        camera, (FastVecSub(direction, (float *)point, (float *)(state + 64)), direction), limit);
}
