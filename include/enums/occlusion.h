#ifndef ENUMS_OCCLUSION_H
#define ENUMS_OCCLUSION_H

/* occl_fallback_mode: what BuildOcclVisibility shows where the level has no data for the place of the camera. */
enum OcclFallback {
    OCCL_FALLBACK_LAST = 0, /* what the last good place showed */
    OCCL_FALLBACK_ALL = 1,
    OCCL_FALLBACK_OCTANT = 2 /* what the level gives for this side of its middle; without that, as 0 */
};

#endif /* ENUMS_OCCLUSION_H */
