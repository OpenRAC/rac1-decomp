#ifndef PVARS_METAL_DETECTOR_H
#define PVARS_METAL_DETECTOR_H

#include "structs/moby.h"
#include "structs/vector.h"

/* Moby.state of the Metal Detector (item) */
enum MetalDetectorState {
    DETECTOR_STARTS = 0,
    DETECTOR_WORKS = 1,
    DETECTOR_WORKS_2 = 2, /* the same; nothing sets it here */
    DETECTOR_OFF = 3, /* or 4: does nothing */
    DETECTOR_OFF_4 = 4
};

typedef struct MetalDetectorVars {
    s32 voice; /* 0x00 this and voice2 are stopped, but nothing starts them: always -1 */
    s32 voice2; /* 0x04 */
    s32 unk_08; /* 0x08 only written: 32767 */
    s32 beep_voice; /* 0x0C sounds higher the nearer the bolts are; -1 none */
    Vec4 pos; /* 0x10 of the detector */
    u8 motor; /* 0x20 only written: PadState.large_motor at the start */
    u8 pad21[3];
    f32 ring_place; /* 0x24 how far the first ring of the beam is, 0 to 1 */
    f32 beam_length; /* 0x28 grows to 1 when the beam starts */
    u8 pad2C[4];
    Vec4 aim; /* 0x30 away from where the beam goes */
} MetalDetectorVars;

/* A place with bolts in the ground (class 605). */
typedef struct BuriedBoltsVars {
    Vec4 home; /* 0x00 */
    union {
        struct {
            s32 path; /* -1, or the path round the place */
            s32 volume; /* -1, or the box of the place */
        } s;
        s64 both; /* -1: the place does not matter */
    } area; /* 0x10 */
    s32 count; /* 0x18 bolts that are left */
} BuriedBoltsVars;

/* buried_bolt_states counts the bolts that are gone by this many, in 4 bits for each place of a level: 16 bytes a
   level, the first place in the high half of the first byte. */
#define BURIED_BOLTS_PER_STEP 5

#endif /* PVARS_METAL_DETECTOR_H */
