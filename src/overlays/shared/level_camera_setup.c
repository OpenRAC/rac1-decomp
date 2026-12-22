/*
 * Sets up the camera slots on a level load. Starts at 0x001ED6D8 (was camera_001ED6D8.c).
 *
 * A file of its own because it is built with -fno-force-mem (config/file_cflags.txt). GCC 2.95 takes options per
 * file, and the functions around it do not build with this one (docs/build/build-fidelity.md, "Flags").
 */
#include "common.h"
#include "include_asm.h"
#include "structs/camera.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "data/shared_levels.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
extern Hero g_hero;

extern CameraSystem gCameraLvl;

extern Camera gCameraSlotsLvl[];

extern int gCamPostUpdCountLvl MACRO_ADDR;
extern int gCameraDefCountLvl MACRO_ADDR;
extern float follow_cam_turn_blend_weight SDATA(follow_cam_turn_blend_weight);
extern CameraDef *camera_descriptors MACRO_ADDR;

#ifdef VERSION_JP
#define NORMAL_TURN_WEIGHT 0.7f
#else
#define NORMAL_TURN_WEIGHT 0.75f
#endif

/* Fills one camera slot per row of the level's camera table, and starts the hero tracking from where the hero
   stands. Called when a level starts. */
void setup_level_cameras(void) {
    CameraSystem *cameras = &gCameraLvl;
    CameraSystem *cameras2;
    CameraFollow *follow;
    Vec4 *up;
    struct Hero *hero;
    int row;
    int slot_index;

    cameras->underwater = 0;
    cameras->frames = 0;
    follow_cam_turn_blend_weight = NORMAL_TURN_WEIGHT;
    gCamPostUpdCountLvl = 0;
    for (slot_index = 0; slot_index < CAMERA_SLOT_COUNT; slot_index++) {
        gCameraSlotsLvl[slot_index].hard_cut = 0;
        level_camera_present_flags[slot_index] = 0;
    }
    cameras2 = &gCameraLvl;
    hero = &g_hero;
    follow = &cameras2->follow;
    up = &cameras2->follow.up;
    cameras2->previous = 0;
    cameras2->blend.phase = CAM_BLEND_NONE;
    vec_scale_to_length(up, &hero->moby->rot_row2, 1.0f);
    qcopy(&cameras2->follow.up_target, up);
    qcopy(&cameras2->follow.up_target_prev, up);
    clear_u64_value(cameras2->follow.up_vel);
    qcopy(&cameras2->follow.hero_prev, &hero->motion.pos);
    {
        float yaw = hero->motion.rot.f[2];
        float z = hero->motion.pos.f[2];
        follow->hero_coll_moby = 0;
        follow->look_moby = 0;
        follow->coll_bits = 0;
        follow->fade_rate = 0;
        follow->look_frames = 0;
        follow->yaw_hist[4] = yaw;
        follow->yaw_hist[3] = yaw;
        follow->yaw_hist[2] = yaw;
        follow->yaw_hist[1] = yaw;
        follow->ground_moby = 0;
        follow->ground_dz = 0;
        follow->yaw_hist[0] = yaw;
        follow->ground_z = z;
    }
    row = 0;
    if (gCameraDefCountLvl > 0) {
        do {
            int offset = row * 32; /* sizeof(CameraDef) */
            CameraDef *def = (CameraDef *)((char *)camera_descriptors + offset);
            CameraInfo *info = def->info;
            Camera *slot = &gCameraSlotsLvl[row];
            int id;
            slot->def_index = row;
            info->slot = slot;
            slot->hard_cut = 0;
            slot->hit_wall = 0;
            slot->snap = 0;
            slot->unk_82 = -1;
            slot->unk_80 = -1;
            slot->handoff_state = CAMERA_NOT_HANDED_OFF;
            slot->transition_state = CAMERA_TRANSITION_NONE;
            slot->blend_time = -1.0f; /* the switch uses its default */
            slot->priority = info->priority;
            slot->activation = info->activation;
            id = def->id;
            level_camera_present_flags[row] = 1;
            slot->id = id;
            slot->type = find_camera_table_index_by_id((short)id);
            row++;
        } while (row < gCameraDefCountLvl);
    }
    init_camera_system();
    {
        CamBlend *blend = &gCameraLvl.blend;
        TargetLook *look = &gCameraLvl.target_look;
        blend->phase = CAM_BLEND_NONE;
        look->camera = 0;
        *(s32 *)&look->strength = 0;
        look->target = 0;
        look->apply = 0;
    }
}
