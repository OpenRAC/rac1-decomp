#ifndef STRUCTS_VOICE_H
#define STRUCTS_VOICE_H

#include "common.h"

struct Moby;

/* What `voice_pool + i * 0x70` points at: 0x70 bytes before voice slot i, then the slot. The pool's own state fills the
 * first 0x70 bytes, so slot i really starts at 0x70 past that address. */
typedef struct VoicePoolRow {
    u8 before_slot[112];
    u32 handle;
    u8 state;
    u8 flags;
    u8 pad76[2];
    void *definition;
    u16 source_value;
    s16 linked_index;
    s32 volume;
    s32 pitch_bend;
    struct Moby *owner;
    s32 reserved8C;
    Vec4f position;
} VoicePoolRow;

/* One sound that plays. */
typedef struct SoundVoice {
    u32 handle; /* 0x00 */
    u8 state;
    u8 flags;
    u8 pad06[2];
    struct VoiceDefinition *definition; /* 0x08 */
    u16 source_value; /* 0x0C */
    s16 sound; /* 0x0E as Moby.loop_sound */
    s32 volume; /* 0x10 */
    s32 pitch_bend;
    struct Moby *moby; /* 0x18 */
    s32 owner_context;
    Vec4f position; /* 0x20 */
    Vec4f position_offset; /* 0x30 */
    u32 occlusion_history_position; /* 0x40 */
    u8 occlusion_history[36];
    u8 pad68[8];
} SoundVoice;

/* SoundVoices.reverb_commands: what sound_update sends next. */
enum ReverbCommand {
    REVERB_AUTO = 0x4, /* goes to the depth by itself */
    REVERB_OFF = 0x8,
    REVERB_ON = 0x10 /* with the stored values */
};

/* voice_pool */
typedef struct SoundVoices {
    Vec4f listener_history[4]; /* 0x000 */
    s32 listener_history_position; /* 0x040 */
    s32 pad44;
    s32 group_volume[6]; /* 0x048 */
    s32 pad60;
    s32 reverb_depth; /* 0x064 */
    u8 reverb_type;
    u8 reverb_delay;
    u8 reverb_feedback;
    u8 reverb_commands; /* 0x06B ReverbCommand */
    s32 pending_commands; /* 0x06C */
    SoundVoice voices[30]; /* 0x070 */
} SoundVoices;

#endif /* STRUCTS_VOICE_H */
