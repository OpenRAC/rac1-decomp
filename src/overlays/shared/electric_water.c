/*
 * What Quartu has, and what other levels share with it: the electric water with its bolts (Quartu and the fleet), the
 * shots of the Sentrybot, the rings under water (Quartu and the fleet), sheets of water with ripples, the Codebot of
 * the fleet, and the pad on which Clank becomes a giant (Quartu and Veldin, level 18).
 * Starts at 0x002D7C00.
 */
#include "common.h"
#include "enums/game_mode.h"
#include "enums/special_item.h"
#include "enums/text_id.h"
#include "structs/checkpoint.h"
#include "structs/cuboid.h"
#include "structs/gs_packet.h"
#include "structs/hit_message.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "structs/pad.h"
#include "structs/point_light.h"
#include "structs/voice.h"
#include "structs/world_quad.h"
#include "structs/electric_bolt.h"
#include "overlays/shared/draw_lists.h"
#include "overlays/shared/electric_water.h"
#include "overlays/shared/hero_update_bone_attachment.h"
#include "overlays/shared/point_lights_and_glows.h"
#include "asm_functions/shared_levels.h"
#include "data/level_15.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/hero_animation_slots.h"
#include "game/math/fastfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "game/system/memcard.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/shared/walloper_and_beam_effects.h"
#include "overlays/shared/trespasser_pad_and_background_ships.h"
#include "overlays/shared/homing_missile_and_water_sheet.h"
#include "overlays/shared/projectile_expiry_particles.h"
#include "overlays/shared/sentrybot.h"
#include "overlays/l15_quartu/gates_helicopters_ultramechs.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/frame_counts.h"
#include "enums/hero_state.h"
#include "game/render/draw.h"

typedef unsigned int Quad128 __attribute__((mode(TI), aligned(16)));

extern Hero g_hero;
extern char hero_pos[];
extern char gSpecialItems[];
extern int level_moby_killed[];
extern char saved_mission_state[];
extern unsigned char voice_pool[]; /* SoundVoices */
extern Moby *quartu_mobys MACRO_ADDR;
extern char *quartu_cuboids MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern float electric_water_on_duration_seconds SDATA(electric_water_on_duration_seconds);
extern float electric_water_off_duration_seconds SDATA(electric_water_off_duration_seconds);
extern float electric_water_no_bolts_gp SDATA(electric_water_no_bolts_gp); /* not 0: the wires have no bolts */
extern unsigned char quartu_current_level_state_moby_flags[]; /* CheckpointState.mobys.killed */
extern unsigned char quartu_checkpoint_level_state_killed[];
extern int quartu_session_moby_killed[];
extern PointLight quartu_point_lights[];
extern unsigned char quartu_fog_color_red[] MACRO_ADDR;
extern unsigned char quartu_fog_color_green[] MACRO_ADDR;
extern unsigned char quartu_fog_color_blue[] MACRO_ADDR;
extern float quartu_fog_near_distance MACRO_ADDR;
extern float quartu_fog_far_distance MACRO_ADDR;
extern float quartu_fog_near_intensity MACRO_ADDR;
extern float quartu_fog_far_intensity MACRO_ADDR;

extern int truncate_float_to_s32(float);
extern void reset_electric_water_switch(Moby *);
extern void start_water_bolt(Moby *);
extern void update_water_bolt(Moby *);
extern void draw_electric_water_countdown(Moby *);
#define add_late_draw_callback_v AddDrawCallback_void /* see draw_lists.h */

/* Electric water. The hero turns it off for some time at its switches. */
typedef struct ElectricWaterVars {
    s32 switches[4]; /* 0x00 moby numbers, -1 none */
    s16 on_timer; /* 0x10 frames that it stays on */
    s16 off_timer; /* 0x12 and off */
    s32 hum; /* 0x14 voice, -1 none */
    f32 off_seconds; /* 0x18 how long a switch turns it off */
    s32 shock_count; /* 0x1C frames that the hero got a shock this time */
    s32 water[12]; /* 0x20 cuboids */
    f32 saved_fog[4]; /* 0x50 near, far and how thick it is there */
    s32 swim_water
        [4]; /* 0x60 cuboids: while the hero is in one, the surface of the water is at the height of its middle */
    s32 exit; /* 0x70 cuboid: it goes on again at once when the hero lands here */
    s32 lamps[3]; /* 0x74 moby numbers, -1 none */
    s32 crackle; /* 0x80 voice, -1 none */
    Moby *sound_moby; /* 0x84 the sounds come from here */
    u8 saved_fog_color[4]; /* 0x88 */
    s32 switch_is_free; /* 0x8C the hero left the button, so it works again */
    s32 wires[24]; /* 0x90 three of up to eight cuboids each: bolts go from one to the next; -1 ends one */
    Vec4 bolt_start; /* 0xF0 */
    Vec4 bolt_end; /* 0x100 */
    Vec4 bolt_target; /* 0x110 */
    s32 light; /* 0x120 number in quartu_point_lights, -1 none */
    s32 area; /* 0x124 cuboid: it stands still while the hero is not in here */
    s32 exit2; /* 0x128 as `exit`, also in the air */
} ElectricWaterVars;

/* Moby.state of electric water */
enum ElectricWaterState {
    ELECTRIC_WATER_STARTS = 0,
    ELECTRIC_WATER_ON = 1,
    ELECTRIC_WATER_OFF = 2, /* for a moment, by itself */
    ELECTRIC_WATER_SWITCHED_OFF = 3
};

/* Moby.state of a floor button */
enum FloorButtonState { BUTTON_IS_UP = 1, BUTTON_IS_PRESSED = 2 };

#define WATER_SOUND_CLASS 655 /* the moby class whose sounds it uses */
#define WATER_SOUND_HUM 0
#define WATER_SOUND_CRACKLE 1
#define WATER_SOUND_SWITCH 2

/* KEPT: two ways to the same moby or cuboid. */
#define QUARTU_MOBY(number) ((Moby *)(((number) << 8) + (int)(unsigned char *)quartu_mobys))
#define QUARTU_MOBY_2(number) ((Moby *)((unsigned char *)quartu_mobys + ((number) << 8)))
#define QUARTU_CUBOID(number) ((LevelCuboid *)(((number) << 7) + (int)quartu_cuboids))
#define QUARTU_CUBOID_2(number) ((LevelCuboid *)(quartu_cuboids + ((number) << 7)))

/* Stops a voice if it still plays a sound of this moby. */
#define STOP_VOICE_OF(moby, voice)                                        \
    if ((voice) != -1) {                                                  \
        VoicePoolRow *row = (VoicePoolRow *)(voice_pool + (voice) * 112); \
        if (row->owner == (moby) && row->state != 0) {                    \
            Sound_StopSlot(voice);                                        \
        }                                                                 \
    }
#define STOP_WATER_SOUNDS                           \
    STOP_VOICE_OF(vars->sound_moby, vars->hum);     \
    vars->hum = -1;                                 \
    STOP_VOICE_OF(vars->sound_moby, vars->crackle); \
    vars->crackle = -1;
#define FRAMES_OF_SECONDS(seconds) truncate_float_to_s32(scale_frames((seconds) * 60.0f))
#define TURN_WATER_ON                                                       \
    vars->on_timer = FRAMES_OF_SECONDS(electric_water_on_duration_seconds); \
    vars->off_timer = scale_ticks(200);                                     \
    vars->shock_count = 0;

/* A frame of electric water. Every few seconds it is off for a moment. While it is on its lamps flicker, bolts go
   along the wire nearest to the hero, and a hero who stands in it gets a shock, with a bright fog. One of its
   switches turns it off, with a clock on the screen; it goes on again after that time, or when the hero gets to the
   other side.
   BUG: the fog is only put back when the water goes off by itself while the hero stands in it. Who leaves earlier
   takes it along, as nothing else on Quartu puts it back. */
void electric_water_update(Moby *m) {
    extern float quartu_camera_pos[];
    float unused_vector_argument[4];
    HitInfo hit;
    ElectricWaterVars *vars = (ElectricWaterVars *)m->pvars;
    int switch_is_free = 1;
    int touches_water, is_in_water, length, j, remaining;
    int reset_switch, area, dim_lamp, lamp, wire_offset, near_lamp, pressed, i, swim;
    int *best, *wire;
    Moby *nearest;
    unsigned short save_id;
    float distance, yaw, pitch, radius;

    /* Nothing to do while the hero is out of its area. */
    if (m->state != ELECTRIC_WATER_STARTS && is_point_in_cuboid(hero_pos, vars->area) == 0) {
        if (vars->sound_moby != 0) {
            STOP_WATER_SOUNDS
        }
        if (vars->light != -1) {
            release_point_light_slot(vars->light);
            vars->light = -1;
        }
        return;
    }

    switch (m->state) {
        /* Once: resets its switches. */
        case ELECTRIC_WATER_STARTS:
            m->update_dist = 255;
            for (reset_switch = 0; reset_switch < 4; reset_switch++) {
                if (vars->switches[reset_switch] == -1) {
                    continue;
                }
                if (QUARTU_MOBY(vars->switches[reset_switch])->oclass == MOBY_CLASS_FLOOR_BUTTON) {
                    /* forget that it was pressed */
                    quartu_current_level_state_moby_flags[(short)QUARTU_MOBY(vars->switches[reset_switch])->save_id] =
                        0;
                    quartu_checkpoint_level_state_killed[(short)QUARTU_MOBY(vars->switches[reset_switch])->save_id] = 0;
                    save_id = QUARTU_MOBY(vars->switches[reset_switch])->save_id;
                    *(int *)((((short)save_id >> 5) << 2) + (g_current_level_index << 8) + (int)level_moby_killed) &=
                        ~(1 << (save_id & 31));
                    save_id = QUARTU_MOBY(vars->switches[reset_switch])->save_id;
                    *(int *)((((short)save_id >> 5) << 2) + (int)quartu_session_moby_killed) &= ~(1 << (save_id & 31));
                } else {
                    reset_electric_water_switch(QUARTU_MOBY(vars->switches[reset_switch]));
                }
            }
            TURN_WATER_ON
            vars->light = -1;
            m->state = ELECTRIC_WATER_ON;
            vars->hum = -1;
            vars->crackle = -1;
            break;

        /* On. First the lamps, then the bolts along the wire, then the shock. By itself it goes off when on_timer is
           over. */
        case ELECTRIC_WATER_ON:
            is_in_water = 0;
            touches_water = is_hero_in_water_or_at_water_ledge();
            if (FastDecTimer(&vars->on_timer) != 0) {
                vars->off_timer = FRAMES_OF_SECONDS(electric_water_off_duration_seconds);
                m->state = ELECTRIC_WATER_OFF;
                if (vars->sound_moby != 0) {
                    STOP_VOICE_OF(vars->sound_moby, vars->crackle);
                    vars->crackle = -1;
                }
            }
            for (area = 0; area < 12; area++) {
                if (is_point_in_cuboid(hero_pos, vars->water[area]) != 0) {
                    is_in_water = 1;
                    break;
                }
            }
            if (m->state == ELECTRIC_WATER_OFF) {
                for (dim_lamp = 0; dim_lamp < 3; dim_lamp++) {
                    if (vars->lamps[dim_lamp] != -1) {
                        set_moby_color(QUARTU_MOBY_2(vars->lamps[dim_lamp]), 64, 64, 64);
                    }
                }
            } else {
                for (lamp = 0; lamp < 3; lamp++) {
                    int light = random_int_between(64, 127);
                    if (vars->lamps[lamp] != -1) {
                        set_moby_color(QUARTU_MOBY_2(vars->lamps[lamp]), light, light, light);
                    }
                }
            }

            /* A bolt between two points of the wire that is nearest to the hero, not while they stand in the water. */
            if ((!is_in_water || !touches_water) && random_integer_below(1) == 0 &&
                electric_water_no_bolts_gp == 0.0f) {
                best = 0;
                for (wire_offset = 0; wire_offset < 24; wire_offset += 8) {
                    wire = &vars->wires[wire_offset];
                    if (wire[0] == -1) {
                        continue;
                    }
                    if (best != 0) {
                        distance = fast_vec_dist(&QUARTU_CUBOID_2(best[0])->pos, hero_pos);
                        if (!(fast_vec_dist(&QUARTU_CUBOID_2(wire[0])->pos, hero_pos) < distance)) {
                            continue;
                        }
                    }
                    best = wire;
                }
                if (best != 0) {
                    length = 8;
                    for (j = 0; j < 8; j++) {
                        if (best[j] == -1) {
                            length = j;
                            break;
                        }
                    }
                    if (length >= 2) {
                        wire = (int *)((random_int_between(0, length - 2) << 2) + (int)best);
                        vars->bolt_start.q = QUARTU_CUBOID(wire[0])->pos.q;
                        vars->bolt_target.q = vars->bolt_end.q = QUARTU_CUBOID(wire[1])->pos.q;
                        if (vars->light == -1) {
                            vars->light =
                                allocate_float_color_point_light_slot(&vars->bolt_start, 8.0f, 0.0f, 1.0f, 1.0f, 0.5f);
                        } else {
                            PointLight *light = &quartu_point_lights[vars->light];
                            qcopy(&light->pos, &vars->bolt_start);
                            light->pos.w = 8.0f;
                            light->red = 1.0f;
                            light->green = 1.0f;
                            light->blue = 0.5f;
                            *(int *)&light->pad0C = 0;
                        }
                        start_water_bolt(m);
                        update_water_bolt(m);
                        add_late_draw_callback_v(draw_water_bolt, m);
                    }
                }
            }

            /* The hero stands in it: fog, a bolt from them to a random place, and a hit. */
            if (is_in_water && touches_water) {
                if (vars->sound_moby != 0 && vars->sound_moby != g_hero.moby) {
                    STOP_WATER_SOUNDS
                }
                vars->sound_moby = g_hero.moby;
                vars->hum = Sound_PlayClassSound(WATER_SOUND_HUM, 4, g_hero.moby, WATER_SOUND_CLASS);
                vars->crackle = Sound_PlayClassSound(WATER_SOUND_CRACKLE, 4, g_hero.moby, WATER_SOUND_CLASS);
                if (vars->shock_count == 0) {
                    vars->saved_fog[0] = quartu_fog_near_distance;
                    vars->saved_fog[1] = quartu_fog_far_distance;
                    vars->saved_fog[2] = quartu_fog_near_intensity;
                    vars->saved_fog[3] = quartu_fog_far_intensity;
                    vars->saved_fog_color[0] = quartu_fog_color_red[0];
                    vars->saved_fog_color[1] = quartu_fog_color_green[0];
                    vars->saved_fog_color[2] = quartu_fog_color_blue[0];
                }
                vars->shock_count = vars->shock_count + 1;
                quartu_fog_color_red[0] = 127;
                quartu_fog_color_green[0] = 127;
                quartu_fog_color_blue[0] = 127;
                quartu_fog_far_distance = 131072.0f;
                *(int *)&quartu_fog_near_distance = 0;
                quartu_fog_near_intensity = random_float_between(128.0f, 255.0f);
                *(int *)&quartu_fog_far_intensity = 0;
                radius = random_float_between(5.0f, 8.0f);
                yaw = random_angle_radians();
                pitch = random_angle_radians();
                /* to a random place 5 to 8 from the hero; add_vectors adds to its second argument */
                BuildSphericalOffset(&vars->bolt_target, radius, yaw, pitch);
                add_vectors(unused_vector_argument, &vars->bolt_target, &g_hero.motion.body_center.q);
                vars->bolt_end.q = vars->bolt_target.q;
                vars->bolt_start.q = g_hero.motion.body_center.q;
                start_water_bolt(m);
                update_water_bolt(m);
                add_late_draw_callback_v(draw_water_bolt, m);
                hit.source = m;
                hit.flags = HIT_FROM_MOBY | HIT_HURTS_HERO;
                hit.damage = 1.0f;
                hit.push.f[0] = FastCos(m->rot.z) * 0.2f;
                hit.push.f[1] = FastSin(m->rot.z) * 0.2f;
                *(s32 *)&hit.push.f[2] = 0;
                vec_set_length_xy(&hit.push, &hit.push, 1.0f);
                hit.strength = 1;
                hit.source_class = *(u16 *)&m->oclass;
                hit.push.f[2] = 1.0f;
                hit.push.f[3] = HIT_PUSH_MARK;
                hit.kind = HIT_KIND_WRENCH;
                record_moby_hit(g_hero.moby, &hit);
                if (m->state == ELECTRIC_WATER_OFF) {
                    quartu_fog_near_distance = vars->saved_fog[0];
                    quartu_fog_far_distance = vars->saved_fog[1];
                    quartu_fog_near_intensity = vars->saved_fog[2];
                    quartu_fog_far_intensity = vars->saved_fog[3];
                    quartu_fog_color_red[0] = vars->saved_fog_color[0];
                    quartu_fog_color_green[0] = vars->saved_fog_color[1];
                    quartu_fog_color_blue[0] = vars->saved_fog_color[2];
                }
            }
            /* fall through: the sounds and the switches */
        case ELECTRIC_WATER_OFF:
            /* the sounds come from the lamp, or the hero, that is nearest to the camera */
            nearest = 0;
            for (near_lamp = 0; near_lamp < 3; near_lamp++) {
                if (vars->lamps[near_lamp] == -1) {
                    continue;
                }
                if (nearest != 0) {
                    distance = vec_distance_xy(&nearest->pos, quartu_camera_pos);
                    if (!(vec_distance_xy(&QUARTU_MOBY_2(vars->lamps[near_lamp])->pos, quartu_camera_pos) < distance)) {
                        continue;
                    }
                }
                nearest = QUARTU_MOBY_2(vars->lamps[near_lamp]);
            }
            if (vars->sound_moby == 0 || (distance = vec_distance_xy(&vars->sound_moby->pos, quartu_camera_pos),
                                          vec_distance_xy(&nearest->pos, quartu_camera_pos) < distance)) {
                if (vars->sound_moby != 0) {
                    STOP_WATER_SOUNDS
                }
                vars->sound_moby = nearest;
            }
            if (voice_is_playing(vars->sound_moby, vars->hum) == 0) {
                vars->hum = Sound_PlayClassSound(WATER_SOUND_HUM, 5, vars->sound_moby, WATER_SOUND_CLASS);
            }
            if (m->state == ELECTRIC_WATER_ON && voice_is_playing(vars->sound_moby, vars->crackle) == 0) {
                vars->crackle = Sound_PlayClassSound(WATER_SOUND_CRACKLE, 5, vars->sound_moby, WATER_SOUND_CLASS);
            }
            /* After the short time off it goes on again. */
            if (FastDecTimer(&vars->off_timer) != 0 && m->state == ELECTRIC_WATER_OFF) {
                TURN_WATER_ON
                m->state = ELECTRIC_WATER_ON;
            }
            /* One of its switches was pressed. */
            for (pressed = 0; pressed < 4; pressed++) {
                if (vars->switches[pressed] != -1 &&
                    QUARTU_MOBY(vars->switches[pressed])->oclass == MOBY_CLASS_FLOOR_BUTTON &&
                    QUARTU_MOBY(vars->switches[pressed])->state == BUTTON_IS_PRESSED) {
                    vars->off_timer = FRAMES_OF_SECONDS(vars->off_seconds);
                    m->state = ELECTRIC_WATER_SWITCHED_OFF;
                    Sound_PlayClassSound(WATER_SOUND_SWITCH, 0, QUARTU_MOBY_2(vars->switches[pressed]),
                                         WATER_SOUND_CLASS);
                    vars->switch_is_free = 0;
                } else if (vars->switches[pressed] != -1 &&
                           is_pack_lock_pressed(QUARTU_MOBY_2(vars->switches[pressed])) != 0) {
                    vars->off_timer = FRAMES_OF_SECONDS(vars->off_seconds);
                    m->state = ELECTRIC_WATER_SWITCHED_OFF;
                    Sound_PlayClassSound(WATER_SOUND_SWITCH, 0, QUARTU_MOBY_2(vars->switches[pressed]),
                                         WATER_SOUND_CLASS);
                    vars->switch_is_free = 0;
                }
            }
            break;

        /* Dark and still, with the clock. It goes on again when the time is over or the hero is at one of the two
           exits. */
        case ELECTRIC_WATER_SWITCHED_OFF:
            for (i = 0; i < 3; i++) {
                if (vars->lamps[i] != -1) {
                    set_moby_color(QUARTU_MOBY_2(vars->lamps[i]), 64, 64, 64);
                }
            }
            if (vars->light != -1) {
                release_point_light_slot(vars->light);
                vars->light = -1;
            }
            if (vars->off_timer != 0) {
                AddDrawCallback_void(draw_electric_water_countdown, m);
            }
            if (vars->sound_moby != 0) {
                STOP_WATER_SOUNDS
                vars->sound_moby = 0;
            }
            /* who steps on a button again gets the full time again */
            for (i = 0; i < 4; i++) {
                if (vars->switches[i] == -1) {
                    continue;
                }
                if (g_hero.ground_moby != QUARTU_MOBY_2(vars->switches[i]) ||
                    g_hero.ground_moby->oclass != MOBY_CLASS_FLOOR_BUTTON || g_hero.air_frames.s != 0) {
                    continue;
                }
                if (vars->switch_is_free != 0) {
                    remaining = vars->off_timer;
                    if (remaining < FRAMES_OF_SECONDS(vars->off_seconds) - scale_ticks(60)) {
                        vars->off_timer = FRAMES_OF_SECONDS(vars->off_seconds);
                        Sound_PlayClassSound(WATER_SOUND_SWITCH, 0, QUARTU_MOBY_2(vars->switches[i]),
                                             WATER_SOUND_CLASS);
                    }
                }
                switch_is_free = 0;
            }
            vars->switch_is_free = switch_is_free;
            if (FastDecTimer(&vars->off_timer) == 0) {
                if (is_point_in_cuboid(&g_hero.motion.pos.q, vars->exit) == 0 || g_hero.air_frames.s != 0) {
                    if (is_point_in_cuboid(&g_hero.motion.pos.q, vars->exit2) == 0) {
                        break;
                    }
                }
            }
            for (i = 0; i < 4; i++) {
                if (vars->switches[i] == -1) {
                    continue;
                }
                if (QUARTU_MOBY(vars->switches[i])->oclass == MOBY_CLASS_FLOOR_BUTTON) {
                    QUARTU_MOBY(vars->switches[i])->state = BUTTON_IS_UP;
                } else {
                    reset_electric_water_switch(QUARTU_MOBY(vars->switches[i]));
                }
            }
            TURN_WATER_ON
            m->state = ELECTRIC_WATER_ON;
            break;
    }

    /* The water itself, in which the hero can swim. */
    {
        char *pos = hero_pos;
        Hero *hero = (Hero *)(pos - 128); /* KEPT: g_hero, from the place of the hero */
        for (swim = 0; swim < 4; swim++) {
            if (is_point_in_cuboid(pos, vars->swim_water[swim]) != 0 && is_hero_in_water_or_dying() != 0) {
                hero->water_surface_z = QUARTU_CUBOID(vars->swim_water[swim])->pos.f[2];
            }
        }
    }
}

extern int quartu_frame_count MACRO_ADDR;
extern int electric_water_countdown_text_x SDATA(electric_water_countdown_text_x);
extern int electric_water_countdown_text_y SDATA(electric_water_countdown_text_y);
extern int electric_water_countdown_text_color_start SDATA(electric_water_countdown_text_color_start);
extern int electric_water_countdown_text_color_end SDATA(electric_water_countdown_text_color_end);
/* The frame around the text: how far its sides are from the place of the text. */
extern int electric_water_countdown_frame_top_offset SDATA(electric_water_countdown_frame_top_offset);
extern int electric_water_countdown_frame_bottom_offset SDATA(electric_water_countdown_frame_bottom_offset);
extern int electric_water_countdown_frame_left_x_offset SDATA(electric_water_countdown_frame_left_x_offset);
extern int electric_water_countdown_frame_right_x_offset SDATA(electric_water_countdown_frame_right_x_offset);
extern int electric_water_countdown_frame_color SDATA(electric_water_countdown_frame_color);

/* Draws how long the water stays off, as 0m:ss:tt, in a colour that blinks every 60 frames. The last digit is
   random. */
void draw_electric_water_countdown(Moby *m) {
    char text[8];
    ElectricWaterVars *vars = (ElectricWaterVars *)m->pvars;
    float part;
    int color;

    DrawUIFrame(electric_water_countdown_frame_top_offset + electric_water_countdown_text_y,
                electric_water_countdown_frame_bottom_offset + electric_water_countdown_text_y,
                electric_water_countdown_frame_left_x_offset + electric_water_countdown_text_x,
                electric_water_countdown_frame_right_x_offset + electric_water_countdown_text_x,
                electric_water_countdown_frame_color);
    part = FastSin(IntToFloat(quartu_frame_count % 60) / 60.0f * 6.28318f) * 3.0f + 0.5f;
    if (part > 1.0f) {
        part = 1.0f;
    } else if (part < 0.0f) {
        part = 0.0f;
    }
    color = FastTweenColor(electric_water_countdown_text_color_start, electric_water_countdown_text_color_end, part);
    text[0] = '0';
    text[1] = vars->off_timer / scale_ticks(3600) + '0';
    text[2] = ':';
    text[3] = vars->off_timer % scale_ticks(3600) / scale_ticks(600) + '0';
    text[4] = vars->off_timer % scale_ticks(600) / scale_ticks(60) + '0';
    text[5] = ':';
    text[6] = vars->off_timer % scale_ticks(60) / scale_ticks(6) + '0';
    text[7] = truncate_float_to_s32((float)random_integer_below(10)) + '0';
    FontPrintCenterLarge(electric_water_countdown_text_x, electric_water_countdown_text_y, (int)color, text, 8);
}

/* The bolt: a line of points that waves and wanders, a thinner one that winds around it, and four small branches, two
   at each end. The Tesla Claw (update_tesla_beam) and the last level have the same. */

/* KEPT: a second symbol for the point before, as in points_prev[i] == points[i - 1]. */
extern Vec4 water_bolt_points[2][BOLT_POINTS]; /* the bolt, and the thinner one */
extern Vec4 water_bolt_points_prev[];
extern Vec4 water_bolt_branch_points[BOLT_BRANCHES][BOLT_BRANCH_POINTS];
extern BranchPointsPrev water_bolt_branch_points_prev[];
extern float water_bolt_wave_heights[]; /* how far each point is moved up now */
extern float water_bolt_twist_heights[]; /* how far the thinner one is above the bolt */
extern Vec4 water_bolt_twist_offsets[]; /* and to the side of it */
extern int water_bolt_color SDATA(water_bolt_color);
extern float water_bolt_wave_phase SDATA(water_bolt_wave_phase);
extern float water_bolt_twist_phase SDATA(water_bolt_twist_phase);
extern float water_bolt_swell_phase SDATA(water_bolt_swell_phase);
extern short water_bolt_branch_timers[] MACRO_ADDR; /* frames that each branch goes on, -1 none */
extern short water_bolt_branch_periods[] MACRO_ADDR; /* how long they go on */
extern short water_bolt_branch_period_1[] MACRO_ADDR;
extern short water_bolt_branch_period_2[] MACRO_ADDR;
extern short water_bolt_branch_period_3[] MACRO_ADDR;
extern short water_bolt_branch_peak_ticks[] MACRO_ADDR; /* a branch is brightest when its timer is here */
extern short water_bolt_branch_peak_ticks_1[] MACRO_ADDR;
extern short water_bolt_branch_peak_ticks_2[] MACRO_ADDR;
extern short water_bolt_branch_peak_ticks_3[] MACRO_ADDR;
extern int water_bolt_is_new SDATA(water_bolt_is_new); /* set until the first bolt */
extern float water_bolt_start_length SDATA(water_bolt_start_length);
extern int water_bolt_start_ticks SDATA(water_bolt_start_ticks);
extern int water_bolt_start_frames MACRO_ADDR;
extern int water_bolt_zero_at_start SDATA(water_bolt_zero_at_start);

/* Before the first bolt: puts its points on the straight line, with no waves and no branches.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002d6810.c, FUN_L15_002d79e8. */
void start_water_bolt(Moby *m) {
    ElectricWaterVars *vars = (ElectricWaterVars *)m->pvars;
    float way[4];
    float step[4];
    int i;
    int j;
    if (water_bolt_is_new != 0) {
        water_bolt_is_new = 0;
        water_bolt_zero_at_start = 0;
        water_bolt_start_frames = scale_ticks(water_bolt_start_ticks);
        water_bolt_color = 0x7F2020;
        FastVecSub(way, &vars->bolt_end, &vars->bolt_start);
        vec_scale_to_length(step, way, water_bolt_start_length / 20.0f);
        qcopy(water_bolt_points, &vars->bolt_start);
        for (i = 1; i < BOLT_POINTS; i++) {
            FastVecAdd(&water_bolt_points[0][i], &water_bolt_points_prev[i], step);
            *(int *)&water_bolt_wave_heights[i] = 0;
            clear_vector(&water_bolt_twist_offsets[i]);
            *(int *)&water_bolt_twist_heights[i] = 0;
        }
        for (j = 0; j < BOLT_BRANCHES; j++)
            water_bolt_branch_timers[j] = -1;
        water_bolt_branch_periods[0] = 8;
        water_bolt_branch_peak_ticks[0] = 4;
        water_bolt_branch_period_1[0] = 4;
        water_bolt_branch_peak_ticks_1[0] = 2;
        water_bolt_branch_peak_ticks_2[0] = 4;
        water_bolt_branch_period_2[0] = 8;
        water_bolt_branch_period_3[0] = 4;
        water_bolt_branch_peak_ticks_3[0] = 2;
        *(int *)&water_bolt_wave_phase = 0;
        *(int *)&water_bolt_twist_phase = 0;
        *(int *)&water_bolt_swell_phase = 0;
    }
}

extern char hero_globals_base[]; /* its first byte is gold_weapon_purchased[ITEM_TESLA_CLAW] */
extern char hero_gravity_dir[];
/* The wave: its phase goes on by `speed` each frame and by `step` from point to point. */
extern float water_bolt_wave_phase_speed SDATA(water_bolt_wave_phase_speed);
extern float water_bolt_wave_phase_step SDATA(water_bolt_wave_phase_step);
extern float water_bolt_wave_height_start SDATA(water_bolt_wave_height_start); /* at the first point */
extern float water_bolt_wave_height_end SDATA(water_bolt_wave_height_end); /* and at the last */
extern float water_bolt_wave_jitter_min SDATA(water_bolt_wave_jitter_min);
extern float water_bolt_wave_jitter_max SDATA(water_bolt_wave_jitter_max);
/* How the thinner one winds around it; the swell makes it go up and down more and less. */
extern float water_bolt_twist_phase_speed SDATA(water_bolt_twist_phase_speed);
extern float water_bolt_twist_phase_step SDATA(water_bolt_twist_phase_step);
extern float water_bolt_twist_height SDATA(water_bolt_twist_height);
extern float water_bolt_twist_width SDATA(water_bolt_twist_width);
extern float water_bolt_swell_phase_speed SDATA(water_bolt_swell_phase_speed);
extern float water_bolt_swell_phase_step SDATA(water_bolt_swell_phase_step);
extern float water_bolt_spark_speed SDATA(water_bolt_spark_speed);
extern float water_bolt_wander_blend SDATA(water_bolt_wander_blend); /* how much each piece goes its own way */
extern float frame_scale MACRO_ADDR;
extern short water_bolt_branch_alpha_0[] MACRO_ADDR; /* of all four */
extern float quartu_camera_pos[];
extern float quartu_zero_vec[] MACRO_ADDR;

/* A frame of the bolt from bolt_start to bolt_target, as update_tesla_beam does it, and three sparks. */
void update_water_bolt(Moby *m) {
    Vec4 work[10];
    Vec4 pieces[BOLT_BRANCH_POINTS];
    ElectricWaterVars *vars = (ElectricWaterVars *)m->pvars;
    unsigned char is_gold = *(unsigned char *)hero_globals_base;
    float spacing;
    int i;
    int k;
    float turn, size;
    int spin;

    water_bolt_wave_phase = FastAddRots(water_bolt_wave_phase, water_bolt_wave_phase_speed);
    water_bolt_twist_phase = FastSubRots(water_bolt_twist_phase, water_bolt_twist_phase_speed);
    water_bolt_swell_phase = FastAddRots(water_bolt_swell_phase, water_bolt_swell_phase_speed);
    spacing = fast_vec_dist(&vars->bolt_start, &vars->bolt_target) * 0.05f;
    if (is_gold) {
        water_bolt_color = 0x7F2040;
    } else {
        water_bolt_color = 0x7F2020;
    }
    /* work[0] is the way of the bolt, a little up; work[3] the piece that comes next */
    FastVecSub(&work[0], &vars->bolt_end, &vars->bolt_start);
    vec_scale_to_length(&work[0], &work[0], 1.0f);
    FastVecCross(&work[1], &work[0], hero_gravity_dir);
    rotate_vector_around_axis(&work[0], &work[0], &work[1], DEG(10));
    FastVecScale(&work[3], &work[0], spacing);
    qcopy(water_bolt_points[0], &vars->bolt_start);
    qcopy(water_bolt_points[1], &vars->bolt_start);
    for (i = 1; i < BOLT_POINTS; i++) {
        float wave;
        float to_target;
        float length;
        float yaw;
        float pitch;
        wave = water_bolt_wave_height_start +
               (water_bolt_wave_height_end - water_bolt_wave_height_start) * (IntToFloat(i) * 0.05f);
        wave = wave * FastSin(normalize_angle(water_bolt_wave_phase + (float)i * water_bolt_wave_phase_step));
        wave = wave + randf_sym(water_bolt_wave_jitter_min, water_bolt_wave_jitter_max);
        water_bolt_points[0][i].f[2] = water_bolt_points[0][i].f[2] - water_bolt_wave_heights[i];
        water_bolt_wave_heights[i] = wave;
        yaw = random_angle_radians();
        pitch = random_angle_radians();
        BuildSphericalOffset(&work[1], spacing, yaw, pitch);
        work[1].f[2] = work[1].f[2] * 0.5f;
        lerp_vector(&work[2], &work[3], &work[1], water_bolt_wander_blend);
        length = FastVecLength(&work[2]);
        if (length == 0.0f) {
            qcopy(&water_bolt_points[0][i], &water_bolt_points[0][i - 1]);
        } else {
            FastVecScale(&work[2], &work[2], spacing / length);
            FastVecAdd(&water_bolt_points[0][i], &water_bolt_points_prev[i], &work[2]);
            qcopy(&work[3], &work[2]);
        }
        water_bolt_points[0][i].f[2] = water_bolt_points[0][i].f[2] + wave;
        FastVecSub(&work[1], &water_bolt_points[0][i], &water_bolt_points_prev[i]);
        /* bends it to the target, the last points more */
        FastVecSub(&work[5], &vars->bolt_target, &water_bolt_points[0][i]);
        to_target = FastVecLength(&work[5]);
        if (to_target != 0.0f) {
            float bend;
            if (i == 19) {
                bend = 0.5f;
                spacing = to_target;
            } else if (i >= 16) {
                bend = 0.5f;
                spacing = to_target / IntToFloat(19 - i);
            } else {
                bend = 0.1f;
            }
            FastVecScale(&work[5], &work[5], spacing / to_target);
            lerp_vector(&work[3], &work[3], &work[5], bend);
        }
        /* the thinner one; its second half goes back about as the first half came */
        if (i < BOLT_POINTS / 2) {
            float twist;
            float up;
            float side_yaw;
            float out;
            twist = normalize_angle(water_bolt_twist_phase + (float)i * water_bolt_twist_phase_step);
            up = water_bolt_twist_height *
                 FastSin(normalize_angle(water_bolt_swell_phase + (float)i * water_bolt_swell_phase_step));
            qcopy(&water_bolt_points[1][i], &water_bolt_points[0][i]);
            up = up * FastSin(twist) + randf_sym(0.0f, 0.1f);
            water_bolt_points[1][i].f[2] = water_bolt_points[1][i].f[2] + up;
            water_bolt_twist_heights[i] = up;
            side_yaw = FastAddRots(fast_atan2(work[1].f[0], work[1].f[1]), DEG(90));
            out = water_bolt_twist_width * FastCos(twist);
            work[4].f[0] = FastCos(side_yaw) * out;
            work[4].f[1] = FastSin(side_yaw) * out;
            work[4].f[2] = 0.0f;
            qcopy(&water_bolt_twist_offsets[i], &work[4]);
            FastVecAdd(&water_bolt_points[1][i], &water_bolt_points[1][i], &work[4]);
        } else {
            int mirror = 21 - i;
            qcopy(&water_bolt_points[1][i], &water_bolt_points[0][i]);
            water_bolt_points[1][i].f[2] = water_bolt_points[1][i].f[2] + water_bolt_twist_heights[mirror];
            FastVecAdd(&water_bolt_points[1][i], &water_bolt_points[1][i], &water_bolt_twist_offsets[mirror]);
            qcopy(&work[4], &water_bolt_twist_offsets[i]);
        }
    }
    FastVecCross(&work[6], &work[0], hero_gravity_dir);
    vec_scale_to_length(&work[6], &work[6], 1.0f);
    vec_scale_to_length(&work[7], hero_gravity_dir, 1.0f);
    for (k = 0; k < BOLT_BRANCHES; k++) {
        float length;
        if (k < 2) {
            qcopy(&work[8], &vars->bolt_start);
            length = 0.4f;
        } else {
            qcopy(&work[8], &vars->bolt_end);
            length = 0.5f;
        }
        if (FastDecTimer(&water_bolt_branch_timers[k])) {
            /* a new branch, a zigzag */
            int j;
            water_bolt_branch_timers[k] = scale_ticks(water_bolt_branch_periods[k]);
            water_bolt_branch_alpha_0[k] = 0;
            spacing = randf_sym(DEG(30), DEG(60));
            turn = random_float_between(-DEG(60), DEG(10));
            FastVecScale(&work[5], &work[0], length);
            rotate_vector_around_axis(&work[5], &work[5], &work[6], turn);
            rotate_vector_around_axis(&work[5], &work[5], &work[7], spacing);
            qcopy(&water_bolt_branch_points[k][0], &work[8]);
            FastVecAdd(&water_bolt_branch_points[k][1], &work[8], &work[5]);
            length = 1.0f; /* from here on the sign of the turn */
            for (j = 2; j < BOLT_BRANCH_POINTS; j++) {
                FastVecSub(&work[9], &water_bolt_branch_points_prev[k].before[j - 1], quartu_camera_pos);
                turn = random_float_between(DEG(10), DEG(55)) * length;
                length = -length;
                rotate_vector_around_axis(&work[5], &work[5], &work[9], turn);
                FastVecAdd(&water_bolt_branch_points[k][j], &water_bolt_branch_points_prev[k].before[j - 1], &work[5]);
            }
        } else {
            int j;
            for (j = 1; j < BOLT_BRANCH_POINTS; j++) {
                FastVecSub(&pieces[j], &water_bolt_branch_points[k][j],
                           &water_bolt_branch_points_prev[k].before[j - 1]);
                pieces[j].f[0] += randf_sym(0.0f, 0.1f);
                pieces[j].f[1] += randf_sym(0.0f, 0.1f);
                pieces[j].f[2] += randf_sym(0.0f, 0.1f);
            }
            qcopy(&water_bolt_branch_points[k][0], &work[8]);
            for (j = 1; j < BOLT_BRANCH_POINTS; j++) {
                FastVecAdd(&water_bolt_branch_points[k][j], &water_bolt_branch_points_prev[k].before[j - 1],
                           &pieces[j]);
            }
            {
                int off_peak = water_bolt_branch_peak_ticks[k];
                int timer = water_bolt_branch_timers[k];
                float part;
                if (off_peak < timer) {
                    off_peak = timer - off_peak;
                } else {
                    off_peak = off_peak - timer;
                }
                part = IntToFloat(off_peak);
                part = part / IntToFloat(scale_ticks(15));
                water_bolt_branch_alpha_0[k] = truncate_float_to_s32((1.0f - part) * 32.0f);
            }
        }
    }
    /* two sparks at the start that fly along, and one at the target */
    spacing = randf_sym(DEG(30), DEG(60));
    turn = random_float_between(-DEG(30), DEG(60));
    FastVecScale(&work[5], &work[0], water_bolt_spark_speed * frame_scale);
    rotate_vector_around_axis(&work[5], &work[5], &work[6], turn);
    rotate_vector_around_axis(&work[5], &work[5], &work[7], spacing);
    spin = random_int_between(1, 8);
    if (random_integer_below(2))
        spin = -spin;
    size = random_float_between(0.2f, 0.6f);
    spawn_flare_particle(&vars->bolt_start, scale_ticks(15), size * 0.3f, size, water_bolt_color | 0x7F000000, 0, spin,
                         &work[5], 0.0f);
    spin = -spin;
    spawn_flare_particle(&vars->bolt_start, scale_ticks(15), size * 0.15f, size * 0.5f, 0x307F7F7F, 0, spin, &work[5],
                         0.0f);
    spin = random_int_between(1, 8);
    if (random_integer_below(2))
        spin = -spin;
    size = random_float_between(0.15f, 3.0f);
    spawn_flare_particle(&vars->bolt_target, scale_ticks(12), size * 0.1f, size, water_bolt_color | 0x7F000000, 0, spin,
                         quartu_zero_vec, 0.0f);
}

extern short water_bolt_branch_alpha_1[] MACRO_ADDR;
extern short water_bolt_branch_alpha_2[] MACRO_ADDR;
extern short water_bolt_branch_alpha_3[] MACRO_ADDR;
extern float water_bolt_scroll SDATA(water_bolt_scroll);
extern float water_bolt_scroll_speed SDATA(water_bolt_scroll_speed);
extern int water_bolt_outer_alpha SDATA(water_bolt_outer_alpha);
extern int water_bolt_inner_alpha SDATA(water_bolt_inner_alpha);
extern float water_bolt_outer_half_width SDATA(water_bolt_outer_half_width);
extern float water_bolt_inner_half_width SDATA(water_bolt_inner_half_width);
extern float water_bolt_inner_overlap SDATA(water_bolt_inner_overlap);
extern int water_bolt_twist_outer_alpha SDATA(water_bolt_twist_outer_alpha);
extern int water_bolt_twist_inner_alpha SDATA(water_bolt_twist_inner_alpha);
extern float water_bolt_twist_outer_half_width SDATA(water_bolt_twist_outer_half_width);
extern float water_bolt_twist_inner_half_width SDATA(water_bolt_twist_inner_half_width);
extern float water_bolt_twist_inner_overlap SDATA(water_bolt_twist_inner_overlap);
extern void draw_water_bolt_glow(Moby *);

/* The level has a second draw_tesla_ribbon, with a texture and a scroll of its own for the bolts in the water. The two
   have one symbol, as they differ only in addresses. */
#define draw_water_bolt_ribbon draw_tesla_ribbon

#define DRAW_BRANCH(branch, alpha)                                                                   \
    draw_water_bolt_ribbon(water_bolt_branch_points[branch], alpha[0], alpha[0], BOLT_BRANCH_POINTS, \
                           water_bolt_twist_outer_half_width, water_bolt_twist_inner_half_width, 0.2f);

/* Draws the bolt, the thinner one around it, the four branches and the glow at its start. */
void draw_water_bolt(Moby *m) {
    float scroll = water_bolt_scroll - water_bolt_scroll_speed * frame_scale;
    water_bolt_scroll = scroll;
    if (scroll <= -8.0f) {
        water_bolt_scroll = scroll + 8.0f;
    }
    draw_water_bolt_ribbon(water_bolt_points[0], water_bolt_outer_alpha, water_bolt_inner_alpha, BOLT_POINTS,
                           water_bolt_outer_half_width, water_bolt_inner_half_width, water_bolt_inner_overlap);
    draw_water_bolt_ribbon(water_bolt_points[1], water_bolt_twist_outer_alpha, water_bolt_twist_inner_alpha,
                           BOLT_POINTS, water_bolt_twist_outer_half_width, water_bolt_twist_inner_half_width,
                           water_bolt_twist_inner_overlap);
    DRAW_BRANCH(0, water_bolt_branch_alpha_0)
    DRAW_BRANCH(1, water_bolt_branch_alpha_1)
    DRAW_BRANCH(2, water_bolt_branch_alpha_2)
    DRAW_BRANCH(3, water_bolt_branch_alpha_3)
    draw_water_bolt_glow(m);
}

#define GLOW_TEXTURE 11

extern int water_bolt_glow_color SDATA(water_bolt_glow_color);
extern float water_bolt_glow_outer_size SDATA(water_bolt_glow_outer_size);
extern float water_bolt_glow_inner_size SDATA(water_bolt_glow_inner_size);
/* A square, two metres wide. */
extern float water_bolt_glow_corners[][4] NOT_SDA;
extern float water_bolt_glow_uvs[][2] NOT_SDA;

/* Puts the quad, `size` metres to each side, on the matrix `view`, in one colour. */
#define DRAW_GLOW_QUAD(quad_color, size)                                     \
    color = quad_color;                                                      \
    quad.color[3] = color;                                                   \
    quad.color[2] = color;                                                   \
    quad.color[1] = color;                                                   \
    quad.color[0] = color;                                                   \
    half_size = size;                                                        \
    for (i = 0; i < 4; i++) {                                                \
        FastVecScale(quad.corner[i], water_bolt_glow_corners[i], half_size); \
        transform_vector(quad.corner[i], quad.corner[i], &view[0]);          \
        quad.uv[i][0] = water_bolt_glow_uvs[i][0];                           \
        quad.uv[i][1] = water_bolt_glow_uvs[i][1];                           \
    }                                                                        \
    draw_world_quad(&quad, 0, 0);

/* Draws the glow at the start of the bolt: two quads that face the camera, 0.3 m nearer to it, whose sizes tremble.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_002d6810.c, FUN_L15_002d8e48. */
void draw_water_bolt_glow(Moby *m) {
    WorldQuad quad __attribute__((aligned(16)));
    Vec4 view[4]; /* towards the camera, to the side, up, and where it is */
    Vec4 *pos;
    unsigned int color;
    float half_size;
    int i;
    ElectricWaterVars *vars = (ElectricWaterVars *)m->pvars;
    quad.tex0 = GetEffectTex(GLOW_TEXTURE);
    pos = &vars->bolt_start;
    quad.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.clamp = GS_CLAMP_REPEAT;
    FastVecSub(&view[3], quartu_camera_pos, pos);
    vec_scale_to_length(&view[3], &view[3], 0.3f);
    FastVecAdd(&view[3], &view[3], pos);
    view[3].f[3] = 1.0f;
    FastVecSub(&view[0], quartu_camera_pos, &view[3]);
    vec_scale_to_length(&view[0], &view[0], 1.0f);
    FastVecCross(&view[1], &view[0], hero_gravity_dir);
    vec_scale_to_length(&view[1], &view[1], -1.0f);
    FastVecCross(&view[2], &view[1], &view[0]);
    DRAW_GLOW_QUAD(water_bolt_glow_color, water_bolt_glow_outer_size + randf_sym(0.0f, 0.025f))
    DRAW_GLOW_QUAD(water_bolt_color, water_bolt_glow_inner_size + randf_sym(0.0f, 0.05f))
}

/* A switch that is slammed down comes up again. */
void reset_electric_water_switch(Moby *m) {
    if (is_pack_lock_pressed(m)) {
        m->state = LOCK_CLOSED;
        m->pos.z += 1.5f;
    }
}

extern float g_frame_time MACRO_ADDR;

#define FORCE_FIELD_CLASS 78 /* force_field_update in sentrybot.c; a shot does not hurt it */

/* A shot of the Sentrybot */
typedef struct SentrybotShotVars {
    Vec4 velocity; /* 0x00 per frame */
    u8 pad_10[40];
    s32 life; /* 0x38 frames left */
    Moby *owner; /* 0x3C */
} SentrybotShotVars;

/* A frame of a shot of the Sentrybot: it turns and flies on, and explodes at the first moby it touches, but its owner.
   (BUG: it does not stop at walls, or after its time: then it only looks at what the last test hit.)
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/002d6810.c, FUN_L15_002e4380. */
void sentrybot_projectile_update(Moby *m) {
    SentrybotShotVars *vars = (SentrybotShotVars *)m->pvars;
    float next_pos[4];
    HitInfo hit;
    Moby *hit_moby;
    if (vars == 0) {
        DeleteMoby(m);
        return;
    }
    if (m->state != 0)
        return;
    m->rot.x = FastAddRots(m->rot.x, g_frame_time * DEG(360));
    FastVecAdd(next_pos, &m->pos, vars);
    make_hit_descriptor(&hit, m, HIT_HURTS_HERO, 2.0f, vars);
    hit.source_class = m->oclass;
    if (coll_line(&m->pos, next_pos, 0, m, &hit) != 0 || coll_sphere(&m->pos, 0.3f, 0, m) != 0 ||
        fast_dec_timer(&vars->life) != 0) {
        hit_moby = (Moby *)quartu_coll_hit_moby[0];
        if (hit_moby != 0 && hit_moby != vars->owner) {
            if (hit_moby->oclass != FORCE_FIELD_CLASS)
                MobySphereHitDirectional(m, 0.5f, &m->pos, HIT_HURTS_HERO, 2.0f, 0.0f, HIT_KIND_WRENCH, 1, 0);
            spawn_small_explosion(m, &m->pos, -1, 0.5f, 13.0f);
            Moby_PlaySound(0, 0, m);
            DeleteMoby(m);
            return;
        }
    }
    qcopy(&m->pos, next_pos);
    if (quartu_frame_count % 3 == 0)
        spawn_animated_glow_on_joint_particle(m, 0, 30000.0f, 0.1f);
}

/* Makes a shot at `pos` that goes 5 times as fast as `way`. 0 when there is no room for a moby. */
char *spawn_sentrybot_projectile(char *owner, float *way, char *pos) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_SENTRYBOT_SHOT);
    if (m != 0) {
        SentrybotShotVars *vars;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->state = 0;
        m->light = ((Moby *)owner)->light;
        m->scale = m->scale * 20.0f;
        qcopy(&m->pos, pos);
        vars = (SentrybotShotVars *)m->pvars;
        FastVecScale(vars, way, 5.0f);
        vars->life = scale_ticks(240);
        vars->owner = (Moby *)owner;
        m->alpha = 48;
        m->flags |= MOBY_BLENDS_ADD;
        m->rot.z = fast_atan2(way[0], way[1]);
        m->rot.y = -fast_atan2(vector_length_xy(way), way[2]);
        moby_build_matrix(m);
        spawn_glow_on_moby_particle(170000.0f, m, 0x600040FF, 128, -1);
    }
    return (char *)m;
}

extern char quartu_checkpoint_level_state[]; /* CheckpointState */

/* Moby.state of a ring under water */
enum RingState {
    RING_STARTS = 0,
    RING_WAITS = 1,
    RING_RUN_IS_ON = 2, /* only of the first ring of the group: the others must be done before its time is up */
    RING_RUN_FAILED = 3,
    RING_RUN_IS_WON = 4
};

/* A ring under water. The rings of a group are one run; one of them keeps the count. */
typedef struct RingVars {
    s16 timer; /* 0x00 frames left of the run */
    s16 beep_timer; /* 0x02 to the next beep; they come faster and faster */
    s16 is_done; /* 0x04 the hero went through */
    s16 flash_timer; /* 0x06 */
    u8 flash_is_white; /* 0x08 */
    u8 has_first_ring; /* 0x09 */
    u8 done_count; /* 0x0A */
    u8 ring_count; /* 0x0B */
    s32 run_ticks; /* 0x0C how long the run may take, 0 or less: 900 frames, not scaled */
    Moby *first_ring; /* 0x10 the one that keeps the count */
    f32 radius; /* 0x14 */
    s16 timer_when_won; /* 0x18 */
    s16 pad_1A;
    s32 stays_won; /* 0x1C */
} RingVars;

/* A ring under water: one frame. The hero starts the run at any ring of the group and must swim through all of them in
   time. Rings that are done are green. When all are, they flash, and it is saved. The time is that of the
   ring that they swim through first, but 900 frames when the ring that keeps the count has none.
   BUG (assumed): through a ring is below 0.2 on one side of it, but any distance (within its radius) on the other. */
void underwater_ring_update(Moby *m) {
    RingVars *vars = (RingVars *)m->pvars;
    unsigned char to_ring[16];
    unsigned char matrix[64];
    Moby *ring;
    unsigned short save_id;
    unsigned char *checkpoint;
    int longest;
    int shortest;
    int divisor;
    int goes_through = 0;

    if ((unsigned char)(m->state - RING_WAITS) < 2) {
        FastVecSub(to_ring, &m->pos, hero_pos);
        if (FastVecLength(to_ring) < vars->radius) {
            matrix_from_basis_rows(matrix, &m->rot_row0);
            transform_vector(to_ring, to_ring, matrix);
            if (*(float *)(to_ring + 4) < 0.2f)
                goes_through = 1;
        }
    }
    switch (m->state) {
        case RING_STARTS:
            if (vars->has_first_ring == 0) {
                moby_point_position(m, 0, to_ring);
                vars->radius = fast_vec_dist(&m->pos, to_ring);
                vars->ring_count = 0;
                vars->first_ring = m;
                get_first_moby_in_group(&ring, m->group, 0, 0);
                while (ring != 0) {
                    if (ring != m && ring->oclass == MOBY_CLASS_UNDERWATER_RING) {
                        RingVars *other = (RingVars *)ring->pvars;
                        other->first_ring = m;
                        other->has_first_ring = 1;
                        other->radius = vars->radius;
                    }
                    vars->ring_count++;
                    get_next_moby_in_group(&ring, (void *)ring, 0, 0);
                }
            }
            vars->timer = 0;
            vars->beep_timer = 0;
            vars->done_count = 0;
            vars->is_done = 0;
            vars->flash_timer = 0;
            set_moby_color(m, 0, 0, 0);
            m->state = RING_WAITS;
            break;
        case RING_WAITS:
        case RING_RUN_IS_ON:
            save_id = m->save_id;
            checkpoint = (unsigned char *)quartu_checkpoint_level_state;
            checkpoint -= -(short)save_id; /* KEPT: + save_id */
            if (((CheckpointState *)checkpoint)->mobys.killed[0] != 0 ||
                ((((int)*(unsigned int *)(((((short)save_id >> 5) << 2) + (g_current_level_index << 8)) +
                                          (unsigned char *)level_moby_killed)) >>
                  (save_id & 31)) &
                 1) != 0) {
                if (vars->stays_won != 0) {
                    set_moby_list_state(m->group, RING_RUN_IS_WON);
                    vars->timer = vars->timer_when_won;
                    m->state = RING_RUN_IS_WON;
                    break;
                }
            }
            if (vars->is_done == 0 && goes_through) {
                Moby *first = vars->first_ring;
                RingVars *first_vars = (RingVars *)first->pvars;
                if (first->state == RING_WAITS) {
                    vars->done_count = 0;
                    first->state = RING_RUN_IS_ON;
                    first_vars->timer = first_vars->run_ticks < 1 ? 900 : scale_ticks(vars->run_ticks);
                }
                first_vars->done_count++;
                Moby_PlaySound(3, 49, m);
                set_moby_color(m, 0, 255, 0);
                vars->is_done = 1;
            }
            if (m->state == RING_RUN_IS_ON) {
                if (vars->done_count >= vars->ring_count) {
                    set_moby_list_state(m->group, RING_RUN_IS_WON);
                    Moby_PlaySound(1, 49, m);
                    vars->timer = vars->timer_when_won;
                    m->state = RING_RUN_IS_WON;
                    break;
                } else {
                    if (FastDecTimer(&vars->timer) != 0) {
                        vars->done_count = 0;
                        vars->is_done = 0;
                        Moby_PlaySound(2, 49, m);
                        set_moby_list_state(m->group, RING_RUN_FAILED);
                    } else if (FastDecTimer(&vars->beep_timer) != 0) {
                        Moby_PlaySound(0, 49, m);
                        longest = scale_ticks(45);
                        shortest = scale_ticks(5);
                        divisor = scale_ticks(40);
                        if (longest < shortest + vars->timer / divisor)
                            vars->beep_timer = scale_ticks(45);
                        else {
                            int shortest = scale_ticks(5);
                            int wait = scale_ticks(40);
                            wait = shortest + vars->timer / wait;
                            vars->beep_timer = wait;
                        }
                    }
                }
            }
            break;
        case RING_RUN_FAILED:
            set_moby_color(m, 0, 0, 0);
            vars->done_count = 0;
            vars->is_done = 0;
            m->state = RING_WAITS;
            break;
        case RING_RUN_IS_WON: {
            unsigned short save_id;
            unsigned int *bits;
            if (FastDecTimer(&vars->flash_timer) != 0) {
                vars->flash_timer = scale_ticks(20);
                if (vars->flash_is_white != 0) {
                    set_moby_color(m, 0, 255, 0);
                    vars->flash_is_white = 0;
                } else {
                    set_moby_color(m, 255, 255, 255);
                    vars->flash_is_white = 1;
                }
            }
            save_id = m->save_id;
            bits = (unsigned int *)(((((short)save_id >> 5) << 2) + (g_current_level_index << 8)) +
                                    (unsigned char *)level_moby_killed);
            *bits |= 1U << (save_id & 31);
            save_id = m->save_id;
            quartu_session_moby_killed[(short)save_id >> 5] |= 1U << (save_id & 31);
            break;
        }
    }
}

/* Moby.state of a sheet of water */
enum RippleState { RIPPLES_START = 0, RIPPLES_ARE_DRAWN = 1 };

/* Update of a sheet of water with ripples: the moby itself is hidden, draw_moby_radial_ripple_mesh_buffers draws it. */
void ripple_strips_moby_update(Moby *m) {
    if (m->state == RIPPLES_START) {
        set_moby_color(m, 64, 64, 64);
        m->state = RIPPLES_ARE_DRAWN;
    } else {
        add_late_draw_callback_v((void *)draw_moby_radial_ripple_mesh_buffers, m);
        m->draw_dist = 0;
        m->flags |= MOBY_HIDDEN;
    }
}

extern int quartu_game_mode MACRO_ADDR;
extern int quartu_banner_frames_left MACRO_ADDR;
extern float quartu_codebot_scale_factor SDATA(quartu_codebot_scale_factor);
extern unsigned char special_items_base[];

/* KEPT: gSpecialItems, from another symbol. */
#define HAS_CODEBOT special_items_base[315 + SPECIAL_ITEM_CODEBOT]

/* Moby.state of the Codebot */
enum CodebotState {
    CODEBOT_STARTS = 0,
    CODEBOT_WAITS = 1, /* for the hero */
    CODEBOT_IS_TAKEN = 2, /* waits for the end of the scene */
    CODEBOT_IS_GONE = 3
};

/* The Codebot (item): it turns in the air. Who comes near sees a scene, and gets it; then the game is saved. On Quartu
   this does nothing. */
void codebot_update(Moby *m) {
    unsigned char *items;
    if (g_current_level_index != LEVEL_QUARTU) {
        m->rot.z = FastAddRots(m->rot.z, g_frame_time * DEG(90));
        m->scale = m->pclass->scale * quartu_codebot_scale_factor;
        switch (m->state) {
            case CODEBOT_STARTS:
                initialize_collectible_sprite_state(m);
                if (HAS_CODEBOT != 0) {
                    DeleteMoby(m);
                } else {
                    m->state = CODEBOT_WAITS;
                    m->pos.z += 1.0f;
                }
                break;
            case CODEBOT_WAITS:
                update_collectible_sprite_effect(m);
                if (fast_vec_dist(&m->pos, &g_hero.motion.pos.q) < 3.0f) {
                    if (g_hero.state.current != HERO_STATE_RIDE) {
                        m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                        start_scene(1);
                        m->state = CODEBOT_IS_TAKEN;
                    }
                }
                break;
            case CODEBOT_IS_TAKEN:
                if (quartu_game_mode != GAME_MODE_CUTSCENE) {
                    queue_dialogue_message(TEXT_FOUND_CODEBOT, -1);
                    quartu_banner_frames_left = scale_ticks(180);
                    items = gSpecialItems;
                    items[SPECIAL_ITEM_CODEBOT] = 1;
                    /* the fleet's mission in the water tanker is done (MISSION_IF_SPECIAL_ITEM) */
                    items[SPECIAL_ITEM_FLEET_CODEBOT_FOUND] = 1;
                    m->state = CODEBOT_IS_GONE;
                    memcard_Save(0, -1);
                }
                break;
            case CODEBOT_IS_GONE:
                DeleteMoby(m);
                break;
        }
    }
}

extern PadState g_controller_state;
extern int quartu_help_message_owner MACRO_ADDR;

/* Moby.state of the pad */
enum GiantClankPadState {
    GIANT_PAD_STARTS = 0,
    GIANT_PAD_WAITS = 1,
    GIANT_PAD_IS_ON = 2,
    GIANT_PAD_IS_USED = 3 /* on Veldin: after it was used once, or when its mission is done */
};

/* The pad on which Clank becomes a giant */
typedef struct GiantClankPadVars {
    u8 pad_00[96];
    s32 giant; /* 0x60 moby number of the giant */
    u8 pad_64[4];
    s32 unk_68; /* 0x68 only set: -1 */
    u8 pad_6C[4];
    s32 removed; /* 0x70 moby number of one that is gone when the giant is there, -1 none */
} GiantClankPadVars;

#define PROMPT_GIANT_PAD 4 /* quartu_help_message_owner */

/* A frame of the pad for giant Clank. Who stands on it can press Triangle to become a giant; on Quartu also to become
   small again. Each change starts its scene, and on Quartu its music. */
void giant_clank_pad_update(Moby *m) {
    GiantClankPadVars *vars = (GiantClankPadVars *)m->pvars;
    Moby *giant;
    Moby *hidden;
    int next_state;
    MobyClass *class;
    Moby *removed;
    unsigned char *mission;
    unsigned char *missions;
    float pos[4];
    float ground;
    int state;
    int number;
    int mode;
    int level;

    state = m->state;
    switch (state) {
        case GIANT_PAD_STARTS:
            number = vars->giant;
            if (number == -1) {
                DeleteMoby(m);
                return;
            }
            hidden = &quartu_mobys[number];
            hidden->flags = hidden->flags | MOBY_HIDDEN;
            hidden->collision = 0;
            hidden->visible = 0;
            if (g_current_level_index != LEVEL_VELDIN2 ||
                (missions = saved_mission_state, mission = missions + m->mission,
                 mission[LEVEL_VELDIN2 * 16] != MISSION_DONE)) {
                next_state = GIANT_PAD_WAITS;
                m->state = next_state;
            } else {
                next_state = GIANT_PAD_IS_USED;
                m->state = next_state;
            }
            vars->unk_68 = -1;
            return;
        case GIANT_PAD_WAITS:
            m->state = GIANT_PAD_IS_ON;
            return;
        case GIANT_PAD_IS_ON:
            if (g_hero.ground_moby != m)
                break;
            if (g_hero.air_frames.s != 0)
                break;
            /* KEPT: `state` is 2 here: GAME_MODE_CUTSCENE, and below HERO_AS_GIANT_CLANK */
            if (quartu_game_mode == state)
                break;
            if (g_hero.state.current == HERO_STATE_VISIBOMB)
                break;
            mode = g_hero.vehicle_mode;
            if (mode == HERO_AS_RATCHET) {
                try_set_help_message(PROMPT_GIANT_PAD, TEXT_ASK_BECOME_GIANT);
            } else if (mode == state) {
                if (g_current_level_index != LEVEL_VELDIN2)
                    try_set_help_message(PROMPT_GIANT_PAD, TEXT_ASK_BECOME_SMALL);
            }
            if ((g_controller_state.pressed & PAD_TRIANGLE) == 0)
                return;
            if (quartu_help_message_owner != PROMPT_GIANT_PAD)
                return;
            if (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK && (level = g_current_level_index) == LEVEL_QUARTU) {
                giant = quartu_mobys;
                giant += vars->giant;
                giant->flags = giant->flags | MOBY_HIDDEN;
                giant->collision = 0;
                giant->visible = 0;
                l15_exit_hero_vehicle_mode();
                MobySetAnimation(giant, 0, 0);
                if (g_current_level_index == level) {
                    start_scene(9);
                    request_music_track(0, 5);
                }
                return;
            }
            if (g_hero.vehicle_mode != HERO_AS_RATCHET)
                return;

#if defined(VERSION_US) || defined(VERSION_PAL_V1)
            /* They take nothing away and set no checkpoint. */
            giant = quartu_mobys;
            giant += vars->giant;
#else
            giant = &quartu_mobys[vars->giant];
            if (vars->removed != -1) {
                removed = &quartu_mobys[vars->removed];
                if (removed != 0 && removed->state != MOBY_FREE && removed->state != MOBY_DELETED) {
                    DeleteMoby(removed);
                    vars->removed = -1;
                }
            }
#endif
            *(Quad128 *)pos = *(Quad128 *)&m->pos;
            ground = probe_ground_height(pos, 0, 0.5f);
            pos[2] = ground + 0.1f;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
            if (g_current_level_index == LEVEL_QUARTU)
                set_checkpoint(pos, &m->rot);
#endif
            place_hero(pos, &m->rot, HERO_STATE_IDLE, 1);
            class = giant->pclass;
            giant->collision = class->collision;
            giant->visible = 1;
            giant->flags = giant->flags & (0xFFFF & ~MOBY_HIDDEN);
            enter_hero_vehicle_mode(HERO_AS_GIANT_CLANK, HERO_STATE_GIANT_CLANK_IDLE, (char *)giant);
            if (g_current_level_index == LEVEL_QUARTU) {
                start_scene(8);
                *(Quad128 *)g_hero.saved_pos_rot = *(Quad128 *)&g_hero.motion.pos;
                *(Quad128 *)(g_hero.saved_pos_rot + 16) = *(Quad128 *)&g_hero.motion.rot;
                request_music_track(2, 4);
                return;
            }
            if (g_current_level_index == LEVEL_VELDIN2) {
                start_scene(6);
                *(Quad128 *)g_hero.saved_pos_rot = *(Quad128 *)&g_hero.motion.pos;
                *(Quad128 *)(g_hero.saved_pos_rot + 16) = *(Quad128 *)&g_hero.motion.rot;
                m->state = GIANT_PAD_IS_USED;
            }
            return;
        default:
            return;
    }
    vars->unk_68 = -1;
}
