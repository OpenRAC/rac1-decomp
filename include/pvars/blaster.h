#ifndef PVARS_BLASTER_H
#define PVARS_BLASTER_H

#include "common.h"

/* Variables of the Blaster in the hero's hand (the unnamed part is not known). */
typedef struct {
    u8 pad00[12];
    s32 empty_voice; /* 0x0C the click of the empty gun */
} BlasterItemVars;

#endif /* PVARS_BLASTER_H */
