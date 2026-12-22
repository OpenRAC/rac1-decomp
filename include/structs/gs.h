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
    int unk_170; /* 0x170 only set to 0 */
} DisplayBuffers;

#define MAX_TEXTURE_UPLOADS 64
#define GS_PALETTE_SIZE 0x400

/* A texture that waits for its upload to the GS (pending_texture_uploads). */
typedef struct TextureUpload {
    s32 clut_data;  /* 0x00 address of the palette */
    s16 unk_04; /* 0x04 only set to 0 */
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

/* The packet of sceGsSetDefLoadImage: sends a picture to the memory of the GS. */
typedef struct GsLoadImage {
    long words[12];
} GsLoadImage __attribute__((aligned(16)));

/* A picture with a palette in the memory of the GS: what is worked out for its upload. */
typedef struct MipUpload {
    s32 palette_address; /* 0x00 */
    s32 mip_addresses[4]; /* 0x04 the picture, and smaller copies of it */
    s32 palette_size; /* 0x14 in bytes */
    s32 mip_sizes[4]; /* 0x18 */
    s32 palette_block; /* 0x28 */
    s32 blocks[4]; /* 0x2C */
    s32 buffer_widths[4]; /* 0x3C */
    s32 width_log2; /* 0x4C */
    s32 height_log2; /* 0x50 */
} MipUpload;

/* A file with one picture of 256 colours. */
typedef struct PictureFile {
    u8 pad00[8];
    s32 width; /* 0x08 */
    s32 height; /* 0x0C */
    u8 pad10[4];
    s32 palette_pixels; /* 0x14 GS_PIXELS_32 or GS_PIXELS_16 */
    u8 pad18[8];
    u8 palette[GS_PALETTE_SIZE]; /* 0x20; half as long with 16 bits for each colour, then the pixels start sooner */
    u8 pixels[1]; /* 0x420 */
} PictureFile;

/* Where a texture of the level is in the memory of the GS now, in blocks. 0: it did not move. */
typedef struct TexturePlace {
    s16 image;
    s16 mipmap; /* its first smaller copy */
} TexturePlace;

/* A row for an EffectTexture in the file of a level: places in bytes and real sizes. relocate_sky_definition makes the
   short row from it. */
typedef struct TextureRow {
    s32 palette; /* 0x00 in bytes */
    s32 image;
    s32 width;
    s32 height;
} TextureRow;

#endif /* STRUCTS_GS_H */
