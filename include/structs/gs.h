#ifndef STRUCTS_GS_H
#define STRUCTS_GS_H

#include "common.h"
#include "structs/vector.h"
#include "structs/records.h"

typedef struct {
    unsigned long NLOOP : 15;
    unsigned long EOP : 1;
    unsigned long pad16 : 16;
    unsigned long id : 14;
    unsigned long PRE : 1;
    unsigned long PRIM : 11;
    unsigned long FLG : 2;
    unsigned long NREG : 4;
    unsigned long REGS0 : 4;
    unsigned long REGS1 : 4;
    unsigned long REGS2 : 4;
    unsigned long REGS3 : 4;
    unsigned long REGS4 : 4;
    unsigned long REGS5 : 4;
    unsigned long REGS6 : 4;
    unsigned long REGS7 : 4;
    unsigned long REGS8 : 4;
    unsigned long REGS9 : 4;
    unsigned long REGS10 : 4;
    unsigned long REGS11 : 4;
    unsigned long REGS12 : 4;
    unsigned long REGS13 : 4;
    unsigned long REGS14 : 4;
    unsigned long REGS15 : 4;
} GifTag;

typedef struct {
    unsigned long FBP : 9;
    unsigned long rest : 55;
} GsFrame;

/* The packets that set up the pictures in the memory of the GS (fs_aa_buffer), and their sizes. */
typedef struct DisplayBuffers {
    unsigned long pmode; /* 0x000 what the TV shows */
    unsigned long smode2;
    GsFrame dispfb; /* 0x010 */
    unsigned long display;
    unsigned long bgcolor;
    unsigned long pad028;
    GifTag draw_tag; /* 0x030 to draw in the large picture */
    GsFrame draw_frame; /* 0x040 */
    unsigned long draw_registers[15]; /* [1] is ZBUF */
    GifTag storage_tag; /* 0x0C0 to draw in the small one */
    GsFrame storage_frame; /* 0x0D0 */
    unsigned long storage_registers[15];
    short display_width; /* 0x150 of the picture that the GS draws */
    short display_height;
    short draw_pixels; /* 0x154 GS_PIXELS_... */
    short draw_page; /* where it is in the memory of the GS, in units of 8192 bytes */
    short storage_width; /* 0x158 of the picture that the TV shows; the drawn one is made smaller for it */
    short storage_height;
    short storage_pixels;
    short storage_page;
    short target_width; /* 0x160 of a picture that becomes a texture */
    short target_height;
    short target_pixels;
    short target_page;
    short display_offset_x; /* 0x168 */
    short display_offset_y;
    short depth_pixels;
    short depth_page;
    int unk170;
} DisplayBuffers;

#define MAX_TEXTURE_UPLOADS 64
#define GS_PALETTE_SIZE 0x400

/* A texture that waits for its upload to the GS (pending_texture_uploads). */
typedef struct TextureUpload {
    s32 clut_data;  /* 0x00 address of the palette */
    s16 unk4;       /* 0x04 always 0 */
    s16 cbp;        /* 0x06 block in GS memory for the palette (TEX0.CBP) */
    s32 image_data; /* 0x08 address of the pixels */
    u8 tw;          /* 0x0C log2 of the width (TEX0.TW) */
    u8 th;          /* 0x0D log2 of the height (TEX0.TH) */
    s16 tbp;        /* 0x0E block in GS memory for the pixels (TEX0.TBP0) */
} TextureUpload;

/* A texture of the effects or of the sky, with its place in the data of the level. */
typedef struct EffectTexture {
    u64 tex0; /* 0x00 0 while it is not in the memory of the GS */
    u16 image; /* 0x08 in units of 16 bytes */
    u16 palette; /* 0x0A */
    s16 width_log2; /* 0x0C */
    s16 height_log2;
} EffectTexture;

/* The same in the file of a level. */
typedef struct TextureRow {
    s32 palette; /* 0x00 in bytes */
    s32 image;
    s32 width;
    s32 height;
} TextureRow;

#endif /* STRUCTS_GS_H */
