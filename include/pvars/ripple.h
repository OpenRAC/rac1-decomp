#ifndef PVARS_RIPPLE_H
#define PVARS_RIPPLE_H

/* A round sheet of water with ripples (ripple_strips_moby_update; Quartu and the fleet). */
typedef struct RippleVars {
    float old_phase; /* 0x00 in the last frame; nothing here reads it */
    float phase; /* 0x04 angle of the waves */
} RippleVars;

#endif /* PVARS_RIPPLE_H */
