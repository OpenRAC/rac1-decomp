#ifndef STRUCTS_DRAW_H
#define STRUCTS_DRAW_H

#include "common.h"

/* The switches of draw_config. All of them are on. */
enum DrawConfig {
    DRAW_CONFIG_SKY_TEXTURES = 1,
    DRAW_CONFIG_SKY = 2,
    DRAW_CONFIG_TFRAG_LIGHT = 4,
    DRAW_CONFIG_TIES = 5,
    DRAW_CONFIG_TIE_LIGHT = 6,
    DRAW_CONFIG_SHRUBS = 7,
    DRAW_CONFIG_SHRUB_LIGHT = 8,
    DRAW_CONFIG_MOBY_LIGHT = 10,
    DRAW_CONFIG_MOBY_PROGRAM = 12, /* sends the VU1 program of the mobys again for the effects */
    DRAW_CONFIG_CALLBACKS = 13,
    DRAW_CONFIG_PARTS = 14,
    DRAW_CONFIG_SPRITES = 15,
    DRAW_CONFIG_HUD = 16,
    DRAW_CONFIG_OVERLAYS = 17, /* the fades and the colours over the whole screen */
    DRAW_CONFIG_BLUR = 18,
    DRAW_CONFIG_COUNT = 20
};

/* What a frame shows (draw_enable_mask). */
enum DrawMask {
    DRAW_SKY = 0x1,
    DRAW_TFRAGS = 0x2,
    DRAW_TIES = 0x4,
    DRAW_SHRUBS = 0x8,
    DRAW_MOBYS = 0x10,
    DRAW_EFFECTS = 0x20,
    DRAW_OVERLAYS = 0x40,
    DRAW_HUD = 0x80,
    DRAW_GAME_SCENE = 0x7F /* all but the HUD */
};

/* The parts of a frame that VU1_syncChain can wait for. */
enum ChainPart { CHAIN_END = 1, CHAIN_TFRAGS = 2, CHAIN_TIES = 4, CHAIN_SHRUBS = 8, CHAIN_MOBYS = 16 };

/* For append_dma_tag: the tag behind a part. The DMA stops there with an interrupt, which marks the part as done. */
#define CHAIN_PART_DONE(part) (0x2000000 | (part) << 15)

#endif /* STRUCTS_DRAW_H */
