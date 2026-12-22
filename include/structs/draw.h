#ifndef STRUCTS_DRAW_H
#define STRUCTS_DRAW_H

#include "common.h"

/* The switches of draw_config. All of them are on. */
enum DrawConfig {
    DRAW_CONFIG_SKY_TEXTURES = 1,
    DRAW_CONFIG_SKY = 2,
    DRAW_CONFIG_TFRAG_TEXTURES = 3,
    DRAW_CONFIG_TFRAG_LIGHT = 4,
    DRAW_CONFIG_TIES = 5,
    DRAW_CONFIG_TIE_LIGHT = 6,
    DRAW_CONFIG_SHRUBS = 7,
    DRAW_CONFIG_SHRUB_LIGHT = 8,
    DRAW_CONFIG_MOBY_TEXTURES = 9,
    DRAW_CONFIG_MOBY_LIGHT = 10, /* their skins and shadows too */
    DRAW_CONFIG_MOBY_PROGRAM = 12, /* sends the VU1 program of the mobys again for the effects */
    DRAW_CONFIG_CALLBACKS = 13,
    DRAW_CONFIG_PARTS = 14,
    DRAW_CONFIG_SPRITES = 15,
    DRAW_CONFIG_HUD = 16,
    DRAW_CONFIG_OVERLAYS = 17, /* the fades and the colours over the whole screen */
    DRAW_CONFIG_BLUR = 18,
    DRAW_CONFIG_COUNT = 20
};

/* What a frame shows: draw_enable_mask, and the copy of a level at D_L00_0015F4F4. */
enum DrawMask {
    DRAW_SKY = 0x1,
    DRAW_TFRAGS = 0x2,
    DRAW_TIES = 0x4,
    DRAW_SHRUBS = 0x8,
    DRAW_MOBYS = 0x10,
    DRAW_EFFECTS = 0x20,
    DRAW_OVERLAYS = 0x40,
    DRAW_HUD = 0x80,
    DRAW_EMPTY_HOOK = 0x10000, /* calls a function that does nothing */
    DRAW_GAME_SCENE = 0x7F /* all but the HUD */
};

/* The program that is in the VU1 now (loaded_vu1_program). */
enum VuProgram { VU_PROGRAM_NONE = -1, VU_PROGRAM_MOBYS = 6, VU_PROGRAM_STRIPS = 7, VU_PROGRAM_PARTS = 8 };

/* Some textures of effect_texture_definitions. */
enum EffectTextureId {
    EFFECT_TEXTURE_LIGHT = 0,
    EFFECT_TEXTURE_FONT = 1,
    EFFECT_TEXTURE_FONT_SMALL = 2,
    EFFECT_TEXTURE_FONT_LARGE = 3,
    EFFECT_TEXTURE_TRIANGLE_BUTTON = 4,
    EFFECT_TEXTURE_VENDOR_GLASS = 25,
    EFFECT_TEXTURE_VENDOR_NOISE = 26,
    EFFECT_TEXTURE_VENDOR_BAND = 28
};

/* The parts of a frame that VU1_syncChain can wait for. */
enum ChainPart { CHAIN_END = 1, CHAIN_TFRAGS = 2, CHAIN_TIES = 4, CHAIN_SHRUBS = 8, CHAIN_MOBYS = 16 };

/* For append_dma_tag: the tag behind a part. The DMA stops there with an interrupt, which marks the part as done. */
#define CHAIN_PART_DONE(part) (0x2000000 | (part) << 15)

#endif /* STRUCTS_DRAW_H */
