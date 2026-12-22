#ifndef STRUCTS_MOBY_LINK_H
#define STRUCTS_MOBY_LINK_H

#include "common.h"
#include "structs/vector.h"

/* A moby that goes along with another one (capture_linked_moby_relative_transforms). */
typedef struct MobyLink {
    Vec4A offset; /* 0x00 from the other moby, in its own space */
    Vec4A turn; /* 0x10 against the other moby */
    s32 moby; /* 0x20 its number, -1 none */
    u8 pad_24[12];
} MobyLink;
typedef char moby_link_size[(sizeof(MobyLink) == 48) ? 1 : -1];

#endif /* STRUCTS_MOBY_LINK_H */
