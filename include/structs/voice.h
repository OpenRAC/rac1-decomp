#ifndef STRUCTS_VOICE_H
#define STRUCTS_VOICE_H

#include "common.h"
#include "structs/vector.h"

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

/* A sound of a moby class, of the level or of the game. */
typedef struct VoiceDefinition {
    f32 near; /* 0x00 how near the camera must be for near_volume */
    f32 far; /* 0x04 from here on it has far_volume */
    s32 far_volume; /* 0x08 1024 is the largest */
    s32 near_volume; /* 0x0C */
    s32 pitch_bend_min; /* 0x10 a random value between the two */
    s32 pitch_bend_max; /* 0x14 */
    u8 loops; /* 0x18 */
    u8 sound_flags; /* 0x19 enum SoundFlags */
    s16 number; /* 0x1A in the bank */
    s32 bank; /* 0x1C */
} VoiceDefinition;

/* VoiceDefinition.sound_flags */
enum SoundFlags {
    SOUND_SQUARE_FALLOFF = 1, /* the volume goes with the square of the distance */
    SOUND_THROUGH_WALLS = 2,
    SOUND_SAME_FROM_WATER = 4, /* not softer above the water when the camera is in it */
    SOUND_SAME_PITCH_IN_WATER = 8
};

/* SoundVoice.flags: how a sound is played. */
enum VoiceFlags {
    VOICE_NO_PAN = 0x1, /* comes from the middle, without the Doppler effect */
    VOICE_LOOPS = 0x4, /* only for a definition that loops */
    VOICE_STAYS = 0x8, /* at the place where the moby was */
    VOICE_FULL_VOLUME = 0x10, /* at every distance */
    VOICE_NO_DOPPLER = 0x20,
    VOICE_AT_OFFSET = 0x40 /* at position_offset from the moby, turned with it */
};

/* SoundVoice.state */
enum VoiceState {
    VOICE_FREE = 0,
    VOICE_STARTING = 1, /* the sound driver has not answered */
    VOICE_PLAYING = 2,
    VOICE_STOP = 4,
    VOICE_STOPPING = 6,
    VOICE_NEW = 7 /* sound_update starts it */
};

/* SoundVoice.handle while the sound driver has not answered. */
#define VOICE_PENDING 0xFFFFFFFF

#define VOICE_MAX_VOLUME 1024
#define VOICE_COUNT 30
#define OCCLUSION_TESTS 36

/* One sound that plays. */
typedef struct SoundVoice {
    u32 handle; /* 0x00 the number that the sound driver gave it */
    u8 state; /* 0x04 enum VoiceState */
    u8 flags; /* 0x05 enum VoiceFlags */
    u8 pad06[2];
    struct VoiceDefinition *definition; /* 0x08 */
    u16 source_value; /* 0x0C */
    s16 sound; /* 0x0E as Moby.loop_sound */
    s32 volume; /* 0x10 */
    s32 pitch_bend;
    struct Moby *moby; /* 0x18 */
    s32 owner_context;
    Vec4 position; /* 0x20 */
    Vec4 position_offset; /* 0x30 */
    u32 occlusion_history_position; /* 0x40 */
    u8 occlusion_history[OCCLUSION_TESTS]; /* 0x44 1: something stood between the sound and the camera */
    u8 pad68[8];
} SoundVoice;

/* SoundVoices.reverb_commands: what sound_update sends next. */
enum ReverbCommand {
    REVERB_SET = 0x3, /* the same as REVERB_ON (assumed) */
    REVERB_AUTO = 0x4, /* goes to the depth by itself */
    REVERB_OFF = 0x8,
    REVERB_ON = 0x10 /* with the stored values */
};

/* Something that plays sounds by itself. */
typedef struct SoundUpdater {
    u8 pad00[4];
    void (*update)(struct SoundUpdater *); /* 0x04 */
    u8 pad08[136];
} SoundUpdater;

/* The volume groups of the sound driver: index of SoundVoices.group_volume. */
enum VolumeGroup {
    VOLUME_SOUNDS = 0,
    VOLUME_MUSIC = 1,
    VOLUME_SPEECH = 2,
    VOLUME_GROUP_3 = 3,
    VOLUME_GROUP_4 = 4,
    VOLUME_GROUP_5 = 5
};

/* voice_pool */
typedef struct SoundVoices {
    Vec4f listener_history[4]; /* 0x000 */
    s32 listener_history_position; /* 0x040 */
    s32 bank_loads; /* 0x044 1 while a bank of sounds comes from the disc */
    s32 group_volume[6]; /* 0x048 enum VolumeGroup */
    s32 pad60;
    s32 reverb_depth; /* 0x064 */
    u8 reverb_type;
    u8 reverb_delay;
    u8 reverb_feedback;
    u8 reverb_commands; /* 0x06B ReverbCommand */
    s32 pending_commands; /* 0x06C */
    SoundVoice voices[VOICE_COUNT]; /* 0x070 */
    s32 updater_count; /* 0xD90 */
    struct SoundUpdater *updaters; /* 0xD94 the ambient sounds of the level (assumed) */
    s32 occlusion_frame; /* 0xD98 when occlusion_samples was made */
    s32 padD9C;
    Vec4f occlusion_samples[6]; /* 0xDA0 places around the camera */
} SoundVoices;

/* The row of voice_pool for voice N: see VoicePoolRow. */
#define VOICE_ROW(n) ((VoicePoolRow *)((char *)&voice_pool + (n) * sizeof(SoundVoice)))

#endif /* STRUCTS_VOICE_H */
