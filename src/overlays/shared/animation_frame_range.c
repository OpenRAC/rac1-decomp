/* Where an animation of Eudora (level 4) begins and ends. Starts at 0x00242868 (was mobyfunc_00242868.c). */
#include "common.h"
#include "structs/moby.h"
#include "structs/records.h"
#include "include_asm.h"
#include "game/math/fastfunc.h"

extern MobyClass *eudora_moby_class_headers[];

#define ANIM_NONE 255 /* a moby that plays no animation */
#define SIXTEENTH 0.0625f /* AnimFrame.number counts these */

/* The number of the first frame of an animation of a class, or 0 for ANIM_NONE. */
float animation_start(int oclass, unsigned int anim) {
    MobyClass *cls;
    AnimSeq *seq;
    if (anim >= ANIM_NONE)
        return 0.0f;
    cls = eudora_moby_class_headers[oclass];
    seq = cls->seqs[anim];
    return IntToFloat(seq->frames[0]->number) * SIXTEENTH;
}

/* The number of the last frame. */
float animation_end(int oclass, unsigned int anim) {
    MobyClass *cls;
    AnimSeq *seq;
    if (anim >= ANIM_NONE)
        return 0.0f;
    cls = eudora_moby_class_headers[oclass];
    seq = cls->seqs[anim];
    return IntToFloat(seq->frames[seq->nframes - 1]->number) * SIXTEENTH;
}
