#ifndef STRUCTS_DATA_GAME_UI_PAUSE_H
#define STRUCTS_DATA_GAME_UI_PAUSE_H

#include "common.h"
#include "structs/menu.h"

typedef struct {
    char b[32];
} Blk32;

/* The animation in which Ratchet takes an item. */
typedef struct HandGadgetAnimation {
    s32 resource_first;
    s32 resource_count;
    s32 primary_animation;
    s32 delay_loops; /* so many times it plays before secondary_animation starts; 0: that one never does */
    s32 item_animation;
    s32 secondary_animation;
    s32 attachment0_class;
    s32 attachment0_animation;
    s32 attachment1_class;
    s32 attachment1_animation;
    s32 attachment2_class;
    s32 attachment2_animation;
} HandGadgetAnimation;

/* An animation of Ratchet in the menu, with what goes with it (queue_preview_animation). */
typedef struct {
    s32 state; /* PreviewRequestState */
    s32 animation;
    s32 start; /* PreviewRequestStart */
    s32 delay; /* so many times it plays before one with START_AFTER_DELAY may start */
    s32 item;
    s32 item_animation;
    s32 attachment0_class; /* -1 none */
    s32 attachment0_animation;
    s32 attachment1_class;
    s32 attachment1_animation;
    s32 attachment2_class;
    s32 attachment2_animation;
    s32 first_binding;
    s32 binding_count;
} PreviewAnimationRequest;

/* The size of the queue. */
#define PREVIEW_REQUESTS 8

#endif /* STRUCTS_DATA_GAME_UI_PAUSE_H */
