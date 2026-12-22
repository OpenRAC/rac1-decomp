/*
 * The boxes of a level that have to do with sound (SoundUpdater). Starts at 0x0031AD00. run_sound_updaters calls them
 * in every frame. There are four kinds:
 * - a sound that comes from the whole box, all the time or now and then;
 * - an echo that gets stronger from one end of the box to the other;
 * - the sound that one hears while the camera is under water;
 * - other music on each side of the box.
 * A fifth kind, a sound that comes from one point, is in camera_modes_and_scripts.c.
 * A place is taken into the space of the box first: there it is inside when x, y and z are all within -1 and 1.
 */
#include "common.h"
#include "include_asm.h"
#include "structs/camera.h"
#include "structs/hero.h"
#include "structs/voice.h"
#include "data/level_01.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/sound_playback.h"
#include "asm_functions/executable.h"
#include "game/audio/sound.h"
#include "overlays/shared/music_track_requests.h"
#include "overlays/shared/requested_state_changes.h"
#include "game/moby/mobyutil.h"

extern Hero g_hero;
extern VoiceDefinition *novalis_level_sound_slots MACRO_ADDR;
extern char voice_pool[];
extern char voice_positions[]; /* SoundVoice.position of voice 0 */
extern int truncate_float_to_s32(float);

#define INSIDE(at) \
    (absolute_float((at)[0]) <= 1.0f && absolute_float((at)[1]) <= 1.0f && absolute_float((at)[2]) <= 1.0f)

typedef struct BoxSoundVars {
    s32 sound; /* 0x00 of the level */
    s32 wait_min; /* 0x04 seconds until it plays again */
    s32 wait_max; /* 0x08 0: at once */
    s32 timer; /* 0x0C */
    s32 voice; /* 0x10 -1 none */
} BoxSoundVars;

/* A sound that comes from a box: full inside, and from the nearest point of the box when the camera is outside, softer
   the further away. It stops when the camera is too far away. */
void update_box_emitter(SoundUpdater *m) {
    float way[4];
    float reach[4];
    float at[4];
    float reach_at[4];
    BoxSoundVars *vars = m->vars;
    float reach_dist, dist, box_dist;
    int volume;
    int flags;
    int voice;
    VoicePoolRow *row;

    reach[0] = m->reach;
    reach[1] = m->reach;
    reach[2] = m->reach;
    FastVecSub(way, novalis_camera_pos, &m->box.pos);
    way[3] = 0;
    transform_vector_by_basis(at, way, m->box.inverse);
    transform_vector_by_basis(reach_at, reach, m->box.inverse);
    reach_dist = FastVecLength(reach_at);
    dist = FastVecLength(at);
    if (dist < reach_dist) {
        flags = VOICE_FULL_VOLUME;
        if (INSIDE(at)) {
            volume = novalis_level_sound_slots[vars->sound].near_volume;
        } else {
            if (at[0] > 1.0f) {
                at[0] = 1.0f;
            } else if (at[0] < -1.0f) {
                at[0] = -1.0f;
            }
            if (at[1] > 1.0f) {
                at[1] = 1.0f;
            } else if (at[1] < -1.0f) {
                at[1] = -1.0f;
            }
            if (at[2] > 1.0f) {
                at[2] = 1.0f;
            } else if (at[2] < -1.0f) {
                at[2] = -1.0f;
            }
            box_dist = FastVecLength(at);
            volume =
                calculate_voice_distance_volume(&novalis_level_sound_slots[vars->sound], dist, box_dist, reach_dist);
        }
        row = VOICE_ROW(vars->voice);
        if (novalis_level_sound_slots[vars->sound].loops) {
            flags = VOICE_FULL_VOLUME | VOICE_LOOPS;
        }
        if (!((SoundUpdater *)row->owner_context == m && row->state)) {
            if (fast_dec_timer(&vars->timer)) {
                vars->voice = play_voice(vars->sound, flags, (int)m, volume);
                if (vars->wait_max > 0) {
                    vars->timer =
                        (float)scale_ticks(vars->wait_min + random_integer_below(vars->wait_max - vars->wait_min)) *
                        60.0f;
                }
            } else {
                vars->voice = -1;
            }
        }
        if (vars->voice != -1) {
            Sound_SetVolume(vars->voice, volume);
            transform_vector_by_basis(way, at, m->box.axis);
            FastVecAdd(way, way, &m->box.pos);
            qcopy(voice_positions + vars->voice * sizeof(SoundVoice), way);
        }
    } else {
        voice = vars->voice;
        if (voice != -1) {
            VoicePoolRow *old = VOICE_ROW(voice);
            if ((SoundUpdater *)old->owner_context == m && old->state) {
                Sound_StopSlot(voice);
            }
        }
        vars->voice = -1;
    }
}

typedef struct ReverbBoxVars {
    u8 type; /* 0x00 as in SoundVoices */
    u8 delay; /* 0x01 */
    u8 feedback; /* 0x02 */
    u8 was_inside; /* 0x03 */
    s32 depth; /* 0x04 at the far end */
} ReverbBoxVars;

/* An echo that goes from nothing to `depth` along the x axis of the box, by where the hero is. It stays when they leave
   the box at that end, and is off when they leave it at the other one. */
void update_reverb_box_emitter(SoundUpdater *m) {
    float way[4];
    float at[4];
    ReverbBoxVars *vars = m->vars;
    FastVecSub(way, &g_hero.motion.pos, &m->box.pos);
    way[3] = 0;
    transform_vector_by_basis(at, way, m->box.inverse);
    if (INSIDE(at)) {
        float part = (at[0] + 1.0f) * 0.5f;
        int depth_here = truncate_float_to_s32(IntToFloat(vars->depth) * part);
        int depth = vars->depth;
        if (!(depth < depth_here)) {
            depth = depth_here;
        }
        set_reverb((int)m, vars->type, depth, vars->delay, vars->feedback);
        vars->was_inside = 1;
    } else if (vars->was_inside != 0) {
        if (at[0] > 0.0f) {
            set_reverb(0, vars->type, vars->depth, vars->delay, vars->feedback);
        } else {
            set_reverb((int)m, 0, 0, 0, 0);
        }
        vars->was_inside = 0;
    }
}

typedef struct UnderwaterSoundVars {
    s32 sound; /* 0x00 */
    s32 voice; /* 0x04 */
} UnderwaterSoundVars;

/* A loop that plays at the camera while that is under water. Its box is not used.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_0030b618.c, FUN_L01_0031a078. */
void update_underwater_sound(SoundUpdater *m) {
    UnderwaterSoundVars *vars = m->vars;
    int voice = vars->voice;
    VoicePoolRow *row;
    int plays;
    qcopy(voice_positions + voice * sizeof(SoundVoice), novalis_camera_pos);
    row = (VoicePoolRow *)(voice_positions - 144 + voice * sizeof(SoundVoice)); /* VOICE_ROW(voice) */
    plays = (SoundUpdater *)row->owner_context == m && row->state != VOICE_FREE;
    if (*(int *)(novalis_camera_pos + 0x254) != 0) { /* CameraSystem.underwater; novalis_camera_pos is at 0x140 of it */
        if (!plays) {
            vars->voice =
                play_voice(vars->sound, VOICE_NO_PAN | VOICE_FULL_VOLUME | VOICE_LOOPS, (int)m, VOICE_MAX_VOLUME);
        }
    } else {
        if (plays) {
            Sound_StopSlot(voice);
            vars->voice = -1;
        }
    }
}

typedef struct MusicBoxVars {
    s32 tracks[2]; /* 0x00 for who leaves the box at the end with low x, and at the one with high x */
    s32 was_inside; /* 0x08 */
    s16 between[2]; /* 0x0C the pieces that lead over to each; -1: the same as the other one; both -1: no music here */
} MusicBoxVars;

/* Asks for other music when the hero leaves the box, by the end they leave it at. */
void update_music_switch_emitter(SoundUpdater *m) {
    float v[8]; /* the way from the middle of the box, and from 4 on where that is in the box */
    MusicBoxVars *vars = m->vars;
    if (*(unsigned *)vars->between != 0xFFFFFFFF) {
        FastVecSub(v, &g_hero.motion.pos, &m->box.pos);
        v[3] = 0;
        transform_vector_by_basis(v + 4, v, m->box.inverse);
        if (INSIDE(v + 4)) {
            vars->was_inside = 1;
            return;
        }
        if (vars->was_inside != 0) {
            if (vars->between[1] == -1) {
                vars->between[1] = vars->between[0];
            }
            if (vars->between[0] == -1) {
                vars->between[0] = vars->between[1];
            }
            if (v[4] > 0) {
                request_music_track(vars->tracks[1], vars->between[1]);
            } else {
                request_music_track(vars->tracks[0], vars->between[0]);
            }
            vars->was_inside = 0;
        }
    }
}
