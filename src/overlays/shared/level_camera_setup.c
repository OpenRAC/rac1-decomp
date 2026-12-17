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

/* Fills one camera slot per row of the level's camera table, and starts the hero tracking from where the hero
   stands. */
void setup_level_cameras(void) {
    CameraSystem *g = &gCameraLvl;
    CameraSystem *g1;
    CameraFollow *q;
    Vec4 *p1;
    struct Hero *base;
    int i;
    int k;

    g->underwater = 0;
    g->frames = 0;
    follow_cam_turn_blend_weight = 0.75f;
    gCamPostUpdCountLvl = 0;
    for (k = 0; k < CAMERA_SLOT_COUNT; k++) {
        gCameraSlotsLvl[k].hard_cut = 0;
        level_camera_present_flags[k] = 0;
    }
    g1 = &gCameraLvl;
    base = &g_hero;
    q = &g1->follow;
    p1 = &g1->follow.up;
    g1->previous = 0;
    g1->blend.phase = CAM_BLEND_NONE;
    vec_scale_to_length(p1, &base->moby->rot_row2, 1.0f);
    qcopy(&g1->follow.up_target, p1);
    qcopy(&g1->follow.up_target_prev, p1);
    clear_u64_value(g1->follow.up_vel);
    qcopy(&g1->follow.hero_prev, &base->motion.pos);
    {
        float f0 = base->motion.rot.f[2];
        float f1 = base->motion.pos.f[2];
        q->hero_coll_moby = 0;
        q->unkCC = 0;
        q->coll_bits = 0;
        q->fade_rate = 0;
        q->unkD0 = 0;
        q->yaw_hist[4] = f0;
        q->yaw_hist[3] = f0;
        q->yaw_hist[2] = f0;
        q->yaw_hist[1] = f0;
        q->ground_moby = 0;
        q->ground_dz = 0;
        q->yaw_hist[0] = f0;
        q->ground_z = f1;
    }
    i = 0;
    if (gCameraDefCountLvl > 0) {
        do {
            int off = i * 32; /* sizeof(CameraDef) */
            CameraDef *e = (CameraDef *)((char *)camera_descriptors + off);
            CameraInfo *r = e->info;
            Camera *el = &gCameraSlotsLvl[i];
            int h;
            el->def_index = i;
            r->slot = el;
            el->hard_cut = 0;
            el->hit_wall = 0;
            el->snap = 0;
            el->unk82 = -1;
            el->unk80 = -1;
            el->handoff_state = 0;
            el->transition_state = CAMERA_TRANSITION_NONE;
            el->blend_time = -1.0f; /* the switch uses its default */
            el->priority = r->priority;
            el->activation = r->activation;
            h = e->id;
            level_camera_present_flags[i] = 1;
            el->id = h;
            el->type = find_camera_table_index_by_id((short)h);
            i++;
        } while (i < gCameraDefCountLvl);
    }
    init_camera_system();
    {
        CamBlend *b = &gCameraLvl.blend;
        s32 *u = gCameraLvl.unk380;
        b->phase = CAM_BLEND_NONE;
        u[0] = 0;
        u[3] = 0;
        u[1] = 0;
        u[4] = 0;
    }
}
