/*
 * The follow camera: the one behind the hero (camera id 0). Its state is FollowCameraState in structs/camera.h. Each
 * frame it follows the hero, turns by the stick and by the hero's movement, keeps out of walls, and builds the view.
 * Retail has a few gadget and moby updates in front of it, which are here too. Starts at 0x002E1660 (was
 * vendor_002E1660.c).
 */
#include "common.h"
#include "callees.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/usage_stats.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/camera.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "enums/moby_class.h"
#include "enums/hero_state.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_ground_collision.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "game/system/memcard.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/collision_queries.h"
#include "overlays/shared/follow_camera_angle_blend.h"
#include "structs/gs_packet.h"
extern char g_hero[];
extern u8 hero_gravity_dir[];
extern char hero_pos[];
extern char g_controller_state[];
extern float g_controller_state_analog;
extern char g_hero_moby[];
extern int hero_control_mode;
extern int hero_current_state;
extern unsigned char hero_vehicle_mode NOT_SDA;
extern char pad_held[];

/* Hydrodisplacer effect emitter: only a spawn countdown. */
struct HydroEffectVars {
    u8 pad_00[4];
    s32 spawn_timer; /* 0x04: ticks until the next spawn */
};

/* Robot arm debris piece: flies with a velocity, spins, bounces off surfaces, explodes. */
struct RobotArmVars {
    Vec4A velocity; /* 0x00 */
    Vec4A spin; /* 0x10: euler spin angles */
    u8 offset[12]; /* 0x20: sphere centre offset in the moby frame */
    f32 radius; /* 0x2C: collision sphere radius */
    s32 timer; /* 0x30: ticks until the state changes */
    s32 flags; /* 0x34: bit 0 picks state 3, bit 1 the colour-swapped burst */
    f32 gravity; /* 0x38: subtracted from velocity.z each frame */
};

extern char hero_globals_base[];
extern float g_frame_time MACRO_ADDR;

/* while the countdown value is ready, scatter a spawn by the camera's offset and reroll the delay */
void emit_hydrodisplacer_effect(Moby *m) {
    struct HydroEffectVars *d = (struct HydroEffectVars *)m->pvars;
    float a[4];
    float b[4];
    struct Hero *pad;
    float f;
    if (fast_dec_timer(&d->spawn_timer)) {
        moby_point_position(m, 0, a);
        f = random_float_between(g_frame_time, g_frame_time * 3.0f);
        vec_scale_to_length(b, &m->rot_row1, -f);
        pad = (struct Hero *)g_hero;
        b[0] += pad->motion.displacement.f[0] * 0.8f;
        b[1] += pad->motion.displacement.f[1] * 0.8f;
        b[2] += pad->motion.displacement.f[2] + random_float_between(g_frame_time * -0.5f, g_frame_time + g_frame_time);
        spawn_drop_particle(a, b, 2, random_int_between(90, 120));
        d->spawn_timer = random_int_between(scale_ticks(5), scale_ticks(15));
    }
}
extern u8 *moby_array_start_r __asm__("D_L00_00160098") MACRO_ADDR;

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/vendor/002df730.c, FUN_L00_002e02e0. */
s32 can_use_hydrodisplacer_pad(void) {
    struct Hero *base;
    u8 *tbl;
    s32 v;
    s32 idx;
    u8 flags;
    base = (struct Hero *)g_hero;
    tbl = moby_array_start_r;
    v = *(s32 *)&base->ground_moby;
    flags = (u8) * (char *)&base->hydro_tank_full;
    tbl += *(s32 *)*(s32 *)((u8 *)v + 0x78) << 8;
    if (!flags) {
        if (tbl[0xBC] & 2)
            return 1;
    } else {
        if (tbl[0xBC] & 1)
            return 1;
    }
    return 0;
}
INCLUDE_ASM("asm/overlays", func_L00_002E17D4);
extern int scripted_camera_move_active MACRO_ADDR;
extern int gFadeLvl SDATA(gFadeLvl);

/* Ends the use of Hydrodisplacer station a: lets go of its camera if it was in use (state 4), and puts the hero back to
   idle. */
void end_hydrodisplacer_interaction(char *a) {
    if (((Moby *)a)->state == 4) {
        scripted_camera_move_active = 0;
        gFadeLvl = 0;
        jet_end_mount(3);
    }
    if (((struct Hero *)g_hero)->state.control_mode == HERO_MODE_HYDRODISPLACER) {
        HeroEnterMoveState(HERO_STATE_IDLE, 1);
    }
}
typedef struct {
    u8 pad[176];
    u8 b0;
    u8 pad1;
    s16 h;
    u8 pad2[76];
} E_2e03a0_2e03a0;
typedef struct {
    s32 fa_2e03a0;
    s32 b;
} P_2e03a0_2e03a0;
typedef struct {
    u8 pad[24];
    f32 z;
    u8 pad1[4];
    u8 state;
    u8 pad2[19];
    u16 fl;
    u8 pad3[18];
    f32 ang;
    u8 pad4[44];
    P_2e03a0_2e03a0 *p;
    u8 pad5[52];
    u8 b0;
    u8 pad6;
    s16 h;
} M_2e03a0_2e03a0;
extern f32 g_frame_time MACRO_ADDR;
extern u8 pilots_helmet_missing_cutscene_format[];
extern u8 pilots_helmet_already_owned_message[];
extern u8 pilots_helmet_missing_segment_switch_format[];
extern u8 pilots_helmet_acquired_message[];
extern s32 cinematic_mode MACRO_ADDR;
extern s32 banner_display_ticks MACRO_ADDR;
extern u16 pilots_helmet_help_record[];
extern E_2e03a0_2e03a0 *moby_array_start SDATA(moby_array_start);
typedef struct {
    u8 pad[1108];
    u8 arr[1];
} T_2e03a0_2e03a0;
extern T_2e03a0_2e03a0 current_level_state;
extern T_2e03a0_2e03a0 checkpoint_level_state;
extern u8 mission_state[] MACRO_ADDR;
extern short g_current_level_index SDATA(g_current_level_index);
extern u8 saved_mission_state[];
extern s32 g_hero_pending_item_2[];
extern u8 item_available[];

extern void emit_moby_color_cycling_particles_r(void *) __asm__("func_L00_002E1C38");

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e03a0. */
void pilots_helmet_update(M_2e03a0_2e03a0 *m) {
    P_2e03a0_2e03a0 *p = m->p;
    char *g;
    E_2e03a0_2e03a0 *e;
    u32 k;
    s32 n;

    m->ang = FastAddRots(m->ang, g_frame_time * DEG(90));
    switch (m->state) {
        case 0:
            initialize_moby_particle_effect(m);
            if (p->fa_2e03a0 == -1)
                STUB_printf(pilots_helmet_missing_cutscene_format, m->h);
            if (item_available[ITEM_PILOTS_HELMET]) {
                STUB_printf(pilots_helmet_already_owned_message);
                DeleteMoby(m);
                return;
            }
            m->state = 1;
            m->z += 1.0f;
            break;
        case 1:
            emit_moby_color_cycling_particles_r(m);
            g = hero_pos;
            if (vec_distance_xy((char *)m + 0x10, g) < 3.0f) {
                g -= 128;
                if (absolute_float(m->z - *(f32 *)(g + 0x88)) < 2.0f && *(s32 *)(g + 0x22A8)) {
                    m->fl |= 0x41;
                    if (p->fa_2e03a0 != -1)
                        start_scene(p->fa_2e03a0);
                    else
                        STUB_printf(pilots_helmet_missing_cutscene_format, m->h);
                    m->state = 2;
                }
            }
            break;
        case 2:
            if (cinematic_mode == 2)
                return;
            STUB_printf(pilots_helmet_acquired_message);
            queue_dialogue_message(TEXT_FOUND_PILOTS_HELMET, -1);
            banner_display_ticks = 180;
            grant_inventory_item(ITEM_PILOTS_HELMET, 1);
            if (pilots_helmet_help_record[0] == 0)
                help_request(HELP_GOT_PILOTS_HELMET, 52);
            if (p->b != -1) {
                current_level_state.arr[(moby_array_start)[p->b].h] = (moby_array_start)[p->b].b0 + 2;
                if ((moby_array_start)[p->b].b0 == 255 ||
                    (mission_state[(moby_array_start)[p->b].b0] != 255 &&
                     saved_mission_state[(moby_array_start)[p->b].b0 + (*(s32 *)&g_current_level_index) * 16] == 255)) {
                    checkpoint_level_state.arr[(moby_array_start)[p->b].h] = (moby_array_start)[p->b].b0 + 2;
                }
            } else {
                STUB_printf(pilots_helmet_missing_segment_switch_format, m->h);
            }
            if (m->b0 != 255)
                jet_clear_persistent(m->b0);
            g_hero_pending_item_2[0] = 7;
            m->state = 3;
            break;
        case 3:
            memcard_Save(0, -1);
            DeleteMoby(m);
            break;
    }
}
extern float g_debug_camera[];

extern int truncate_float_to_s32(float);
extern unsigned char *PartType59Spawn_v(float f, void *pos, int a1, unsigned char a2, int idx, int flag, int s,
                                        int mode) __asm__("func_L00_00273E08");

typedef struct {
    char pad[16];
    float spin[4]; /* a turn is 255 */
    float spin_speed[4]; /* per frame */
    int timer[4]; /* frames left of the colour */
    float size[4];
} FxData;

/* Draws the four spinning sprites of a moby's effect.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e0788. */
void emit_moby_color_cycling_particles(char *p) {
    float v[8];
    FxData *m = ((FxData *)((Moby *)p)->pvars);
    float *a;
    int *t;
    int i, j, c, k;
    float f, g;
    j = 0;
    p += 16;
    FastVecSub(v, g_debug_camera, (float *)p);
    t = m->timer;
    a = m->spin;
    vec_scale_to_length(v, v, -0.3f);
    vec_scale_to_length(&v[4], v, 0.1f);
    FastVecAdd(v, v, p);
    for (i = 3; i >= 0; i--) {
        f = *a + m->spin_speed[j];
        *a = f;
        if (f >= 255.0f) {
            *a = f - 255.0f;
        } else if (f <= 0.0f) {
            *a = f + 255.0f;
        }
        if (fast_dec_timer(t)) {
            m->timer[j] = scale_ticks(255);
        }
        t++;
        g = IntToFloat(scale_ticks(255) - m->timer[j]);
        g = g / (float)scale_ticks(255);
        c = FastTweenColor(0x4040FFFF, 0x1040FFFF, absolute_float(0.5f - g));
        k = truncate_float_to_s32(*a++);
        PartType59Spawn_v(m->size[j], v, c, k, 53, 1, 2, 0);
        j++;
        FastVecAdd(v, v, &v[4]);
    }
}
extern s32 beam_slot_state[] MACRO_ADDR;
extern s32 beam_amplitude_phase[] MACRO_ADDR;
extern s32 beam_twist_phase[] MACRO_ADDR;
extern s32 beam_swell_phase[] MACRO_ADDR;
extern s32 beam_endpoint_light[] MACRO_ADDR;
extern s32 beam_tip_light[] MACRO_ADDR;
extern s32 beam_endpoint_effect_flags[] MACRO_ADDR;
extern s32 beam_endpoint_spark_tag_mode[] MACRO_ADDR;
extern s32 beam_texture_scroll[] MACRO_ADDR;
extern s32 beam_slot_id[] MACRO_ADDR;

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e1f28. */
s32 register_beam_slot(s32 id, s32 a, s32 b) {
    s32 i, j;
    for (i = 0; i < 3; i++) {
        if (beam_slot_id[i] == id)
            return 1;
    }
    for (j = 0; j < 3; j++) {
        if (beam_slot_id[j] == 0) {
            beam_slot_id[j] = id;
            beam_amplitude_phase[j] = 0;
            beam_twist_phase[j] = 0;
            beam_swell_phase[j] = 0;
            beam_endpoint_light[j] = -1;
            beam_tip_light[j] = -1;
            beam_endpoint_effect_flags[j] = a;
            beam_endpoint_spark_tag_mode[j] = b;
            beam_texture_scroll[j] = 0;
            beam_slot_state[j] = 1;
            return 1;
        }
    }
    return 0;
}

extern int beam_slot_state[];
extern int beam_tip_light[];
extern int beam_endpoint_light[];
extern int beam_slot_id[];

/* Frees the beam slot that belongs to id, with its two lights. Returns 1 if there was one. */
int release_beam_slot_by_id(int id) {
    unsigned int i;
    for (i = 0; (int)i < 3; i++) {
        if (beam_slot_id[i] == id) {
            beam_slot_state[i] = 0;
            beam_slot_id[i] = 0;
            if (beam_endpoint_light[i] != -1) {
                release_point_light_slot(beam_endpoint_light[i]);
                beam_endpoint_light[i] = -1;
            }
            if (beam_tip_light[i] != -1) {
                release_point_light_slot(beam_tip_light[i]);
                beam_tip_light[i] = -1;
            }
            return 1;
        }
    }
    return 0;
}
extern int beam_slot_state[] MACRO_ADDR;
extern int beam_endpoint_light[] MACRO_ADDR;
extern int beam_tip_light[] MACRO_ADDR;
extern int beam_slot_id[] MACRO_ADDR;
/* Frees one slot: clears its two state words and releases its two handles. MACRO_ADDR arrays, as the NTSC decomp declares them. */
void release_beam_slot(int i) {
    int v;
    v = beam_endpoint_light[i];
    beam_slot_state[i] = 0;
    beam_slot_id[i] = 0;
    if (v != -1) {
        release_point_light_slot(v);
        beam_endpoint_light[i] = -1;
    }
    if (beam_tip_light[i] != -1) {
        release_point_light_slot(beam_tip_light[i]);
        beam_tip_light[i] = -1;
    }
}
typedef struct {
    unsigned char b[64];
} B002E3640;
typedef struct {
    unsigned char b[16];
} Q002E3640;
extern B002E3640 beam_transforms[];
extern Q002E3640 beam_endpoints[];

/* Finds the slot holding handle id, advances its state word and stores the 0x40-byte matrix and the vector for it. */
int set_beam_origin_transform_and_endpoint(int id, void *src, void *v) {
    int i;
    for (i = 0; i < 3; i++) {
        if (id == beam_slot_id[i]) {
            if (beam_slot_state[i] == 1)
                beam_slot_state[i] = 2;
            else if (beam_slot_state[i] == 4)
                beam_slot_state[i] = 3;
            FastMemCopy(&beam_transforms[i], src, 64);
            qcopy(&beam_endpoints[i], v);
            return 1;
        }
    }
    return 0;
}
typedef float Vec_2E3700[4] __attribute__((aligned(16)));
typedef struct {
    float x, y, z, w;
} Pt;
typedef struct {
    char pad0[48];
    float v30[4];
} Slot;
typedef struct {
    float v[4];
    char pad10[48];
} End;
typedef struct {
    float v[4];
} Q_2E3700;
typedef struct {
    char pad0[16];
    float f10;
    short f14;
    short f16;
    int f18;
} PartSub;
typedef struct {
    char pad0[10];
    short fA;
    float fC;
    char pad10[16];
    PartSub sub;
} Part;
typedef struct {
    char pad0[16];
    float v10[3];
    float f1C;
} Snd;
extern Slot beam_origin_transforms_r[] __asm__("D_L00_001E7070");
extern End beam_origin_transforms_translation_r[] __asm__("D_L00_001E70A0");
extern Q_2E3700 beam_endpoints_r[] __asm__("D_L00_001E7130");
extern Q_2E3700 beam_tip_positions_r[] __asm__("D_L00_001E7160");
extern Pt beam_strand_points_r[][20] __asm__("D_L00_001E7190");
extern Snd level_point_lights[];
extern char veldin1_zero_vec_r[] __asm__("D_L00_0015F660") MACRO_ADDR;
extern int beam_slot_states_r[] __asm__("D_L00_00161CC8") MACRO_ADDR;
extern float beam_strand_wave_phase_r[] __asm__("D_L00_00161CD8") MACRO_ADDR;
extern float beam_strand_twist_phase_r[] __asm__("D_L00_00161CE8") MACRO_ADDR;
extern float beam_strand_sway_phase_r[] __asm__("D_L00_00161CF8") MACRO_ADDR;
extern int beam_origin_light_slots_r[] __asm__("D_L00_00161D08") MACRO_ADDR;
extern int beam_tip_light_slots_r[] __asm__("D_L00_00161D18") MACRO_ADDR;
extern int beam_light_flags_r[] __asm__("D_L00_00161D28") MACRO_ADDR;
extern int beam_spark_style_r[] __asm__("D_L00_00161D38") MACRO_ADDR;
extern int beam_slot_ids_r[] __asm__("D_L00_00161D58") MACRO_ADDR;
extern float D_L00_00161CC0_2E3700 SDATA(D_L00_00161CC0);

extern Part *spawn_mode_controlled_rotating_alpha_fade_particle_r(void *, void *, int,
                                                                  int) __asm__("func_L00_002757E8");

/* Per-frame update of one beam slot: lays out the two 20-point strips between the slot's ends
   (a sine wave and a noisy one), spawns sparks at both ends and keeps the two looping sounds
   at the ends. */
void update_slot_panes_and_effects(int unused, int idx) {
    Vec_2E3700 d;
    Vec_2E3700 dir;
    Vec_2E3700 side;
    Vec_2E3700 up;
    Vec_2E3700 from;
    Vec_2E3700 d2;
    Vec_2E3700 tip;
    Vec4 vel;
    Vec_2E3700 pos;
    int k = idx * 2;
    int k1 = k + 1;
    float step;
    float ang;
    float one;
    Pt *p;
    int i;
    int j;
    int n;

    FastVecSub(d, &beam_endpoints_r[idx], &beam_origin_transforms_translation_r[idx]);
    step = FastVecLength(d) / 20.0f;
    if (beam_slot_states_r[idx] == 2) {
        beam_slot_states_r[idx] = 3;
        for (i = 0; i < 20; i++) {
            Pt *a = &beam_strand_points_r[k][i];
            Pt *b = &beam_strand_points_r[k1][i];

            a->x = step * (float)i;
            a->y = a->z = 0.0f;
            a->w = 1.0f;
            b->x = step * (float)i;
            b->y = b->z = 0.0f;
            b->w = 1.0f;
        }
    }
    beam_strand_wave_phase_r[idx] = FastAddRots(beam_strand_wave_phase_r[idx], DEG(10));
    beam_strand_twist_phase_r[idx] = FastSubRots(beam_strand_twist_phase_r[idx], DEG(46));
    beam_strand_sway_phase_r[idx] = FastAddRots(beam_strand_sway_phase_r[idx], 0.05236f);
    ang = 360.0f / (IntToFloat(20) * 0.5f) * DEG_TO_RAD;
    for (j = 0; j < 19; j++) {
        float fj = (float)j;
        float a = IntToFloat(j) / IntToFloat(20) * 0.3f + 0.1f;
        Pt *p = &beam_strand_points_r[k][j];

        a = a * FastSin(normalize_angle(beam_strand_wave_phase_r[idx] + fj * ang));
        p->y = 0.0f;
        p->w = 1.0f;
        p->z = a;
        p->x = step * fj;
    }
    qcopy_nc(from, &beam_origin_transforms_translation_r[idx]);
    one = 1.0f;
    FastVecSub(d2, &beam_endpoints_r[idx], from);
    vec_scale_to_length(dir, d2, one);
    FastVecCross(side, dir, hero_gravity_dir);
    vec_scale_to_length(side, side, -1.0f);
    FastVecCross(up, side, dir);
    transform_vector(tip, &beam_strand_points_r[k][18], dir);
    qcopy(&beam_tip_positions_r[idx], tip);
    p = beam_strand_points_r[k1];
    for (n = 0; n < 19; n++) {
        float fn = (float)n;
        float s;
        float t;
        float a;
        float b;
        float c;

        p->z = 0.0f;
        s = normalize_angle(beam_strand_twist_phase_r[idx] + fn * 0.99483764f);
        t = normalize_angle(beam_strand_sway_phase_r[idx] + fn * 0.20944f);
        a = FastSin(t) * 0.5f;
        b = FastSin(s);
        c = randf_sym(0.0f, 0.2f);
        p->z += a * b + c;
        p->y = FastCos(s) * 0.3f;
        p->w = 1.0f;
        p->x = step * fn;
        p++;
    }
    {
        float one;
        float r = random_float_between(0.01f, 0.05f);
        float a;

        one = 1.0f;
        a = randf_sym(DEG(20), DEG(40));
        vel.q = 0;
        vel.f[0] = one;
        vel.f[3] = one;
        vel.f[0] = r * FastCos(a);
        vel.f[1] = r * FastSin(a);
        transform_vector_by_basis(&vel, &vel, &beam_origin_transforms_r[idx]);
        spawn_mode_controlled_rotating_alpha_fade_particle_r(beam_origin_transforms_r[idx].v30, &vel, 127,
                                                             beam_slot_ids_r[idx]);
        if (random_integer_below(3) == 0) {
            Part *p;

            FastVecScale(pos, &beam_origin_transforms_r[idx], 0.3f);
            FastVecAdd(pos, pos, beam_origin_transforms_r[idx].v30);
            p = spawn_mode_controlled_rotating_alpha_fade_particle_r(pos, veldin1_zero_vec_r, 127,
                                                                     beam_slot_ids_r[idx]);
            if (p != 0) {
                PartSub *q = &p->sub;

                p->fC = 120000.0f;
                p->fA = scale_ticks(4);
                q->f10 = one / IntToFloat(p->fA);
                q->f18 = 0x7F7F7F;
                if (beam_spark_style_r[idx] == 1)
                    q->f16 = 1;
            }
        }
        random_float_between(0.01f, 0.05f);
        random_spherical_offset(&vel, 0.01f, 0.05f);
        spawn_mode_controlled_rotating_alpha_fade_particle_r(tip, &vel, 127, beam_slot_ids_r[idx]);
        if (random_integer_below(3) == 0) {
            Part *p = spawn_mode_controlled_rotating_alpha_fade_particle_r(tip, veldin1_zero_vec_r, 127,
                                                                           beam_slot_ids_r[idx]);

            if (p != 0) {
                PartSub *q = &p->sub;

                p->fC = 120000.0f;
                p->fA = scale_ticks(4);
                q->f10 = 1.0f / IntToFloat(p->fA);
                q->f18 = 0x7F7F7F;
                if (beam_spark_style_r[idx] == 1)
                    q->f16 = 2;
            }
        }
    }
    if (beam_light_flags_r[idx] != 0) {
        if (beam_light_flags_r[idx] & 1) {
            qcopy(pos, &beam_origin_transforms_translation_r[idx]);
            pos[2] -= 0.25f;
            if (beam_origin_light_slots_r[idx] == -1) {
                beam_origin_light_slots_r[idx] =
                    allocate_colored_effect_slot(pos, D_L00_00161CC0_2E3700, 0.0f, 1.0f, 1.0f, 2.0f);
            }
            if (beam_origin_light_slots_r[idx] >= 0) {
                Snd *s = &level_point_lights[beam_origin_light_slots_r[idx]];

                qcopy(s->v10, pos);
                s->f1C = D_L00_00161CC0_2E3700;
            }
        }
        if (beam_light_flags_r[idx] & 2) {
            tip[2] += 0.5f;
            if (beam_tip_light_slots_r[idx] == -1) {
                beam_tip_light_slots_r[idx] =
                    allocate_colored_effect_slot(tip, D_L00_00161CC0_2E3700, 0.0f, 1.0f, 1.0f, 2.0f);
            }
            if (beam_tip_light_slots_r[idx] >= 0) {
                Snd *s = &level_point_lights[beam_tip_light_slots_r[idx]];

                qcopy(s->v10, tip);
                s->f1C = D_L00_00161CC0_2E3700;
            }
        }
    }
}
typedef struct {
    char b[320];
} Pane;
extern float beam_texture_scroll_f[] __asm__("D_L00_00161D48") MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern Pane beam_strands[];

extern void draw_beam_endpoint_quads_with_glow(int, int);
extern void draw_beam_strand_with_glow(int, int, void *, int, int, int);

/* Scrolls and draws the two panes of each active slot (3 slots). */
void draw_active_beam_slots(char *m) {
    int *d = ((int *)((Moby *)m)->pvars);
    int i;
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    for (i = 0; i < 3; i++) {
        float f;
        int a, b;
        int k, k1;
        if (beam_slot_id[i] == 0 || beam_slot_state[i] < 2)
            continue;
        k = i << 1;
        k1 = k + 1;
        f = beam_texture_scroll_f[i] - frame_scale * 0.2f;
        beam_texture_scroll_f[i] = f;
        if (f <= -8.0f)
            beam_texture_scroll_f[i] = f + 8.0f;
        draw_beam_endpoint_quads_with_glow(beam_slot_id[i], i);
        a = d[1] + 0x28;
        b = d[0] + 0x28;
        draw_beam_strand_with_glow(a, b, &beam_strands[k], 128, 64, i);
        draw_beam_strand_with_glow(a, b, &beam_strands[k1], 48, 16, i);
    }
}

typedef struct {
    Vec4 a, b, c, d;
} Tbl;
extern Tbl l00_beam_strand_axis_and_origin_slots[];
extern long GetEffectTex_v(int) __asm__("func_001F4868");

/* Builds the two blend quads from the slot tables and draws them along the
   19-step trail in a2. */
struct GeometryQuad {
    Vec4 positions[4];
    u32 colors[4];
    f32 texture_coordinates[4][2];
    struct {
        u64 value;
    } reserved;
    u64 texture;
    u64 texture_state;
    u64 primitive;
};

/* Draw a beam strand along curved points as textured quads, with a wider glow strand around it. */
void draw_beam_strand_with_glow(int texture_id, int glow_texture_id, void *points, int alpha, int glow_alpha,
                                int slot) {
    struct GeometryQuad quads[2];
    Vec4 width, glow_width;
    Vec4 basis[4];
    Vec4 transform[4];
    Vec4 direction, from, to;
    float zero, half_width, uv_offset;
    int color, glow_color;
    int i;

    quads[0].texture = GetEffectTex_v(texture_id);
    color = (alpha << 24) | 0x7F7F7F;
    quads[0].primitive = 0x8000000048L;
    quads[0].texture_state = 0xFF9000000260L;
    quads[0].reserved.value = 0;
    quads[0].colors[0] = quads[0].colors[1] = quads[0].colors[2] = quads[0].colors[3] = color;
    quads[1].texture = GetEffectTex_v(glow_texture_id);
    *(int *)&quads[1].texture_coordinates[0][1] = 0;
    glow_color = (glow_alpha << 24) | 0x7F4040;
    zero = quads[1].texture_coordinates[0][1];
    uv_offset = *(float *)&beam_texture_scroll[slot];
    quads[1].colors[0] = quads[1].colors[1] = quads[1].colors[2] = quads[1].colors[3] = glow_color;
    quads[1].primitive = quads[0].primitive;
    quads[1].texture_state = quads[0].texture_state;
    quads[1].reserved.value = quads[0].reserved.value;
    quads[1].texture_coordinates[0][0] = 1.0f;
    quads[1].texture_coordinates[1][0] = 1.0f;
    quads[1].texture_coordinates[1][1] = 1.0f;
    quads[1].texture_coordinates[2][0] = 0.0f;
    quads[1].texture_coordinates[2][1] = 0.0f;
    quads[1].texture_coordinates[3][0] = 0.0f;
    quads[1].texture_coordinates[3][1] = 1.0f;
    quads[0].texture_coordinates[1][0] = quads[0].texture_coordinates[0][0] = uv_offset + zero;
    quads[0].texture_coordinates[0][1] = zero;
    quads[0].texture_coordinates[1][1] = 1.0f;
    quads[0].texture_coordinates[3][0] = quads[0].texture_coordinates[2][0] = uv_offset + 1.0f;
    quads[0].texture_coordinates[2][1] = zero;
    quads[0].texture_coordinates[3][1] = 1.0f;
    half_width = 0.6f;
    if (((struct Moby *)beam_slot_id[slot])->oclass == MOBY_CLASS_PLASMABOT_28)
        half_width = 0.3f;
    width.q = 0;
    glow_width.q = 0;
    glow_width.f[2] = half_width + half_width;
    width.f[3] = 1.0f;
    width.f[2] = half_width;
    glow_width.f[3] = 1.0f;

    qcopy(&basis[0], &l00_beam_strand_axis_and_origin_slots[slot].a);
    FastVecSub((float *)&basis[1], g_debug_camera, (float *)&l00_beam_strand_axis_and_origin_slots[slot].c);
    FastVecScale(&basis[1], &basis[1], 1.0f);
    FastVecCross(&basis[2], &basis[1], &basis[0]);
    vec_scale_to_length(&basis[2], &basis[2], 1.0f);
    FastVecCross(&basis[0], &basis[2], &basis[1]);
    qcopy(&basis[3], &l00_beam_strand_axis_and_origin_slots[slot].c);
    qcopy(&transform[3], &l00_beam_strand_axis_and_origin_slots[slot].c);
    FastVecSub((float *)&direction, (float *)&beam_endpoints[slot], (float *)&transform[3]);
    vec_scale_to_length(&transform[0], &direction, 1.0f);
    FastVecCross(&transform[1], &transform[0], (char *)&hero_gravity_dir);
    vec_scale_to_length(&transform[1], &transform[1], -1.0f);
    FastVecCross(&transform[2], &transform[1], &transform[0]);

    qcopy(&quads[0].positions[0], &width);
    FastVecScale(&quads[0].positions[1], &quads[0].positions[0], -1.0f);
    qcopy(&quads[1].positions[0], &glow_width);
    FastVecScale(&quads[1].positions[1], &quads[1].positions[0], -1.0f);
    transform_vector(&from, &((Vec4 *)points)[0], &transform);
    transform_vector(&to, &((Vec4 *)points)[1], &transform);
    FastVecSub((float *)&basis[0], (float *)&to, (float *)&from);
    vec_scale_to_length(&basis[0], &basis[0], 1.0f);
    FastVecSub((float *)&basis[1], g_debug_camera, (float *)&from);
    FastVecCross(&basis[2], &basis[1], &basis[0]);
    vec_scale_to_length(&basis[2], &basis[2], 1.0f);
    FastVecCross(&basis[1], &basis[0], &basis[2]);
    qcopy(&basis[3], &from);
    transform_vector(&quads[0].positions[0], &quads[0].positions[0], &basis);
    transform_vector(&quads[0].positions[1], &quads[0].positions[1], &basis);
    transform_vector(&quads[1].positions[0], &quads[1].positions[0], &basis);
    transform_vector(&quads[1].positions[1], &quads[1].positions[1], &basis);

    i = 1;
    do {
        float taper, scroll;
        qcopy(&quads[0].positions[2], &width);
        FastVecScale(&quads[0].positions[3], &quads[0].positions[2], -1.0f);
        qcopy(&quads[1].positions[2], &glow_width);
        FastVecScale(&quads[1].positions[3], &quads[1].positions[2], -1.0f);
        transform_vector(&from, &((Vec4 *)points)[i], &transform);
        transform_vector(&to, &((Vec4 *)points)[i + 1], &transform);
        FastVecSub((float *)&basis[0], (float *)&to, (float *)&from);
        vec_scale_to_length(&basis[0], &basis[0], 1.0f);
        FastVecSub((float *)&basis[1], g_debug_camera, (float *)&from);
        FastVecCross(&basis[2], &basis[1], &basis[0]);
        vec_scale_to_length(&basis[2], &basis[2], 1.0f);
        FastVecCross(&basis[1], &basis[0], &basis[2]);
        qcopy(&basis[3], &from);
        transform_vector(&quads[0].positions[2], &quads[0].positions[2], &basis);
        transform_vector(&quads[0].positions[3], &quads[0].positions[3], &basis);
        transform_vector(&quads[1].positions[2], &quads[1].positions[2], &basis);
        transform_vector(&quads[1].positions[3], &quads[1].positions[3], &basis);
        if (i == 1) {
            int saved_color = quads[0].colors[0];
            int saved_glow_color = quads[1].colors[0];
            quads[0].colors[0] = quads[0].colors[1] = 0xFFFFFF;
            quads[1].colors[0] = quads[1].colors[1] = 0x7F4040;
            draw_world_quad(&quads[0], 0, 0);
            draw_world_quad(&quads[1], 0, 0);
            quads[0].colors[0] = quads[0].colors[1] = quads[0].colors[2] = quads[0].colors[3] = saved_color;
            quads[1].colors[0] = quads[1].colors[1] = quads[1].colors[2] = quads[1].colors[3] = saved_glow_color;
        } else {
            draw_world_quad(&quads[0], 0, 0);
            draw_world_quad(&quads[1], 0, 0);
        }
        qcopy(&quads[0].positions[0], &quads[0].positions[2]);
        qcopy(&quads[0].positions[1], &quads[0].positions[3]);
        qcopy(&quads[1].positions[0], &quads[1].positions[2]);
        qcopy(&quads[1].positions[1], &quads[1].positions[3]);
        taper = cubic_hermite_scalar(-1.0f, zero, 1.0f, zero, IntToFloat(i) / IntToFloat(20));
        scroll = beam_texture_scroll_f[slot];
        quads[0].texture_coordinates[0][0] = scroll + zero;
        quads[0].texture_coordinates[0][1] = zero;
        quads[0].texture_coordinates[1][0] = scroll + zero;
        quads[0].texture_coordinates[1][1] = 1.0f;
        quads[0].texture_coordinates[2][0] = scroll + 1.0f;
        quads[0].texture_coordinates[2][1] = zero;
        quads[0].texture_coordinates[3][0] = scroll + 1.0f;
        quads[0].texture_coordinates[3][1] = 1.0f;
        width.f[2] = half_width + (0.05f - half_width) * taper;
        glow_width.f[2] = width.f[2] + width.f[2];
        i++;
    } while (i < 19);
}
typedef struct {
    f32 v[4][4];
    s32 col[4];
    f32 uv[4][2];
    s64 r70;
    s64 r78;
    u64 r80;
    u64 r88;
} Q_e3388;
typedef struct {
    f32 v[4];
    u8 pad[48];
} T_e3388;
extern T_e3388 beam_origins[];
extern f32 beam_tip_positions[][4];
extern f32 beam_endpoint_quad_local_vertices[4][4];
extern u8 g_debug_camera_r[] __asm__("D_L00_00166EC0");

s64 GetEffectTex_v(s32) __asm__("func_001F4868");

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e3388. */
void draw_beam_endpoint_quads_with_glow(s32 unused, s32 idx) {
    Q_e3388 q;
    f32 a[4] __attribute__((aligned(16)));
    f32 b[4] __attribute__((aligned(16)));
    f32 c[4] __attribute__((aligned(16)));
    f32 d[4] __attribute__((aligned(16)));
    f32 e[4] __attribute__((aligned(16)));
    f32 s;
    s32 i;
    s32 j;

    qcopy(d, &beam_origins[idx]);
    d[3] = 1.0f;
    FastVecSub(a, g_debug_camera_r, d);
    vec_scale_to_length(a, a, 1.0f);
    FastVecCross(b, a, hero_gravity_dir);
    vec_scale_to_length(b, b, -1.0f);
    FastVecCross(c, b, a);
    q.r78 = GetEffectTex_v(11);
    q.r88 = 0xFF00000044;
    q.r80 = 0xFF9000000260;
    q.r70 = 5;
    q.col[3] = -1;
    q.col[2] = -1;
    q.col[1] = -1;
    q.col[0] = -1;
    q.uv[0][0] = 0.0f;
    q.uv[0][1] = 0.0f;
    q.uv[1][0] = 0.0f;
    q.uv[1][1] = 1.0f;
    q.uv[2][0] = 1.0f;
    q.uv[2][1] = 0.0f;
    q.uv[3][0] = 1.0f;
    q.uv[3][1] = 1.0f;
    s = random_float_between(0.3f, 0.325f);
    e[0] = randf_sym(0.0f, 0.05f);
    e[1] = randf_sym(0.0f, 0.05f);
    e[2] = randf_sym(0.0f, 0.05f);
    for (i = 0; i < 4; i++) {
        FastVecScale(q.v[i], beam_endpoint_quad_local_vertices[i], s);
        transform_vector(q.v[i], q.v[i], a);
        FastVecAdd(q.v[i], q.v[i], e);
    }
    draw_world_quad(&q, 0, 0);
    q.r88 = 0xFF00000048;
    q.col[3] = 0x607F4040;
    q.col[2] = 0x607F4040;
    q.col[1] = 0x607F4040;
    q.col[0] = 0x607F4040;
    for (j = 0; j < 4; j++) {
        FastVecScale(q.v[j], beam_endpoint_quad_local_vertices[j], s * 3.0f);
        transform_vector(q.v[j], q.v[j], a);
    }
    draw_world_quad(&q, 0, 0);
    qcopy(d, beam_tip_positions[idx]);
    FastVecSub(a, g_debug_camera_r, d);
    vec_scale_to_length(a, a, 1.0f);
    FastVecCross(b, a, hero_gravity_dir);
    vec_scale_to_length(b, b, -1.0f);
    FastVecCross(c, b, a);
    s = random_float_between(0.2f, 0.225f);
    q.r88 = 0xFF00000044;
    q.col[3] = -1;
    q.col[2] = -1;
    q.col[1] = -1;
    q.col[0] = -1;
    for (i = 0; i < 4; i++) {
        FastVecScale(q.v[i], beam_endpoint_quad_local_vertices[i], s);
        transform_vector(q.v[i], q.v[i], a);
        FastVecAdd(q.v[i], q.v[i], e);
    }
    draw_world_quad(&q, 0, 0);
    q.r88 = 0xFF00000048;
    q.col[3] = 0x607F4040;
    q.col[2] = 0x607F4040;
    q.col[1] = 0x607F4040;
    q.col[0] = 0x607F4040;
    for (i = 0; i < 4; i++) {
        FastVecScale(q.v[i], beam_endpoint_quad_local_vertices[i], s * 3.0f);
        transform_vector(q.v[i], q.v[i], a);
    }
    draw_world_quad(&q, 0, 0);
}
typedef struct {
    char pad0[96];
    int path;
    float f64;
    float f68;
    float f6C;
    int i70;
    float f74;
} D_2e;
extern int *toad_paths[];
extern float pterodactyl_path_speed_gp SDATA(pterodactyl_path_speed_gp);
extern float pterodactyl_scale_multiplier_gp SDATA(pterodactyl_scale_multiplier_gp);

extern void SamplePathAt_v(int *, float, int, void *, float *, int) __asm__("func_00215CA8");

/* Path-following moby update: start a run along its path in state 0, then step along the path each frame and pick an animation when the flag is set. Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e3a88. */
void pterodactyl_update(unsigned char *m) {
    D_2e *d = ((D_2e *)((Moby *)m)->pvars);
    int *p = toad_paths[d->path];
    float y;
    switch (((Moby *)m)->state) {
        case 0:
            if (d->path == -1) {
                DeleteMoby(m);
                return;
            }
            {
                float a = fast_vec_dist(p + 4, p + 8);
                float b = fast_vec_dist(p + 4, p + *p * 4);
                d->f74 = pterodactyl_path_speed_gp * g_frame_time / a;
                d->i70 = absolute_float(a - b) < 0.1f;
            }
            d->f6C = d->f68 * (float)*p;
            ((Moby *)m)->state = 1;
            ((Moby *)m)->scale *= pterodactyl_scale_multiplier_gp;
            ((Moby *)m)->update_dist = 255;
            /* fall through */
        case 1:
            y = ((Moby *)m)->pos.z;
            SamplePathAt_v(p, d->f6C, d->i70, m + 0x10, (float *)(m + 0x40), 0);
            ((Moby *)m)->rot.y *= 0.5f;
            ((Moby *)m)->pos.z += d->f64;
            d->f6C += d->f74;
            if ((float)*p < d->f6C)
                d->f6C -= (float)*p;
            if (((Moby *)m)->anim_flags & 2) {
                if (y < ((Moby *)m)->pos.z || random_integer_below(3) != 0) {
                    if (((Moby *)m)->next_seq)
                        MobyBlendAnimation(m, 0, 0, 10);
                } else {
                    if (((Moby *)m)->next_seq != 1)
                        MobyBlendAnimation(m, 1, 0, 10);
                }
            }
            break;
    }
}

/* A red plant: plays its animation when the hero comes within 1 and moves, and goes back to rest after it. */
void red_plant_update(Moby *m) {
    if (fast_vec_dist(hero_pos, &m->pos) < 1.0f) {
        if (FastVecLength(hero_pos + 0x80) > g_frame_time + g_frame_time) {
            if (m->next_seq != 1) {
                MobyBlendAnimation(m, 1, 0, scale_ticks(6));
            }
        }
    }
    if (m->anim_flags & 2) {
        if (m->next_seq == 1) {
            MobyBlendAnimation(m, 0, 0, scale_ticks(6));
        }
    }
}

extern void spawn_explosion_v(void *, void *, void *, float, float, int, float, int, float, float, int, float, int,
                              float, int, int, int, int) __asm__("func_L00_0025F4A8");
extern int coll_sphere_s(void *, float, int, void *) __asm__("func_L00_001F10E0");

extern char veldin1_zero_vec[] MACRO_ADDR;
extern float coll_hit_normal[] NOT_SDA;

/* Update of an effect-group moby: state machine over its life, then it steers a sprite along its path and bounces it
   off surfaces. */
void tumbling_part_update(Moby *m) {
    struct RobotArmVars *d = (struct RobotArmVars *)m->pvars;
    float a20[4];
    float a30[12];
    float a60[4];
    float a70[4];
    float a80[4];
    float a90[16];
    float aD0[4];
    float aE0[4];
    char *s23;
    float r;
    float *q;

    switch (m->state) {
        case 0:
            DeleteMoby(m);
            return;
        case 1:
            if (fast_dec_timer(&d->timer)) {
                m->state = (d->flags & 1) ? 3 : 2;
                d->timer = truncate_float_to_s32(multiply_global_factor(10.0f));
                return;
            }
            break;
        case 2:
            transform_vector_by_basis(a20, d->offset, &m->rot_row0);
            FastVecAdd(a20, a20, &m->pos);
            if (d->flags & 2) {
                spawn_small_gold_explosion(m, a20, -1, d->radius * 0.5f, 0.0f);
            } else {
                float h = d->radius * 0.5f;
                spawn_explosion_v(m, veldin1_zero_vec, a20, 0.0f, 0.0f, 5, d->radius, 3, h, 9.0f, 5, h, -1, 0.0f, 0, 0,
                                  -1, 0);
            }
            DeleteMoby(m);
            return;
        case 3:
            if (fast_dec_timer(&d->timer)) {
                DeleteMoby(m);
                return;
            }
            m->alpha = truncate_float_to_s32((float)d->timer / multiply_global_factor(10.0f) * 128.0f);
            break;
    }
    s23 = (char *)&d->spin;
    euler_rotation_basis(a30, s23);
    transform_vector_by_basis(a20, d->offset, &m->rot_row0);
    multiply_matrix3x3(&m->rot_row0, a30, &m->rot_row0);
    transform_vector_by_basis(a60, d->offset, &m->rot_row0);
    FastVecSub(a70, a60, a20);
    FastVecSub(&m->pos.x, &m->pos.x, a70);
    FastVecAdd(&m->pos, &m->pos, &d->velocity);
    r = d->radius;
    d->velocity.z = d->velocity.z - d->gravity;
    transform_vector_by_basis(a80, d->offset, &m->rot_row0);
    FastVecAdd(a80, a80, &m->pos);
    if (coll_sphere_s(a80, r, 0, m)) {
        float f21, f20;
        q = coll_hit_normal;
        vec_scale_to_length(q, q, 1.0f);
        f21 = FastVecLength(&d->velocity);
        f20 = FastVecDot(&d->velocity, q);
        if (f20 < 0.0f) {
            reflect_vector(&d->velocity, &d->velocity, q);
            vec_scale_to_length(aD0, q, f20 * 0.5f);
            FastVecAdd(&d->velocity, &d->velocity, aD0);
            vec_scale_to_length(&d->velocity, &d->velocity, f21);
            FastVecCross(aE0, q, &d->velocity);
            vec_scale_to_length(aE0, aE0, 1.0f);
            build_quaternion_from_axis_angle(aE0, aE0, FastVecLength(s23));
            quaternion_to_matrix(aE0, a90);
            matrix_to_euler(a90, s23);
        }
    }
}
/* What the follow camera follows: the hero's position. Camera a is not used. */
void follow_camera_hero_target(char *a, void *out) {
    qcopy(out, hero_pos);
}
typedef struct {
    float f[4];
} __attribute__((aligned(16))) VQ;
extern int find_camera_collision_volume_for_point_q(VQ *, float) __asm__("func_L00_001EE530");

extern int level_spheres MACRO_ADDR;
extern char coll_hit_position[];

/* Computes two adjusted points from a moby's lookup entry and its direction vector; returns 1 on success. Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e4180. */
int compute_follow_camera_radial_collision_positions(VQ *p, float r) {
    VQ a;
    VQ d;
    char *e;
    char *c;
    char *v;
    float l, inv;
    int *q;
    a = *p;
    q = (int *)find_camera_collision_volume_for_point_q(&a, r);
    if (q != 0) {
        e = (char *)level_spheres + (q[5] << 7);
        c = e + 0x30;
        FastVecSub(d.f, p->f, (float *)c);
        l = FastVecLength(e);
        inv = 1.0f / FastVecLength(&d);
        v = coll_hit_position;
        FastVecScale(v, &d, (l + r) * inv);
        FastVecScale(v - 0x10, &d, l * inv);
        FastVecAdd(v, v, c);
        FastVecAdd(v - 0x10, v - 0x10, c);
        return 1;
    }
    return 0;
}
typedef struct {
    float f[4];
} __attribute__((aligned(16))) VS;

/* True when point A lies inside a camera volume of the level's volume grid (find_camera_collision_volume_for_point
   with no margin). */
int test_follow_camera_point_in_collision_volume(VS *a) {
    VS v;
    v = *a;
    return find_camera_collision_volume_for_point(&v, 0.0f) != 0;
}
typedef float VQ_2E5770[4] __attribute__((aligned(16)));
extern char camera_view[];
extern char collision_hit_point_a[] __asm__("D_L00_00173F60");
extern void follow_camera_hero_target(char *, void *);

/* build the two edge vectors of a moving box from the game vector and clip them */
int compute_follow_camera_ground_aware_target_position(void *out, int flag) {
    VQ_2E5770 a, b, c, d;
    struct Hero *base = (struct Hero *)g_hero;
    float f;
    char *g = camera_view;

    if (base->frames_off_ground.s == 0) {
        follow_camera_hero_target(*(char **)(g - 0x10), out);
        return 1;
    }
    follow_camera_hero_target(*(char **)(g - 0x10), a);
    f = base->ground_distance;
    if (f >= 30.0f || flag == 0) {
        FastVecScale(d, g + 0x30, 0.2f);
        FastVecAdd(b, a, d);
        FastVecScale(d, g + 0x30, -30.0f);
        FastVecAdd(c, a, d);
        if (coll_line(b, c, 0x12, *(int *)&base->moby, 0) != 0) {
            qcopy(out, collision_hit_point_a);
            return 0;
        }
        qcopy(out, a);
        return -1;
    }
    FastVecScale(b, g + 0x30, -f);
    FastVecAdd(out, a, b);
    return 1;
}
extern int compute_follow_camera_ground_aware_target_position(void *, int);

/* Puts the follow camera's target on the hero at once, with every spring at rest. */
void follow_camera_reset(Camera *m) {
    float a[4];
    float b[4];
    float c[4];
    char *g = camera_view;
    char *g3 = g + 0x30;
    FollowCameraState *p = (FollowCameraState *)m->state_buf;
    FollowCameraTarget *q;
    FollowCameraOrbit *r;
    float f;
    compute_follow_camera_ground_aware_target_position(a, 0);
    q = &p->target;
    f = FastVecDot(a, g3);
    r = &p->orbit;
    FastVecScale(b, g3, f);
    FastVecSub(&q->pos, a, b);
    qcopy(&p->target.pos_up, b);
    FastVecAdd(&q->pos, &q->pos, &p->target.pos_up);
    g += 32;
    FastVecScale(c, g, q->look_height);
    FastVecAdd(&p->target.look, c, &q->pos);
    FastVecAdd(&p->target.eased_look, c, &q->pos);
    clear_u64_value(p->target.eased_look_vel);
    q->mode = 0;
    q->blend_rate = 1.0f;
    q->prev_mode = 0;
    q->blend_frames = 0;
    qcopy(&p->target.eased, &q->pos);
    clear_u64_value(p->target.side_vel);
    clear_u64_value(p->target.up_vel);
    FastVecScale(c, g, r->height);
    FastVecAdd(&p->target.origin, c, &q->pos);
}
extern void follow_camera_hero_target(char *, void *);

/* The angle, in the camera's own pitch plane, from its view to the point f above the hero. Below 0 is under the
   view. */
float compute_follow_camera_signed_target_angle(char *a, float f) {
    float v0[4], v1[4], v2[4], v3[4];
    float r, len;
    char *g = camera_view;
    follow_camera_hero_target(a, v0);
    FastVecScale(v1, g + 0x20, f);
    FastVecAdd(v1, v1, v0);
    FastVecSub(v2, v1, (float *)(a + 0x30));
    len = FastVecDot(v2, a + 0x10);
    FastVecScale(v3, a + 0x10, len);
    FastVecSub(v2, v2, v3);
    r = FastVecDot(v2, a);
    len = FastVecLength(v2);
    if (len == 0.0f) {
        return 0.0f;
    }
    r = DEG(90) - FastArcSin(r / len);
    if (FastVecDot(v2, a + 0x20) < 0.0f) {
        r = -r;
    }
    return r;
}
typedef struct {
    int a[4];
} Vq4 __attribute__((aligned(16)));
extern char camera_view[] NOT_SDA;
/* Moves the follow camera with the platform the hero stands on, so that the springs do not see that movement. */
void apply_follow_camera_translation(Camera *a) {
    Vq4 t;
    Vq4 v1, v2;
    char *b = camera_view;
    FollowCameraState *m = (FollowCameraState *)a->state_buf;
    FollowCameraTarget *m40 = &m->target;
    char *g, *g3;
    qcopy(&t, VIA_BASE(g_hero_platform_carry));
    FastVecAdd(&a->pos, &t, &a->pos);
    FastVecAdd(&m->target.eased, &t, &m->target.eased);
    FastVecAdd(&m40->pos, &t, &m40->pos);
    FastVecAdd(&m->target.eased_look, &t, &m->target.eased_look);
    FastVecAdd(&m->eye, &t, &m->eye);
    g = VIA_BASE(g_hero);
    if (((struct Hero *)g)->magnet_mode == 0) {
        char *p = *(char **)&((struct Hero *)g)->ground_moby;
        char *q;
        if (p == 0 || ((struct Moby *)p)->oclass != MOBY_CLASS_SHUTTLE_557 ||
            ((q = b - 0x190), scale_ticks(30)) < *(int *)(q + 0x398)) {
            struct Hero *g2 = (struct Hero *)VIA_BASE(g_hero);
            ((FollowCameraState *)a->state_buf)->turn.carry_yaw = g2->motion.platform_carry.f[3];
        }
    }
    g3 = VIA_BASE(g_hero);
    /* In hero states 0xB and 0xC, move with the hero sideways too, with no delay. */
    if ((unsigned)(*(int *)(g3 + 0x2084) - 0xB) < 2) {
        FollowCameraState *m2 = (FollowCameraState *)a->state_buf;
        char *s = b + 0x30;
        float f;
        m2->keep_orbit = 0;
        FastVecScale(&v1, b + 0x80, *(float *)(b + 0xA4));
        f = FastVecDot(s, &t);
        FastVecScale(&v2, s, f);
        FastVecSub((float *)&v2, (float *)&t, (float *)&v2);
        FastVecSub((float *)&v1, (float *)&v1, (float *)&v2);
        FastVecAdd(&a->pos, &v1, &a->pos);
        FastVecAdd(&m40->eased, &v1, &m40->eased);
        FastVecAdd(&m40->pos, &v1, &m40->pos);
        FastVecAdd(&m40->eased_look, &v1, &m40->eased_look);
        FastVecAdd(&m2->eye, &v1, &m2->eye);
    }
}
typedef struct {
    int a[4];
} Vq __attribute__((aligned(16)));
extern char *g_current_follow_cam;

extern void follow_camera_hero_target(char *, void *);

/* OUT = the axis at camera_view_vertical_axis scaled by the component along it of (hero position + F * the camera up
   axis
   camera_view_up_axis): the hero's height-offset point projected onto that axis. */
void compute_follow_camera_offset_target_up_projection(void *out, float f) {
    Vq t0, t1;
    char *b = (char *)&g_current_follow_cam + 0x10;
    FastVecScale(&t0, b + 0x20, f);
    follow_camera_hero_target(g_current_follow_cam, &t1);
    FastVecAdd(&t0, &t0, &t1);
    FastVecScale(out, b + 0x30, FastVecDot(b + 0x30, &t0));
}
extern void compute_follow_camera_offset_target_up_projection(void *out, float f);

extern float camera_view_field_dc;
extern int follow_cam_view_blend_time SDATA(follow_cam_view_blend_time);
extern short follow_camera_ground_aware_focus_transition_frames_gp;
extern short l00_follow_camera_ground_focus_exit_transition_frames_gp;
extern int follow_cam_high_jump_move_time SDATA(follow_cam_high_jump_move_time);
extern float follow_camera_blend_out_focus_offset_gp SDATA(follow_camera_blend_out_focus_offset_gp);
extern int follow_camera_project_hero_focus_blend_base_frames_gp
    SDATA(follow_camera_project_hero_focus_blend_base_frames_gp);
extern short follow_camera_focus_blend_transition_frames_gp;
extern short l00_follow_camera_post_blend_focus_transition_frames_gp;
extern float follow_camera_project_hero_focus_offset_gp SDATA(follow_camera_project_hero_focus_offset_gp);
extern int follow_camera_hold_focus_blend_base_frames_gp SDATA(follow_camera_hold_focus_blend_base_frames_gp);
extern short follow_camera_hold_focus_transition_frames_gp;
extern int follow_camera_hold_focus_exit_base_frames_gp SDATA(follow_camera_hold_focus_exit_base_frames_gp);
extern float follow_camera_hold_focus_blend_offset_gp SDATA(follow_camera_hold_focus_blend_offset_gp);
extern int follow_cam_wrench_slam_move_time SDATA(follow_cam_wrench_slam_move_time);
extern short follow_camera_continue_projected_focus_transition_frames_gp;
extern float follow_camera_projected_focus_blend_offset_gp SDATA(follow_camera_projected_focus_blend_offset_gp);

/* Picks what the follow camera does with the hero's height, from the hero's state. 0 follows it. The others keep the
   view steady through a jump: 1 falling, 2 a plain jump, 3 and 5 to 8 the big jumps, 4 after one, 9 and 10 the wrench
   slam, and 11 (set by CamAttach_EasePose) a fatal fall. */
void CamAttach_UpdateMode(char *m) {
    FollowCameraState *d = (FollowCameraState *)((Camera *)m)->state_buf;
    FollowCameraTarget *e = &d->target;
    FollowCameraState *q;
    float inv, x, y;
    int t;

    if (e->mode == 0) {
        struct Hero *p0 = (struct Hero *)g_hero;
        if (p0->state.control_mode == HERO_MODE_FALL) {
            e->prev_mode = e->mode;
            e->mode = 1;
            e->blend_frames = l00_follow_camera_ground_focus_exit_transition_frames_gp;
            e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
        } else {
            struct Hero *p1 = (struct Hero *)g_hero;
            if (p1->state.current == HERO_STATE_HELI_JUMP && camera_view_field_dc == 0.0f) {
                e->prev_mode = e->mode;
                e->mode = 3;
                e->move_frames = scale_ticks(follow_camera_project_hero_focus_blend_base_frames_gp);
                e->move_rate = 1.0f / IntToFloat(e->move_frames);
                e->blend_frames = follow_camera_focus_blend_transition_frames_gp;
                inv = 1.0f / IntToFloat(e->blend_frames);
                e->move_offset = follow_camera_project_hero_focus_offset_gp;
                e->move_hit = 0;
                x = follow_camera_project_hero_focus_offset_gp;
                e->blend_rate = inv;
                compute_follow_camera_offset_target_up_projection(&e->move_to, x);
                qcopy(&e->move_from, &e->pos_up);
            } else {
                struct Hero *p2 = (struct Hero *)g_hero;
                if (p2->state.current == HERO_STATE_JUMP_12 && camera_view_field_dc == 0.0f) {
                    e->prev_mode = e->mode;
                    e->mode = 8;
                    e->blend_frames = follow_camera_hold_focus_transition_frames_gp;
                    e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
                } else {
                    struct Hero *p3 = (struct Hero *)g_hero;
                    if (p3->state.current == HERO_STATE_HIGH_JUMP && camera_view_field_dc == 0.0f) {
                        e->prev_mode = e->mode;
                        e->mode = 6;
                        e->move_frames = scale_ticks(follow_cam_high_jump_move_time);
                        e->move_rate = 1.0f / IntToFloat(e->move_frames);
                        e->blend_frames = follow_camera_focus_blend_transition_frames_gp;
                        inv = 1.0f / IntToFloat(e->blend_frames);
                        e->move_offset = follow_camera_blend_out_focus_offset_gp;
                        e->move_hit = 0;
                        x = follow_camera_blend_out_focus_offset_gp;
                        e->blend_rate = inv;
                        compute_follow_camera_offset_target_up_projection(&e->move_to, x);
                        qcopy(&e->move_from, &e->pos_up);
                    } else {
                        struct Hero *p4 = (struct Hero *)g_hero;
                        if ((p4->state.current == HERO_STATE_THRUSTER_JUMP ||
                             p4->state.current == HERO_STATE_DOUBLE_JUMP) &&
                            camera_view_field_dc == 0.0f) {
                            e->prev_mode = e->mode;
                            e->mode = 5;
                            e->move_frames = scale_ticks(follow_camera_hold_focus_blend_base_frames_gp);
                            e->move_rate = 1.0f / IntToFloat(e->move_frames);
                            e->blend_frames = follow_camera_hold_focus_transition_frames_gp;
                            inv = 1.0f / IntToFloat(e->blend_frames);
                            e->move_offset = follow_camera_hold_focus_blend_offset_gp;
                            e->move_hit = 0;
                            x = follow_camera_hold_focus_blend_offset_gp;
                            e->blend_rate = inv;
                            compute_follow_camera_offset_target_up_projection(&e->move_to, x);
                            qcopy(&e->move_from, &e->pos_up);
                        } else {
                            struct Hero *p5 = (struct Hero *)g_hero;
                            if (p5->state.control_mode == HERO_MODE_JUMP && camera_view_field_dc == 0.0f) {
                                e->prev_mode = e->mode;
                                e->mode = 2;
                                e->blend_frames = follow_camera_ground_aware_focus_transition_frames_gp;
                                e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
                            }
                        }
                    }
                }
            }
        }
        return;
    }
    if (e->mode != 9 && e->mode != 1 && hero_current_state == 20) {
        float r;
        e->prev_mode = e->mode;
        e->mode = 9;
        e->move_frames = scale_ticks(follow_cam_wrench_slam_move_time);
        r = 1.0f / IntToFloat(e->move_frames);
        y = follow_camera_projected_focus_blend_offset_gp;
        e->move_hit = 0;
        e->blend_frames = 0;
        x = follow_camera_projected_focus_blend_offset_gp;
        e->blend_rate = 1.0f;
        e->move_offset = y;
        e->move_rate = r;
        compute_follow_camera_offset_target_up_projection(&e->move_to, x);
        qcopy(&e->move_from, &e->pos_up);
        return;
    }
    if ((e->mode == 1 || e->mode == 2) && hero_control_mode != HERO_MODE_JUMP && hero_control_mode != HERO_MODE_FALL) {
        e->blend_frames = 0;
        e->blend_rate = 1.0f;
        e->mode = 0;
        return;
    }
    if (e->mode == 7) {
        struct Hero *p = (struct Hero *)g_hero;
        if (p->past_jump_apex == 0) {
            e->prev_mode = e->mode;
            e->mode = 6;
            e->move_frames = scale_ticks(follow_cam_high_jump_move_time);
            e->move_rate = 1.0f / IntToFloat(e->move_frames);
            e->blend_frames = follow_camera_focus_blend_transition_frames_gp;
            inv = 1.0f / IntToFloat(e->blend_frames);
            e->move_offset = follow_camera_blend_out_focus_offset_gp;
            e->move_hit = 0;
            x = follow_camera_blend_out_focus_offset_gp;
            e->blend_rate = inv;
            compute_follow_camera_offset_target_up_projection(&e->move_to, x);
            qcopy(&e->move_from, &e->pos_up);
            return;
        }
        if (p->state.control_mode == HERO_MODE_FALL) {
            e->prev_mode = e->mode;
            e->mode = 1;
            e->blend_frames = scale_ticks(*(int *)&l00_follow_camera_post_blend_focus_transition_frames_gp);
            e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
            return;
        }
    }
    if (e->mode == 4 && hero_control_mode != HERO_MODE_JUMP) {
        if (hero_control_mode == HERO_MODE_FALL) {
            e->prev_mode = 4;
            e->mode = 1;
            e->blend_frames = scale_ticks(*(int *)&l00_follow_camera_post_blend_focus_transition_frames_gp);
            e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
        } else {
            e->prev_mode = 4;
            e->mode = 0;
            e->blend_frames = scale_ticks(*(int *)&l00_follow_camera_post_blend_focus_transition_frames_gp);
            e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
        }
        return;
    }
    if (e->mode == 3 && hero_current_state == 11) {
        e->prev_mode = e->mode;
        e->mode = 6;
        e->move_frames = scale_ticks(follow_cam_high_jump_move_time);
        e->move_rate = 1.0f / IntToFloat(e->move_frames);
        e->blend_frames = follow_camera_focus_blend_transition_frames_gp;
        inv = 1.0f / IntToFloat(e->blend_frames);
        e->move_offset = follow_camera_blend_out_focus_offset_gp;
        e->move_hit = 0;
        x = follow_camera_blend_out_focus_offset_gp;
        e->blend_rate = inv;
        compute_follow_camera_offset_target_up_projection(&e->move_to, x);
        qcopy(&e->move_from, &e->pos_up);
        return;
    }
    if (e->mode == 5 && hero_current_state == 12) {
        e->prev_mode = e->mode;
        e->mode = 8;
        e->blend_frames = follow_camera_hold_focus_transition_frames_gp;
        e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
        return;
    }
    if (e->mode == 8 && hero_current_state != 12) {
        e->prev_mode = e->mode;
        e->mode = 0;
        e->blend_frames = scale_ticks(follow_camera_hold_focus_exit_base_frames_gp);
        e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
        return;
    }
    if (e->mode == 6 && hero_current_state != 11) {
        e->prev_mode = e->mode;
        e->mode = 0;
        e->blend_frames = scale_ticks(*(int *)&l00_follow_camera_post_blend_focus_transition_frames_gp);
        e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
        return;
    }
    if ((e->mode == 3 || e->mode == 5) && hero_control_mode != HERO_MODE_JUMP) {
        e->prev_mode = e->mode;
        e->mode = 0;
        e->blend_frames = scale_ticks(*(int *)&l00_follow_camera_post_blend_focus_transition_frames_gp);
        e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
        return;
    }
    if (e->mode == 9) {
        struct Hero *p = (struct Hero *)g_hero;
        if (p->state.control_mode == HERO_MODE_FALL || p->frames_off_ground.s >= scale_ticks(55)) {
            goto to_one;
        }
    }
    if (e->mode == 10) {
        struct Hero *p = (struct Hero *)g_hero;
        if (p->state.control_mode == HERO_MODE_FALL || p->frames_off_ground.s >= scale_ticks(55)) {
            float r;
        to_one:
            e->prev_mode = e->mode;
            e->mode = 1;
            e->blend_frames = scale_ticks(*(int *)&l00_follow_camera_post_blend_focus_transition_frames_gp);
            r = 1.0f / IntToFloat(e->blend_frames);
            t = follow_cam_view_blend_time;
            e->blend_rate = r;
            q = (FollowCameraState *)((Camera *)m)->state_buf;
            q->view.blend_frames = scale_ticks(t);
            qcopy(((Camera *)m)->type_data, m);
            return;
        }
    }
    if (e->mode == 9 && hero_current_state != 20) {
        e->prev_mode = e->mode;
        e->mode = 10;
        e->blend_frames = follow_camera_continue_projected_focus_transition_frames_gp;
        e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
        return;
    }
    if (e->mode == 10 && FastDecTimer(&e->move_frames)) {
        e->prev_mode = e->mode;
        e->mode = 0;
        e->blend_frames = scale_ticks(*(int *)&l00_follow_camera_post_blend_focus_transition_frames_gp);
        e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
        return;
    }
    if (e->mode == 5 && hero_current_state == 16) {
        e->prev_mode = e->mode;
        e->mode = 0;
        e->blend_frames = scale_ticks(follow_camera_hold_focus_exit_base_frames_gp);
        e->blend_rate = 1.0f / IntToFloat(e->blend_frames);
    }
}
extern float follow_camera_ground_focus_angle_lower_bound_gp SDATA(follow_camera_ground_focus_angle_lower_bound_gp);
extern float follow_camera_ground_focus_angle_upper_bound_gp SDATA(follow_camera_ground_focus_angle_upper_bound_gp);
extern float follow_camera_projected_focus_blend_fraction_gp SDATA(follow_camera_projected_focus_blend_fraction_gp);
extern void lerp_vector_v(float, void *, void *, void *) __asm__("func_001F9C08");

extern int compute_follow_camera_ground_aware_target_position_r(void *, int) __asm__("func_L00_002E5770");

/* Works out the target for this frame: its part along up goes to v2, the rest to the state. The mode decides how. */
void CamAttach_EasePose(char *m, float *v2) {
    float cam[4];
    float tmp[4];
    FollowCameraState *d;
    FollowCameraTarget *e;
    CameraFollow *g;
    struct Hero *pad;
    struct Hero *padb;
    struct Hero *padc;
    FollowCameraState *q;
    float x, y;
    int flag;
    g = (CameraFollow *)camera_view;
    d = (FollowCameraState *)((Camera *)m)->state_buf;
    follow_camera_hero_target(m, cam);
    pad = (struct Hero *)g_hero;
    e = &d->target;
    if (pad->state.current == HERO_STATE_FATAL_FALL) {
        x = FastVecDot(e, &g->up_target);
        FastVecScale(v2, &g->up_target, x);
        FastVecSub((char *)e, (char *)e, v2);
        y = FastVecDot(&g->up_target, &d->target.eased);
        FastVecScale(v2, &g->up_target, y);
        qcopy(&d->target.pos_up, v2);
        if (e->mode != 11) {
            e->mode = 11;
            qcopy(((Camera *)m)->type_data, m);
            q = (FollowCameraState *)((Camera *)m)->state_buf;
            q->view.blend_frames = scale_ticks(follow_cam_view_blend_time);
        }
        return;
    }
    switch (e->mode) {
        case 2:
            padb = (struct Hero *)g_hero;
            if (padb->state.current == HERO_STATE_WALL_JUMP ||
                (padb->past_jump_apex != 0 && padb->ground_distance > 0.2f &&
                 ((y = compute_follow_camera_signed_target_angle(m, e->look_height)) <
                      follow_camera_ground_focus_angle_lower_bound_gp ||
                  follow_camera_ground_focus_angle_upper_bound_gp < y))) {
                int v;
                e->mode = 1;
                v = *(unsigned short *)&l00_follow_camera_ground_focus_exit_transition_frames_gp;
                e->blend_frames = v;
                e->blend_rate = 1.0f / IntToFloat((short)v);
            }
            padc = (struct Hero *)g_hero;
            flag = 0;
            if (padc->frames_off_ground.s != 0 && g->ground_dz == 0.0f &&
                (padc->past_jump_apex == 0 || padc->frames_to_land >= 16)) {
                flag = 1;
            } else {
                if (compute_follow_camera_ground_aware_target_position_r(tmp, 1) == 1) {
                    x = FastVecDot(tmp, &g->up_target);
                    if (x < FastVecLength(&e->pos_up))
                        flag = 1;
                } else {
                    flag = 1;
                }
            }
            if (flag != 0) {
                if (absolute_float(g->up_target.f[0] - g->up_target_prev.f[0]) > 0.001f ||
                    absolute_float(g->up_target.f[1] - g->up_target_prev.f[1]) > 0.001f ||
                    absolute_float(g->up_target.f[2] - g->up_target_prev.f[2]) > 0.001f) {
                    x = FastVecDot(cam, &g->up_target);
                    FastVecScale(v2, &g->up_target, x);
                    FastVecSub((char *)e, cam, v2);
                } else {
                    qcopy(v2, &e->pos_up);
                    x = FastVecDot(cam, &g->up_target);
                    FastVecScale(tmp, &g->up_target, x);
                    FastVecSub((char *)e, cam, tmp);
                }
            } else {
                compute_follow_camera_ground_aware_target_position(tmp, 1);
                x = FastVecDot(tmp, &g->up_target);
                FastVecScale(v2, &g->up_target, x);
                FastVecSub((char *)e, tmp, v2);
            }
            break;
        case 3:
        case 5:
        case 6:
        case 7:
            lerp_vector_v((float)e->move_frames * e->move_rate, &e->pos_up, &e->move_to, &e->move_from);
            if (e->move_hit == 0) {
                if (coll_sphere(0.2f, &((Camera *)m)->pos, 0x12, 0)) {
                    qcopy(&e->move_to, &e->pos_up);
                    e->move_hit = 1;
                }
            }
            qcopy(v2, &e->pos_up);
            x = FastVecDot(cam, &g->up_target);
            FastVecScale(tmp, &g->up_target, x);
            FastVecSub((char *)e, cam, tmp);
            if (FastDecTimer(&e->move_frames)) {
                if (e->mode == 9) {
                    e->mode = 10;
                    e->move_frames = scale_ticks(follow_cam_wrench_slam_move_time);
                    qcopy(&e->move_from, &e->pos_up);
                    FastVecScale(tmp, &g->up_target, e->move_offset);
                    FastVecSub((float *)&e->move_to, (float *)&e->move_from, tmp);
                } else if (e->mode == 6) {
                    e->mode = 7;
                    e->move_frames = scale_ticks(follow_cam_high_jump_move_time);
                    qcopy(&e->move_to, &e->move_from);
                    qcopy(&e->move_from, &e->pos_up);
                } else {
                    int v;
                    e->mode = 4;
                    v = *(unsigned short *)&l00_follow_camera_post_blend_focus_transition_frames_gp;
                    e->blend_frames = v;
                    e->blend_rate = 1.0f / IntToFloat((short)v);
                }
            }
            break;
        case 8:
            qcopy(v2, &e->pos_up);
            x = FastVecDot(cam, &g->up_target);
            FastVecScale(tmp, &g->up_target, x);
            FastVecSub((char *)e, cam, tmp);
            break;
        case 9:
        case 10:
            x = FastVecDot(cam, &g->up_target);
            FastVecScale(v2, &g->up_target, x);
            FastVecSub((char *)e, cam, v2);
            lerp_vector_v(follow_camera_projected_focus_blend_fraction_gp, v2, v2, &e->move_from);
            break;
        case 4:
        default:
            x = FastVecDot(cam, &g->up_target);
            FastVecScale(v2, &g->up_target, x);
            FastVecSub((char *)e, cam, v2);
            break;
    }
}
extern float Cam_InterpValues_v(void *, float, float, float, float, float) __asm__("func_001EC120");

/* Eases the point looked at, out, toward in: stiffness a, damping b, speed limit c. */
void interpolate_follow_camera_position(char *m, float *out, float *in, float a, float b, float c) {
    FollowCameraState *p = (FollowCameraState *)((Camera *)m)->state_buf;
    out[0] = Cam_InterpValues_v(&p->target.eased_look_vel[0], out[0], in[0], a, b, c);
    out[1] = Cam_InterpValues_v(&p->target.eased_look_vel[1], out[1], in[1], a, b, c);
    out[2] = Cam_InterpValues_v(&p->target.eased_look_vel[2], out[2], in[2], a, b, c);
}
/* b = offset a from the target, or from the hero in mode 1. Returns 0 in the modes that hold the height (3 to 7). */
int compute_follow_camera_target_position(char *m, void *a, void *b, int k) {
    int r = 1;
    FollowCameraTarget *p = &((FollowCameraState *)((Camera *)m)->state_buf)->target;
    float buf[4];
    switch (k) {
        case 3:
            r = 0;
            FastVecAdd(b, a, &p->pos);
            break;
        case 4:
            r = 0;
            FastVecAdd(b, a, &p->pos);
            break;
        case 5:
            r = 0;
            FastVecAdd(b, a, &p->pos);
            break;
        case 6:
            r = 0;
            FastVecAdd(b, a, &p->pos);
            break;
        case 7:
            r = 0;
            FastVecAdd(b, a, &p->pos);
            break;
        case 1:
            follow_camera_hero_target(m, buf);
            FastVecAdd(b, a, buf);
            break;
        case 2:
        default:
            FastVecAdd(b, a, &p->pos);
            break;
    }
    return r;
}

extern void interpolate_follow_camera_position(char *m, float *out, float *in, float a, float b, float c);
extern float follow_camera_position_default_stiffness_gp SDATA(follow_camera_position_default_stiffness_gp);
extern float follow_camera_position_default_damping_gp SDATA(follow_camera_position_default_damping_gp);
extern float follow_camera_position_transition_end_stiffness_gp
    SDATA(follow_camera_position_transition_end_stiffness_gp);
extern float follow_camera_position_transition_end_damping_gp SDATA(follow_camera_position_transition_end_damping_gp);

/* Eases the point looked at toward the target plus in. During a blend between two modes the spring changes too. */
void follow_camera_transition(char *m, float *in) {
    FollowCameraState *p = (FollowCameraState *)((Camera *)m)->state_buf;
    FollowCameraTarget *q = &p->target;
    float v[4];
    float s;
    float x, y;
    int t;
    if (FastDecTimer(&p->target.blend_frames)) {
        q->prev_mode = *(char *)&q->mode;
    }
    s = (float)q->blend_frames * q->blend_rate;
    compute_follow_camera_target_position(m, in, v, q->mode);
    t = q->mode;
    if (t == 3 || t == 5 || t == 6 || t == 7 || t == 1) {
        x = follow_camera_position_transition_end_stiffness_gp +
            (follow_camera_position_default_stiffness_gp - follow_camera_position_transition_end_stiffness_gp) * s;
        y = follow_camera_position_transition_end_damping_gp +
            (follow_camera_position_default_damping_gp - follow_camera_position_transition_end_damping_gp) * s;
    } else {
        x = follow_camera_position_default_stiffness_gp;
        y = follow_camera_position_default_damping_gp;
    }
    interpolate_follow_camera_position(m, &q->eased_look.f[0], v, x, y, 0.0f);
}
extern void Cam_GetHeroPosition_r(char *, void *) __asm__("func_L00_002E5618");
extern void follow_cam_update_mode_r(char *) __asm__("func_L00_002E5DE0");
extern void follow_cam_focus_velocity_r(char *, float *) __asm__("func_L00_002E6498");

extern float Cam_InterpValues_r(void *, float, float, float, float, float) __asm__("func_001EC120");

extern void lerp_vector_r(float, void *, void *, void *) __asm__("func_001F9C08");

extern void Cam_UpdateOffsetBlend_r(char *, float *) __asm__("func_L00_002E6BE0");

extern void follow_camera_set_height_r(float, float) __asm__("func_L00_002E9968");
extern char camera_view_r[] __asm__("D_L00_00166F10");
extern Camera *g_current_follow_cam_r __asm__("D_L00_00166F00");
extern int camera_collision_mask_r __asm__("D_L00_0015F058") MACRO_ADDR;
extern int D_L00_00161DF0_2E6CE0 SDATA(D_L00_00161DF0);
extern float D_L00_00161DA8_2E6CE0 SDATA(D_L00_00161DA8);

/* Follows the hero: works out the target, eases it, then the point looked at and the point the camera orbits. */
void follow_camera_springs(char *m) {
    float a[4], b[4], c[4], d[4], e[4], f[4], g[4], h[4], w[4], u[4], v[4];
    CameraFollow *gl = (CameraFollow *)camera_view_r;
    FollowCameraState *p = (FollowCameraState *)((Camera *)m)->state_buf;
    FollowCameraOrbit *r = &p->orbit;
    FollowCameraTarget *q = &p->target;
    float f20, f21;

    Cam_GetHeroPosition_r(m, b);
    follow_cam_update_mode_r(m);
    follow_cam_focus_velocity_r(m, a);
    qcopy(&p->target.pos_up, a);
    qcopy(c, &q->pos);
    f20 = FastVecDot(&gl->up_target, &p->target.eased);
    FastVecScale(d, &gl->up_target, f20);
    FastVecSub(e, &p->target.eased, d);
    d[0] = Cam_InterpValues_r(&p->target.up_vel[0], d[0], q->pos_up.f[0], q->up_stiffness, q->up_damping, 0.0f);
    d[1] = Cam_InterpValues_r(&p->target.up_vel[1], d[1], q->pos_up.f[1], q->up_stiffness, q->up_damping, 0.0f);
    d[2] = Cam_InterpValues_r(&p->target.up_vel[2], d[2], q->pos_up.f[2], q->up_stiffness, q->up_damping, 0.0f);
    e[0] = Cam_InterpValues_r(&p->target.side_vel[0], e[0], q->pos.f[0], q->side_stiffness, q->side_damping, 0.0f);
    e[1] = Cam_InterpValues_r(&p->target.side_vel[1], e[1], q->pos.f[1], q->side_stiffness, q->side_damping, 0.0f);
    e[2] = Cam_InterpValues_r(&p->target.side_vel[2], e[2], q->pos.f[2], q->side_stiffness, q->side_damping, 0.0f);
    FastVecAdd(&q->pos, &q->pos, &p->target.pos_up);
    FastVecAdd(&p->target.eased, e, d);
    FastVecScale(f, &gl->up, q->look_height);
    if (q->sliding) {
        if (++q->slide_frames > scale_ticks(D_L00_00161DF0_2E6CE0)) {
            q->slide_frames = scale_ticks(D_L00_00161DF0_2E6CE0);
        }
        lerp_vector_r((float)q->slide_frames / IntToFloat(scale_ticks(D_L00_00161DF0_2E6CE0)), g, &q->pos,
                      &p->target.eased);
        FastVecAdd(&p->target.look, f, g);
    } else {
        FastDecTimer(&p->target.slide_frames);
        if (q->slide_frames < 0) {
            q->slide_frames = 0;
        }
        lerp_vector_r((float)q->slide_frames / IntToFloat(scale_ticks(D_L00_00161DF0_2E6CE0)), g, &q->pos,
                      &p->target.eased);
        FastVecAdd(&p->target.look, f, g);
    }
    Cam_UpdateOffsetBlend_r(m, f);
    if (((Hero *)g_hero)->vehicle_mode == HERO_AS_GIANT_CLANK) {
        FastVecScale(f, &gl->up, 3.0f);
    } else if (((Hero *)g_hero)->vehicle_mode == HERO_AS_CLANK) {
        FastVecScale(f, &gl->up, 0.4f);
    } else {
        FastVecScale(f, &gl->up, 0.5f);
    }
    FastVecAdd(g, b, f);
    /* The origin goes between the ceiling and the floor: in the middle when there is no room for the camera. */
    FastVecScale(f, &gl->up, r->height);
    FastVecAdd(&q->origin, f, &q->pos);
    f20 =
        D_L00_00161DA8_2E6CE0 + ((FollowCameraState *)g_current_follow_cam_r->state_buf)->collision.probe_scale *
                                    ((FollowCameraState *)g_current_follow_cam_r->state_buf)->collision.step_growth *
                                    (((FollowCameraState *)g_current_follow_cam_r->state_buf)->collision.steps - 1.0f);
    FastVecScale(h, &gl->up, 20.0f);
    FastVecAdd(h, g, h);
    if (coll_line(g, h, camera_collision_mask_r, (int)((Hero *)g_hero)->moby, 0)) {
        qcopy(w, collision_hit_point_a);
    } else {
        qcopy(w, h);
    }
    FastVecScale(h, &gl->up, 20.0f);
    FastVecSub(h, g, h);
    if (coll_line(g, h, camera_collision_mask_r, (int)((Hero *)g_hero)->moby, 0)) {
        qcopy(h, collision_hit_point_a);
    }
    FastVecSub(u, h, w);
    if (FastVecLength(u) < f20 + f20) {
        FastVecAdd(v, w, h);
        FastVecScale(v, v, 0.5f);
        qcopy(&q->origin, v);
        FastVecSub(u, v, &q->pos);
        follow_camera_set_height_r(FastVecDot(u, &gl->up), 0.003f);
    } else {
        float len;
        FastVecSub(u, w, &q->pos);
        len = FastVecLength(u);
        f21 = r->height;
        if (len <= f21 + f20) {
            FastVecScale(v, &gl->up, f20);
            FastVecSub(v, w, v);
            qcopy(&q->origin, v);
            FastVecSub(u, v, &q->pos);
            follow_camera_set_height_r(FastVecDot(u, &gl->up), 0.003f);
        } else {
            f20 = FastVecDot(&q->pos, &gl->up_target);
            if (FastVecDot(h, &gl->up_target) < f20) {
                qcopy(h, &q->pos);
            }
            FastVecScale(f, &gl->up, f21);
            FastVecAdd(&q->origin, f, h);
        }
    }
}
/* Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay/vendor/002e5e38.c, follow_camera_approach (FUN_L00_002e5e38). */
extern float follow_cam_setting_value_r __asm__("D_L00_0015F044") MACRO_ADDR;
extern unsigned char follow_cam_defaults_ptr_r[] __asm__("D_L00_001690C0") NOT_SDA;
extern int gCamSphereMaskBaseLvl_r __asm__("D_L00_0015F060") MACRO_ADDR;
extern float D_L00_00161DD4_2E72E8 SDATA(D_L00_00161DD4);
extern float D_L00_00161DD8_2E72E8 SDATA(D_L00_00161DD8);
extern float D_L00_00161D70_2E72E8 SDATA(D_L00_00161D70);
extern float D_L00_00161DAC_2E72E8 SDATA(D_L00_00161DAC);
extern float D_L00_00161DB0_2E72E8 SDATA(D_L00_00161DB0);
extern float D_L00_00161DB4_2E72E8 SDATA(D_L00_00161DB4);
extern float D_L00_00161DEC_2E72E8 SDATA(D_L00_00161DEC);
/* KEPT: sets a float to 0 with an integer store inside a struct, which is how retail clears them. */
typedef struct {
    s32 bits;
} FloatBits;
#define CLEAR_BITS(field) (((FloatBits *)&(field))->bits = 0)

float cam_interp_values(void *, float, float, float, float, float) __asm__("func_001EC120");

/* Eases the distance and heights to what this frame's scripts asked for, or to the defaults when none did. Then it
   clears the requests and puts every setting a script can change back, so a script has to ask again each frame. */
void follow_camera_approach(unsigned char *moby) {
    FollowCameraTurn *turn;
    FollowCameraState *cam, *defaults;
    FollowCameraOrbit *orbit, *default_orbit;
    FollowCameraTarget *target, *default_target;
    FollowCameraControl *control;
    FollowCameraCollision *collision;
    turn = &((FollowCameraState *)((Camera *)moby)->state_buf)->turn;
    turn->yaw_speed = follow_cam_setting_value_r;
    CLEAR_BITS(turn->auto_yaw);
    CLEAR_BITS(turn->carry_yaw);
    turn->flags = 0;
    CLEAR_BITS(turn->auto_pitch);
    cam = (FollowCameraState *)((Camera *)moby)->state_buf;
    defaults = *(FollowCameraState **)follow_cam_defaults_ptr_r;
    orbit = &cam->orbit;
    target = &cam->target;
    default_orbit = &defaults->orbit;
    default_target = &defaults->target;
    if (orbit->distance_set) {
        orbit->distance = cam_interp_values(&cam->orbit.distance_vel, orbit->distance, orbit->distance_goal,
                                            orbit->distance_stiffness, D_L00_00161DD4_2E72E8, turn->auto_yaw);
    } else {
        orbit->distance = cam_interp_values(&cam->orbit.distance_vel, orbit->distance, default_orbit->distance,
                                            orbit->distance_stiffness, D_L00_00161DD4_2E72E8, turn->auto_yaw);
    }
    if (orbit->height_set) {
        orbit->height = cam_interp_values(&orbit->height_vel, orbit->height, orbit->height_goal,
                                          orbit->height_stiffness, D_L00_00161DD8_2E72E8, 0.0f);
    } else {
        orbit->height = cam_interp_values(&orbit->height_vel, orbit->height, default_orbit->height,
                                          orbit->height_stiffness, D_L00_00161DD8_2E72E8, 0.0f);
    }
    if (target->look_height_set) {
        target->look_height = cam_interp_values(&target->look_height_vel, target->look_height, target->look_height_goal,
                                                target->look_height_stiffness, 0.2f, 0.0f);
    } else {
        target->look_height = cam_interp_values(&target->look_height_vel, target->look_height,
                                                default_target->look_height, target->look_height_stiffness, 0.2f, 0.0f);
    }
    orbit->distance_set = 0;
    orbit->height_set = 0;
    CLEAR_BITS(orbit->distance_goal);
    CLEAR_BITS(orbit->height_goal);
    orbit->rest_distance = default_orbit->distance;
    target->look_height_set = 0;
    CLEAR_BITS(target->look_height_goal);
    ((FollowCameraState *)((Camera *)moby)->state_buf)->keep_orbit = 1;
    ((FollowCameraState *)((Camera *)moby)->state_buf)->view.pitch_down = 0;
    target->side_stiffness = D_L00_00161D70_2E72E8;
    target->up_stiffness = D_L00_00161D70_2E72E8;
    target->side_damping = 0.2f;
    target->up_damping = 0.2f;
    target->sliding = 0;
    collision = &((FollowCameraState *)((Camera *)moby)->state_buf)->collision;
    collision->probe_scale = D_L00_00161DAC_2E72E8;
    collision->step_growth = D_L00_00161DB4_2E72E8;
    collision->steps = D_L00_00161DB0_2E72E8;
    collision->mask = gCamSphereMaskBaseLvl_r;
    control = &((FollowCameraState *)((Camera *)moby)->state_buf)->control;
    control->pull_back_goal = D_L00_00161DEC_2E72E8;
    control->no_pull_back = 0;
}
typedef struct {
    u8 pad0[16];
    void (*fn)(void);
    u8 pad1[0x25C - 0x14];
    u8 *p25C;
    s32 i260;
    u8 pad2[0x380 - 0x264];
} A_y;
typedef struct {
    u8 pad[256];
    f32 f100;
    f32 f104;
} C_y;
typedef struct {
    u8 pad[8192];
    s32 i2000;
} L_y;
#define hero74 (*(Hero *)D_0013F450)
extern char gCameraLvl[];
#define player_camera_y ((A_y *)D_L00_00166D80)

#define D_0013C940_y (*(C_y *)g_controller_state)
#define D_0013F3D0_y (*(L_y *)D_0013F4D0)
extern u8 *coll_sphere_moby_hits[];
#define D_0013CAE0_y ((s32 *)D_0013CBE0)
#define g6F10 ((f32 *)D_L00_00166F10)
extern float follow_cam_turn_blend_weight MACRO_ADDR;
#define g40 D_L00_0015F040
extern short follow_camera_rotation_slide_enabled_gp;
#define g64 (*(s32 *)&D_L00_00161E64)
extern short follow_camera_rotation_slide_trigger_threshold_gp;
#define g54 (*(f32 *)&D_L00_00161E54)
extern short follow_camera_rotation_slide_lateral_spring_target_gp;
#define g58 (*(f32 *)&D_L00_00161E58)
extern short follow_cam_vehicle2_eye_offset;
#define g68 (*(f32 *)&D_L00_00161E68)
extern short follow_cam_vehicle2_distance;
#define g6C (*(f32 *)&D_L00_00161E6C)
extern short follow_cam_vehicle2_height;
#define g70 (*(f32 *)&D_L00_00161E70)
extern short follow_camera_vehicle_collision_probe_step_growth_factor_gp;
#define g74 (*(f32 *)&D_L00_00161E74)
extern short follow_camera_vehicle_collision_probe_scale_gp;
#define g78 (*(f32 *)&D_L00_00161E78)

extern void set_follow_camera_angle_blend_from_direction(void *, float, float);
extern void follow_camera_start_slide(void);
extern void follow_camera_set_height(float, float);
extern void follow_camera_set_distance(float, float, int);
extern void follow_camera_set_offset_scale(int, float, float);
extern void set_follow_camera_flag_226(void);
extern void set_follow_camera_orbit_clamp_mode(int);
extern void follow_camera_set_lateral_spring(float, float);
extern void set_follow_camera_angle_blend_from_position(int, float, float);

/* Per-frame hero-driven tweaks of the type-0 follow camera O: swings behind the hero on event 0xD (camera_id), picks
   orbit distance and height for the vehicle and control modes, runs the player-camera hook table (gCameraLvl),
   looks toward a nearby flagged moby, then times the look-ahead easing (h12/h14/h16) from the recent heading
   changes, writing the blend weight into follow_cam_turn_blend_weight. */
void follow_camera_apply_overrides(Camera *o) {
    FollowCameraControl *s;
    FollowCameraTarget *q;
    FollowCameraCollision *t;
    FollowCameraState *m;
    A_y *a;
    A_y *x;
    f32 v[4];
    f32 f, sum;
    s32 flag = 0;
    s32 n, i;
    s16 k;
    s32 *lp;
    u8 *e;

    s = &((FollowCameraState *)o->state_buf)->control;
    if (hero74.camera_id == HERO_CAMERA_LEDGE && s->mode != 333) {
        f = FastAddRots(hero74.ledge_normal_yaw, DEG(180));
        v[0] = FastCos(f);
        v[1] = FastSin(f);
        v[2] = 0.0f;
        set_follow_camera_angle_blend_from_direction(v, DEG(12), v[2]);
        follow_camera_start_slide();
    }
    if (hero74.state.control_mode == HERO_MODE_SWIM) {
        ((FollowCameraState *)o->state_buf)->target.look_height = 0.25f;
        follow_camera_set_height(0.5f, 0.003f);
    }
    if (hero74.state.control_mode == HERO_MODE_LAND) {
        flag = 1;
        {
            FollowCameraTarget *q5 = &((FollowCameraState *)o->state_buf)->target;
            if (hero74.vehicle_mode == HERO_AS_CLANK) {
                q5->look_height = 0.25f;
                follow_camera_set_height(1.5f, 0.003f);
            } else {
                q5->look_height = 0.25f;
                follow_camera_set_height(2.5f, 0.003f);
            }
        }
    }
    if (hero74.state.control_mode == 16)
        ((FollowCameraState *)o->state_buf)->target.look_height = 0.25f;
    if (hero74.vehicle_mode == HERO_AS_CLANK) {
        if (s->volume == 0) {
            q = &((FollowCameraState *)o->state_buf)->target;
            follow_camera_set_distance(3.0f, 0.003f, 1);
            if (flag == 0) {
                q->look_height = 1.0f;
                follow_camera_set_height(1.0f, 0.003f);
            }
        }
        ((FollowCameraState *)o->state_buf)->collision.step_growth = 0.6f;
    }
    if (hero74.vehicle_mode == HERO_AS_GIANT_CLANK) {
        if (s->mode < 2) {
            follow_camera_set_offset_scale(0, g68, 0.005f);
            follow_camera_set_distance(g6C, 0.003f, 1);
            follow_camera_set_height(g70, 0.003f);
        }
        set_follow_camera_flag_226();
        t = &((FollowCameraState *)o->state_buf)->collision;
        {
            f32 u = g78, w = g74;
            t->step_growth = u;
            t->probe_scale = w;
        }
    }
    if (hero74.item_anim_held != 0 && hero74.state.control_mode != HERO_MODE_GRIND) {
        set_follow_camera_orbit_clamp_mode(0);
        follow_camera_start_slide();
        follow_camera_set_lateral_spring(0.04f, 0.2f);
    }
    x = &player_camera_y[1];
    if (x->fn != 0)
        x->fn();
    a = &player_camera_y[0];
    if (a->p25C != 0 && s->mode < 2) {
        if ((s8)a->p25C[0x20] < 0) {
            a->p25C = 0;
        } else {
            if (0.3f <= absolute_float(D_0013C940_y.f100) || 0.3f <= absolute_float(D_0013C940_y.f104)) {
                a->i260 = 0;
            }
            x = &player_camera_y[0];
            x->i260++;
            if (scale_ticks(400) < x->i260)
                x->i260 = scale_ticks(400);
            f = IntToFloat(x->i260) / IntToFloat(scale_ticks(400));
            set_follow_camera_angle_blend_from_position((s32)(x->p25C + 0x10), f * DEG(12), 0.0f);
        }
    }
    s->mode = 0;
    n = coll_sphere_mobys(15.0f, &D_0013F3D0_y, 1, (void *)D_0013F3D0_y.i2000, 0);
    if (n > 0) {
        lp = (s32 *)coll_sphere_moby_hits;
        for (i = 0; i < n; lp++, i++) {
            e = get_moby_target_info_lvl(*lp);
            if (e != 0 && (f32)e[0xD] != 0.0f) {
                s->mode = 1;
                break;
            }
        }
    }
    if (hero74.state.current == HERO_STATE_THRUSTER_HOVER && (D_0013CAE0_y[0] & 3)) {
        set_follow_camera_orbit_clamp_mode(0);
        follow_camera_start_slide();
        follow_camera_set_lateral_spring(0.04f, 0.2f);
        {
            FollowCameraState *mm = (FollowCameraState *)o->state_buf;
            mm->turn_rise_frames = 0;
            mm->turn_frames = 0;
            mm->turn_fade_frames = 0;
        }
        return;
    }
    /* When the hero's heading changes fast, let the camera slide, and follow last frame's position less. */
    if (g64 == 0)
        return;
    m = (FollowCameraState *)o->state_buf;
    sum = 0.0f;
    {
        s32 j = 0, next;
        f32 *qq = v;
        char *gc = camera_view;
        f32 *gq = (f32 *)gc + 44;
        do {
            next = j + 1;
            *qq = FastDiffRots(gq[j - 1], gq[j]);
            sum += *qq;
            qq++;
            j = next;
        } while (j < 4);
    }

    sum *= 0.25f;
    {
        f32 c = sum * 5.0f;
        if (1.0f < c)
            c = 1.0f;
        c = 1.0f - c;
        if (c < g54)
            m->turn_frames = scale_ticks(32);
    }
    if (m->turn_frames != 0) {
        if (FastDecTimer(&m->turn_frames))
            m->turn_fade_frames = scale_ticks(45);
        follow_camera_start_slide();
        k = ++m->turn_rise_frames;
        if (scale_ticks(30) < k)
            m->turn_rise_frames = scale_ticks(30);
        f = IntToFloat(m->turn_rise_frames) / IntToFloat(scale_ticks(30));
        follow_camera_set_lateral_spring((g58 - 0.015f) * f + 0.015f, 0.2f);
        g40 = 0.0f;
    } else if (m->turn_fade_frames != 0) {
        FastDecTimer(&m->turn_fade_frames);
        f = IntToFloat(m->turn_fade_frames) / IntToFloat(scale_ticks(45));
        f *= -0.75f;
        f += 0.75f;
        g40 = f;
        m->turn_rise_frames = 0;
    } else {
        m->turn_rise_frames = 0;
        g40 = 0.75f;
    }
}
extern float camera_view_vertical_axis[];
extern float follow_cam_min_eye_distance SDATA(follow_cam_min_eye_distance);

/* Builds the follow camera's view from its target. With snap it first puts the camera behind the hero, in front of any
   wall in between. */
void rebuild_follow_camera_pose(int snap) {
    CameraSystem *cams = (CameraSystem *)gCameraLvl;
    Camera *cam = (Camera *)(*(char **)&cams->current);
    CameraFollow *track = &cams->follow;
    FollowCameraState *data = (FollowCameraState *)cam->state_buf;
    FollowCameraOrbit *orbit = &data->orbit;
    FollowCameraTarget *target = &data->target;
    float up[4], rise[4], look[4], eye[4];
    int mask;
    float *from, *to;
    if (snap) {
        float offset[4], part[4], basis[12], delta[4], start[4];
        float length;
        struct Hero *hero = (struct Hero *)g_hero;
        char *hero2, *hero3;
        part[0] = -orbit->distance;
        part[1] = 0.0f;
        part[2] = orbit->height;
        part[3] = 0.0f;
        mask = 0x94;
        copy_matrix3x4(basis, hero);
        transform_vector_by_basis(offset, part, &target->moby->rot_row0);
        FastVecAdd(&cam->pos, &target->pos, offset);
        FastVecScale(rise, &target->moby->rot_row2, target->look_height);
        FastVecAdd(eye, &target->pos, rise);
        if (coll_line(eye, &cam->pos, mask, *(int *)&hero->moby, 0)) {
            if (vec_distance_xy(collision_hit_point_a, eye) < 0.001f)
                mask = 0x96;
        }
        hero2 = g_hero;
        if (coll_line(eye, &cam->pos, mask, *(int *)&((struct Hero *)hero2)->moby, 0)) {
            FastVecSub(delta, (float *)collision_hit_point_a, eye);
            length = FastVecLength(delta);
            if (length == 0.0f) {
                qcopy(&cam->pos, &target->pos);
            } else if (length < follow_cam_min_eye_distance) {
                /* the wall is too close to the eye: lift the eye out of it and trace again */
                float radius = 0.5f;
                int i;
                FastVecScale(rise, &target->moby->rot_row2, radius);
                FastVecAdd(eye, &target->pos, rise);
                qcopy(start, eye);
                for (i = 0; i < 3; i++) {
                    if (coll_sphere(radius, eye, 4, 0)) {
                        qcopy(eye, coll_hit_position);
                    } else if (i == 0) {
                        radius += 0.25f;
                    } else {
                        break;
                    }
                }
                FastVecSub(delta, eye, start);
                length = FastVecLength(delta);
                if (length == 0.0f) {
                    qcopy(&cam->pos, &target->pos);
                } else {
                    FastVecScale(delta, delta, orbit->distance / length);
                    FastVecAdd(&cam->pos, start, delta);
                    hero3 = g_hero;
                    if (coll_line(start, &cam->pos, mask, *(int *)&((struct Hero *)hero3)->moby, 0)) {
                        FastVecSub(delta, (float *)collision_hit_point_a, eye);
                        length = FastVecLength(delta);
                        if (length == 0.0f) {
                            qcopy(&cam->pos, &target->pos);
                        } else {
                            FastVecScale(delta, delta, (length - 0.5f) / length);
                            FastVecAdd(&cam->pos, eye, delta);
                        }
                    }
                }
            } else {
                FastVecScale(delta, delta, (length - 0.5f) / length);
                FastVecAdd(&cam->pos, eye, delta);
            }
        }
        /* straight above or below the target: nudge the camera sideways */
        FastVecSub(offset, &cam->pos.x, &target->pos.f[0]);
        length = FastVecDot(offset, &track->up_target);
        FastVecScale(part, &track->up_target, length);
        FastVecSub(offset, offset, part);
        if (FastVecLength(offset) < 0.05f) {
            if (random_integer_below(2))
                cam->pos.x += 0.5f;
            else
                cam->pos.x -= 0.5f;
            if (random_integer_below(2))
                cam->pos.y += 0.5f;
            else
                cam->pos.y -= 0.5f;
            cam->pos.z += 0.5f;
        }
    }
    from = &cam->pos.x;
    to = &cam->prev_pos.x;
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    qcopy(up, camera_view_vertical_axis);
    vec_scale_to_length(rise, up, target->look_height);
    FastVecAdd(eye, rise, &target->pos);
    FastVecSub(look, eye, &cam->pos.x);
    vec_scale_to_length(cam->basis, look, 1.0f);
    qcopy(&cam->basis[2], up);
    FastVecCross(&cam->basis[1], cam, &cam->basis[2]);
    vec_scale_to_length(&cam->basis[1], &cam->basis[1], 1.0f);
    FastVecCross(&cam->basis[2], &cam->basis[1], cam);
    qcopy(cam->type_data, (char *)cam);
}
extern char hero_gravity_dir_r[] __asm__("D_0013F6E0");

/* Takes over the follow camera from where camera m already is, so that the view does not jump.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/vendor/002e5e38.c, FUN_L00_002e6bf8. */
void reset_follow_camera_state_from_position(Camera *m) {
    float dn[4];
    float t[4];
    FollowCameraState *d;
    char *b;
    FollowCameraOrbit *c;
    FollowCameraTarget *e;

    if (m->id == CAMERA_ID_BEHIND_HERO) {
        b = (char *)m->state_buf;
        d = (FollowCameraState *)b;
        c = &d->orbit;
        b += 64; /* KEPT: to FollowCameraState.target; retail moves this pointer and copies it to e */
        e = (FollowCameraTarget *)b;
        FastVecScale(dn, hero_gravity_dir_r, -1.0f);
        qcopy(&e->pos, hero_gravity_dir_r - 0x210);
        qcopy(&d->target.eased, b);
        FastVecScale(&d->target.pos_up, dn, FastVecDot(b, dn));
        clear_u64_value(d->target.side_vel);
        clear_u64_value(d->target.up_vel);
        clear_u64_value(d->target.eased_look_vel);
        FastVecScale(t, dn, c->height);
        FastVecAdd(&d->target.origin, t, &e->pos);
        FastVecScale(t, dn, ((FollowCameraTarget *)b)->look_height);
        FastVecAdd(&d->target.eased_look, t, &e->pos);
        qcopy(&d->target.look, &d->target.eased_look);
        FastVecSub(&c->offset, &m->pos, &d->target.origin);
        qcopy(&d->orbit.eased_offset, &c->offset);
        qcopy(&d->eye, &m->pos);
        FastVecAdd(&d->collision.eye, &d->target.origin, &c->offset);
        d->control.volume = 0;
    }
}
typedef int V128_2E8210 __attribute__((mode(TI)));
extern Hero g_hero_r __asm__("D_0013F450");
extern char gHeroPos_r[] __asm__("D_0013F4D0");
extern int D_L00_00161E5C_2E8210 SDATA(D_L00_00161E5C);
extern int D_L00_00161E60_2E8210 SDATA(D_L00_00161E60);
extern float D_L00_00161D70_2E8210 SDATA(D_L00_00161D70);
extern float D_L00_00161DEC_2E8210 SDATA(D_L00_00161DEC);
extern float D_L00_00161DAC_2E8210 SDATA(D_L00_00161DAC);
extern float D_L00_00161DB0_2E8210 SDATA(D_L00_00161DB0);
extern float D_L00_00161DB4_2E8210 SDATA(D_L00_00161DB4);
extern int D_L00_00161DF4_2E8210 SDATA(D_L00_00161DF4);
extern float follow_cam_turn_blend_weight_r __asm__("D_L00_0015F040") MACRO_ADDR;
extern float follow_cam_setting_value_r2 __asm__("D_L00_0015F044") MACRO_ADDR;
extern int gCamSphereMaskBaseLvl_r2 __asm__("D_L00_0015F060") MACRO_ADDR;
extern Camera *camera_cross_axis_ptr;

extern void reset_follow_camera_state_from_position_r(Camera *) __asm__("func_L00_002E80A8");
extern void follow_camera_reset_r(Camera *) __asm__("func_L00_002E58E0");
extern void rebuild_follow_camera_pose_r(int) __asm__("func_L00_002E7B68");

/* Sets up the follow camera: the default distance is 4.64, the orbit centre 2 and the point looked at 1.5 above the
   hero. It takes over the view it finds when asked to, and else starts behind the hero. */
void follow_camera_setup(Camera *m) {
    FollowCameraTarget *a;
    FollowCameraOrbit *b;
    FollowCameraState *c;
    FollowCameraState *e;
    FollowCameraView *f;
    FollowCameraState *d;
    FollowCameraCollision *g;
    char *q1;
    char *q2;
    char *q3;
    FollowCameraUnused2 *p240;
    int r;
    float t;
    float v0[4];
    float v1[4];

    D_L00_00161E5C_2E8210 = 0;
    D_L00_00161E60_2E8210 = 0;
    a = &((FollowCameraState *)m->state_buf)->target;
    qcopy(&a->pos, gHeroPos_r);
    a->look_height = 1.5f;
    a->moby = (struct Moby *)g_hero_r.moby;
    a->mode = 0;
    a->sliding = 0;
    a->side_damping = 0.2f;
    a->side_stiffness = D_L00_00161D70_2E8210;
    a->up_stiffness = D_L00_00161D70_2E8210;
    a->up_damping = 0.2f;
    a->look_height_stiffness = 0.005f;
    a->blend_frames = 0;
    a->slide_frames = 0;
    CLEAR_BITS(a->look_height_goal);
    a->look_height_set = 0;
    CLEAR_BITS(a->look_height_vel);

    b = &((FollowCameraState *)m->state_buf)->orbit;
    b->distance = 4.64f;
    b->distance_stiffness = 0.003f;
    b->height_stiffness = 0.003f;
    b->height = 2.0f;
    b->rest_distance = 4.64f;
    CLEAR_BITS(b->yaw_step);
    CLEAR_BITS(b->pitch_step);
    CLEAR_BITS(b->dist_vel);
    CLEAR_BITS(b->yaw_vel);
    CLEAR_BITS(b->pitch_vel);
    b->distance_set = 0;
    b->height_set = 0;
    CLEAR_BITS(b->distance_vel);
    CLEAR_BITS(b->height_vel);

    c = (FollowCameraState *)m->state_buf;
    c->keep_orbit = 1;
    c->turn_frames = 0;
    c->turn_fade_frames = 0;
    c->turn_rise_frames = 0;
    follow_cam_turn_blend_weight_r = 0.75f;

    e = (FollowCameraState *)m->state_buf;
    e->view.blend_frames = 0;
    f = &e->view;
    CLEAR_BITS(f->height_vel);
    CLEAR_BITS(f->look_height_vel);
    f->pitch_down = 0;
    CLEAR_BITS(f->tilt);
    CLEAR_BITS(f->tilt_vel);

    q1 = (char *)m->state_buf;
    ((FollowCameraState *)q1)->unk190.unk00 = 0;
    q1 = (char *)&((FollowCameraState *)q1)->unk190;
    ((FollowCameraUnused *)q1)->unk08 = 0.005f;
    ((FollowCameraUnused *)q1)->unk0C = 0.2f;
    ((FollowCameraUnused *)q1)->unk10 = DEG(9);
    ((FollowCameraUnused *)q1)->unk04 = 0;
    ((FollowCameraUnused *)q1)->unk14 = 14.2857f;

    q2 = (char *)m->state_buf;
    CLEAR_BITS(((FollowCameraState *)q2)->turn.yaw);
    q2 = (char *)&((FollowCameraState *)q2)->turn;
    ((FollowCameraTurn *)q2)->yaw_speed = follow_cam_setting_value_r2;
    ((FollowCameraTurn *)q2)->unk18 = DEG(30);
    CLEAR_BITS(((FollowCameraTurn *)q2)->pitch);
    CLEAR_BITS(((FollowCameraTurn *)q2)->yaw_vel);
    CLEAR_BITS(((FollowCameraTurn *)q2)->pitch_vel);
    ((FollowCameraTurn *)q2)->flags = 0;
    CLEAR_BITS(((FollowCameraTurn *)q2)->auto_yaw);
    CLEAR_BITS(((FollowCameraTurn *)q2)->carry_yaw);
    CLEAR_BITS(((FollowCameraTurn *)q2)->auto_pitch);

    q3 = (char *)m->state_buf;
    ((FollowCameraState *)q3)->control.volume = 0;
    q3 = (char *)&((FollowCameraState *)q3)->control;
    ((FollowCameraControl *)q3)->mode = 0;
    ((FollowCameraControl *)q3)->pull_back_frames = 0;
    ((FollowCameraControl *)q3)->no_pull_back = 0;
    ((FollowCameraControl *)q3)->pull_back = b->distance;
    ((FollowCameraControl *)q3)->pull_back_goal = D_L00_00161DEC_2E8210;

    d = (FollowCameraState *)m->state_buf;
    r = scale_ticks(2000);
    g = &d->collision;
    g->pull_in = 0.0f;
    g->let_out = 0;
    g->unk36 = 0;
    g->surface = 0;
    g->blocked_frames = 0;
    g->pull_in_frames = r;
    g->probe_scale = D_L00_00161DAC_2E8210;
    g->step_growth = D_L00_00161DB4_2E8210;
    g->steps = D_L00_00161DB0_2E8210;
    g->mask = gCamSphereMaskBaseLvl_r2;
    clear_u64_value(d->collision.unk10);

    p240 = &((FollowCameraState *)m->state_buf)->unk240;
    p240->unk28 = 0;
    p240->unk24 = 0;
    qcopy(p240->unk00, gHeroPos_r);
    qcopy(p240->unk10, gHeroPos_r);

    if (m->handoff_state == 2) {
        reset_follow_camera_state_from_position_r(m);
        qcopy(m->type_data, m->basis);
        if (camera_cross_axis_ptr->id == 7 && g_hero_r.frames_off_ground.s == 0) {
            e->view.blend_frames = 0;
        } else {
            f->blend_frames = scale_ticks(D_L00_00161DF4_2E8210);
        }
    } else {
        follow_camera_reset_r(m);
        rebuild_follow_camera_pose_r(1);
    }
    FastVecSub(&b->offset, &m->pos, &a->origin);
    qcopy(&b->eased_offset, &b->offset);
    qcopy(&c->eye, &m->pos);
    qcopy(&g->eye, &m->pos);
    FastVecScale(v0, hero_gravity_dir_r, FastVecDot(&b->offset, hero_gravity_dir_r));
    FastVecSub(v1, &b->offset, v0);
    t = b->distance - FastVecLength(v1);
    g->pull_in = t;
    if (t < -0.1f) {
        g->let_out = 1;
    }
    f->height = b->height;
    f->look_height = a->look_height;
    m->transition_state = CAMERA_TRANSITION_NONE;
}
extern Hero g_hero_r2 __asm__("D_0013F450");
extern float follow_cam_collision_pull_in_speed SDATA(follow_cam_collision_pull_in_speed);

short func_001F9850_E85E8(int) __asm__("func_001F9850");

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e7138. */
int update_follow_camera_orbit_after_collision(unsigned char *m, void *b, int c, int d) {
    FollowCameraState *q = (FollowCameraState *)((Camera *)m)->state_buf;
    FollowCameraOrbit *A = &q->orbit;
    FollowCameraCollision *B = &q->collision;
    FollowCameraTarget *C = &q->target;
    float len, dist, k;
    Hero *G;
    len = FastVecLength(&A->offset);
    FastVecSub(&A->offset, b, &q->target.origin);
    if (B->surface) {
        vec_scale_to_length(&A->offset, &A->offset, A->distance - B->pull_in);
        return d;
    }
    dist = FastVecLength(&A->offset);
    if (g_hero_r2.vehicle_mode != HERO_AS_GIANT_CLANK && absolute_float(g_controller_state_analog) > 0.05f && d) {
        dist -= (follow_cam_collision_pull_in_speed)*frame_scale;
        B->pull_in_frames = func_001F9850_E85E8(2180);
    }
    k = (follow_cam_min_eye_distance);
    if (!c && g_hero_r2.state.control_mode != HERO_MODE_FALL && len < dist) {
        FastVecScale(&A->offset, &A->offset, len / dist);
        B->pull_in = A->distance - len;
        return d;
    }
    if (dist < k) {
        if (dist <= 1e-4f)
            vec_scale_to_length(&A->offset, &C->moby->rot_row0, -k);
        else
            FastVecScale(&A->offset, &A->offset, k / dist);
        dist = (follow_cam_min_eye_distance);
    }
    B->pull_in = A->distance - dist;
    return 1;
}
typedef unsigned int Q002e7318 __attribute__((mode(TI)));
extern CameraFollow camera_view_r2 __asm__("D_L00_00166F10");
extern f32 D_L00_00161DA8_E87C8 SDATA(D_L00_00161DA8);
extern Vec4 collision_hit_point_r __asm__("D_L00_00173F60");
extern Vec4 coll_resolved_pos_r __asm__("D_L00_00173F70");

extern s32 compute_follow_camera_radial_collision_positions_r(Vec4 *, f32) __asm__("func_L00_002E5630");
extern s32 coll_sphere_r(Vec4 *, f32, s32, s32) __asm__("func_L00_001F10E0");
extern s32 update_follow_camera_orbit_after_collision_r(Camera *, Vec4 *, s32, s32) __asm__("func_L00_002E85E8");

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/vendor/002e5e38.c, FUN_L00_002e7318. */
/* Pushes the camera's place out of walls, three times at most, and notes whether it touches a ceiling or a floor. */
s32 resolve_follow_camera_endpoint_collisions(Camera *o) {
    Vec4 pos;
    Vec4 tmp;
    FollowCameraState *b = (FollowCameraState *)o->state_buf;
    FollowCameraCollision *x = &b->collision;
    FollowCameraTarget *b40 = &b->target;
    FollowCameraOrbit *b130 = &b->orbit;
    FollowCameraState *p;
    f32 lim;
    f32 d;
    s32 w;
    s32 i;
    s32 ha = 0;
    s32 hb = 0;
    s32 r;
    CameraFollow *g = &camera_view_r2;

    FastVecAdd(&pos, &b->target.origin, &b130->offset);
    x->surface = 2;
    p = (FollowCameraState *)((Camera **)g)[-4]->state_buf; /* gCameraLvl.current */
    w = x->mask;
    lim = D_L00_00161DA8_E87C8 + p->collision.probe_scale * p->collision.step_growth * (p->collision.steps - 1.0f);
    i = 0;
    while (i < 3) {
        if (compute_follow_camera_radial_collision_positions_r(&pos, lim)) {
            ha = 1;
        } else {
            if (!coll_sphere_r(&pos, lim, w, (s32)g->hero_coll_moby))
                break;
            hb = 1;
        }
        if (x->surface != 0) {
            FastVecSub(&tmp, &collision_hit_point_r, &pos);
            vec_scale_to_length(&tmp, &tmp, 1.0f);
            d = FastVecDot(&g->up_target, &tmp);
            if (d > 0.75f)
                x->surface = 1;
            else if (d < -0.75f)
                x->surface = -1;
            else
                x->surface = 0;
        }
        qcopy(&pos, &coll_resolved_pos_r);
        i++;
    }
    r = update_follow_camera_orbit_after_collision_r(o, &pos, ha, hb);
    FastVecAdd(&x->eye, &b40->origin, &b130->offset);
    if (x->surface == 2)
        x->surface = 0;
    return r;
}
/* A test that retail left out: never a collision. KEPT: the unused buffer gives the function its stack frame. */
long return_follow_camera_no_collision(void) {
    char buf[80];
    return 0;
}

/* The move that takes a probe out of a wall: b goes s0 further from c, then onto the sphere of radius s1 around the
   orbit's centre. out is how far that is from d. */
void compute_follow_camera_collision_delta(char *m, float *out, float *b, float *c, float *d, float s0, float s1) {
    float v0[4];
    float v1[4];
    float v2[4];
    float v3[4];
    char *p = (char *)((Camera *)m)->state_buf;
    FastVecSub(v0, b, c);
    p += 144; /* KEPT: to FollowCameraState.target.origin; retail moves the pointer itself */
    vec_scale_to_length(v1, v0, s0);
    FastVecAdd(b, b, v1);
    FastVecSub(v2, b, (float *)p);
    vec_scale_to_length(v2, v2, s1);
    FastVecAdd(v3, p, v2);
    FastVecSub(out, v3, d);
}
typedef float V4_2E8AC8[4] __attribute__((aligned(16)));
extern int coll_sphere_r2(void *, int, void *, float) __asm__("func_L00_001F10E0");

extern void compute_follow_camera_collision_delta_r(void *, void *, void *, void *, void *, float,
                                                    float) __asm__("func_L00_002E89E0");
extern Camera *g_current_follow_cam_r2 __asm__("D_L00_00166F00");
extern char coll_resolved_pos_r2[] __asm__("D_L00_00173F70");
extern int gCamSphereMaskLvl_r __asm__("D_L00_0015F05C") MACRO_ADDR;
extern float D_L00_00161DA8_2E8AC8 SDATA(D_L00_00161DA8);
extern char g_hero_r3[] __asm__("D_0013F450");

int func_L00_002E8AC8_r(Camera *m, float *pos, int unused, float sa, float sb) __asm__("func_L00_002E8AC8");
/* Moves a probe at pos out of the wall it touches, three times at most. A hit counts only when it is closer to the line
   from the orbit's centre to the camera than three quarters of the probe's size there. Returns 1 if the first did. */
int func_L00_002E8AC8_r(Camera *m, float *pos, int unused, float sa, float sb) {
    V4_2E8AC8 r;
    V4_2E8AC8 t;
    V4_2E8AC8 o;
    V4_2E8AC8 a;
    V4_2E8AC8 b;
    V4_2E8AC8 e;
    V4_2E8AC8 w;
    V4_2E8AC8 u;
    FollowCameraState *g = (FollowCameraState *)g_current_follow_cam_r2->state_buf;
    FollowCameraState *d = (FollowCameraState *)m->state_buf;
    FollowCameraOrbit *c = &d->orbit;
    FollowCameraCollision *q = &d->collision;
    int res = 0;
    float f21;
    float dist;
    float lim;

    f21 = D_L00_00161DA8_2E8AC8 + g->collision.probe_scale * g->collision.step_growth * (g->collision.steps - 1.0f);
    clear_u64_value(r);
    qcopy(o, pos);
    qcopy(a, collision_hit_point_a);
    qcopy(b, coll_resolved_pos_r2);
    FastVecAdd(e, &d->target.origin, &c->offset);
    dist = get_nearest_point_on_path_piece(w, a, &d->target.origin, e, 0.0f);
    lim = fast_vec_dist(&d->target.origin, w) / (c->distance - q->pull_in);
    lim = (D_L00_00161DA8_2E8AC8 + (f21 - D_L00_00161DA8_2E8AC8) * lim) * 0.75f;
    if (dist < lim) {
        res = 1;
        compute_follow_camera_collision_delta_r(m, r, w, a, o, lim - dist, sa);
        qcopy(pos, b);
        if (coll_sphere_r2(pos, gCamSphereMaskLvl_r, (void *)((Hero *)g_hero_r3)->moby, sb)) {
            FastVecSub(t, o, pos);
            FastVecAdd(a, collision_hit_point_a, t);
            dist = get_nearest_point_on_path_piece(w, a, &d->target.origin, e, 0.0f);
            lim = fast_vec_dist(&d->target.origin, w) / (c->distance - q->pull_in);
            lim = (D_L00_00161DA8_2E8AC8 + (f21 - D_L00_00161DA8_2E8AC8) * lim) * 0.75f;
            if (dist < lim) {
                compute_follow_camera_collision_delta_r(m, u, w, a, o, lim - dist, sa);
                FastVecAdd(r, r, u);
                qcopy(pos, coll_resolved_pos_r2);
                if (coll_sphere_r2(pos, gCamSphereMaskLvl_r, (void *)((Hero *)g_hero_r3)->moby, sb)) {
                    FastVecSub(t, o, pos);
                    FastVecAdd(a, collision_hit_point_a, t);
                    dist = get_nearest_point_on_path_piece(w, a, &d->target.origin, e, 0.0f);
                    lim = fast_vec_dist(&d->target.origin, w) / (c->distance - q->pull_in);
                    lim = (D_L00_00161DA8_2E8AC8 + (f21 - D_L00_00161DA8_2E8AC8) * lim) * 0.75f;
                    if (dist < lim) {
                        compute_follow_camera_collision_delta_r(m, u, w, a, o, lim - dist, sa);
                        FastVecAdd(r, r, u);
                    }
                }
            }
        }
    }
    FastVecAdd(pos, o, r);
    return res;
}
typedef float V[4] __attribute__((aligned(16)));

extern V collision_hit_point;

/* 1 when the sweep's first probe hit something behind it, seen from the orbit's centre. That cannot block the view. */
int reject_follow_camera_first_step_backward_hit(void *camera, int step, float *probe) {
    V diff;
    FollowCameraOrbit *orbit;

    if (step == 1) {
        orbit = &((FollowCameraState *)((Camera *)camera)->state_buf)->orbit;
        FastVecSub(diff, collision_hit_point, probe);
        if (FastVecDot(diff, &orbit->offset) < 0.0f) {
            return 1;
        }
    }
    return 0;
}
typedef float V4[4] __attribute__((aligned(16)));
extern int coll_sphere_b(void *, int, void *, float) __asm__("func_L00_001F10E0");
extern int reject_follow_camera_first_step_backward_hit_f(void *, int, float *, float) __asm__("func_L00_002E8E78");

extern int gCamSphereMaskLvl MACRO_ADDR;
extern V4 collision_hit_point;
extern float follow_cam_min_distance_gp SDATA(follow_cam_min_distance_gp);

/* Sweeps bigger and bigger probes from the orbit's centre to the camera, and turns the orbit past what they hit. The
   camera also comes closer while the player turns the stick. Returns 1 if the orbit changed. */
int resolve_follow_camera_orbit_path_collisions(char *m) {
    V4 v0, v1, x, t, u, w;
    FollowCameraTarget *pa;
    int ret;
    int i;
    float f20, f22;
    FollowCameraState *p;
    FollowCameraOrbit *s21;
    FollowCameraCollision *s18;
    ret = 0;
    p = (FollowCameraState *)((Camera *)m)->state_buf;
    pa = &p->target;
    s21 = &p->orbit;
    s18 = &p->collision;
    qcopy(v0, &s21->offset);
    f22 = 0.0f;
    qcopy(v1, &p->target.origin);
    f20 = follow_cam_min_distance_gp;
    vec_scale_to_length(x, v0, 1.0f);
    i = 0;
    while (i < truncate_float_to_s32(s18->steps - 1.0f)) {
        if (i > 0 && test_follow_camera_point_in_collision_volume((VS *)v1) == 0) {
            struct Hero *base = (struct Hero *)g_hero;
            if (coll_sphere_b(v1, gCamSphereMaskLvl, *(void **)&base->moby, f20) != 0 &&
                reject_follow_camera_first_step_backward_hit_f(m, i, v1, f20) == 0) {
                qcopy(t, collision_hit_point);
                qcopy(u, v1);
                if (adjust_follow_camera_orbit_probe_for_collisions(m, v1, i, f22, f20) != 0) {
                    ret = 1;
                    if (base->vehicle_mode != HERO_AS_GIANT_CLANK) {
                        if (absolute_float(*(float *)(&g_controller_state_analog)) > 0.05f) {
                            FastVecSub(w, t, u);
                            vec_scale_to_length(w, w, 1.0f);
                            if (absolute_float(FastVecDot(camera_view_vertical_axis, w)) < 0.75f) {
                                int snd = scale_ticks(2180);
                                float lim = follow_cam_min_eye_distance;
                                s18->pull_in += follow_cam_collision_pull_in_speed * frame_scale;
                                s18->pull_in_frames = snd;
                                if (s21->distance - s18->pull_in < lim) {
                                    s18->pull_in = s21->distance - lim;
                                }
                            }
                        }
                    }
                    FastVecSub(w, v1, &pa->origin.f[0]);
                    vec_scale_to_length(&s21->offset, w, s21->distance - s18->pull_in);
                    vec_scale_to_length(x, &s21->offset, 1.0f);
                }
            }
        }
        f20 += s18->probe_scale * s18->step_growth;
        f22 += f20;
        FastVecScale(t, x, f20 * ((s21->distance - s18->pull_in) / s21->distance));
        i++;
        FastVecAdd(v1, v1, t);
    }
    return ret;
}
typedef int Q_2e7d20 __attribute__((mode(TI)));
typedef union {
    Q_2e7d20 q;
    f32 f[4];
    s32 i[4];
} V_2e7d20;
typedef struct {
    u8 pad0[24];
    u8 b18;
    u8 b19;
    u16 h1A;
    u8 pad1C[20];
} W_2e7d20;
typedef struct {
    u8 pad80[8320];
    u8 *p2080;
    s32 i2084;
    u8 pad2088[0x20A4 - 0x2088];
    u8 b20A4;
} GS;
#define D_0013F450_x (*(GS *)D_0013F450)
#define D_L00_00166F10_x ((u8 *)D_L00_00166F10)
#define D_L00_00166EC0_x ((u8 *)D_L00_00166EC0)
extern u8 *follow_cam_hidden_collision_mobies[];
extern f32 follow_cam_moby_min_distance SDATA(follow_cam_moby_min_distance);
extern int camera_collision_mask SDATA(camera_collision_mask);

extern float g_frame_scale_sq MACRO_ADDR;
#define D_0015EE84_ANCH (*(int *)((char *)&D_0015EE64 + 0x20))
#define D_0015EE84_x (*(int *)&D_0015EE84)
typedef struct {
    u8 pad[256];
    f32 x;
    f32 y;
} C940_2e7d20_t;
typedef struct {
    u8 pad[24];
    s32 p18;
    s32 p1C;
    u8 v20[16];
} E40_2e7d20_t;
#define D_L00_00173F60_x (*(E40_2e7d20_t *)((u8 *)&D_L00_00173F60 - 0x20))
#define CAST_func_001F9C08 ((void (*)(void *, void *, void *, f32))lerp_vector_v)
#define CAST_func_L00_001F2BE8 ((s32 (*)(void *, s32, void *, s32, f32))func_L00_001F2BE8)

#define CAST_func_001F9BF0 ((void (*)(void *, void *, void *))func_001F9BF0)
#define CAST_func_L00_002E8EE0 ((s32 (*)(void *))func_L00_002E8EE0)
#define CAST_func_L00_002E89D0 ((s32 (*)(void *))func_L00_002E89D0)
#define CAST_func_L00_002E87C8 ((s32 (*)(void *))func_L00_002E87C8)

#define CAST_func_L00_001EFFF0 ((s32 (*)(void *, void *, s32, void *, s32))func_L00_001EFFF0)
#define CAST_func_L00_002E5740 ((s32 (*)(void *))func_L00_002E5740)

void InitDirectionalHitQuery_v(void *, void *, s32, void *, f32) __asm__("func_L00_0025A8C0");

#define AF_2e7d20(o) (*(f32 *)(a + (o)))
#define BF_2e7d20(o) (*(f32 *)(b + (o)))
#define BH_2e7d20(o) (*(s16 *)(b + (o)))
#define BI_2e7d20(o) (*(s32 *)(b + (o)))

/* Keeps the view on the hero free: turns the orbit past some mobys, hides the others from the collision tests, runs the
   wall tests, and then lets the camera back out slowly. A hero who stays out of sight for half a second resets the
   camera system. */
void follow_camera_avoid_mobies(int mi) {
    Camera *camera_moby = (Camera *)mi;
    V_2e7d20 probe_center, moby_offset_or_camera_endpoint, v20, planar_moby_direction, orbit_side_direction;
    W_2e7d20 hit_descriptor;
    FollowCameraState *x;
    FollowCameraOrbit *orbit_state;
    FollowCameraCollision *collision;
    s32 hit, cnt, any;
    s32 j;
    Moby *nearby_moby;
    s32 nearby_moby_count;
    s32 i;
    s32 nearby_moby_type_id;
    s32 retraction_timer_or_below_hold_threshold;
    f32 probe_diameter;
    f32 f;
    u8 *base;
    f32 g;
    Moby *restored_moby;

    base = D_L00_00166F10_x;
    x = (FollowCameraState *)camera_moby->state_buf;
    orbit_state = &x->orbit;
    collision = &x->collision;
    hit = 0;
    cnt = 0;
    any = 0;
    probe_diameter = orbit_state->distance - collision->pull_in + 1.5f;
    if (D_0015EE84_ANCH == 15) {
        any = D_0013F450_x.b20A4 == 2;
    }
    CAST_func_001F9C08(&probe_center, &x->target.origin, base - 0x50, 0.5f);
    nearby_moby_count = CAST_func_L00_001F2BE8(&probe_center, 1, D_0013F450_x.p2080, 0, probe_diameter * 0.5f);
    if (nearby_moby_count > 0) {
        i = nearby_moby_count;
        j = 0;
        do {
            nearby_moby = (Moby *)coll_sphere_moby_hits[j];
            if (nearby_moby->collision == 0) {
                goto next;
            }
            if (test_moby_linked_record_word8(nearby_moby) && !any) {
                goto next;
            }
            nearby_moby_type_id = nearby_moby->oclass;
            if (nearby_moby_type_id != 114 && nearby_moby_type_id != 11 && nearby_moby_type_id != 44 &&
                nearby_moby_type_id != 154 && nearby_moby_type_id != 255 && nearby_moby_type_id != 914 &&
                nearby_moby_type_id != 1106 && nearby_moby_type_id != 851) {
                follow_cam_hidden_collision_mobies[cnt] = (u8 *)nearby_moby;
                cnt++;
                nearby_moby->collision = 0;
                goto next;
            }
            CAST_func_001F9BF0(&moby_offset_or_camera_endpoint, (u8 *)&nearby_moby->pos, &x->target.origin);
            FastVecScale(&v20, base + 0x30, FastVecDot(base + 0x30, &moby_offset_or_camera_endpoint));
            CAST_func_001F9BF0(&planar_moby_direction, &moby_offset_or_camera_endpoint, &v20);
            vec_scale_to_length(&planar_moby_direction, &planar_moby_direction, 1.0f);
            f = FastVecDot(&planar_moby_direction, &orbit_state->offset);
            f = FastArcSin(f / (orbit_state->distance - collision->pull_in));
            if (absolute_float(DEG(90) - f) < DEG(25)) {
                FastVecCross(&orbit_side_direction, &orbit_state->offset, base + 0x30);
                vec_scale_to_length(&orbit_side_direction, &orbit_side_direction, 1.0f);
                if (0.0f < FastVecDot(&orbit_side_direction, &moby_offset_or_camera_endpoint)) {
                    rotate_vector_around_axis(&orbit_state->offset, &orbit_state->offset, base + 0x20, -DEG(1));
                } else {
                    rotate_vector_around_axis(&orbit_state->offset, &orbit_state->offset, base + 0x20, DEG(1));
                }
            }
        next:
            j++;
        } while (--i != 0);
    }
    if (D_0013F450_x.i2084 != 127 && (D_0015EE84_x != 13 || D_0013F450_x.i2084 != 123)) {
        hit = CAST_func_L00_002E8EE0(camera_moby) != 0;
    }
    hit = CAST_func_L00_002E89D0(camera_moby) == 0 ? hit : 1;
    hit = CAST_func_L00_002E87C8(camera_moby) == 0 ? hit : 1;
    g = orbit_state->distance;
    if (g - collision->pull_in < follow_cam_moby_min_distance) {
        collision->pull_in = g - follow_cam_moby_min_distance;
        collision->pull_in_frames = scale_ticks(2000);
    }
    if (collision->let_out != 0) {
        goto dec;
    }
    if (hit) {
        goto slow;
    }
    retraction_timer_or_below_hold_threshold = collision->pull_in_frames;
    retraction_timer_or_below_hold_threshold = retraction_timer_or_below_hold_threshold < scale_ticks(2000);
    if (retraction_timer_or_below_hold_threshold && collision->pull_in_frames > 0) {
        goto dec;
    }
    if (!((*(C940_2e7d20_t *)g_controller_state).x < 0.3f)) {
        goto slow;
    }
    if (!((*(C940_2e7d20_t *)g_controller_state).y < 0.3f)) {
        goto slow;
    }
dec:
    if (FastDecTimer((u8 *)&collision->pull_in_frames)) {
        collision->let_out = 0;
    }
    if (collision->let_out != 0) {
        if (FastDecTimer((u8 *)&collision->pull_in_frames)) {
            collision->let_out = 0;
        }
    }
    f = IntToFloat(collision->pull_in_frames);
    collision->pull_in = cosine_interpolate(0.0f, collision->pull_in, f / IntToFloat(scale_ticks(2000)));
    goto move;
slow:
    retraction_timer_or_below_hold_threshold = collision->pull_in_frames;
    if (scale_ticks(2000) < retraction_timer_or_below_hold_threshold) {
        FastDecTimer((u8 *)&collision->pull_in_frames);
    } else {
        collision->pull_in_frames = scale_ticks(2000);
    }
move:
    vec_scale_to_length(&orbit_state->offset, &orbit_state->offset, orbit_state->distance - collision->pull_in);
    FastVecAdd(&moby_offset_or_camera_endpoint, &orbit_state->offset, &x->target.origin);
    if (D_0013F450_x.i2084 == 127) {
        goto clear;
    }
    if (D_0015EE84_x == 13 && D_0013F450_x.i2084 == 123) {
        goto clear;
    }
    if (!CAST_func_L00_001EFFF0(&x->target.origin, &moby_offset_or_camera_endpoint, camera_collision_mask,
                                D_0013F450_x.p2080, 0)) {
        goto clear;
    }
    if (CAST_func_L00_002E5740(D_L00_00173F60_x.v20)) {
        goto clear;
    }
    if (D_L00_00173F60_x.p18 != 0 && is_crate_moby(D_L00_00173F60_x.p18)) {
        CAST_func_001F9BF0(&v20, (u8 *)D_L00_00173F60_x.p18 + 0x10, D_L00_00166EC0_x);
        v20.i[2] = 0;
        vec_scale_to_length(&v20, &v20, 1.0f);
        v20.f[3] = 5627.9248046875f;
        InitDirectionalHitQuery_v(&hit_descriptor, D_0013F450_x.p2080, 0x800000, &v20, 20.0f);
        hit_descriptor.b18 = 3;
        hit_descriptor.b19 = 3;
        hit_descriptor.h1A = *(u16 *)(D_0013F450_x.p2080 + 0xA6);
        record_moby_hit(D_L00_00173F60_x.p18, &hit_descriptor);
    }
    collision->blocked_frames++;
    if (collision->blocked_frames >= scale_ticks(30)) {
        init_camera_system();
    }
    goto fin;
clear:
    collision->blocked_frames = 0;
fin:
    if (cnt > 0) {
        u8 **op = follow_cam_hidden_collision_mobies;
        s32 k = cnt;
        do {
            restored_moby = (Moby *)*op++;
            restored_moby->collision = restored_moby->pclass->collision;
        } while (--k != 0);
    }
}
/* A step of the follow camera that retail left empty.
   Adapted from Lombyte's project (GPL-3.0), FUN_L00_002e8378; the volatile buffer is what keeps the frame. */
void run_follow_camera_noop(int a) {
    char buf[80];
}
extern Camera *g_current_follow_cam_r3 __asm__("D_L00_00166F00");
/* Takes the follow camera away from volume camera id. Returns 1 if it had it, 0 if not, and -1 when the follow
   camera is not the current one.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/vendor/002df730.c, FUN_L00_002e8388. */
s32 clear_follow_camera_volume_if_current(s32 id) {
    Camera *t = g_current_follow_cam_r3;
    if (t->id != CAMERA_ID_BEHIND_HERO) {
        return -1;
    }
    if (((FollowCameraState *)t->state_buf)->control.volume == id) {
        ((FollowCameraState *)t->state_buf)->control.volume = 0;
        return 1;
    }
    return 0;
}
INCLUDE_ASM("asm/overlays", func_L00_002E9854);
extern u32 camera_descriptors MACRO_ADDR;
/* The priority of volume camera cam. */
#define VOLUME_PRIORITY(table, cam) (((CameraDef *)(table))[((Camera *)(cam))->def_index].info->priority)

/* Gives volume camera arg1 the follow camera. Returns 1 when it has it now: it was free, already its own, or held by
   one with a lower priority. Returns 0 when refused, and -1 when the follow camera is not the current one. */
int try_select_follow_camera_volume(int arg1) {
    Camera *a = (Camera *)g_current_follow_cam;
    FollowCameraState *cur;
    u8 x;
    u8 y;
    u32 tab;
    if (a->id != CAMERA_ID_BEHIND_HERO) {
        return -1;
    }
    cur = (FollowCameraState *)a->state_buf;
    if (cur->control.volume == 0) {
        cur->control.volume = arg1;
        return 1;
    }
    if (cur->control.volume == arg1) {
        return 1;
    }
    tab = (u32)camera_descriptors;
    x = VOLUME_PRIORITY(tab, cur->control.volume);
    y = VOLUME_PRIORITY(tab, arg1);
    if (x < y) {
        cur->control.volume = arg1;
        return 1;
    }
    return 0;
}
INCLUDE_ASM("asm/overlays", func_L00_002E988C);
INCLUDE_ASM("asm/overlays", func_L00_002E98A8);
INCLUDE_ASM("asm/overlays", func_L00_002E98B8);
/* Asks for distance x this frame, eased with stiffness y. With flag it is also the distance to rest at.
   Does nothing while another camera is the current one, as all these setters. */
void follow_camera_set_distance(float x, float y, int flag) {
    char *p = g_current_follow_cam;
    if (((Camera *)p)->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraOrbit *q = &((FollowCameraState *)((Camera *)p)->state_buf)->orbit;
        q->distance_set = 1;
        q->distance_stiffness = y;
        q->distance_goal = x;
        if (flag != 0) {
            q->rest_distance = x;
        }
    }
}
/* Sets how far the camera pulls back this frame when the hero runs toward it. */
void set_follow_camera_float_22c(float value) {
    char *moby = g_current_follow_cam;
    if (((Camera *)moby)->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraState *data = (FollowCameraState *)((Camera *)moby)->state_buf;
        data->control.pull_back_goal = value;
    }
}
/* Asks for height x of the orbit's centre this frame, eased with stiffness y. */
void follow_camera_set_height(float x, float y) {
    char *p = g_current_follow_cam;
    if (((Camera *)p)->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraOrbit *q = &((FollowCameraState *)((Camera *)p)->state_buf)->orbit;
        q->height_set = 1;
        q->height_goal = x;
        q->height_stiffness = y;
    }
}
extern char *follow_cam_defaults_ptr;

/* Asks for height a of the point looked at this frame, or a above the default with add, eased with stiffness b.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay/vendor/002df730.c, FUN_L00_002e84f0. */
void follow_camera_set_offset_scale(int add, float a, float b) {
    char *p = g_current_follow_cam;
    if (((Camera *)p)->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraTarget *q = &((FollowCameraState *)((Camera *)p)->state_buf)->target;
        q->look_height_set = 1;
        q->look_height_stiffness = b;
        if (add) {
            q->look_height_goal = ((FollowCameraState *)follow_cam_defaults_ptr)->target.look_height + a;
        } else {
            q->look_height_goal = a;
        }
    }
}
/* From Lombyte's project (GPL-3.0), FUN_L00_002e8534 (PR #66), adapted to PAL. */
void cam_set_eye_offset_tail(void *u, char *p, float a) {
    /* KEPT: swc1, jr, nop: probably a volatile field of a record not known yet. */
    *(volatile float *)(p + 0xB4) = a;
}
/* Sets the pitch the view goes to this frame while the player does not touch the stick. */
void set_follow_camera_angle_1cc(float value) {
    char *moby = g_current_follow_cam;
    if (((Camera *)moby)->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraState *data = (FollowCameraState *)((Camera *)moby)->state_buf;
        data->turn.auto_pitch = value;
    }
}
/* 0 turns off following last frame's position (follow_camera_auto_turn) for this frame. */
void set_follow_camera_orbit_clamp_mode(int value) {
    char *moby = g_current_follow_cam;
    if (((Camera *)moby)->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraState *data = (FollowCameraState *)((Camera *)moby)->state_buf;
        data->keep_orbit = value;
    }
}
/* Sets the spring that follows the hero sideways for this frame: stiffness a and damping b, where 0 keeps the old
   one. */
void follow_camera_set_lateral_spring(float a, float b) {
    char *p = g_current_follow_cam;
    if (((Camera *)p)->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraTarget *q = &((FollowCameraState *)((Camera *)p)->state_buf)->target;
        if (a != 0.0f)
            q->side_stiffness = a;
        if (b != 0.0f)
            q->side_damping = b;
    }
}
/* Keeps the camera from pulling back this frame. */
void set_follow_camera_flag_226(void) {
    char *p = g_current_follow_cam;
    if (((Camera *)p)->id == CAMERA_ID_BEHIND_HERO) {
        ((FollowCameraState *)((Camera *)p)->state_buf)->control.no_pull_back = 1;
    }
}
/* Lets the point looked at slide behind the hero this frame (assumed: see FollowCameraTarget.slide_frames). */
void follow_camera_start_slide(void) {
    char *p = g_current_follow_cam;
    if (((Camera *)p)->id == CAMERA_ID_BEHIND_HERO) {
        ((FollowCameraState *)((Camera *)p)->state_buf)->target.sliding = 1;
    }
}
/* Takes the camera away from the stick for this frame. */
void set_follow_camera_blend_output_flags(void) {
    char *p = g_current_follow_cam;
    if (((Camera *)p)->id == CAMERA_ID_BEHIND_HERO) {
        FollowCameraTurn *q = &((FollowCameraState *)((Camera *)p)->state_buf)->turn;
        q->flags |= FOLLOW_CAMERA_LOCK_YAW | FOLLOW_CAMERA_LOCK_PITCH;
    }
}

/* Turns the camera toward behind direction a1, as if the player used the stick: slower the closer it is. Returns the
   angle left. It does nothing when that is more than lim, unless lim is 0. */
float update_follow_camera_angle_blend_from_direction(char *a0, float *a1, float lim) {
    float b0[4];
    float b1[4];
    float b2[4];
    float b3[4];
    char *base = camera_view;
    char *axis = base + 0x20;
    FollowCameraState *d = (FollowCameraState *)((Camera *)a0)->state_buf;
    FollowCameraTurn *q = &d->turn;
    FollowCameraOrbit *p = &d->orbit;
    float dot;
    float len;
    float ang;
    float sign;
    float r = 0.0f;
    float z2;
    float t;

    FastVecScale(b0, axis, FastVecDot(a1, axis));
    FastVecSub(b1, a1, b0);
    FastVecScale(b0, axis, FastVecDot(&p->offset, axis));
    FastVecSub(b2, &p->offset.f[0], b0);
    dot = FastVecDot(b1, b2);
    len = FastVecLength(b1);
    if (len == r) {
        return r;
    }
    z2 = 0.0f;
    len = len * FastVecLength(b2);
    if (len == r) {
        return r;
    }
    ang = DEG(90) - FastArcSin(dot / len);
    sign = -1.0f;
    FastVecCross(b3, b1, axis);
    if (FastVecDot(b3, b2) >= 0.0f) {
        sign = 1.0f;
    }
    r = FastSubRots(DEG(180), ang);
    if (lim != z2 && lim < absolute_float(r)) {
        return r;
    }
    t = r / DEG(90);
    if (t > 1.0f) {
        t = 1.0f;
    }
    q->auto_yaw = cubic_hermite_scalar(-1.0f, 0.0f, 1.0f, 0.0f, t) * sign;
    return r;
}
extern float update_follow_camera_angle_blend_from_direction(char *, float *, float);

/* Asks the camera to look along direction a this frame: x is the turn speed, y the limit of the angle (0 for none). */
void set_follow_camera_angle_blend_from_direction(void *a, float x, float y) {
    char *p = g_current_follow_cam;
    if (((Camera *)p)->id == CAMERA_ID_BEHIND_HERO) {
        if (x != 0.0f) {
            ((FollowCameraState *)((Camera *)p)->state_buf)->turn.yaw_speed = x;
            update_follow_camera_angle_blend_from_direction(p, a, y);
        }
    }
}

/* The same, to look toward point a. */
void set_follow_camera_angle_blend_from_position(int a, float x, float y) {
    char *p = g_current_follow_cam;
    if (((Camera *)p)->id == CAMERA_ID_BEHIND_HERO) {
        ((FollowCameraState *)((Camera *)p)->state_buf)->turn.yaw_speed = x;
        update_follow_camera_angle_blend_from_position(p, a, y);
    }
}
extern s32 g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;
extern float g_controller_state_analog_r[] __asm__("D_0013CB40");
extern int opt_cam_invert MACRO_ADDR;
extern int invert52 MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern f32 D_L00_0015F044_2E9E60 SDATA(D_L00_0015F044);
extern s32 camera_turn_frames SDATA(D_L00_00161E5C);
extern s32 camera_turn_counted SDATA(D_L00_00161E60);
extern MoveUsage usage_stats_r[] __asm__("D_00141948");

void func_L00_002E9E60_r(char *o, float *a, float *b) __asm__("func_L00_002E9E60");

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/vendor/002e89b0.c, FUN_L00_002e89b0. */
/* Reads the stick: a is the yaw and b the pitch, -1 to 1. What the scripts asked for counts when the stick is at rest.
   It also counts, up to three times, that the player turned the camera for a second, for the help messages. */
void func_L00_002E9E60_r(char *o, float *a, float *b) {
    FollowCameraTurn *s = &((FollowCameraState *)((Camera *)o)->state_buf)->turn;
    MoveUsage *g;

    if (s->flags & FOLLOW_CAMERA_LOCK_YAW) {
        *a = 0.0f;
    } else {
        *a = g_controller_state_analog_r[0];
        if (opt_cam_invert == 0) {
            *a = -*a;
        }
    }
    if (*a == 0.0f) {
        camera_turn_frames = 0;
        camera_turn_counted = 0;
        if (s->auto_yaw != 0.0f) {
            *a = s->auto_yaw;
        }
    } else {
        s->yaw_speed = D_L00_0015F044_2E9E60;
        g = usage_stats_r;
        if (g[USAGE_TURN_CAMERA].count < 3) {
            camera_turn_frames++;
            if (camera_turn_counted == 0 && scale_ticks(60) < camera_turn_frames) {
                /* KEPT: COUNT_USE written out; the flag is set between its second and third step. */
                if (g[USAGE_TURN_CAMERA].count <= 0xFFFE) {
                    g[USAGE_TURN_CAMERA].count++;
                }
                if (scale_ticks(gameplay_event_frame_count) / 600 > g[USAGE_TURN_CAMERA].last_time) {
                    g[USAGE_TURN_CAMERA].last_time = scale_ticks(gameplay_event_frame_count) / 600;
                }
                camera_turn_counted = 1;
                g[USAGE_TURN_CAMERA].level_mask =
                    g[USAGE_TURN_CAMERA].level_mask | (1 << g_current_level_index_r) | 0x80000000;
            }
        }
    }
    if (s->flags & FOLLOW_CAMERA_LOCK_PITCH) {
        *b = 0.0f;
        *b = s->auto_pitch / DEG(40);
    } else {
        float t = g_controller_state_analog_r[1];
        *b = -t;
        if (invert52 == 0) {
            *b = t;
        }
        if (*b == 0.0f) {
            *b = s->auto_pitch / DEG(40);
        }
    }
}

extern float follow_cam_turn_stiffness SDATA(follow_cam_turn_stiffness);
extern float follow_cam_turn_damping SDATA(follow_cam_turn_damping);
extern float follow_camera_pitch_input_return_step_limit SDATA(follow_camera_pitch_input_return_step_limit);
extern float follow_camera_pitch_input_tracking_step_limit SDATA(follow_camera_pitch_input_tracking_step_limit);
extern float follow_camera_pitch_angle_step_limit SDATA(follow_camera_pitch_angle_step_limit);

/* Turns the orbit by the stick: yaw a, and pitch b after a dead zone of 0.3. Full pitch is 40 degrees.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_vendor_002df730.c, FUN_L00_002e8bb8. */
void follow_camera_turn_and_pitch(int mi, float a, float b) {
    Camera *cam = (Camera *)mi;
    FollowCameraState *camera_data = (FollowCameraState *)cam->state_buf;
    FollowCameraOrbit *orbit = &camera_data->orbit;
    FollowCameraTurn *turn = &camera_data->turn;
    CameraFollow *base = (CameraFollow *)camera_view;
    float axis[4];
    float zero, sel, e, abs_ang, lim;
    char *p;

    camera_data->turn.yaw = Cam_InterpValues_v(&camera_data->turn.yaw_vel, camera_data->turn.yaw, a,
                                               follow_cam_turn_stiffness, follow_cam_turn_damping, 0.0f);
    orbit->yaw_step = turn->yaw_speed * camera_data->turn.yaw;
    if (b < -0.3f) {
        b = (b + 0.3f) * 1.4285715f;
    } else if (0.3f < b) {
        b = (b - 0.3f) * 1.4285715f;
    } else {
        b = 0.0f;
    }
    zero = 0.0f;
    if (b == zero) {
        sel = follow_camera_pitch_input_return_step_limit;
    } else if (!(absolute_float(b) < absolute_float(turn->pitch))) {
        sel = follow_camera_pitch_input_tracking_step_limit;
    } else if (zero < b && zero < turn->pitch) {
        sel = follow_camera_pitch_input_return_step_limit;
    } else if (b < zero && turn->pitch < zero) {
        sel = follow_camera_pitch_input_return_step_limit;
    } else {
        sel = follow_camera_pitch_input_tracking_step_limit;
    }
    turn->pitch =
        Cam_InterpValues_v(&turn->pitch_vel, turn->pitch, b, follow_cam_turn_stiffness, follow_cam_turn_damping, sel);
    lim = turn->pitch * DEG(40);
    if (a == 0.0f) {
        rotate_vector_around_axis(orbit->offset.f, orbit->offset.f, &base->up, turn->carry_yaw);
        p = (char *)&base->up;
    } else {
        p = (char *)&base->up;
        rotate_vector_around_axis(orbit->offset.f, orbit->offset.f, p, orbit->yaw_step);
    }
    b = FastVecDot(orbit->offset.f, p);
    e = FastVecLength(orbit->offset.f);
    FastVecCross(axis, p, orbit->offset.f);
    vec_scale_to_length(axis, axis, 1.0f);
    b = fast_atan2(e, b);
    abs_ang = absolute_float(b);
    if (abs_ang < absolute_float(lim) && sel == follow_camera_pitch_input_return_step_limit) {
        turn->pitch = b / DEG(40);
    }
    if (b < lim) {
        if (lim < FastAddRots(b, follow_camera_pitch_angle_step_limit)) {
            orbit->pitch_step = FastSubRots(lim, b);
        } else {
            orbit->pitch_step = follow_camera_pitch_angle_step_limit;
        }
    } else if (lim < b) {
        if (((FollowCameraState *)cam->state_buf)->collision.surface < 0) {
            *(s32 *)&orbit->pitch_step = 0;
        } else {
            if (FastAddRots(b, -follow_camera_pitch_angle_step_limit) < lim) {
                orbit->pitch_step = FastSubRots(lim, b);
            } else {
                orbit->pitch_step = -follow_camera_pitch_angle_step_limit;
            }
        }
    } else {
        *(s32 *)&orbit->pitch_step = 0;
    }
    if (lim < 0.0f) {
        ((FollowCameraState *)cam->state_buf)->view.pitch_down = 1;
    }
    rotate_vector_around_axis(orbit->offset.f, orbit->offset.f, axis, orbit->pitch_step);
}
extern void lerp_vector_v(float, void *, void *, void *) __asm__("func_001F9C08");

/* Lets the hero's movement turn the camera: the offset goes part of the way to the one from last frame's camera, so it
   trails behind. Its length stays between that of last frame and the orbit's distance. */
void follow_camera_auto_turn(int m) {
    FollowCameraState *p = (FollowCameraState *)((Camera *)m)->state_buf;
    FollowCameraCollision *r = &p->collision;
    FollowCameraOrbit *q = &p->orbit;
    if (p->keep_orbit > 0) {
        float v[4];
        float f;
        float lim;
        FastVecSub(v, &p->eye.f[0], &p->target.origin.f[0]);
        lerp_vector_v(follow_cam_turn_blend_weight, &q->offset, &q->offset, v);
        f = FastVecLength(&q->offset);
        lim = q->distance;
        if (lim < f) {
            f = lim;
            vec_scale_to_length(&q->offset, &q->offset, f);
            r->pull_in = q->distance - f;
        } else {
            float t = lim - r->pull_in;
            if (f < t) {
                f = t;
                vec_scale_to_length(&q->offset, &q->offset, f);
            }
            r->pull_in = q->distance - f;
        }
    }
}
extern char hero_globals_base[] NOT_SDA;
extern char camera_view_up_axis[] NOT_SDA;

/* Builds the view of follow camera a_: forward from the camera to the point looked at, with springs on both heights,
   then right and up from that. In a fatal fall it just looks at the hero. A running blend eases from the older view. */
void follow_camera_build_view(int a_) {
    u8 *p = (u8 *)a_;
    FollowCameraTarget *q40;
    FollowCameraState *q, *q2;
    FollowCameraView *q20;
    FollowCameraOrbit *q130;
    u8 *tb, *base, *p10, *p20, *w, *up;
    float r0, g2, g3, e2, h2;
    float g, r, d, e, t, x, h;
    float v0[4], v1[4], v2[4], v3[4], v4[4];

    base = camera_view;
    q = (FollowCameraState *)((Camera *)p)->state_buf;
    q40 = &q->target;
    q20 = &q->view;
    if (q40->mode == 11) {
        FastVecSub((float *)p, (float *)hero_pos, &((Camera *)p)->pos.x);
        p10 = (u8 *)&((Camera *)p)->basis[1];
        vec_scale_to_length(p, p, 1.0f);
        p20 = (u8 *)&((Camera *)p)->basis[2];
        FastDecTimer(&q20->blend_frames);
        up = camera_view_up_axis;
    } else {
        up = camera_view_up_axis;
        tb = base + 0x20;
        g = FastVecDot(&q->target.look, tb);
        FastVecScale(v0, tb, g);
        FastVecSub(v1, &q->target.look.f[0], v0);
        q2 = (FollowCameraState *)((Camera *)p)->state_buf;
        q130 = &q2->orbit;
        g = FastVecDot(&((Camera *)p)->pos, tb);
        FastVecScale(v0, tb, g);
        FastVecSub(v2, &((Camera *)p)->pos.x, v0);
        FastVecSub(v3, v1, v2);
        r0 = FastVecLength(v3);
        if (0.05f <= r0) {
            FastVecScale(p, v3, 1.0f / r0);
        }
        w = (u8 *)&((Camera *)p)->basis[1];
        FastVecCross(w, p, up);
        vec_scale_to_length(w, w, 1.0f);
        p10 = w;
        q20->height = Cam_InterpValues_v(&q->view.height_vel, q20->height, q130->height, 0.004f, 0.2f, 0.0f);
        p20 = (u8 *)&((Camera *)p)->basis[2];
        g2 = Cam_InterpValues_v(&q->view.look_height_vel, q20->look_height, q40->look_height, 0.004f, 0.2f, 0.0f);
        d = q20->height - g2;
        q20->look_height = g2;
        FastVecScale(v0, up, -FastVecDot(&q2->orbit.eased_offset, up));
        FastVecSub(v0, v0, v3);
        w = (u8 *)v4;
        FastVecSub((float *)w, &((Camera *)p)->pos.x, v0);
        FastVecScale(v0, up, -d);
        FastVecSub((float *)w, (float *)w, v0);
        FastVecSub(v3, (float *)w, &((Camera *)p)->pos.x);
        r = FastVecLength(v3);
        if (r != 0.0f) {
            e = DEG(90) - FastArcSin(FastVecDot(p, v3) / r);
            FastVecCross(p20, p10, p);
            if (FastVecDot(p20, v3) < 0.0f) {
                e = -e;
            }
            g3 = FastVecDot(&q130->offset, up);
            x = fast_atan2(FastVecLength(&q130->offset), g3) / DEG(40);
            t = 0.0f;
            if (x < -0.1f) {
                x = -x;
                if (0.5f < x) {
                    x = 1.0f - x;
                }
                x = x + x;
                t = x * DEG(15) + t;
            }
            /* Never steeper than 70 degrees. */
            h = rope_spring_turn(&q20->tilt_vel, q20->tilt, t, 0.005f, 0.2f, 0.0f);
            q20->tilt = h;
            e = FastSubRots(e, h);
            if (DEG(70) < e) {
                e = DEG(70);
            } else if (e < -DEG(70)) {
                e = -DEG(70);
            }
            rotate_vector_around_axis(p, p, p10, e);
            vec_scale_to_length(p, p, 1.0f);
        }
    }
    if (q20->blend_frames != 0) {
        FastDecTimer(&q20->blend_frames);
        e2 = IntToFloat(q20->blend_frames);
        h2 = e2 / IntToFloat(scale_ticks(follow_cam_view_blend_time));
        lerp_vector_v(h2, p, p, ((Camera *)p)->type_data);
        vec_scale_to_length(p, p, 1.0f);
    }
    FastVecCross(p10, p, up);
    vec_scale_to_length(p10, p10, 1.0f);
    FastVecCross(p20, p10, p);
}

extern void follow_camera_set_distance(float, float, int);
extern float orbit_distance_default_stiffness_gp SDATA(orbit_distance_default_stiffness_gp);
extern float orbit_distance_default_damping_gp SDATA(orbit_distance_default_damping_gp);
extern float orbit_distance_pull_back_stiffness_gp SDATA(orbit_distance_pull_back_stiffness_gp);
extern float orbit_distance_pull_back_damping_gp SDATA(orbit_distance_pull_back_damping_gp);
/* Pulls the camera back while the hero runs toward it, so that the player sees what is ahead. x and y get the stiffness
   and damping for the distance. */
void follow_camera_pull_back(char *camera_object, float *x, float *y) {
    CameraFollow *g = (CameraFollow *)camera_view;
    FollowCameraState *camera_state = (FollowCameraState *)((Camera *)camera_object)->state_buf;
    FollowCameraControl *control = &camera_state->control;
    FollowCameraOrbit *orbit = &camera_state->orbit;
    float k;
    float pull_back_target;
    float reference_distance;
    float current_distance;
    float interpolated_pull_back_value;

    if (control->no_pull_back == 0 &&
        ((control->pull_back_frames != 0 && g->side_dist == 0.0f &&
          FastVecDot(&(*(struct Moby **)g_hero_moby)->rot_row0, camera_object) <= -0.3f) ||
         (absolute_float(g->side_dist) > 0.0001f && FastVecDot(&g->hero_delta_side, camera_object) <= -0.3f))) {
        control->pull_back_frames = scale_ticks(120);
        k = g->side_dist * 14.2857f;
        if (k > 1.0f)
            k = 1.0f;
        pull_back_target = (hero_vehicle_mode == 1) ? 4.0f : control->pull_back_goal;
        reference_distance = orbit->rest_distance;
        current_distance = control->pull_back;
        interpolated_pull_back_value = reference_distance + (pull_back_target - reference_distance) * k;
        if (current_distance < interpolated_pull_back_value)
            control->pull_back = interpolated_pull_back_value;
        follow_camera_set_distance(control->pull_back, 0.003f, 0);
        *x = orbit_distance_default_stiffness_gp +
             (orbit_distance_pull_back_stiffness_gp - orbit_distance_default_stiffness_gp) * k;
        *y = orbit_distance_default_damping_gp +
             (orbit_distance_pull_back_damping_gp - orbit_distance_default_damping_gp) * k;
    } else {
        if (control->pull_back_frames != 0) {
            control->pull_back_frames = 0;
            control->pull_back = orbit->rest_distance;
        }
        *x = orbit_distance_default_stiffness_gp;
        *y = orbit_distance_default_damping_gp;
    }
}
extern float orbit_pitch_spring_stiffness_gp SDATA(orbit_pitch_spring_stiffness_gp);
extern float orbit_pitch_spring_damping_gp SDATA(orbit_pitch_spring_damping_gp);
extern float orbit_yaw_spring_stiffness_gp SDATA(orbit_yaw_spring_stiffness_gp);
extern float orbit_yaw_spring_damping_gp SDATA(orbit_yaw_spring_damping_gp);
extern void follow_camera_pull_back(char *, float *, float *);

/* Places the camera: eases the offset's yaw, pitch and length on their own springs, and adds it to the orbit's
   centre. */
void follow_camera_orbit(int arg) {
    char *m = (char *)arg;
    FollowCameraState *d = (FollowCameraState *)((Camera *)m)->state_buf;
    float t0[4];
    float t1[4];
    float t2[4];
    float t3[4];
    float t4[4];
    float t5[4];
    float t6[4];
    float t7[4];
    float t8[4];
    float tb[4];
    float x, bc, e, e1, y, h, r, i, s, len;
    char *base = camera_view;
    char *up = base + 0x20;
    char *base2;
    char *fw;
    FollowCameraOrbit *p130 = &d->orbit;
    Vec4 *p140 = &d->orbit.eased_offset;
    FollowCameraCollision *p1d0 = &d->collision;
    FastVecAdd(&d->eye, &d->target.origin, &p130->offset);
    x = p130->distance;
    x -= p1d0->pull_in;
    bc = FastVecLength(p140);
    follow_camera_pull_back(m, &tb[0], &tb[1]);
    bc = Cam_InterpValues_v(&d->orbit.dist_vel, bc, x, tb[0], tb[1], 0.0f);
    e1 = FastVecDot(&p130->offset, up);
    y = FastArcSin(e1 / x);
    h = FastVecDot(p140, up);
    r = FastArcSin(h / bc);
    i = rope_spring_turn(&d->orbit.pitch_vel, r, y, orbit_pitch_spring_stiffness_gp, orbit_pitch_spring_damping_gp,
                         0.0f);
    FastVecScale(t0, up, e1);
    FastVecSub(t1, (char *)&p130->offset, t0);
    FastVecScale(t2, up, h);
    FastVecSub(t3, p140, t2);
    e = FastVecDot(t1, t3);
    x = FastVecLength(t1);
    x = x * FastVecLength(t3);
    r = DEG(90) - FastArcSin(e / x);
    x = rope_spring_turn(&d->orbit.yaw_vel, 0.0f, r, orbit_yaw_spring_stiffness_gp, orbit_yaw_spring_damping_gp, 0.0f);
    FastVecCross(t4, t3, up);
    s = (FastVecDot(t4, t1) >= 0.0f) ? 1.0f : -1.0f;
    base2 = camera_view;
    fw = base2 + 0x30;
    rotate_vector_around_axis(t5, t3, up, x * s);
    FastVecCross(t4, up, t5);
    rotate_vector_around_axis(t5, t5, t4, i);
    vec_scale_to_length(p140, t5, bc);
    FastVecScale(t6, up, p130->height);
    FastVecAdd(t7, t6, &d->target.eased);
    /* Stay 15 degrees away from looking straight down. */
    e = FastVecDot(p140, fw);
    len = FastVecLength(p140);
    if (len != 0.0f) {
        x = DEG(90) - FastArcSin(e / len);
        if (absolute_float(x) < DEG(15)) {
            FastVecCross(t8, p140, fw);
            rotate_vector_around_axis(p140, p140, t8, FastSubRots(DEG(15), absolute_float(x)));
            p130->dist_vel = 0.0f;
            p130->yaw_vel = 0.0f;
            p130->pitch_vel = 0.0f;
        }
    }
    FastVecAdd(&((Camera *)m)->pos, t7, &p130->eased_offset);
}
extern void Profile_Mark_v(void *, float) __asm__("func_001E9768");
extern char *camera_collision_grid MACRO_ADDR;

/* Visits every record of type 5 in the 64 by 64 camera grid. What it calls is empty, so this is left over debug code
   (assumed). */
void run_type5_grid_record_noop_callbacks(int a) {
    int i, j, k;
    for (i = 0; i < 64; i++) {
        for (j = 0; j < 64; j++) {
            int idx = i * 0x40 + j;
            char *tbl = camera_collision_grid;
            char *e = *(char **)(idx * 4 + tbl);
            if (e == 0)
                continue;
            e += (int)tbl;
            for (k = 0; k < *(int *)e; k++) {
                char *it = e + 0x10 + k * 48;
                if (*(int *)(it + 0x10) == 5) {
                    char *b = (char *)level_spheres + (*(int *)(it + 0x14) << 7);
                    Profile_Mark_v(b + 0x30, FastVecLength(b));
                }
            }
        }
    }
}
extern void run_type5_grid_record_noop_callbacks(int);
extern void follow_camera_auto_turn(int);

extern void follow_camera_turn_and_pitch(int, float, float);
extern void follow_camera_avoid_mobies(int);
extern void follow_camera_orbit(int);
extern void run_follow_camera_noop(int);
extern void follow_camera_build_view(int);
/* Builds follow camera A for this frame: run_type5_grid_record_noop_callbacks, clamp the orbit distance, read the
   stick, steer the heading,
   follow_camera_avoid_mobies, aim at the target, debug dump, then follow_camera_build_view's final placement. */
void update_follow_camera_pose(int a) {
    float v[2];
    run_type5_grid_record_noop_callbacks(a);
    follow_camera_auto_turn(a);
    follow_camera_read_stick(a, &v[0], &v[1]);
    follow_camera_turn_and_pitch(a, v[0], v[1]);
    follow_camera_avoid_mobies(a);
    follow_camera_orbit(a);
    run_follow_camera_noop(a);
    follow_camera_build_view(a);
}
