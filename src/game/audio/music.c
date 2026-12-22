/*
 * Music and speech, played as streams from the disc. There are three channels (cd_read_state): the music, the
 * speech, and the piece that leads from one music track to another.
 *
 * The sound driver answers later, by calling a function of stream.c. Until then the number of a channel is
 * STREAM_PENDING, and nothing more is asked of it. music_Update steps all of this once a frame. See
 * docs/game/audio.md.
 *
 * music.cpp in the original source; text 0x2161E0-0x217588. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "structs/help.h"
#include "structs/music.h"
#include "structs/disc.h"
#include "core/sound/989snd.h"
#include "asm_functions/executable.h"
#include "structs/level_records.h"

extern struct MusicStreamState cd_read_state;
extern struct DiscTable disc_table;
extern s32 g_game_language MACRO_ADDR;
extern int gHelpDeskVoice_v __asm__("D_0015EF1C")
    MACRO_ADDR; /* a byte; KEPT: as an int, for the address that retail uses */
extern s32 dialogue_track_table_by_lang[][150]; /* by language: where the help voices are on the disc */
extern struct MusicStreamChannel music_player_dialogue; /* cd_read_state.secondary */

/* The sounds of a cutscene on the disc, 592 bytes for each scene. */
typedef struct {
    s32 streams[6]; /* by language */
    u8 pad18[568];
} SceneSounds;
extern SceneSounds scene_sounds[];

extern void finish_audio_stream_read(int);
extern void music_secondary_start_callback(int, long);
extern void music_primary_preseek_callback(int, long);
extern void music_primary_start_callback(int, long);
extern void music_primary_replace_callback(int, long);
extern void music_transition_start_callback(int, long);

/* How the sound driver plays a stream (the ninth argument of snd_PlayVAGStreamByLocEx_CB). */
#define STREAM_START_PAUSED 1 /* until snd_ContinueVAGStream */
#define STREAM_LOOP 4
#define STREAM_FROM_CD 32 /* (assumed) */

/* The volume group of a stream. */
#define STREAM_GROUP_MUSIC 1
#define STREAM_GROUP_SPEECH 2

#define STREAM_VOLUME_MAX 1024
#define STREAM_POLL_FRAMES 10
#define STREAM_TIME_UNKNOWN 48000 /* as long as the driver did not say how much is left */

extern void register_audio_stream_callback(void);
/* Sets up the sound streams: no track plays and none is wanted. */
void reset_music(void) {
    struct MusicStreamState *music = &cd_read_state;

    music->cd_mode.trycount = 32;
    music->unk_00 = 0;
    music->cd_mode.spindlctrl = 0;
    music->cd_mode.datapattern = 0;
    music->cd_mode.pad = 0;
    music->primary.handle = 0;
    music->primary.state = STREAM_NONE;
    music->secondary.handle = 0;
    music->secondary.state = STREAM_NONE;
    music->transition.handle = 0;
    music->transition.state = STREAM_NONE;
    music->requested_track = music->queued_secondary_track = -1;
    snd_InitVAGStreamingEx(4, 61440, 0, 1);
    while (snd_FlushSoundCommands() != 0) {
    }
    register_audio_stream_callback();
}

/* Has the sound driver tell us when a read from the disc is done. */
/* FAKEMATCH: a redeclaration with another type can steer how the global is addressed. */
void register_audio_stream_callback(void) {
    snd_StreamSafeCdCallback(finish_audio_stream_read);
}

/* Loads speech 60000 and up into the second channel, if that is free. It waits there, paused, for
   continue_audio_stream_if_ready. The next ones do the same for the other ranges. */
void music_start_track_60000(int track, int flags, int volume) {
    struct DiscTable *files = &disc_table;
    int i = track - 60000;
    int stream;
    struct MusicStreamState *music;

    stream = files->music_60000[i].sector;
    if (stream == 0) {
        return;
    }
    music = &cd_read_state;
    if (music->secondary.handle != 0) {
        return;
    }
    music->secondary.handle = STREAM_PENDING;
    music->secondary.state = STREAM_STARTING;
    music->secondary.track = track;
    music->secondary.flags = flags;
    music->secondary.poll_interval = STREAM_POLL_FRAMES;
    music->secondary.remaining_time = STREAM_TIME_UNKNOWN;
    music->secondary.volume = volume;
    music->secondary.crossfade_enabled = 0;
    snd_PlayVAGStreamByLocEx_CB(stream, 0, 0, 0, volume, 0, STREAM_GROUP_SPEECH, 0,
                                STREAM_FROM_CD | STREAM_START_PAUSED, music_secondary_start_callback,
                                (long)(unsigned int)&music->secondary);
}

/* Speech 50000 and up, which the disc has in every language. */
void music_start_track_50000(int track, int flags, int volume) {
    struct DiscTable *files = &disc_table;
    int i = track - 50000;
    int stream;
    struct MusicStreamState *music;

    stream = files->music_50000[i][g_game_language];
    if (stream == 0) {
        return;
    }
    music = &cd_read_state;
    if (music->secondary.handle != 0) {
        return;
    }
    music->secondary.handle = STREAM_PENDING;
    music->secondary.state = STREAM_STARTING;
    music->secondary.track = track;
    music->secondary.flags = flags;
    music->secondary.poll_interval = STREAM_POLL_FRAMES;
    music->secondary.remaining_time = STREAM_TIME_UNKNOWN;
    music->secondary.volume = volume;
    music->secondary.crossfade_enabled = 0;
    snd_PlayVAGStreamByLocEx_CB(stream, 0, 0, 0, volume, 0, STREAM_GROUP_SPEECH, 0,
                                STREAM_FROM_CD | STREAM_START_PAUSED, music_secondary_start_callback,
                                (long)(unsigned int)&music->secondary);
}

/* Speech and the sounds of the ship scenes, 40000 and up. */
void music_start_track_40000(int track, int flags, int volume) {
    struct DiscTable *files = &disc_table;
    int i = track - 40000;
    int stream;
    struct MusicStreamState *music;

    stream = files->music_40000[i].sector;
    if (stream == 0) {
        return;
    }
    music = &cd_read_state;
    if (music->secondary.handle != 0) {
        return;
    }
    music->secondary.handle = STREAM_PENDING;
    music->secondary.state = STREAM_STARTING;
    music->secondary.track = track;
    music->secondary.flags = flags;
    music->secondary.poll_interval = STREAM_POLL_FRAMES;
    music->secondary.remaining_time = STREAM_TIME_UNKNOWN;
    music->secondary.volume = volume;
    music->secondary.crossfade_enabled = 0;
    snd_PlayVAGStreamByLocEx_CB(stream, 0, 0, 0, volume, 0, STREAM_GROUP_SPEECH, 0,
                                STREAM_FROM_CD | STREAM_START_PAUSED, music_secondary_start_callback,
                                (long)(unsigned int)&music->secondary);
}

/* The voice of the help desk, 30000 and up. It plays without sound when the player turned the voice off. */
void music_start_help_voice(int track, int flags, int volume) {
    int *stream = (int *)((char *)dialogue_track_table_by_lang + (track * 4 + g_game_language * 600));
    struct MusicStreamState *music;

    if (*stream == 0) {
        return;
    }
    music = &cd_read_state;
    if (music->secondary.handle != 0) {
        return;
    }
    music->secondary.handle = STREAM_PENDING;
    music->secondary.state = STREAM_STARTING;
    music->secondary.track = track;
    music->secondary.flags = flags;
    music->secondary.poll_interval = STREAM_POLL_FRAMES;
    music->secondary.remaining_time = STREAM_TIME_UNKNOWN;
    music->secondary.volume = volume;
    music->secondary.crossfade_enabled = 0;
    snd_PlayVAGStreamByLocEx_CB(*stream, 0, 0, 0, *(u8 *)&gHelpDeskVoice_v ? volume : 0, 0, STREAM_GROUP_SPEECH, 0,
                                STREAM_FROM_CD | STREAM_START_PAUSED, music_secondary_start_callback,
                                (long)(unsigned int)&music_player_dialogue);
}

/* Speech 20000 and up. */
void music_start_track_20000(int track, int flags, int volume) {
    struct DiscTable *files = &disc_table;
    int i = track - 20000;
    int stream;
    struct MusicStreamState *music;

    stream = files->music_20000[i].sector;
    if (stream == 0) {
        return;
    }
    music = &cd_read_state;
    if (music->secondary.handle != 0) {
        return;
    }
    music->secondary.handle = STREAM_PENDING;
    music->secondary.state = STREAM_STARTING;
    music->secondary.track = track;
    music->secondary.flags = flags;
    music->secondary.poll_interval = STREAM_POLL_FRAMES;
    music->secondary.remaining_time = STREAM_TIME_UNKNOWN;
    music->secondary.volume = volume;
    music->secondary.crossfade_enabled = 0;
    snd_PlayVAGStreamByLocEx_CB(stream, 0, 0, 0, volume, 0, STREAM_GROUP_SPEECH, 0,
                                STREAM_FROM_CD | STREAM_START_PAUSED, music_secondary_start_callback,
                                (long)(unsigned int)&music->secondary);
}

/* Speech 10000 and up. */
void music_start_track_10000(int track, int flags, int volume) {
    struct DiscTable *files = &disc_table;
    int i = track - 10000;
    int stream;
    struct MusicStreamState *music;

    stream = files->music_10000[i].sector;
    if (stream == 0) {
        return;
    }
    music = &cd_read_state;
    if (music->secondary.handle != 0) {
        return;
    }
    music->secondary.handle = STREAM_PENDING;
    music->secondary.state = STREAM_STARTING;
    music->secondary.track = track;
    music->secondary.flags = flags;
    music->secondary.poll_interval = STREAM_POLL_FRAMES;
    music->secondary.remaining_time = STREAM_TIME_UNKNOWN;
    music->secondary.volume = volume;
    music->secondary.crossfade_enabled = 0;
    snd_PlayVAGStreamByLocEx_CB(stream, 0, 0, 0, volume, 0, STREAM_GROUP_SPEECH, 0,
                                STREAM_FROM_CD | STREAM_START_PAUSED, music_secondary_start_callback,
                                (long)(unsigned int)&music->secondary);
}

/* Loads any speech into the second channel. Below 10000 it is the sound of a cutscene, in the language of the
   player. */
void music_start_track_by_id(int track, int flags, int volume) {
    int stream;
    struct MusicStreamState *music;

    if (track >= 60000) {
        music_start_track_60000(track, flags, volume);
        return;
    }
    if (track >= 50000) {
        music_start_track_50000(track, flags, volume);
        return;
    }
    if (track >= 40000) {
        music_start_track_40000(track, flags, volume);
        return;
    }
    if (track >= HELP_VOICE_FIRST_TRACK) {
        music_start_help_voice(track, flags, volume);
        return;
    }
    if (track >= 20000) {
        music_start_track_20000(track, flags, volume);
        return;
    }
    if (track >= 10000) {
        music_start_track_10000(track, flags, volume);
        return;
    }
    stream = *(int *)((char *)scene_sounds + track * sizeof(SceneSounds) + g_game_language * 4);
    if (stream == 0) {
        return;
    }
    music = &cd_read_state;
    if (music->secondary.handle != 0) {
        return;
    }
    music->secondary.handle = STREAM_PENDING;
    music->secondary.state = STREAM_STARTING;
    music->secondary.track = track;
    music->secondary.flags = flags;
    music->secondary.poll_interval = STREAM_POLL_FRAMES;
    music->secondary.remaining_time = STREAM_TIME_UNKNOWN;
    music->secondary.volume = volume;
    music->secondary.crossfade_enabled = 0;
    snd_PlayVAGStreamByLocEx_CB(stream, 0, 0, 0, volume, 0, STREAM_GROUP_SPEECH, 0,
                                STREAM_FROM_CD | STREAM_START_PAUSED, music_secondary_start_callback,
                                (long)(unsigned int)&music->secondary);
}

/* Lets the loaded speech sound. Returns 0 when it is not loaded yet. */
int continue_audio_stream_if_ready(void) {
    struct MusicStreamState *music = &cd_read_state;
    int stream = music->secondary.handle;
    if (stream != 0) {
        if (music->secondary.state == STREAM_READY) {
            snd_ContinueVAGStream(stream);
            music->secondary.state = STREAM_PLAYING;
            return 1;
        }
    }
    return 0;
}

/* Loads the start of music TRACK into the first channel, if that is free. It waits there, paused. */
void music_PreseekTrack(int track, int flags, int volume) {
    struct MusicStreamState *music = &cd_read_state;
    struct DiscTable *files;
    s32 *tracks;
    long stream;

    if (music->primary.handle == 0) {
        files = &disc_table;
        tracks = files->music_tracks;
        if (tracks[track] != 0) {
            music->primary.state = STREAM_STARTING;
            music->primary.track = track;
            music->primary.poll_interval = STREAM_POLL_FRAMES;
            music->primary.remaining_time = STREAM_TIME_UNKNOWN;
            music->primary.handle = STREAM_PENDING;
            music->primary.flags = flags;
            music->primary.volume = volume;
            music->primary.crossfade_enabled = 0;
            stream = tracks[track];
            snd_PlayVAGStreamByLocEx_CB(stream, 0, 0, 0, volume, 0, STREAM_GROUP_MUSIC, 0,
                                        STREAM_FROM_CD | STREAM_START_PAUSED, music_primary_preseek_callback,
                                        (long)(unsigned int)&music->primary);
        }
    }
}

/* Plays the start of music TRACK in the first channel, if that is free. music_StartTrackBody goes on after it. */
void music_StartTrack(int track, int flags, int volume) {
    struct MusicStreamState *music = &cd_read_state;
    struct DiscTable *files;
    s32 *tracks;
    long stream;

    if (music->primary.handle != 0) {
        return;
    }
    files = &disc_table;
    tracks = files->music_tracks;
    if (tracks[track] == 0) {
        return;
    }
    music->primary.state = STREAM_STARTING;
    stream = tracks[track];
    music->primary.track = track;
    music->primary.poll_interval = STREAM_POLL_FRAMES;
    music->primary.remaining_time = STREAM_TIME_UNKNOWN;
    music->primary.handle = STREAM_PENDING;
    music->primary.flags = flags;
    music->primary.volume = volume;
    music->primary.crossfade_enabled = 0;
    snd_PlayVAGStreamByLocEx_CB(stream, 0, 0, 0, volume, 0, STREAM_GROUP_MUSIC, 0, STREAM_FROM_CD,
                                music_primary_start_callback, (long)(unsigned int)&music->primary);
}

/* Puts the main part of music TRACK behind its start, which plays in the first channel. The main part is the next
   stream on the disc. */
void music_StartTrackBody(int track, int flags, int volume) {
    struct MusicStreamState *music = &cd_read_state;
    struct DiscTable *files;
    s32 *tracks;
    unsigned int playing;
    long stream;
    int body;
    int how;

    if (music->primary.state == STREAM_TO_BODY) {
        return;
    }
    playing = music->primary.handle;
    if (playing == 0 || playing == STREAM_PENDING) {
        return;
    }
    files = &disc_table;
    tracks = files->music_tracks;
    body = track + 1;
    if (tracks[body] == 0) {
        return;
    }
    stream = tracks[body];
    how = (flags & TRACK_REPEATS) ? STREAM_FROM_CD | STREAM_LOOP : STREAM_FROM_CD;
    music->primary.track = track;
    music->primary.flags = flags;
    music->primary.state = STREAM_TO_BODY;
    music->primary.poll_interval = STREAM_POLL_FRAMES;
    music->primary.remaining_time = STREAM_TIME_UNKNOWN;
    music->primary.volume = volume;
    music->primary.crossfade_enabled = 0;
    snd_PlayVAGStreamByLocEx_CB(stream, 0, 0, 0, volume, 0, STREAM_GROUP_MUSIC, playing, how,
                                music_primary_replace_callback, (long)(unsigned int)&music->primary);
}

/* Padding: the next function starts at a multiple of 8. */
__asm__(".section .text\n\tnop\n");

/* Plays stream BRIDGE, the piece that leads from the music of now to music TRACK, in the third channel. Returns 0
   when that is not free or there is no such stream. */
int music_Transition(int track, int bridge, int flags, int volume) {
    struct MusicStreamState *music = &cd_read_state;
    struct DiscTable *files;
    s32 *tracks;
    long stream;

    if (music->transition.handle == 0) {
        files = &disc_table;
        tracks = files->music_tracks;
        if (tracks[bridge] != 0) {
            music->transition.flags = flags;
            stream = tracks[bridge];
            music->transition.poll_interval = STREAM_POLL_FRAMES;
            music->transition.remaining_time = STREAM_TIME_UNKNOWN;
            music->transition.handle = STREAM_PENDING;
            music->transition.track = track;
            music->transition.state = STREAM_STARTING;
            music->transition.crossfade_enabled = 1;
            music->transition.volume = volume;
            snd_PlayVAGStreamByLocEx_CB(stream, 0, 0, 0, volume, 0, STREAM_GROUP_MUSIC, 0, STREAM_FROM_CD,
                                        music_transition_start_callback, (long)(unsigned int)&music->transition);
        } else {
            return 0;
        }
    } else {
        return 0;
    }
    return 1;
}

/* Asks for music TRACK. If music plays, stream BRIDGE leads to it; -1: none. */
void Music_QueueTrack(int track, int bridge) {
    struct MusicStreamState *music = &cd_read_state;

    if (music->primary.track == track) {
        if (music->requested_track == -1) {
            return;
        }
    }
    if (music->primary.state == STREAM_NONE) {
        if (music->transition.state == STREAM_NONE) {
            music->primary.track = track;
            return;
        }
    }
    {
        struct MusicStreamState *state = &cd_read_state;
        state->requested_track = track;
        state->requested_transition_track = bridge;
    }
}

/* Stops all music and speech at once. A track that was asked for stays in the first channel for the next start. */
void music_Stop(void) {
    /* A stream that is still starting has no number yet to stop it by. */
    {
        struct MusicStreamState *music;
        while (music = &cd_read_state, music->primary.handle == STREAM_PENDING) {
            snd_FlushSoundCommands();
        }
    }
    {
        struct MusicStreamState *music;
        while (music = &cd_read_state, music->transition.handle == STREAM_PENDING) {
            snd_FlushSoundCommands();
        }
    }
    {
        struct MusicStreamState *music;
        while (music = &cd_read_state, music->secondary.handle == STREAM_PENDING) {
            snd_FlushSoundCommands();
        }
    }
    snd_StopAllStreams();
    while (snd_FlushSoundCommands() != 0) {
    }
    snd_StreamSafeCheckCDIdle(1);
    {
        struct MusicStreamState *music = &cd_read_state;
        music->primary.state = STREAM_NONE;
        music->primary.flags = 0;
        music->primary.handle = 0;
        if (music->requested_track != -1) {
            music->primary.track = music->requested_track;
        }
        music->secondary.state = STREAM_NONE;
        music->secondary.flags = 0;
        music->secondary.handle = 0;
        music->transition.state = STREAM_NONE;
        music->transition.flags = 0;
        music->transition.handle = 0;
        music->crossfade_state = CROSSFADE_NONE;
        music->requested_track = -1;
        music->requested_transition_track = -1;
    }
}

/* Pauses the music, and the speech too with SPEECH_TOO. */
void music_Pause(int speech_too) {
    if (speech_too != 0) {
        cd_read_state.secondary.pause_timer = 0;
        cd_read_state.secondary.pause_flags = STREAM_PAUSED;
    }
    cd_read_state.transition.pause_timer = 0;
    cd_read_state.primary.pause_flags = STREAM_PAUSED;
    cd_read_state.primary.pause_timer = 0;
    cd_read_state.transition.pause_flags = STREAM_PAUSED;
}

/* Lets music and speech go on. */
void music_Unpause(void) {
    struct MusicStreamState *music = &cd_read_state;
    music->primary.pause_flags = STREAM_UNPAUSED;
    music->transition.pause_flags = STREAM_UNPAUSED;
    music->secondary.pause_flags = STREAM_UNPAUSED;
}

extern void music_remaining_time_callback(int, long);
extern void set_sound_handle_id(int, long);
extern void music_channel_ready_callback(int, long);

/* Looks after one channel: stops it, pauses it or lets it go on, and asks the driver whether it is loaded, how much is
   left of it and whether it still plays. */
void music_UpdateStream(struct MusicStreamChannel *channel) {
    int stream;

    if (channel->state != STREAM_TO_BODY && channel->handle != 0 && channel->handle != STREAM_PENDING) {
        if (channel->state == STREAM_STOP) {
            if (channel->handle != 0) {
                snd_stop_sound(channel->handle);
                channel->state = STREAM_STOPPING;
            } else {
                channel->state = STREAM_NONE;
            }
        } else if (channel->state == STREAM_STOPPING) {
            if (channel->handle == 0) {
                channel->state = STREAM_NONE;
            }
        }
        if (channel->handle == 0) {
            return;
        }
        if (channel->pause_flags & STREAM_PAUSED_BIT) {
            if (!(channel->state & STREAM_PAUSED_BIT)) {
                snd_PauseVAGStream(channel->handle);
                channel->state |= STREAM_PAUSED_BIT;
            }
            if (FastDecTimer(&channel->pause_timer) == 2) {
                channel->pause_flags = STREAM_UNPAUSED;
            }
        } else if (channel->state & STREAM_PAUSED_BIT) {
            snd_ContinueVAGStream(channel->handle);
            channel->state ^= STREAM_PAUSED_BIT;
        }
        if (channel->state & STREAM_PAUSED_BIT) {
            return;
        }
        if (channel->state == STREAM_STARTING || channel->state == STREAM_IN_START ||
            channel->state == STREAM_TO_BODY) {
            return;
        }
        if (channel->state != STREAM_BUFFERING && channel->state != STREAM_READY) {
            /* The answer puts the number back, or 0 when it is over. */
            stream = channel->handle;
            channel->handle = STREAM_PENDING;
            snd_GetVAGStreamTimeRemaining_CB(stream, music_remaining_time_callback, (long)(unsigned int)channel);
            snd_SoundIsStillPlaying_CB(stream, set_sound_handle_id, (long)(unsigned int)channel);
            return;
        }
        if (channel->handle != STREAM_PENDING && channel->state == STREAM_BUFFERING) {
            snd_IsVAGStreamBuffered_CB(channel->handle, music_channel_ready_callback, (long)(unsigned int)channel);
        }
    } else if (channel->state == STREAM_ENDED || channel->handle == 0) {
        channel->state = STREAM_NONE;
    }
}

/* Each frame: starts the music that is asked for, moves from one track to the next, looks after the channels and the
   reads from the disc.

   A change of music: the bridge plays in the third channel while the old track fades out, the new track loads, and
   starts when the bridge is nearly over.

   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/audio/music/music_update.c, music_update. */
void music_Update(void) {
    s8 requested_track;
    s32 fade_volume;
    s32 handle;
    s16 read_state;

    if (cd_read_state.updates_suspended != 0) {
        return;
    }
    if (!(cd_read_state.primary.pause_flags & STREAM_PAUSED_BIT) &&
        !(cd_read_state.primary.state & STREAM_PAUSED_BIT)) {
        if (cd_read_state.primary.handle == 0 && (cd_read_state.primary.flags & TRACK_REPEATS) &&
            cd_read_state.requested_track == -1) {
            music_StartTrack(cd_read_state.primary.track, (s16)cd_read_state.primary.flags,
                             cd_read_state.primary.volume);
        } else if (cd_read_state.primary.state != STREAM_TO_BODY && cd_read_state.primary.handle != 0) {
            if (cd_read_state.primary.handle != STREAM_PENDING && cd_read_state.primary.state == STREAM_IN_START) {
                music_StartTrackBody(cd_read_state.primary.track, cd_read_state.primary.flags,
                                     cd_read_state.primary.volume);
            }
        }
    }
    if (fast_dec_timer(&cd_read_state.retry_timer) != 0) {
        requested_track = cd_read_state.requested_track;
        if (requested_track != -1 && cd_read_state.crossfade_state == CROSSFADE_NONE) {
            if (cd_read_state.primary.track != requested_track) {
                if (cd_read_state.requested_transition_track == -1 ||
                    music_Transition(requested_track, cd_read_state.requested_transition_track,
                                     cd_read_state.primary.flags, cd_read_state.primary.volume) != 0) {
                    cd_read_state.retry_timer = scale_game_frame_count(7) * 60.0f;
                }
            } else {
                cd_read_state.requested_track = -1;
            }
        }
    }
    if (cd_read_state.queued_secondary_track >= 0) {
        if (cd_read_state.secondary.handle != 0) {
            if ((u16)cd_read_state.secondary.state - STREAM_STOPPING >= 2U) {
                cd_read_state.secondary.state = STREAM_STOP;
            }
        } else {
            music_start_track_by_id(cd_read_state.queued_secondary_track, 0, STREAM_VOLUME_MAX);
            cd_read_state.queued_secondary_track = -1;
        }
    }
    if (cd_read_state.primary.state != STREAM_TO_BODY && cd_read_state.primary.handle != STREAM_PENDING &&
        !(cd_read_state.primary.pause_flags & STREAM_PAUSED_BIT) &&
        !(cd_read_state.primary.state & STREAM_PAUSED_BIT) &&
        !(cd_read_state.transition.pause_flags & STREAM_PAUSED_BIT) &&
        !(cd_read_state.transition.state & STREAM_PAUSED_BIT)) {
        switch (cd_read_state.crossfade_state) {
            case CROSSFADE_FADE_OUT:
                fade_volume = cd_read_state.primary.volume *
                              (cd_read_state.crossfade_interval -
                               (cd_read_state.crossfade_remaining_time - cd_read_state.transition.remaining_time)) /
                              cd_read_state.crossfade_interval;
                if (fade_volume <= 0 ||
                    ((cd_read_state.transition.state != STREAM_PLAYING ||
                      cd_read_state.transition.crossfade_enabled == 0) &&
                     cd_read_state.transition.handle == 0) ||
                    (handle = cd_read_state.primary.handle) == 0) {
                    cd_read_state.crossfade_state = CROSSFADE_LOAD;
                    cd_read_state.primary.state = STREAM_STOP;
                } else if (cd_read_state.primary.state != STREAM_TO_BODY) {
                    /* The answer puts the number back. */
                    cd_read_state.primary.handle = STREAM_PENDING;
                    snd_set_sound_params_cb(handle, 5, fade_volume, 0, 0, 0, set_sound_handle_id,
                                            (s64)&cd_read_state.primary.handle);
                }
                break;
            case CROSSFADE_LOAD:
                if (cd_read_state.primary.state == STREAM_NONE &&
                    (cd_read_state.transition.crossfade_enabled != 0 || cd_read_state.transition.handle == 0)) {
                    music_PreseekTrack(cd_read_state.requested_track, cd_read_state.primary.flags,
                                       cd_read_state.primary.volume);
                    cd_read_state.requested_track = -1;
                    cd_read_state.crossfade_state = CROSSFADE_WAIT;
                }
                break;
            case CROSSFADE_WAIT:
                if (cd_read_state.primary.state == STREAM_READY) {
                    if (cd_read_state.transition.remaining_time < cd_read_state.crossfade_interval ||
                        cd_read_state.transition.state != STREAM_PLAYING ||
                        (cd_read_state.transition.crossfade_enabled == 0 && cd_read_state.transition.handle == 0)) {
                        snd_ContinueVAGStream(cd_read_state.primary.handle);
                        cd_read_state.primary.state = STREAM_IN_START;
                        cd_read_state.crossfade_state = CROSSFADE_END;
                    }
                }
                break;
            case CROSSFADE_END:
                if (cd_read_state.transition.state != STREAM_PLAYING ||
                    cd_read_state.transition.crossfade_enabled == 0) {
                    cd_read_state.crossfade_state = CROSSFADE_NONE;
                }
                break;
        }
    }
    music_UpdateStream(&cd_read_state.primary);
    music_UpdateStream(&cd_read_state.transition);
    music_UpdateStream(&cd_read_state.secondary);
    if (cd_read_state.break_requested != 0) {
        if (snd_StreamSafeCdSync(1) == 0) {
            cd_read_state.read_state = CD_READ_IDLE;
            cd_read_state.break_requested = 0;
        }
    } else {
        read_state = cd_read_state.read_state;
        if (read_state == CD_READ_AGAIN) {
            cd_read_state.read_state = CD_READ_IDLE;
            start_audio_stream_read(cd_read_state.read_dst, cd_read_state.read_sector, cd_read_state.read_sector_count);
            if (cd_read_state.read_state == CD_READ_IDLE) {
                cd_read_state.read_state = read_state;
            }
        }
    }
}
