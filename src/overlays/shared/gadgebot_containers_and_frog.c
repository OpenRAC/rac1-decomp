/*
 * Mobys of the Blarg station (level 6) that Orxon (level 10) and some other levels have too. Starts at 0x002D9548.
 *
 * In this file:
 * - the container (302) that a Gadgebot can come out of, and the pad (303) below it;
 * - infobot_appear, which shows a hidden Infobot;
 * - the frog (827), and its Suck Cannon hooks;
 * - the Gadgebot (857): it follows Clank and does what the hero chooses for it: follow, stay, attack or use;
 * - the iris door (1021);
 * - the holder of an energy sphere (1038) and the sphere (1040);
 * - the volumes that kill who falls into them (1039).
 *
 * The game calls the update functions from the classes of these mobys. The frog and the iris door have their pvars in
 * include/pvars/blarg.h, because src/overlays/l06_blarg/hangar_door_and_gas_vents.c uses them too.
 *
 * In this file, in order:
 *   Container and pad of a Gadgebot: destroy_gadgebot_spawn_container
 *   Frog: frog_update
 *   Suck Cannon hooks of the frog (SuckHooks), called with what the hook of any class gets: update_moby_grab_state
 *   Gadgebot: GadgebotUpdate
 *   Who an enemy goes for when the hero is Clank: consider_moby_target_candidate
 *   Lights of the Gadgebots: draw_gadgebot_group_glow_effects
 *   Iris door: iris_door_update
 *   Energy sphere and its holder: energy_sphere_holder_update
 *   Places where one falls to death: respawn_volume_update
 *   Energy sphere: energy_sphere_update
 */
#include "common.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "overlays/shared/draw_lists.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/candidate_adjacency_masks.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "game/render/partupd.h"
#include "overlays/shared/mine_bomb_and_debris.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "asm_functions/level_06.h"
#include "overlays/shared/space_commando_and_door_lock.h"
#include "overlays/shared/radial_particle_burst.h"
#include "overlays/l06_blarg/hero_idle_and_items.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "enums/cheat.h"
#include "structs/moby_anim.h"
#include "pvars/blarg.h"
#include "pvars/infobot.h"
#include "structs/camera.h"
#include "structs/world_quad.h"
#include "structs/gs_packet.h"
#include "structs/path.h"
#include "structs/hit_response.h"
#include "structs/collision.h"
#include "enums/game_mode.h"
#include "overlays/shared/nanotech_ball_and_suck_cannon.h"
#include "overlays/shared/gadgebot_containers_and_frog.h"
#include "overlays/shared/frame_counts.h"
#include "structs/checkpoint.h"
#include "enums/ground_type.h"
extern char level_moby_killed[];
extern unsigned char saved_mission_state[];
extern Hero g_hero;

extern Moby *g_hero_moby;
extern char voice_pool[];
extern float g_frame_time MACRO_ADDR;

/* ---- Container and pad of a Gadgebot ---- */

/* Moby.state of the container (MOBY_CLASS_GADGEBOT_SPAWN_CONTAINER). */
enum ContainerState { CONTAINER_STARTS = 0, CONTAINER_WAITS = 1, CONTAINER_BROKEN = 2 };

#define CONTAINER_GLOW_PERIOD 150 /* frames */
#define CONTAINER_GLOW_DARK 0x80464646
#define CONTAINER_GLOW_LIGHT 0x80828282
#define CONTAINER_MIDDLE 0.3f /* above Moby.pos */
#define FLASH_COLOR 0x40808080

/*
 * Breaks the container: a sound, six flashes and ten pieces that fly off. They go in all directions and a bit more to
 * one side: the one the hit pushes to, or without a hit away from the hero. It is
 * deleted after 15 ticks.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00297d10.c, FUN_L06_002d8178. */
void destroy_gadgebot_spawn_container(Moby *moby, HitMessage *hit) {
    int i;
    int j;
    float origin[4];
    float push[4]; /* not used */
    float pos[4];
    float vel[4];
    float angle;
    float push_angle;
    float speed;
    Moby *piece;

    Moby_PlaySound(0, 0, moby);
    qcopy(origin, &moby->pos);
    origin[2] += CONTAINER_MIDDLE;
    spawn_twinkle_particle(origin, 1, FLASH_COLOR, 0.3f, 1.01f, 1.075f, 0.05f, 50000.0f);
    for (i = 4; i >= 0; i--) {
        spawn_twinkle_particle(origin, 1, FLASH_COLOR, 0.3f, 1.01f, 1.07f, 0.05f, 50000.0f);
    }
    if (hit != 0) {
        qcopy(push, &hit->push);
    } else {
        FastVecSub(push, &moby->pos, &g_hero_moby->pos);
    }
    for (j = 9; j >= 0; j--) {
        qcopy(pos, &moby->pos);
        pos[0] += randf_sym(0.0f, 0.2f);
        pos[1] += randf_sym(0.0f, 0.2f);
        pos[2] += random_float_between(0.15f, 0.55f);
        angle = random_angle_radians();
        speed = random_float_between(2.0f, 4.5f) * g_frame_time;
        vel[0] = FastCos(angle) * speed;
        vel[1] = FastSin(angle) * speed;
        vel[2] = 0.0f;
        speed = random_float_between(g_frame_time * 0.7f, g_frame_time * 1.5f);
        if (hit != 0) {
            push_angle = fast_atan2(hit->push.f[0], hit->push.f[1]);
            vel[0] += FastCos(push_angle) * speed;
            vel[1] += FastSin(fast_atan2(hit->push.f[0], hit->push.f[1])) * speed;
        } else {
            push_angle = fast_atan2(moby->pos.x - g_hero.motion.pos.f[0], moby->pos.y - g_hero.motion.pos.f[1]);
            vel[0] += FastCos(push_angle) * speed;
            vel[1] += FastSin(push_angle) * speed;
        }
        vel[2] = random_float_between(2.0f, 7.0f) * g_frame_time;
        piece = spawn_spinning_moby_fragment(moby, pos, vel);
        if (piece != 0) {
            piece->scale *= 0.3f;
        }
    }
    moby->collision = 0;
    moby->state = CONTAINER_BROKEN;
    moby->flags |= MOBY_HIDDEN;
    moby->command = scale_ticks(15);
}

/* Makes the container of a Gadgebot, on the place of the Gadgebot. */
Moby *spawn_gadgebot_spawn_container(Moby *owner) {
    Moby *moby = CreateMoby(MOBY_CLASS_GADGEBOT_SPAWN_CONTAINER);
    if (moby != 0) {
        moby->update_dist = 96;
        moby->draw_dist = 96;
        moby->visible = 1;
        *(int *)&moby->rot.x = 0;
        *(int *)&moby->rot.y = 0;
        moby->rot.z = owner->rot.z;
        moby->light = owner->light;
        moby->flags |= MOBY_IS_TARGET;
        qcopy(&moby->pos, &owner->pos);
        moby_build_matrix(moby);
    }
    return moby;
}
extern int blarg_frame_count MACRO_ADDR;

extern void draw_gadgebot_spawn_container(Moby *);

/* The container of a Gadgebot (MOBY_CLASS_GADGEBOT_SPAWN_CONTAINER). It glows on and off until something hits it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_00297d10.c, FUN_L06_002d85a0. */
void gadgebot_spawn_container_update(Moby *moby) {
    HitMessage *hit = MobyGetHitMessage(moby, HIT_FROM_MOBY, 0);
    float middle[4]; /* not used */
    int frame;
    float glow;

    moby->hit_slot = MOBY_NO_HIT;
    switch (moby->state) {
        case CONTAINER_STARTS:
            moby->state = CONTAINER_WAITS;
            break;
        case CONTAINER_WAITS:
            frame = blarg_frame_count;
            glow = (float)(frame % CONTAINER_GLOW_PERIOD) / (float)CONTAINER_GLOW_PERIOD * 2.0f * DEG(180);
            if (glow > DEG(180)) {
                glow -= DEG(360);
            }
            glow = (FastSin(glow) + 1.0f) * 0.5f;
            moby->glow_color = FastTweenColor(CONTAINER_GLOW_DARK, CONTAINER_GLOW_LIGHT, glow);
            if (hit != 0) {
                destroy_gadgebot_spawn_container(moby, hit);
            }
            if (moby->visible != 0) {
                add_late_draw_callback(draw_gadgebot_spawn_container, moby);
            }
            break;
        case CONTAINER_BROKEN:
            qcopy(middle, &moby->pos);
            middle[2] += CONTAINER_MIDDLE;
            if (fast_dec_byte_timer(&moby->command) != 0) {
                DeleteMoby(moby);
            }
            break;
    }
}

/* The shell of the container: its points, and faces with four of them. */
#define CONTAINER_POINTS 57
#define CONTAINER_FACES 42
#define CONTAINER_MIRROR_RANGE 16.0f /* from the camera, in x and y */

extern char blarg_camera_pos[];
extern CameraSystem l06_camera;
extern float gadgebot_container_local_vertices[][4];
extern float gadgebot_container_vertex_normals[][4];
extern float gadgebot_container_transformed_vertices[][4];
extern float gadgebot_container_reflection_uvs[][2];
extern float gadgebot_container_face_positions[][4];
extern float gadgebot_container_face_normals[][4];
extern short gadgebot_container_face_vertex_uv_indices[][8]; /* four times a point and a uv */
extern float gadgebot_container_static_uvs[][2];
extern int gadgebot_container_blend_minuend_selector_gp SDATA(gadgebot_container_blend_minuend_selector_gp);
extern int gadgebot_container_blend_subtrahend_selector_gp SDATA(gadgebot_container_blend_subtrahend_selector_gp);
extern int gadgebot_container_blend_factor_selector_gp SDATA(gadgebot_container_blend_factor_selector_gp);
extern int gadgebot_container_blend_addend_selector_gp SDATA(gadgebot_container_blend_addend_selector_gp);
extern int gadgebot_container_blend_fixed_alpha_gp SDATA(gadgebot_container_blend_fixed_alpha_gp);
extern int gadgebot_container_texture_index_gp SDATA(gadgebot_container_texture_index_gp);
extern int gadgebot_container_quad_color_gp SDATA(gadgebot_container_quad_color_gp);
extern float gadgebot_container_vertex_normal_scale_gp SDATA(gadgebot_container_vertex_normal_scale_gp);

/* transform_vector, inlined: the same code needs it. */
static inline void TransformPoint(float *dst, float *src, float (*m)[4]) {
    transform_vector(dst, src, m);
}

/*
 * Draws the shell of the container, faces that show their back left out. Near the camera it is a mirror: the place in
 * the texture comes from where the way from the camera bounces to. Further away each point has a fixed place in it.
 */
void draw_gadgebot_spawn_container(Moby *moby) {
    WorldQuad quad;
    float matrix[3][4] __attribute__((aligned(16)));
    float pos[4] __attribute__((aligned(16))); /* the last row of matrix */
    float from_camera[4] __attribute__((aligned(16)));
    float face[4] __attribute__((aligned(16)));
    float normal[4] __attribute__((aligned(16)));
    float mirrored[4] __attribute__((aligned(16)));
    int near;
    int i;
    float scale;
    CameraSystem *camera;
    qcopy(matrix[0], &moby->rot_row0);
    qcopy(matrix[1], &moby->rot_row1);
    qcopy(matrix[2], &moby->rot_row2);
    pos[0] = moby->pos.x;
    pos[1] = moby->pos.y;
    pos[2] = moby->pos.z;
    pos[3] = 1.0f;
    near = 0;
    camera = &l06_camera;
    if (absolute_float(camera->pos.f[0] - pos[0]) < CONTAINER_MIRROR_RANGE &&
        absolute_float(camera->pos.f[1] - moby->pos.y) < CONTAINER_MIRROR_RANGE) {
        near = 1;
    }
    if (near) {
        float *uv = &gadgebot_container_reflection_uvs[0][0];
        for (i = 0; i < CONTAINER_POINTS; i++) {
            transform_vector(gadgebot_container_transformed_vertices[i], gadgebot_container_local_vertices[i], matrix);
            FastVecSub(from_camera, gadgebot_container_transformed_vertices[i], blarg_camera_pos);
            vec_scale_to_length(from_camera, from_camera, 1.0f);
            transform_vector(normal, gadgebot_container_vertex_normals[i], matrix);
            vec_scale_to_length(normal, normal, gadgebot_container_vertex_normal_scale_gp);
            scale = FastVecDot(normal, from_camera);
            FastVecScale(mirrored, normal, scale + scale);
            FastVecSub(mirrored, from_camera, mirrored);
            vec_scale_to_length(mirrored, mirrored, 1.0f);
            mirrored[2] += 1.0f;
            scale = square_root(mirrored[2] + mirrored[2]);
            uv[0] = mirrored[0] / (scale + scale) + 0.5f;
            uv[1] = mirrored[1] / (scale + scale) + 0.5f;
            uv += 2;
        }
    } else {
        for (i = 0; i < CONTAINER_POINTS; i++) {
            transform_vector(gadgebot_container_transformed_vertices[i], gadgebot_container_local_vertices[i], matrix);
        }
    }
    quad.tex0 = GetEffectTex(gadgebot_container_texture_index_gp);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = (long)gadgebot_container_blend_minuend_selector_gp |
                 (long)gadgebot_container_blend_subtrahend_selector_gp << 2 |
                 (long)gadgebot_container_blend_factor_selector_gp << 4 |
                 (long)gadgebot_container_blend_addend_selector_gp << 6 |
                 (long)gadgebot_container_blend_fixed_alpha_gp << 32;
    quad.clamp = 0;
    quad.color[3] = gadgebot_container_quad_color_gp;
    quad.color[2] = gadgebot_container_quad_color_gp;
    quad.color[1] = gadgebot_container_quad_color_gp;
    quad.color[0] = gadgebot_container_quad_color_gp;
    i = 0;
    do {
        float *center = face;
        TransformPoint(center, gadgebot_container_face_positions[i], matrix);
        FastVecSub(from_camera, center, blarg_camera_pos);
        vec_scale_to_length(from_camera, from_camera, 1.0f);
        transform_vector_by_basis(center, gadgebot_container_face_normals[i], matrix); /* from here on its normal */
        if (!(0.0f < FastVecDot(from_camera, center))) {
            short *corner = gadgebot_container_face_vertex_uv_indices[i];
            int j;
            for (j = 0; j < 4; j++, corner += 2) {
                short point = corner[0];
                qcopy(quad.corner[j], gadgebot_container_transformed_vertices[point]);
                if (near) {
                    quad.uv[j][0] = gadgebot_container_reflection_uvs[point][0];
                    quad.uv[j][1] = gadgebot_container_reflection_uvs[point][1];
                } else {
                    quad.uv[j][0] = gadgebot_container_static_uvs[corner[1]][0];
                    quad.uv[j][1] = gadgebot_container_static_uvs[corner[1]][1];
                }
            }
            draw_world_quad(&quad, 0, 0);
        }
        i++;
    } while (i < CONTAINER_FACES);
}

/* Makes the pad below the container of a Gadgebot. Its parent is the Gadgebot. */
Moby *spawn_gadgebot_pad(Moby *owner) {
    Moby *moby = CreateMoby(MOBY_CLASS_GADGEBOT_SPAWN_PAD);
    if (moby != 0) {
        moby->draw_dist = 96;
        moby->visible = 1;
        moby->update_dist = 0;
        *(int *)&moby->rot.x = 0;
        *(int *)&moby->rot.y = 0;
        moby->rot.z = owner->rot.z;
        moby->light = owner->light;
        moby->parent = owner;
        qcopy(&moby->pos, &owner->pos);
        moby_build_matrix(moby);
    }
    return moby;
}

/* The pad (MOBY_CLASS_GADGEBOT_SPAWN_PAD). It glows as the container does until the Gadgebot is out, then goes dark. */
void gadgebot_spawn_pad_update(Moby *moby) {
    Moby *gadgebot = moby->parent;
    if (gadgebot != 0 && gadgebot->state < GADGEBOT_WANDERS) {
        int frame = blarg_frame_count;
        float glow = (float)(frame % CONTAINER_GLOW_PERIOD) / (float)CONTAINER_GLOW_PERIOD * 2.0f * DEG(180);
        if (glow > DEG(180)) {
            glow -= DEG(360);
        }
        glow = (FastSin(glow) + 1.0f) * 0.5f;
        moby->glow_color = FastTweenColor(CONTAINER_GLOW_DARK, CONTAINER_GLOW_LIGHT, glow);
    } else {
        moby->glow_color = FastTweenColor(moby->glow_color, CONTAINER_GLOW_DARK, 0.1f);
    }
}

/* Shows a hidden Infobot (crates_and_veldin_ship.c), which then waits until somebody takes it. */
void infobot_appear(Moby *moby) {
    moby->state = INFOBOT_WAITS;
    moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    start_infobot_sparkles(moby);
}

/* ---- Frog ---- */

enum FrogAnim {
    FROG_ANIM_STANDS = 0,
    FROG_ANIM_LANDS = 3,
    FROG_ANIM_WALKS = 4,
    FROG_ANIM_BITES = 5,
    FROG_ANIM_AT_EDGE = 6
};

#define FROG_BITE_DIST 2.0f
#define FROG_RADIUS 0.3f

#define FROG_PLAY(moby, anim, from, blend)                   \
    if ((moby)->next_seq != (anim)) {                        \
        MobyBlendAnimation((moby), (anim), (from), (blend)); \
    }

extern int l06_frog_updates_disabled SDATA(l06_frog_updates_disabled);
extern int frog_look_turn_count SDATA(frog_look_turn_count);
extern unsigned char blarg_frog_suck_anims[16] SDATA(blarg_frog_suck_anims); /* SuckRecord.anims */
extern int blarg_game_mode MACRO_ADDR;
extern int blarg_rotated_map_transform_enabled MACRO_ADDR;
extern float g_frame_time_sq MACRO_ADDR;
extern CollisionHit blarg_coll_hit;
extern LevelPath *blarg_paths[];
extern Moby *blarg_mobys MACRO_ADDR;
extern f32 blarg_zero_vec[] MACRO_ADDR;
extern u8 hero_vehicle_mode[];
extern int truncate_float_to_s32(float);

extern void update_frog_health_respawn_and_target(Moby *);
extern void frog_break_crate(Moby *);
extern void frog_probe_ground(Moby *);
extern void frog_turn_toward(Moby *, float *, float *);
extern void move_frog_with_collision_resolution(Moby *, void *, int, float, float);
extern void frog_spawn_death_sparks(Moby *, Vec4 *);
extern void frog_spawn_fire_sparks(Moby *);
/* The headers have these with other types or another order. */
extern int process_moby_suck_cannon_suction_r(Moby *, void *, void *) __asm__("func_L00_002DCDA8");

/*
 * The frog (MOBY_CLASS_FROG) of the Blarg station and of Orxon. It walks on slopes and turns with them. It wanders near
 * its home, chases what it sees and bites, and a Taunter can call it. Some start in a crate, some wait far away and
 * come along a path when the hero is near, some are let out by something else (starts_hidden).
 */
void frog_update(Moby *m) {
    float A[4] __attribute__((aligned(16)));
    float B[4] __attribute__((aligned(16)));
    float C[4] __attribute__((aligned(16)));
    float D[4] __attribute__((aligned(16)));
    FrogVars *d;
    Moby *target;
    int mode;

    d = (FrogVars *)m->pvars;
    if (l06_frog_updates_disabled != 0) {
        return;
    }
    /* Hidden in scenes, and only there on the visit it belongs to. */
    mode = blarg_game_mode;
    if (mode == GAME_MODE_CUTSCENE && ((m->flags ^ MOBY_HIDDEN) & MOBY_HIDDEN)) {
        d->hidden_by_scene = 1;
        m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
    } else if (mode == GAME_MODE_PLAY && d->hidden_by_scene != 0) {
        d->hidden_by_scene = 0;
        m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    }
    if (m->state != FROG_IN_SUCK_CANNON) {
        if (blarg_rotated_map_transform_enabled != 0) {
            if (d->second_visit == 0) {
                return;
            }
        } else {
            if (d->second_visit != 0) {
                return;
            }
        }
    }
    apply_big_head_cheat(m, 1, &d->scale, 2.1f);
    update_frog_health_respawn_and_target(m);
    if (m->visible != 0 && fast_vec_dist(&m->pos, blarg_camera_pos) < 14.0f) {
        set_ground_height_band(m);
        m->shadow_range = 11;
    }
    target = d->lock.moby;
    switch (m->state) {
        /* Once: its values. It is in a crate, hidden, at the start of a path, or wanders. */
        case FROG_STARTS: {
            float edge_dist;
            int count = frog_look_turn_count;
            int lives = d->lives;
            d->look_turn = count % 8;
            frog_look_turn_count = count + 1;
            if (lives != 0) {
                m->bolts = m->bolts / lives; /* each life drops its part */
            }
            m->flags |= MOBY_OWN_MATRIX;
            d->info.look_range = truncate_float_to_s32(8.0f);
            d->info.look_height = truncate_float_to_s32(0.4f * 8.0f);
            qcopy(&d->home, &m->pos);
            qcopy(&d->wander_goal, &m->pos);
            qcopy(&d->placed_rot, &m->rot);
            d->path_point = 0;
            edge_dist = random_float_between(0.5f, 3.0f);
            d->knock.gravity = g_frame_time_sq * 20.0f;
            d->knock.height = 0;
            d->knock.drag = 0;
            d->knock.radius = 512;
            d->edge_dist = edge_dist;
            d->glow_angle = random_angle_radians();
            d->suck.anims = blarg_frog_suck_anims;
            d->info.wrench_sound = 1;
            if (d->in_crate != 0) {
                Moby *crate;
                m->state = FROG_IN_CRATE;
                crate = CreateMoby(MOBY_CLASS_BOLT_CRATE);
                d->crate = crate;
                if (crate == 0) {
                    DeleteMoby(m);
                    return;
                }
                crate->light = m->light;
                d->crate->flags |= MOBY_TAKES_HITS | MOBY_NO_UPDATE;
                {
                    Moby *placed = d->crate;
                    qcopy(&placed->pos, &m->pos);
                    qcopy(&placed->rot, &m->rot);
                    placed->draw_dist = 64;
                }
                d->crate->visible = 1;
                moby_build_matrix(d->crate);
                m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            } else if (d->starts_hidden != 0) {
                m->state = FROG_WAITS_HIDDEN;
                m->collision = 0;
                m->flags = (m->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & (0xFFFF & ~MOBY_IS_TARGET);
            } else if (d->walk_path >= 0) {
                m->state = FROG_WAITS_ON_PATH;
                if (m->next_seq != FROG_ANIM_STANDS) {
                    MobyBlendAnimation(m, FROG_ANIM_STANDS, 0, 0);
                }
            } else {
                m->state = FROG_WANDERS;
                if (m->next_seq != FROG_ANIM_WALKS) {
                    MobyBlendAnimation(m, FROG_ANIM_WALKS,
                                       random_integer_below(m->pclass->seqs[FROG_ANIM_WALKS]->nframes), 0);
                }
            }
            break;
        }
        /* Comes out when a target is within 4. */
        case FROG_IN_CRATE:
            if (vec_distance_xy(&m->pos, &target->pos) < 4.0f) {
                m->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                frog_break_crate(m);
                m->state = FROG_WANDERS;
                if (m->next_seq != FROG_ANIM_WALKS) {
                    MobyBlendAnimation(m, FROG_ANIM_WALKS, 0, scale_ticks(5));
                }
            }
            break;
        /* Turns to its target until the hero is near enough. */
        case FROG_WAITS_ON_PATH:
            FastVecSub(A, &target->pos, &m->pos);
            frog_probe_ground(m);
            frog_turn_toward(m, blarg_coll_hit.normal.f, A);
            if (vec_distance_xy(&g_hero.motion.pos, &m->pos) < d->wake_dist) {
                m->state = FROG_FOLLOWS_PATH;
                if (m->next_seq != FROG_ANIM_WALKS) {
                    MobyBlendAnimation(m, FROG_ANIM_WALKS, 0, scale_ticks(5));
                }
            }
            break;
        /* Walks from point to point. From the last one but one it jumps to the last, which is its home from then on. */
        case FROG_FOLLOWS_PATH: {
            LevelPath *path;
            int count;
            qcopy(B, &blarg_paths[d->walk_path]->points[d->path_point]);
            FastVecSub(A, B, &m->pos);
            frog_probe_ground(m);
            frog_turn_toward(m, blarg_coll_hit.normal.f, A);
            vec_scale_to_length(C, &m->rot_row0, d->speed * g_frame_time);
            move_frog_with_collision_resolution(m, C, 0, FROG_RADIUS, FROG_RADIUS);
            transform_vector_by_basis(A, A, &m->rot_row0);
            if (vector_length_xy(A) < 0.5f) {
                float speed;
                float dist;
                path = blarg_paths[d->walk_path];
                count = path->count;
                if (d->path_point < count - 2) {
                    d->path_point = d->path_point + 1;
                    return;
                }
                qcopy(&d->home, &path->points[count - 1]);
                qcopy(&d->wander_goal, &d->home);
                dist = vec_distance_xy(&m->pos, &d->home);
                speed = dist / (float)scale_ticks(30);
                d->knock.speed = speed;
                d->knock.rise_speed = get_jump_rise_speed(&m->pos, &d->home, 0, speed, -d->knock.gravity);
                d->knock.unk_3D = 3;
                d->knock.flags = KNOCK_NO_TURN | 1;
                InitKnockback(m, &d->knock, fast_atan2(d->home.x - m->pos.x, d->home.y - m->pos.y), 2, 1, 0);
                m->state = FROG_JUMPS;
            }
            break;
        }
        /* Until it lands. */
        case FROG_JUMPS:
            set_vector_unit_z(A);
            frog_turn_toward(m, A, d->knock.velocity.f);
            if (step_moby_motion(m, &d->knock) & KNOCK_HIT_GROUND) {
                m->state = FROG_LANDS;
                if (m->next_seq != FROG_ANIM_LANDS) {
                    MobyBlendAnimation(m, FROG_ANIM_LANDS, 0, 1);
                }
                m->anim_time = 1.0f;
                m->pos.z = probe_ground_height(&m->pos, 0, 0.5f);
            }
            break;
        /* Until it lands, or falls out of the level. */
        case FROG_FALLS: {
            int moved = step_moby_motion(m, &d->knock);
            if (moved & KNOCK_HIT_GROUND) {
                m->state = FROG_LANDS;
                if (m->next_seq != FROG_ANIM_LANDS) {
                    MobyBlendAnimation(m, FROG_ANIM_LANDS, 0, 1);
                }
                m->anim_time = 1.0f;
                m->pos.z = probe_ground_height(&m->pos, 0, 0.5f);
            } else if (moved & (KNOCK_LOST | KNOCK_NEVER)) {
                SetDeathBits(m, 0, -1);
                DeleteMoby(m);
                return;
            }
            break;
        }
        /* Then it wanders. */
        case FROG_LANDS:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                m->state = FROG_WANDERS;
                if (m->next_seq != FROG_ANIM_WALKS) {
                    MobyBlendAnimation(m, FROG_ANIM_WALKS, 0, scale_ticks(5));
                }
            }
            break;
        /* From one place near its home to another. Chases a target it sees, or answers a taunt. */
        case FROG_WANDERS:
            if (m->visible != 0) {
                if (fast_vec_dist(&m->pos, &d->wander_goal) < 0.05f || fast_dec_timer(&d->wander_timer) != 0) {
                    float angle = random_angle_radians();
                    float dist = random_float_between(0.5f, 2.0f);
                    A[0] = FastCos(angle) * dist;
                    A[1] = FastSin(angle) * dist;
                    A[2] = 0.0f;
                    FastVecAdd(&d->wander_goal, &d->home, A);
                    d->wander_timer = scale_ticks(truncate_float_to_s32(random_float_between(45.0f, 75.0f)));
                }
                FastVecSub(C, &d->wander_goal, &m->pos);
                frog_probe_ground(m);
                frog_turn_toward(m, blarg_coll_hit.normal.f, C);
                vec_scale_to_length(B, &m->rot_row0, d->speed * g_frame_time);
                move_frog_with_collision_resolution(m, B, 1, FROG_RADIUS, FROG_RADIUS);
            }
            if (d->lock.result != LOCK_NONE && random_integer_below(9) == 0) {
                d->turn_offset = random_float_between(-d->turn_range, d->turn_range) * DEG_TO_RAD;
                m->state = FROG_CHASES;
                if (m->next_seq != FROG_ANIM_WALKS) {
                    MobyBlendAnimation(m, FROG_ANIM_WALKS, 0, 0);
                }
            } else if (d->taunt_timer != 0) {
                d->turn_offset = random_float_between(-d->turn_range, d->turn_range) * DEG_TO_RAD;
                m->state = FROG_IS_TAUNTED;
                if (m->next_seq != FROG_ANIM_WALKS) {
                    MobyBlendAnimation(m, FROG_ANIM_WALKS, 0, 0);
                }
            }
            break;
        /* Walks to the target, a bit to one side, and bites when it is near. Goes home without one. */
        case FROG_CHASES: {
            float angle = FastAddRots(fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y), d->turn_offset);
            B[0] = FastCos(angle);
            B[1] = FastSin(angle);
            B[2] = 0.0f;
            frog_probe_ground(m);
            frog_turn_toward(m, blarg_coll_hit.normal.f, B);
            vec_scale_to_length(A, &m->rot_row0, d->speed * g_frame_time);
            move_frog_with_collision_resolution(m, A, 1, FROG_RADIUS, FROG_RADIUS);
            if (vec_distance_xy(&m->pos, &target->pos) < FROG_BITE_DIST) {
                m->state = FROG_BITES;
                if (m->next_seq != FROG_ANIM_BITES) {
                    MobyBlendAnimation(m, FROG_ANIM_BITES, 4, scale_ticks(10));
                }
            } else if (d->lock.result == LOCK_NONE) {
                m->state = FROG_GOES_HOME;
            }
            break;
        }
        /* The same to the Taunter, but its edge stops it. */
        case FROG_IS_TAUNTED: {
            int at_edge;
            float angle = FastAddRots(fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y), d->turn_offset);
            qcopy(C, &m->pos);
            B[0] = FastCos(angle);
            B[1] = FastSin(angle);
            B[2] = 0.0f;
            at_edge = 0;
            frog_probe_ground(m);
            frog_turn_toward(m, blarg_coll_hit.normal.f, B);
            vec_scale_to_length(A, &m->rot_row0, d->speed * g_frame_time);
            move_frog_with_collision_resolution(m, A, 1, FROG_RADIUS, FROG_RADIUS);
            if (find_path_crossing(d->edge_path, &m->pos, &target->pos, D) != 0 &&
                fast_vec_dist(&m->pos, D) < d->edge_dist) {
                at_edge = 1;
            }
            if (d->taunt_timer == 0) {
                m->state = FROG_GOES_HOME;
            } else if (at_edge) {
                m->state = FROG_AT_EDGE;
                if (m->next_seq != FROG_ANIM_AT_EDGE) {
                    MobyBlendAnimation(m, FROG_ANIM_AT_EDGE, 0, scale_ticks(10));
                }
            } else if (vec_distance_xy(&m->pos, &target->pos) < FROG_BITE_DIST) {
                m->state = FROG_BITES;
                if (m->next_seq != FROG_ANIM_BITES) {
                    MobyBlendAnimation(m, FROG_ANIM_BITES, 0, scale_ticks(10));
                }
            }
            break;
        }
        /* One round of the animation, then it tries again. */
        case FROG_AT_EDGE:
            if (m->anim_flags & MOBY_ANIM_LOOPED) {
                m->state = FROG_IS_TAUNTED;
                if (m->next_seq != FROG_ANIM_WALKS) {
                    MobyBlendAnimation(m, FROG_ANIM_WALKS, 0, scale_ticks(20));
                }
            }
            break;
        /* Leaps from frame 10 to 15 and hurts what is near. Then it chases when the target is out of reach. */
        case FROG_BITES: {
            float frame;
            B[0] = FastCos(fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y));
            B[1] = FastSin(fast_atan2(target->pos.x - m->pos.x, target->pos.y - m->pos.y));
            B[2] = 0.0f;
            frog_turn_toward(m, &m->rot_row2.x, B);
            frame = get_moby_anim_frame(m);
            if (m->seq == m->next_seq && frame >= 10.0f && frame <= 15.0f &&
                g_hero.state.current != HERO_STATE_CLANK_ATTACK) {
                vec_scale_to_length(A, &m->rot_row0, (d->speed + d->speed) * g_frame_time);
                move_frog_with_collision_resolution(m, A, 1, FROG_RADIUS, FROG_RADIUS);
                hit_mobys_around_moby_point(m, 0.333f, 1.0f, 1.0f, 0, 1, 0, 1, 0);
                return;
            }
            if ((m->anim_flags & MOBY_ANIM_LOOPED) && vec_distance_xy(&m->pos, &target->pos) > FROG_BITE_DIST) {
                m->state = FROG_CHASES;
                if (m->next_seq != FROG_ANIM_WALKS) {
                    MobyBlendAnimation(m, FROG_ANIM_WALKS, 0, scale_ticks(10));
                }
            }
            break;
        }
        /* Walks home, then wanders. On the way it still reacts to a target and to a taunt. */
        case FROG_GOES_HOME:
            FastVecSub(B, &d->home, &m->pos);
            frog_probe_ground(m);
            frog_turn_toward(m, blarg_coll_hit.normal.f, B);
            vec_scale_to_length(A, &m->rot_row0, d->speed * g_frame_time);
            move_frog_with_collision_resolution(m, A, 1, FROG_RADIUS, FROG_RADIUS);
            if (vec_distance_xy(&m->pos, &d->home) < 2.0f) {
                m->state = FROG_WANDERS;
                if (m->next_seq != FROG_ANIM_WALKS) {
                    MobyBlendAnimation(m, FROG_ANIM_WALKS, 0, scale_ticks(10));
                }
            } else if (d->lock.result != LOCK_NONE) {
                m->state = FROG_CHASES;
            } else if (d->taunt_timer != 0) {
                m->state = FROG_IS_TAUNTED;
            }
            break;
        /* The Suck Cannon has it. When that is over it wanders. */
        case FROG_IN_SUCK_CANNON:
            if (CarriedMobyUpdate(m, &d->knock) != 0) {
                m->state = FROG_WANDERS;
                if (m->next_seq != FROG_ANIM_STANDS) {
                    MobyBlendAnimation(m, FROG_ANIM_STANDS, 0, scale_ticks(10));
                }
                d->suck.state = SUCK_FREE;
            }
            break;
    }
}
extern f32 frog_glow_phase_rate_degrees_gp SDATA(frog_glow_phase_rate_degrees_gp);
extern int frog_glow_color_start_gp SDATA(frog_glow_color_start_gp);
extern int frog_glow_color_end_gp SDATA(frog_glow_color_end_gp);

/*
 * What a frog does in every frame: takes hits (its crate too), dies or comes back hidden while it has lives left,
 * glows, and looks for a target. For Clank that is the hero or a Gadgebot, in every eighth frame; for others
 * FindNearestEligibleMoby looks. Without a target `lock.moby` is the hero and `lock.result` LOCK_NONE.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00297d10.c, FUN_L06_002e94f0. */
void update_frog_health_respawn_and_target(Moby *moby) {
    FrogVars *vars;
    HitMessage *hit;
    int result;
    float damage;
    int response;

    vars = (FrogVars *)moby->pvars;
    vars->info.aim_height = moby->rot_row2.z * 0.25f;
    if (vars->crate != 0) {
        hit = MobyGetHitMessage(vars->crate, HIT_HURTS_ENEMIES, 0);
        if (hit != 0 && (hit->source == 0 || ((Moby *)hit->source)->oclass != MOBY_CLASS_TAUNTER)) {
            frog_spawn_death_sparks(moby, (Vec4 *)blarg_zero_vec);
            frog_break_crate(moby);
            SetDeathBits(moby, 0, -1);
            goto remove;
        }
    }
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != FROG_CANNOT_BE_HURT) {
        vars->info.health = vars->info.health - damage;
        if (vars->info.health <= 0.0f) {
            response = HIT_KILLS;
        }
        switch (response) {
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                SetDeathBits(moby, 0, -1);
                frog_spawn_death_sparks(moby, &hit->push);
                if (vars->knock.burns == 1) {
                    frog_spawn_fire_sparks(moby);
                    vars->knock.burns = 0;
                }
                Moby_PlaySound(3, 0, moby);
                if (vars->crate != 0) {
                    frog_break_crate(moby);
                }
                if (vars->lives == 0) {
                remove:
                    DeleteMoby(moby);
                    return;
                }
                vars->lives = vars->lives - 1;
                vars->info.health = vars->info.max_health;
                qcopy(&moby->pos, &vars->home);
                moby->state = FROG_WAITS_HIDDEN;
                moby->collision = 0;
                moby->flags = (moby->flags & ~MOBY_IS_TARGET) | (MOBY_HIDDEN | MOBY_NO_ANIM);
                break;
            case HIT_NOTHING:
            case HIT_THROWS:
            case HIT_IGNORED:
                break;
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    vars->glow_angle = FastAddRots(vars->glow_angle, (frog_glow_phase_rate_degrees_gp)*DEG_TO_RAD * g_frame_time);
    moby->glow_color =
        FastTweenColor((frog_glow_color_start_gp), (frog_glow_color_end_gp), (FastSin(vars->glow_angle) + 1.0f) * 0.5f);
    if (vars->info.taunter != 0) {
        vars->taunt_timer = truncate_float_to_s32(scale_frames(random_float_between(180.0f, 240.0f)));
        vars->info.taunter = 0;
    }
    FastDecTimer(&vars->taunt_timer);
    if (vars->taunt_timer != 0) {
        vars->sight_now = vars->sight + 6.0f;
    } else {
        vars->sight_now = vars->sight;
    }
    if (vars->prey != -1) {
        Moby *target = &blarg_mobys[vars->prey];
        vars->lock.result = LOCK_DECOY;
        vars->lock.moby = target;
        qcopy(&vars->lock.pos, &target->pos);
    } else if (hero_vehicle_mode[0] == HERO_AS_CLANK) {
        if (blarg_frame_count % 8 == vars->look_turn) {
            select_hero_or_gadgebot_target(moby, &vars->lock.moby, vars->sight_now);
            if (vars->lock.moby == 0) {
                vars->lock.result = LOCK_NONE;
            } else {
                LevelPath *path = blarg_paths[vars->target_path];
                /* It sees a Gadgebot only from as near as it bites. */
                if (point_in_path_xy(&vars->lock.moby->pos, path->points, path->count) == 0 ||
                    (vars->lock.moby->oclass == MOBY_CLASS_GADGEBOT_857 &&
                     FROG_BITE_DIST < vec_distance_xy(&moby->pos, &vars->lock.moby->pos))) {
                    vars->lock.moby = 0;
                    vars->lock.result = LOCK_NONE;
                } else {
                    vars->lock.result = LOCK_HERO;
                }
            }
        }
    } else {
        TargetLock *lock = &vars->lock;
        LevelPath *path = blarg_paths[vars->target_path];
        if (FindNearestEligibleMoby(vars->sight_now, moby, lock, 0, 0, path->points, path->count) != LOCK_NONE) {
            if (vars->sight_now < vec_distance_xy(&vars->home, &lock->pos) ||
                3.0f < absolute_float(moby->pos.z - vars->lock.pos.f[2])) {
                vars->lock.result = LOCK_NONE;
            }
        }
    }
    if (vars->lock.moby == 0) {
        vars->lock.moby = g_hero_moby;
    }
}

extern float frog_facing_rotation_blend_factor_gp SDATA(frog_facing_rotation_blend_factor_gp);

/* Turns a frog a bit more so that `up` is its up, and it looks along `ahead` as far as the ground lets it. */
void frog_turn_toward(Moby *moby, float *up, float *ahead) {
    float dist;
    float now[4], goal[4], up_1[4], front[4], above[4], frame[3][4];
    vec_scale_to_length(up_1, up, 1.0f);
    dist = FastVecDot(up_1, ahead);
    vec_scale_to_length(above, up_1, dist);
    FastVecSub(front, ahead, above);
    vec_scale_to_length(front, front, 1.0f);
    qcopy(frame[2], up_1);
    qcopy(frame[0], front);
    FastVecCross(frame[1], frame[0], frame[2]);
    extract_matrix_rotation_quaternion(now, &moby->rot_row0);
    extract_matrix_rotation_quaternion(goal, frame);
    quaternion_nlerp(now, now, goal, frog_facing_rotation_blend_factor_gp);
    quaternion_to_rotation_basis(now, &moby->rot_row0);
}

/* Looks for the ground from 1 above to 1 below a frog, along its own up. blarg_coll_hit has it afterwards. */
void frog_probe_ground(Moby *moby) {
    float below[4];
    float above[4];
    float offset[4];
    qcopy(above, &moby->pos);
    vec_scale_to_length(offset, &moby->rot_row2, 1.0f);
    FastVecAdd(above, above, offset);
    qcopy(below, &moby->pos);
    vec_scale_to_length(offset, &moby->rot_row2, -1.0f);
    FastVecAdd(below, below, offset);
    coll_line(above, below, COLL_NO_SHAPES, 0, 0);
}

extern char blarg_coll_hit_point[];
extern char blarg_coll_resolved_pos[];

/*
 * Moves a frog by `step` and out of what it touches. It is a ball with `radius` whose middle is `height` above
 * Moby.pos, along its own up; each step also presses it down onto the ground. With `use_path` it stays 0.5 away from
 * its edge path.
 * Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/entities/00297d10.c, FUN_L06_002e9b60.
 */
void move_frog_with_collision_resolution(Moby *moby, void *step, int use_path, float height, float radius) {
    float from[4];
    float to[4];
    float middle[4];
    float down[4];
    int i;

    vec_scale_to_length(middle, &moby->rot_row2, height);
    vec_scale_to_length(down, middle, -g_frame_time);
    FastVecAdd(step, step, down);
    qcopy(from, &moby->pos);
    FastVecAdd(from, from, middle);
    FastVecAdd(&moby->pos, &moby->pos, step);
    FastVecAdd(to, &moby->pos, middle);

    if (radius < FastVecLength(step) && coll_line(from, to, 0, moby, 0) != 0) {
        qcopy(to, blarg_coll_hit_point);
        FastVecSub(&moby->pos, to, middle);
    }
    for (i = 0; i < 6; i++) {
        if (coll_sphere(to, radius, COLL_MOVES, moby) != 0) {
            qcopy(to, blarg_coll_resolved_pos);
            FastVecSub(&moby->pos, to, middle);
        } else {
            break;
        }
    }
    if (use_path != 0) {
        push_point_out_of_path(((FrogVars *)moby->pvars)->edge_path, 0.5f, &moby->pos, &moby->pos);
    }
}

typedef u32 u128_EB360 __attribute__((mode(TI), aligned(16)));

/* Breaks the crate that a frog is in: 4 pieces of one kind and 8 of two others fly up, and it is deleted.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00297d10.c, FUN_L06_002e9f30. */
void frog_break_crate(Moby *moby) {
    float origin[4];
    float vel[4];
    float pos[4];
    float offset[4];
    FrogVars *vars;
    int i;
    int j;

    vars = (FrogVars *)moby->pvars;
    vars = (struct FrogVars *)moby->pvars;
    Moby_PlaySound(4, 0, moby);
    qcopy(origin, &moby->pos);
    origin[2] = origin[2] + 0.5f;
    for (i = 3; i >= 0; i--) {
        float speed = random_float_between(1.0f, 4.0f) * g_frame_time;
        *(u128_EB360 *)offset = 0;
        offset[0] = random_float_between(-0.625f, 0.625f);
        offset[1] = random_float_between(-0.625f, 0.625f);
        offset[2] = random_float_between(0.0f, 1.25f);
        *(u128_EB360 *)pos = *(u128_EB360 *)offset;
        vec_scale_to_length(vel, pos, speed);
        FastVecAdd(pos, pos, origin);
        spawn_crate_debris(vars->crate, vel, pos, blarg_zero_vec, MOBY_CLASS_CRATE_FRAGMENT_357, 0, 0.3f, 0.6f);
    }
    for (j = 7; j >= 0; j--) {
        float speed = random_float_between(1.0f, 4.0f) * g_frame_time;
        *(u128_EB360 *)offset = 0;
        offset[0] = random_float_between(-0.625f, 0.625f);
        offset[1] = random_float_between(-0.625f, 0.625f);
        offset[2] = random_float_between(0.0f, 1.25f);
        *(u128_EB360 *)pos = *(u128_EB360 *)offset;
        vec_scale_to_length(vel, pos, speed);
        FastVecAdd(pos, pos, origin);
        spawn_crate_debris(vars->crate, vel, pos, blarg_zero_vec,
                           random_integer_below(2) + MOBY_CLASS_CRATE_FRAGMENT_358, 0, 0.5f, 0.7f);
    }
    DeleteMoby(vars->crate);
    vars->crate = 0;
}
extern s32 frog_death_spark_burst_count SDATA(frog_death_spark_burst_count);
extern s32 frog_death_sparks_per_burst SDATA(frog_death_sparks_per_burst);
extern f32 frog_death_spark_burst_position_jitter_bound SDATA(frog_death_spark_burst_position_jitter_bound);
extern f32 frog_death_spark_position_jitter_bound SDATA(frog_death_spark_position_jitter_bound);
extern f32 frog_death_spark_velocity_jitter_bound SDATA(frog_death_spark_velocity_jitter_bound);
extern f32 frog_death_spark_horizontal_speed_min SDATA(frog_death_spark_horizontal_speed_min);
extern f32 frog_death_spark_horizontal_speed_max SDATA(frog_death_spark_horizontal_speed_max);
extern f32 frog_death_spark_vertical_speed_min SDATA(frog_death_spark_vertical_speed_min);
extern f32 frog_death_spark_vertical_speed_max SDATA(frog_death_spark_vertical_speed_max);
extern f32 frog_death_spark_gravity SDATA(frog_death_spark_gravity);
extern f32 blarg_frog_spark_start_size SDATA(blarg_frog_spark_start_size);
extern f32 blarg_frog_spark_end_size SDATA(blarg_frog_spark_end_size);
extern s32 frog_death_spark_start_color_a SDATA(frog_death_spark_start_color_a);
extern s32 frog_death_spark_end_color_a SDATA(frog_death_spark_end_color_a);
extern s32 frog_death_spark_start_color_b SDATA(frog_death_spark_start_color_b);
extern s32 frog_death_spark_end_color_b SDATA(frog_death_spark_end_color_b);
extern s32 frog_death_spark_in_ticks_base SDATA(frog_death_spark_in_ticks_base);
extern s32 frog_death_spark_out_ticks_base SDATA(frog_death_spark_out_ticks_base);
extern s32 frog_death_spark_random_ticks_base SDATA(frog_death_spark_random_ticks_base);
extern f32 frog_death_spark_push_scale_max SDATA(frog_death_spark_push_scale_max);

/* Throws bursts of sparks from around a frog that dies: each burst goes its own way up and a bit along `dir`, and its
   sparks have their own sizes, colours and times.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay/entities/00297d10.c, FUN_L06_002ea198. */
void frog_spawn_death_sparks(Moby *moby, Vec4 *dir) {
    Vec4 pos;
    Vec4 vel;
    Vec4 accel;
    int i;
    int j;

    for (i = 0; i < frog_death_spark_burst_count; i++) {
        float angle;
        float speed;
        float rise;
        Vec4 *dst;
        Vec4 *origin;
        origin = &moby->pos;
        dst = &pos;
        qcopy_nc(dst, origin);
        add_random_offset_to_vector_xyz(&pos, frog_death_spark_burst_position_jitter_bound);
        pos.f[2] += 0.25f;
        angle = random_angle_radians();
        speed = random_float_between(frog_death_spark_horizontal_speed_min, frog_death_spark_horizontal_speed_max);
        rise = random_float_between(frog_death_spark_vertical_speed_min, frog_death_spark_vertical_speed_max);
        FastVecScale(&vel, dir, random_float_between(0.0f, frog_death_spark_push_scale_max) * g_frame_time);
        vel.f[0] += FastCos(angle) * (speed * g_frame_time);
        vel.f[1] += FastSin(angle) * (speed * g_frame_time);
        vel.f[2] += rise * g_frame_time;
        qcopy(&accel, &vel);
        accel.f[2] -= frog_death_spark_gravity * g_frame_time_sq * (float)scale_ticks(frog_death_spark_out_ticks_base);
        for (j = 0; j < frog_death_sparks_per_burst; j++) {
            float size = random_float_between(0.5f, 1.5f);
            int color0;
            int color1;
            int life;
            int fade;
            float n;
            vel.f[3] = size * blarg_frog_spark_start_size;
            accel.f[3] = size * blarg_frog_spark_end_size;
            add_random_offset_to_vector_xyz(&pos, frog_death_spark_position_jitter_bound);
            add_random_offset_to_vector_xyz(&accel, frog_death_spark_velocity_jitter_bound * g_frame_time);
            color0 = FastTweenColor(frog_death_spark_start_color_a, frog_death_spark_start_color_b,
                                    random_float_between(0.0f, 1.0f));
            color1 = FastTweenColor(frog_death_spark_end_color_a, frog_death_spark_end_color_b,
                                    random_float_between(0.0f, 1.0f));
            life = scale_ticks(frog_death_spark_in_ticks_base);
            fade = scale_ticks(frog_death_spark_out_ticks_base);
            n = (float)frog_death_spark_random_ticks_base;
            PartType02Spawn(&pos, &vel, &accel, color0, color1, life, fade,
                            truncate_float_to_s32(scale_frames(random_float_between(n * 0.5f, n * 2.5f))), -1);
        }
    }
}

/* A frog that dies of fire: 20 sparks, on top of the others. */
void frog_spawn_fire_sparks(Moby *moby) {
    float vel[4];
    float pos[4];
    int i;
    for (i = 19; i >= 0; i--) {
        float angle = random_angle_radians();
        float pitch = random_angle_radians();
        int life, fade;
        BuildSphericalOffset(vel, g_frame_time * 1.8f, angle, pitch);
        vel[2] += g_frame_time * 0.9f;
        random_vector(pos, 0.0f, 0.5f);
        FastVecAdd(pos, pos, &moby->pos);
        pos[2] += 0.5f;
        life = scale_ticks(random_int_between(20, 35));
        fade = random_int_between(40, 60);
        spawn_growing_spark_particle(pos, vel, 0x7000A0FF, 255, life, 30, fade, 1);
    }
}

/* ---- Suck Cannon hooks of the frog (SuckHooks), called with what the hook of any class gets ---- */

/* The beam pulls at it. It lets that happen only while it wanders, chases, bites or goes home.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00297d10.c, FUN_L06_002ea5e0. */
int update_moby_grab_state(Moby *moby, void *position, void *target) {
    int pulled = process_moby_suck_cannon_suction_r(moby, position, target);
    if (pulled != 0) {
        if (moby->state == FROG_WANDERS || moby->state == FROG_CHASES || moby->state == FROG_BITES ||
            moby->state == FROG_GOES_HOME || moby->state == FROG_IN_SUCK_CANNON) {
            if (moby->state != FROG_IN_SUCK_CANNON) {
                moby->command = moby->state;
                moby->state = FROG_IN_SUCK_CANNON;
            }
        } else {
            pulled = 0;
        }
    } else if (moby->state == FROG_IN_SUCK_CANNON) {
        moby->state = FROG_WANDERS;
        if (moby->next_seq != FROG_ANIM_STANDS) {
            MobyBlendAnimation(moby, FROG_ANIM_STANDS, 0, scale_ticks(10));
        }
    }
    return pulled;
}

/* It goes into the cannon. The class has a second function for when it is fired, which differs only in what it calls
   (launch_suck_cannon_projectile), so the project gives them one symbol. The arguments go on as they came: for the shot
   these are the velocity, the target and how far above its place to aim. */
int frog_suck_store(Moby *moby, void *muzzle_or_velocity, void *cannon_or_target, float height) {
    int done = store_moby_in_suck_cannon(moby, muzzle_or_velocity, cannon_or_target, height);
    if (done != 0) {
        if (moby->state != FROG_IN_SUCK_CANNON) {
            moby->command = moby->state;
            moby->state = FROG_IN_SUCK_CANNON;
        }
    } else if (moby->state == FROG_IN_SUCK_CANNON) {
        moby->state = FROG_WANDERS;
        if (moby->next_seq != FROG_ANIM_STANDS) {
            MobyBlendAnimation(moby, FROG_ANIM_STANDS, 0, scale_ticks(10));
        }
    }
    return done;
}

/* The cannon lets go of it. It stays FROG_IN_SUCK_CANNON until it has fallen down.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_00297d10.c, FUN_L06_002ea7c8. */
s32 frog_suck_cancel(Moby *moby) {
    u8 state;
    s32 result;
    result = cancel_suck_cannon_suction(moby);
    state = moby->state;
    if (state != FROG_IN_SUCK_CANNON) {
        moby->command = state;
        moby->state = FROG_IN_SUCK_CANNON;
    }
    return result;
}

/* ---- Gadgebot ---- */

#define GADGEBOT(moby) ((GadgebotVars *)(moby)->pvars)
#define COPY_QUAD(to, from) (*(VecQuad *)(to) = *(VecQuad *)(from))

enum GadgebotAnim { GADGEBOT_ANIM_STANDS = 0, GADGEBOT_ANIM_WALKS = 1, GADGEBOT_ANIM_HITS = 2, GADGEBOT_ANIM_RUNS = 5 };

#define GADGEBOT_SPEED 3.0f /* per second */
#define GADGEBOT_ORDER_RANGE 16.0f /* from the hero */
#define GADGEBOT_ORDER_HEIGHT 1.5f
#define LAB_DOOR_OPEN 4 /* Moby.state */

/* What process_gadgebot_interactions returns. */
enum GadgebotInteraction { INTERACTION_NONE = 0, INTERACTION_MOVED = 1, INTERACTION_PULLED_IN = 2 };

#define CLASS_SOUNDS_OF_DEVICE MOBY_CLASS_BOT_DEVICE /* MOBY_CLASS_BOT_DEVICE */

typedef struct GadgebotCommandStats {
    u8 pad_00[44];
    s32 in_range; /* 0x2C one more for each Gadgebot that can take an order now */
} GadgebotCommandStats;

extern unsigned char gCheats[] MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern float g_frame_scale_sq MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern float gadgebot_lamp_z_offset SDATA(gadgebot_lamp_z_offset);
extern Moby *blarg_coll_hit_moby;
extern GadgebotCommandStats blarg_hud_state;

extern void update_gadgebot_glow_effects(Moby *);
extern void assign_gadgebot_attack_targets(void);
extern void select_nearest_gadgebot_interaction_target(Moby *);

extern int process_gadgebot_interactions(Moby *, int);

/*
 * The Gadgebot (MOBY_CLASS_GADGEBOT_857). It waits in a container until something breaks that, then follows Clank
 * and does what the hero chooses in the menu of the triangle button (GadgebotOrder). On its way it stays inside of
 * the edges of its places. It does not follow the hero through a door that is still shut for it. A hit of an enemy
 * throws it: it explodes, and then stands where it started, not in a container. After the mission it is not there any
 * more.
 */
void GadgebotUpdate(Moby *moby) {
    float moved[4];
    float lamp[4]; /* not used */
    float before[4];
    float before_push[4];
    float v40[4]; /* these are used for one thing after the other */
    float v50[4];
    float v60[4];
    float v70[4];
    float v80[4];
    float around;
    float step;
    GadgebotVars *d = (GadgebotVars *)moby->pvars;
    MobyWalk *walk;
    int flags;
    float dist;
    float dz;
    int used;

    extern void handle_gadgebot_hit_knockback(Moby *);

    flags = 0;
    walk = &d->walk;
    dist = vec_distance_xy(&moby->pos, g_hero.motion.pos.f);
    dz = absolute_float(moby->pos.z - g_hero.ground_point.f[2]);
    *(VecQuad *)before_push = *(VecQuad *)before = *(VecQuad *)&moby->pos;
    /* Takes hits, and the order of the hero when it is near enough to hear it. */
    if (moby->state != GADGEBOT_IN_CONTAINER) {
        handle_gadgebot_hit_knockback(moby);
        if (dist < GADGEBOT_ORDER_RANGE &&
            absolute_float(moby->pos.z - g_hero.motion.pos.f[2]) < GADGEBOT_ORDER_HEIGHT) {
            int takes_orders = 0;
            if (moby->state == GADGEBOT_WANDERS || moby->state == GADGEBOT_ATTACKS || moby->state == GADGEBOT_FOLLOWS ||
                moby->state == GADGEBOT_STATE_6 || moby->state == GADGEBOT_USES || moby->state == GADGEBOT_STAYS) {
                takes_orders = 1;
            }
            if (takes_orders) {
                blarg_hud_state.in_range++;
                switch (gadgebot_command_chosen[0]) {
                    case GADGEBOT_ORDER_FOLLOW:
                        if (moby->state != GADGEBOT_FOLLOWS) {
                            moby->state = GADGEBOT_FOLLOWS;
                            moby->command = FOLLOW_STARTS;
                        }
                        break;
                    case GADGEBOT_ORDER_ATTACK:
                        if (moby->state != GADGEBOT_ATTACKS) {
                            moby->state = GADGEBOT_ATTACKS;
                            moby->command = ATTACK_STARTS;
                        }
                        break;
                    case GADGEBOT_ORDER_STAY:
                        moby->state = GADGEBOT_STAYS;
                        break;
                    case GADGEBOT_ORDER_USE:
                        moby->command = USE_STARTS;
                        moby->state = GADGEBOT_USES;
                        break;
                }
            }
        }
    }
    /* The big head cheat: the head grows when it is out of the container. */
    if (gCheats[CHEAT_BIG_HEAD_CLANK] != 0) {
        if (d->head.attached == 0) {
            AttachManipulator(moby, 0, &d->head);
        }
        if (moby->state != GADGEBOT_IN_CONTAINER) {
            ApproachValue(&d->head_scale, 2.3f, frame_scale * 0.1f);
        } else {
            ApproachValue(&d->head_scale, 1.0f, frame_scale * 0.1f);
        }
        d->head.scale.f[0] = d->head_scale;
        d->head.scale.f[1] = d->head_scale;
        d->head.scale.f[2] = d->head_scale;
    } else if (d->head.attached != 0) {
        DetachManipulator(moby, &d->head);
    }
    switch (moby->state) {
        /* Once: makes its pad and its container, and notes its places. It goes away when the mission is done. */
        case GADGEBOT_STARTS: {
            int i;

            d->head_scale = 1.0f;
            moby->pos.z = probe_ground_height(&moby->pos, 0, 0.5f);
            spawn_gadgebot_pad(moby);
            d->pos_before.q = d->pos_now.q = *(VecQuad *)&moby->pos;
            if (saved_mission_state[moby->mission + g_current_level_index * 16] == MISSION_DONE) {
                DeleteMoby(moby);
                return;
            }
            d->container = spawn_gadgebot_spawn_container(moby);
            moby->pos.z = probe_ground_height(&moby->pos, 0, 0.5f);
            qcopy(&d->wander.home_x, &moby->pos);
            qcopy(&d->start_pos, &moby->pos);
            d->wander.speed = g_frame_time * 2.0f;
            d->wander.turn_rate = g_frame_time * DEG(150);
            d->walk.radius = 300;
            d->walk.height = 0.51f;
            d->walk.max_step_down = d->max_step;
            d->walk.max_step_up = d->max_step;
            d->walk.max_speed = g_frame_time * GADGEBOT_SPEED + g_frame_time * 0.1f;
            d->walk.acceleration = g_frame_scale_sq * 0.02f;
            d->walk.braking = g_frame_scale_sq * 0.3f;
            d->walk.walk_angle = DEG(40);
            d->walk.arrive_distance = 0.2f;
            d->walk.turn_accel = g_frame_scale_sq * 0.03f;
            d->walk.turn_damping = g_frame_scale_sq * 0.3f;
            d->walk.turn_max = g_frame_time * DEG(180);
            d->walk.walk_timer = scale_ticks(4);
            d->walk.flags |= WALK_NO_FALL;
            for (i = 0; i < GADGEBOT_PLACES; i++) {
                if (d->edge_paths[i] >= 0) {
                    d->place_count++;
                }
            }
            d->glow_angle = random_angle_radians();
            d->place = -1;
            moby->state = GADGEBOT_IN_CONTAINER;
            moby->collision = 0;
            break;
        }
        /* Hidden while the hero is Ratchet. When the container is broken it gets ready to walk and follows. */
        case GADGEBOT_IN_CONTAINER:
            if (d->container == 0 || d->container->state == MOBY_FREE || d->container->state == MOBY_DELETED ||
                d->container->state >= CONTAINER_BROKEN) {
                if (d->place_count > 0) {
                    int i;

                    for (i = 0; i < GADGEBOT_PLACES; i++) {
                        if (d->edge_paths[i] >= 0) {
                            find_straight_ways_between_path_points(&d->edge_paths[i], 1, d->walk_paths[i]);
                            if (compute_clear_path_point_mask(0.0f, &d->edge_paths[i], 1, d->walk_paths[i],
                                                              &moby->pos) != 0) {
                                d->place = i;
                            }
                        }
                    }
                }
                if (gCheats[CHEAT_BIG_HEAD_CLANK] != 0) {
                    gadgebot_lamp_z_offset = 0.35f;
                    d->walk.radius = 375;
                } else {
                    d->walk.radius = 300;
                    gadgebot_lamp_z_offset = 0.27f;
                }
                moby->flags = (moby->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM)) | MOBY_IS_TARGET;
                moby->collision = moby->pclass->collision;
                moby->state = GADGEBOT_FOLLOWS;
            } else {
                if (hero_vehicle_mode[0] == HERO_AS_RATCHET) {
                    moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    d->container->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    moby->flags &= ~MOBY_IS_TARGET;
                    d->container->flags &= ~MOBY_IS_TARGET;
                    d->container->collision = 0;
                } else {
                    moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                    d->container->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                    moby->flags |= MOBY_IS_TARGET;
                    d->container->flags |= MOBY_IS_TARGET;
                    d->container->collision = d->container->pclass->collision;
                }
                if (moby->visible != 0) {
                    update_gadgebot_glow_effects(moby);
                }
                return;
            }
            break;
        /* No order leads here. */
        case GADGEBOT_WANDERS:
            if (moby->next_seq != GADGEBOT_ANIM_WALKS) {
                MobyBlendAnimation(moby, GADGEBOT_ANIM_WALKS, 0, scale_ticks(7));
            }
            update_object_wander_movement(moby, (char *)d, 0.35f, 0.25f);
            break;
        /* Follows the hero. First it finds out in which of its places both of them are, and if a shut door is
           between them. Moby.command says which part of the following it does. */
        case GADGEBOT_FOLLOWS: {
            int j;

            qcopy(v40, &moby->pos);
            if (g_current_level_index != LEVEL_BLARG) {
                d->place = -1;
                if (d->place_count >= 2) {
                    int i;

                    for (i = 0; i < GADGEBOT_PLACES; i++) {
                        if (d->edge_paths[i] >= 0) {
                            LevelPath *edge = blarg_paths[d->edge_paths[i]];

                            if (point_in_path_xy(g_hero.motion.pos.f, edge->points, edge->count) != 0) {
                                LevelPath *own_edge = blarg_paths[d->edge_paths[i]];

                                if (point_in_path_xy(&moby->pos, own_edge->points, own_edge->count) != 0) {
                                    d->place = i;
                                }
                            }
                        }
                    }
                }
            }
            /* The hero is behind a lab door that is not open: it stays. */
            for (j = 0; j < GADGEBOT_STOPS; j++) {
                Moby *door;
                int *door_id;
                int *volume;

                {
                    int *door_id_now = &d->stop_doors[j];
                    int *volume_now = &d->stop_volumes[j];

                    if (*door_id_now == -1 || *volume_now == -1) {
                        break;
                    }
                }
                door_id = &d->stop_doors[j];
                volume = &d->stop_volumes[j];
                door = &blarg_mobys[*door_id];
                if (door->oclass == MOBY_CLASS_LAB_DOOR && door->state != LAB_DOOR_OPEN &&
                    is_point_in_cuboid(&g_hero.moby->pos, *volume) != 0 &&
                    is_point_in_cuboid(&moby->pos, *volume) == 0) {
                    moby->state = GADGEBOT_STAYS;
                    COPY_QUAD(&moby->pos, v40);
                    break;
                }
            }
            if (moby->state != GADGEBOT_STAYS) {
                switch (moby->command) {
                    case FOLLOW_STARTS:
                        moby->command = FOLLOW_WALKS;
                        d->follow_frames = 0;
                        d->was_stuck = 0;
                        qcopy(&d->old_pos, &moby->pos);
                        d->side_angle = randf_sym(DEG(8), DEG(20));
                        /* fall through */
                    /* Walks to the hero, faster when they are far away. Stands when they are within 0.8, when it is
                       stuck, or when they are too far above or below; stays when it is at an edge. */
                    case FOLLOW_WALKS: {
                        int stuck;

                        if (moby->next_seq != GADGEBOT_ANIM_WALKS) {
                            MobyBlendAnimation(moby, GADGEBOT_ANIM_WALKS, 0, scale_ticks(7));
                        }
                        COPY_QUAD(v60, &moby->pos);
                        if (d->place >= 0) {
                            LevelPath *edge;

                            if (follow_path(&d->edge_paths[d->place], 1, d->walk_paths[d->place], &moby->pos,
                                            g_hero.motion.pos.f, v50, 0.1f) == 0) {
                                qcopy(v50, g_hero.motion.pos.f);
                            }
                            COPY_QUAD(v70, &moby->pos);
                            push_point_out_of_path(d->edge_paths[d->place], 0.17f, &moby->pos, v70);
                            edge = blarg_paths[d->edge_paths[d->place]];
                            if (point_in_path_xy(v70, edge->points, edge->count) != 0) {
                                COPY_QUAD(&moby->pos, v70);
                            }
                        } else {
                            qcopy(v50, g_hero.motion.pos.f);
                        }
                        MobySpringTurn(
                            moby, FastAddRots(fast_atan2(v50[0] - moby->pos.x, v50[1] - moby->pos.y), d->side_angle),
                            &d->walk.turn_velocity, g_frame_scale_sq * 0.07f, g_frame_scale_sq * 0.3f,
                            g_frame_time * DEG(300));
                        if (dist > 2.3f) {
                            ApproachValue(&d->walk.max_speed, g_frame_time * GADGEBOT_SPEED * 1.35f, g_frame_time_sq);
                        } else if (dist < 1.2f) {
                            ApproachValue(&d->walk.max_speed, g_frame_time * GADGEBOT_SPEED * 0.77f,
                                          g_frame_time_sq * 2.0f);
                        } else {
                            ApproachValue(&d->walk.max_speed, g_frame_time * GADGEBOT_SPEED * 0.95f, g_frame_time_sq);
                        }
                        if (g_frame_time * GADGEBOT_SPEED * 1.35f < d->walk.max_speed) {
                            d->walk.max_speed = g_frame_time * GADGEBOT_SPEED * 1.35f;
                        }
                        if (dist > 0.8f) {
                            flags = MobySteerToward(moby, &d->walk, g_hero.motion.pos.f, moved, 1.0f);
                        }
                        {
                            int turn = ((int)moby >> 8) % 8; /* not all in the same frame */

                            if (blarg_frame_count % 8 == turn) {
                                MobySphereHitDirectional((int)moby, 0.4f, &moby->pos, HIT_CRATE_TOUCHED, 1.0f, 1.0f, 0,
                                                         1, 0);
                            }
                        }
                        dist = vec_distance_xy(&moby->pos, g_hero.motion.pos.f);
                        dz = absolute_float(moby->pos.z - g_hero.ground_point.f[2]);
                        probe_ground_height(&moby->pos, 0, 0.5f);
                        if (blarg_coll_hit_moby != 0 && blarg_coll_hit_moby->oclass == MOBY_CLASS_UNUSED_BOT_PORT) {
                            COPY_QUAD(&moby->pos, v60);
                        }
                        stuck = 0;
                        if (flags & WALK_TOUCHES) {
                            if (d->follow_frames % 14 == 0) {
                                if (vec_distance_xy(&d->old_pos, &moby->pos) < d->walk.speed) {
                                    stuck = 1;
                                    d->stop_dist = vec_distance_xy(g_hero.motion.pos.f, &moby->pos);
                                }
                                qcopy(&d->old_pos, &moby->pos);
                            }
                        }
                        if (flags & WALK_AT_EDGE) {
                            moby->state = GADGEBOT_STAYS;
                            COPY_QUAD(&moby->pos, v60);
                        }
                        if (dist < 0.8f || stuck != 0 || dz > 1.75f) {
                            qcopy(&d->wander.home_x, &moby->pos);
                            moby->command = FOLLOW_STANDS;
                        }
                        break;
                    }
                    /* Looks at the hero until they have gone away, then follows again. */
                    case FOLLOW_STANDS: {
                        float home_dist = vec_distance_xy(&d->wander.home_x, g_hero.motion.pos.f);

                        if ((d->was_stuck == 0 && home_dist > 1.8f) ||
                            (d->was_stuck != 0 && home_dist > d->stop_dist + 0.5f)) {
                            if (dz < 1.75f) {
                                moby->command = FOLLOW_STARTS;
                            }
                        }
                        if (moby->next_seq != GADGEBOT_ANIM_STANDS) {
                            MobyBlendAnimation(moby, GADGEBOT_ANIM_STANDS, 0, scale_ticks(7));
                        }
                        MobySpringTurn(
                            moby,
                            fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x, g_hero.motion.pos.f[1] - moby->pos.y),
                            &d->walk.turn_velocity, g_frame_scale_sq * 0.05f, g_frame_scale_sq * 0.3f,
                            g_frame_time * DEG(200));
                        break;
                    }
                }
                d->follow_frames++;
            }
            break;
        }
        /* Stands and looks at the hero until there is a new order. */
        case GADGEBOT_STAYS:
            if (moby->next_seq != GADGEBOT_ANIM_STANDS) {
                MobyBlendAnimation(moby, GADGEBOT_ANIM_STANDS, 0, scale_ticks(7));
            }
            MobySpringTurn(moby, fast_atan2(g_hero.motion.pos.f[0] - moby->pos.x, g_hero.motion.pos.f[1] - moby->pos.y),
                           &d->walk.turn_velocity, g_frame_scale_sq * 0.05f, g_frame_scale_sq * 0.3f,
                           g_frame_time * DEG(200));
            break;
        /* Attacks. Off Blarg it first finds the place where it and the hero are. */
        case GADGEBOT_ATTACKS:
            if (g_current_level_index != LEVEL_BLARG) {
                int i;

                d->place = -1;
                for (i = 0; i < GADGEBOT_PLACES; i++) {
                    if (d->edge_paths[i] >= 0) {
                        LevelPath *edge = blarg_paths[d->edge_paths[i]];

                        if (point_in_path_xy(g_hero.motion.pos.f, edge->points, edge->count) != 0) {
                            LevelPath *own_edge = blarg_paths[d->edge_paths[i]];

                            if (point_in_path_xy(&moby->pos, own_edge->points, own_edge->count) != 0) {
                                d->place = i;
                            }
                        }
                    }
                }
            }
            if (moby->command == ATTACK_STARTS) {
                moby->command = ATTACK_RUNS;
                d->target = 0;
                d->had_target = 0;
                d->target_searched = 0;
                d->side_angle = randf_sym(DEG(8), DEG(20));
                d->target_frame = blarg_frame_count;
            }
            switch (moby->command) {
                /* Runs to its target, in its place when it has one, and hits when the target is right in front of
                   it. */
                case ATTACK_RUNS:
                    if (d->target_frame < blarg_frame_count) {
                        assign_gadgebot_attack_targets();
                    }
                    if (d->target != 0) {
                        float angle;

                        if (moby->next_seq != GADGEBOT_ANIM_RUNS) {
                            MobyBlendAnimation(moby, GADGEBOT_ANIM_RUNS, 0, scale_ticks(7));
                        }
                        if (d->place >= 0) {
                            LevelPath *edge;

                            if (follow_path(&d->edge_paths[d->place], 1, d->walk_paths[d->place], &moby->pos,
                                            &d->target->pos, v40, 0.1f) == 0) {
                                qcopy(v40, &d->target->pos);
                            }
                            COPY_QUAD(v60, &moby->pos);
                            push_point_out_of_path(d->edge_paths[d->place], 0.17f, &moby->pos, v60);
                            edge = blarg_paths[d->edge_paths[d->place]];
                            if (point_in_path_xy(v60, edge->points, edge->count) != 0) {
                                COPY_QUAD(&moby->pos, v60);
                            }
                        } else {
                            qcopy(v40, &d->target->pos);
                        }
                        angle = FastAddRots(fast_atan2(v40[0] - moby->pos.x, v40[1] - moby->pos.y), d->side_angle);
                        v50[0] = FastCos(angle) * 3.0f;
                        v50[1] = FastSin(angle) * 3.0f;
                        v50[2] = 0.0f;
                        FastVecAdd(v50, v50, &moby->pos);
                        if (d->place != -1 && line_crosses_path(d->edge_paths[d->place], &moby->pos, v50) != 0) {
                            step_angle_toward_target(&d->side_angle, 0, 0.0f, g_frame_time * DEG(90));
                        }
                        MobySpringTurn(moby, angle, &d->walk.turn_velocity, g_frame_scale_sq * 0.07f,
                                       g_frame_scale_sq * 0.3f, g_frame_time * DEG(300));
                        d->walk.max_speed = g_frame_time * 4.5f;
                        if (MobySteerToward(moby, &d->walk, &d->target->pos, moved, 1.0f) & WALK_AT_EDGE) {
                            moby->state = GADGEBOT_STAYS;
                            COPY_QUAD(&moby->pos, before);
                        }
                        if (vec_distance_xy(&moby->pos, &d->target->pos) < 1.5f) {
                            qcopy(v70, &moby->pos);
                            v70[2] += 0.4f;
                            v70[0] += FastCos(moby->rot.z) * 0.4f;
                            v70[1] += FastSin(moby->rot.z) * 0.4f;
                            qcopy(v80, v70);
                            v70[0] += FastCos(moby->rot.z) * 0.3f;
                            v70[1] += FastSin(moby->rot.z) * 0.3f;
                            if (coll_line(v70, v80, 0, moby, 0) != 0 && blarg_coll_hit_moby == d->target) {
                                moby->command = ATTACK_HITS;
                            }
                        }
                    } else if (d->target_searched != 0) {
                        d->target_searched = 0;
                        d->timer = scale_ticks(60);
                        moby->command = ATTACK_NO_TARGET;
                    }
                    break;
                /* Hits its target in the frames 12 to 15. */
                case ATTACK_HITS:
                    if (moby->next_seq != GADGEBOT_ANIM_HITS) {
                        MobyBlendAnimation(moby, GADGEBOT_ANIM_HITS, 8, scale_ticks(7));
                    }
                    if (d->target != 0) {
                        float frame = get_moby_anim_frame(moby);

                        if (frame >= 12.0f && frame <= 15.0f) {
                            v70[0] = FastCos(moby->rot.z);
                            v70[1] = FastSin(moby->rot.z);
                            v70[2] = 0.0f;
                            make_hit_descriptor(v40, moby, HIT_FROM_MOBY, 2.0f, v70);
                            record_moby_hit(d->target, v40);
                        }
                    }
                    if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                        d->target_searched = 0;
                        d->timer = scale_ticks(30);
                        moby->command = ATTACK_RESTS;
                    }
                    break;
                /* Rests for half a second, then runs to its target if it has one. */
                case ATTACK_RESTS:
                    if (moby->next_seq != GADGEBOT_ANIM_STANDS) {
                        MobyBlendAnimation(moby, GADGEBOT_ANIM_STANDS, 0, scale_ticks(7));
                    }
                    if (d->target_searched != 0 && d->target == 0) {
                        d->target_searched = 0;
                        d->timer = scale_ticks(60);
                        moby->command = ATTACK_NO_TARGET;
                    }
                    if (fast_dec_timer(&d->timer) != 0) {
                        if (d->target != 0) {
                            moby->command = ATTACK_RUNS;
                        }
                    }
                    break;
                /* Looks for a new target. After a second without one it follows the hero. */
                case ATTACK_NO_TARGET:
                    if (d->target_frame < blarg_frame_count) {
                        assign_gadgebot_attack_targets();
                    }
                    if (moby->next_seq != GADGEBOT_ANIM_STANDS) {
                        MobyBlendAnimation(moby, GADGEBOT_ANIM_STANDS, 0, scale_ticks(7));
                    }
                    if (fast_dec_timer(&d->timer) != 0 && d->target_searched != 0 && d->target == 0) {
                        moby->state = GADGEBOT_FOLLOWS;
                        moby->command = FOLLOW_STARTS;
                    } else if (d->target_searched != 0 && d->target == 0) {
                        d->target_searched = 0;
                    }
                    if (d->target != 0) {
                        moby->command = ATTACK_RUNS;
                    }
                    break;
            }
            break;
        /* Goes to the nearest thing that a Gadgebot can use. Without one it follows the hero. */
        case GADGEBOT_USES:
            switch (moby->command) {
                case USE_STARTS:
                    moby->command = USE_WALKS;
                    select_nearest_gadgebot_interaction_target(moby);
                    break;
                case USE_WALKS:
                    if (d->target != 0) {
                        if (moby->next_seq != GADGEBOT_ANIM_WALKS) {
                            MobyBlendAnimation(moby, GADGEBOT_ANIM_WALKS, 0, scale_ticks(7));
                        }
                        if (d->target->oclass != MOBY_CLASS_BOT_PORT && d->target->oclass != MOBY_CLASS_BOT_PORT_EXIT) {
                            FastVecAdd(v40, &d->target->pos, &d->target->rot_row0);
                        } else {
                            COPY_QUAD(v40, &d->target->pos);
                        }
                        MobySpringTurn(moby, fast_atan2(v40[0] - moby->pos.x, v40[1] - moby->pos.y),
                                       &d->walk.turn_velocity, g_frame_scale_sq * 0.07f, g_frame_scale_sq * 0.3f,
                                       g_frame_time * DEG(300));
                        if (MobySteerToward(moby, &d->walk, v40, moved, 1.0f) & WALK_AT_EDGE) {
                            moby->state = GADGEBOT_STAYS;
                            COPY_QUAD(&moby->pos, before);
                        }
                    } else if (d->target_searched != 0) {
                        moby->command = FOLLOW_STARTS;
                        moby->state = GADGEBOT_FOLLOWS;
                    }
                    break;
                case USE_DONE:
                    break;
            }
            break;
        /* Circles round the Bot-Device and gets smaller. In the middle it is gone, and the device needs one less. */
        case GADGEBOT_PULLED_IN: {
            float radius;

            around = fast_atan2(moby->pos.x - d->device->pos.x, moby->pos.y - d->device->pos.y);
            radius = vec_distance_xy(&d->device->pos, &moby->pos);
            step_angle_toward_target(&around, 0, d->device->rot.z, g_frame_time * DEG(360));
            radius -= g_frame_time * 4.0f;
            if (radius <= 0.0f) {
                BotDeviceVars *device = (BotDeviceVars *)d->device->pvars;

                if (device->needed > 0) {
                    device->needed--;
                }
                if (device->needed == 0) {
                    Sound_PlayClassSound(1, 0, d->device, CLASS_SOUNDS_OF_DEVICE);
                } else {
                    Sound_PlayClassSound(0, 0, d->device, CLASS_SOUNDS_OF_DEVICE);
                }
                DeleteMoby(moby);
                return;
            }
            v40[0] = FastCos(around) * radius;
            v40[1] = FastSin(around) * radius;
            v40[2] = 0.0f;
            moby->pos.x = v40[0] + d->device->pos.x;
            moby->pos.y = v40[1] + d->device->pos.y;
            if (radius < 1.0f) {
                moby->scale = moby->pclass->scale * radius;
                spawn_glow_on_moby_particle((1.0f - radius) * 0.5f * 210000.0f, moby, 0x3000407F, scale_ticks(2), 3);
            }
            if (moby->visible != 0) {
                update_gadgebot_glow_effects(moby);
            }
            moby->collision = 0;
            moby->flags &= ~MOBY_IS_TARGET;
            return;
        }
        /* Thrown by a hit. It explodes when it lands, and is back where it started, with coloured lights. */
        case GADGEBOT_THROWN:
            if (step_moby_motion(moby, &d->knock) & (KNOCK_HIT_GROUND | KNOCK_ANIM_ENDED)) {
                int i;

                spawn_small_explosion(moby, &moby->pos, -1, 0.5f, 13.0f);
                qcopy(&moby->pos, &d->start_pos);
                moby->state = GADGEBOT_STAYS;
                for (i = 0; i < 10; i++) {
                    float size = random_float_between(0.1f, 1.0f);
                    int red = random_int_between(64, 255);
                    int green = random_int_between(64, 255);
                    int blue = random_int_between(64, 255);
                    int life;
                    int green_alpha;
                    float start_size;
                    float end_size;

                    v50[0] = FastCos(random_angle_radians()) * random_float_between(0.0f, 0.25f);
                    v50[1] = FastSin(random_angle_radians()) * random_float_between(0.0f, 0.25f);
                    v50[2] = 0.0f;
                    v50[2] += random_float_between(0.0f, 0.5f);
                    add_vectors(v60, v50, &moby->pos);
                    vec_scale_to_length(v40, v40, random_float_between(0.0f, g_frame_time));
                    v40[2] = random_float_between(g_frame_time * 2.5f, g_frame_time * 5.0f);
                    life = scale_ticks(random_int_between(15, 30));
                    green_alpha = (green << 8) | 0x7F000000;
                    start_size = size * 0.07f;
                    end_size = size * 0.7f;
                    spawn_flare_particle(v50, life, start_size, end_size, (blue << 16) | green_alpha | red, 0,
                                         random_integer_below(2) ? 1 : -1, v40, g_frame_time_sq * 15.0f);
                }
                return;
            }
            break;
    }
    /* The things in the level that it can use. A Bot-Device may pull it in here. */
    used = process_gadgebot_interactions(moby, moby->state != GADGEBOT_USES);
    if (used == INTERACTION_PULLED_IN) {
        return;
    }
    /* MobySteerToward with a speed of 0 only finds out where something pushes it to (assumed). It goes there little
       by little. */
    if (moby->state != GADGEBOT_IN_CONTAINER) {
        float speed;
        float max_speed;

        qcopy(lamp, &moby->pos);
        lamp[2] += gadgebot_lamp_z_offset + 0.02f;
        qcopy(v40, &moby->pos);
        speed = d->walk.speed;
        max_speed = d->walk.max_speed;
        d->walk.speed = 0.0f;
        d->walk.max_speed = 0.0f;
        MobySteerToward(moby, &d->walk, &moby->pos, moved, 1.0f);
        d->walk.speed = speed;
        d->walk.max_speed = max_speed;
        moby->pos.z = v40[2];
        if (fast_vec_dist(v40, &moby->pos) > 0.005f) {
            float max_push;
            float length;

            FastVecSub(v50, &moby->pos, v40);
            if (FastVecLength(v50) < 0.25f) {
                vec_scale_to_length(v50, v50, 0.25f);
            }
            qcopy(&moby->pos, v40);
            max_push = g_frame_time * GADGEBOT_SPEED;
            step = -FastVecLength(v50);
            Spring(&step, 0.0f, &d->push_speed, g_frame_scale_sq * 0.025f, g_frame_scale_sq * 0.3f, max_push);
            length = FastVecLength(v50);
            if (length < d->push_speed) {
                d->push_speed = length;
            }
            if (d->push_speed < length) {
                vec_scale_to_length(v50, v50, d->push_speed);
            }
            FastVecAdd(&moby->pos, &moby->pos, v50);
        } else {
            d->push_speed = 0.0f;
            qcopy(&moby->pos, v40);
        }
        /* Keeps it out of walls that are steeper than 30 degrees, then lets it fall, or lifts it to the ground. */
        if (moby->state != GADGEBOT_THROWN) {
            float ground;

            if (used == INTERACTION_NONE) {
                float z = moby->pos.z;
                float *pushed = blarg_coll_hit.pushed.f;
                int i;

                i = 0;
                do {
                    qcopy(v50, &moby->pos);
                    v50[2] += d->walk.height;
                    if (coll_sphere(v50, IntToFloat(d->walk.radius) * (1.0f / 1024.0f), COLL_NO_SHAPES | COLL_MOVES,
                                    moby) == 0) {
                        break;
                    }
                    if (fast_atan2(blarg_coll_hit.normal.f[2], vector_length_xy(blarg_coll_hit.normal.f)) > DEG(30)) {
                        qcopy(&moby->pos, pushed);
                        moby->pos.z -= d->walk.height;
                    }
                    i++;
                } while (i < 6);
                moby->pos.z = z;
                if (absolute_float(before_push[2] - probe_ground_height(&moby->pos, 0, 0.5f)) >= d->walk.max_step_up) {
                    COPY_QUAD(&moby->pos, before_push);
                    d->push_speed = 0.0f;
                }
            }
            walk->fall_speed -= g_frame_time_sq * 7.0f;
            if (walk->fall_speed < g_frame_time * -8.0f) {
                walk->fall_speed = g_frame_time * -8.0f;
            }
            moby->pos.z += 0.25f;
            ground = probe_ground_height(&moby->pos, 0, 0.5f);
            moby->pos.z -= 0.25f;
            if (moby->pos.z < ground) {
                Spring(&moby->pos.z, ground, &d->rise_speed, g_frame_scale_sq * 0.04f, g_frame_scale_sq * 0.3f,
                       g_frame_time * 1.5f);
                walk->fall_speed = 0.0f;
            } else if (ground < moby->pos.z) {
                moby->pos.z += walk->fall_speed;
                if (moby->pos.z < ground) {
                    moby->pos.z = ground;
                }
            }
        }
        /* It fell out of the level: back to the start. */
        if (moby->pos.z < d->start_pos.z - 5.0f || moby->pos.x < 2.0f || moby->pos.x > 1021.0f || moby->pos.y < 2.0f ||
            moby->pos.y > 1021.0f || moby->pos.z < 2.0f || moby->pos.z > 1021.0f) {
            qcopy(&moby->pos, &d->start_pos);
            moby->state = GADGEBOT_STAYS;
            return;
        }
    }
    if (blarg_coll_hit.moby != 0 && blarg_coll_hit.surface > 0) {
        d->ground_moby = ((Moby *)blarg_coll_hit.moby);
    } else {
        d->ground_moby = 0;
    }
    /* It does not step on a platform, a crate or another Gadgebot: back to where it was. */
    COPY_QUAD(v40, &moby->pos);
    v40[2] -= 2.0f;
    if (v40[2] < 0.5f) {
        v40[2] = 0.5f;
    }
    COPY_QUAD(v50, &moby->pos);
    v50[2] += 1.0f;
    if (coll_line(v50, v40, 0, moby, 0) != 0 && blarg_coll_hit.moby != 0 &&
        (((Moby *)blarg_coll_hit.moby)->oclass == MOBY_CLASS_PLATFORM_1033 ||
         ((Moby *)blarg_coll_hit.moby)->oclass == MOBY_CLASS_GADGEBOT_857 || is_crate_moby(blarg_coll_hit.moby) != 0)) {
        COPY_QUAD(&moby->pos, before);
    }
    if (moby->visible != 0) {
        if (fast_vec_dist(&moby->pos, blarg_camera_pos) < 17.0f) {
            set_ground_height_band(moby);
            moby->shadow_range = 13;
        }
        if (moby->visible != 0) {
            update_gadgebot_glow_effects(moby);
        }
    }
    d->pos_before.q = d->pos_now.q;
    d->pos_now.q = *(VecQuad *)&moby->pos;
}

/* How bad a target is for a Gadgebot, the lower the better: how far away, how far it has to turn for it, how far the
   way to it is turned from the way the camera looks, and worse when it is not on the screen. Nothing calls it with the
   state THROWN. */
float score_gadgebot_target_candidate(Moby *gadgebot, Moby *target, int state) {
    float score = vec_distance_xy(&gadgebot->pos, &target->pos);
    CameraSystem *camera = &l06_camera;
    float from_camera =
        FastDiffRots(camera->rot.f[2], fast_atan2(target->pos.x - gadgebot->pos.x, target->pos.y - gadgebot->pos.y));
    float turn =
        FastDiffRots(gadgebot->rot.z, fast_atan2(target->pos.x - gadgebot->pos.x, target->pos.y - gadgebot->pos.y));
    score = score + turn * 10.0f;
    score = score + from_camera * 3.0f;
    if (target->visible == 0) {
        score += 10.0f;
    }
    if (state == GADGEBOT_THROWN) {
        score += 100.0f;
    }
    return score;
}

extern Moby *blarg_active_mobies[];

#define MOST_GADGEBOTS 50
#define MOST_TARGETS 50
#define TARGET_RANGE 12.0f
#define NEXT_TARGET_RANGE 5.0f /* after the first one */

/*
 * Shares the creatures near them out among all Gadgebots that attack and have no target. Each Gadgebot lists the
 * best eight it could see, and votes for them: 8 for its best one, 7 for the next. The creature with the most votes
 * gets as many Gadgebots as it has health when it is unhurt, those for whom it is the best; then the next one. Those
 * with the same target come from different sides, 30 degrees apart, but all within 100.
 */
void assign_gadgebot_attack_targets(void) {
    Moby *bots[MOST_GADGEBOTS];
    float to[4];
    float from[4];
    Moby *targets[MOST_TARGETS];
    signed char votes[MOST_TARGETS];
    Moby *team[16];
    int bot_count;
    int i;
    int target_count;
    int round;
    int best_index;

    bot_count = 0;
    {
        Moby *bot;
        for (i = 0; (bot = blarg_active_mobies[i]) != 0; i++) {
            if (bot->oclass == MOBY_CLASS_GADGEBOT_857 && bot->state == GADGEBOT_ATTACKS &&
                bot->command != ATTACK_HITS && bot_count != MOST_GADGEBOTS) {
                Moby *target = GADGEBOT(bot)->target;
                if (target == 0 || target->state == MOBY_FREE || target->state == MOBY_DELETED) {
                    bots[bot_count++] = bot;
                }
            }
        }
    }

    for (i = 0; i < bot_count; i++) {
        Moby *bot = bots[i];
        GadgebotVars *d = GADGEBOT(bot);
        Moby *target;
        int j;
        d->candidate_count = 0;
        j = 0;
        if ((target = blarg_active_mobies[j]) != 0) {
            do {
                int k;
                float range;
                float score;
                int type;
                type = 0;
                if (target->pclass != 0) {
                    type = target->pclass->type;
                }
                if (type != MOBY_TYPE_CREATURE) {
                    continue;
                }
                range = TARGET_RANGE;
                if (d->had_target != 0) {
                    range = NEXT_TARGET_RANGE;
                }
                if (range < vec_distance_xy(&bot->pos, &target->pos)) {
                    continue;
                }
                if (1.0f < absolute_float(bot->pos.z - target->pos.z)) {
                    continue;
                }
                COPY_QUAD(from, &bot->pos);
                COPY_QUAD(to, &target->pos);
                from[2] += 0.25f;
                to[2] += 0.25f;
                if (coll_line(from, to, COLL_NO_SHAPES, bot, 0) != 0 && (Moby *)blarg_coll_hit.moby != target) {
                    continue;
                }
                score = score_gadgebot_target_candidate(bot, target, GADGEBOT_ATTACKS);
                for (k = 0; k < d->candidate_count; k++) {
                    if (score < d->candidate_scores[k]) {
                        int end = d->candidate_count - 1;
                        int last = (end < GADGEBOT_CANDIDATES - 1) ? end : GADGEBOT_CANDIDATES - 2;
                        int m;
                        for (m = last; m >= k; m--) {
                            d->candidates[m + 1] = d->candidates[m];
                            d->candidate_scores[m + 1] = d->candidate_scores[m];
                        }
                        break;
                    }
                }
                if (k < GADGEBOT_CANDIDATES) {
                    d->candidates[k] = target;
                    d->candidate_scores[k] = score;
                    d->candidate_count++;
                    if (d->candidate_count >= GADGEBOT_CANDIDATES + 1) {
                        d->candidate_count = GADGEBOT_CANDIDATES;
                    }
                }
            } while ((target = blarg_active_mobies[++j]) != 0);
        }
    }

    target_count = 0;
    for (i = 0; i < bot_count; i++) {
        GadgebotVars *d = GADGEBOT(bots[i]);
        int k;
        for (k = 0; k < d->candidate_count; k++) {
            if (target_count < MOST_TARGETS) {
                int points = GADGEBOT_CANDIDATES - k;
                int m;
                for (m = 0; m < target_count; m++) {
                    if (targets[m] == d->candidates[k]) {
                        votes[m] += points;
                        break;
                    }
                }
                if (m == target_count) {
                    targets[target_count] = d->candidates[k];
                    votes[target_count] = points;
                    target_count++;
                }
            }
        }
    }

    for (i = 0; i < bot_count; i++) {
        GADGEBOT(bots[i])->next_target = 0;
    }

    for (round = 0; round < target_count; round++) {
        float apart = DEG(30);
        float widest = DEG(100);
        int most = 0;
        int m;
        int team_count;
        int needed;
        Moby *target;
        MobyTargetInfo *info;
        best_index = 0;
        for (m = 0; m < target_count; m++) {
            if (most < votes[m]) {
                most = votes[m];
                best_index = m;
            }
        }
        votes[best_index] = -1;
        target = targets[best_index];
        team_count = 0;
        needed = 1;
        info = get_moby_target_info_lvl(target);
        if (info != 0) {
            needed = info->max_health;
        }
        while (team_count < needed) {
            float best_score = 9999999.0f;
            Moby *best = 0;
            for (i = 0; i < bot_count; i++) {
                Moby *bot = bots[i];
                GadgebotVars *d = GADGEBOT(bot);
                int k;
                if (d->next_target != 0) {
                    continue;
                }
                for (k = 0; k < d->candidate_count; k++) {
                    if (d->candidates[k] == target && d->candidate_scores[k] < best_score) {
                        best_score = d->candidate_scores[k];
                        best = bot;
                    }
                }
            }
            if (best == 0) {
                break;
            }
            GADGEBOT(best)->next_target = target;
            team[team_count] = best;
            team_count++;
        }
        if (team_count != 0) {
            float gaps = (float)(team_count - 1);
            float spread = gaps * apart;
            float step;
            float first;
            if (widest < spread) {
                spread = DEG(100);
            }
            step = 0.0f;
            if (team_count >= 2) {
                step = spread / gaps;
            }
            first = spread * -0.5f;
            for (i = 0; i < team_count; i++) {
                GadgebotVars *d = GADGEBOT(team[i]);
                d->side_angle = FastAddRots(first, (float)i * step);
            }
        }
    }

    for (i = 0; i < bot_count; i++) {
        GadgebotVars *d = GADGEBOT(bots[i]);
        Moby *target = d->next_target;
        d->target_frame = blarg_frame_count;
        d->target = target;
        d->target_searched = 1;
        if (target != 0) {
            d->had_target = 1;
        }
    }
}

/* What a Gadgebot can use: a Bot-Port or a Bot-Device, and the older kinds of both. */
#define IS_USABLE(moby)                                                                                \
    ((moby)->oclass == MOBY_CLASS_UNUSED_BOT_PORT || (moby)->oclass == MOBY_CLASS_UNUSED_BOT_DEVICE || \
     (moby)->oclass == MOBY_CLASS_BOT_PORT || (moby)->oclass == MOBY_CLASS_BOT_DEVICE)

/* The next three: near and at the same height; a device that still needs Gadgebots; a port that leads somewhere. */
#define IS_USABLE_NEAR(user, moby, best)                        \
    (!((best) < vec_distance_xy(&(user)->pos, &(moby)->pos)) && \
     !(0.2f < absolute_float((user)->pos.z - (moby)->pos.z)) && \
     !(1.5f < absolute_float((user)->pos.z - (moby)->pos.z)))
#define DEVICE_NEEDS_MORE(moby)                                                                     \
    (((moby)->oclass != MOBY_CLASS_UNUSED_BOT_DEVICE && (moby)->oclass != MOBY_CLASS_BOT_DEVICE) || \
     (moby)->state != BOT_DEVICE_DONE)
#define PORT_LEADS_ON(moby) ((moby)->oclass != MOBY_CLASS_BOT_PORT || ((BotPortVars *)(moby)->pvars)->exit != -1)

#define BOT_DEVICE_DONE 2 /* Moby.state */
#define USE_RANGE 12.0f

/* Picks the nearest thing within 12 that a Gadgebot can use, from its group or from the whole level, as its target.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/entities/00297d10.c, FUN_L06_002f2910.
   */
void select_nearest_gadgebot_interaction_target(Moby *moby) {
    GadgebotVars *d = (GadgebotVars *)moby->pvars;
    Moby *thing;
    float best = USE_RANGE;
    Moby *member;
    Moby **next;

    d->target = 0;
    if (d->use_group != -1) {
        get_first_moby_in_group(&member, d->use_group, 0, 0);
        while (member != 0) {
            if (IS_USABLE(member)) {
                if (IS_USABLE_NEAR(moby, member, best)) {
                    if (DEVICE_NEEDS_MORE(member)) {
                        if (PORT_LEADS_ON(member)) {
                            best = vec_distance_xy(&moby->pos, &member->pos);
                            d->target = member;
                        }
                    }
                }
            }
            get_next_moby_in_group(&member, member, 0, 0);
        }
    } else {
        next = blarg_active_mobies;
        while ((thing = *next) != 0) {
            if (IS_USABLE(thing)) {
                if (IS_USABLE_NEAR(moby, thing, best)) {
                    if (DEVICE_NEEDS_MORE(thing)) {
                        if (PORT_LEADS_ON(thing)) {
                            best = vec_distance_xy(&moby->pos, &thing->pos);
                            d->target = thing;
                        }
                    }
                }
            }
            next++;
        }
    }
    d->target_searched = 1;
}

/*
 * One thing that a Gadgebot may use, when it is within 1 of it (of the place 1 in front of a Bot-Device). A Bot-Port
 * moves it to its exit, with sparks at both ends: those that come out stand around the exit, 60 degrees apart, and stay
 * there. A Bot-Device takes it in (GADGEBOT_PULLED_IN), but not with `only_ports`. Always returns 0; the result is in
 * *used (GadgebotInteraction). BUG: the first sparks get their way over the ground from an array that is not set yet.
 */
int process_gadgebot_interaction_candidate(Moby *moby, GadgebotVars *vars, Moby *thing, int only_ports, int *used) {
    float middle[4];
    float ahead[4];
    float spark[4];
    float spark_2[4];
    float unused[4]; /* add_vectors does not touch its first argument: it adds to the second */
    int number;
    int k;
    BotPortVars *port;
    Moby *exit;
    float turn;

    if (thing->oclass != MOBY_CLASS_BOT_PORT && thing->oclass != MOBY_CLASS_BOT_PORT_EXIT) {
        FastVecAdd(middle, &thing->pos, &thing->rot_row0);
    } else {
        COPY_QUAD(middle, &thing->pos);
    }

    switch (thing->oclass) {
        case MOBY_CLASS_BOT_PORT_EXIT:
        case MOBY_CLASS_UNUSED_BOT_PORT:
        case MOBY_CLASS_BOT_PORT:
            if (!(vec_distance_xy(&moby->pos, middle) < 1.0f)) {
                return 0;
            }
            port = (BotPortVars *)thing->pvars;
            if (port->exit < 0) {
                return 0;
            }
            number = 0;
            if (thing->oclass == MOBY_CLASS_UNUSED_BOT_PORT) {
                number = port->used;
                port->used = number + 1;
            } else if (thing->oclass == MOBY_CLASS_BOT_PORT || thing->oclass == MOBY_CLASS_BOT_PORT_EXIT) {
                number = port->used;
                port->used = number + 1;
            }
            if (thing->oclass == MOBY_CLASS_BOT_PORT) {
                Sound_PlayClassSound(0, 0, thing, MOBY_CLASS_BOT_PORT);
            }

            for (k = 0; k < 10; k++) {
                int blue, green, red, life, green_alpha;
                float length, z, offset, size;
                size = random_float_between(0.1f, 1.0f);
                red = random_int_between(64, 255);
                green = random_int_between(64, 255);
                blue = random_int_between(64, 255);
                offset = FastCos(random_angle_radians()) * random_float_between(0.0f, 0.25f);
                spark[0] = offset;
                offset = FastSin(random_angle_radians());
                offset = offset * random_float_between(0.0f, 0.25f);
                spark[2] = 0.0f;
                spark[1] = offset;
                z = spark[2] + random_float_between(0.0f, 0.5f);
                spark[2] = z;
                add_vectors(spark_2, spark, &moby->pos);
                length = random_float_between(0.0f, g_frame_time);
                vec_scale_to_length(ahead, ahead, length);
                length = random_float_between(g_frame_time * 2.5f, g_frame_time * 5.0f);
                ahead[2] = length;
                life = scale_ticks(random_int_between(15, 30));
                green_alpha = (green << 8) | 0x7F000000;
                spawn_flare_particle(spark, life, size * 0.07f, size * 0.7f, (blue << 16) | green_alpha | red, 0,
                                     random_integer_below(2) ? 1 : -1, ahead, g_frame_time_sq * 15.0f);
            }

            exit = &blarg_mobys[port->exit];
            turn = FastNormalizeAngle(IntToFloat(number) * 60.0f * DEG_TO_RAD);
            ahead[0] = FastCos(FastAddRots(exit->rot.z, turn));
            ahead[1] = FastSin(FastAddRots(exit->rot.z, turn));
            ahead[2] = 0.0f;
            FastVecAdd(&moby->pos, ahead, &exit->pos);
            vars->pos_before.q = vars->pos_now.q = *(VecQuad *)&moby->pos;

            for (k = 0; k < 10; k++) {
                int blue, green, red, life, green_alpha;
                float length, z, offset, size;
                size = random_float_between(0.1f, 1.0f);
                red = random_int_between(64, 255);
                green = random_int_between(64, 255);
                blue = random_int_between(64, 255);
                offset = FastCos(random_angle_radians()) * random_float_between(0.0f, 0.25f);
                spark_2[0] = offset;
                offset = FastSin(random_angle_radians());
                offset = offset * random_float_between(0.0f, 0.25f);
                spark_2[2] = 0.0f;
                spark_2[1] = offset;
                z = spark_2[2] + random_float_between(0.0f, 0.5f);
                spark_2[2] = z;
                add_vectors(unused, spark_2, &moby->pos);
                length = random_float_between(0.0f, g_frame_time);
                vec_scale_to_length(spark, spark, length);
                length = random_float_between(g_frame_time * 2.5f, g_frame_time * 5.0f);
                spark[2] = length;
                life = scale_ticks(random_int_between(15, 30));
                green_alpha = (green << 8) | 0x7F000000;
                spawn_flare_particle(spark_2, life, size * 0.07f, size * 0.7f, (blue << 16) | green_alpha | red, 0,
                                     random_integer_below(2) ? 1 : -1, spark, g_frame_time_sq * 15.0f);
            }

            moby->state = GADGEBOT_STAYS;
            *used = INTERACTION_MOVED;
            if (vars->place_count >= 2) {
                int i;
                for (i = 0; i < GADGEBOT_PLACES; i++) {
                    if (vars->edge_paths[i] >= 0) {
                        if (compute_clear_path_point_mask(0.0f, &vars->edge_paths[i], 1, vars->walk_paths[i],
                                                          &moby->pos) != 0) {
                            vars->place = i;
                        }
                    }
                }
            }
            return 0;
        case MOBY_CLASS_UNUSED_BOT_DEVICE:
        case MOBY_CLASS_BOT_DEVICE:
            if (only_ports != 0) {
                return 0;
            }
            if (thing->state == BOT_DEVICE_DONE) {
                return 0;
            }
            if (!(vec_distance_xy(&moby->pos, middle) < 1.0f)) {
                return 0;
            }
            moby->state = GADGEBOT_PULLED_IN;
            vars->device = thing;
            *used = INTERACTION_PULLED_IN;
            return 0;
    }
    return 0;
}

typedef struct InteractionSearch {
    Moby *thing;
    int used;
} InteractionSearch;

/* process_gadgebot_interactions: lets a Gadgebot use what is next to it, from its group or from the whole level.
   Returns a GadgebotInteraction.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00297d10.c, FUN_L06_002f32f0. */
int process_gadgebot_interactions(Moby *moby, int only_ports) {
    Moby **moby_ref;
    InteractionSearch search;
    GadgebotVars *vars;
    int group;
    Moby **next;
    Moby *thing;

    vars = (GadgebotVars *)moby->pvars;
    search.used = INTERACTION_NONE;
    group = vars->use_group;
    if (group != -1) {
        get_first_moby_in_group(&search.thing, group, 0, 0);
        while (search.thing != 0) {
            if (process_gadgebot_interaction_candidate(moby, vars, search.thing, only_ports, &search.used)) {
                return search.used;
            }
            get_next_moby_in_group(&search.thing, search.thing, 0, 0);
        }
    } else {
        next = blarg_active_mobies;
        thing = *next;
        while (thing != 0) {
            moby_ref = &moby; /* KEPT: the code reads it from memory in each round */
            if (process_gadgebot_interaction_candidate(*moby_ref, vars, thing, only_ports, &search.used)) {
                return search.used;
            }
            next++;
            thing = *next;
        }
    }
    return search.used;
}

/* ---- Who an enemy goes for when the hero is Clank ---- */

/* Scores one: near is good, straight ahead too, and a bit better when it is the target already. Keeps it when it is
   the best so far. */
void consider_moby_target_candidate(Moby *moby, Moby *current, Moby *candidate, Moby **best, float *best_score,
                                    float range) {
    float dist = vec_distance_xy(&moby->pos, &candidate->pos);
    if (!(range < dist)) {
        float angle = fast_atan2(candidate->pos.x - moby->pos.x, candidate->pos.y - moby->pos.y);
        float score = dist + FastDiffRots(moby->rot.z, angle) * 5.0f;
        if (candidate == current) {
            score -= 2.0f;
        }
        if (score < *best_score) {
            *best = candidate;
            *best_score = score;
        }
    }
}

typedef struct {
    Moby *moby;
    f32 score;
} BestTarget;
/* The Gadgebots that can be a target, listed once in a frame. */
extern int gadgebot_target_cache_frame_gp SDATA(gadgebot_target_cache_frame_gp);
extern int cached_gadgebot_target_count_gp SDATA(cached_gadgebot_target_count_gp);
extern Moby *cached_gadgebot_target_mobies[];

/* Picks a target within `range` for an enemy: one of the Gadgebots that are out of their containers, or the hero.
   *current is the one it has now, and then the new one, 0 none.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00297d10.c, FUN_L06_002f34d8. */
void select_hero_or_gadgebot_target(Moby *moby, Moby **current, f32 range) {
    BestTarget best;
    Moby *m;
    s32 i;
    if (gadgebot_target_cache_frame_gp != blarg_frame_count) {
        gadgebot_target_cache_frame_gp = blarg_frame_count;
        cached_gadgebot_target_count_gp = 0;
        for (i = 0; (m = blarg_active_mobies[i]) != 0; i++) {
            if (m->oclass == MOBY_CLASS_GADGEBOT_857 && m->state >= GADGEBOT_WANDERS && m->state != GADGEBOT_THROWN) {
                s32 count = cached_gadgebot_target_count_gp;
                cached_gadgebot_target_count_gp = count + 1;
                cached_gadgebot_target_mobies[count] = m;
            }
        }
    }
    best.score = 999999.0f;
    best.moby = 0;
    for (i = 0; i < cached_gadgebot_target_count_gp; i++) {
        consider_moby_target_candidate(moby, *current, cached_gadgebot_target_mobies[i], &best.moby, &best.score,
                                       range);
    }
    consider_moby_target_candidate(moby, *current, g_hero.moby, &best.moby, &best.score, range);
    *current = best.moby;
}

/* handle_gadgebot_hit_knockback: a hit of an enemy throws a Gadgebot. Not while it hits itself, and hits of the hero
   and of other Gadgebots do not count.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00297d10.c, FUN_L06_002f3640. */
void handle_gadgebot_hit_knockback(Moby *moby) {
    GadgebotVars *vars = (GadgebotVars *)moby->pvars;
    if (moby->state != GADGEBOT_THROWN && moby->seq != GADGEBOT_ANIM_HITS && moby->next_seq != GADGEBOT_ANIM_HITS) {
        HitMessage *hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES | HIT_HURTS_HERO, 0);
        if (hit != 0) {
            VecQuad push;
            float push_yaw = fast_atan2(hit->push.f[0], hit->push.f[1]);
            Moby *source = (Moby *)hit->source;
            float yaw;
            yaw = push_yaw;
            if (source != g_hero_moby && source->oclass != moby->oclass) {
                int frames_sq = scale_ticks(80);
                frames_sq *= scale_ticks(80);
                vars->knock.unk_3D = 0;
                vars->knock.flags = 1 | 8;
                vars->knock.gravity = 4.0f / (float)frames_sq;
                set_knockback_arc(&vars->knock, 2.0f, 0.5f);
                push = *(VecQuad *)&hit->push;
                split_hit_push(&push, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, yaw, 4, 5, 2);
                {
                    float end_speed = g_frame_time + g_frame_time;
                    vars->knock.top_anim_time = 10.0f;
                    vars->knock.land_anim_time = 20.0f;
                    vars->knock.end_speed = end_speed;
                }
                Moby_PlaySound(2, 0, moby);
                moby->state = GADGEBOT_THROWN;
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
}

/* ---- Lights of the Gadgebots ---- */

/* A draw callback for a whole group of Gadgebots: the three lights of each that is on the screen. */
void draw_gadgebot_group_glow_effects(Moby *owner) {
    Moby *member;
    float size = 0.057f;
    int i;
    GadgebotVars *vars;
    Vec4A *lamp;
    if (gCheats[CHEAT_BIG_HEAD_CLANK] != 0) {
        size = 0.114f;
    }
    get_first_moby_in_group(&member, owner->group, 0, 0);
    while (member != 0) {
        if (member->visible != 0) {
            vars = (GadgebotVars *)member->pvars;
            if (member->oclass == owner->oclass) {
                lamp = vars->lamps;
                for (i = 2; i >= 0; i--) {
                    draw_glow_facing_camera(lamp, vars->glow_color, size, 0.08f);
                    lamp++;
                }
            }
        }
        get_next_moby_in_group(&member, member, 0, 0);
    }
}

/* What its lights show, alpha first. */
#define GADGEBOT_YELLOW 0x3228AAAA /* waits for an order */
#define GADGEBOT_GREEN 0x3228AA28 /* follows */
#define GADGEBOT_RED 0x322828AA /* attacks, or was thrown */
#define GADGEBOT_BLUE 0x32AA2828 /* uses something */
#define NO_MOBY_GROUP 255

/* The colour of a Gadgebot shows what it does, and goes up and down. The first of its group in each frame also asks for
   the lights of the whole group to be drawn. One without a group has none.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/unclassified_00297d10.c, FUN_L06_002f38c8. */
void update_gadgebot_glow_effects(Moby *moby) {
    GadgebotVars *vars;
    int color;
    int i;
    f32 pulse;
    int red, green, blue, alpha;

    if (moby->group == NO_MOBY_GROUP) {
        return;
    }
    vars = (GadgebotVars *)moby->pvars;
    color = GADGEBOT_YELLOW;
    if (moby->state == GADGEBOT_FOLLOWS || moby->state == GADGEBOT_STATE_6) {
        color = GADGEBOT_GREEN;
    } else if (moby->state == GADGEBOT_ATTACKS || moby->state == GADGEBOT_THROWN) {
        color = GADGEBOT_RED;
    } else if (moby->state == GADGEBOT_USES) {
        color = GADGEBOT_BLUE;
    }

    vars->glow_angle = FastAddRots(vars->glow_angle, g_frame_time * DEG(170));
    pulse = 0.5f * FastSin(vars->glow_angle) + 1.0f;

    red = color & 0xFF;
    blue = (color >> 16) & 0xFF;
    green = (color >> 8) & 0xFF;
    alpha = ((unsigned int)color) >> 24;

    red = truncate_float_to_s32((f32)red * pulse);
    if (red >= 256) {
        red = 255;
    }
    green = truncate_float_to_s32((f32)green * pulse);
    if (green >= 256) {
        green = 255;
    }
    blue = truncate_float_to_s32((f32)blue * pulse);
    if (blue >= 256) {
        blue = 255;
    }

    {
        int packed = alpha << 24;
        packed |= blue << 16;
        packed |= green << 8;
        packed |= red;
        moby->glow_color = FastTweenColor(moby->glow_color, packed, 0.1f);
    }

    for (i = 0; i < 3; i++) {
        moby_point_position(moby, i + 1, &vars->lamps[i]);
    }
    {
        int frame = blarg_frame_count;
        vars->glow_color = moby->glow_color;
        if (frame != 0) {
            int *p = vars->lamp_frame;
            if (frame != *p) {
                *p = frame;
                AddDrawCallback(draw_gadgebot_group_glow_effects, moby);
            }
        }
    }
}

/* ---- Iris door ---- */

extern float iris_door_turn_acceleration_degrees SDATA(iris_door_turn_acceleration_degrees);
extern float iris_door_turn_deceleration_degrees SDATA(iris_door_turn_deceleration_degrees);
extern float iris_door_turn_speed_degrees SDATA(iris_door_turn_speed_degrees);
/* 0: a door without an opener opens when the hero comes near. Nothing known changes it. */
extern float iris_door_hero_cannot_open SDATA(iris_door_hero_cannot_open);
extern float iris_door_blade_offset SDATA(iris_door_blade_offset);

#define IRIS_OPEN_ANGLE DEG(60)
#define IRIS_BLADE_ANGLE 45 /* degrees between two blades */
#define IRIS_HERO_RANGE 6.0f
#define IRIS_SHUTTLE_RANGE 20.0f

/*
 * An iris door (MOBY_CLASS_IRIS_DOOR): eight blades around its middle that turn away by 60 degrees and are hidden
 * then. The placed moby is the first blade and moves for all; it makes the other seven, of the same class. What opens
 * it: with IrisDoorVars.opener that moby, else a hero within 6. With a Moby.command it only does what the calls in
 * hangar_door_and_gas_vents.c tell it (iris_door_open, iris_door_close); by itself it never shuts again.
 */
void iris_door_update(Moby *m) {
    struct IrisDoorVars *d = (struct IrisDoorVars *)m->pvars;
    float offset[4];
    int i;
    int j;
    int k;
    int opens;

    switch (m->state) {
        case IRIS_DOOR_STARTS:
            d->shut_roll = m->rot.x;
            qcopy(&d->placed_pos, &m->pos);
            m->state = IRIS_DOOR_SHUT;
            for (i = 0; i < IRIS_BLADES; i++) {
                d->blades[i] = CreateMoby(MOBY_CLASS_IRIS_DOOR);
                d->blades[i]->update_dist = 64;
                d->blades[i]->draw_dist = 64;
                d->blades[i]->visible = 1;
                d->blades[i]->light = m->light;
                d->blades[i]->flags = m->flags;
                qcopy_nc(&d->blades[i]->pos, &m->pos);
                qcopy_nc(&d->blades[i]->rot, &m->rot);
                d->blades[i]->rot.x =
                    FastAddRots(d->blades[i]->rot.x, (float)((i + 1) * IRIS_BLADE_ANGLE) * DEG_TO_RAD);
                d->blades[i]->state = IRIS_BLADE_STARTS;
                euler_rotation_basis(&d->blades[i]->rot_row0, &d->blades[i]->rot);
            }
            break;
        case IRIS_BLADE_STARTS:
            d->shut_roll = m->rot.x;
            qcopy(&d->placed_pos, &m->pos);
            m->state = IRIS_BLADE_SHUT;
            vec_scale_to_length(offset, &m->rot_row2, iris_door_blade_offset);
            FastVecAdd(&m->pos, offset, &d->placed_pos);
            break;
        case IRIS_DOOR_SHUT:
            if (m->command == 0) {
                opens = 0;
                if (d->opener >= 0) {
                    if (blarg_mobys[d->opener].oclass == MOBY_CLASS_SHUTTLE_1448) {
                        if (vec_distance_xy(&g_hero.motion.pos, &blarg_mobys[d->opener].pos) < IRIS_SHUTTLE_RANGE) {
                            opens = 1;
                        }
                    } else if (blarg_mobys[d->opener].oclass == MOBY_CLASS_THRUSTER_PACK_LOCK_RED) {
                        opens = blarg_mobys[d->opener].command != 0;
                    } else {
                        opens = blarg_mobys[d->opener].state >= 3;
                    }
                } else {
                    if (vec_distance_xy(&m->pos, &g_hero.motion.pos) < IRIS_HERO_RANGE &&
                        iris_door_hero_cannot_open == 0.0f) {
                        opens = 1;
                    }
                }
                if (opens) {
                    for (j = 0; j < IRIS_BLADES; j++) {
                        if (d->blades[j]->state != IRIS_BLADE_SHUT) {
                            opens = 0;
                        }
                    }
                    if (opens) {
                        Moby_PlaySound(0, 0, m);
                        m->state = IRIS_DOOR_OPENS;
                        d->unk_18 = 0;
                        d->turn = 0.0f;
                        for (k = 0; k < IRIS_BLADES; k++) {
                            d->blades[k]->state = IRIS_BLADE_OPENS;
                        }
                    }
                }
            }
            /* fall through */
        case IRIS_BLADE_SHUT:
            vec_scale_to_length(offset, &m->rot_row2, iris_door_blade_offset);
            FastVecAdd(&m->pos, offset, &d->placed_pos);
            break;
        case IRIS_DOOR_OPENS:
        case IRIS_BLADE_OPENS:
            SteerAngleWithVelocity(&d->turn, IRIS_OPEN_ANGLE, &d->turn_velocity,
                                   iris_door_turn_acceleration_degrees * DEG_TO_RAD * g_frame_time_sq,
                                   iris_door_turn_deceleration_degrees * DEG_TO_RAD * g_frame_time_sq,
                                   iris_door_turn_speed_degrees * DEG_TO_RAD * g_frame_time);
            m->rot.x = FastSubRots(d->shut_roll, d->turn);
            if (d->turn >= IRIS_OPEN_ANGLE) {
                m->flags |= MOBY_HIDDEN;
                m->visible = 0;
                if (m->state == IRIS_DOOR_OPENS) {
                    m->state = IRIS_DOOR_OPEN;
                } else {
                    m->state = IRIS_BLADE_OPEN;
                }
            }
            break;
        case IRIS_DOOR_SHUTS:
        case IRIS_BLADE_SHUTS:
            SteerAngleWithVelocity(&d->turn, 0.0f, &d->turn_velocity,
                                   iris_door_turn_acceleration_degrees * DEG_TO_RAD * g_frame_time_sq,
                                   iris_door_turn_deceleration_degrees * DEG_TO_RAD * g_frame_time_sq,
                                   iris_door_turn_speed_degrees * DEG_TO_RAD * g_frame_time);
            m->rot.x = FastSubRots(d->shut_roll, d->turn);
            if (d->turn <= 0.0f) {
                if (m->state == IRIS_DOOR_SHUTS) {
                    m->state = IRIS_DOOR_SHUT;
                } else {
                    m->state = IRIS_BLADE_SHUT;
                }
            }
            break;
    }
}

/* ---- Energy sphere and its holder ---- */

enum SphereHolderState { HOLDER_STARTS = 0, HOLDER_HAS_SPHERE = 1, HOLDER_IS_EMPTY = 2 };

#define GLOW_RINGS 4
#define GLOW_TURN 255 /* a whole turn */
#define SPHERE_HEIGHT 0.85f /* above the holder */

typedef struct SphereHolderVars {
    f32 ring_turn[GLOW_RINGS]; /* 0x00 as in GoldBoltVars */
    f32 ring_spin[GLOW_RINGS]; /* 0x10 in each frame */
    s32 ring_timer[GLOW_RINGS]; /* 0x20 */
    f32 ring_size[GLOW_RINGS]; /* 0x30 */
    Moby *sphere; /* 0x40 */
} SphereHolderVars;

extern int blarg_moby_killed[];
extern void initialize_energy_sphere_holder_vars(Moby *);
extern void update_energy_sphere_holder_beam_effects(Moby *);

/* The word of the bits that say which mobys of this level were killed; bit save_id & 0x1F is the one of this moby. */
#define KILLED_WORD(moby) \
    (*(int *)(g_current_level_index * 256 + ((short)(moby)->save_id >> 5) * 4 + level_moby_killed))
#define KILLED_BIT(moby) (1 << ((moby)->save_id & 0x1F))

/*
 * A holder (MOBY_CLASS_ENERGY_SPHERE_HOLDER) with a sphere that floats above it. It passes the hits it gets on to the
 * sphere. When the sphere is gone, Moby.command is 1: the fields, fences and tubes that hang on it look at that. This
 * is saved; on Orxon it only counts at the next visit when the mission was done too.
 */
void energy_sphere_holder_update(Moby *m) {
    SphereHolderVars *d = (SphereHolderVars *)m->pvars;
    Moby *sphere;
    unsigned char *missions;
    switch (m->state) {
        case HOLDER_STARTS:
            if ((KILLED_WORD(m) >> (m->save_id & 0x1F) & 1) &&
                (g_current_level_index != LEVEL_ORXON ||
                 (missions = saved_mission_state, (missions + m->mission))[LEVEL_ORXON * 16] == MISSION_DONE)) {
                m->state = HOLDER_IS_EMPTY;
                m->command = 1;
                break;
            }
            sphere = CreateMoby(MOBY_CLASS_ENERGY_SPHERE_1040);
            sphere->update_dist = 64;
            sphere->visible = 1;
            sphere->draw_dist = 64;
            sphere->light = m->light;
            sphere->flags = m->flags | (MOBY_TAKES_HITS | MOBY_IS_TARGET);
            qcopy(&sphere->pos, &m->pos);
            sphere->rot.x = random_angle_radians();
            sphere->rot.y = random_angle_radians();
            sphere->rot.z = random_angle_radians();
            sphere->pos.z += SPHERE_HEIGHT;
            d->sphere = sphere;
            m->state = HOLDER_HAS_SPHERE;
            initialize_energy_sphere_holder_vars(m);
            KILLED_WORD(m) &= ~KILLED_BIT(m);
            blarg_moby_killed[(short)m->save_id >> 5] &= ~KILLED_BIT(m);
            break;
        case HOLDER_HAS_SPHERE: {
            HitMessage *hit = MobyGetHitMessage(m, HIT_HURTS_ENEMIES, 0);
            if (hit != 0) {
                PostHitMessage(d->sphere, (int)hit->source, HIT_FROM_MOBY, hit, &hit->push, 1.0f);
                m->hit_slot = MOBY_NO_HIT;
            }
            if ((signed char)d->sphere->state < 0) { /* from MOBY_GONE on */
                m->command = 1;
                m->state = HOLDER_IS_EMPTY;
                KILLED_WORD(m) |= KILLED_BIT(m);
                blarg_moby_killed[(short)m->save_id >> 5] |= KILLED_BIT(m);
            } else {
                update_energy_sphere_holder_beam_effects(m);
            }
            break;
        }
    }
}

/* Sets the rings of light behind the sphere to a start, each with its own spin; two are bigger. */
void initialize_energy_sphere_holder_vars(Moby *moby) {
    float *vars = (float *)moby->pvars; /* KEPT: SphereHolderVars as one array; by field the code is different */
    int *timer;
    float *turn = vars;
    int i;
    int ticks;

    for (i = GLOW_RINGS - 1; i >= 0; i--, turn++) {
        *turn = (float)random_integer_below(GLOW_TURN);
    }
    *(vars + 4) = -2.0f; /* ring_spin */
    *(vars + 5) = -4.25f;
    *(vars + 6) = 2.25f;
    *(vars + 7) = 4.5f;
    timer = (int *)(vars + 8);
    ticks = 63;
    for (i = GLOW_RINGS - 1; i >= 0; i--, timer++) {
        *timer = scale_ticks(ticks);
        ticks += 64;
    }
    vars[12] = 1.75f; /* ring_size */
    vars[13] = 2.25f;
    vars[15] = 1.75f;
    vars[14] = 2.25f;
}

extern int energy_sphere_holder_beam_color_start_gp SDATA(energy_sphere_holder_beam_color_start_gp);
extern int energy_sphere_holder_beam_color_end_gp SDATA(energy_sphere_holder_beam_color_end_gp);
extern int energy_sphere_holder_beam_blends_gp SDATA(energy_sphere_holder_beam_blends_gp);
extern int energy_sphere_holder_beam_texture_index_gp SDATA(energy_sphere_holder_beam_texture_index_gp);
extern int energy_sphere_holder_spark_color_gp SDATA(energy_sphere_holder_spark_color_gp);
extern float energy_sphere_holder_spark_size_scale_gp SDATA(energy_sphere_holder_spark_size_scale_gp);
extern int energy_sphere_holder_spark_lifetime_frames_gp SDATA(energy_sphere_holder_spark_lifetime_frames_gp);

/* Draws the four rings of light a bit behind the sphere, one after the other. In every fourth frame a spark flies from
   above or from below through the sphere. The gold bolt and the Infobot have the same rings. */
void update_energy_sphere_holder_beam_effects(Moby *m) {
    float pos[4];
    float step[4];
    float from[4];
    float way[4];
    SphereHolderVars *d = (SphereHolderVars *)m->pvars;
    int i;
    FastVecSub(pos, blarg_camera_pos, &d->sphere->pos);
    vec_scale_to_length(pos, pos, -0.3f);
    vec_scale_to_length(step, pos, 0.1f);
    FastVecAdd(pos, pos, &d->sphere->pos);
    for (i = 0; i < GLOW_RINGS; i++) {
        float progress;
        int color;
        d->ring_turn[i] += d->ring_spin[i];
        if ((float)GLOW_TURN <= d->ring_turn[i]) {
            d->ring_turn[i] -= (float)GLOW_TURN;
        } else if (d->ring_turn[i] <= 0.0f) {
            d->ring_turn[i] += (float)GLOW_TURN;
        }
        if (fast_dec_timer(&d->ring_timer[i])) {
            d->ring_timer[i] = scale_ticks(255);
        }
        progress = IntToFloat(scale_ticks(255) - d->ring_timer[i]) / (float)scale_ticks(255);
        color = FastTweenColor(energy_sphere_holder_beam_color_start_gp, energy_sphere_holder_beam_color_end_gp,
                               absolute_float(0.5f - progress));
        spawn_timed_sprite_particle(pos, color, truncate_float_to_s32(d->ring_turn[i]),
                                    energy_sphere_holder_beam_texture_index_gp, energy_sphere_holder_beam_blends_gp, 2,
                                    0, d->ring_size[i]);
        FastVecAdd(pos, pos, step);
    }
    if ((blarg_frame_count & 3) == 3 && m->visible != 0) {
        float side = 1.0f;
        if (blarg_frame_count & 4) {
            side = -1.0f;
        }
        clear_vector(from);
        from[2] += side * 0.9f;
        vec_scale_to_length(way, from, -2.0f / (float)scale_ticks(energy_sphere_holder_spark_lifetime_frames_gp));
        FastVecAdd(from, from, &m->pos);
        from[2] += SPHERE_HEIGHT;
        spawn_fading_glow_particle(
            from, way, energy_sphere_holder_spark_color_gp,
            (unsigned char)truncate_float_to_s32((float)scale_ticks(energy_sphere_holder_spark_lifetime_frames_gp)),
            (unsigned char)random_integer_below(255), 0, energy_sphere_holder_spark_size_scale_gp);
    }
}

/* ---- Places where one falls to death ---- */

#define DEATH_VOLUMES 32

typedef struct RespawnVolumeVars {
    s32 falls[DEATH_VOLUMES]; /* 0x00 boxes where Ratchet falls to his death with the scene for that, -1 none */
    s32 dies[DEATH_VOLUMES]; /* 0x80 boxes where the picture goes black at once */
} RespawnVolumeVars;

enum RespawnVolumeState { RESPAWN_VOLUME_STARTS = 0, RESPAWN_VOLUME_WATCHES = 1 };

/* Kills a hero who is inside of one of its boxes (MOBY_CLASS 1039). Whoever is not Ratchet always gets the black
   picture. Nothing happens on a flight with the fighter jet. */
void respawn_volume_update(Moby *moby) {
    RespawnVolumeVars *vars = (RespawnVolumeVars *)moby->pvars;
    Hero *hero;
    int *falls;
    int *dies;
    Moby *ship;
    int i;
    int j;

    switch (moby->state) {
        case RESPAWN_VOLUME_STARTS:
            moby->state = RESPAWN_VOLUME_WATCHES;
            moby->update_dist = 255;
            return;
        case RESPAWN_VOLUME_WATCHES:
            break;
        default:
            return;
    }
    hero = &g_hero;
    if (hero->state.current == HERO_STATE_RIDE) {
        ship = hero->ship_moby;
        if (ship != 0 && ship->state != MOBY_FREE && ship->state != MOBY_DELETED &&
            hero->ship_oclass == MOBY_CLASS_FIGHTER_JET_69) {
            return;
        }
    }
    falls = vars->falls;
    dies = vars->dies;
    for (i = 0; i < DEATH_VOLUMES; i++) {
        if (falls[i] >= 0 && is_point_in_cuboid(&g_hero.motion.pos, falls[i])) {
            Hero *who = &g_hero;
            if (who->vehicle_mode != HERO_AS_RATCHET) {
                FadeToBlack(scale_ticks(10));
                count_hero_death();
            } else if (who->state.current != HERO_STATE_FATAL_FALL) {
                l06_HeroEnterMoveState(HERO_STATE_FATAL_FALL, 1);
            }
        }
    }
    for (j = 0; j < DEATH_VOLUMES; j++) {
        if (dies[j] >= 0 && is_point_in_cuboid(&g_hero.motion.pos, dies[j])) {
            FadeToBlack(scale_ticks(10));
            count_hero_death();
        }
    }
}

/* ---- Energy sphere ---- */

extern void spawn_energy_sphere_destruction_particles(Moby *);

extern float energy_sphere_rotation_rate_x_degrees_gp SDATA(energy_sphere_rotation_rate_x_degrees_gp);
extern float energy_sphere_rotation_rate_y_degrees_gp SDATA(energy_sphere_rotation_rate_y_degrees_gp);
extern float energy_sphere_rotation_rate_z_degrees_gp SDATA(energy_sphere_rotation_rate_z_degrees_gp);
extern float blarg_energy_sphere_scale_factor SDATA(blarg_energy_sphere_scale_factor);

typedef struct EnergySphereVars {
    MobyTargetInfo *info; /* 0x00 MobyBlocks */
    u8 pad_04[28];
    MobyTargetInfo target_info; /* 0x20 */
    s32 voice; /* 0x60 of its loop, -1 none */
} EnergySphereVars;

enum EnergySphereState { SPHERE_STARTS = 0, SPHERE_TURNS = 1 };

/* The sphere (MOBY_CLASS_ENERGY_SPHERE_1040): it turns and hums until any hit that hurts enemies breaks it. */
void energy_sphere_update(Moby *moby) {
    EnergySphereVars *vars = (EnergySphereVars *)moby->pvars;
    if (MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0) != 0) {
        int voice;
        spawn_energy_sphere_destruction_particles(moby);
        Moby_PlaySound(1, 0, moby);
        voice = vars->voice;
        if (voice != -1) {
            VoicePoolRow *row = VOICE_ROW(voice);
            if (row->owner == moby && row->state != VOICE_FREE) {
                Sound_StopSlot(voice);
            }
        }
        vars->voice = -1;
        DeleteMoby(moby);
        return;
    }
    switch (moby->state) {
        case SPHERE_STARTS:
            set_moby_color(moby, 128, 128, 128);
            moby->scale = moby->pclass->scale * blarg_energy_sphere_scale_factor;
            vars->info = &vars->target_info;
            moby->state = SPHERE_TURNS;
            moby->flags |= 0x20;
            vars->voice = -1;
            /* fall through */
        case SPHERE_TURNS: {
            float turn_x = energy_sphere_rotation_rate_x_degrees_gp * DEG_TO_RAD * g_frame_time;
            float turn_y, turn_z;
            float angle = FastAddRots(moby->rot.x, turn_x);
            turn_y = energy_sphere_rotation_rate_y_degrees_gp * DEG_TO_RAD * g_frame_time;
            moby->rot.x = angle;
            angle = FastAddRots(moby->rot.y, turn_y);
            turn_z = energy_sphere_rotation_rate_z_degrees_gp * DEG_TO_RAD * g_frame_time;
            moby->rot.y = angle;
            moby->rot.z = FastAddRots(moby->rot.z, turn_z);
        }
    }
    if (voice_is_playing(moby, vars->voice) == 0) {
        vars->voice = Moby_PlaySound(0, VOICE_LOOPS, moby);
    }
}

/* KEPT: the arguments in another order, no result. */
extern void spawn_fading_glow_particle_v(void *, float, void *, int, int, int, int) __asm__("func_L00_00273F80");
extern float energy_sphere_destruction_speed_range_start_gp SDATA(energy_sphere_destruction_speed_range_start_gp);
extern float energy_sphere_destruction_speed_range_end_gp SDATA(energy_sphere_destruction_speed_range_end_gp);
extern float energy_sphere_destruction_scale_range_start_gp SDATA(energy_sphere_destruction_scale_range_start_gp);
extern float energy_sphere_destruction_scale_range_end_gp SDATA(energy_sphere_destruction_scale_range_end_gp);
/* There are two kinds of particles, each with colours between two. */
extern int energy_sphere_destruction_nonzero_branch_color_start_gp
    SDATA(energy_sphere_destruction_nonzero_branch_color_start_gp);
extern int energy_sphere_destruction_nonzero_branch_color_end_gp
    SDATA(energy_sphere_destruction_nonzero_branch_color_end_gp);
extern int energy_sphere_destruction_zero_branch_color_start_gp
    SDATA(energy_sphere_destruction_zero_branch_color_start_gp);
extern int energy_sphere_destruction_zero_branch_color_end_gp SDATA(energy_sphere_destruction_zero_branch_color_end_gp);
extern unsigned char l06_energy_sphere_destruction_particle_lifetime;

/* 40 particles in all directions when the sphere breaks. */
void spawn_energy_sphere_destruction_particles(Moby *moby) {
    float velocity[4];
    int i;
    for (i = 39; i >= 0; i--) {
        float size;
        int color;
        int life;
        int angle;
        random_vector(velocity, energy_sphere_destruction_speed_range_start_gp * g_frame_time,
                      energy_sphere_destruction_speed_range_end_gp * g_frame_time);
        size = random_float_between(energy_sphere_destruction_scale_range_start_gp,
                                    energy_sphere_destruction_scale_range_end_gp);
        if (random_integer_below(2) != 0) {
            color =
                FastTweenColor(energy_sphere_destruction_nonzero_branch_color_start_gp,
                               energy_sphere_destruction_nonzero_branch_color_end_gp, random_float_between(0.0f, 1.0f));
        } else {
            color =
                FastTweenColor(energy_sphere_destruction_zero_branch_color_start_gp,
                               energy_sphere_destruction_zero_branch_color_end_gp, random_float_between(0.0f, 1.0f));
        }
        life = l06_energy_sphere_destruction_particle_lifetime;
        angle = random_integer_below(255);
        spawn_fading_glow_particle_v(&moby->pos, size, velocity, color, life, (unsigned char)angle, 0);
    }
}
