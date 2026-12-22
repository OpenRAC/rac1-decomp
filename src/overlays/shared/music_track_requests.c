/* The level programs' own calls for music. The rest of the music code is src/game/audio/music.c. Starts at 0x002664B0
   (was music_002664B0.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/music.h"

extern struct MusicStreamState cd_read_state;

/* Asks for music TRACK. When neither the music nor the bridge has a stream it is only noted: music_Update starts
   it if the channel repeats and is not paused, else the next music_StartTrack does. Otherwise it waits until
   music_Update has changed over to it, with TRANSITION_TRACK in between. The twin in the main program is
   Music_QueueTrack. */
void request_music_track(int track, int transition_track) {
    struct MusicStreamState *music = &cd_read_state;
    if (music->primary.track == track) {
        if (music->requested_track == -1)
            return; /* it plays, and nothing else is asked for */
    }
    if (music->primary.state)
        goto pending;
    if (music->transition.state)
        goto pending;
    music->primary.track = track;
    return;
pending:
    cd_read_state.requested_track = track;
    cd_read_state.requested_transition_track = transition_track;
}

/* The rest of that function, after its first test. */
INCLUDE_ASM("asm/overlays", func_L00_002664F4);

/* Gives each stream that is paused FRAMES until it goes on by itself. */
void music_set_active_track_value(int frames) {
    struct MusicStreamState *music = &cd_read_state;
    if (music->primary.pause_flags & STREAM_PAUSED_BIT)
        music->primary.pause_timer = frames;
    if (music->transition.pause_flags & STREAM_PAUSED_BIT)
        music->transition.pause_timer = frames;
    if (music->secondary.pause_flags & STREAM_PAUSED_BIT)
        music->secondary.pause_timer = frames;
}
