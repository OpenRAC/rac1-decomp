#ifndef OVERLAYS_SHARED_LINKED_MOBY_TRANSFORMS_H
#define OVERLAYS_SHARED_LINKED_MOBY_TRANSFORMS_H

/* Functions defined in src/overlays/shared/linked_moby_transforms.c. */

#include "common.h"

struct Moby;
struct MobyLink;

extern void apply_linked_moby_relative_transforms(struct Moby *, struct MobyLink *, int);
extern void capture_linked_moby_relative_transforms(struct Moby *, struct MobyLink *, int);

#endif /* OVERLAYS_SHARED_LINKED_MOBY_TRANSFORMS_H */
