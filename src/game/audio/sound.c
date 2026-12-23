/*
 * The sounds of the game: 30 voices (voice_pool), which sound_update sends to the sound driver once a frame with
 * the volume, side and pitch for where the camera is. Moby_PlaySound and the two functions after it are the way in.
 * See docs/game/audio.md.
 *
 * sound.cpp in the original source; text 0x22D8C0-0x22F128. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "enums/ground_type.h"
#include "common.h"
#include "structs/vector.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/hero.h"
#include "structs/misc.h"
#include "game/moby/mobyutil.h"
#include "structs/voice.h"
#include "structs/moby.h"
#include "enums/game_mode.h"
#include "enums/moby_class.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "core/sound/989snd.h"
#include "game/audio/music.h"
#include "core/cdvd/callbacks.h"

extern SoundVoices voice_pool;
extern int bank_sound_count MACRO_ADDR;

extern char camera_position_a[] __asm__("D_00187180"); /* KEPT: camera_position as an address to another function */
extern char camera_position[];
extern char coll_hit_pos[];
extern int sound_probe_ignore;

#define COLL_SOUND (COLL_NO_SHAPES | COLL_SKIPS_OPEN) /* what stops a sound */
#define EAR_PART 0.75f /* only this far towards what is hit */

/* Puts a point at a random place near the camera, 0.5 to 6 m from it, but never behind a wall. */
void clamp_voice_position_to_collision(void *point) {
    random_spherical_offset(point, 0.5f, 6.0f);
    FastVecAdd(point, point, camera_position_a);
    if (coll_line_fix(camera_position_a, point, COLL_SOUND, sound_probe_ignore, 0) != 0) {
        FastVecSub(point, coll_hit_pos, camera_position_a);
        FastVecScale(point, point, EAR_PART);
        FastVecAdd(point, point, camera_position_a);
    }
}

/* Does anything stand between EAR, a point near the camera, and the sound? The test ends EAR_PART of the way from the
   camera to the sound, and at most 64 m from the camera. */
int test_voice_occlusion(SoundVoice *voice, void *ear) {
    float end[4];

    FastVecSub(end, &voice->position, camera_position);
    FastVecScale(end, end, EAR_PART);
    clamp_vector_length(end, end, 64.0f);
    FastVecAdd(end, end, camera_position);
    return coll_line_fix(ear, end, COLL_SOUND, (int)voice->moby, 0);
}

extern int truncate_float_to_s32_i(float) __asm__("func_001FA898");

/* The volume of a sound at DISTANCE: near_volume up to NEAR, far_volume from FAR on, and something between in the
   middle. */
int calculate_voice_distance_volume(VoiceDefinition *definition, float distance, float near, float far) {
    int volume;
    if (definition->sound_flags & SOUND_SQUARE_FALLOFF) {
        if (distance <= near)
            volume = definition->near_volume;
        else if (far <= distance)
            volume = definition->far_volume;
        else
            volume = definition->far_volume +
                     truncate_float_to_s32_i((far - distance) * (far - distance) *
                                             IntToFloat(definition->near_volume - definition->far_volume) /
                                             ((far - near) * (far - near)));
    } else {
        if (distance <= near)
            volume = definition->near_volume;
        else if (far <= distance)
            volume = definition->far_volume;
        else
            volume =
                definition->far_volume +
                truncate_float_to_s32_i((far - distance) *
                                        IntToFloat(definition->near_volume - definition->far_volume) / (far - near));
    }
    return volume;
}

/* KEPT: without the result, as this caller leaves it in the register without naming it. */
extern void calculate_voice_distance_volume_v(VoiceDefinition *, float, float, float) __asm__("func_0022DA10");

/* The volume of the voice for a sound at PLACE. KEPT: void, but the callers use the result of the function it calls. */
void calculate_voice_volume(SoundVoice *voice, int place) {
    float distance = fast_vec_dist(place, camera_position);
    VoiceDefinition *definition = voice->definition;
    calculate_voice_distance_volume_v(definition, distance, definition->near, definition->far);
}

extern void truncate_float_to_s32(float);

/* From where a sound at PLACE comes, in degrees: 0 ahead, 90 right. Sounds within 2 m move to the middle.
   CAMERA turns a vector to the view. KEPT: void, but the callers use the result of truncate_float_to_s32. */
void calculate_voice_pan(void *voice, void *place, void *camera) {
    float way[4];
    float side;

    FastVecSub(way, place, camera_position_a);
    transform_vector(way, way, camera);
    side = clamp_float(vector_length_xy(way) - 1.0f, 0.0f, 1.0f);
    truncate_float_to_s32(-fast_arc_tan(way[0], way[1]) * 180.0f * side * 0.31830987f); /* 1 / pi */
}

extern int playback_mode MACRO_ADDR;
extern int music_volume MACRO_ADDR;
extern int sound_volume MACRO_ADDR;

#define PLAYBACK_MONO 0 /* playback_mode */
#define FIRST_VOICE 24 /* of the 48 of the sound chip */
#define LAST_VOICE 47

/* Frees all voices and starts the sound driver with the volumes that the player chose. */
void initialize_gameplay_sound_system(void) {
    s32 i;
    s32 row;
    s32 end;
    s32 volume;

    for (i = 0; i < 4; i++) {
        qzero(&voice_pool.listener_history[i]);
    }
    voice_pool.listener_history_position = 0;
    voice_pool.bank_loads = 0;
    /* KEPT: from row to row of the pool; the voice of a row lies behind it. */
    row = (s32)&voice_pool;
    end = row + VOICE_COUNT * sizeof(SoundVoice);
    do {
        ((SoundVoice *)row)[1].handle = 0;
        ((SoundVoice *)row)[1].state = VOICE_FREE;
        row += sizeof(SoundVoice);
    } while (row < end);
    snd_StartSoundSystem();
    snd_SetPlaybackMode(playback_mode == PLAYBACK_MONO);
    snd_set_mixer_mode(0, 1);
    snd_PreAllocReverbWorkArea(2, 4);
    snd_SetGroupVoiceRange(VOLUME_MUSIC, FIRST_VOICE, LAST_VOICE);
    snd_SetGroupVoiceRange(VOLUME_SPEECH, FIRST_VOICE, LAST_VOICE);
    snd_SetGroupVoiceRange(VOLUME_GROUP_4, FIRST_VOICE, LAST_VOICE);
    volume = sound_volume;
    voice_pool.group_volume[VOLUME_SOUNDS] = (volume * 8) / 10;
    voice_pool.group_volume[VOLUME_MUSIC] = music_volume;
    voice_pool.group_volume[VOLUME_SPEECH] = (volume * 8) / 10;
    voice_pool.group_volume[VOLUME_GROUP_3] = (volume * 7) / 10;
    voice_pool.group_volume[VOLUME_GROUP_4] = (volume * 7) / 10;
    voice_pool.group_volume[VOLUME_GROUP_5] = volume;
    reset_music();
    snd_SetMasterVolume(VOLUME_SOUNDS, voice_pool.group_volume[VOLUME_SOUNDS]);
    snd_SetMasterVolume(VOLUME_MUSIC, voice_pool.group_volume[VOLUME_MUSIC]);
    snd_SetMasterVolume(VOLUME_SPEECH, voice_pool.group_volume[VOLUME_SPEECH]);
    snd_SetMasterVolume(VOLUME_GROUP_3, voice_pool.group_volume[VOLUME_GROUP_3]);
    snd_SetMasterVolume(VOLUME_GROUP_4, voice_pool.group_volume[VOLUME_GROUP_4]);
    snd_SetMasterVolume(VOLUME_GROUP_5, voice_pool.group_volume[VOLUME_GROUP_5]);
}

extern s32 camera_is_underwater[];
extern f32 hero_water_surface_z[];
extern char camera_rows[] __asm__("D_00187390");
extern s32 g_game_mode MACRO_ADDR;
extern s32 boot_level_active MACRO_ADDR;
extern s32 world_update_time MACRO_ADDR;
extern f32 g_frame_time MACRO_ADDR;

extern s32 truncate_float_to_s32_r(f32) __asm__("func_001FA898");

/* KEPT: these as void or int, unlike their definitions. */
extern u8 test_voice_occlusion_b(SoundVoice *, void *) __asm__("func_0022D970");
extern s32 calculate_voice_volume_r(SoundVoice *, Vec4f *) __asm__("func_0022DB00");
extern s32 calculate_voice_pan_r(SoundVoice *, Vec4f *, void *) __asm__("func_0022DB48");
extern void voice_start_callback();
extern void voice_update_callback();

/* KEPT: a moby as sound_update sees it: with 16-byte vectors. */
typedef struct {
    u8 pad00[16];
    Vec4 position; /* 0x10 Moby.pos */
    u8 state; /* 0x20 */
    u8 pad21[159];
    Vec4 rotation; /* 0xC0 Moby.rot */
} VoiceMoby;

/* The part of the sound chip that makes the echo. */
#define REVERB_CORE 2

/* What snd_set_sound_params_cb changes. */
#define SET_VOLUME 1
#define SET_PAN 6
#define SET_PITCH 8
#define SET_PITCH_BEND 16

#define PITCH_UNDER_WATER 1524 /* lower: 12 semitones of 127 steps, an octave (assumed) */
#define VOICE_MIN_VOLUME 32 /* softer sounds do not play */
#define OCCLUSION_HEARD_HALF 18 /* up to so many blocked tests of 36, a sound keeps its volume */

/* What the first loop of sound_update finds out about a voice. */
#define ACTION_VOLUME 0x1
#define ACTION_PAN 0x2
#define ACTION_DOPPLER 0x4
#define ACTION_TEST_WALLS 0x8
#define ACTION_ASK 0x10 /* only whether it still plays */
#define ACTION_STOP 0x20

s32 func_0022DD68_r(void) __asm__("func_0022DD68");
/* sound_update: each frame. Sends the echo and the group volumes, and measures how fast the camera moves from its
   last four places. Then it works out for each voice how loud it is at its distance, how fast it comes nearer (for
   the Doppler effect) and whether walls stand between it and the camera, and starts, changes or stops its sound.
   KEPT: it returns 0, but callees.h has it as void, hence the alias.

   Walls: a voice keeps the results of its last 36 tests against random points near the camera. When more than 18 are
   blocked it gets softer, and it is silent when all are.

   Adapted from Lombyte's project (GPL-3.0) for PAL: src/audio/voices/sound_update.c, sound_update (FUN_0022ca50).
   KEPT: the copy as history[offset + i] = history[offset], and the sample loop with a counter of its own. */
s32 func_0022DD68_r(void) {
    SoundVoice *voices;
    Vec4 listener_occlusion_position;
    Vec4 listener_velocity;
    Vec4 relative_velocity;
    s32 flags[VOICE_COUNT];
    s32 voice_volumes[VOICE_COUNT];
    f32 radial_velocities[VOICE_COUNT];
    Vec4 direction;
    Vec4 listener_matrix[4];
    s32 slot_index;
    s32 underwater;
    s32 *actions;
    s32 *volumes;
    VoiceMoby *moby;
    f32 water_height;
    s32 history_index;
    s32 divisor;
    s32 current_index;
    s32 previous_history_index;
    s32 listener_sample_count;
    s32 group_volume;
    s32 history_offset;
    s32 sample_index;
    s32 repeat_index;
    s32 owner_removed;
    s32 distance_volume;
    s32 occluded_samples;
    s32 parameter_mask;
    s32 pan;
    s32 pitch_modifier;
    s32 pitch_bend;
    s32 handle;
    s32 command_flags;

    underwater = camera_is_underwater[0];
    water_height = 0.0f;
    if (underwater != 0) {
        water_height = hero_water_surface_z[0];
    }
    snd_FlushSoundCommands();

    if (voice_pool.reverb_commands & REVERB_OFF) {
        snd_set_reverb_ex(REVERB_CORE, 0, 0, 0, 0);
    } else if (voice_pool.reverb_commands & (REVERB_ON | REVERB_SET)) {
        snd_set_reverb_ex(REVERB_CORE, voice_pool.reverb_type, voice_pool.reverb_depth, voice_pool.reverb_delay,
                          voice_pool.reverb_feedback);
    } else if (voice_pool.reverb_commands & REVERB_AUTO) {
        snd_AutoReverb(REVERB_CORE, voice_pool.reverb_depth, 12, 3);
    }
    voice_pool.reverb_commands = 0;

    if ((g_game_mode == GAME_MODE_PLAY || g_game_mode == GAME_MODE_CUTSCENE) && boot_level_active == 0) {
        clamp_voice_position_to_collision(&listener_occlusion_position);
    }

    qzero(&listener_velocity);
    history_index = voice_pool.listener_history_position + 1;
    history_index %= 4;
    voice_pool.listener_history_position = history_index;
    qcopy(&voice_pool.listener_history[history_index], camera_position_a);

    listener_sample_count = 0;
    divisor = OCCLUSION_HEARD_HALF;
    current_index = history_index;
    previous_history_index = (current_index + 3) % 4;
    if (previous_history_index != current_index) {
        do {
            FastVecSub(&relative_velocity, &voice_pool.listener_history[current_index],
                       &voice_pool.listener_history[previous_history_index]);
            if (!(FastVecLength(&relative_velocity) < g_frame_time * 60.0f)) {
                break;
            }
            listener_sample_count++;
            FastVecAdd(&listener_velocity, &listener_velocity, &relative_velocity);
            current_index = previous_history_index;
            previous_history_index = (current_index + 3) % 4;
        } while (previous_history_index != voice_pool.listener_history_position);
    }
    if (listener_sample_count >= 2) {
        FastVecScale(&listener_velocity, &listener_velocity, 1.0f / IntToFloat(listener_sample_count));
    }

    if (g_game_mode == GAME_MODE_CUTSCENE) {
        snd_SetMasterVolume(VOLUME_MUSIC, 0);
        snd_SetMasterVolume(VOLUME_SOUNDS, voice_pool.group_volume[VOLUME_SOUNDS] / 2);
        snd_SetMasterVolume(VOLUME_GROUP_3, voice_pool.group_volume[VOLUME_GROUP_3] / 2);
    } else {
        group_volume = voice_pool.group_volume[VOLUME_MUSIC];
        if (underwater) {
            group_volume = group_volume * 3 / 5;
        }
        snd_SetMasterVolume(VOLUME_MUSIC, group_volume);
        snd_SetMasterVolume(VOLUME_SOUNDS, voice_pool.group_volume[VOLUME_SOUNDS]);
        snd_SetMasterVolume(VOLUME_GROUP_3, voice_pool.group_volume[VOLUME_GROUP_3]);
    }
    snd_SetMasterVolume(VOLUME_SPEECH, voice_pool.group_volume[VOLUME_SPEECH]);
    snd_SetMasterVolume(VOLUME_GROUP_4, voice_pool.group_volume[VOLUME_GROUP_4]);
    snd_SetMasterVolume(VOLUME_GROUP_5, voice_pool.group_volume[VOLUME_GROUP_5]);

    actions = flags;
    volumes = voice_volumes;
    FastMemSet(actions, 0, VOICE_COUNT * 4);
    FastMemSet(volumes, 0, VOICE_COUNT * 4);
    FastMemSet(radial_velocities, 0, VOICE_COUNT * 4);

    for (slot_index = 0; slot_index < VOICE_COUNT; slot_index++) {
        {
            s32 state = voice_pool.voices[slot_index].state;
            if (state != VOICE_NEW) {
                if (voice_pool.voices[slot_index].handle == 0) {
                    continue;
                }
                if (voice_pool.voices[slot_index].handle == VOICE_PENDING) {
                    continue;
                }
            }
        }
        moby = (VoiceMoby *)voice_pool.voices[slot_index].moby;
        owner_removed = 0;
        /* FAKEMATCH: the goto pair keeps retail's branch order for the two removal states. Two tests joined by ||
           become one range test; when that is prevented, only the order of the spill slots differs (24 bytes). */
        if (moby != 0) {
            u8 owner_state = moby->state;
            if (owner_state == MOBY_FREE)
                goto owner_removed_label;
            if (owner_state != MOBY_DELETED)
                goto owner_checked_label;
        owner_removed_label:
            owner_removed = 1;
        owner_checked_label:;
        }
        if (owner_removed) {
            voice_pool.voices[slot_index].moby = 0;
        }
        {
            s32 state = voice_pool.voices[slot_index].state;
            if (state == VOICE_STOP ||
                (state != VOICE_STOPPING && owner_removed && voice_pool.voices[slot_index].definition->loops != 0)) {
                actions[slot_index] = ACTION_STOP;
                continue;
            }
        }
        if (g_game_mode != GAME_MODE_PLAY && g_game_mode != GAME_MODE_CUTSCENE && g_game_mode != GAME_MODE_SPACE) {
            s32 state = voice_pool.voices[slot_index].state;
            if (state != VOICE_NEW) {
                actions[slot_index] = ACTION_ASK;
                continue;
            }
        }

        if (voice_pool.voices[slot_index].moby != 0 && !(voice_pool.voices[slot_index].flags & VOICE_STAYS)) {
            if (voice_pool.voices[slot_index].flags & VOICE_AT_OFFSET) {
                transform_vector_by_basis(&direction, &voice_pool.voices[slot_index].position_offset, &moby->rotation);
                FastVecAdd(&direction, &direction, &moby->position);
                FastVecSub(&relative_velocity, &direction, &voice_pool.voices[slot_index].position);
                qcopy(&voice_pool.voices[slot_index].position, &direction);
            } else {
                voice_pool.voices[slot_index].position.f[2] -= 1.0f;
                FastVecSub(&relative_velocity, &((VoiceMoby *)voice_pool.voices[slot_index].moby)->position,
                           &voice_pool.voices[slot_index].position);
                qcopy(&voice_pool.voices[slot_index].position,
                      &((VoiceMoby *)voice_pool.voices[slot_index].moby)->position);
                voice_pool.voices[slot_index].position.f[2] += 1.0f;
            }
        } else {
            qzero(&relative_velocity);
        }
        FastVecSub(&relative_velocity, &relative_velocity, &listener_velocity);
        FastVecSub(&direction, camera_position_a, &voice_pool.voices[slot_index].position);
        fast_vec_normalize(&direction, &direction, 1.0f);
        radial_velocities[slot_index] = FastVecDot(&direction, &relative_velocity);

        if (!(voice_pool.voices[slot_index].flags & VOICE_FULL_VOLUME)) {
            distance_volume =
                calculate_voice_volume_r(&voice_pool.voices[slot_index], &voice_pool.voices[slot_index].position);
            volumes[slot_index] = distance_volume * voice_pool.voices[slot_index].volume / VOICE_MAX_VOLUME;
            if (!(voice_pool.voices[slot_index].definition->sound_flags & SOUND_THROUGH_WALLS)) {
                actions[slot_index] |= ACTION_TEST_WALLS;
            }
        } else {
            distance_volume = VOICE_MAX_VOLUME;
            voice_volumes[slot_index] = voice_pool.voices[slot_index].volume;
        }
        if (underwater && !(voice_pool.voices[slot_index].definition->sound_flags & SOUND_SAME_FROM_WATER) &&
            water_height < voice_pool.voices[slot_index].position.f[2]) {
            volumes[slot_index] /= 2;
        }
        actions[slot_index] |= ACTION_VOLUME;
        if (distance_volume < VOICE_MIN_VOLUME && voice_volumes[slot_index] < VOICE_MIN_VOLUME &&
            (voice_pool.voices[slot_index].flags & VOICE_LOOPS)) {
            actions[slot_index] = ACTION_STOP;
            continue;
        }
        {
            s32 pans = !(voice_pool.voices[slot_index].flags & VOICE_NO_PAN);
            if (pans) {
                actions[slot_index] |= ACTION_PAN;
                if (!(voice_pool.voices[slot_index].flags & VOICE_NO_DOPPLER)) {
                    actions[slot_index] |= ACTION_DOPPLER;
                }
            }
        }
    }

    voices = voice_pool.voices;
    for (slot_index = 0; slot_index < VOICE_COUNT; slot_index++) {
        if (!(actions[slot_index] & ACTION_TEST_WALLS)) {
            continue;
        }
        {
            s32 state = voice_pool.voices[slot_index].state;
            if (state == VOICE_NEW) {
                if ((g_game_mode != GAME_MODE_PLAY && g_game_mode != GAME_MODE_CUTSCENE) || boot_level_active != 0) {
                    continue;
                }
                occluded_samples = 0;
                if (world_update_time != voice_pool.occlusion_frame) {
                    {
                        s32 i;
                        for (i = 0; i < 6; i++) {
                            clamp_voice_position_to_collision(&voice_pool.occlusion_samples[i]);
                        }
                    }
                    voice_pool.occlusion_frame = world_update_time;
                }
                for (history_offset = 0, sample_index = 0; history_offset < OCCLUSION_TESTS;
                     history_offset += 6, sample_index++) {
                    voice_pool.voices[slot_index].occlusion_history[history_offset] = test_voice_occlusion_b(
                        &voice_pool.voices[slot_index], &voice_pool.occlusion_samples[sample_index]);
                    for (repeat_index = 1; repeat_index < 6; repeat_index++) {
                        voice_pool.voices[slot_index].occlusion_history[history_offset + repeat_index] =
                            voice_pool.voices[slot_index].occlusion_history[history_offset];
                    }
                    if (voice_pool.voices[slot_index].occlusion_history[history_offset]) {
                        occluded_samples += 6;
                    }
                }
                if (occluded_samples >= OCCLUSION_TESTS) {
                    voice_volumes[slot_index] = 0;
                } else if (occluded_samples > OCCLUSION_HEARD_HALF) {
                    voice_volumes[slot_index] =
                        (OCCLUSION_TESTS - occluded_samples) * voice_volumes[slot_index] / divisor;
                }
            } else {
                if ((g_game_mode == GAME_MODE_PLAY || g_game_mode == GAME_MODE_CUTSCENE) && boot_level_active == 0) {
                    voice_pool.voices[slot_index].occlusion_history_position =
                        (voice_pool.voices[slot_index].occlusion_history_position + 1) % OCCLUSION_TESTS;
                    /* Voices that loop test every other frame, the others every fourth. */
                    {
                        s32 test_now = (slot_index ^ world_update_time) & 1;
                        if (!(voice_pool.voices[slot_index].flags & VOICE_LOOPS)) {
                            test_now = (slot_index & 3) == (world_update_time & 3);
                        }
                        if (test_now) {
                            voice_pool.voices[slot_index]
                                .occlusion_history[voice_pool.voices[slot_index].occlusion_history_position] =
                                test_voice_occlusion_b(&voice_pool.voices[slot_index], &listener_occlusion_position);
                        } else {
                            voice_pool.voices[slot_index]
                                .occlusion_history[voice_pool.voices[slot_index].occlusion_history_position] =
                                voice_pool.voices[slot_index]
                                    .occlusion_history[(voice_pool.voices[slot_index].occlusion_history_position +
                                                        OCCLUSION_TESTS - 1) %
                                                       OCCLUSION_TESTS];
                        }
                    }
                }
                {
                    s32 occluded = FastCountChars(voices[slot_index].occlusion_history, OCCLUSION_TESTS);
                    if (occluded >= OCCLUSION_TESTS) {
                        voice_volumes[slot_index] = 0;
                    } else if (occluded > OCCLUSION_HEARD_HALF) {
                        voice_volumes[slot_index] = (OCCLUSION_TESTS - occluded) * voice_volumes[slot_index] / divisor;
                    }
                }
            }
        }
    }

    matrix_from_basis_rows(listener_matrix, camera_rows);
    for (slot_index = 0; slot_index < VOICE_COUNT; slot_index++) {
        command_flags = actions[slot_index];
        if (command_flags == 0) {
            continue;
        }
        handle = voice_pool.voices[slot_index].handle;
        voice_pool.voices[slot_index].handle = VOICE_PENDING;
        if (command_flags & ACTION_STOP) {
            {
                s32 state = voice_pool.voices[slot_index].state;
                if (state == VOICE_NEW) {
                    voice_pool.voices[slot_index].moby = 0;
                    voice_pool.voices[slot_index].owner_context = 0;
                    voice_pool.voices[slot_index].state = VOICE_FREE;
                } else {
                    snd_stop_sound(handle);
                    voice_pool.voices[slot_index].state = VOICE_STOPPING;
                    snd_SoundIsStillPlaying_CB(handle, voice_update_callback, &voice_pool.voices[slot_index]);
                }
            }
        } else if (command_flags & ACTION_ASK) {
            snd_SoundIsStillPlaying_CB(handle, voice_update_callback, &voice_pool.voices[slot_index]);
        } else {
            pitch_bend = voice_pool.voices[slot_index].pitch_bend;
            parameter_mask = pitch_bend ? SET_VOLUME | SET_PITCH_BEND : SET_VOLUME;
            pan = 0;
            pitch_modifier = 0;
            if (command_flags & ACTION_PAN) {
                pan = calculate_voice_pan_r(&voice_pool.voices[slot_index], &voice_pool.voices[slot_index].position,
                                            listener_matrix);
                parameter_mask |= SET_PAN;
            }
            if (actions[slot_index] & ACTION_DOPPLER) {
                parameter_mask |= SET_PITCH;
                pitch_modifier =
                    snd_GetDopplerPitchMod(truncate_float_to_s32_r(radial_velocities[slot_index] * 300.0f));
            }
            if (underwater && !(voice_pool.voices[slot_index].definition->sound_flags & SOUND_SAME_PITCH_IN_WATER)) {
                parameter_mask |= SET_PITCH;
                pitch_modifier -= PITCH_UNDER_WATER;
            }
            {
                s32 state = voice_pool.voices[slot_index].state;
                if (state != VOICE_NEW) {
                    snd_set_sound_params_cb(handle, parameter_mask, voice_volumes[slot_index], pan, pitch_modifier,
                                            pitch_bend, voice_update_callback, &voice_pool.voices[slot_index]);
                } else {
                    voice_pool.voices[slot_index].state = VOICE_STARTING;
                    snd_play_sound_vol_pan_pmpb(voice_pool.voices[slot_index].definition->bank,
                                                voice_pool.voices[slot_index].definition->number,
                                                voice_volumes[slot_index], pan, pitch_modifier, pitch_bend,
                                                voice_start_callback, &voice_pool.voices[slot_index]);
                }
            }
        }
    }

    music_Update();
    snd_release_command_batches();
    snd_FlushSoundCommands();
    snd_hold_command_batches();
    voice_pool.probe_ignore = 0;
    return 0;
}

/* Loads a bank of sounds from the disc and returns its number, or 0 while another one loads. */
int load_audio_bank_by_location(void *sector) {
    SoundVoices *pool = &voice_pool;
    int bank = 0;

    if (pool->bank_loads == 0) {
        pool->bank_loads = 1;
        sce_cd_sync(0);
        bank = snd_BankLoadByLoc(sector, 0);
        snd_StreamSafeCheckCDIdle(1);
        snd_StreamSafeCdSync(0);
        snd_ResolveBankXREFS();
        pool->bank_loads = 0;
    }
    return bank;
}

/* Padding: the next function starts at a multiple of 16. */
__asm__(".section .text\n\tnop\n\tnop\n\tnop\n");

/* KEPT: a row of the pool starts one SoundVoice before its voice. */

/* Stops the sound of a voice. INDEX may be -1: none. */
void release_voice_slot(int index) {
    if (index >= 0) {
        VoicePoolRow *row = VOICE_ROW(index);
        u8 state = row->state;
        if (state == VOICE_NEW) {
            row->owner = 0;
            row->owner_context = 0;
            row->state = VOICE_FREE;
        } else if (state != VOICE_FREE && state != VOICE_STOPPING) {
            row->state = VOICE_STOP;
        }
    }
}

/* Each selected voice is reached relative to the pool base. */
typedef struct {
    u8 header[sizeof(SoundVoice)]; /* the voices are that far into voice_pool */
    SoundVoice voice;
} VoicePoolWindow;
#define POSITION_IN_WINDOW ((int)&((VoicePoolWindow *)0)->voice.position)
typedef struct {
    Vec4f value;
    u8 pad10[96];
} VoicePositionRecord;
extern Hero g_hero;
extern VoicePositionRecord voice_positions[]; /* voice_pool.voices[].position */
extern u8 voice_pool_voices_b[] __asm__("D_0013E6C0"); /* voice_pool.voices */

#define VOICES_FOR_ALL 26 /* the last four are for the hero */

s32 func_0022EB08_r(VoiceDefinition *, u32, Moby *, Vec4f *, s32) __asm__("func_0022EB08");

/* allocate_voice_slot: takes a free voice for a sound. The last four voices are for the hero, the item in the hand and
   the menus. The sound plays at MOBY, at POSITION when there is no moby, or from everywhere with neither. Returns the
   index of the voice, or -1: none is free, the sound would be too soft, or VOICE_LOOPS is asked for a sound that does
   not loop (or the other way round).
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/textbin/fun_0022d7f0.c, allocate_voice_slot. */
s32 func_0022EB08_r(VoiceDefinition *definition, u32 flags, Moby *moby, Vec4f *position, s32 volume) {
    s32 volume_offset;
    s32 pitch_bend_max;
    s32 pitch_bend_min;
    s32 slot_index;
    s32 result;
    s32 slot_limit;
    s32 pitch_bend;
    s32 source_inactive;
    VoicePoolWindow *committed_slot;
    VoicePoolWindow *slot;
    VoicePoolWindow *pitch_slot;
    VoicePoolWindow *position_slot;

    source_inactive = definition->loops == 0;
    if ((flags & VOICE_LOOPS) == 0) {
        if ((source_inactive ^ 1) != 0) {
            result = -1;
            goto return_result;
        }
        slot_limit = VOICES_FOR_ALL;
        goto check_moby;
    } else {
        if (source_inactive) {
            result = -1;
            goto return_result;
        }
        slot_limit = VOICES_FOR_ALL;
    }
check_moby:
    if (moby == 0) {
        goto find_free_slot;
    }
    if ((Moby *)g_hero.moby == moby) {
        goto use_extended_pool;
    }
    if ((Moby *)g_hero.items[0].moby == moby) {
        goto use_extended_pool;
    }
    if (moby->oclass != MOBY_CLASS_MENU_PANEL) {
        goto find_free_slot;
    }
use_extended_pool:
    slot_limit = VOICE_COUNT;
find_free_slot:
    for (slot_index = 0; slot_index < slot_limit; slot_index++) {
        if (voice_pool.voices[slot_index].state == VOICE_FREE) {
            break;
        }
    }
    if (slot_index >= slot_limit) {
        goto allocation_failed;
    }
    slot = (VoicePoolWindow *)((u8 *)&voice_pool + slot_index * sizeof(SoundVoice));
    slot->voice.definition = definition;
    slot->voice.number = (u16)definition->number;
    slot->voice.sound = -1;
    slot->voice.volume = volume;
    slot->voice.moby = 0;
    slot->voice.owner_context = 0;
    qzero(&voice_pool.voices[slot_index].position_offset);
    if (position != 0) {
        goto set_position;
    }
    if (moby == 0) {
        goto clear_position;
    }
set_position:
    if (moby == 0) {
        goto copy_explicit_position;
    }
    qcopy(&voice_positions[slot_index].value, &moby->pos);
    position_slot = (VoicePoolWindow *)((u8 *)voice_positions + slot_index * sizeof(SoundVoice) - POSITION_IN_WINDOW);
    position_slot->voice.position.f[2] += 1.0f;
    goto calculate_volume;
copy_explicit_position:
    qcopy(&voice_positions[slot_index].value, position);
    goto calculate_volume;
clear_position:
    flags |= VOICE_FULL_VOLUME | VOICE_NO_PAN;
    clear_vector(&voice_positions[slot_index].value);
calculate_volume:
    if (flags & VOICE_FULL_VOLUME) {
        goto commit_if_audible;
    }
    volume_offset = slot_index * sizeof(SoundVoice);
    result =
        calculate_voice_volume_r((SoundVoice *)(voice_pool_voices_b + volume_offset),
                                 (Vec4f *)(voice_pool_voices_b + volume_offset + (int)&((SoundVoice *)0)->position));
    goto check_calculated_volume;
commit_if_audible:
    result = volume;
check_calculated_volume:
    if (result < VOICE_MIN_VOLUME) {
        result = -1;
        goto return_result;
    }
    committed_slot = (VoicePoolWindow *)((u8 *)&voice_pool + slot_index * sizeof(SoundVoice));
    committed_slot->voice.flags = flags;
    committed_slot->voice.state = VOICE_NEW;
    committed_slot->voice.occlusion_history_position = 0;
    pitch_bend_max = definition->pitch_bend_max;
    pitch_bend_min = definition->pitch_bend_min;
    if (pitch_bend_max != pitch_bend_min) {
        pitch_bend = random_integer_below(pitch_bend_max - pitch_bend_min) + definition->pitch_bend_min;
    } else {
        pitch_bend = pitch_bend_max;
    }
    pitch_slot = (VoicePoolWindow *)((u8 *)&voice_pool + slot_index * sizeof(SoundVoice));
    pitch_slot->voice.pitch_bend = pitch_bend;
    pitch_slot->voice.handle = VOICE_PENDING;
    goto return_index;
allocation_failed:
    slot_index = -1;
return_index:
    result = slot_index;
return_result:
    return result;
}

/* Plays sound SOUND of the class of MOBY at that moby. Returns the index of the voice, or -1. */
int Moby_PlaySound(int sound, int flags, Moby *moby) {
    MobyClass *class;
    VoiceDefinition *sounds;
    int voice;

    if (moby == 0) {
        return -1;
    }
    class = moby->pclass;
    if (class == 0) {
        return -1;
    }
    sounds = class->sounds;
    if (sounds == 0) {
        return -1;
    }
    if (sound >= class->sound_count) {
        return -1;
    }
    voice = allocate_voice_slot(&sounds[sound], flags, moby, 0, VOICE_MAX_VOLUME);
    if (voice >= 0) {
        VoicePoolRow *row = VOICE_ROW(voice);
        row->owner = moby;
        row->linked_index = sound;
    }
    return voice;
}

extern VoiceDefinition *level_sound_defs MACRO_ADDR;

/* As Moby_PlaySound, with one of the sounds that all levels have. */
int Moby_PlayCommonSound(int sound, int flags, Moby *moby) {
    int voice;

    if (sound >= bank_sound_count) {
        return -1;
    }
    voice = allocate_voice_slot(&level_sound_defs[sound], flags, moby, 0, VOICE_MAX_VOLUME);
    if (voice >= 0) {
        VoicePoolRow *row = VOICE_ROW(voice);
        row->owner = moby;
        row->linked_index = sound;
    }
    return voice;
}

extern int level_sound_def_count MACRO_ADDR;

/* As Moby_PlaySound, with one of the sounds of this level, which come after those of all levels. */
int Moby_PlayLevelSound(int level_sound, int flags, Moby *moby) {
    int sound;
    int voice;
    VoicePoolRow *row;

    sound = level_sound + bank_sound_count;
    if (sound >= level_sound_def_count) {
        return -1;
    }
    voice = allocate_voice_slot(&level_sound_defs[sound], flags, moby, 0, VOICE_MAX_VOLUME);
    if (voice >= 0) {
        row = VOICE_ROW(voice);
        row->owner = moby;
        row->linked_index = sound;
    }
    return voice;
}

LINKER_REMNANT("asm/remnants/text", func_0022EF50);

/* KEPT: the pool through a function, as retail takes its address again for each read. */
static inline SoundVoices *SndSys(void) {
    return &voice_pool;
}

/* Runs what plays sounds by itself in the level. One of them may add more. */
void run_sound_updaters(void) {
    s32 i;

    for (i = 0; i < SndSys()->updater_count; i++) {
        /* KEPT: the offset first */
        SoundUpdater *updater = (SoundUpdater *)(i * sizeof(SoundUpdater) + (s32)SndSys()->updaters);

        if (updater->update != 0) {
            updater->update(updater);
        }
    }
}

/* Padding: the next function starts at a multiple of 16. */
__asm__(".section .text\n\tnop\n\tnop\n");

extern s32 snd_FlushSoundCommands_r() __asm__("func_0012DDC0");
extern s32 snd_StopAllSounds();
extern s32 snd_release_command_batches_r() __asm__("func_0012EC40");

/* Stops all sounds and frees their voices. Music and speech have music_Stop.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/audio/voices/sound_stop_all_sounds.c, sound_stop_all_sounds. */
void sound_StopAllSounds(void) {
    s32 i;
    SoundVoices *pool;
    s32 row;
    s32 end;

    snd_release_command_batches_r();
    snd_FlushSoundCommands_r();
    snd_StopAllSounds();
    while (snd_FlushSoundCommands_r() != 0) {
    }
    for (i = 0; i < 4; i++) {
        qzero(&voice_pool.listener_history[i]);
    }
    pool = &voice_pool;
    pool->listener_history_position = 0;
    /* KEPT: as in initialize_gameplay_sound_system */
    row = (s32)pool;
    end = row + VOICE_COUNT * sizeof(SoundVoice);
    do {
        ((SoundVoice *)row)[1].handle = 0;
        ((SoundVoice *)row)[1].state = VOICE_FREE;
        row += sizeof(SoundVoice);
    } while (row < end);
}

/* The answers of the sound driver. The second argument says what they are for; the first is the number of the sound,
   and 0 if there is none. */

/* Stores the number at ARG. */
void store_handle_callback(int handle, long arg) {
    int *target = (int *)(int)arg;
    if (target != 0) {
        *target = handle;
    }
}

/* A sound started, or could not. */
void voice_start_callback(int handle, long arg) {
    SoundVoice *voice = (SoundVoice *)(int)arg;
    if (voice != 0) {
        voice->handle = handle;
        if (handle != 0) {
            if (voice->state == VOICE_STARTING) {
                voice->state = VOICE_PLAYING;
            }
        } else {
            voice->moby = 0;
            voice->owner_context = 0;
            voice->state = VOICE_FREE;
        }
    }
}

/* A sound still plays, or is over: then its voice is free. */
void voice_update_callback(int handle, long arg) {
    SoundVoice *voice = (SoundVoice *)(int)arg;
    if (voice != 0) {
        voice->handle = handle;
        if (handle == 0) {
            voice->moby = 0;
            voice->owner_context = 0;
            voice->state = VOICE_FREE;
        }
    }
}

LINKER_REMNANT("asm/remnants/text", func_0022F120);
