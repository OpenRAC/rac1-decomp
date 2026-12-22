#ifndef STRUCTS_LEVEL_RECORDS_H
#define STRUCTS_LEVEL_RECORDS_H

#include "common.h"
#include "structs/vector.h"
#include "structs/records.h"

typedef struct {
    unsigned char r, g, b, pad;
    float f[4];
} FogPreset;

#endif /* STRUCTS_LEVEL_RECORDS_H */
