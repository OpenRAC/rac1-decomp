/* One function for the sounds of Gemlik Base (level 13), which the towers of the force fields use
   (space_fighters_and_rockets.c). Starts at 0x002994D0 (was sound_002994D0.c). */
#include "common.h"
#include "structs/voice.h"
#include "include_asm.h"

extern char voice_pool[];

/* A voice then plays at `offset` from its moby, turned with it, not at the moby itself. Returns 1. */
int set_voice_position(int voice, const void *offset) {
    /* KEPT: with SoundVoices.voices[voice] the function is one instruction shorter. */
    int row = voice * sizeof(SoundVoice);
    char *pool = voice_pool;
    char *offsets = pool + 160; /* SoundVoices.voices[0].position_offset */
    VoicePoolRow *voice_row = (VoicePoolRow *)(pool + row);
    voice_row->flags |= VOICE_AT_OFFSET;
    qcopy(offsets + row, offset);
    return 1;
}
