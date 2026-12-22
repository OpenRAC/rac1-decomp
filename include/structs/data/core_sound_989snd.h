#ifndef STRUCTS_DATA_CORE_SOUND_989SND_H
#define STRUCTS_DATA_CORE_SOUND_989SND_H

#include "common.h"

typedef struct {
    volatile unsigned int count;
    int pad_04[3]; /* 0x04 */
    volatile int error;
} CdSafeState;

#endif /* STRUCTS_DATA_CORE_SOUND_989SND_H */
