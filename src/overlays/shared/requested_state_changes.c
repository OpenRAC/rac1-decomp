/* Asks for another reverb. Starts at 0x002A2C90 (was sound_002A2C90.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/voice.h"

extern SoundVoices voice_pool;

/* Changes the reverb of all sounds, for the box OWNER in which the listener is (0: none). What differs from now is
   marked in reverb_commands, and sound_update sends it: with a new type, delay or feedback all four values, a new
   depth alone goes over by itself. update_reverb_box_emitter calls this. */
void set_reverb(int owner, int type, int depth, int delay, int feedback) {
    SoundVoices *voices = &voice_pool;
    voices->reverb_owner = (SoundUpdater *)owner;
    if (voices->reverb_type != type) {
        voices->reverb_type = type;
        voices->reverb_commands |= REVERB_NEW_TYPE;
    }
    if (voices->reverb_depth != depth) {
        voices->reverb_depth = depth;
        voices->reverb_commands |= REVERB_AUTO;
    }
    if (voices->reverb_delay != delay || voices->reverb_feedback != feedback) {
        voices->reverb_feedback = feedback;
        voices->reverb_delay = delay;
        voices->reverb_commands |= REVERB_NEW_DELAY;
    }
}
