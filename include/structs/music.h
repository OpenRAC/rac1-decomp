#ifndef MUSIC_H
#define MUSIC_H

/*
 * The music streamer's channel record, laid out as the NTSC decomp's
 * audio/music/music_stream_state.h has it.
 */

#include "common.h"

/* MusicStreamChannel.state. The sound engine never frees a channel at once: STREAM_STOP asks for it. */
enum StreamState {
    STREAM_NONE = 0,
    STREAM_STARTING = 1,
    STREAM_BUFFERING = 2,
    STREAM_READY = 3, /* loaded and paused: speech waits for continue_audio_stream_if_ready, music for the bridge */
    STREAM_PLAYING = 4,
    STREAM_STOP = 5,
    STREAM_STOPPING = 6,
    STREAM_ENDED = 7,
    STREAM_IN_START = 8, /* the start of a music track plays */
    STREAM_TO_BODY = 9 /* the main part of the track is asked for, to follow the start */
};

/* MusicStreamChannel.handle while the sound driver has not answered. */
#define STREAM_PENDING 0xFFFFFFFF

/* MusicStreamChannel.flags */
#define TRACK_REPEATS 1

/* MusicStreamChannel.pause_flags. The state has the same bit while the stream stands still. */
#define STREAM_PAUSED -0x8000
#define STREAM_PAUSED_BIT 0x8000 /* to test it */
#define STREAM_UNPAUSED 4

/* MusicStreamState.crossfade_state: the change from one music track to another. */
enum CrossfadeState {
    CROSSFADE_NONE = 0,
    CROSSFADE_BRIDGE_STARTS = 1, /* set by the answer of the sound driver */
    CROSSFADE_FADE_OUT = 2,
    CROSSFADE_LOAD = 3,
    CROSSFADE_WAIT = 4,
    CROSSFADE_END = 5
};

/* MusicStreamState.read_state */
enum CdReadState { CD_READ_IDLE = 0, CD_READ_BUSY = 1, CD_READ_AGAIN = 2 /* it failed */ };

struct MusicStreamChannel {
    u32 handle; /* 0x00: the number that the sound driver gave the stream; STREAM_PENDING; 0: free */
    s16 track; /* 0x04 */
    s16 volume; /* 0x06 */
    s16 flags; /* 0x08: TRACK_... */
    s16 state; /* 0x0A: enum StreamState */
    s16 pause_flags; /* 0x0C: STREAM_PAUSED or STREAM_UNPAUSED */
    s16 pause_timer; /* 0x0E: frames until it goes on by itself; 0, the only value that is set: never */
    s16 crossfade_enabled; /* 0x10: remaining-time callback starts the crossfade */
    u8 pad_12[2];
    s32 poll_interval; /* 0x14: set to 10; nothing reads it */
    s32 remaining_time; /* 0x18: set by music_remaining_time_callback */
};

/* How sceCdRead reads (its fourth argument). */
struct MusicCdReadMode {
    u8 trycount; /* 0x20 from reset_music */
    u8 spindlctrl;
    u8 datapattern;
    u8 pad;
};

/* The state of the music streamer (cd_read_state). */
struct MusicStreamState {
    s32 unk_00; /* 0x00: only cleared, by reset_music */
    u8 pad_4[4];
    s16 read_state; /* 0x08: enum CdReadState */
    u8 break_requested; /* 0x0A: set by request_audio_stream_break */
    u8 updates_suspended; /* 0x0B: set around space transitions */
    s32 read_sector; /* 0x0C */
    s32 read_sector_count; /* 0x10 */
    s32 read_dst; /* 0x14 */
    u8 pad_18[4];
    s32 queued_secondary_track; /* 0x1C: speech to load, -1 = none; the levels add 40000 to the number of a line (l13:
                                   50000) and wait until secondary.state is STREAM_READY */
    s16 crossfade_state; /* 0x20: enum CrossfadeState */
    s8 requested_track; /* 0x22: -1 = none */
    s8 requested_transition_track; /* 0x23: the bridge to it, -1 = none */
    s32 crossfade_remaining_time; /* 0x24: of the bridge, when the fade began */
    s32 crossfade_interval; /* 0x28: how long the old track fades: a quarter of that */
    s32 retry_timer; /* 0x2C: frames; no other track starts to replace the music before that (7 s) */
    struct MusicCdReadMode cd_mode; /* 0x30: 4th sceCdRead argument */
    struct MusicStreamChannel primary; /* 0x34 */
    struct MusicStreamChannel secondary; /* 0x50 */
    struct MusicStreamChannel transition; /* 0x6C */
};

#endif /* MUSIC_H */
