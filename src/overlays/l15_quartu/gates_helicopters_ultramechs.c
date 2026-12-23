/*
 * Quartu (level 15): the doors, the fight of Giant Clank, and the things in the factory.
 *
 * In the order of the file, with the class of each moby:
 *   gates that slide apart (67), gates that go up or down (92) and doors that swing (93)
 *   two kinds of things that only Giant Clank can break (148 and 255, 154)
 *   construction arm (221), which works in the factory and can be broken
 *   the enemies of Giant Clank: helicopter (233) and Ultra-Mech (491)
 *   the wheels that turn beside the doors that swing (937), conveyor belt (1250)
 *   poison vessel (1257) and what lets it fall on a belt (1394)
 *   the Bolt Grabber to pick up (1388)
 *   two functions that draw water with ripples for shared/electric_water.c
 *   the scenes at the end of the secure area (1419) and the big words on the screen in them
 *   an emitter of bubbles (1425) and the slot for the Codebot (1430) with its room full of crates
 *
 * The game calls each *_update function once per frame for each moby of its class. The scientist and the help messages
 * are in scientist_and_hint_triggers.c. docs/game/quartu.md tells how it all fits together.
 *
 * In this file, in order:
 *   Gate that slides (67): sliding_gate_update_l15
 *   Gate that goes up or down (92): vertical_gate_update
 *   Door that swings (93): swinging_door_update
 *   Things that only Giant Clank can break (148 and 255, 154): radial_exploding_prop_update
 *   Construction arm (221): construction_arm_update
 *   Helicopter (233): steer_helicopter
 *   Ultra-Mech (491): compute_ultramech_flocking_steering_point
 *   Parts of the doors that turn (937): door_part_update
 *   Conveyor belt (1250): conveyor_belt_update
 *   Poison vessel (1257): spawn_poison_vessel
 *   Bolt Grabber (1388): bolt_grabber_update
 *   What makes the poison vessels (1394): poison_vessel_spawner_update
 *   Water with ripples: drawing: draw_moby_radial_ripple_mesh_buffers
 *   The scenes at the end of the secure area (1419): secure_area_end_update
 *   Big words on the screen in the scenes: draw_quartu_cutscene_messages
 *   Bubbles (1425): bubble_emitter_update
 *   The slot for the Codebot (1430): spawn_codebot
 */
#include "common.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/hit_message.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "game/render/draw.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/radial_particle_burst.h"
#include "overlays/shared/rocket_and_path_camera.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/move_control_and_clear_path.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/sound_playback.h"
#include "structs/small_records.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "overlays/shared/moby_ground_collision.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/render/vuchain.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "game/system/memcard.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "game/ui/help.h"
#include "core/libc/sprintf.h"
#include "overlays/shared/blarg_commander.h"
#include "overlays/shared/debug_menu_and_text.h"
#include "overlays/shared/helicopter_gunship_and_spawners.h"
#include "overlays/l15_quartu/moby_sphere_collision.h"
#include "overlays/l15_quartu/scientist_and_hint_triggers.h"
#include "overlays/shared/moby_drops_and_death.h"
#include "core/libc/printf_rand.h"
#include "enums/hero_state.h"
#include "structs/gs_packet.h"
#include "structs/moby_anim.h"
#include "game/system/stub.h"
#include "enums/level.h"
#include "enums/game_mode.h"
#include "enums/special_item.h"
#include "structs/records.h"
#include "structs/checkpoint.h"
#include "structs/cuboid.h"
#include "structs/voice.h"
#include "structs/path.h"
#include "structs/target_info.h"
#include "structs/target_lock.h"
#include "structs/color_fade.h"
#include "structs/knockback.h"
#include "structs/moby_motion.h"
#include "structs/moby_ride.h"
#include "structs/manipulator.h"
#include "structs/joint_turn.h"
#include "structs/hit_response.h"
#include "structs/collision.h"
#include "structs/cutscene.h"
#include "structs/water_pool.h"
#include "enums/ground_type.h"
#include "pvars/ripple.h"
#include "overlays/shared/frame_counts.h"

extern char hero_pos[];
extern char gSpecialItems[];
extern Hero g_hero;
extern char level_moby_killed[];
extern unsigned char hero_globals_base[]; /* for VIA_BASE */
extern unsigned char gemlik_available[]; /* level_available from level 13 on */
extern LevelState quartu_checkpoint_level_state;
extern LevelState quartu_current_level_state; /* the same for the level as it is now */
extern int quartu_mobys MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern int quartu_session_moby_killed[];
extern char quartu_camera_pos[];

/* The player has the coordinates of Kalebo III: the Ultra-Mechs are destroyed. */
#define ULTRAMECHS_DESTROYED (gemlik_available[LEVEL_KALEBO3 - LEVEL_GEMLIK] != 0)

/* The hero in this level can be Ratchet, or Giant Clank after the pad (1451), or Ratchet with the Hologuise. */
#define HERO ((Hero *)VIA_BASE(g_hero))

/* The row of a voice, reached as the game does. */
#define VOICE_VIA_BASE(n) ((VoicePoolRow *)(VIA_BASE(voice_pool) + (n) * 112))

/* ---- Gate that slides (67) ---- */

enum SlidingGateState {
    GATE_STARTS = 0,
    GATE_CLOSED = 1,
    GATE_OPENS = 2,
    GATE_OPEN = 3,
    GATE_CLOSES = 4,
    GATE_STAYS_OPEN = 5
};

typedef struct SlidingGateVars {
    Vec4 home; /* 0x00 where it is closed */
    s32 open_cuboid; /* 0x10 it opens when the hero is in it, -1 none */
    s32 close_cuboid; /* 0x14 it closes when the hero and the camera are not in it */
    f32 travel; /* 0x18 how far it is open */
    s32 opener; /* 0x1C number of the moby that opens it, -1 none */
    s32 voice; /* 0x20 -1 none */
    f32 width; /* 0x24 how far it goes */
    s32 saved; /* 0x28 once it was opened, it opens again at the start of the level */
} SlidingGateVars;

#define GATE_SECONDS 0.6f /* to open or close, for all gates of the level */
#define RING_IS_DONE 4 /* Moby.state of the first underwater ring: the run through all of them is won */
#define CODEBOT_SLOT_DONE 4 /* Moby.state of the Codebot slot: the Codebot is in */

extern SoundVoices voice_pool;

/* Eight halves of four gates. One opens for the hero in a cuboid, or for good: when the hero is done with an
   underwater ring, or when the Codebot is in its slot. Both halves run this and open different ways, because one is
   turned round. */
void sliding_gate_update_l15(struct Moby *moby) {
    SlidingGateVars *vars = (SlidingGateVars *)moby->pvars;
    Vec4 offset;
    Vec4 pos;
    s32 voice;
    s32 opens;
    u32 mask;
    u32 *bits;

    switch (moby->state) {
        case GATE_STARTS:
            vars->home.q = *(VecQuad *)&moby->pos;
            moby->state = GATE_CLOSED;
            return;
        case GATE_CLOSED:
            opens = 0;
            vars->travel = 0;
            if (vars->opener != -1) {
                struct Moby *other = (struct Moby *)((char *)(s32)quartu_mobys + vars->opener * 256);
                if (other->oclass == MOBY_CLASS_UNDERWATER_RING) {
                    if (other->state == RING_IS_DONE) {
                        opens = 1;
                        goto check_lock;
                    }
                }
                if (other->oclass == MOBY_CLASS_CODEBOT_SLOT) {
                    opens = other->state == CODEBOT_SLOT_DONE;
                }
            }
        check_lock:
            if (vars->saved != 0) {
                if (quartu_checkpoint_level_state.collected[(s16)moby->save_id] != 0 ||
                    ((*(s32 *)(level_moby_killed + (g_current_level_index * 256 + ((s16)moby->save_id >> 5) * 4)) >>
                      (moby->save_id & 31)) &
                     1) != 0) {
                    opens = 1;
                }
            }
            if (is_point_in_cuboid(hero_pos, vars->open_cuboid)) {
                moby->state = GATE_OPENS;
            } else if (opens) {
                moby->state = GATE_OPENS;
            }
            return;
        case GATE_OPENS:
            if (VOICE_ROW(vars->voice)->owner != moby || VOICE_ROW(vars->voice)->state == VOICE_FREE) {
                vars->voice = Moby_PlaySound(0, 4, moby);
            }
            if (vars->width < (vars->travel = vars->travel + (vars->width / GATE_SECONDS) * g_frame_time)) {
                voice = vars->voice;
                if (voice != -1) {
                    if (VOICE_ROW(voice)->owner == moby && VOICE_ROW(voice)->state != VOICE_FREE) {
                        Sound_StopSlot(voice);
                    }
                }
                vars->travel = vars->width;
                vars->voice = -1;
                if (vars->opener != -1 || vars->saved != 0) {
                    mask = 1U << (moby->save_id & 31);
                    bits = (u32 *)(level_moby_killed + (((s16)moby->save_id >> 5) * 4 + g_current_level_index * 256));
                    *bits |= mask;
                    quartu_session_moby_killed[((s16)moby->save_id >> 5)] |= 1U << (moby->save_id & 31);
                    moby->state = GATE_STAYS_OPEN;
                } else {
                    moby->state = GATE_OPEN;
                }
            }
            offset.f[0] = FastCos(moby->rot.z) * -vars->travel;
            offset.f[1] = FastSin(moby->rot.z) * -vars->travel;
            offset.f[2] = 0.0f;
            FastVecAdd(&pos, &vars->home, &offset);
            *(VecQuad *)&moby->pos = pos.q;
            return;
        case GATE_OPEN:
            if (is_point_in_cuboid(hero_pos, vars->close_cuboid) ||
                is_point_in_cuboid(quartu_camera_pos, vars->close_cuboid)) {
                return;
            }
            moby->state = GATE_CLOSES;
            return;
        case GATE_CLOSES:
            if (VOICE_ROW(vars->voice)->owner != moby || VOICE_ROW(vars->voice)->state == VOICE_FREE) {
                vars->voice = Moby_PlaySound(0, 4, moby);
            }
            if ((vars->travel = vars->travel - (vars->width / GATE_SECONDS) * g_frame_time) < 0.0f) {
                voice = vars->voice;
                if (voice != -1 && VOICE_ROW(voice)->owner == moby && VOICE_ROW(voice)->state != VOICE_FREE) {
                    Sound_StopSlot(voice);
                }
                vars->travel = 0;
                vars->voice = -1;
                moby->state = GATE_CLOSED;
            }
            offset.f[0] = FastCos(moby->rot.z) * -vars->travel;
            offset.f[1] = FastSin(moby->rot.z) * -vars->travel;
            offset.f[2] = 0.0f;
            FastVecAdd(&pos, &vars->home, &offset);
            *(VecQuad *)&moby->pos = pos.q;
            if (is_point_in_cuboid(hero_pos, vars->open_cuboid) ||
                is_point_in_cuboid(quartu_camera_pos, vars->open_cuboid)) {
                moby->state = GATE_OPENS;
            }
            return;
        default:
            return;
    }
}

/* ---- Gate that goes up or down (92) ---- */

enum VerticalGateState {
    VGATE_STARTS = 0,
    VGATE_CLOSED = 1,
    VGATE_OPENS = 2,
    VGATE_OPEN = 3,
    VGATE_CLOSES = 4,
    VGATE_AFTER_GIANT = 5 /* the big gate: shut behind Giant Clank, or down for good after the fight */
};

typedef struct VerticalGateVars {
    Vec4A home; /* 0x00 where it is closed */
    int open_cuboid; /* 0x10 it opens when the hero is in it */
    int close_cuboid; /* 0x14 it stays open while the hero or the camera is in it */
    float travel; /* 0x18 how far it is open */
    int voice; /* 0x1C -1 none */
    int giant_cuboid; /* 0x20 not -1: the big gate. Only Giant Clank opens it; it shuts behind them in this cuboid */
    int guard; /* 0x24 number of an enemy: the gate opens when that is gone, -1 none */
    int stays_open; /* 0x28 */
} VerticalGateVars;

extern float vertical_gate_travel SDATA(vertical_gate_travel); /* 4.25 */
extern Moby *quartu_mobys_gp SDATA(D_L15_00160058); /* KEPT: a pointer in $gp here, else the code is not the same */
/* KEPT: two names for one variable: the gate reads it by its address, the scenes below through $gp. */
extern int quartu_alarm_on_r __asm__("D_L15_00161B48") MACRO_ADDR; /* not 0: a sentrybot has seen the hero */
extern int quartu_alarm_on SDATA(quartu_alarm_on);
extern int quartu_map_filter_unlocked_flags; /* [0], for the map: 1 while the big gate is open */

/* Three gates go up for the hero, one of them only when its sentrybot is gone and no alarm runs. The fourth is the big
   gate to the Ultra-Mechs: it goes down, five times as fast, and only for Giant Clank. */
void vertical_gate_update(Moby *moby) {
    VerticalGateVars *vars = (VerticalGateVars *)moby->pvars;
    float step;

    switch (moby->state) {
        case VGATE_STARTS:
            vars->home = *(Vec4A *)&moby->pos;
            moby->state = VGATE_CLOSED;
            vars->stays_open = 0;
            if (vars->giant_cuboid != -1) {
                moby->update_dist = 255;
            }
            if (ULTRAMECHS_DESTROYED && vars->giant_cuboid != -1) {
                moby->pos.z = moby->pos.z - vertical_gate_travel;
                moby->state = VGATE_AFTER_GIANT;
            }
            break;
        case VGATE_CLOSED:
            vars->travel = 0;
            if (vars->giant_cuboid != -1) {
                quartu_map_filter_unlocked_flags = 0;
            }
            if (vars->guard != -1) {
                Moby *guard = (Moby *)((char *)quartu_mobys_gp + (vars->guard << 8));
                if (guard == 0 || guard->state == MOBY_FREE || guard->state == MOBY_DELETED) {
                    if (quartu_alarm_on_r == 0) {
                        moby->state = VGATE_OPENS;
                        vars->stays_open = 1;
                    }
                }
            } else {
                if (is_point_in_cuboid(&HERO->motion.pos, vars->open_cuboid)) {
                    if (vars->giant_cuboid == -1 ||
                        (VIA_BASE(hero_pos))[8228] == HERO_AS_GIANT_CLANK /* Hero.vehicle_mode */) {
                        moby->state = VGATE_OPENS;
                    }
                }
            }
            if (ULTRAMECHS_DESTROYED && vars->giant_cuboid != -1) {
                moby->pos.z = vars->home.z - vertical_gate_travel;
                moby->state = VGATE_AFTER_GIANT;
            }
            break;
        case VGATE_OPENS:
            step = (vertical_gate_travel / GATE_SECONDS) * g_frame_time;
            if (vars->giant_cuboid != -1) {
                step = step * 5.0f;
            }
            if (VOICE_VIA_BASE(vars->voice)->owner != moby || VOICE_VIA_BASE(vars->voice)->state == VOICE_FREE) {
                vars->voice = Moby_PlaySound(0, 4, moby);
            }
            if (vertical_gate_travel < (vars->travel = vars->travel + step)) {
                if (vars->voice != -1 && VOICE_VIA_BASE(vars->voice)->owner == moby &&
                    VOICE_VIA_BASE(vars->voice)->state != VOICE_FREE) {
                    Sound_StopSlot(vars->voice);
                }
                vars->voice = -1;
                vars->travel = vertical_gate_travel;
                moby->state = VGATE_OPEN;
            }
            {
                float travel = vars->travel;
                float home_z = vars->home.z;
                float z;
                if (vars->giant_cuboid != -1) {
                    travel = -travel;
                    z = home_z + travel;
                } else {
                    z = home_z + travel;
                }
                moby->pos.z = z;
            }
            break;
        case VGATE_OPEN:
            if (vars->giant_cuboid != -1) {
                quartu_map_filter_unlocked_flags = 1;
            }
            if (is_point_in_cuboid(&HERO->motion.pos, vars->close_cuboid) != 0 ||
                is_point_in_cuboid(quartu_camera_pos, vars->close_cuboid) != 0) {
                if (is_point_in_cuboid(&HERO->motion.pos, vars->giant_cuboid) == 0) {
                    break;
                }
            }
            if (vars->stays_open == 0) {
                moby->state = VGATE_CLOSES;
            }
            break;
        case VGATE_CLOSES:
            step = (vertical_gate_travel / GATE_SECONDS) * g_frame_time;
            if (vars->giant_cuboid != -1) {
                step = step * 5.0f;
            }
            if (VOICE_VIA_BASE(vars->voice)->owner != moby || VOICE_VIA_BASE(vars->voice)->state == VOICE_FREE) {
                vars->voice = Moby_PlaySound(0, 4, moby);
            }
            if ((vars->travel = vars->travel - step) < 0.0f) {
                if (vars->voice != -1 && VOICE_VIA_BASE(vars->voice)->owner == moby &&
                    VOICE_VIA_BASE(vars->voice)->state != VOICE_FREE) {
                    Sound_StopSlot(vars->voice);
                }
                vars->travel = 0;
                vars->voice = -1;
                moby->state = VGATE_CLOSED;
                if (vars->giant_cuboid != -1) {
                    moby->state = VGATE_AFTER_GIANT;
                    quartu_map_filter_unlocked_flags = 0;
                }
            }
            {
                float travel = vars->travel;
                float home_z = vars->home.z;
                float z;
                if (vars->giant_cuboid != -1) {
                    travel = -travel;
                    z = home_z + travel;
                } else {
                    z = home_z + travel;
                }
                moby->pos.z = z;
            }
            if (is_point_in_cuboid(&HERO->motion.pos, vars->open_cuboid) != 0 ||
                is_point_in_cuboid(quartu_camera_pos, vars->open_cuboid) != 0) {
                moby->state = VGATE_OPENS;
            }
            break;
        case VGATE_AFTER_GIANT:
            if (ULTRAMECHS_DESTROYED) {
                moby->pos.z = vars->home.z - vertical_gate_travel;
                quartu_map_filter_unlocked_flags = 1;
            } else {
                if (HERO->vehicle_mode == HERO_AS_GIANT_CLANK) {
                    break;
                }
                moby->pos.z = vars->home.z;
                moby->state = VGATE_CLOSED;
                quartu_map_filter_unlocked_flags = 0;
            }
            break;
    }
}

/* ---- Door that swings (93) ---- */

enum DoorState { DOOR_STARTS = 0, DOOR_CLOSED = 1, DOOR_OPENS = 2, DOOR_OPEN = 3, DOOR_CLOSES = 4 };

typedef struct DoorVars {
    f32 closed_yaw; /* 0x00 the level has the door open; at the start it is turned shut from there */
    s32 open_cuboid; /* 0x04 the hero, the camera or an enemy in it opens the door */
    s32 close_cuboid; /* 0x08 it closes when the hero and the camera are not in it */
    f32 swing; /* 0x0C how far it is open, from closed_yaw */
    s32 mirrored; /* 0x10 the other half: it swings the other way */
    s32 opener; /* 0x14 number of the Thruster Pack lock that opens it instead of the cuboids, -1 none */
    s32 voice; /* 0x18 */
} DoorVars;

extern char *quartu_updated_mobys MACRO_ADDR;
extern f32 swinging_door_open_angle SDATA(swinging_door_open_angle); /* -35 degrees */
extern f32 swinging_door_open_time SDATA(swinging_door_open_time); /* 0.2 seconds */

#define LOCK_IS_OPEN 2 /* Moby.state of a Thruster Pack lock */

/* Twelve halves of six doors. BUG: any one enemy outside of the close cuboid lets the door close, not only when all of
   them are outside; but a door with somebody in its open cuboid stays open.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l15/gameplay/entities/0029aff0.c, FUN_L15_002a3ba8. */
void swinging_door_update(struct Moby *moby) {
    DoorVars *vars = (DoorVars *)moby->pvars;
    s32 opens = 0;
    s32 closes = 0;
    struct Moby *other;
    f32 step;
    f32 limit;
    f32 yaw;

    if (vars->opener == -1) {
        if (moby->state != DOOR_STARTS) {
            if (is_point_in_cuboid(hero_pos, vars->open_cuboid) ||
                is_point_in_cuboid(quartu_camera_pos, vars->open_cuboid)) {
                opens = 1;
            } else if (!is_point_in_cuboid(hero_pos, vars->close_cuboid) &&
                       !is_point_in_cuboid(quartu_camera_pos, vars->close_cuboid)) {
                closes = 1;
            }
            for (other = (struct Moby *)quartu_updated_mobys; other != 0; other = other->next) {
                /* only what can be a target: enemies */
                if (get_moby_target_info_lvl(other) == 0) {
                    continue;
                }
                if (is_point_in_cuboid(&other->pos, vars->open_cuboid)) {
                    opens = 1;
                } else if (!is_point_in_cuboid(&other->pos, vars->close_cuboid)) {
                    closes = 1;
                }
            }
        }
    } else {
        if (((struct Moby *)quartu_mobys)[vars->opener].oclass == MOBY_CLASS_THRUSTER_PACK_LOCK) {
            opens = ((struct Moby *)quartu_mobys)[vars->opener].state == LOCK_IS_OPEN;
        }
    }
    if (opens) {
        closes = 0;
    }
    switch (moby->state) {
        case DOOR_STARTS:
            if (vars->mirrored) {
                moby->flags |= MOBY_MIRRORED;
            }
            step = swinging_door_open_angle * DEG_TO_RAD;
            if (!vars->mirrored) {
                step = -step;
            }
            yaw = FastAddRots(moby->rot.z, step);
            vars->swing = 0.0f;
            vars->closed_yaw = yaw;
            moby->rot.z = yaw;
            moby->state = DOOR_CLOSED;
            break;
        case DOOR_CLOSED:
            vars->swing = 0.0f;
            moby->rot.z = vars->closed_yaw;
            if (opens) {
                moby->state = DOOR_OPENS;
                vars->voice = Moby_PlaySound(0, 0, moby);
            }
            break;
        case DOOR_OPENS:
            vars->swing = FastAddRots(vars->swing,
                                      swinging_door_open_angle / swinging_door_open_time * DEG_TO_RAD * g_frame_time);
            limit = swinging_door_open_angle * DEG_TO_RAD;
            if (vars->swing < limit) {
                vars->swing = limit;
                moby->state = DOOR_OPEN;
            }
            step = vars->swing;
            if (vars->mirrored) {
                step = -step;
            }
            moby->rot.z = FastAddRots(vars->closed_yaw, step);
            break;
        case DOOR_OPEN:
            if (closes) {
                moby->state = DOOR_CLOSES;
                vars->voice = Moby_PlaySound(0, 0, moby);
            }
            break;
        case DOOR_CLOSES:
            vars->swing = FastAddRots(
                vars->swing, -(swinging_door_open_angle / swinging_door_open_time * DEG_TO_RAD * g_frame_time));
            if (0.0f < vars->swing) {
                vars->swing = 0.0f;
                moby->state = DOOR_CLOSED;
            }
            step = vars->swing;
            if (vars->mirrored) {
                step = -step;
            }
            moby->rot.z = FastAddRots(vars->closed_yaw, step);
            if (opens) {
                moby->state = DOOR_OPENS;
            }
            break;
    }
}

/* ---- Things that only Giant Clank can break (148 and 255, 154) ---- */

/* These things break only from hits with HIT_FROM_GIANT_CLANK. */
#define HIT_RECORDS 64 /* in quartu_moby_hits */

#define BIG_PROP_CLASS MOBY_CLASS_QUARTU_TANK_TOWER

enum PropState { PROP_STARTS = 0, PROP_STANDS = 1 };

/* The classes of the pieces: 200, 205, 206, 210. */
typedef struct PieceClasses {
    s32 oclass[4];
} PieceClasses;

/* What spawn_debris_particle draws: 0, 1, 2. */
typedef struct DebrisKinds {
    u32 kind[3];
} DebrisKinds;

extern unsigned char hero_vehicle_mode[]; /* Hero.vehicle_mode */
extern unsigned char kalebo3_available NOT_SDA; /* level_available[LEVEL_KALEBO3] */
extern HitMessage quartu_moby_hits[]; /* the hits of this frame */
extern PieceClasses quartu_prop_piece_classes;
extern DebrisKinds quartu_prop_debris_kinds;

/* KEPT: the aliases with _v. The headers have the arguments in another order, and then they are loaded in another
   order too. */
extern void *spawn_debris_moby_v(void *, void *, int, float, int, float, float, float,
                                 int) __asm__("func_L01_002F9908");

/* Stands there until Giant Clank hits it; then it bursts into 25 pieces and 20 bits of debris, thrown at the place of
   the hit. The 148 is three times as wide and also leaves one big piece. It does not come back once the player has the
   coordinates of Kalebo III. */
void radial_exploding_prop_update(struct Moby *moby) {
    HitMessage *hit = 0;
    Vec4 velocity, push, piece_push, offset, hit_place;
    PieceClasses pieces;
    u32 scratch[4]; /* a sum or a difference that is copied or not used, then the DebrisKinds */
    Vec4 position;
    int i, index, slot_index;
    s32 *piece;
    float radius, angle, factor;
    int color, color2, duration;
    void *effect;
    Vec4 *hit_place_p;

    if (hero_vehicle_mode[0] != HERO_AS_GIANT_CLANK && moby->state == PROP_STANDS) {
        return;
    }

    for (slot_index = 0; slot_index < HIT_RECORDS; slot_index++) {
        HitMessage *entry = &quartu_moby_hits[slot_index];
        if (entry->target != (char *)moby) {
            continue;
        }
        if ((entry->flags & HIT_FROM_GIANT_CLANK) == 0) {
            continue;
        }
        hit = entry;
        break;
    }
    moby->hit_slot = MOBY_NO_HIT;
    if (hit == 0) {
        goto no_hit;
    }

    pieces = quartu_prop_piece_classes;
    vec_scale_to_length(&push, &hit->push, g_frame_time * 10.0f);
    FastVecScale(&piece_push, &push, 2.0f);
    if (FastVecLength(&hit->place) != 0.0f) {
        hit_place = hit->place;
    } else {
        hit_place.q = *(VecQuad *)&moby->pos;
        hit_place.f[2] += 6.0f;
    }

    hit_place_p = &hit_place;
    {
        float radius, angle;
        int i = 24;
        do {
            int duration;
            radius = random_float_between(0.5f, 1.5f);
            angle = random_angle_radians();
            if (moby->oclass == BIG_PROP_CLASS) {
                radius *= 3.0f;
            }
            offset.f[0] = FastCos(angle) * radius;
            offset.f[1] = FastSin(angle) * radius;
            offset.f[2] = 0.0f;
            offset.f[2] = random_float_between(1.0f, 7.0f);
            add_vectors(scratch, &offset, &moby->pos);
            FastVecSub(scratch, hit_place_p, &offset);
            velocity.q = *(VecQuad *)scratch;
            vec_scale_to_length(&velocity, &velocity, g_frame_time * 5.0f);
            add_vectors(scratch, &velocity, &piece_push);
            velocity.f[2] += g_frame_time * 3.0f;
            factor = random_float_between(0.75f, 1.25f);
            FastVecScale(&velocity, &velocity, factor);
            index = random_integer_below(4);
            piece = &pieces.oclass[index];
            radius = random_float_between(0.1f, 0.3f);
            duration = random_int_between(60, 100);
            factor = random_float_between(3.0f, 7.0f);
            spawn_debris_moby_v(&offset, &velocity, *piece, radius, duration, factor, 0.15f, 2.0f, 1);
            i--;
        } while (i >= 0);
    }
    if (moby->oclass == BIG_PROP_CLASS) {
        offset.q = *(VecQuad *)&moby->pos;
        offset.f[2] += 10.0f;
        radius = 1.0f;
        FastVecSub(scratch, hit_place_p, &offset);
        velocity.q = *(VecQuad *)scratch;
        vec_scale_to_length(&velocity, &velocity, g_frame_time * 5.0f);
        add_vectors(scratch, &velocity, &piece_push);
        velocity.f[2] += g_frame_time * 3.0f;
        factor = random_float_between(0.75f, 1.25f);
        FastVecScale(&velocity, &velocity, factor);
        duration = random_int_between(60, 100);
        effect = spawn_debris_moby_v(&offset, &velocity, 201, radius, duration, 5.0f, radius, 2.0f, 1);
        if (effect != 0) {
            FastVecScale(&((Moby *)effect)->rot, &((Moby *)effect)->rot, 0.35f);
        }
    }
    clear_vector(&velocity);
    spawn_explosion(moby, &velocity, hit_place_p, 0.0f, 0.0f, 20, 3, 4, 10.0f, 5.0f, 100000.0f, 3.0f, 0, 15.0f, 1, 1,
                    -1, 0);

    i = 19;
    do {
        float radius, angle;
        int color, color2, duration;
        __builtin_memcpy(scratch, &quartu_prop_debris_kinds, 12);
        radius = random_float_between(0.0f, 1.5f);
        angle = random_angle_radians();
        if (moby->oclass == BIG_PROP_CLASS) {
            radius *= 3.0f;
        }
        offset.f[0] = FastCos(angle) * radius;
        offset.f[1] = FastSin(angle) * radius;
        offset.f[2] = 0.0f;
        FastVecAdd(&offset, &offset, &moby->pos);
        offset.f[2] += random_float_between(1.0f, 5.5f);
        FastVecSub(&position, hit_place_p, &offset);
        velocity.q = position.q;
        vec_scale_to_length(&velocity, &velocity, g_frame_time * 5.0f);
        add_vectors(&position, &velocity, &push);
        factor = random_float_between(0.75f, 1.25f);
        FastVecScale(&velocity, &velocity, factor);
        factor = random_float_between(0.25f, 1.0f);
        color = tween_color(factor, 0x7f000000, 0x7f182030);
        factor = random_float_between(0.5f, 1.0f);
        color2 = tween_color(factor, 0, 0x5f5f5f);
        factor = random_float_between(1.0f, 3.0f) * 210000.0f;
        duration = scale_ticks(180);
        index = random_integer_below(3);
        effect = spawn_debris_particle(&offset, &velocity, color, color2, factor, duration, scratch[index]);
        if (effect != 0) {
            *(float *)((char *)effect + 44) = moby->pos.z - 0.5f /* Particle.f0B: the ground */;
        }
        i--;
    } while (i >= 0);
    SetDeathBits(moby, 0, -1);
    DeleteMoby(moby);
    return;

no_hit:
    moby->hit_slot = MOBY_NO_HIT;
    if (moby->state != PROP_STARTS) {
        return;
    }
    moby->update_dist = 255;
    moby->state = PROP_STANDS;
    moby->draw_dist = 128;
    moby->scale = moby->scale + moby->scale;
    {
        u8 ultramechs_destroyed = kalebo3_available;
        u16 save_id = moby->save_id;
        u32 saved_bit = *(u32 *)(level_moby_killed + (((s16)save_id >> 5) * 4) + g_current_level_index * 0x100) &
                        (1U << (save_id & 31));
        if (ultramechs_destroyed != 0 && saved_bit != 0) {
            DeleteMoby(moby);
        }
    }
}

extern char quartu_square_prop_piece_classes[]; /* PieceClasses */
extern u32 quartu_square_prop_debris_kinds[3]; /* DebrisKinds */

/* As radial_exploding_prop_update, for something of another shape (154): the pieces come from an area of up to 6 by 6
   metres that depends on its yaw, and not from a circle. */
void exploding_prop_update(struct Moby *moby) {
    HitMessage *hit = 0;
    Vec4 velocity, push, piece_push, offset, center;
    u32 pieces[4];
    u32 scratch[4]; /* a sum or a difference that is copied or not used, then the DebrisKinds */
    Vec4 delta;
    int piece_index, puff, pick, hit_record_index;
    u32 *piece;
    float factor;
    void *debris;

    if (HERO->vehicle_mode != HERO_AS_GIANT_CLANK && moby->state == PROP_STANDS) {
        return;
    }

    for (hit_record_index = 0; hit_record_index < HIT_RECORDS; hit_record_index++) {
        HitMessage *entry = &quartu_moby_hits[hit_record_index];
        if (entry->target != (char *)moby) {
            continue;
        }
        if ((entry->flags & HIT_FROM_GIANT_CLANK) == 0) {
            continue;
        }
        hit = entry;
        break;
    }
    moby->hit_slot = MOBY_NO_HIT;
    if (hit != 0) {
        __builtin_memcpy(pieces, quartu_square_prop_piece_classes, 16);
        vec_scale_to_length(&push, &hit->push, g_frame_time * 10.0f);
        FastVecScale(&piece_push, &push, 2.0f);
        if (FastVecLength(&hit->place) != 0.0f) {
            center = hit->place;
        } else {
            center.q = *(VecQuad *)&moby->pos;
            center.f[2] += 6.0f;
        }

        for (piece_index = 0; piece_index < 25; piece_index++) {
            float radius, angle;
            int life;
            angle = random_float_between(moby->rot.z, DEG(90));
            radius = FastCos(angle);
            radius *= random_float_between(-3.0f, 3.0f);
            offset.f[0] = radius;
            angle = random_float_between(moby->rot.z, DEG(90));
            radius = FastSin(angle);
            radius *= random_float_between(-3.0f, 3.0f);
            offset.f[1] = radius;
            offset.f[2] = 0.0f;
            offset.f[2] = random_float_between(1.0f, 7.0f);
            add_vectors(scratch, &offset, &moby->pos);
            FastVecSub(scratch, &center, &offset);
            velocity.q = *(VecQuad *)scratch;
            vec_scale_to_length(&velocity, &velocity, g_frame_time * 5.0f);
            add_vectors(scratch, &velocity, &piece_push);
            velocity.f[2] += g_frame_time * 3.0f;
            factor = random_float_between(0.75f, 1.25f);
            FastVecScale(&velocity, &velocity, factor);
            pick = random_integer_below(4);
            piece = &pieces[pick];
            radius = random_float_between(0.1f, 0.3f);
            life = random_int_between(100, 160);
            factor = random_float_between(3.0f, 7.0f);
            spawn_debris_moby_v(&offset, &velocity, *piece, radius, life, factor, 0.15f, 2.0f, 1);
        }
        clear_vector(&velocity);
        spawn_explosion(moby, &velocity, &center, 0.0f, 0.0f, 20, 3, 4, 10.0f, 5.0f, 100000.0f, 3.0f, 0, 15.0f, 1, 1,
                        -1, 0);

        for (puff = 0; puff < 20; puff++) {
            float radius, angle;
            int color1, color2, life;
            __builtin_memcpy(scratch, quartu_square_prop_debris_kinds, 12);
            angle = random_float_between(moby->rot.z, DEG(90));
            radius = FastCos(angle);
            radius *= random_float_between(-3.0f, 3.0f);
            offset.f[0] = radius;
            angle = random_float_between(moby->rot.z, DEG(90));
            radius = FastSin(angle);
            radius *= random_float_between(-3.0f, 3.0f);
            offset.f[1] = radius;
            offset.f[2] = 0.0f;
            FastVecAdd(&offset, &offset, &moby->pos);
            offset.f[2] += random_float_between(1.0f, 5.5f);
            FastVecSub(&delta, &center, &offset);
            velocity.q = delta.q;
            vec_scale_to_length(&velocity, &velocity, g_frame_time * 5.0f);
            add_vectors(&delta, &velocity, &push);
            factor = random_float_between(0.75f, 1.25f);
            FastVecScale(&velocity, &velocity, factor);
            factor = random_float_between(0.25f, 1.0f);
            color1 = tween_color(factor, 0x7f000000, 0x7f182030);
            factor = random_float_between(0.5f, 1.0f);
            color2 = tween_color(factor, 0, 0x5f5f5f);
            factor = random_float_between(1.0f, 3.0f) * 210000.0f;
            life = scale_ticks(180);
            pick = random_integer_below(3);
            debris = spawn_debris_particle(&offset, &velocity, color1, color2, factor, life, scratch[pick]);
            if (debris != 0) {
                *(float *)((char *)debris + 44) = moby->pos.z - 0.5f /* the ground */;
            }
        }
        SetDeathBits(moby, 0, -1);
        DeleteMoby(moby);
    } else {
        moby->hit_slot = MOBY_NO_HIT;
        if (moby->state != PROP_STARTS) {
            return;
        }
        moby->draw_dist = 128;
        moby->update_dist = 255;
        moby->state = PROP_STANDS;
        if (ULTRAMECHS_DESTROYED) {
            u16 save_id = moby->save_id;
            if ((*(s32 *)(level_moby_killed + (((s16)save_id >> 5) * 4) + g_current_level_index * 256) >>
                 (save_id & 31)) &
                1) {
                DeleteMoby(moby);
            }
        }
    }
}

/* ---- Construction arm (221) ---- */

enum ArmState {
    ARM_STARTS = 0,
    ARM_WAITS = 1,
    ARM_TURNS = 2,
    ARM_GOES_DOWN = 3,
    ARM_WORKS = 4,
    ARM_GOES_UP = 5,
    ARM_BREAKS = 6
};

/* Animations: 1 to 3 for one side and 3 to 5 for the other. */
#define ARM_ANIM_DOWN(side) ((side) * 2 + 1)
#define ARM_ANIM_WORK(side) ((side) * 2 + 2)
#define ARM_ANIM_UP(side) ((side) * 2 + 3)

typedef struct ArmVars {
    JointTurn turn; /* 0x00 of its joint 0 */
    s16 timer; /* 0x80 */
    s16 side; /* 0x82 0 or 1 */
    f32 yaw; /* 0x84 */
    f32 yaw_velocity; /* 0x88 */
    f32 target_yaw; /* 0x8C */
    f32 spark_yaw; /* 0x90 where most of its sparks fly to */
} ArmVars;

extern int truncate_float_to_s32(float);

extern int quartu_moby_groups[]; /* a list of numbers for each group; the last one has the sign bit */
extern float g_frame_time_sq MACRO_ADDR;
extern float quartu_zero_vec[] MACRO_ADDR;
extern float g_frame_scale_sq SDATA(g_frame_scale_sq);
extern float construction_arm_wait_min SDATA(construction_arm_wait_min); /* 2 seconds */
extern float construction_arm_wait_max SDATA(construction_arm_wait_max); /* 20 */
extern float construction_arm_puff_speed SDATA(construction_arm_puff_speed); /* 10 a second */
extern int construction_arm_puff_life_min SDATA(construction_arm_puff_life_min); /* 60 ticks */
extern int construction_arm_puff_life_max SDATA(construction_arm_puff_life_max); /* 120 */
extern int construction_arm_puff_color SDATA(construction_arm_puff_color);

/* Works at a random time: turns a little, goes down to one side, makes sparks, and goes up again. Eight stand around
   each place, and only one of the eight works at a time. Any hit breaks it into three pieces and bolts. */
void construction_arm_update(char *moby) {
    struct Moby *m = (struct Moby *)moby;
    ArmVars *vars = (ArmVars *)m->pvars;
    int hit = 0;
    int number;
    HitMessage *message;

    if (m->state != ARM_BREAKS) {
        message = MobyGetHitMessage(m, HIT_FROM_MOBY, 0);
        if (message != 0 && 0.0f < message->damage) {
            hit = 1;
        }
        if (hit) {
            m->state = ARM_BREAKS;
        }
    }
    if (m->state != ARM_STARTS) {
        float g = g_frame_scale_sq;
        float v = vars->yaw;
        float stiffness = g * 0.03f;
        float damping = g * 0.3f;
        vars->turn.yaw = v;
        update_joint_turn(moby, &vars->turn, 0, stiffness, damping);
    }
    switch (m->state) {
        case ARM_STARTS: {
            float wait_min = scale_frames(construction_arm_wait_min * 60.0f);
            float wait_max = scale_frames(construction_arm_wait_max * 60.0f);
            int d = truncate_float_to_s32(random_float_between(wait_min, wait_max));
            vars->timer = d;
            vars->yaw = 0;
            vars->side = 0;
            vars->yaw_velocity = 0;
            m->update_dist = 255;
            m->state = ARM_WAITS;
            break;
        }
        case ARM_WAITS: {
            int alone;
            int others_at_work;
            if (!FastDecTimer(&vars->timer)) {
                break;
            }
            if (!(fast_vec_dist(quartu_camera_pos, &m->pos) < 42.0f)) {
                break;
            }
            {
                alone = 1;
                if (m->group != MOBY_NO_GROUP /* it has a group */) {
                    int group_list = quartu_moby_groups[m->group];
                    others_at_work = 0;
                    if (group_list == 0) {
                        break;
                    }
                    {
                        int base = quartu_mobys;
                        unsigned short *list = (unsigned short *)group_list;
                        for (;;) {
                            struct Moby *other;
                            int entry;
                            number = *list;
                            entry = number;
                            number &= 32767;
                            other = (struct Moby *)((number << 8) + base);
                            if ((signed char)other->state >= 0 && other->oclass == m->oclass &&
                                other->state != ARM_WAITS) {
                                others_at_work++;
                            }
                            list++;
                            if ((entry << 16) < 0) {
                                break;
                            }
                        }
                    }
                    if (others_at_work != 0) {
                        vars->timer = scale_ticks(60);
                        alone = 0;
                    }
                }
            }
            if (!alone) {
                break;
            }
            vars->target_yaw = random_float_between(-DEG(12), DEG(12));
            m->state = ARM_TURNS;
            break;
        }
        case ARM_TURNS: {
            int r = random_int_between(0, 1);
            vars->side = r;
            if (FastDiffRots(vars->yaw, vars->target_yaw) < DEG(0.5)) {
                int seq = ARM_ANIM_DOWN(vars->side);
                int ticks = scale_ticks(6);
                MobyBlendAnimation(m, seq, 0, ticks);
                m->state = ARM_GOES_DOWN;
            }
            vars->yaw = SpringTurn(vars->yaw, vars->target_yaw, &vars->yaw_velocity, g_frame_time_sq * DEG(90),
                                   g_frame_time_sq * DEG(45), g_frame_time * DEG(45));
            break;
        }
        case ARM_GOES_DOWN: {
            if (m->next_seq != ARM_ANIM_DOWN(vars->side)) {
                break;
            }
            if (!(m->anim_flags & MOBY_ANIM_LOOPED)) {
                break;
            }
            vars->timer = scale_ticks(random_int_between(15, 45));
            {
                int seq = ARM_ANIM_WORK(vars->side);
                int ticks = scale_ticks(3);
                MobyBlendAnimation(m, seq, 0, ticks);
            }
            vars->spark_yaw = random_angle_radians();
            m->state = ARM_WORKS;
            break;
        }
        case ARM_WORKS: {
            if (fast_vec_dist(&m->pos, quartu_camera_pos) < 20.0f && random_integer_below(2) == 0 && m->visible != 0) {
                float speed = construction_arm_puff_speed;
                float along = random_float_between(speed / 5.0f, speed);
                float along_step = along * g_frame_time;
                float aside = random_float_between(0.0f, construction_arm_puff_speed / 5.0f);
                float aside_step = aside * g_frame_time;
                float aside_yaw = random_angle_radians();
                float place[4];
                float velocity[4];
                float aside_velocity[4];
                float unused[4];
                float u1;
                float u2;
                float u3;
                float u4;
                u1 = FastCos(vars->spark_yaw);
                velocity[0] = u1 * along_step;
                u2 = FastSin(vars->spark_yaw);
                velocity[1] = u2 * along_step;
                velocity[2] = 0.0f;
                u3 = FastCos(aside_yaw);
                aside_velocity[0] = u3 * aside_step;
                u4 = FastSin(aside_yaw);
                aside_velocity[1] = u4 * aside_step;
                aside_velocity[2] = 0.0f;
                add_vectors(unused, velocity, aside_velocity); /* adds to velocity */
                moby_point_position(m, 1, place);
                {
                    int life_min = scale_ticks(construction_arm_puff_life_min);
                    int life_max = scale_ticks(construction_arm_puff_life_max);
                    int life = random_int_between(life_min, life_max);
                    spawn_spark_particle(place, velocity, construction_arm_puff_color, construction_arm_puff_color,
                                         life, 1, 40000.0f);
                }
            }
            if (!FastDecTimer(&vars->timer)) {
                break;
            }
            {
                int seq = ARM_ANIM_UP(vars->side);
                int ticks = scale_ticks(6);
                MobyBlendAnimation(m, seq, 0, ticks);
            }
            m->state = ARM_GOES_UP;
            break;
        }
        case ARM_GOES_UP: {
            float wait_min;
            float wait_max;
            int ticks;
            if (m->next_seq != ARM_ANIM_UP(vars->side)) {
                break;
            }
            if (!(m->anim_flags & MOBY_ANIM_LOOPED)) {
                break;
            }
            wait_min = scale_frames(construction_arm_wait_min * 60.0f);
            wait_max = scale_frames(construction_arm_wait_max * 60.0f);
            number = truncate_float_to_s32(random_float_between(wait_min, wait_max));
            vars->timer = number;
            ticks = scale_ticks(6);
            MobyBlendAnimation(m, 0, 0, ticks);
            m->state = ARM_WAITS;
            break;
        }
        case ARM_BREAKS:
            Moby_PlaySound(0, 0, m);
            spawn_small_explosion(m, &m->pos, -1, 1.5f, 13.0f);
            spawn_proximity_gated_bolts(m);
            SpawnBreakFragment(m, MOBY_CLASS_CONSTRUCTION_ARM_PIECE_1867, &m->pos, &m->rot, 0, 0, 0.0f, quartu_zero_vec,
                               quartu_zero_vec, quartu_zero_vec);
            SpawnBreakFragment(m, MOBY_CLASS_CONSTRUCTION_ARM_PIECE_1868, &m->pos, &m->rot, 0, 0, 0.0f, quartu_zero_vec,
                               quartu_zero_vec, quartu_zero_vec);
            SpawnBreakFragment(m, MOBY_CLASS_CONSTRUCTION_ARM_PIECE_1869, &m->pos, &m->rot, 0, 0, 0.0f, quartu_zero_vec,
                               quartu_zero_vec, quartu_zero_vec);
            DeleteMoby(m);
            break;
    }
}

/* ---- Helicopter (233) ---- */

enum HelicopterState {
    HELI_STARTS = 0,
    HELI_HIDDEN = 1,
    HELI_FLIES_IN = 2, /* along a path */
    HELI_TO_AREA = 3, /* without one */
    HELI_WAITS = 4, /* nobody is near enough */
    HELI_FIGHTS = 5,
    HELI_RECOILS = 6,
    HELI_BREAKS = 7,
    HELI_DEAD = 64 /* until the hero is not Giant Clank any more */
};

/* MobyTargetInfo.morph: the Morph-o-Ray may change it, and then sets another number: the helicopter goes away. */
#define MORPH_ALLOWED 1

typedef struct HelicopterVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 */
    ColorFade color_fade; /* 0x60 */
    u8 pad_70[96]; /* a Knockback; the code of the helicopter does not use it */
    Manip gun_turn; /* 0xD0 joint 0 */
    Manip gun_tilt; /* 0x110 joint 1 */
    Vec4 step; /* 0x150 how it moved in this frame */
    struct Moby *pilot; /* 0x160 a Blarg Commander */
    struct Moby *shot; /* 0x164 the last one: the gun points at it, and it fires no other */
    s16 shot_timer; /* 0x168 */
    s16 recoil_timer; /* 0x16A */
    f32 bob; /* 0x16C angle */
    f32 speed; /* 0x170 per frame */
    f32 roll_velocity; /* 0x174 */
    f32 pitch_velocity; /* 0x178 */
    f32 turn_velocity; /* 0x17C */
    f32 gun_yaw; /* 0x180 */
    f32 gun_yaw_velocity; /* 0x184 */
    f32 gun_pitch; /* 0x188 */
    f32 gun_pitch_velocity; /* 0x18C */
    s32 after_group; /* 0x190 it comes when this group is dead, -1 none */
    s32 area; /* 0x194 number of the path around the place where it fights */
    f32 wake_sight; /* 0x198 60 */
    f32 fight_sight; /* 0x19C 60 */
    f32 sight; /* 0x1A0 the one that counts now */
    s32 only_giant; /* 0x1A4 it is there only for Giant Clank */
    f32 height; /* 0x1A8 it flies at this height */
    s32 entry_path; /* 0x1AC -1 none: it flies straight to the area */
    s32 wake_cuboid; /* 0x1B0 it comes when the hero is in it, -1 none */
} HelicopterVars;

/* Flies toward `goal`, faster and faster but so that it can stop there, and looks at `look`. Its step is 0.9 of the
   last one and 0.1 of the new one, so it turns slowly. It leans into the way it moves, and stays at its own height. */
void steer_helicopter(struct Moby *moby, Vec4 goal, Vec4 look) {
    Vec4 forward;
    Vec4 origin;
    Vec4 delta;
    HelicopterVars *vars = (HelicopterVars *)moby->pvars;
    float distance;
    float accel;
    float old_speed;
    float limit;
    float facing;
    float angle;
    float along;
    float aside;
    float pitch;
    float roll;
    float braking_distance;
    float speed_sq;
    float twice_accel;

    origin.q = *(VecQuad *)&moby->pos;
    distance = fast_vec_dist(&moby->pos, &goal);
    accel = g_frame_time_sq * 10.0f;
    old_speed = vars->speed;
    speed_sq = old_speed * old_speed;
    twice_accel = accel + accel;
    braking_distance = speed_sq / twice_accel;
    if (distance <= braking_distance) {
        vars->speed = old_speed - accel;
        if (vars->speed < 0.0f) {
            vars->speed = 0.0f;
        }
    } else {
        vars->speed = old_speed + accel;
        limit = g_frame_time * 10.0f;
        if (limit < vars->speed) {
            vars->speed = limit;
        }
    }

    FastVecSub(&delta, &goal, &moby->pos);
    forward.q = delta.q;
    vec_scale_to_length(&forward, &forward, vars->speed * 0.1f);
    FastVecScale(&delta, &vars->step, 0.9f);
    vars->step.q = delta.q;
    add_vectors(&delta, &vars->step, &forward);
    move_moby_with_sphere_collision(1.0f, 2.0f, moby, &vars->step, 0);
    moby->pos.z = vars->height;
    facing = fast_atan2(look.f[0] - moby->pos.x, look.f[1] - moby->pos.y);
    moby->rot.z = SpringTurn(moby->rot.z, facing, &vars->turn_velocity, 0.01f, 0.3f, 0.1f);
    FastVecSub(&delta, &moby->pos, &origin);
    vars->step.q = delta.q;
    angle = fast_atan2(vars->step.f[0], vars->step.f[1]);
    angle = FastSubRots(angle, moby->rot.z);
    along = FastCos(angle);
    pitch = (vars->speed * DEG(20) * along) / (g_frame_time * 10.0f);
    aside = FastSin(angle);
    roll = (vars->speed * -DEG(20) * aside) / (g_frame_time * 10.0f);
    moby->rot.y = SpringTurn(moby->rot.y, pitch, &vars->pitch_velocity, g_frame_time_sq * DEG(30),
                             g_frame_time_sq * DEG(60), g_frame_time * DEG(45));
    moby->rot.x = SpringTurn(moby->rot.x, roll, &vars->roll_velocity, g_frame_time_sq * DEG(60),
                             g_frame_time_sq * DEG(120), g_frame_time * DEG(90));
}

/* Where a helicopter should fly to in a fight: about 15 metres from its target while another helicopter is nearer to
   it, else 10, and away from others within 10 metres. Writes the place to `out` and returns the yaw to it; when it is
   there already, its own place and the yaw to the target. Those that hide or are dead do not count.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l15/gameplay/entities/0029aff0.c, FUN_L15_002c52b8. */
float compute_helicopter_flocking_steering_point(struct Moby *moby, float *out, TargetLock goal) {
    float away[4];
    float dist;
    float weights;
    int nearest;
    float gap;
    Moby *other;
    dist = vec_distance_xy(&moby->pos, &goal);
    nearest = 1;
    clear_vector(out);
    weights = 0.0f;
    for (other = (Moby *)quartu_updated_mobys; other != 0; other = other->next) {
        if (other == moby) {
            continue;
        }
        if (other->oclass != moby->oclass) {
            continue;
        }
        if (other->state == HELI_HIDDEN || other->state == HELI_DEAD) {
            continue;
        }
        if (vec_distance_xy(&other->pos, &moby->pos) < 10.0f) {
            weights += 6.0f;
            FastVecSub(away, &moby->pos, &other->pos);
            FastVecScale(away, away, 6.0f);
            FastVecAdd(out, out, away);
        }
        if (vec_distance_xy(&other->pos, &goal) < dist) {
            nearest = 0;
        }
    }
    if (nearest == 0) {
        FastVecSub(away, &moby->pos, &goal);
        if (dist < 14.5f) {
            gap = 15.0f;
        } else if (15.5f < dist) {
            gap = -15.0f;
        } else {
            gap = 0.0f;
        }
        weights += 10.0f;
        vec_scale_to_length(away, away, gap * 10.0f);
        FastVecAdd(out, out, away);
        FastVecScale(out, out, 1.0f / weights);
        FastVecAdd(out, out, &moby->pos);
    } else {
        FastVecSub(away, &moby->pos, &goal);
        if (dist < 9.5f) {
            gap = 10.0f;
        } else if (10.5f < dist) {
            gap = -10.0f;
        } else {
            gap = 0.0f;
        }
        weights += 10.0f;
        vec_scale_to_length(away, away, gap * 10.0f);
        FastVecAdd(out, out, away);
        FastVecScale(out, out, 1.0f / weights);
        FastVecAdd(out, out, &moby->pos);
    }
    if (vec_distance_xy(&moby->pos, out) < 1.0f) {
        qcopy(out, &moby->pos);
        return fast_atan2(goal.pos.f[0] - moby->pos.x, goal.pos.f[1] - moby->pos.y);
    }
    return fast_atan2(out[0] - moby->pos.x, out[1] - moby->pos.y);
}

extern LevelPath *quartu_paths[];
extern void process_helicopter_hits(Moby *m);
/* KEPT: its header has another type. */
extern void moby_build_matrix_v(void *, void *) __asm__("func_L00_00251E30");
extern float helicopter_bob_amplitude SDATA(helicopter_bob_amplitude); /* 0.17 */
extern float helicopter_bob_period SDATA(helicopter_bob_period); /* 2 seconds */

/* The helicopters come in waves (after_group), each along its path to the place of the fight. There they keep 10 or 15
   metres from their target and fire a slow spark that follows it. A dead one starts anew when the hero is not Giant
   Clank any more, so the fight can be done again. */
void helicopter_update(Moby *moby) {
    Vec4 old_pos;
    TargetLock lock;
    Vec4 step;
    Vec4 place;
    Vec4 point;
    Vec4 other_point;
    Vec4 gun;
    Vec4 to_goal;
    Vec4 to_goal_level;
    int piece;
    float along;
    Moby *target;
    float done;
    HelicopterVars *vars;
    float length;
    float yaw;
    float angle;

    old_pos.q = *(VecQuad *)&moby->pos;
    vars = (HelicopterVars *)moby->pvars;
    if (vars->pilot == 0) {
        vars->pilot = (Moby *)spawn_blarg_commander((char *)moby);
    }
    if (moby->state != HELI_STARTS && moby->state != HELI_DEAD && vars->only_giant != 0 &&
        HERO->vehicle_mode != HERO_AS_GIANT_CLANK) {
        moby->collision = 0;
        moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & ~MOBY_IS_TARGET & 0xFFFF;
        vars->info.look_range = 0;
        if (vars->pilot != 0) {
            vars->pilot->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        }
        moby->state = HELI_HIDDEN;
        return;
    }
    process_helicopter_hits((char *)moby);
    /* Its target: the nearest one, inside the path round its area when it has one and is not hidden. One further away
       than `sight` does not count. */
    lock.result = LOCK_HERO;
    if (moby->state == HELI_HIDDEN) {
        vars->sight = vars->wake_sight;
        goto near;
    }
    if (vars->area == -1) {
        vars->sight = vars->fight_sight;
    near:
        FindNearestTargetMoby(moby, vars->sight, &lock);
    } else {
        LevelPath *path;
        vars->sight = vars->fight_sight;
        path = quartu_paths[vars->area];
        FindNearestEligibleMoby(vars->fight_sight, moby, &lock, 0, 0, path->points, path->count);
    }
    if (vars->sight < fast_vec_dist(&moby->pos, &lock)) {
        lock.result = LOCK_NONE;
    }
    if (lock.moby == 0) {
        lock.moby = g_hero.moby;
    }
    target = lock.moby;
    if (moby->state != HELI_STARTS && vars->info.morph != MORPH_ALLOWED) {
        if (vars->pilot != 0) {
            DeleteMoby(vars->pilot);
        }
        DeleteMoby(moby);
        return;
    }
    switch (moby->state) {
        /* Once: its values, and the place at the start of its entry path. */
        case HELI_STARTS:
            moby->pos.z += 7.5f;
            moby->shadow_range = 32;
            vars->height = moby->pos.z;
            vars->info.health = 3.0f;
            vars->info.max_health = truncate_float_to_s32(3.0f);
            vars->info.weight = 2;
            vars->info.look_range = 25;
            vars->info.aim_height = 1.0f;
            vars->info.morph = MORPH_ALLOWED;
            vars->info.look_priority = 1;
            vars->info.look_height = 6;
            moby->update_dist = 255;
            moby->draw_dist = 128;
            if (vars->entry_path != -1) {
                LevelPath *path;
                int i;
                path = quartu_paths[vars->entry_path];
                for (i = 0; i < path->count - 2; i++) {
                    path->points[i].w = fast_vec_dist(&path->points[i], &path->points[i + 1]);
                }
                *(VecQuad *)&moby->pos = *(VecQuad *)&path->points[0];
            }
            moby->state = HELI_HIDDEN;
            vars->speed = 0.0f;
            vars->roll_velocity = 0.0f;
            vars->pitch_velocity = 0.0f;
            vars->turn_velocity = 0.0f;
            vars->fight_sight = 60.0f;
            AttachManipulator((char *)moby, 0, &vars->gun_turn);
            AttachManipulator((char *)moby, 1, &vars->gun_tilt);
            moby->scale *= 0.5f;
            if (vars->pilot != 0) {
                vars->pilot->update_dist = 0;
                vars->pilot->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                vars->pilot->scale *= 0.5f;
            }
            moby->collision = 0;
            moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & ~MOBY_IS_TARGET & 0xFFFF;
            vars->info.look_range = 0;
            if (vars->pilot != 0) {
                vars->pilot->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            }
            break;
        /* Comes when the group before it is dead. Without such a group: when it has a target and the hero is in its
           cuboid, or just when it has a target if there is no cuboid. */
        case HELI_HIDDEN:
            if (vars->only_giant != 0 && HERO->vehicle_mode != HERO_AS_GIANT_CLANK) {
                moby->collision = 0;
                moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & ~MOBY_IS_TARGET & 0xFFFF;
                vars->info.look_range = 0;
                if (vars->pilot != 0) {
                    vars->pilot->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                }
                return;
            }
            if (vars->after_group != -1 ||
                (is_point_in_cuboid(&g_hero.motion.pos, vars->wake_cuboid) && lock.result != LOCK_NONE)) {
                if (vars->after_group != -1 && count_active_moby_group_members(vars->after_group, HELI_DEAD)) {
                    break;
                }
                moby->collision = moby->pclass->collision;
                moby->flags = (moby->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM)) | MOBY_IS_TARGET;
                vars->info.look_range = 25;
                if (vars->entry_path != -1) {
                    moby->state = HELI_FLIES_IN;
                } else {
                    moby->state = HELI_TO_AREA;
                }
            } else {
                if (vars->wake_cuboid != -1) {
                    break;
                }
                if (lock.result == LOCK_NONE) {
                    break;
                }
                moby->collision = moby->pclass->collision;
                moby->flags = (moby->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM)) | MOBY_IS_TARGET;
                vars->info.look_range = 25;
                if (vars->entry_path != -1) {
                    moby->state = HELI_FLIES_IN;
                } else {
                    moby->state = HELI_TO_AREA;
                }
            }
            if (vars->pilot != 0) {
                vars->pilot->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
            }
            break;
        /* Finds the nearest place on the path and flies to the one 2 metres further on. The points are about as far
           apart as the first two (points[0].w), so that number stands for all pieces. From the last 8 points on it
           looks at its target and not along the path. */
        case HELI_FLIES_IN: {
            LevelPath *path;
            path = quartu_paths[vars->entry_path];
            find_nearest_path_point(path, &moby->pos, &place, &piece, &along, 0, 999.0f, 5.0f, 0.0f);
            done = IntToFloat(piece) * path->points[0].w + along + 2.0f;
            if (fast_vec_dist(&moby->pos, &path->points[path->count - 1]) <=
                vars->speed * vars->speed / (g_frame_time_sq * 10.0f + g_frame_time_sq * 10.0f)) {
                vars->speed -= g_frame_time_sq * 10.0f;
                if (vars->speed < 0.0f) {
                    vars->speed = 0.0f;
                }
            } else {
                vars->speed += g_frame_time_sq * 10.0f;
                if (g_frame_time * 10.0f < vars->speed) {
                    vars->speed = g_frame_time * 10.0f;
                }
            }
            piece = truncate_float_to_s32(done / path->points[0].w);
            along = (done - IntToFloat(piece) * path->points[0].w) / path->points[0].w;
            if (piece >= path->count - 1) {
                piece = path->count - 2;
                along = 1.0f;
            }
            FastVecSub(&place, &path->points[piece + 1], &path->points[piece]);
            FastVecScale(&place, &place, along);
            FastVecAdd(&place, &place, &path->points[piece]);
            if (vec_distance_xy(&path->points[path->count - 1], &moby->pos) < 1.0f ||
                point_in_path_xy(&moby->pos, quartu_paths[vars->area]->points, quartu_paths[vars->area]->count)) {
                if (lock.result != LOCK_NONE) {
                    moby->state = HELI_FIGHTS;
                    vars->shot_timer = 0;
                } else {
                    moby->state = HELI_WAITS;
                }
            }
            if (piece + 1 < path->count - 8) {
                yaw = fast_atan2(path->points[piece + 1].x - moby->pos.x, path->points[piece + 1].y - moby->pos.y);
                moby->rot.z = SpringTurn(moby->rot.z, yaw, &vars->turn_velocity, 0.01f, 0.3f, 0.1f);
            } else {
                yaw = fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y);
                moby->rot.z = SpringTurn(moby->rot.z, yaw, &vars->turn_velocity, 0.01f, 0.3f, 0.1f);
            }
            FastVecSub(&step, &place, &moby->pos);
            length = FastVecLength(&step);
            if (vars->speed < length) {
                length = vars->speed;
            }
            vec_scale_to_length(&step, &step, length);
            FastVecAdd(&moby->pos, &moby->pos, &step);
            {
                float way;
                float pitch;
                float roll;
                way = FastSubRots(fast_atan2(step.f[0], step.f[1]), moby->rot.z);
                pitch = vars->speed * DEG(20) * FastCos(way) / (g_frame_time * 10.0f);
                roll = vars->speed * -DEG(20) * FastSin(way) / (g_frame_time * 10.0f);
                moby->rot.y = SpringTurn(moby->rot.y, pitch, &vars->pitch_velocity, g_frame_time_sq * DEG(30),
                                         g_frame_time_sq * DEG(60), g_frame_time * DEG(45));
                moby->rot.x = SpringTurn(moby->rot.x, roll, &vars->roll_velocity, g_frame_time_sq * DEG(60),
                                         g_frame_time_sq * DEG(120), g_frame_time * DEG(90));
            }
            break;
        }
        /* Flies to the height of 7.5 above its target. Fights, or waits, from the border of the area on. */
        case HELI_TO_AREA: {
            LevelPath *path;
            int i;
            float best = 9999.999f; /* BUG: never set, so this takes the last corner of the area, not the nearest */
            path = quartu_paths[vars->area];
            step.q = *(VecQuad *)&target->pos;
            i = 0;
            if (i < path->count) {
                Vec4 *p = path->points;
                Vec4 *next = p;
                do {
                    if (vec_distance_xy(p, &moby->pos) < best) {
                        step.q = *(VecQuad *)next;
                    }
                    i++;
                    next++;
                    p++;
                } while (i < path->count);
            }
            step.f[2] = target->pos.z + 7.5f;
            place.q = *(VecQuad *)&target->pos;
            steer_helicopter(moby, step, place);
            if (vec_distance_xy(&step, &moby->pos) < 1.0f || point_in_path_xy(&moby->pos, path->points, path->count)) {
                if (lock.result != LOCK_NONE) {
                    moby->state = HELI_FIGHTS;
                    vars->shot_timer = 0;
                } else {
                    moby->state = HELI_WAITS;
                }
            }
            break;
        }
        /* Stays in place and turns to the hero until it has a target. */
        case HELI_WAITS: {
            LevelPath *path;
            path = quartu_paths[vars->area];
            step.q = *(VecQuad *)&moby->pos;
            place.q = *(VecQuad *)&target->pos;
            steer_helicopter(moby, step, place);
            if (lock.result == LOCK_NONE) {
                break;
            }
            if (point_in_path_xy(&moby->pos, path->points, path->count)) {
                moby->state = HELI_FIGHTS;
                vars->shot_timer = 0;
            } else {
                moby->state = HELI_TO_AREA;
            }
            break;
        }
        /* Flies round its target and fires one spark at a time, at least 60 ticks after the last. */
        case HELI_FIGHTS:
            moby_point_position(moby, 0, &place);
            if (lock.result != LOCK_NONE) {
                compute_helicopter_flocking_steering_point(moby, step.f, lock);
                point.q = *(VecQuad *)&target->pos;
                steer_helicopter(moby, step, point);
                if (FastDecTimer(&vars->shot_timer) && vars->shot == 0) {
                    vars->shot_timer = scale_ticks(60);
                    qcopy(&other_point, &lock);
                    FastVecSub(&point, &other_point, &place);
                    vec_set_length_xy(&point, &point, g_frame_time * 6.0f);
                    point.i[2] = 0;
                    vars->shot = (Moby *)spawn_homing_spark_projectile((char *)&point, (char *)&place, (int)moby,
                                                                       scale_ticks(240), lock.pos.f[2]);
                }
            } else {
                point.q = *(VecQuad *)&moby->pos;
                other_point.q = *(VecQuad *)&target->pos;
                steer_helicopter(moby, point, other_point);
                moby->state = HELI_WAITS;
            }
            break;
        /* Pushed back by a hit. Then it goes on with the state in Moby.command. */
        case HELI_RECOILS:
            if (FastDecTimer(&vars->recoil_timer)) {
                moby->state = moby->command;
                break;
            }
            vars->speed -= g_frame_time_sq * 4.0f;
            if (vars->speed < 0.0f) {
                vars->speed = 0.0f;
            }
            step.f[0] = FastCos(moby->rot.z) * -vars->speed;
            step.f[1] = FastSin(moby->rot.z) * -vars->speed;
            step.f[2] = 0.0f;
            FastVecAdd(&moby->pos, &moby->pos, &step);
            {
                float way;
                float pitch;
                float roll;
                way = FastSubRots(fast_atan2(step.f[0], step.f[1]), moby->rot.z);
                pitch = vars->speed * DEG(20) * FastCos(way) / (g_frame_time * 10.0f);
                roll = vars->speed * -DEG(20) * FastSin(way) / (g_frame_time * 10.0f);
                moby->rot.y = SpringTurn(moby->rot.y, pitch, &vars->pitch_velocity, g_frame_time_sq * DEG(30),
                                         g_frame_time_sq * DEG(60), g_frame_time * DEG(45));
                moby->rot.x = SpringTurn(moby->rot.x, roll, &vars->roll_velocity, g_frame_time_sq * DEG(60),
                                         g_frame_time_sq * DEG(120), g_frame_time * DEG(90));
            }
            break;
        /* The pilot falls out, it explodes and gives its bolts. */
        case HELI_BREAKS: {
            int i;
            step.q = 0;
            angle = random_angle_radians();
            moby_point_position(moby, 4, &place);
            /* BUG: four places around it that nothing uses */
            for (i = 0; i < 4; i++) {
                point.f[0] = FastCos(angle) * 1.5f;
                point.f[1] = FastSin(angle) * 1.5f;
                point.i[2] = 0;
                angle = FastAddRots(angle, DEG(90));
                add_vectors(&other_point, &point, &place);
            }
            moby_point_position(moby, 5, &point);
            if (vars->pilot != 0) {
                start_blarg_commander_knockback(moby, (struct Moby *)vars->pilot);
                vars->pilot = 0;
            }
            spawn_explosion(moby, &step, &moby->pos, 0.0f, 0.0f, 20, 3, 4, 4.0f, 2.0f, 100000.0f, 3.0f, 2, 15.0f, 1, 1,
                            -1, 0);
            SetDeathBits(moby, 512, -1);
            DetachManipulator(moby, &vars->gun_turn);
            DetachManipulator(moby, &vars->gun_tilt);
            moby->state = HELI_DEAD;
            return;
        }
        /* It is not saved as dead. When the hero is no longer Giant Clank it starts anew. */
        case HELI_DEAD:
            moby->collision = 0;
            moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & ~MOBY_IS_TARGET & 0xFFFF;
            vars->info.look_range = 0;
            if (vars->pilot != 0) {
                vars->pilot->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
            }
            quartu_current_level_state.collected[(short)moby->save_id] = 0;
            quartu_checkpoint_level_state.collected[(short)moby->save_id] = 0;
            *(int *)(level_moby_killed + (((short)moby->save_id >> 5) * 4 + (g_current_level_index << 8))) &=
                ~(1 << (moby->save_id & 0x1F));
            quartu_session_moby_killed[(short)moby->save_id >> 5] &= ~(1 << (moby->save_id & 0x1F));
            if (HERO->vehicle_mode != HERO_AS_GIANT_CLANK) {
                moby->pos.z = vars->height - 7.5f;
                moby->scale *= 2.0f;
                moby->state = HELI_STARTS;
            }
            return;
    }
    if (moby->visible != 0 && fast_vec_dist(&moby->pos, quartu_camera_pos) < 40.0f) {
        set_ground_height_band(moby);
    }
    /* It cannot go up or down faster than 10 metres a second. */
    if (moby->state != HELI_HIDDEN) {
        float dz = absolute_float(moby->pos.z - old_pos.f[2]);
        float limit = g_frame_time * 10.0f;
        if (limit < dz) {
            if (old_pos.f[2] < moby->pos.z) {
                moby->pos.z = old_pos.f[2] + limit;
            } else {
                moby->pos.z = old_pos.f[2] - limit;
            }
        }
    }
    /* Up and down in the air. */
    {
        float z = moby->pos.z - helicopter_bob_amplitude * FastCos(vars->bob);
        float arg = helicopter_bob_period * 60.0f;
        moby->pos.z = z;
        vars->bob = FastAddRots(vars->bob, DEG(360) / scale_frames(arg));
    }
    moby->pos.z += helicopter_bob_amplitude * FastCos(vars->bob);
    /* The pilot sits in it. */
    if (vars->pilot != 0) {
        *(VecQuad *)&vars->pilot->pos = *(VecQuad *)&moby->pos;
        *(VecQuad *)&vars->pilot->rot = *(VecQuad *)&moby->rot;
        MobyAnimAdvance(vars->pilot);
        ((void (*)(void *))moby_build_matrix_v)(vars->pilot);
        vars->pilot->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
    }
    /* The gun points at the target, or at its spark while that flies. */
    if (vars->shot == 0 || vars->shot->oclass != MOBY_CLASS_HELICOPTER_SPARK || vars->shot->state == MOBY_FREE ||
        vars->shot->state == MOBY_DELETED) {
        moby_point_position(moby, 0, &gun);
        FastVecSub(&to_goal_level, &lock.pos, &gun);
        to_goal.q = to_goal_level.q;
        matrix_from_basis_rows(&step, &moby->rot_row0);
        transform_vector(&to_goal, &to_goal, &step);
        yaw = fast_atan2(to_goal.f[0], to_goal.f[1]);
        vars->gun_yaw = SpringTurn(vars->gun_yaw, yaw, &vars->gun_yaw_velocity, g_frame_time_sq * DEG(360),
                                   g_frame_time_sq * DEG(720), g_frame_time * DEG(360));
        yaw = fast_atan2(vector_length_xy(&to_goal), to_goal.f[2]);
        vars->gun_pitch = SpringTurn(vars->gun_pitch, -yaw, &vars->gun_pitch_velocity, g_frame_time_sq * DEG(180),
                                     g_frame_time_sq * DEG(360), g_frame_time * DEG(90));
        build_axis_rotation_quaternion(&vars->gun_turn.quat, 2, vars->gun_yaw);
        build_axis_rotation_quaternion(&vars->gun_tilt.quat, 2, vars->gun_pitch);
        vars->shot = 0;
    } else {
        moby_point_position(moby, 0, &gun);
        FastVecSub(&to_goal_level, &vars->shot->pos, &gun);
        to_goal.q = to_goal_level.q;
        matrix_from_basis_rows(&step, &moby->rot_row0);
        transform_vector(&to_goal, &to_goal, &step);
        yaw = fast_atan2(to_goal.f[0], to_goal.f[1]);
        vars->gun_yaw = SpringTurn(vars->gun_yaw, yaw, &vars->gun_yaw_velocity, g_frame_time_sq * DEG(360),
                                   g_frame_time_sq * DEG(720), g_frame_time * DEG(360));
        yaw = fast_atan2(vector_length_xy(&to_goal), to_goal.f[2]);
        vars->gun_pitch = SpringTurn(vars->gun_pitch, -yaw, &vars->gun_pitch_velocity, g_frame_time_sq * DEG(180),
                                     g_frame_time_sq * DEG(360), g_frame_time * DEG(90));
        build_axis_rotation_quaternion(&vars->gun_turn.quat, 2, vars->gun_yaw);
        build_axis_rotation_quaternion(&vars->gun_tilt.quat, 2, vars->gun_pitch);
    }
}

/* Takes the damage of a hit, and lets it recoil for a second: it leans away from the hit and drifts back. */
void process_helicopter_hits(Moby *moby) {
    int result;
    float damage;
    int response;
    HelicopterVars *vars;
    HitMessage *hit;
    float away_yaw, from_front, pitch, roll;
    vars = (HelicopterVars *)moby->pvars;
    damage = 0.0f;
    hit = MobyGetHitMessage(moby, HIT_HURTS_ENEMIES, 0);
    response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (result != HIT_RESULT_NONE && moby->state != HELI_BREAKS && moby->state != HELI_DEAD) {
        float health_left = vars->info.health - damage;
        vars->info.health = health_left;
        if (response == HIT_KILLS || health_left <= 0.0f) {
            moby->state = HELI_BREAKS;
        } else if (response != HIT_IGNORED) {
            vars->color_fade.color[0] = 180;
            StartColorFade(moby, &vars->color_fade);
            if (hit->push.f[3] == HIT_PUSH_MARK && moby->state != HELI_RECOILS) {
                away_yaw = fast_atan2(moby->pos.x - hit->place.f[0], moby->pos.y - hit->place.f[1]);
                from_front = FastSubRots(away_yaw, moby->rot.z);
                pitch = FastCos(from_front) * DEG(5);
                roll = FastSin(from_front) * -DEG(20);
                if (absolute_float(moby->rot.x) < absolute_float(roll)) {
                    moby->rot.x = roll;
                    vars->roll_velocity = 0.0f;
                }
                if (absolute_float(moby->rot.y) < absolute_float(pitch)) {
                    moby->rot.y = pitch;
                    vars->pitch_velocity = 0.0f;
                }
                vars->speed = g_frame_time * 4.0f;
                vars->recoil_timer = scale_ticks(60);
                moby->command = moby->state; /* it goes back to that */
                moby->state = HELI_RECOILS;
            }
        }
    }
    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->color_fade);
}

/* ---- Ultra-Mech (491) ---- */

enum MechState {
    MECH_STARTS = 0,
    MECH_HIDDEN = 1,
    MECH_FLIES_IN = 2, /* along a path, with its jets */
    MECH_JUMPS = 3, /* to a point of one of its two jump paths */
    MECH_STANDS = 4,
    MECH_FIRES = 5,
    MECH_PAUSES = 6,
    MECH_WALKS = 7, /* to its target */
    MECH_PUNCHES = 8,
    MECH_THROWN = 9, /* by a hit */
    MECH_BREAKS = 10,
    MECH_DEAD = 64 /* until the hero is not Giant Clank any more */
};

enum MechAnim {
    MECH_ANIM_STAND = 0,
    MECH_ANIM_WALK = 1,
    MECH_ANIM_PUNCH = 2,
    MECH_ANIM_JUMP = 3,
    MECH_ANIM_FLY = 4,
    MECH_ANIM_LAND = 5,
    MECH_ANIM_RAISE_GUN = 6,
    MECH_ANIM_FIRE = 7,
    MECH_ANIM_THROWN = 8
};

#define MECH_LAND_TICKS 26.0f /* the landing animation should start so long before it touches the ground */
#define MECH_PUNCH_FIRST_FRAME 17.0f /* of MECH_ANIM_PUNCH: the hand hits from here on */
#define MECH_PUNCH_LAST_FRAME 24.0f

/* Two numbers of paths. KEPT: a struct of their own, reached from the start of the variables. */
typedef struct MechJumpPaths {
    s32 number[2];
} MechJumpPaths;

typedef struct UltramechVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 its velocity is that of a jump */
    ColorFade color_fade; /* 0x60 */
    Knockback knock; /* 0x70 */
    MobyWalk walk; /* 0xD0 only fall_speed is used here */
    TargetLock lock; /* 0x120 its result is LOCK_NONE when the target is too far away */
    s32 entry_path; /* 0x170 */
    f32 wake_sight; /* 0x174 90 */
    f32 fight_sight; /* 0x178 60 */
    f32 unk_17C; /* 0x17C 8 in the level file; not read here */
    MechJumpPaths jump_paths; /* 0x180 two ways that it jumps along, in turn; -1 none: it does not jump */
    f32 pause; /* 0x188 seconds between two rounds of shots, 3 */
    s32 unk_18C; /* 0x18C 1 in the level file; not read here */
    u8 pad_190[16];
    Vec4 old_hand; /* 0x1A0 where its hand was in the last frame */
    s32 side; /* 0x1B0 0 or 1, of jump_paths */
    s32 point; /* 0x1B4 of that path */
    f32 sight; /* 0x1B8 the one that counts now */
    f32 turn_velocity; /* 0x1BC */
    s32 timer; /* 0x1C0 */
    s32 shots; /* 0x1C4 in this round */
    s32 was_hit; /* 0x1C8 in this frame */
    s32 after_group; /* 0x1CC it comes when this group is dead, -1 none */
    s32 area; /* 0x1D0 number of the path around the place of the fight, -1 none */
    s32 no_jumps; /* 0x1D4 */
    s32 only_fires; /* 0x1D8 it does not walk, punch or jump on; a hit that throws does not move it */
    s32 wake_cuboid; /* 0x1DC it comes when the hero is in it, -1 none */
    s32 voice; /* 0x1E0 of the jets, -1 none */
    u8 pad_1E4[28];
    Manip size; /* 0x200 makes joint 6 larger */
} UltramechVars;
typedef char ultramech_vars_size[(sizeof(UltramechVars) == 576) ? 1 : -1];

/* The end of a path, reached as the game does: the points start 16 bytes after the path. */
#define PATH_END(path) ((Vec4 *)(path) + (path)->count)

/* Where an Ultra-Mech should walk to: to its target when it is the nearest one, else to about 10 metres from it and
   away from others within 3 metres. Those that hide or are dead count too. Writes the place to `out` and returns the
   yaw to it, or to the target when it is there. */
float compute_ultramech_flocking_steering_point(void *moby_, void *out, float sight) {
    Moby *moby = moby_;
    float away[4];
    TargetLock lock;
    float dist;
    float weights = 0.0f;
    int nearest = 1;
    float gap;
    Moby *other;
    FindNearestTargetMoby(moby, sight, &lock);
    dist = vec_distance_xy(&moby->pos, &lock);
    clear_vector(out);
    for (other = (Moby *)quartu_updated_mobys; other != 0; other = other->next) {
        if (other == moby) {
            continue;
        }
        if (other->oclass != moby->oclass) {
            continue;
        }
        if (vec_distance_xy(&other->pos, &moby->pos) < 3.0f) {
            weights += 6.0f;
            FastVecSub(away, &moby->pos, &other->pos);
            FastVecScale(away, away, 6.0f);
            FastVecAdd(out, out, away);
        }
        if (vec_distance_xy(&other->pos, &lock) < dist) {
            nearest = 0;
        }
    }
    if (nearest == 0) {
        FastVecSub(away, &moby->pos, &lock);
        if (dist < 9.5f) {
            gap = 10.0f;
        } else if (10.5f < dist) {
            gap = -10.0f;
        } else {
            gap = 0.0f;
        }
        weights += 10.0f;
        vec_scale_to_length(away, away, gap * 10.0f);
        FastVecAdd(out, out, away);
        FastVecScale(out, out, 1.0f / weights);
        FastVecAdd(out, out, &moby->pos);
    } else {
        qcopy(out, &lock);
    }
    if (vec_distance_xy(&moby->pos, out) < 1.0f) {
        qcopy(out, &moby->pos);
        return fast_atan2(lock.pos.f[0] - moby->pos.x, lock.pos.f[1] - moby->pos.y);
    }
    return fast_atan2(((float *)out)[0] - moby->pos.x, ((float *)out)[1] - moby->pos.y);
}

extern void process_ultramech_hits_and_update_target(void *);
extern float compute_ultramech_flocking_steering_point(void *, void *, float);

extern float frame_scale MACRO_ADDR;
extern float ultramech_path_horizontal_speed_gp SDATA(ultramech_path_horizontal_speed_gp); /* 12 a second */
extern float ultramech_path_gravity_gp SDATA(ultramech_path_gravity_gp); /* 10 */
extern int l15_ultramech_projectile_duration_frames SDATA(l15_ultramech_projectile_duration_frames); /* 180 */
extern float ultramech_projectile_speed_gp SDATA(ultramech_projectile_speed_gp); /* 30 a second */
extern float ultramech_approach_target_range_gp SDATA(ultramech_approach_target_range_gp); /* 20 */
extern float ultramech_melee_range_gp SDATA(ultramech_melee_range_gp); /* 12 */
extern float ultramech_firing_animation_speed_gp SDATA(ultramech_firing_animation_speed_gp); /* 1 */
extern float ultramech_pieces_forward_speed SDATA(ultramech_pieces_forward_speed); /* -0.045 */
extern float ultramech_pieces_rise_speed SDATA(ultramech_pieces_rise_speed); /* 0.18 */

/* The Ultra-Mechs come in waves like the helicopters, each along its entry path. One fires rounds of 6 rockets. When
   its target is near it walks to it and punches, or it jumps to the next point of its jump paths; a hit makes it jump
   to the other side. An `only_fires` stands and fires until a hit makes it jump, if it has jump paths. */
void ultramech_unlimited_update(Moby *moby) {
    Vec4 vec_a;
    Vec4 vec_b;
    Vec4 vec_c;
    Vec4 push;
    Vec4 shoulder;
    Vec4 hand;
    int piece;
    float along;
    int jets;
    UltramechVars *vars;
    Moby *target;
    int voice;

    jets = 0;
    vars = (UltramechVars *)moby->pvars;
    process_ultramech_hits_and_update_target(moby);
    target = vars->lock.moby;
    /* It is only there while the hero is Giant Clank. */
    if (moby->state != MECH_STARTS && moby->state != MECH_DEAD && hero_vehicle_mode[0] != HERO_AS_GIANT_CLANK) {
        moby->collision = 0;
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        voice = vars->voice;
        if (voice != -1) {
            if (VOICE_ROW(voice)->owner == moby) {
                if (VOICE_ROW(voice)->state != VOICE_FREE) {
                    Sound_StopSlot(voice);
                }
            }
        }
        vars->voice = -1;
        moby->flags &= ~MOBY_IS_TARGET;
        vars->info.look_range = 0;
        moby->state = MECH_HIDDEN;
        return;
    }
    apply_big_head_cheat(moby, 6, &vars->size, 2.5f);
    switch (moby->state) {
        /* Once: its values. Then it hides at the start of its entry path. */
        case MECH_STARTS:
            vars->info.health = 12.0f;
            vars->info.max_health = 12;
            vars->info.weight = 3;
            vars->info.flags |= MOBY_INFO_HARD;
            vars->info.aim_height = 6.0f;
            vars->info.wrench_sound = 0;
            {
                int ff = 255;
                moby->draw_dist = ff;
                moby->update_dist = ff;
            }
            vars->voice = -1;
            vars->turn_velocity = 0.0f;
            vars->wake_sight = 90.0f;
            if (rand() & 1) {
                moby->flags |= MOBY_MIRRORED;
            }
            moby->collision = 0;
            moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & ~MOBY_IS_TARGET & 0xFFFF;
            if (vars->jump_paths.number[0] == -1 || vars->jump_paths.number[1] == -1) {
                vars->no_jumps = 1;
            }
            if (vars->entry_path != -1) {
                *(VecQuad *)&moby->pos = *(VecQuad *)&quartu_paths[vars->entry_path]->points[0];
            }
            moby->state = MECH_HIDDEN;
            if (moby->next_seq != MECH_ANIM_STAND) {
                MobyBlendAnimation(moby, MECH_ANIM_STAND, 0, 5);
            }
            break;
        /* Hidden until the group before it is dead or the hero is in wake_cuboid. Then it flies in when it has a
           target. */
        case MECH_HIDDEN:
            if (vars->after_group != -1 || is_point_in_cuboid(&g_hero.motion.pos, vars->wake_cuboid)) {
                if (vars->after_group != -1 && count_active_moby_group_members(vars->after_group, MECH_DEAD)) {
                    break;
                }
                if (hero_vehicle_mode[0] == HERO_AS_GIANT_CLANK) {
                    moby->collision = moby->pclass->collision;
                    moby->flags = (moby->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM)) | MOBY_IS_TARGET;
                }
            }
            if (vars->lock.result != LOCK_NONE && vars->entry_path != -1) {
                struct Hero *pl = &g_hero;
                if (pl->vehicle_mode == HERO_AS_GIANT_CLANK && (moby->flags & MOBY_IS_TARGET)) {
                    if (vars->area != -1 && !point_in_path_xy(&pl->motion.pos, quartu_paths[vars->area]->points,
                                                              quartu_paths[vars->area]->count)) {
                        moby->collision = 0;
                        moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & ~MOBY_IS_TARGET & 0xFFFF;
                    } else {
                        LevelPath *path;
                        int i;
                        moby->state = MECH_FLIES_IN;
                        if (moby->next_seq != MECH_ANIM_FLY) {
                            MobyBlendAnimation(moby, MECH_ANIM_FLY, 0, scale_ticks(20));
                        }
                        path = quartu_paths[vars->entry_path];
                        for (i = 0; i < path->count - 2; i++) {
                            path->points[i].w = fast_vec_dist(&path->points[i], &path->points[i + 1]);
                        }
                        *(VecQuad *)&moby->pos = *(VecQuad *)&path->points[0];
                        FastVecSub(&vars->info.velocity, PATH_END(path), &moby->pos);
                        vec_set_length_xy(&vars->info.velocity, &vars->info.velocity,
                                          ultramech_path_horizontal_speed_gp * g_frame_time);
                        vars->info.velocity.z = get_jump_rise_speed(&moby->pos, PATH_END(path), 0,
                                                                    ultramech_path_horizontal_speed_gp * g_frame_time,
                                                                    -(ultramech_path_gravity_gp * g_frame_time_sq));
                    }
                }
            }
            break;
        /* As HELI_FLIES_IN, but it keeps its yaw on the last 8 points. */
        case MECH_FLIES_IN: {
            LevelPath *path = quartu_paths[vars->entry_path];
            float speed = g_frame_time * 12.0f;
            float done;
            float length;
            find_nearest_path_point(path, &moby->pos, &vec_b, &piece, &along, 0, 999.0f, 5.0f, 0.0f);
            done = IntToFloat(piece) * path->points[0].w;
            done += along;
            done += 2.0f;
            piece = truncate_float_to_s32(done / path->points[0].w);
            done -= IntToFloat(piece) * path->points[0].w;
            done /= path->points[0].w;
            along = done;
            if (piece >= path->count - 1) {
                float z = probe_ground_height(&moby->pos, 0, 0.5f);
                if (moby->pos.z < z) {
                    moby->pos.z = z;
                }
                moby->state = MECH_STANDS;
                vars->timer = scale_ticks(15);
                break;
            }
            done = fast_vec_dist(&moby->pos, PATH_END(path));
            /* BUG: the way in 26 ticks is speed times 26, not speed divided by it. So the landing animation does not
               start: the state ends about 2 metres before the end of the path. */
            if (done < speed / scale_frames(MECH_LAND_TICKS) && moby->next_seq != MECH_ANIM_LAND) {
                MobyBlendAnimation(moby, MECH_ANIM_LAND, 0, scale_ticks(6));
            }
            FastVecSub(&vec_b, (Vec4 *)path + (piece + 2), (Vec4 *)path + (piece + 1));
            FastVecScale(&vec_b, &vec_b, along);
            FastVecAdd(&vec_b, &vec_b, (Vec4 *)path + (piece + 1));
            if (piece + 1 < path->count - 8) {
                float yaw =
                    fast_atan2(path->points[piece + 1].x - moby->pos.x, path->points[piece + 1].y - moby->pos.y);
                moby->rot.z = SpringTurn(moby->rot.z, yaw, &vars->turn_velocity, 0.01f, 0.3f, 0.1f);
            }
            FastVecSub(&vec_a, &vec_b, &moby->pos);
            length = FastVecLength(&vec_a);
            if (speed < length) {
                length = speed;
            }
            jets = 1;
            vec_scale_to_length(&vec_a, &vec_a, length);
            FastVecAdd(&moby->pos, &moby->pos, &vec_a);
            break;
        }
        /* Flies in an arc to the point, and stands when it lands. */
        case MECH_JUMPS:
            if (moby->next_seq == MECH_ANIM_JUMP && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, MECH_ANIM_FLY, 0, scale_ticks(6));
            }
            FastVecAdd(&moby->pos, &moby->pos, &vars->info.velocity);
            vars->info.velocity.z -= ultramech_path_gravity_gp * g_frame_time_sq;
            if (vars->info.velocity.z < 0.0f) {
                float z;
                qcopy(&vec_a, &moby->pos);
                vec_a.f[2] += 1.0f;
                z = probe_ground_height(&vec_a, 0, 0.5f);
                /* BUG: velocity.z is below 0 here, so it takes away from the way of the fall and does not add to it.
                   The landing animation starts late, or not at all in a fast fall. */
                if (moby->pos.z - z < vars->info.velocity.z * scale_frames(MECH_LAND_TICKS) +
                                          ultramech_path_gravity_gp * g_frame_time_sq * 0.5f *
                                              scale_frames(MECH_LAND_TICKS) * scale_frames(MECH_LAND_TICKS) &&
                    moby->next_seq != MECH_ANIM_LAND) {
                    MobyBlendAnimation(moby, MECH_ANIM_LAND, 0, scale_ticks(6));
                }
                if (moby->pos.z < z) {
                    moby->pos.z = z;
                    moby->state = MECH_STANDS;
                    vars->timer = scale_ticks(15);
                }
            }
            jets = 1;
            break;
        /* Turns to the target. After a short wait it walks to it when it is near, or fires. */
        case MECH_STANDS:
            if (moby->next_seq != MECH_ANIM_STAND && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, MECH_ANIM_STAND, 0, scale_ticks(20));
            }
            if (vars->lock.result != LOCK_NONE) {
                SteerAngleWithVelocity(&moby->rot.z,
                                       fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                       &vars->turn_velocity, g_frame_time_sq * DEG(500), g_frame_time_sq * DEG(500),
                                       g_frame_time * DEG(720));
                if (fast_dec_timer(&vars->timer)) {
                    if (vars->only_fires == 0 &&
                        vec_distance_xy(&moby->pos, &target->pos) < ultramech_approach_target_range_gp) {
                        moby->state = MECH_WALKS;
                        if (moby->next_seq != MECH_ANIM_WALK) {
                            MobyBlendAnimation(moby, MECH_ANIM_WALK, 0, scale_ticks(10));
                        }
                    } else if (vars->only_fires == 0 &&
                               vec_distance_xy(&moby->pos, &target->pos) < ultramech_melee_range_gp) {
                        /* never: that range is the shorter one */
                        moby->state = MECH_PUNCHES;
                        if (moby->next_seq != MECH_ANIM_PUNCH) {
                            MobyBlendAnimation(moby, MECH_ANIM_PUNCH, 0, scale_ticks(10));
                        }
                    } else {
                        moby->state = MECH_FIRES;
                        if (moby->next_seq != MECH_ANIM_RAISE_GUN) {
                            MobyBlendAnimation(moby, MECH_ANIM_RAISE_GUN, 0, scale_ticks(20));
                        }
                        vars->shots = 0;
                    }
                }
            }
            break;
        /* Raises its gun and fires. After 6 rockets it pauses. Between two it walks or jumps, as the comment above
           the function says. */
        case MECH_FIRES:
            if (moby->next_seq == MECH_ANIM_RAISE_GUN && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(moby, MECH_ANIM_FIRE, 0, scale_ticks(5));
                moby->anim_speed = ultramech_firing_animation_speed_gp;
            }
            if (vars->lock.result != LOCK_NONE) {
                int fire = -1;
                SteerAngleWithVelocity(&moby->rot.z,
                                       fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                       &vars->turn_velocity, g_frame_time_sq * DEG(500), g_frame_time_sq * DEG(500),
                                       g_frame_time * DEG(720));
                if (moby->next_seq == MECH_ANIM_FIRE) {
                    if (moby_anim_passes_frame((char *)moby, 0.0f)) {
                        fire = 1;
                    }
                }
                if (fire >= 0) {
                    moby_point_position(moby, 0, &vec_a);
                    FastVecSub(&vec_b, &target->pos, &vec_a);
                    vec_b.f[2] += 0.5f;
                    vec_scale_to_length(&vec_b, &vec_b, ultramech_projectile_speed_gp * g_frame_time);
                    /* BUG: both ways to 0, so the rocket always starts level (assumed: one was a limit below 0). It
                       turns up or down only while it follows Giant Clank. */
                    if (0.0f < vec_b.f[2]) {
                        vec_b.f[2] = 0.0f;
                    }
                    if (vec_b.f[2] < 0.0f) {
                        vec_b.f[2] = 0.0f;
                    }
                    spawn_rocket_with_target(&vec_b, 3.0f, &vec_a, (int)moby, (int)target,
                                             scale_ticks(l15_ultramech_projectile_duration_frames));
                    vec_scale_to_length(&vec_b, &vec_b, 3.0f);
                    add_vectors(&vec_c, &vec_a, &vec_b);
                    spawn_gun_smoke(moby, &vec_a, 0);
                    vars->shots++;
                } else if ((float)vars->shots >= 6.0f && (moby->anim_flags & MOBY_ANIM_LOOPED)) {
                    moby->state = MECH_PAUSES;
                    if (moby->next_seq != MECH_ANIM_STAND) {
                        MobyBlendAnimation(moby, MECH_ANIM_STAND, 0, scale_ticks(10));
                    }
                    vars->timer = truncate_float_to_s32(scale_frames(vars->pause * 60.0f));
                } else if (vars->only_fires == 0 &&
                           vec_distance_xy(&moby->pos, &target->pos) < ultramech_approach_target_range_gp) {
                    moby->state = MECH_WALKS;
                    if (moby->next_seq != MECH_ANIM_WALK) {
                        MobyBlendAnimation(moby, MECH_ANIM_WALK, 0, scale_ticks(10));
                    }
                } else if (vars->only_fires == 0 &&
                           vec_distance_xy(&moby->pos, &target->pos) < ultramech_melee_range_gp) {
                    moby->state = MECH_PUNCHES;
                    if (moby->next_seq != MECH_ANIM_PUNCH) {
                        MobyBlendAnimation(moby, MECH_ANIM_PUNCH, 0, scale_ticks(10));
                    }
                } else if (vars->only_fires == 0 && vec_distance_xy(&moby->pos, &target->pos) > 10.0f &&
                           vars->was_hit != 0 && vars->no_jumps == 0) {
                    moby->state = MECH_JUMPS;
                    vars->timer = 0;
                    vars->side = (vars->side + 1) & 1;
                    if (moby->next_seq != MECH_ANIM_JUMP) {
                        MobyBlendAnimation(moby, MECH_ANIM_JUMP, 0, scale_ticks(20));
                    }
                    FastVecSub(&vars->info.velocity,
                               (Vec4 *)quartu_paths[((MechJumpPaths *)((char *)vars + 384))->number[vars->side]] +
                                   (vars->point + 1),
                               &moby->pos);
                    vec_set_length_xy(&vars->info.velocity, &vars->info.velocity,
                                      ultramech_path_horizontal_speed_gp * g_frame_time);
                    vars->info.velocity.z = get_jump_rise_speed(
                        &moby->pos,
                        (Vec4 *)quartu_paths[((MechJumpPaths *)((char *)vars + 384))->number[vars->side]] +
                            (vars->point + 1),
                        0, ultramech_path_horizontal_speed_gp * g_frame_time,
                        -(ultramech_path_gravity_gp * g_frame_time_sq));
                }
            } else {
                moby->state = MECH_STANDS;
                if (moby->next_seq != MECH_ANIM_STAND) {
                    MobyBlendAnimation(moby, MECH_ANIM_STAND, 0, scale_ticks(20));
                }
            }
            break;
        /* Turns to the target. Jumps on to the next point when the target is within 8. After the pause it fires
           again. */
        case MECH_PAUSES:
            if (vars->lock.result != LOCK_NONE) {
                SteerAngleWithVelocity(&moby->rot.z,
                                       fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                       &vars->turn_velocity, g_frame_time_sq * DEG(500), g_frame_time_sq * DEG(500),
                                       g_frame_time * DEG(720));
                if (vars->only_fires == 0 && vec_distance_xy(&moby->pos, &target->pos) < 8.0f && vars->no_jumps == 0 &&
                    vars->point <
                        quartu_paths[((MechJumpPaths *)((char *)vars + 384))->number[vars->side]]->count - 1) {
                    moby->state = MECH_JUMPS;
                    vars->timer = 0;
                    vars->point++;
                    if (moby->next_seq != MECH_ANIM_JUMP) {
                        MobyBlendAnimation(moby, MECH_ANIM_JUMP, 0, scale_ticks(20));
                    }
                    FastVecSub(&vars->info.velocity,
                               (Vec4 *)quartu_paths[((MechJumpPaths *)((char *)vars + 384))->number[vars->side]] +
                                   (vars->point + 1),
                               &moby->pos);
                    vec_set_length_xy(&vars->info.velocity, &vars->info.velocity,
                                      ultramech_path_horizontal_speed_gp * g_frame_time);
                    vars->info.velocity.z = get_jump_rise_speed(
                        &moby->pos,
                        (Vec4 *)quartu_paths[((MechJumpPaths *)((char *)vars + 384))->number[vars->side]] +
                            (vars->point + 1),
                        0, ultramech_path_horizontal_speed_gp * g_frame_time,
                        -(ultramech_path_gravity_gp * g_frame_time_sq));
                } else if (fast_dec_timer(&vars->timer)) {
                    moby->state = MECH_FIRES;
                    if (moby->next_seq != MECH_ANIM_RAISE_GUN) {
                        MobyBlendAnimation(moby, MECH_ANIM_RAISE_GUN, 0, scale_ticks(20));
                    }
                    vars->shots = 0;
                }
            } else {
                moby->state = MECH_STANDS;
                if (moby->next_seq != MECH_ANIM_STAND) {
                    MobyBlendAnimation(moby, MECH_ANIM_STAND, 0, scale_ticks(20));
                }
            }
            break;
        /* Walks to the target, but not into the others, and punches when it is near. It stands when it can go no
           further. */
        case MECH_WALKS: {
            float yaw = fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y);
            if (vars->lock.result != LOCK_NONE) {
                yaw = compute_ultramech_flocking_steering_point(moby, &vec_b, vars->sight);
                if (vec_distance_xy(&moby->pos, &target->pos) < ultramech_melee_range_gp) {
                    moby->state = MECH_PUNCHES;
                    if (moby->next_seq != MECH_ANIM_PUNCH) {
                        MobyBlendAnimation(moby, MECH_ANIM_PUNCH, 0, scale_ticks(10));
                    }
                }
            } else {
                moby->state = MECH_STANDS;
                if (moby->next_seq != MECH_ANIM_STAND) {
                    MobyBlendAnimation(moby, MECH_ANIM_STAND, 0, scale_ticks(20));
                }
            }
            MobySpringTurn((char *)moby, yaw, &vars->turn_velocity, g_frame_time_sq * DEG(60),
                           g_frame_time_sq * DEG(180), g_frame_time * DEG(180));
            qcopy(&vec_a, &moby->pos);
            FastVecSub(&vec_c, &vec_b, &moby->pos);
            vec_b.q = vec_c.q;
            vec_scale_to_length(&vec_b, &vec_b, g_frame_time * 6.5f);
            add_vectors(&vec_c, &vec_b, &moby->pos);
            if (!move_moby_xy_with_collision_constraints(moby, &vec_a, &vec_b, 2.25f, 1.75f, 0.5f, DEG(30), 1) ||
                /* BUG: `side` is not the number of a path but of one of jump_paths. This tests path 0 or 1. */
                point_in_path_xy(&vec_a, quartu_paths[vars->side]->points, quartu_paths[vars->side]->count)) {
                qcopy(&moby->pos, &vec_a);
                moby->state = MECH_STANDS;
                if (moby->next_seq != MECH_ANIM_STAND) {
                    MobyBlendAnimation(moby, MECH_ANIM_STAND, 0, scale_ticks(12));
                }
            } else {
                *(VecQuad *)&moby->pos = vec_a.q;
            }
            break;
        }
        /* One punch after the other. After each it jumps on when the target is still near, or stands when it is not. */
        case MECH_PUNCHES:
            SteerAngleWithVelocity(&moby->rot.z, fast_atan2(target->pos.x - moby->pos.x, target->pos.y - moby->pos.y),
                                   &vars->turn_velocity, g_frame_time_sq * DEG(500), g_frame_time_sq * DEG(500),
                                   g_frame_time * DEG(720));
            if (moby->anim_flags & MOBY_ANIM_LOOPED) {
                if (vec_distance_xy(&moby->pos, &target->pos) < ultramech_melee_range_gp && vars->no_jumps == 0 &&
                    vars->point <
                        quartu_paths[((MechJumpPaths *)((char *)vars + 384))->number[vars->side]]->count - 1) {
                    moby->state = MECH_JUMPS;
                    vars->timer = 0;
                    vars->point++;
                    if (moby->next_seq != MECH_ANIM_JUMP) {
                        MobyBlendAnimation(moby, MECH_ANIM_JUMP, 0, scale_ticks(20));
                    }
                    FastVecSub(&vars->info.velocity,
                               (Vec4 *)quartu_paths[((MechJumpPaths *)((char *)vars + 384))->number[vars->side]] +
                                   (vars->point + 1),
                               &moby->pos);
                    vec_set_length_xy(&vars->info.velocity, &vars->info.velocity,
                                      ultramech_path_horizontal_speed_gp * g_frame_time);
                    vars->info.velocity.z = get_jump_rise_speed(
                        &moby->pos,
                        (Vec4 *)quartu_paths[((MechJumpPaths *)((char *)vars + 384))->number[vars->side]] +
                            (vars->point + 1),
                        0, ultramech_path_horizontal_speed_gp * g_frame_time,
                        -(ultramech_path_gravity_gp * g_frame_time_sq));
                } else if (ultramech_melee_range_gp < vec_distance_xy(&moby->pos, &target->pos)) {
                    moby->state = MECH_STANDS;
                    if (moby->next_seq != MECH_ANIM_STAND) {
                        MobyBlendAnimation(moby, MECH_ANIM_STAND, 0, scale_ticks(20));
                    }
                }
            } else {
                float frame = get_moby_anim_frame(moby);
                moby_point_position(moby, 1, &hand);
                if (frame >= MECH_PUNCH_FIRST_FRAME && frame <= MECH_PUNCH_LAST_FRAME) {
                    qcopy(&shoulder, &moby->pos);
                    shoulder.f[2] += 0.5f;
                    push.f[0] = FastCos(moby->rot.z);
                    push.f[1] = FastSin(moby->rot.z);
                    push.f[2] = 1.0f;
                    make_hit_descriptor(&vec_a, moby, HIT_FROM_MOBY | 7, 4.0f, &push);
                    coll_sphere_mobys(&hand, 2.5f, COLL_NO_LEVEL | COLL_ONLY_HIT_TAKERS, moby, &vec_a);
                    coll_line(&shoulder, &hand, 0, moby, &vec_a);
                    sweep_line_hits(&shoulder, &hand, &shoulder, &vars->old_hand, moby, &vec_a, 5);
                    Profile_Mark(&shoulder, &hand);
                    qcopy(&vars->old_hand, &hand);
                }
            }
            break;
        /* Thrown by a hit. Then it jumps to its other path, or stands when it has none. */
        case MECH_THROWN: {
            int motion = 0;
            if (vars->only_fires == 0) {
                motion = step_moby_motion(moby, &vars->knock);
            } else {
                moby->anim_speed = 1.0f;
            }
            if ((motion & KNOCK_ANIM_ENDED) || (vars->only_fires != 0 && (moby->anim_flags & MOBY_ANIM_LOOPED))) {
                if (vars->no_jumps == 0) {
                    moby->state = MECH_JUMPS;
                    vars->timer = 0;
                    vars->side = (vars->side + 1) & 1;
                    qcopy(&vec_a, (Vec4 *)quartu_paths[((MechJumpPaths *)((char *)vars + 384))->number[vars->side]] +
                                      vars->point + 1);
                    vec_a.f[2] = probe_ground_height(&vec_a, 0, 0.5f);
                    if (moby->next_seq != MECH_ANIM_JUMP) {
                        MobyBlendAnimation(moby, MECH_ANIM_JUMP, 0, scale_ticks(20));
                    }
                    FastVecSub(&vars->info.velocity, &vec_a, &moby->pos);
                    vec_set_length_xy(&vars->info.velocity, &vars->info.velocity,
                                      ultramech_path_horizontal_speed_gp * g_frame_time);
                    vars->info.velocity.z =
                        get_jump_rise_speed(&moby->pos, &vec_a, 0, ultramech_path_horizontal_speed_gp * g_frame_time,
                                            -(ultramech_path_gravity_gp * g_frame_time_sq));
                } else {
                    moby->state = MECH_STANDS;
                    if (moby->next_seq != MECH_ANIM_STAND) {
                        MobyBlendAnimation(moby, MECH_ANIM_STAND, 0, scale_ticks(20));
                    }
                }
            }
            break;
        }
        /* Falls into pieces. */
        case MECH_BREAKS:
            FastVecScale(&vec_a, &moby->rot_row0, ultramech_pieces_forward_speed * frame_scale);
            vec_a.f[2] += ultramech_pieces_rise_speed * frame_scale;
            SpawnBreakFragment(moby, MOBY_CLASS_ULTRAMECH_PIECE_1610, &moby->pos, &moby->rot, scale_ticks(90), 0,
                               g_frame_time_sq * 12.0f, &vec_a, quartu_zero_vec, quartu_zero_vec);
            SpawnBreakFragment(moby, MOBY_CLASS_ULTRAMECH_PIECE_1611, &moby->pos, &moby->rot, scale_ticks(90), 0,
                               g_frame_time_sq * 12.0f, &vec_a, quartu_zero_vec, quartu_zero_vec);
            SpawnBreakFragment(moby, MOBY_CLASS_ULTRAMECH_PIECE_1612, &moby->pos, &moby->rot, 0, 0, 0.0f,
                               quartu_zero_vec, quartu_zero_vec, quartu_zero_vec);
            spawn_moby_break_fragments(moby, 1961, 1, 1961, 2, 4, 2);
            moby->state = MECH_DEAD;
            return;
        /* Hidden, and not saved as killed, so that it is back in the next fight. */
        case MECH_DEAD:
            moby->collision = 0;
            moby->flags = (moby->flags | (MOBY_HIDDEN | MOBY_NO_ANIM)) & ~MOBY_IS_TARGET & 0xFFFF;
            vars->info.look_range = 0;
            quartu_current_level_state.collected[(short)moby->save_id] = 0;
            quartu_checkpoint_level_state.collected[(short)moby->save_id] = 0;
            *(int *)(level_moby_killed + (((short)moby->save_id >> 5) * 4 + (g_current_level_index << 8))) &=
                ~(1 << (moby->save_id & 0x1F));
            quartu_session_moby_killed[(short)moby->save_id >> 5] &= ~(1 << (moby->save_id & 0x1F));
            if (hero_vehicle_mode[0] != HERO_AS_GIANT_CLANK) {
                moby->state = MECH_STARTS;
            }
            break;
    }
    if (jets) {
        if (voice_is_playing(moby, vars->voice)) {
            goto spawn;
        }
        vars->voice = Moby_PlaySound(7, 4, moby);
    } else {
        voice = vars->voice;
        if (voice != -1) {
            if (VOICE_ROW(voice)->owner == moby) {
                if (VOICE_ROW(voice)->state != VOICE_FREE) {
                    Sound_StopSlot(voice);
                }
            }
        }
        vars->voice = -1;
    }
    /* The smoke and flames of its jets, while it flies. */
    if (jets) {
        int i;
        int j;
        int next;
    spawn:
        for (i = 0; i < 10; i = next) {
            next = i + 1;
            for (j = 2; j < 6; j++) {
                int is_flame;
                vec_b.q = 0;
                vec_b.f[0] = random_float_between(1.0f, -1.0f) * (g_frame_time * 20.0f);
                vec_b.f[1] = random_float_between(1.0f, -1.0f) * (g_frame_time * 20.0f);
                vec_b.f[2] = random_float_between(0.8f, 1.2f) * (g_frame_time * -20.0f);
                vec_a.q = vec_b.q;
                is_flame = random_integer_below(100) & 1;
                moby_point_position(moby, j, &vec_b);
                transform_vector_by_basis(&vec_a, &vec_a, &moby->rot_row0);
                spawn_growing_particle(&vec_b, &vec_a, is_flame ? 0x400F0F7F /* red */ : 0x407F7F7F /* grey */,
                                       0x272727, random_float_between(1.5f, 3.0f) * 210000.0f,
                                       scale_ticks(is_flame ? random_int_between(10, 15) : random_int_between(20, 30)));
            }
        }
        /* On the ground: it falls and hits. */
    } else if (moby->state > MECH_HIDDEN && moby->state != MECH_DEAD) {
        float z;
        vars->walk.fall_speed += g_frame_time_sq * 30.0f;
        moby->pos.z -= vars->walk.fall_speed - 2.0f;
        z = probe_ground_height(&moby->pos, 0, 0.5f);
        moby->pos.z -= 2.0f;
        if (moby->pos.z < z) {
            moby->pos.z = z;
            vars->walk.fall_speed = 0.0f;
        }
        /* On the ground it hits all within 2.5 metres in each frame, with a damage of 40 and a push along its yaw. */
        MobySphereHitDirectional((int)moby, 2.5f, &moby->pos, HIT_FROM_MOBY, 40.0f, 1.0f, HIT_KIND_WRENCH, 1, 0);
    }
}

extern float ultramech_hit_check_scale SDATA(ultramech_hit_check_scale);
extern float ultramech_knockback_gravity_gp SDATA(ultramech_knockback_gravity_gp);
extern float ultramech_knockback_horizontal_speed_gp SDATA(ultramech_knockback_horizontal_speed_gp);
extern float ultramech_knockback_vertical_speed_gp SDATA(ultramech_knockback_vertical_speed_gp);
extern float ultramech_scale SDATA(ultramech_scale);

/* Reads the hits, takes the damage and starts to throw or break it; then finds its target. Hits that the hero sends are
   dropped unless Giant Clank made them, and so are the sparks of the helicopters. Giant Clank's missiles do not throw
   it, and nothing does while it flies in. */
void process_ultramech_hits_and_update_target(void *moby_) {
    Moby *moby = (Moby *)moby_;
    UltramechVars *vars = (UltramechVars *)moby->pvars;
    HitMessage *hit = 0;
    int i;
    Vec4A push;
    Vec4A place;
    int result;
    float damage;
    float yaw;
    int response;
    int radius;

    moby->scale = ultramech_hit_check_scale * moby->pclass->scale;
    damage = 0;
    vars->was_hit = 0;

    for (i = 0; i < HIT_RECORDS; i++) {
        HitMessage *entry = &quartu_moby_hits[i];
        int flags;
        if (entry->target != (char *)moby) {
            continue;
        }
        flags = entry->flags;
        if ((flags & (HIT_FROM_GIANT_CLANK | HIT_BREAKS_METAL)) == 0) {
            continue;
        }
        if (entry->source == (char *)g_hero.moby && (flags & HIT_FROM_GIANT_CLANK) == 0) {
            entry->target = 0;
            continue;
        }
        hit = entry;
        break;
    }

    response = ComputeHitResponse(moby, hit, &vars->info, 0, &result, &damage, 0, HIT_WEIGHT_OF_TARGET);
    if (hit != 0 && result != HIT_RESULT_NONE && moby->state != MECH_BREAKS && moby->state != MECH_DEAD &&
        ((Moby *)hit->source)->oclass != MOBY_CLASS_HELICOPTER_SPARK) {
        float health;
        health = vars->info.health - damage;
        vars->info.health = health;
        if ((u16)hit->source_class == MOBY_CLASS_GIANT_CLANK_MISSILE) {
            response = HIT_FLASHES;
        }
        if (moby->state == MECH_FLIES_IN) {
            response = HIT_FLASHES;
        }
        if (health <= 0.0f) {
            response = HIT_KILLS;
        }

        radius = truncate_float_to_s32(2560.0f); /* 2.5 metres */
        vars->knock.gravity = ultramech_knockback_gravity_gp * g_frame_time_sq;
        vars->knock.radius = radius;
        vars->knock.height = 2.5f;
        vars->knock.drag = 0.0005f;
        vars->knock.flags = 9;
        vars->knock.unk_3D = 0;

        switch (response) {
            case HIT_NOTHING:
                break;
            case HIT_FLASHES:
            case HIT_FLASHES_TARGET:
                vars->was_hit = 1;
                vars->color_fade.color[0] = 250;
                break;
            case HIT_THROWS:
            case HIT_THROWS_UP:
            case HIT_THROWS_FAR:
            case HIT_DROPS:
            case HIT_SHAKES:
            case HIT_SHAKES_UP: {
                Moby *source;
                float seconds = g_frame_time;
                float speed = ultramech_knockback_horizontal_speed_gp * seconds;
                float rise_speed = ultramech_knockback_vertical_speed_gp * seconds;
                float away;
                vars->was_hit = 1;
                vars->knock.speed = speed;
                vars->knock.rise_speed = rise_speed;
                set_knockback_arc(&vars->knock.velocity.f[0], 4.0f, 1.0f);
                vars->knock.top_anim_time = 12.0f;
                vars->knock.land_anim_time = 16.0f;
                source = (Moby *)hit->source;
                away = fast_atan2(moby->pos.x - source->pos.x, moby->pos.y - source->pos.y);
                *(VecQuad *)&push = hit->push.q;
                yaw = away;
                split_hit_push(&push, &yaw, &vars->knock.speed, &vars->knock.rise_speed);
                InitKnockback(moby, &vars->knock, yaw, MECH_ANIM_THROWN, 1, 0);
                Sound_PlayClassSound(0, 0, moby, MOBY_CLASS_BOMB_121);
                moby->state = MECH_THROWN;
                vars->color_fade.color[0] = 120;
                break;
            }
            case HIT_KILLS:
            case HIT_KILLS_AND_THROWS:
                *(VecQuad *)&push = 0;
                moby->flags &= ~MOBY_IS_TARGET;
                moby_point_position(moby, 7, &place);
                spawn_explosion(moby, &push, &place, 0.0f, 0.0f, 20, 6, 32, 16.0f, 8.0f, 9.0f, 4.0f, -1, 32.0f, 1, 16,
                                -1, 0);
                Sound_PlayClassSound(0, 0, moby, MOBY_CLASS_BOMB_121);
                moby->state = MECH_BREAKS;
                vars->color_fade.color[0] = 240;
                SetDeathBits(moby, 512, -1);
                break;
            case HIT_IGNORED:
                break;
        }
        StartColorFade(moby, &vars->color_fade);
    }
    if (hit != 0) {
        hit->target = 0;
    }

    moby->hit_slot = MOBY_NO_HIT;
    StepColorFade(moby, &vars->color_fade);
    moby->scale = moby->pclass->scale * ultramech_scale;
    vars->lock.result = LOCK_HERO;

    if (moby->state == MECH_HIDDEN || vars->area == -1) {
        if (moby->state == MECH_HIDDEN) {
            vars->sight = vars->wake_sight;
        } else {
            vars->sight = vars->fight_sight;
        }
        FindNearestTargetMoby(moby, vars->sight, &vars->lock);
    } else {
        LevelPath *area;
        vars->sight = vars->fight_sight;
        area = quartu_paths[vars->area];
        FindNearestEligibleMoby(vars->sight, moby, &vars->lock, 0, 0, area->points, area->count);
    }

    if (vars->sight < fast_vec_dist(&moby->pos, &vars->lock)) {
        vars->lock.result = LOCK_NONE;
    }
    if (vars->lock.moby == 0) {
        vars->lock.moby = g_hero.moby;
    }
}

/* ---- Parts of the doors that turn (937) ---- */

typedef struct DoorPartVars {
    s32 door; /* 0x00 number of the moby of the door half, -1 none */
} DoorPartVars;

extern float quartu_door_part_turn_speed SDATA(quartu_door_part_turn_speed); /* -180 a second */

/* Four of these stand at each half of a door that swings, and turn while it opens or closes. */
void door_part_update(char *moby) {
    struct Moby *self = (struct Moby *)moby;
    int door_number = ((DoorPartVars *)self->pvars)->door;
    if (door_number != -1) {
        struct Moby *door = (struct Moby *)(door_number * 256 + (int)quartu_mobys_gp);
        DoorVars *door_vars = (DoorVars *)door->pvars;
        int state = door->state;
        float step;
        if (state == DOOR_OPENS) {
            step = quartu_door_part_turn_speed * DEG_TO_RAD * g_frame_time;
            if (door_vars->mirrored != 0) {
                step = -step;
            }
        } else if (state == DOOR_CLOSES) {
            step = quartu_door_part_turn_speed * DEG_TO_RAD * g_frame_time;
            if (door_vars->mirrored == 0) {
                step = -step;
            }
        } else {
            return;
        }
        self->rot.z = FastAddRots(self->rot.z, step);
    }
}

/* ---- Conveyor belt (1250) ---- */

enum BeltState { BELT_STARTS = 0, BELT_RUNS = 3 };

typedef struct BeltVars {
    MobyBlocks blocks; /* 0x00 */
    MobyTargetInfo info; /* 0x20 its velocity is that of the belt */
    MobyRide ride; /* 0x60 for what lies on it */
} BeltVars;

/* Carries what stands on it to its left with 2.5 metres a second. The belt itself does not move, only its animation. */
void conveyor_belt_update(char *moby) {
    struct Moby *belt = (struct Moby *)moby;
    BeltVars *vars = (BeltVars *)belt->pvars;
    if (vars != 0) {
        unsigned char state = belt->state;
        switch (state) {
            case BELT_STARTS: {
                char *velocity = (char *)&vars->info.velocity.x;
                clear_vector(velocity);
                vars->ride.flags |= MOBY_RIDE_FULL_STEP;
                belt->state = BELT_RUNS;
                break;
            }
            case BELT_RUNS:
                belt->anim_speed = 1.3888889f;
                vars->info.velocity.x = FastCos(FastAddRots(belt->rot.z, DEG(90))) * (g_frame_time * 2.5f);
                vars->info.velocity.y = FastSin(FastAddRots(belt->rot.z, DEG(90))) * (g_frame_time * 2.5f);
                vars->info.velocity.z = 0;
                break;
        }
        get_moby_ride_from_poses(&vars->ride, &vars->info.velocity.x, &belt->rot, &belt->rot);
    }
}

/* ---- Poison vessel (1257) ---- */

/* Moby.command of a vessel: it breaks at the end of this frame */
#define POISON_VESSEL_BREAKS 1

enum VesselState { VESSEL_FALLS = 0, VESSEL_RIDES = 1 };

typedef struct VesselVars {
    Vec4 velocity; /* 0x00 per frame */
    struct Moby *belt; /* 0x10 what it lies on */
} VesselVars;

/* Makes a vessel that falls from a place. Returns it, or 0 when there is no free moby. */
char *spawn_poison_vessel(void *unused, void *pos) {
    Moby *moby = (Moby *)CreateMoby(MOBY_CLASS_POISON_VESSEL_1257);
    if (moby != 0) {
        VesselVars *vars = (VesselVars *)moby->pvars;
        struct MobyClass *pclass;
        moby->update_dist = 255;
        moby->draw_dist = 127;
        moby->visible = 1;
        moby->state = VESSEL_FALLS;
        moby->command = 0;
        vars->belt = 0;
        clear_vector(vars);
        qcopy(&moby->pos, pos);
        pclass = moby->pclass;
        moby->collision = pclass->collision;
        moby_build_matrix_v(moby, pclass);
    }
    return (char *)moby;
}

extern CollisionHit quartu_coll_hit; /* what the last test hit */
extern int quartu_coll_hit_moby; /* its .moby */
extern int g_hero_moby;
extern float poison_vessel_fall_accel SDATA(poison_vessel_fall_accel); /* 20 a second, each second */
extern char *quartu_coll_sphere_moby_hits[];

/* Falls until it lies on something that carries it, a conveyor belt, and rides on that. It explodes
   when it touches any other moby, as the hero, when the hero hits it, or when it reaches the ground with more than 9.8
   metres a second. */
void poison_vessel_update(Moby *moby) {
    Vec4 old_pos;
    Vec4 bounce;
    Vec4 v;
    VesselVars *vars = (VesselVars *)moby->pvars;
    int ride = 0;
    unsigned char state;
    int count;
    HitMessage *hit;

    old_pos.q = *(VecQuad *)&moby->pos;
    clear_vector(&bounce);
    if (coll_sphere(&moby->pos, 0.5f, COLL_NO_LEVEL, moby)) {
        if (quartu_coll_hit_moby == 0 || get_moby_ride(quartu_coll_hit_moby) == 0) {
            moby->command = POISON_VESSEL_BREAKS;
        }
    }
    hit = MobyGetHitMessage(moby, HIT_FROM_HERO, 0);
    if (hit != 0 && hit->source != 0 && ((Moby *)hit->source)->oclass != moby->oclass) {
        moby->command = POISON_VESSEL_BREAKS;
    }
    moby->hit_slot = MOBY_NO_HIT;

    state = moby->state;
    switch (state) {
        case VESSEL_FALLS:
            vars->velocity.f[2] = vars->velocity.f[2] - poison_vessel_fall_accel * g_frame_time_sq;
            add_vectors(&v, &moby->pos, vars);
            if (coll_line(&old_pos, &moby->pos, COLL_BOTH_SIDES, moby, 0)) {
                if (quartu_coll_hit.moby != 0 && get_moby_ride(quartu_coll_hit.moby) != 0) {
                    vars->belt = (Moby *)quartu_coll_hit.moby;
                    moby->state = VESSEL_RIDES;
                    vars->velocity.f[2] = 0.0f;
                    *(VecQuad *)&moby->pos = quartu_coll_hit.point.q;
                } else if (quartu_coll_hit.moby == g_hero_moby || vars->velocity.f[2] < g_frame_time * -9.8f) {
                    moby->command = POISON_VESSEL_BREAKS;
                    qcopy(&moby->pos, &quartu_coll_hit.point);
                    reflect_vector(&bounce, vars, &quartu_coll_hit.normal);
                    vec_scale_to_length(&bounce, &bounce, g_frame_time + g_frame_time);
                }
            }
            break;
        case VESSEL_RIDES:
            probe_ground_height(&moby->pos, 0, 0.5f);
            if (vars->belt != 0) {
                Moby *belt = vars->belt;

                if (belt->state == MOBY_FREE || vars->belt->state == MOBY_DELETED) {
                    moby->command = state;
                    vars->belt = 0;
                } else if (quartu_coll_hit_moby != 0) {
                    ride = get_moby_ride(quartu_coll_hit_moby);
                    if (ride != 0) {
                        RotateWithMoby(moby, vars->belt, &moby->pos, &moby->rot, &moby->pos, &moby->rot);
                        FastVecSub(&v, &moby->pos, &old_pos);
                        vars->velocity.q = v.q;
                    }
                }
            }
            if (ride == 0) {
                moby->state = VESSEL_FALLS;
                vars->velocity.f[2] = 0.0f;
                vars->belt = 0;
            }
            break;
    }

    if (moby->command != 0) {
        spawn_explosion(moby, vars, 0, 0.0f, 0.0f, 3, 3, 5, 2.0f, 1.0f, 4.0f, 1.0f, -1, 7.0f, 0, 1, -1, 0);
        Sound_PlayClassSound(0, 0, moby, MOBY_CLASS_BOMB_121);
        count = coll_sphere_mobys(&moby->pos, 2.0f, COLL_BOTH_SIDES, moby, 0);
        v.q = *(VecQuad *)&moby->pos;
        SendRadialMessageToMobys(moby, &v, quartu_coll_sphere_moby_hits, count, 0, HIT_FROM_HERO | HIT_HURTS_HERO,
                                 HIT_KIND_BOMB, 1, 1.0f, 1.0f, 1.0f);
        DeleteMoby(moby);
    }
}

/* ---- Bolt Grabber (1388) ---- */

enum GrabberState { GRABBER_STARTS = 0, GRABBER_LIES = 1, GRABBER_IN_SCENE = 2, GRABBER_TAKEN = 3 };

#define GRABBER_SCENE 5

extern float bolt_grabber_scale_multiplier_gp SDATA(bolt_grabber_scale_multiplier_gp); /* 1 */
extern unsigned char items_acquired_from_21[]; /* row 13 is whether the player has the Bolt Grabber */
extern int quartu_banner_frames_left MACRO_ADDR;
extern int quartu_game_mode MACRO_ADDR;

/* Lies there and turns. When the hero is within 3 metres it plays a scene, and after it the player gets the Bolt
   Grabber, a message and a save. */
void bolt_grabber_update(unsigned char *m) {
    struct Moby *moby = (struct Moby *)m;

    moby->rot.z = FastAddRots(moby->rot.z, g_frame_time * DEG(90));
    moby->scale = moby->pclass->scale * bolt_grabber_scale_multiplier_gp;
    switch (moby->state) {
        case GRABBER_STARTS:
            start_infobot_sparkles((char *)moby);
            if (items_acquired_from_21[13] != 0) {
                DeleteMoby(moby);
                return;
            }
            moby->state = GRABBER_LIES;
            moby->pos.z = moby->pos.z + 1.0f;
            break;
        case GRABBER_LIES:
            draw_reward_lights((char *)moby);
            if (vec_distance_xy(&moby->pos, &g_hero.motion.pos) < 3.0f) {
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                start_scene(GRABBER_SCENE);
                moby->state = GRABBER_IN_SCENE;
            }
            break;
        case GRABBER_IN_SCENE:
            if (quartu_game_mode != GAME_MODE_CUTSCENE) {
                queue_dialogue_message(TEXT_FOUND_BOLT_GRABBER, -1);
                quartu_banner_frames_left = scale_ticks(180);
                grant_inventory_item(ITEM_BOLT_GRABBER, 1);
                memcard_Save(0, -1);
                moby->state = GRABBER_TAKEN;
            }
            break;
        case GRABBER_TAKEN:
            DeleteMoby(moby);
            break;
    }
}

/* ---- What makes the poison vessels (1394) ---- */

enum VesselMakerState { MAKER_STARTS = 0, MAKER_RUNS = 1 };

typedef struct VesselMakerVars {
    int timer; /* 0x00 */
    float first_wait; /* 0x04 seconds until the first one: 2 for one of them and 0 for the other */
} VesselMakerVars;

extern float poison_vessel_spawn_interval SDATA(poison_vessel_spawn_interval); /* 3.5 seconds */
extern char *spawn_poison_vessel(void *, void *);

/* Lets a poison vessel fall every 3.5 seconds. */
void poison_vessel_spawner_update(Moby *moby) {
    VesselMakerVars *vars = (VesselMakerVars *)moby->pvars;
    switch (moby->state) {
        case MAKER_STARTS:
            vars->timer = truncate_float_to_s32(scale_frames(vars->first_wait * 60.0f));
            moby->state = MAKER_RUNS;
            moby->update_dist = 255;
            break;
        case MAKER_RUNS:
            if (fast_dec_timer(&vars->timer)) {
                vars->timer = truncate_float_to_s32(scale_frames(poison_vessel_spawn_interval * 60.0f));
                spawn_poison_vessel(moby, &moby->pos);
            }
            break;
    }
}

/* ---- Water with ripples: drawing ---- */

/* A round sheet of water around the moby: the points of a fixed mesh go up and down in rings, and two layers of a
   texture move over it. ripple_strips_moby_update in shared/electric_water.c starts the larger one; the smaller one
   (moby 1409) has a copy of that function. */

typedef struct UvPair {
    float v[2];
} UvPair;

typedef struct UvPairs {
    UvPair p[2]; /* for each layer how fast it moves in u and v */
} UvPairs;

#define RIPPLE_STRIPS 3 /* the larger mesh is in three parts: 148, 148 and 31 points */
#define RING_POINTS 68 /* the smaller one */

extern int quartu_frame_count MACRO_ADDR;
/* KEPT: shorts, so that the compiler does not take them for small data. They are lists of ints, one for each part. */
extern int ripple_mesh_buffers_vertex_counts[4] SDATA(ripple_mesh_buffers_vertex_counts);
extern int ripple_mesh_buffers_world_vertex_tables[4] SDATA(ripple_mesh_buffers_world_vertex_tables);
extern int ripple_mesh_buffers_scrolled_uv_tables[4] SDATA(ripple_mesh_buffers_scrolled_uv_tables);
extern int ripple_mesh_buffers_colour_tables[4] SDATA(ripple_mesh_buffers_colour_tables);
extern int ripple_mesh_buffers_template_vertex_tables SDATA(ripple_mesh_buffers_template_vertex_tables);
extern int ripple_mesh_buffers_template_uv_tables[7] SDATA(ripple_mesh_buffers_template_uv_tables);
extern int ripple_mesh_buffers_alpha_1_fix SDATA(ripple_mesh_buffers_alpha_1_fix);
extern int ripple_mesh_buffers_effect_texture_id SDATA(ripple_mesh_buffers_effect_texture_id);
extern int ripple_mesh_buffers_vertex_alpha SDATA(ripple_mesh_buffers_vertex_alpha);
extern float ripple_mesh_buffers_radial_wavelength_gp SDATA(ripple_mesh_buffers_radial_wavelength_gp); /* 8 metres */
extern float ripple_mesh_buffers_wave_seconds_gp
    SDATA(ripple_mesh_buffers_wave_seconds_gp); /* 1.14 seconds for a wave */
extern float quartu_ripple_wave_height SDATA(quartu_ripple_wave_height); /* 0.1 */
extern float quartu_ripple_uv_scroll_rate SDATA(quartu_ripple_uv_scroll_rate); /* 0.1 */
extern UvPairs ripple_mesh_buffers_uv_scroll_factors;

/* Draw callback of the larger sheet. The height of a point is a sine of how far it is from the middle. */
void draw_moby_radial_ripple_mesh_buffers(char *moby) {
    struct Moby *m = (struct Moby *)moby;
    RippleVars *vars = (RippleVars *)m->pvars;
    float scroll;
    int r, g, b;
    int color;
    int i, j, uv_buffer_index, uv_vertex_index, draw_buffer_index;

    scroll = IntToFloat(quartu_frame_count) * (quartu_ripple_uv_scroll_rate * g_frame_time);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(ripple_mesh_buffers_effect_texture_id));
    VU1_addGSregister(GS_REG_ALPHA, ((long)ripple_mesh_buffers_alpha_1_fix << 32) | GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    vars->old_phase = vars->phase;
    vars->phase = FastAddRots(vars->phase,
                              360.0f / scale_frames(ripple_mesh_buffers_wave_seconds_gp) * DEG_TO_RAD * g_frame_time);
    get_moby_color(moby, &r, &g, &b);
    color = (ripple_mesh_buffers_vertex_alpha << 24) | (b << 16) | (g << 8) | r;
    for (i = 0; i < RIPPLE_STRIPS; i++) {
        for (j = 0; j < ripple_mesh_buffers_vertex_counts[i]; j++) {
            int *corners = &ripple_mesh_buffers_template_vertex_tables + i;
            float *corner = (float *)(*corners + j * 12);
            float wave = quartu_ripple_wave_height *
                         FastSin(FastAddRots(
                             FastNormalizeAngle(fast_fmod(square_root(corner[0] * corner[0] + corner[1] * corner[1]),
                                                          ripple_mesh_buffers_radial_wavelength_gp) *
                                                DEG(360) / ripple_mesh_buffers_radial_wavelength_gp),
                             vars->phase));
            *(float *)(j * 12 + ripple_mesh_buffers_world_vertex_tables[i]) = corner[0] + m->pos.x;
            *(float *)(j * 12 + ripple_mesh_buffers_world_vertex_tables[i] + 4) = corner[1] + m->pos.y;
            *(float *)(j * 12 + ripple_mesh_buffers_world_vertex_tables[i] + 8) = corner[2] + m->pos.z + wave;
            *(int *)(j * 4 + ripple_mesh_buffers_colour_tables[i]) = color;
        }
    }
    for (i = 0; i < 2; i++) {
        for (uv_buffer_index = 0; uv_buffer_index < RIPPLE_STRIPS; uv_buffer_index++) {
            for (uv_vertex_index = 0; uv_vertex_index < ripple_mesh_buffers_vertex_counts[uv_buffer_index];
                 uv_vertex_index++) {
                UvPairs uv_scroll_factors = ripple_mesh_buffers_uv_scroll_factors;
                *(float *)(uv_vertex_index * 8 + ripple_mesh_buffers_scrolled_uv_tables[uv_buffer_index]) =
                    *(float *)(uv_vertex_index * 8 + ripple_mesh_buffers_template_uv_tables[uv_buffer_index]) +
                    fast_fmod(scroll * uv_scroll_factors.p[i].v[0], 1.0f);
                *(float *)(uv_vertex_index * 8 + ripple_mesh_buffers_scrolled_uv_tables[uv_buffer_index] + 4) =
                    *(float *)(uv_vertex_index * 8 + ripple_mesh_buffers_template_uv_tables[uv_buffer_index] + 4) +
                    fast_fmod(scroll * uv_scroll_factors.p[i].v[1], 1.0f);
            }
        }
        queue_strip_vu_state();
        for (draw_buffer_index = 0; draw_buffer_index < RIPPLE_STRIPS; draw_buffer_index++) {
            draw_env_overlay_mesh(ripple_mesh_buffers_vertex_counts[draw_buffer_index],
                                  ripple_mesh_buffers_world_vertex_tables[draw_buffer_index],
                                  ripple_mesh_buffers_colour_tables[draw_buffer_index],
                                  (void *)ripple_mesh_buffers_scrolled_uv_tables[draw_buffer_index], 1);
        }
    }
}

extern float ripple_mesh_world_vertices[];
extern float ripple_mesh_template_vertices[];
extern int ripple_mesh_colours[];
extern float ripple_mesh_template_uvs[][2];
extern float ripple_mesh_scrolled_uvs[][2];

extern UvScrollFactors ripple_mesh_uv_scroll_factors;
extern int ripple_mesh_vertex_counts[1] SDATA(ripple_mesh_vertex_counts);
extern int ripple_mesh_world_vertex_tables[1] SDATA(ripple_mesh_world_vertex_tables);
extern int ripple_mesh_scrolled_uv_tables[1] SDATA(ripple_mesh_scrolled_uv_tables);
extern int ripple_mesh_colour_tables[1] SDATA(ripple_mesh_colour_tables);
extern int ripple_mesh_alpha_1_fix SDATA(ripple_mesh_alpha_1_fix);
extern int ripple_mesh_effect_texture_id SDATA(ripple_mesh_effect_texture_id);
extern int ripple_mesh_vertex_alpha SDATA(ripple_mesh_vertex_alpha);
extern float ripple_mesh_wavelength SDATA(ripple_mesh_wavelength);
extern float ripple_mesh_wave_seconds_gp SDATA(ripple_mesh_wave_seconds_gp);
extern float ripple_mesh_height SDATA(ripple_mesh_height);
extern float ripple_mesh_uv_scroll_rate SDATA(ripple_mesh_uv_scroll_rate);

/* draw_moby_radial_ripple_mesh_buffers for the smaller sheet, which is one part of 68 points. */
void draw_small_ripple_mesh(Moby *moby) {
    unsigned int i = 0;
    unsigned int output_vertex_byte_offset = 0;
    RippleVars *vars = (RippleVars *)moby->pvars;
    unsigned int n;
    int j;
    int k;
    int color;
    UvScrollFactors uv_scroll_factors;
    int r;
    int g;
    int b;
    float scroll;
    UvScrollFactors *v_scroll_factors;
    float *output_vertex;
    scroll = IntToFloat(quartu_frame_count) * (ripple_mesh_uv_scroll_rate * g_frame_time);
    VU1_addGSregister(GS_REG_TEX0, GetEffectTex(ripple_mesh_effect_texture_id));
    VU1_addGSregister(GS_REG_ALPHA, ((long)ripple_mesh_alpha_1_fix << 32) | GS_BLEND_MIX);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    VU1_addGSregister(GS_REG_TEX1, GS_TEX1_SMOOTH);
    vars->old_phase = vars->phase;
    vars->phase =
        FastAddRots(vars->phase, 360.0f / scale_frames(ripple_mesh_wave_seconds_gp) * DEG_TO_RAD * g_frame_time);
    get_moby_color(moby, &r, &g, &b);
    /* The second float of each pair in uv_scroll_factors: v_scroll_factors->f[0] is f[1], v_scroll_factors->f[2] is
       f[3]. */
    v_scroll_factors = (UvScrollFactors *)&uv_scroll_factors.f[1];
    color = (ripple_mesh_vertex_alpha << 24) | (b << 16) | (g << 8) | r;
    output_vertex = ripple_mesh_world_vertices;
    do {
        float *template_vertex = &ripple_mesh_template_vertices[i * 3];
        float x = template_vertex[0];
        float y = template_vertex[1];
        float rad = square_root(x * x + y * y);
        float radius_remainder = fast_fmod(rad, ripple_mesh_wavelength);
        float w = FastNormalizeAngle(radius_remainder * DEG(360) / ripple_mesh_wavelength);
        float z = FastSin(FastAddRots(w, vars->phase));
        output_vertex[0] = template_vertex[0] + moby->pos.x;
        *(float *)((char *)ripple_mesh_world_vertices + 4 + output_vertex_byte_offset) =
            template_vertex[1] + moby->pos.y;
        output_vertex[2] = template_vertex[2] + moby->pos.z + ripple_mesh_height * z;
        ripple_mesh_colours[i] = color;
        i++;
        output_vertex_byte_offset += 12;
        output_vertex += 3;
    } while (i < RING_POINTS);
    for (j = 0; j < 2; j++) {
        for (n = 0; n < RING_POINTS; n++) {
            uv_scroll_factors = ripple_mesh_uv_scroll_factors;
            ripple_mesh_scrolled_uvs[n][0] =
                ripple_mesh_template_uvs[n][0] + fast_fmod(scroll * uv_scroll_factors.f[j * 2], 1.0f);
            ripple_mesh_scrolled_uvs[n][1] =
                ripple_mesh_template_uvs[n][1] + fast_fmod(scroll * v_scroll_factors->f[j * 2], 1.0f);
        }
        queue_strip_vu_state();
        for (k = 0; k < 1; k++) {
            draw_env_overlay_mesh(ripple_mesh_vertex_counts[k], ripple_mesh_world_vertex_tables[k],
                                  ripple_mesh_colour_tables[k], (void *)ripple_mesh_scrolled_uv_tables[k], 1);
        }
    }
}

/* ---- The scenes at the end of the secure area (1419) ---- */

enum SecureAreaState { AREA_WAITS = 0, AREA_MOVIE = 1, AREA_FIRST_SCENE = 2, AREA_SECOND_SCENE = 3, AREA_DONE = 4 };

/* Numbers of the scenes of the level. */
#define SECURE_AREA_FIRST_SCENE 3
#define SECURE_AREA_SECOND_SCENE 4
#define SECURE_AREA_MOVIE 17

typedef struct SecureAreaVars {
    int cuboid; /* 0x00 it starts when the hero is in it */
    int after_cuboid; /* 0x04 where the hero stands after it, -1 stays */
    int gate; /* 0x08 number of a gate (92) that must be open */
} SecureAreaVars;

extern unsigned char saved_mission_state[];
extern LevelCuboid *quartu_cuboids MACRO_ADDR;

extern void draw_quartu_cutscene_messages(void);

/* Behind the gate that the last sentrybot guards: a scene, the movie, another scene, and then the player gets the
   coordinates of the Fleet. Nothing starts while an alarm runs. */
void secure_area_end_update(Moby *moby) {
    SecureAreaVars *vars = (SecureAreaVars *)moby->pvars;
    moby->update_dist = 128;
    switch (moby->state) {
        case AREA_WAITS:
            if (saved_mission_state[moby->mission + (g_current_level_index << 4)] != MISSION_DONE &&
                quartu_alarm_on == 0 && is_point_in_cuboid(&g_hero.motion.pos, vars->cuboid)) {
                if (((Moby *)((char *)quartu_mobys_gp + vars->gate * 256))->state == VGATE_OPEN) {
                    start_scene(SECURE_AREA_FIRST_SCENE);
                    moby->state = AREA_FIRST_SCENE;
                    mission_set_done(moby->mission);
                    hide_hero_and_items();
                }
            }
            break;
        case AREA_FIRST_SCENE:
            if (quartu_game_mode != GAME_MODE_CUTSCENE) {
                PlayMovieEntryIfIdle(SECURE_AREA_MOVIE);
                moby->state = AREA_MOVIE;
            }
            break;
        case AREA_MOVIE:
            if (quartu_game_mode != GAME_MODE_CUTSCENE) {
                start_scene(SECURE_AREA_SECOND_SCENE);
                moby->state = AREA_SECOND_SCENE;
                show_hero_and_items();
                if (vars->after_cuboid != -1) {
                    LevelCuboid *place = &quartu_cuboids[vars->after_cuboid];
                    place_hero(&place->pos, &place->rot, HERO_STATE_IDLE, 1);
                }
            }
            break;
        case AREA_SECOND_SCENE:
            if (quartu_game_mode != GAME_MODE_CUTSCENE) {
                unlock_planet(LEVEL_FLEET);
                if (vars->after_cuboid != -1) {
                    LevelCuboid *place = &quartu_cuboids[vars->after_cuboid];
                    set_checkpoint(&place->pos, &place->rot);
                }
                queue_planet_unlock_message(LEVEL_FLEET);
                memcard_Save(0, -1);
                moby->state = AREA_DONE;
            }
            break;
        case AREA_DONE:
            break;
    }
    if (quartu_game_mode == GAME_MODE_CUTSCENE) {
        AddDrawCallback(draw_quartu_cutscene_messages, moby);
    }
}

/* ---- Big words on the screen in the scenes ---- */

/* The words of a line appear letter by letter, one every 4 frames, and then a cursor blinks: the "_" that
   ends each text. */

extern CutsceneState quartu_cutscene_state; /* the scene that plays */
extern char quartu_cutscene_msg_format[];
extern int quartu_cutscene_msg_x SDATA(quartu_cutscene_msg_x); /* 150 */
extern int quartu_cutscene_msg_y SDATA(quartu_cutscene_msg_y); /* 150 */
extern int quartu_cutscene_msg_color SDATA(quartu_cutscene_msg_color);
extern int quartu_cutscene_msg_shadow_color SDATA(quartu_cutscene_msg_shadow_color);

/* Draw callback: three lines in the first scene and one in the second, each in its part of the scene, as if somebody
   typed them. */
void draw_quartu_cutscene_messages(void) {
    char buf[80];
    int shows = 0;
    int typed = 0;
    CutsceneState *state = &quartu_cutscene_state;
    int length;
    CutsceneState *state2;
    CutsceneState *state3;
    if (state->scene == SECURE_AREA_FIRST_SCENE) {
        if (scale_ticks(181) < state->frame) {
            if (state->frame < scale_ticks(260)) {
                shows = 1;
                sprintf(buf, quartu_cutscene_msg_format, msg_string(TEXT_QUARTU_SON));
                typed = (state->frame - scale_ticks(181)) >> 2;
            }
        }
        state2 = &quartu_cutscene_state;
        if (scale_ticks(450) < state2->frame) {
            if (state2->frame < scale_ticks(640)) {
                shows = 1;
                sprintf(buf, quartu_cutscene_msg_format, msg_string(TEXT_QUARTU_DONE_WELL));
                typed = (state2->frame - scale_ticks(450)) >> 2;
            }
        }
        state3 = &quartu_cutscene_state;
        if (scale_ticks(750) < state3->frame) {
            if (state3->frame < scale_ticks(930)) {
                shows = 1;
                sprintf(buf, quartu_cutscene_msg_format, msg_string(TEXT_QUARTU_MORE_TO_DO));
                typed = (state3->frame - scale_ticks(750)) >> 2;
            }
        }
    } else if (state->scene == SECURE_AREA_SECOND_SCENE) {
        if (scale_ticks(2300) < state->frame) {
            if (state->frame < scale_ticks(2400)) {
                shows = 1;
                sprintf(buf, quartu_cutscene_msg_format, msg_string(TEXT_ALREADY_HAVE));
                typed = (state->frame - scale_ticks(2300)) >> 2;
            }
        }
    }
    if (shows == 0) {
        return;
    }
    length = libc_strlen(buf);
    if (typed < length) {
        length = typed;
    } else if (length < typed) {
        if ((length - typed) & 4) {
            length = length - 1;
        }
    }
    print_text_with_texture_3((void *)(quartu_cutscene_msg_x + 1), (void *)(quartu_cutscene_msg_y + 1),
                              (void *)quartu_cutscene_msg_shadow_color, buf, (void *)length);
    print_text_with_texture_3((void *)quartu_cutscene_msg_x, (void *)quartu_cutscene_msg_y,
                              (void *)quartu_cutscene_msg_color, buf, (void *)length);
}

/* ---- Bubbles (1425) ---- */

extern int l15_bubble_emission_random_range SDATA(l15_bubble_emission_random_range); /* 3 */
extern float quartu_bubble_rise_speed SDATA(quartu_bubble_rise_speed); /* 6 metres a second */

/* Under water: lets a bubble go in every second frame, on the average. Its first variable is the height of the surface
   for the bubble: -1 for one of the six (the water where the hero is), 8 for the others. That is far below them, so
   those bubbles fade out at once. */
void bubble_emitter_update(Moby *moby) {
    float velocity[4];
    float *data = ((float *)moby->pvars);
    if (random_integer_below(l15_bubble_emission_random_range - 1) == 0) {
        char *pos = (char *)&moby->pos;
        clear_vector(velocity);
        velocity[2] = random_float_between(0.75f, 1.5f) * quartu_bubble_rise_speed * g_frame_time;
        spawn_bubble_particle(pos, velocity, random_float_between(0.06f, 0.12f) * 210000.0f, *data);
    }
}

/* ---- The slot for the Codebot (1430) ---- */

enum CodebotSlotState { SLOT_STARTS = 0, SLOT_WAITS = 1, SLOT_CAMERA_COMES = 2, SLOT_PLUGS_IN = 3, SLOT_DONE = 4 };

#define SLOT_ROOMS 24

typedef struct CodebotSlotVars {
    s32 camera; /* 0x00 row of the path camera that shows it */
    struct Moby *codebot; /* 0x04 0 none */
    f32 angle; /* 0x08 from 0 to 120 degrees, while the Codebot goes in */
    s32 gate; /* 0x0C number of a moby, here half of the gate: the slot moves with it, -1 none */
    Vec4 gate_pos; /* 0x10 in the last frame */
    s32 rooms[SLOT_ROOMS]; /* 0x20 numbers of groups that are hidden until then, -1 none. Only the first is used. */
} CodebotSlotVars;

/* Makes the moby of the Codebot at a place, with a rotation. It is a copy of spawn_axe_moby of another level. Returns
   the moby, or 0. */
char *spawn_codebot(char *pos, char *rot) {
    char tmp[32] __attribute__((aligned(16)));
    char *p = tmp;
    char *moby;
    *(VecQuad *)tmp = *(VecQuad *)pos;
    *(VecQuad *)(tmp + 16) = *(VecQuad *)rot;
    moby = CreateMoby(MOBY_CLASS_CODEBOT);
    if (moby != 0) {
        copy_hero_light(moby);
        ((Moby *)moby)->update_dist = 255;
        ((Moby *)moby)->draw_dist = 255;
        ((Moby *)moby)->visible = 1;
        qcopy(&((Moby *)moby)->pos, p);
        *(VecQuad *)&((Moby *)moby)->rot = *(VecQuad *)(tmp + 16);
        moby_build_matrix(moby);
    }
    return moby;
}

/* Shows all mobys of a group, or hides them; hidden ones are not solid and do not run.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/l15/gameplay/vendor/002e73c0.c, FUN_L15_002ebf28. */
void set_moby_list_visibility(int group, int show) {
    short *entry = (short *)quartu_moby_groups[group];
    if (entry == 0) {
        return;
    }
    while (1) {
        struct Moby *moby = (struct Moby *)((unsigned char *)(quartu_mobys + ((*entry & 0x7FFF) << 8)));
        if (show) {
            moby->collision = moby->pclass->collision;
            moby->visible = 1;
            moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_UPDATE);
        } else {
            moby->collision = 0;
            moby->visible = 0;
            moby->flags |= MOBY_HIDDEN | MOBY_NO_UPDATE;
        }
        if (*entry++ < 0) {
            return;
        }
    }
}

/* How many mobys of a group are gone. */
int count_missing_or_dying_mobys_in_list(int group) {
    unsigned short *entry = (unsigned short *)quartu_moby_groups[group];
    int gone = 0;
    int base;
    if (entry == 0) {
        return 0;
    }
    base = quartu_mobys;
    do {
        Moby *moby = (Moby *)(base + ((entry[0] & 0x7FFF) << 8));
        if (moby == 0 || moby->state == MOBY_FREE || moby->state == MOBY_DELETED) {
            gone++;
        }
    } while ((short)*entry++ >= 0);
    return gone;
}

INCLUDE_ASM("asm/overlays", func_L15_002ED3C4);
extern int gBolts MACRO_ADDR;
extern int quartu_map_filter_unlocked_flags_1; /* [1], for the map: 1 when the Codebot is in */
extern unsigned char special_items_base[]; /* for VIA_BASE */
extern void set_moby_list_visibility(int, int);
extern char *spawn_codebot(char *pos, char *vec);
extern int count_missing_or_dying_mobys_in_list(int);

#define HAS_CODEBOT ((VIA_BASE(gSpecialItems))[SPECIAL_ITEM_CODEBOT] != 0)
#define CRATE_REWARD 109 /* row of gSpecialItems: the bolts below were given */
#define CRATE_REWARD_COUNT 10 /* mobys of the group that must be gone */
#define CRATE_REWARD_BOLTS 15000

/* When Ratchet comes with the Codebot, a camera shows how the Codebot goes into the slot. What is behind the gate
   appears before that, and the gate opens after it (it looks at the state of this moby). Once 10 mobys of that group
   are gone the player gets 15000 bolts, one time. */
void codebot_slot_update(char *moby) {
    float place[4] __attribute__((aligned(16)));
    float rot[4] __attribute__((aligned(16)));
    VecQuad unused;
    struct Moby *slot = (struct Moby *)moby;
    CodebotSlotVars *vars = (CodebotSlotVars *)slot->pvars;
    int gate = vars->gate;

    if (gate != -1) {
        if (slot->state != SLOT_STARTS) {
            Moby *gate_moby = (Moby *)(quartu_mobys + gate * 256);
            FastVecSub(rot, &gate_moby->pos, &vars->gate_pos);
            *(VecQuad *)place = *(VecQuad *)rot;
            add_vectors(rot, &slot->pos, place);
        }
        vars->gate_pos.q = *(VecQuad *)&((Moby *)(vars->gate * 256 + quartu_mobys))->pos;
    }

    switch (slot->state) {
        case SLOT_STARTS: {
            unsigned short save_id = slot->save_id;
            if (quartu_checkpoint_level_state.collected[(short)save_id] != 0) {
                slot->state = SLOT_DONE;
                break;
            }
            if (((*(int *)(level_moby_killed + (((short)save_id >> 5) * 4 + (g_current_level_index << 8)))) >>
                 (save_id & 0x1F)) &
                1) {
                slot->state = SLOT_DONE;
                break;
            }
            quartu_map_filter_unlocked_flags_1 = 0;
            slot->state = SLOT_WAITS;
            {
                int *room = vars->rooms;
                int neg = -1;
                int i = SLOT_ROOMS - 1;
                for (; i >= 0; i--) {
                    if (*room != neg) {
                        set_moby_list_visibility(*room, 0);
                    }
                    room++;
                }
            }
            break;
        }
        case SLOT_WAITS:
            if (HAS_CODEBOT) {
                unsigned char *q = (unsigned char *)&g_hero.motion.pos;
                if (vec_distance_xy(q, &slot->pos) < 3.0f) {
                    if (q[8228] == HERO_AS_RATCHET /* Hero.vehicle_mode */) {
                        start_path_camera(vars->camera);
                        slot->state = SLOT_CAMERA_COMES;
                    }
                }
            }
            break;
        case SLOT_CAMERA_COMES: {
            float a;
            if (can_spawn_codebot_slot_effect(vars->camera) == 0) {
                break;
            }
            a = FastCos(FastAddRots(slot->rot.z, -DEG(90)));
            place[0] = a + a;
            a = FastSin(FastAddRots(slot->rot.z, -DEG(90)));
            place[1] = a + a;
            place[2] = 0.0f;
            add_vectors(&unused, place, &slot->pos);
            clear_vector(rot);
            rot[2] = FastAddRots(slot->rot.z, DEG(90));
            rot[1] = DEG(90);
            vars->codebot = (Moby *)spawn_codebot((char *)place, (char *)rot);
            vars->angle = 0;
            place[0] = FastCos(FastAddRots(slot->rot.z, -DEG(90))) * 3.0f;
            place[1] = FastSin(FastAddRots(slot->rot.z, -DEG(90))) * 3.0f;
            place[2] = 0.0f;
            add_vectors(&unused, place, &slot->pos);
            place[2] = probe_ground_height(place, 0, 0.5f);
            clear_vector(rot);
            rot[2] = FastAddRots(slot->rot.z, DEG(90));
            place_hero(place, rot, HERO_STATE_STAND_STILL, 0);
            {
                int room = vars->rooms[0];
                if (room != -1) {
                    set_moby_list_visibility(room, 1);
                }
            }
            slot->state = SLOT_PLUGS_IN;
            break;
        }
        case SLOT_PLUGS_IN: {
            char *codebot;
            float distance;
            if (vars->codebot == 0) {
                break;
            }
            distance = 360.0f / scale_frames(360.0f);
            vars->angle = FastAddRots(vars->angle, distance * DEG_TO_RAD);
            distance = FastCos(vars->angle) + 1.0f; /* from 2 metres to 0.5 */
            place[0] = FastCos(FastAddRots(slot->rot.z, -DEG(90))) * distance;
            place[1] = FastSin(FastAddRots(slot->rot.z, -DEG(90))) * distance;
            place[2] = 0.0f;
            codebot = (char *)vars->codebot;
            FastVecAdd(rot, &slot->pos, place);
            *(VecQuad *)&((Moby *)codebot)->pos = *(VecQuad *)rot;
            if (distance < 0.5f) {
                {
                    unsigned short save_id = slot->save_id;
                    *(int *)(level_moby_killed + (((short)save_id >> 5) * 4 + (g_current_level_index << 8))) |=
                        1 << (save_id & 0x1F);
                }
                {
                    unsigned short save_id = slot->save_id;
                    quartu_session_moby_killed[(short)save_id >> 5] |= 1 << (save_id & 0x1F);
                }
                slot->state = SLOT_DONE;
            }
            break;
        }
        case SLOT_DONE: {
            Moby *codebot;
            quartu_map_filter_unlocked_flags_1 = 1;
            codebot = *(Moby **)&vars->codebot; /* KEPT: as vars->codebot it is loaded before the store above */
            if (codebot == 0) {
                float a = FastAddRots(slot->rot.z, -DEG(90));
                place[0] = FastCos(a) * 0.5f;
                place[1] = FastSin(FastAddRots(slot->rot.z, -DEG(90))) * 0.5f;
                place[2] = 0.0f;
                add_vectors(&unused, place, &slot->pos);
                clear_vector(rot);
                rot[2] = FastAddRots(slot->rot.z, DEG(90));
                rot[1] = DEG(90);
                *(VecQuad *)&unused = *(VecQuad *)&slot->pos;
                vars->codebot = (Moby *)spawn_codebot((char *)&unused, (char *)rot);
            } else {
                float a = FastAddRots(slot->rot.z, -DEG(90));
                place[0] = FastCos(a) * 0.5f;
                place[1] = FastSin(FastAddRots(slot->rot.z, -DEG(90))) * 0.5f;
                place[2] = 0.0f;
                add_vectors(&unused, place, &slot->pos);
                clear_vector(rot);
                rot[2] = FastAddRots(slot->rot.z, DEG(90));
                rot[1] = DEG(90);
                *(VecQuad *)&vars->codebot->pos = *(VecQuad *)place;
                *(VecQuad *)&vars->codebot->rot = *(VecQuad *)rot;
            }
            {
                unsigned char *special_items = gSpecialItems;
                if (special_items[CRATE_REWARD] == 0) {
                    if (count_missing_or_dying_mobys_in_list(vars->rooms[0]) >= CRATE_REWARD_COUNT) {
                        special_items[CRATE_REWARD] = 1;
                        gBolts += CRATE_REWARD_BOLTS;
                    }
                }
            }
            break;
        }
        default:
            break;
    }
}
