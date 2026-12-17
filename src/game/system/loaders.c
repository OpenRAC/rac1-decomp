#include "common.h"
#include "structs/data/game_system_loaders.h"
#include "structs/disc.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "game/system/stash.h"
#include "game/render/tfragfunc.h"
#include "data/executable.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/ui/hud.h"
#include "core/sound/989snd.h"
#include "core/cdvd/callbacks.h"
#include "core/cdvd/read.h"
#include "core/gs/vif1_gif_reset.h"
#include "core/gs/def_load_image.h"
#include "core/gs/load_image.h"
#include "structs/hud.h"
#include "enums/game_mode.h"
#include "structs/cutscene.h"
#include "structs/gs.h"
#include "structs/gs_packet.h"
#include "structs/item_def.h"
#include "structs/level_geometry.h"
#include "structs/level_memory.h"
#include "structs/sky.h"
#include "structs/space_flight.h"

/*
 * loaders.cpp in the original source; text 0x202AA8-0x205520.
 * Name and boundary from the NTSC split of this game, mapped to PAL by matching function
 * sizes -- see docs/history/decomp-progress.md. Compiled as C for now.
 */

/* A picture with smaller copies of itself: the palette comes first, then the copies. */
typedef struct MipTexture {
    u8 pad00[8];
    s32 width; /* 0x08 */
    s32 height;
    s32 pixels; /* 0x10 GS_PIXELS_... */
    s32 palette_pixels;
    s32 unk18;
    s32 mip_count;
    u8 data[4];
} MipTexture;

typedef struct {
    s32 palette_address;
    s32 mip_addresses[4];
    s32 palette_size;
    s32 mip_sizes[4];
    s32 palette_block;
    s32 blocks[4];
    s32 buffer_widths[4];
    s32 width_log2;
    s32 height_log2;
} MipUpload;

/* The packet of sceGsSetDefLoadImage. */
typedef struct {
    u64 q[12];
} LoadImage __attribute__((aligned(16)));

extern int g_gs_texture_allocation_cursor MACRO_ADDR; /* gs texture allocation cursor */

/* Sends a texture, its palette and its smaller copies to the memory of the GS, and works out the values for TEX0,
   TEX1 and MIPTBP1 (regs). For the pictures of the planets and the names of the areas.
   Adapted from Lombyte's project (GPL-3.0): src/assembly/textbin/fun_00202270.c (US 0x00202270, the same function). */
s32 upload_mip_texture(MipTexture *tex, u64 *regs) {
    MipUpload upload;
    LoadImage load_image;
    s32 i;
    s32 bytes;
    u64 tex0;
    u64 miptbp1;
    u64 palette_bits;
    u64 level_bits;

    FastMemSet(&upload, 0, sizeof(upload));
    switch (tex->pixels) {
        case GS_PIXELS_32:
        case GS_PIXELS_16:
            upload.palette_address = 0;
            upload.palette_size = 0;
            break;
        case GS_PIXELS_8:
        case GS_PIXELS_4:
            upload.palette_address = (s32)tex->data;
            if (tex->pixels == GS_PIXELS_4) {
                if (tex->palette_pixels == GS_PIXELS_32) {
                    upload.palette_size = 64;
                } else {
                    upload.palette_size = 32;
                }
            } else {
                if (tex->palette_pixels == GS_PIXELS_32) {
                    upload.palette_size = 1024;
                } else {
                    upload.palette_size = 512;
                }
            }
            break;
        default:
            break;
    }
    upload.width_log2 = log2dim(tex->width);
    upload.height_log2 = log2dim(tex->height);
    upload.mip_addresses[0] = (s32)tex->data + upload.palette_size;
    switch (tex->pixels) {
        case GS_PIXELS_32:
            upload.mip_sizes[0] = tex->width * tex->height * 4;
            break;
        case GS_PIXELS_16:
            upload.mip_sizes[0] = tex->width * tex->height * 2;
            break;
        case GS_PIXELS_8:
            upload.mip_sizes[0] = tex->width * tex->height;
            break;
        case GS_PIXELS_4:
            upload.mip_sizes[0] = (tex->width * tex->height) >> 1;
            break;
    }
    if (tex->pixels == GS_PIXELS_8 || tex->pixels == GS_PIXELS_4) {
        upload.palette_block = g_gs_texture_allocation_cursor >> 8;
        if (tex->pixels == GS_PIXELS_4) {
            g_gs_texture_allocation_cursor += 256;
            sceGsSetDefLoadImage(&load_image, upload.palette_block, 1, tex->palette_pixels, 0, 0, 8, 2);
        } else {
            g_gs_texture_allocation_cursor += upload.palette_size;
            sceGsSetDefLoadImage(&load_image, upload.palette_block, 1, tex->palette_pixels, 0, 0, 16, 16);
        }
        flush_cache(0);
        sceGsExecLoadImage(&load_image, (void *)upload.palette_address);
        wait_for_graphics_pipeline_idle(0, 0);
    }
    for (i = 1; i < tex->mip_count; i++) {
        upload.mip_sizes[i] = upload.mip_sizes[i - 1] >> 2;
        upload.mip_addresses[i] = upload.mip_addresses[i - 1] + upload.mip_sizes[i - 1];
    }
    for (i = 0; i < tex->mip_count; i++) {
        upload.buffer_widths[i] = tex->width >> (i + 6);
        if (upload.buffer_widths[i] <= 0) {
            upload.buffer_widths[i] = 1;
        }
        upload.blocks[i] = g_gs_texture_allocation_cursor >> 8;
        sceGsSetDefLoadImage(&load_image, upload.blocks[i], upload.buffer_widths[i], tex->pixels, 0, 0, tex->width >> i,
                             tex->height >> i);
        flush_cache(0);
        sceGsExecLoadImage(&load_image, (void *)upload.mip_addresses[i]);
        wait_for_graphics_pipeline_idle(0, 0);
        bytes = upload.mip_sizes[0] >> (i * 2);
        if (bytes <= 255) {
            bytes = 256;
        }
        g_gs_texture_allocation_cursor += bytes;
    }
    tex0 = (u64)upload.blocks[0];
    tex0 |= (u64)upload.buffer_widths[0] << 14;
    tex0 |= (u64)tex->pixels << 20;
    tex0 |= (u64)upload.width_log2 << 26;
    tex0 |= (u64)upload.height_log2 << 30;
    palette_bits = (u64)upload.palette_block << 37;
    palette_bits |= GS_TEX0_HAS_ALPHA;
    tex0 |= palette_bits;
    tex0 |= (u64)tex->palette_pixels << 51;
    tex0 |= (u64)1 << 63;
    regs[0] = tex0;
    miptbp1 = (u64)upload.blocks[1];
    miptbp1 |= (u64)upload.buffer_widths[1] << 14;
    miptbp1 |= (u64)upload.blocks[2] << 20;
    miptbp1 |= (u64)upload.buffer_widths[2] << 34;
    level_bits = (u64)(tex->mip_count - 1) << 2;
    miptbp1 |= (u64)upload.blocks[3] << 40;
    miptbp1 |= (u64)upload.buffer_widths[3] << 54;
    regs[1] = level_bits | 0xFFA0000000E0ULL;
    regs[2] = miptbp1;
    return -1;
}

LINKER_REMNANT("asm/remnants/text", func_00202EF8);

extern int particle_texture_range_count MACRO_ADDR;
extern char resident_lookup_payload[];
extern int particle_texture_ptrs[];
extern Pair_2F00 resident_particle_texture_ranges[];

/* The start of the textures of the particles: where each frame of each texture is. */
typedef struct ParticleTextures {
    int count;
    int unk04;
    int data; /* 0x08 */
    int size;
    int frames[1]; /* 0x10 */
} ParticleTextures;

/* Copies the list of the textures of the particles to its place for this level, and makes a short row for each
   picture. 0 in the list of frames stands for the first one. */
void ParseParticleTexs(int *file_data, int first_image, int *rows, int count) {
    ParticleTextures *file = (ParticleTextures *)file_data;
    int n = file->count;
    int off = file->data;
    int size = file->size;
    int *p = file->frames;
    int i;

    for (i = 0; i < n; i++, p++) {
        if (*p == 0)
            particle_texture_ptrs[i] = (int)resident_lookup_payload;
        else
            particle_texture_ptrs[i] = *p - (off - (int)resident_lookup_payload);
    }
    copy_memory_aligned(resident_lookup_payload, (char *)file_data + off, size);
    for (particle_texture_range_count = 0; particle_texture_range_count < count; particle_texture_range_count++) {
        int a = first_image + *rows++;
        int a_low = *rows++;
        int b = first_image + *rows++;
        int b_low = *rows++;
        resident_particle_texture_ranges[particle_texture_range_count].a = (a << 4) + a_low;
        resident_particle_texture_ranges[particle_texture_range_count].b = (b << 4) + log2dim(b_low);
    }
}

extern int effect_tex_cnt MACRO_ADDR;

extern EffectTexture effect_texture_definitions[];
extern short log2dim_s(int) __asm__("func_001F9968");

/* Makes a short row for each texture of the effects. Adapted from Lombyte's project (GPL-3.0) for PAL. */
void unpack_point_records(int *rows, int count) {
    int palette;
    int image;
    int width;
    int height;

    for (effect_tex_cnt = 0; effect_tex_cnt < count; effect_tex_cnt++) {
        palette = *rows++;
        image = *rows++;
        width = *rows++;
        height = *rows++;
        effect_texture_definitions[effect_tex_cnt].palette = palette >> 4;
        effect_texture_definitions[effect_tex_cnt].image = image >> 4;
        effect_texture_definitions[effect_tex_cnt].width_log2 = log2dim_s(width);
        effect_texture_definitions[effect_tex_cnt].height_log2 = log2dim_s(height);
        effect_texture_definitions[effect_tex_cnt].tex0 = 0;
    }
}

extern Sky *level_sky_effect_data MACRO_ADDR;

/* A shell as rows of 32 bytes: the address of the data of part n is at the start of row n + 1. */
typedef struct SkyPartRow {
    char *data;
    char pad04[28];
} SkyPartRow;

/* Makes a sky from the disc the one of this level: offsets become addresses, and the textures get short rows. KEPT:
   level_sky_effect_data each time, and the sum that finds a part. */
void relocate_sky_definition(Sky *sky) {
    int i;

    level_sky_effect_data = sky;
    sky->is_new = 1;
    sky->textures = (EffectTexture *)((char *)sky->textures + (int)sky);
    sky->unk14 = sky->unk14 + (int)sky;
    sky->unk18 = sky->unk18 + (int)sky;
    if (sky->stars != 0) {
        sky->stars = (SkyStar *)((char *)sky->stars + (int)sky);
    }
    {
        int *row = (int *)level_sky_effect_data->textures; /* TextureRow, in the same place */

        for (i = 0; i < level_sky_effect_data->texture_count; i++) {
            int palette = *row++;
            int image = *row++;
            int width = *row++;
            int height = *row++;

            level_sky_effect_data->textures[i].palette = palette >> 4;
            level_sky_effect_data->textures[i].image = image >> 4;
            level_sky_effect_data->textures[i].width_log2 = log2dim(width);
            level_sky_effect_data->textures[i].height_log2 = log2dim(height);
            level_sky_effect_data->textures[i].tex0 = 0;
        }
    }
    {
        int j;

        for (j = 0; j < level_sky_effect_data->shell_count; j++) {
            SkyShell *shell;
            int k;

            level_sky_effect_data->shells[j] = (SkyShell *)((char *)level_sky_effect_data->shells[j] + (int)sky);
            shell = level_sky_effect_data->shells[j];
            for (k = 0; k < shell->part_count; k++) {
                SkyPartRow *row = (SkyPartRow *)shell + k;

                row[1].data = row[1].data + (int)sky;
            }
        }
    }
}

/* A part of a file. */
typedef struct FilePart {
    int offset;
    int size;
} FilePart;

/* The start of the file that all levels have. */
typedef struct CommonArchive {
    char pad00[8];
    int sound_bank; /* 0x08 */
    char pad0C[20];
    FilePart hud; /* 0x20 the list of the pictures */
    FilePart hud_banks[5]; /* 0x28 */
} CommonArchive;
extern CommonArchive *level_root_src __asm__("D_0015EF4C") MACRO_ADDR;
extern HudState hud_state;

extern void LoadCompressedHudBank(int idx, int size);

extern LevelMemory level_resource_buffers;
extern int hud_bank_sizes[];
extern char hud_bank_alloc_file[];
extern char hud_bank1_stash_comment[];
extern char hud_bank3_stash_comment[];
extern char hud_bank4_stash_comment[];
extern char hud_bank5_stash_comment[];

#define ALIGN64(x) (((x) + 63) & ~63U)

/* Loads the pictures of the HUD. Bank 0 goes to the memory of the GS, 1 stays in the main memory, and 2, 3 and 4 are
   kept packed until something needs them.
   Adapted from Lombyte's project (GPL-3.0) for PAL: ui/hud/load_hud_banks.c, load_hud_banks.
   Adapted from Lombyte's project (GPL-3.0) for PAL: ui/hud/load_hud_banks.c, load_hud_banks. */
void LoadHudBanks(void) {
    CommonArchive *archive;
    int *size;
    int *packed_size;
    int bank;
    int v;
    int header_size;
    HudFileHeader *header;
    int bank0;
    unsigned int quadwords0;
    int bank1_size;
    char *bank1;
    unsigned int quadwords2;
    unsigned int quadwords3;
    unsigned int quadwords4;
    char *file_name;
    LevelMemory *buffers;

    archive = level_root_src;
    size = hud_bank_sizes;
    packed_size = &archive->hud_banks[0].size;
    for (bank = 0; bank < 5; bank++) {
        *size++ = ALIGN64(*packed_size);
        packed_size += 2;
    }

    file_name = hud_bank_alloc_file;
    buffers = &level_resource_buffers;
    header_size = ALIGN64(archive->hud.size);
    header = (HudFileHeader *)Hud_HeapAlloc(header_size, 0, file_name, 571);
    FastMemCopy(header, (void *)(archive->hud.offset + (int)archive), header_size);

    hud_state.header = header;
    hud_state.icons = (HudIcon *)((char *)header + header->icons_offset);
    bank0 = buffers->draw_lists[1] + 393216;
    hud_state.frames = (HudFrame *)((char *)header + header->frames_offset);
    hud_state.palettes = (HudTexture *)((char *)header + header->palettes_offset);
    hud_state.images = (HudTexture *)((char *)header + header->images_offset);

    if (header->bank_size[0] != 0) {
        quadwords0 = (unsigned int)ALIGN64(archive->hud_banks[0].size) >> 4;
        LoadCompressedHudBank(0, bank0);
        hud_state.header->bank_packed[0] = Stash_SendData(archive->hud_banks[0].offset + (int)archive, quadwords0,
                                                          quadwords0, (int)hud_bank1_stash_comment);
        Hud_SendResidentBank(0, (void *)bank0, 1);
    }

    bank1_size = hud_state.header->bank_size[1];
    if (bank1_size != 0) {
        bank1 = Hud_HeapAlloc(bank1_size, 0, file_name, 610);
        LoadCompressedHudBank(1, (int)bank1);
        flush_cache(0);
        LinkHudBank(1, (int)bank1);
    }

    if (hud_state.header->bank_size[2] != 0) {
        quadwords2 = (unsigned int)ALIGN64(archive->hud_banks[2].size) >> 4;
        hud_state.header->bank_packed[2] = Stash_SendData(archive->hud_banks[2].offset + (int)archive, quadwords2,
                                                          quadwords2, (int)hud_bank3_stash_comment);
    }

    if (hud_state.header->bank_size[3] != 0) {
        quadwords3 = (unsigned int)ALIGN64(archive->hud_banks[3].size) >> 4;
        hud_state.header->bank_packed[3] = Stash_SendData(archive->hud_banks[3].offset + (int)archive, quadwords3,
                                                          quadwords3, (int)hud_bank4_stash_comment);
    }

    if (hud_state.header->bank_size[4] != 0) {
        quadwords4 = (unsigned int)ALIGN64(archive->hud_banks[4].size) >> 4;
        hud_state.header->bank_packed[4] = Stash_SendData(archive->hud_banks[4].offset + (int)archive, quadwords4,
                                                          quadwords4, (int)hud_bank5_stash_comment);
    }
}

extern int *level_root MACRO_ADDR;
extern char *hud_bank_table_ptr;

/* Unpacks a bank of the HUD to `dest`. KEPT: the offsets have a variable each, for the order of the sums. */
void LoadCompressedHudBank(int bank, int dest) {
    if (((dest + 15) & ~15U) != 0) {
        int *archive = level_root;
        int offset = bank * sizeof(FilePart);
        fast_decompress(*(int *)((char *)archive + offset + 40) + (int)archive, (dest + 15) & ~15U); /* hud_banks */
    }
    {
        int offset = bank * 4;
        *(int *)(hud_bank_table_ptr + offset + 116) = 0; /* HudFileHeader.bank_address */
    }
}

/* A texture of the level. The places are blocks in the memory of the GS, from the start of the textures. */
typedef struct LevelTexture {
    s32 unk00;
    s16 width; /* 0x04 */
    s16 height;
    s16 level_count; /* 0x08 itself and its smaller copies */
    s16 palette_block;
    s16 level_blocks[2]; /* 0x0C of the first two copies */
} LevelTexture;

/* A texture in a list for VU1: four registers of the GS. Until the class is registered there is only what differs from
   one texture to the next, as integers. */
typedef struct TexturePacket {
    s32 lod_constant; /* 0x00 for TEX1 */
    s32 filter;
    s32 pad08[2];
    s32 clamp_x; /* 0x10 for CLAMP */
    s32 clamp_y;
    s32 pad18[2];
    s32 texture; /* 0x20 its number, or below 0 a special one */
    s32 pad24[3];
    s32 pad30[4];
} TexturePacket;

/* TexturePacket.texture: a mirror picture of the world (assumed). */
#define TEXTURE_NONE (-1)
#define TEXTURE_MIRROR (-2)
#define TEXTURE_MIRROR_2 (-3)

/* A list that says which texture of the level each texture of a class is. */
typedef u32 MapQuad __attribute__((mode(TI), aligned(16)));
typedef union MaterialMap {
    MapQuad q;
    u8 textures[16];
} MaterialMap;

#define GS_TEX1_SMOOTH_NEAR 0x20 /* TEX1: the texture is smooth when it is close */

extern s32 g_gs_texture_allocation_base MACRO_ADDR;
extern u64 special_material_template_r[3] __asm__("D_0019E7C0");
extern u64 alternate_special_material_template_r[3] __asm__("D_0019E7D8");

/* Writes the registers for a texture: TEX1, CLAMP, TEX0 and MIPTBP1, each with a word between that stays as it is.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/rendering/build_indexed_resident_render_packet.c, build_indexed_resident_render_packet.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/rendering/build_indexed_resident_render_packet.c, build_indexed_resident_render_packet. */
void build_indexed_resident_render_packet(u64 *packet, LevelTexture *row, s32 lod_constant, s32 filter, s32 clamp_x,
                                          s32 clamp_y, s32 texture) {
    s32 half_width_units;
    s32 width_units;
    s32 width_log2;
    s32 height_log2;
    s32 first_block;
    s32 palette_block;
    s32 level_block_2;
    s32 level_block_1;
    u64 *fallback_packet;
    u64 tex1;
    u64 tex0;
    u64 palette_bits;
    u64 miptbp1;
    u64 level_2_bits;
    s32 level_count;
    u64 filter_bits;
    u64 format;

    width_units = row->width >> 6;
    half_width_units = row->width >> 7;
    if (width_units <= 0) {
        width_units = 1;
    }
    if (half_width_units <= 0) {
        half_width_units = 1;
    }
    width_log2 = log2dim(row->width);
    height_log2 = log2dim(row->height);
    first_block = g_gs_texture_allocation_base >> 8;
    level_block_2 = row->level_blocks[1] + first_block;
    palette_block = row->palette_block + first_block;
    level_block_1 = row->level_blocks[0] + first_block;
    level_count = row->level_count;
    if (texture >= 0) {
        filter_bits = ((u64)filter << 6) | GS_TEX1_SMOOTH_NEAR;
        tex1 = ((u64)(level_count - 1) << 2) | filter_bits;
        tex1 |= (u64)lod_constant << 32;
        packet[0] = tex1;
        packet += 2;
        packet[0] = clamp_x | ((u64)clamp_y << 2) | ((u64)texture << 24);
        packet += 2;
        format = ((u64)width_log2 << 26) | GS_TEX0_PIXELS(GS_PIXELS_8);
        tex0 = (((u64)width_units << 14) | format) | ((u64)height_log2 << 30);
        palette_bits = GS_TEX0_HAS_ALPHA | ((u64)palette_block << 37);
        miptbp1 = ((u64)half_width_units << 14) | ((u64)level_block_1 << 20);
        level_2_bits = ((u64)level_block_2 << 40) | GS_TEX0_HAS_ALPHA;
        miptbp1 |= level_2_bits;
        tex0 |= palette_bits;
        tex0 |= (u64)-1 << 63;
        miptbp1 |= (u64)0x8000 << 39;
        packet[0] = tex0;
        packet[2] = miptbp1;
    } else if (texture < TEXTURE_NONE) {
        fallback_packet = special_material_template_r;
        if (texture == TEXTURE_MIRROR_2) {
            fallback_packet = alternate_special_material_template_r;
        }
        packet[0] = ((u64)filter << 6) | GS_TEX1_SMOOTH_NEAR | ((u64)lod_constant << 32);
        packet += 2;
        packet[0] = GS_CLAMP_EDGE;
        packet += 2;
        packet[0] = fallback_packet[0];
        packet[2] = fallback_packet[2];
    } else {
        packet[0] = ((u64)filter << 6) | GS_TEX1_SMOOTH_NEAR | ((u64)lod_constant << 32);
        packet += 2;
        packet[0] = GS_CLAMP_EDGE;
        packet += 2;
        packet[0] = ((((u64)0x8000 << 29) | 0x9980) << 19) | 0x7FFB;
        packet[2] = 0;
    }
}

extern long resident_material_templates[];
extern long special_material_template[];
extern long alternate_special_material_template[];

#define GS_TEX1_LEVELS 0x1C /* TEX1: how many smaller copies there are */
#define DUMMY_TEX0 0x80000004CC007FFBL /* 8 by 8 pixels at the end of the memory */

/* The same for a texture that has its registers ready (resident_material_templates): only the filter of TEX1 changes.
   KEPT: the templates are read before the test of the number. */
void SetUpVisGifViewer(long *packet, int lod_constant, int filter, int clamp_x, int clamp_y, int texture) {
    long tex0 = resident_material_templates[texture * 3];
    long tex1 = resident_material_templates[texture * 3 + 1];
    long miptbp1 = resident_material_templates[texture * 3 + 2];

    if (texture >= 0) {
        long filter_bits = ((long)filter << 6) | GS_TEX1_SMOOTH_NEAR;

        *packet = (tex1 & GS_TEX1_LEVELS) | filter_bits | ((long)lod_constant << 32);
        packet += 2;
        *packet = clamp_x | ((long)clamp_y << 2) | ((long)texture << 24);
        packet += 2;
        *packet = tex0;
        packet[2] = miptbp1;
    } else if (texture < TEXTURE_NONE) {
        long *special = special_material_template;

        if (texture == TEXTURE_MIRROR_2) {
            special = alternate_special_material_template;
        }
        {
            long filter_bits = (long)filter << 6;
            long other_bits = ((long)lod_constant << 32) | GS_TEX1_SMOOTH_NEAR;
            *packet = filter_bits | other_bits;
        }
        packet += 2;
        *packet = GS_CLAMP_EDGE;
        packet += 2;
        *packet = special[0];
        packet[2] = special[2];
    } else {
        {
            long filter_bits = (long)filter << 6;
            long other_bits = ((long)lod_constant << 32) | GS_TEX1_SMOOTH_NEAR;
            *packet = filter_bits | other_bits;
        }
        packet += 2;
        *packet = GS_CLAMP_EDGE;
        packet += 2;
        *packet = DUMMY_TEX0;
        packet[2] = 0;
    }
}

__asm__(".section .text\n\tnop\n");

extern int g_gs_texture_allocation_base MACRO_ADDR;
extern int g_gs_texture_allocation_start MACRO_ADDR;
extern int g_gs_texture_allocation_cursor MACRO_ADDR;
/* A picture for the memory of the GS. */
typedef struct LevelImage {
    int pixels; /* 0x00 GS_PIXELS_8, or 16 or 32 for a palette */
    int size; /* 0x04 the width, and the height in the high half */
    int unk08;
    int data; /* 0x0C */
} LevelImage;

/* Sends pictures to the memory of the GS from the start of the textures on. The textures that come and go in each
   frame start behind them. */
void upload_texture_images(int data, int count, LevelImage *list) {
    LoadImage load;
    int i;

    g_gs_texture_allocation_start = g_gs_texture_allocation_cursor = g_gs_texture_allocation_base;
    for (i = 0; i < count; i++, list++) {
        int image = data + list->data;
        int size = list->size;
        int address = g_gs_texture_allocation_cursor;
        int width = size & 0xFFFF;
        int height = size >> 16;

        if (list->pixels == GS_PIXELS_8) {
            int width_units = width >> 6;
            int bytes;

            if (width_units < 1) {
                width_units = 1;
            }
            sceGsSetDefLoadImage(&load, address >> 8, width_units, GS_PIXELS_8, 0, 0, width, height);
            bytes = width * height;
            if (bytes < 256) {
                bytes = 256;
            }
            g_gs_texture_allocation_cursor += bytes;
        } else if (list->pixels == GS_PIXELS_16) {
            sceGsSetDefLoadImage(&load, address >> 8, 1, GS_PIXELS_16, 0, 0, 16, 16);
            g_gs_texture_allocation_cursor += 512;
        } else if (list->pixels == GS_PIXELS_32) {
            sceGsSetDefLoadImage(&load, address >> 8, 1, GS_PIXELS_32, 0, 0, 16, 16);
            g_gs_texture_allocation_cursor += 1024;
        }
        flush_cache(0);
        sceGsExecLoadImage(&load, (void *)image);
        wait_for_graphics_pipeline_idle(0, 0);
    }
    g_gs_texture_allocation_start = g_gs_texture_allocation_cursor;
}

/* Makes the offsets in an animation of a class into addresses. */
void relocate_asset_entry_pointers(MobyClass *pclass, int number) {
    AnimSeq *seq;
    int *frame;
    int i;
    seq = pclass->seqs[number];
    if (seq->triggers != 0) {
        seq->triggers = (int)((char *)seq + seq->triggers);
    }
    if (seq->nframes != 0) {
        i = 0;
        frame = (int *)seq->frames;
        do {
            *frame = (int)((char *)seq + *frame);
            i++;
            frame++;
        } while (i < seq->nframes);
    }
}

/* A part of the model of a class. */
typedef struct MeshPart {
    s32 packet; /* 0x00 for VU1 */
    s32 packet_size; /* 0x04 in units of 16 bytes; in the high half how much of its end is textures */
    s32 data; /* 0x08 */
    s32 unk0C;
} MeshPart;

/* A list of textures of a class that can change. It goes on until the last one, which has the top bit of `target`. */
typedef struct TextureRun {
    u8 textures[12]; /* 0x00 ends with 255 */
    s32 target; /* 0x0C */
} TextureRun;

/* A row of MobyClass.sound_defs (assumed). */
typedef struct ClassSound {
    char pad00[26];
    short index; /* 0x1A */
    int bank; /* 0x1C */
} ClassSound;

/* MobyClass with the parts that only the loader needs. */
typedef struct MobyClassFile {
    s32 parts; /* 0x00 MeshPart */
    u8 part_counts[3]; /* 0x04 near, far, and the metal ones (assumed) */
    u8 first_metal_part; /* 0x07 */
    u8 pad08[4];
    u8 seq_count; /* 0x0C */
    u8 pad0D[3];
    s32 collision; /* 0x10 */
    s32 joints; /* 0x14 (assumed) */
    s32 unk18;
    s32 *retarget_table; /* 0x1C how many, then their offsets */
    s32 gifs; /* 0x20 TextureRun */
    u8 pad24[4];
    ClassSound *sound_defs; /* 0x28 */
    s32 callbacks; /* 0x2C */
    u8 pad30[24];
    s32 seqs[1]; /* 0x48 */
} MobyClassFile;

/* AnimSeq, with offsets. */
typedef struct AnimSeqFile {
    u8 pad00[16];
    u8 frame_count; /* 0x10 */
    u8 pad11[3];
    s32 triggers; /* 0x14 */
    u8 pad18[4];
    s32 frames[1]; /* 0x1C */
} AnimSeqFile;

extern u8 resident_class_slot_by_id_r[] __asm__("D_001B3E40");
extern MaterialMap resident_class_material_maps[];
extern void build_indexed_resident_render_packet_r(TexturePacket *, void *, s32, s32, s32, s32,
                                                   s32) __asm__("func_002035B0");
extern void SetUpVisGifViewer_r(TexturePacket *packet, s32 draw_high, s32 draw_shift, s32 material_base,
                                s32 material_shift, s32 material_index) __asm__("func_00203808");

extern void func_00203B70_r(MobyClassFile *header, u8 *textures, u8 *material_map,
                            s32 class_id) __asm__("func_00203B70");
/* Makes the class of a moby ready: its offsets become addresses, and its textures become registers of the GS.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/textbin/prepare_resident_class_render_data.c, prepare_resident_class_render_data. */
void func_00203B70_r(MobyClassFile *pclass, u8 *textures, u8 *class_textures, s32 class_id) {
    s32 part_count;
    s32 class_slot;
    s32 part_index;
    s32 n;
    s32 parts_left;
    s32 texture_size;
    MeshPart *part;
    MeshPart *part_to_fix;
    TextureRun *run;
    u8 *run_texture;
    AnimSeqFile *seq;
    s32 *frame_offset;
    MaterialMap *map;
    TexturePacket *packet;
    s32 packed_size;
    s32 size;
    s32 texture;
    s32 pointer_count;
    s32 pointer_index;
    s32 seq_index;
    s32 frame_index;

    part_count = pclass->part_counts[0] + pclass->part_counts[1] + pclass->part_counts[2];
    if (pclass->parts != 0) {
        pclass->parts = (s32)pclass + pclass->parts;
        part_to_fix = (MeshPart *)pclass->parts;
        if (part_count != 0) {
            parts_left = part_count;
            do {
                part_to_fix->packet += (s32)pclass;
                part_to_fix->data += (s32)pclass;
                parts_left--;
                part_to_fix++;
            } while (parts_left != 0);
        }
    }
    if (pclass->collision != 0) {
        pclass->collision = (s32)pclass + pclass->collision;
    }
    if (pclass->joints != 0) {
        pclass->joints = (s32)pclass + pclass->joints;
    }
    if (pclass->unk18 != 0) {
        pclass->unk18 = (s32)pclass + pclass->unk18;
    }
    if (pclass->retarget_table != 0) {
        pclass->retarget_table = (s32 *)((u8 *)pclass + (s32)pclass->retarget_table);
        pointer_count = pclass->retarget_table[0];
        for (pointer_index = 0; pointer_index < pointer_count; pointer_index++) {
            pclass->retarget_table[pointer_index + 1] += (s32)pclass;
        }
    }
    if (pclass->gifs != 0) {
        pclass->gifs = (s32)pclass + pclass->gifs;
        run = (TextureRun *)pclass->gifs;
        do {
            run->target += (s32)pclass;
            run_texture = &run->textures[0];
            if (run->textures[0] != 255) {
                do {
                    *run_texture = class_textures[*run_texture];
                    run_texture++;
                } while (*run_texture != 255);
            }
        } while (run->target >= 0 && (run++, 1));
    }
    if (pclass->sound_defs != 0) {
        pclass->sound_defs = (ClassSound *)((s32)pclass + (s32)pclass->sound_defs);
    }
    for (seq_index = 0; seq_index < pclass->seq_count; seq_index++) {
        if (pclass->seqs[seq_index] != 0) {
            seq = (AnimSeqFile *)((u8 *)pclass + pclass->seqs[seq_index]);
            pclass->seqs[seq_index] = (s32)seq;
            if (seq->triggers != 0) {
                seq->triggers = (s32)pclass + seq->triggers;
            }
            for (frame_index = 0; frame_index < seq->frame_count; frame_index++) {
                seq->frames[frame_index] = (s32)pclass + seq->frames[frame_index];
            }
        }
    }

    class_slot = resident_class_slot_by_id_r[class_id];
    map = &resident_class_material_maps[class_slot];
    qcopy(map, class_textures);
    part = (MeshPart *)pclass->parts;
    for (part_index = 0; part_index < part_count; part_index++, part++) {
        packed_size = part->packet_size;
        texture_size = packed_size >> 16;
        size = packed_size & 0xFFFF;
        part->packet_size = size;
        packet = (TexturePacket *)(part->packet + (size - texture_size) * 16);
        for (n = 0; n < texture_size; n += 4) {
            texture = packet->texture;
            if (texture >= 0) {
                texture = map->textures[texture];
            }
            if (textures != 0) {
                build_indexed_resident_render_packet_r(packet, textures + texture * 16, packet->lod_constant,
                                                       packet->filter, packet->clamp_x, packet->clamp_y, texture);
            } else {
                SetUpVisGifViewer_r(packet, packet->lod_constant, packet->filter, packet->clamp_x, packet->clamp_y,
                                    texture);
            }
            packet++;
        }
    }
}

extern int resident_moby_class_count MACRO_ADDR;
extern unsigned char resident_class_slot_by_id[] NOT_SDA;
extern short resident_class_id_by_slot[];
extern char *moby_class_resources[] NOT_SDA;

/* Puts a class of mobys in the next free slot. It may have no model. */
void register_moby_class(void *pclass, int textures, int class_textures, int oclass) {
    int slot = resident_moby_class_count;

    resident_class_slot_by_id[oclass] = *(unsigned char *)&resident_moby_class_count;
    resident_class_id_by_slot[slot] = oclass;
    moby_class_resources[slot] = pclass;
    if (pclass == 0) {
        assign_moby_class_data(oclass);
        resident_moby_class_count = resident_moby_class_count + 1;
    } else {
        resident_class_original_field_2c[slot] = ((MobyClassFile *)pclass)->callbacks;
        assign_moby_class_data(oclass);
        resident_moby_class_count = resident_moby_class_count + 1;
        prepare_resident_class_render_data(pclass, textures, class_textures, oclass);
    }
}

__asm__(".section .text\n\tnop\n");

/* A texture in the list of a tie: the registers have the other order here. */
typedef struct TieTexturePacket {
    s32 texture; /* 0x00, then TEX0 */
    s32 pad04[3];
    s32 lod_constant; /* 0x10, then TEX1 */
    s32 filter;
    s32 pad18[2];
    s32 pad20[4]; /* 0x20, then MIPTBP1 */
    s32 clamp_x; /* 0x30, then CLAMP */
    s32 clamp_y;
    s32 pad38[2];
    s32 pad40[4]; /* 0x40, then ALPHA */
} TieTexturePacket;

extern int registered_object_render_class_count MACRO_ADDR;
extern short object_render_class_ids[] NOT_SDA;
extern unsigned char object_render_class_slot_by_id[] NOT_SDA;
extern ObjectRenderClass *object_render_classes[] NOT_SDA;
extern int object_render_class_fixed_thresholds[] NOT_SDA;
extern MaterialMap object_render_class_material_maps[] NOT_SDA;
extern int truncate_float_to_s32(float);

/* Puts a class of ties in the next free slot: its offsets become addresses, and its textures become registers of the
   GS. KEPT: the extra variables keep the order of the sums. */
void register_object_render_class(ObjectRenderClass *self, LevelTexture *textures, char *class_textures, int class_id) {
    int slot;
    int threshold;
    int k;
    int j;
    int unk0C;
    char *packets;
    char *packet;
    char *map;
    int texture;
    int lod_constant;
    int clamp_x;
    int clamp_y;
    int filter;
    int height_log2;
    int block;
    int first_block;
    int level_block_1;
    int level_block_2;
    int level_count;
    int template_index;
    int n;
    unsigned long tex1;
    unsigned long clamp;
    unsigned long template_tex0;
    unsigned long template_tex1;
    unsigned long template_mip;
    LevelTexture *row;

    object_render_class_ids[registered_object_render_class_count] = class_id;
    object_render_class_slot_by_id[class_id] = registered_object_render_class_count;
    object_render_classes[registered_object_render_class_count] = self;
    self->class_slot = registered_object_render_class_count;
    threshold = truncate_float_to_s32(self->scale * 1024.0f);
    slot = registered_object_render_class_count;
    registered_object_render_class_count = slot + 1;
    object_render_class_fixed_thresholds[slot] = threshold;

    self->first_instance = 0;
    self->instance_count = 0;

    for (k = 0; k < 3; k++) {
        if (self->lod_tables[k] != 0) {
            self->lod_tables[k] += (int)self;
            for (n = 0; n < self->lod_counts[k]; n++) {
                ((int *)self->lod_tables[k])[n * 4] += self->lod_tables[k];
            }
        }
    }

    unk0C = self->unk0C + (int)self;
    packets = (char *)(self->packets_offset + (int)self);
    self->unk0C = unk0C;
    self->packets_offset = (int)packets;

    map = (char *)object_render_class_material_maps + (object_render_class_slot_by_id[class_id] << 4);
    qcopy(map, class_textures);

    for (j = 0, packet = packets; j < self->packet_count; j++, packet += sizeof(TieTexturePacket)) {
        lod_constant = ((TieTexturePacket *)packet)->lod_constant;
        texture = *(unsigned char *)(map + j);
        filter = ((TieTexturePacket *)packet)->filter;
        clamp_x = ((TieTexturePacket *)packet)->clamp_x;
        clamp_y = ((TieTexturePacket *)packet)->clamp_y;

        if (textures != 0) {
            int width_units, half_width_units;
            int width_log2;
            long tex0, miptbp1;
            row = &textures[texture];
            block = (int)((unsigned int)(unsigned short)row->width << 16);
            width_units = block >> 22;
            half_width_units = block >> 23;
            if (!(0 < width_units)) {
                width_units = 1;
            }
            if (!(0 < half_width_units)) {
                half_width_units = 1;
            }
            width_log2 = log2dim(block >> 16);
            height_log2 = log2dim(row->height);
            first_block = g_gs_texture_allocation_base >> 8;
            level_block_2 = row->level_blocks[1] + first_block;
            level_block_1 = row->level_blocks[0] + first_block;
            block = row->palette_block + first_block;
            level_count = row->level_count;

            tex0 = ((unsigned long)(long)width_units << 14) | ((unsigned long)GS_PIXELS_8 << 20) |
                   ((unsigned long)(long)width_log2 << 26) | ((unsigned long)(long)height_log2 << 30) |
                   GS_TEX0_HAS_ALPHA | ((unsigned long)(long)block << 37) | GS_TEX0_LOAD_PALETTE;
            tex1 = ((unsigned long)(long)(level_count - 1) << 2) | ((unsigned long)1 << 5) |
                   ((unsigned long)(long)filter << 6) | ((unsigned long)(long)lod_constant << 32);
            miptbp1 = ((unsigned long)(long)half_width_units << 14) | ((unsigned long)(long)level_block_1 << 20) |
                      ((unsigned long)1 << 34) | ((unsigned long)(long)level_block_2 << 40) | ((unsigned long)1 << 54);
            clamp = (unsigned long)(long)clamp_x | ((unsigned long)(long)clamp_y << 2) |
                    ((unsigned long)(long)texture << 24);

            *(unsigned long *)packet = tex0;
            *(unsigned long *)(packet + 16) = tex1;
            *(unsigned long *)(packet + 32) = miptbp1;
            *(unsigned long *)(packet + 48) = clamp;
            *(unsigned long *)(packet + 64) = 0;
            continue;
        } else {
            unsigned long filter_bits, tex1_word, clamp_word;
            template_tex0 = *(unsigned long *)((char *)resident_material_templates + 24 * texture);
            template_index = texture * 3;
            template_tex1 = *(unsigned long *)((char *)resident_material_templates + ((template_index + 1) << 3));
            template_mip = *(unsigned long *)((char *)resident_material_templates + ((template_index + 2) << 3));
            filter_bits = ((unsigned long)(long)filter << 6) | (unsigned long)GS_TEX1_SMOOTH_NEAR;
            tex1_word = (template_tex1 & (unsigned long)GS_TEX1_LEVELS) | filter_bits |
                        ((unsigned long)(long)lod_constant << 32);
            clamp_word = (unsigned long)(long)clamp_x | ((unsigned long)(long)clamp_y << 2) |
                         ((unsigned long)(long)texture << 24);
            *(unsigned long *)packet = template_tex0;
            *(unsigned long *)(packet + 16) = tex1_word;
            *(unsigned long *)(packet + 32) = template_mip;
            *(unsigned long *)(packet + 48) = clamp_word;
            *(unsigned long *)(packet + 64) = 0;
        }
    }
}

/* The flat picture of a shrub, with three smaller copies. */
typedef struct FlatPicture {
    s16 width;
    s16 height;
    s16 level_count;
    s16 palette_block;
    s16 block;
    s16 level_blocks[3];
} FlatPicture;

typedef struct FlatPicturePacket {
    u8 pad00[16];
    union {
        u64 value;
        s32 parts[2]; /* until it is registered: the constant of the levels, the filter */
    } tex1; /* 0x10 */
    u64 tex1_register;
    union {
        u64 value;
        s32 parts[2];
    } tex0; /* 0x20 */
    u64 tex0_register;
    u64 miptbp1; /* 0x30 */
    u64 miptbp1_register;
} FlatPicturePacket;

/* A part of the model of a shrub: texture_count TexturePackets stand behind the first `size` rows. */
typedef struct ShrubPartHeader {
    s32 texture_count;
    s32 size; /* in units of 16 bytes */
} ShrubPartHeader;
typedef struct ShrubPart {
    u8 pad00[16];
    ShrubPartHeader header;
} ShrubPart;
typedef struct ShrubPartReference {
    ShrubPart *part;
    s32 unk4;
} ShrubPartReference;

/* ShrubClass with the parts that only the loader needs. */
typedef struct ShrubClassFile {
    u8 pad00[16];
    f32 scale; /* 0x10 */
    u8 pad14[2];
    u16 instance_count; /* 0x16 */
    void *first_instance;
    FlatPicturePacket *flat_picture; /* 0x1C */
    u8 pad20[6];
    u16 class_slot; /* 0x26 */
    s16 part_count; /* 0x28 */
    u8 pad2A[2];
    s32 unk2C;
    u8 pad30[16];
    ShrubPartReference parts[1]; /* 0x40 */
} ShrubClassFile;

extern ShrubClassFile *shrub_render_classes[64];
extern s16 shrub_render_class_ids[64];
extern u8 shrub_render_class_slot_by_id[1024];
extern s32 shrub_render_class_fixed_thresholds[64];
extern MaterialMap shrub_render_class_material_maps[64];
extern s32 registered_shrub_render_class_count MACRO_ADDR;
extern s32 g_gs_texture_allocation_base MACRO_ADDR;
extern u64 resident_material_templates_r[48] __asm__("D_0019E640");
extern s32 truncate_float_to_s32(f32);

/* Puts a class of shrubs in the next free slot: its offsets become addresses, and its textures become registers of
   the GS. Its flat picture may be a texture too, or it takes the last of the templates.
   Adapted from Lombyte's project (GPL-3.0): src/rendering/register_shrub_render_class.c, register_shrub_render_class
   (US 0x203B08).
   Adapted from Lombyte's project (GPL-3.0): src/rendering/register_shrub_render_class.c, register_shrub_render_class
   (US 0x203B08). */
void register_shrub_render_class(ShrubClassFile *shrub, LevelTexture *textures, MapQuad *class_textures,
                                 FlatPicture *flat, s32 class_id) {
    s32 part_index;
    s32 index;
    s32 fixed_threshold;
    MaterialMap *map;
    FlatPicturePacket *packed_flat;
    FlatPicturePacket *flat_packet;
    ShrubPartHeader *header;
    TexturePacket *packet;

    shrub_render_class_slot_by_id[class_id] = registered_shrub_render_class_count;
    shrub_render_class_ids[registered_shrub_render_class_count] = class_id;
    shrub_render_classes[registered_shrub_render_class_count] = shrub;
    shrub->class_slot = registered_shrub_render_class_count;
    fixed_threshold = truncate_float_to_s32(shrub->scale * 1024.0f);
    shrub_render_class_fixed_thresholds[registered_shrub_render_class_count] = fixed_threshold;
    registered_shrub_render_class_count++;
    shrub->first_instance = 0;
    shrub->instance_count = 0;
    if (shrub->unk2C != 0) {
        shrub->unk2C += (s32)shrub;
    }
    for (part_index = 0; part_index < shrub->part_count; part_index++) {
        shrub->parts[part_index].part = (ShrubPart *)(((s32)shrub->parts[part_index].part) + ((s32)shrub));
    }

    packed_flat = shrub->flat_picture;
    if (packed_flat != 0) {
        s32 clamp_x;
        s32 clamp_y;

        flat_packet = (FlatPicturePacket *)((s32)packed_flat + (s32)shrub);
        shrub->flat_picture = flat_packet;
        clamp_x = flat_packet->tex1.parts[0];
        clamp_y = flat_packet->tex1.parts[1];
        if (flat != 0) {
            s32 width_units[4];
            s32 width_log2;
            s32 height_log2;
            s32 first_block;
            u64 miptbp1;
            s32 width;
            s32 level;
            s32 level_count;
            s32 block;
            s32 palette_block;
            s32 level_block_1;
            s32 level_block_2;
            s32 level_block_3;

            width = flat->width;
            for (level = 0; level < 4; level++) {
                width_units[level] = width >> (level + 6);
                if (width_units[level] <= 0) {
                    width_units[level] = 1;
                }
            }

            width_log2 = log2dim(flat->width);
            height_log2 = log2dim(flat->height);
            level_count = flat->level_count;
            palette_block = flat->palette_block;
            first_block = g_gs_texture_allocation_base >> 8;
            block = flat->block + first_block;
            level_block_1 = flat->level_blocks[0] + first_block;
            level_block_2 = flat->level_blocks[1] + first_block;
            level_block_3 = flat->level_blocks[2] + first_block;
            flat_packet->tex1.value =
                (s64)(((u64)(level_count - 1) << 2) | ((u64)1 << 5) | ((u64)clamp_y << 6)) | ((s64)clamp_x << 32);
            flat_packet->tex0.value =
                (s64)((u64)((s64)block | ((s64)width_units[0] << 14) | ((s64)GS_PIXELS_8 << 20) |
                            ((s64)width_log2 << 26)) |
                      ((u64)height_log2 << 30) | GS_TEX0_HAS_ALPHA | ((u64)(palette_block + first_block) << 37)) |
                ((s64)4 << 61);
            miptbp1 = (u64)level_block_1 | ((u64)width_units[1] << 14);
            miptbp1 |= (u64)level_block_2 << 20;
            miptbp1 |= (u64)width_units[2] << 34;
            miptbp1 |= (u64)level_block_3 << 40;
            miptbp1 |= (u64)width_units[3] << 54;
            flat_packet->miptbp1 = miptbp1;
        } else {
            s32 template_index;
            s32 template_slot;
            u64 template_tex0;
            u64 template_tex1;
            u64 template_mip;
            u64 filter_bits;
            u64 tex1;

            for (template_index = 0; resident_material_templates_r[(template_index + 1) * 3] != 0; template_index++) {
            }
            template_tex0 = resident_material_templates_r[template_index * 3];
            template_slot = template_index * 3;
            template_tex1 = resident_material_templates_r[template_slot + 1];
            template_mip = resident_material_templates_r[template_slot + 2];
            filter_bits = ((u64)clamp_y << 6) | GS_TEX1_SMOOTH_NEAR;
            tex1 = (template_tex1 & GS_TEX1_LEVELS) | filter_bits | ((u64)clamp_x << 32);
            flat_packet->tex0.value = template_tex0;
            flat_packet->miptbp1 = template_mip;
            flat_packet->tex1.value = tex1;
        }
    }
    map = &shrub_render_class_material_maps[shrub_render_class_slot_by_id[class_id]];
    qcopy(map, class_textures);
    for (part_index = 0; part_index < shrub->part_count; part_index++) {
        header = &shrub->parts[part_index].part->header;
        packet = (TexturePacket *)((((u8 *)header) + (header->size * 16)) + 16);
        for (index = 0; index < header->texture_count; index++) {
            s32 texture;
            s32 clamp_x;
            s32 filter;
            s32 lod_constant;
            s32 clamp_y;

            texture = map->textures[packet->texture];
            lod_constant = packet->lod_constant;
            filter = packet->filter;
            clamp_x = packet->clamp_x;
            clamp_y = packet->clamp_y;
            if (textures != 0) {
                LevelTexture *row;
                s32 block;
                s32 row_width_units;
                s32 half_width_units;
                s32 width_log2;
                s32 height_log2;
                s32 first_block;
                s32 level_block_2;
                s32 level_block_1;
                s32 level_count;
                u64 tex0;
                u64 tex1;
                u64 miptbp1_word;
                u64 clamp;

                row = &textures[texture];
                block = (u16)row->width << 16;
                row_width_units = block >> 22;
                half_width_units = block >> 23;
                if (row_width_units <= 0) {
                    row_width_units = 1;
                }
                if (half_width_units <= 0) {
                    half_width_units = 1;
                }
                width_log2 = log2dim(block >> 16);
                height_log2 = log2dim(row->height);
                first_block = g_gs_texture_allocation_base >> 8;
                level_count = row->level_count;
                block = row->palette_block + first_block;
                level_block_1 = row->level_blocks[0] + first_block;
                level_block_2 = row->level_blocks[1] + first_block;
                tex1 = (s64)(((u64)(level_count - 1) << 2) | ((u64)1 << 5) | ((u64)filter << 6)) |
                       ((s64)lod_constant << 32);
                clamp = (u64)clamp_x | ((u64)clamp_y << 2) | ((u64)texture << 24);
                miptbp1_word = (s64)(((u64)half_width_units << 14) | ((u64)level_block_1 << 20) | ((u64)1 << 34) |
                                     ((u64)level_block_2 << 40)) |
                               ((s64)1 << 54);
                tex0 = (s64)((u64)(((s64)row_width_units << 14) | ((s64)GS_PIXELS_8 << 20) | ((s64)width_log2 << 26)) |
                             ((u64)height_log2 << 30) | ((u64)1 << 34) | ((u64)block << 37)) |
                       ((s64)4 << 61);
                *(u64 *)&packet->lod_constant = tex1;
                *(u64 *)&packet->clamp_x = clamp;
                *(u64 *)&packet->texture = miptbp1_word;
                *(u64 *)((u8 *)packet + 48) = tex0;
            } else {
                s32 template_index;
                u64 template_tex0;
                u64 template_tex1;
                u64 template_mip;
                u64 filter_bits;
                u64 tex1;
                u64 clamp;

                template_tex0 = resident_material_templates_r[texture * 3];
                template_index = texture * 3;
                template_tex1 = resident_material_templates_r[template_index + 1];
                template_mip = resident_material_templates_r[template_index + 2];
                filter_bits = ((u64)filter << 6) | GS_TEX1_SMOOTH_NEAR;
                tex1 = (template_tex1 & GS_TEX1_LEVELS) | filter_bits | ((u64)lod_constant << 32);
                clamp = (u64)clamp_x | ((u64)clamp_y << 2) | ((u64)texture << 24);
                *(u64 *)&packet->lod_constant = tex1;
                *(u64 *)&packet->clamp_x = clamp;
                *(u64 *)&packet->texture = template_mip;
                *(u64 *)((u8 *)packet + 48) = template_tex0;
            }
            packet++;
        }
    }
}

/* The ground of a level in its file. */
typedef struct TfragFile {
    int records; /* 0x00 */
    int record_count;
    float draw_distance; /* 0x08 */
} TfragFile;

/* TfragRecord with the parts that only the loader needs. */
typedef struct TfragRecordFile {
    char pad00[16];
    int data; /* 0x10 */
    char pad14[8];
    unsigned short textures; /* 0x1C in data */
    char pad1E[10];
    unsigned char texture_count; /* 0x28 */
    char pad29[23];
} TfragRecordFile;

/* A texture in its list. */
typedef struct TfragTexturePacket {
    s32 texture; /* 0x00, then TEX0 */
    s32 pad04[3];
    s32 lod_constant; /* 0x10, then TEX1 */
    s32 filter;
    s32 pad18[2];
    s32 clamp_x; /* 0x20, then CLAMP */
    s32 clamp_y;
    s32 pad28[2];
    s32 pad30[4]; /* 0x30, then MIPTBP1 */
    s32 pad40[4]; /* 0x40, then ALPHA */
} TfragTexturePacket;

/* The low half of a row. */
typedef struct PacketRow {
    long value;
    long reg;
} PacketRow;
extern int tfrag_render_record_count MACRO_ADDR;

extern char *tfrag_render_records MACRO_ADDR;

/* Makes the ground of a level ready: the distances at which it gets simpler, the addresses, and the registers of its
   textures. */
void initialize_tfrag_render_data(TfragFile *file, char *textures) {
    char *records;
    float distance;
    int i;
    int j;
    int count;
    int k;

    tfrag_render_record_count = *(int *)&file->record_count;
    distance = *(float *)&file->draw_distance;
    tfrag_render_ranges[0] = distance * 6.0f;
    tfrag_render_ranges[1] = distance * 4.0f;
    tfrag_render_ranges[2] = distance + distance;
    SetTfragDists();
    records = (char *)file + file->records;
    tfrag_render_records = records;
    count = tfrag_render_record_count;
    for (k = 0; k < count; k++) {
        *(int *)(records + k * 64 + 16) = (int)records + *(int *)(records + k * 64 + 16); /* data */
    }
    for (i = 0; i < tfrag_render_record_count; i++) {
        for (j = 0; j < ((TfragRecordFile *)tfrag_render_records)[i].texture_count; j++) {
            TfragRecordFile *record = (TfragRecordFile *)((i << 6) + (int)tfrag_render_records);
            unsigned long *packet =
                (unsigned long *)((char *)record->data + record->textures + j * sizeof(TfragTexturePacket));
            int texture = ((TfragTexturePacket *)packet)->texture;
            int lod_constant = ((TfragTexturePacket *)packet)->lod_constant;
            int filter = ((TfragTexturePacket *)packet)->filter;
            int clamp_x = ((TfragTexturePacket *)packet)->clamp_x;
            int clamp_y = ((TfragTexturePacket *)packet)->clamp_y;
            LevelTexture *row = (LevelTexture *)(textures + texture * 16);
            int t = (unsigned short)row->width << 16;
            int width_units = t >> 22;
            int half_width_units = t >> 23;
            long width_log2;
            int height_log2;
            int first_block;
            unsigned long tex0, tex1, clamp, miptbp1;

            if (!(0 < width_units)) {
                width_units = 1;
            }
            if (!(0 < half_width_units)) {
                half_width_units = 1;
            }
            width_log2 = log2dim(t >> 16);
            height_log2 = log2dim(row->height);
            first_block = g_gs_texture_allocation_base >> 8;
            tex0 = (unsigned long)0 | GS_TEX0_BUFFER_WIDTH(width_units) | GS_TEX0_PIXELS(GS_PIXELS_8) |
                   GS_TEX0_WIDTH_LOG2(width_log2) | GS_TEX0_HEIGHT_LOG2(height_log2) | GS_TEX0_HAS_ALPHA |
                   ((unsigned long)0 << 35) | GS_TEX0_PALETTE_BLOCK(row->palette_block + first_block) |
                   ((unsigned long)0 << 51) | ((unsigned long)0 << 55) | ((unsigned long)0 << 56) |
                   GS_TEX0_LOAD_PALETTE;
            t = row->level_count - 1;
            tex1 = (unsigned long)0 | ((unsigned long)t << 2) | ((unsigned long)1 << 5) | ((unsigned long)filter << 6) |
                   ((unsigned long)0 << 9) | ((unsigned long)0 << 19) |
                   ((unsigned long)(unsigned int)lod_constant << 32);
            clamp = (unsigned long)clamp_x | ((unsigned long)clamp_y << 2) | ((unsigned long)0 << 4) |
                    ((unsigned long)0 << 14) | ((unsigned long)texture << 24) | ((unsigned long)0 << 34);
            miptbp1 = (unsigned long)0 | ((unsigned long)half_width_units << 14) |
                      ((unsigned long)(row->level_blocks[0] + first_block) << 20) | ((unsigned long)1 << 34) |
                      ((unsigned long)(row->level_blocks[1] + first_block) << 40) | ((unsigned long)1 << 54);
            *packet = tex0;
            packet += 2;
            *packet = tex1;
            packet += 2;
            *packet = clamp;
            packet += 2;
            *packet = miptbp1;
            ((PacketRow *)packet)[1].value = 0;
        }
    }
}

/* The memory for some sectors, up to the next 4096. */
#define SECTOR_BYTES(sectors) ((((sectors) << SECTOR_LOG2) + 4095) & ~4095U)
#define DISC_STALL_FRAMES 720
#define NO_SOUND_BANK 0xFFFFFFFFU

extern DiscTable disc_table;
extern char D_1FF7FF0[];
extern int submit_audio_stream_io_request(int, int, int);

/* Starts to read a file that is needed while a level loads, to the end of the memory. */
int load_level_chunk_from_disc(void) {
    DiscTable *files = &disc_table;
    int size = ((files->level_chunk.size << SECTOR_LOG2) + 4183) & ~4095U;

    level_root = (int *)(((int)D_1FF7FF0 - size) & ~15);
    *level_root = 96;
    submit_audio_stream_io_request((int)level_root + *level_root, files->level_chunk.sector, files->level_chunk.size);
    return 1;
}

extern s16 ship_index[];
extern s32 cd_read_spindle_speed MACRO_ADDR;
extern u32 sound_bank_handle MACRO_ADDR;
extern s32 pal_mode MACRO_ADDR;
enum LevelLoadStage {
    LEVEL_LOAD_COMMON = 0, /* what all levels have */
    LEVEL_LOAD_LEVEL = 1,
    LEVEL_LOAD_SOUND = 2,
    LEVEL_LOAD_STOP_SOUNDS = 3,
    LEVEL_LOAD_FREE_BANK = 4,
    LEVEL_LOAD_LINK_SOUNDS = 5,
    LEVEL_LOAD_SEND_BANK = 6,
    LEVEL_LOAD_WAIT_FOR_BANK = 7
};

/* What is loaded for a level. KEPT: one object, for how its parts are addressed. */
struct LevelArchiveLoad {
    u16 stage; /* level_archive_load_state */
    s16 busy; /* level_archive_load_busy */
    CommonArchive *shared; /* level_root */
    u8 *sound; /* sound_archive_base */
    u8 *level; /* level_archive_base */
};
extern struct LevelArchiveLoad level_archive_load_state MACRO_ADDR;
extern s32 cd_read_wait_frames MACRO_ADDR;
extern s32 cd_read_slowdown_applied MACRO_ADDR;
extern u8 memory_end[] __asm__("D_1FF8000");
extern void store_sound_bank_handle_callback();

extern void snd_StopAllSounds();
extern s32 Stream_SubmitRead_r(void *, u32, u32) __asm__("func_002175C8");

extern s32 sce_cd_get_error_r() __asm__("func_00121930");

/* One step of the load of a level; returns 1 when all is there. After an error, or when the disc does not answer for
   12 seconds, the disc turns slower and the last file is read again. The sounds of the new level take the place of
   the old ones.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/gameplay/state/fun_00204428.c, service_level_archive_load.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/gameplay/state/fun_00204428.c, service_level_archive_load. */
s32 service_level_archive_load(void) {
    s32 stage;
    u16 next_stage;
    s32 retry_stage;
    s32 common_sector;
    s32 bytes;
    s32 level_sectors;
    s32 common_sectors;
    u8 *sound;
    u8 *level;
    u8 *common_start;
    s32 level_index;
    CommonArchive *common;

    level_index = ship_index[0] + 1;
    if (sce_cd_sync_s(1) != 0) {
        cd_read_wait_frames = cd_read_wait_frames + 1;
        if (cd_read_spindle_speed == 1) {
            if (cd_read_wait_frames > DISC_STALL_FRAMES) {
                cd_read_slowdown_applied = cd_read_spindle_speed;
                retry_stage = level_archive_load_state.stage - 1;
                cd_read_spindle_speed = 0;
                if ((u16)retry_stage <= LEVEL_LOAD_SOUND) {
                    level_archive_load_state.stage = retry_stage;
                }
                sce_cd_break();
            }
        }
        return 0;
    }
    if (sce_cd_get_error_r() != 0) {
        if (cd_read_slowdown_applied == 0) {
            cd_read_slowdown_applied = 1;
            retry_stage = level_archive_load_state.stage - 1;
            cd_read_spindle_speed = 0;
            if ((u16)retry_stage <= LEVEL_LOAD_SOUND) {
                level_archive_load_state.stage = retry_stage;
            }
        }
    }
    stage = (s16)level_archive_load_state.stage;
    switch (stage) {
        case LEVEL_LOAD_COMMON:
            if (pal_mode != 0) {
                bytes = SECTOR_BYTES(disc_table.sound_archive_alt.size);
            } else {
                bytes = SECTOR_BYTES(disc_table.sound_archive.size);
            }
            level_sectors = disc_table.level_archives[level_index].size;
            sound = memory_end - bytes;
            bytes = SECTOR_BYTES(level_sectors);
            level = sound - bytes;
            common_sectors = disc_table.shared_archive.size;
            bytes = SECTOR_BYTES(common_sectors);
            common_start = level - bytes;
            common_sector = disc_table.shared_archive.sector;
            level_archive_load_state.level = level;
            level_archive_load_state.sound = sound;
            level_archive_load_state.shared = (CommonArchive *)common_start;
            Stream_SubmitRead_r(common_start, common_sector, common_sectors);
            level_archive_load_state.stage = level_archive_load_state.stage + 1;
            break;
        case LEVEL_LOAD_LEVEL:
            Stream_SubmitRead_r(level_archive_load_state.level, disc_table.level_archives[level_index].sector,
                                disc_table.level_archives[level_index].size);
            level_archive_load_state.stage = level_archive_load_state.stage + 1;
            break;
        case LEVEL_LOAD_SOUND:
            if (pal_mode != 0) {
                Stream_SubmitRead_r(level_archive_load_state.sound, disc_table.sound_archive_alt.sector,
                                    disc_table.sound_archive_alt.size);
            } else {
                Stream_SubmitRead_r(level_archive_load_state.sound, disc_table.sound_archive.sector,
                                    disc_table.sound_archive.size);
            }
            level_archive_load_state.stage = level_archive_load_state.stage + 1;
            break;
        case LEVEL_LOAD_STOP_SOUNDS:
            if (level_archive_load_state.busy != 0) {
                return 0;
            }
            snd_StopAllSounds();
            if (sound_bank_handle != 0) {
                next_stage = level_archive_load_state.stage;
                level_archive_load_state.stage = next_stage + 1;
            } else {
                level_archive_load_state.stage = LEVEL_LOAD_SEND_BANK;
            }
            break;
        case LEVEL_LOAD_FREE_BANK:
            if (snd_FlushSoundCommands() != 0) {
                return 0;
            }
            snd_UnloadBank(sound_bank_handle);
            next_stage = level_archive_load_state.stage;
            sound_bank_handle = 0;
            level_archive_load_state.stage = next_stage + 1;
            break;
        case LEVEL_LOAD_LINK_SOUNDS:
            if (snd_FlushSoundCommands() != 0) {
                return 0;
            }
            snd_ResolveBankXREFS();
            level_archive_load_state.stage = level_archive_load_state.stage + 1;
            break;
        case LEVEL_LOAD_SEND_BANK:
            if (snd_FlushSoundCommands() != 0) {
                return 0;
            }
            common = level_archive_load_state.shared;
            sound_bank_handle = NO_SOUND_BANK;
            snd_BankLoadFromEE_CB(common->sound_bank + (s32)common, (s32)store_sound_bank_handle_callback,
                                  (u32)&sound_bank_handle);
            level_archive_load_state.stage = level_archive_load_state.stage + 1;
            break;
        case LEVEL_LOAD_WAIT_FOR_BANK:
            if (snd_FlushSoundCommands() != 0) {
                return 0;
            }
            if ((u32)sound_bank_handle == NO_SOUND_BANK) {
                return 0;
            }
            snd_ResolveBankXREFS();
            return 1;
    }
    return 0;
}

/* A part of a scene: what all its actors do in 96 frames. */
typedef struct SceneChunkFile {
    unsigned short length; /* 0x00 of the whole scene */
    unsigned char pad02[2];
    int subtitles; /* 0x04 */
    unsigned short sound_start; /* 0x08 */
    unsigned char pad0A[2];
    unsigned short moby_count; /* 0x0C */
    unsigned char pad0E[2];
    int camera_path; /* 0x10 */
    int actors[1]; /* 0x14 SceneActor */
} SceneChunkFile;

/* An actor: its class, its places (three for each half frame), and an animation. */
typedef struct SceneActor {
    int oclass; /* 0x00 */
    int unk04[2];
    int places; /* 0x0C */
    /* 0x10 AnimSeq */
} SceneActor;
extern CutsceneState render_sequence_t __asm__("D_0018CC20") NOT_SDA;
extern SpaceFlight level_render_state;
extern struct Hero g_hero;
extern int g_game_mode MACRO_ADDR;
extern int cutscene_moby_ids_by_content_variant[];

/* Makes the next part of a scene ready: unpacks it, and gives each actor its animation and its places. Actors that are
   not there yet are made. In the flight through space the first one is the ship, which is another class for each ship.
   KEPT: the sums that find the animation. Adapted from Lombyte's project (GPL-3.0) for PAL. */
void update_world_object_animation(void *unused) {
    SceneChunkFile *chunk;
    struct Moby *moby;
    int *actor_offset;
    int *actor;
    int i;
    int k;
    int seq;
    int oclass;
    int offset;
    int places;
    int subtitles;

    flush_cache(0);
    fast_decompress(render_sequence_t.memory2, render_sequence_t.memory);
    flush_cache(0);

    chunk = (SceneChunkFile *)render_sequence_t.memory;
    render_sequence_t.camera_frame = 0;
    actor_offset = chunk->actors;
    render_sequence_t.length = chunk->length;
    subtitles = chunk->subtitles;
    render_sequence_t.sound_start = chunk->sound_start;
    render_sequence_t.moby_count = chunk->moby_count;
    render_sequence_t.camera_path = (CutsceneCameraKey *)((int)chunk + chunk->camera_path);
    if (subtitles < 1024) {
        render_sequence_t.subtitles = 0;
    } else {
        render_sequence_t.subtitles = (struct Subtitle *)((int)chunk + subtitles);
    }

    for (i = 0; i < render_sequence_t.moby_count; i++) {
        offset = *actor_offset++;
        actor = (int *)((unsigned char *)chunk + offset);
        oclass = actor[0];
        actor = (int *)((unsigned char *)actor + 12);
        places = (int)chunk + actor[0];
        actor = (int *)((unsigned char *)actor + 4);
        if (g_game_mode == GAME_MODE_SPACE && i == 0 && oclass == MOBY_CLASS_PURPLE_SHIP_533) {
            oclass = cutscene_moby_ids_by_content_variant[level_render_state.ship_model];
        }
        moby = render_sequence_t.mobys[i];
        if (moby == 0) {
            moby = CreateMoby(oclass);
            seq = moby->pclass->seq_count;
            moby->pclass->seq_count = seq + 1;
            moby->seq = seq;
            moby->next_seq = seq;
            moby->draw_dist = 511;
            moby->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
            moby->unk72 = 255;
            moby->collision = 0;
            if (g_hero.moby == 0) {
                moby->spawn_frame = 0x38383800000000;
            } else {
                moby->spawn_frame = g_hero.moby->spawn_frame;
            }
            if (moby->pclass->unk06) {
                moby->unk73 = 24;
            }
            render_sequence_t.mobys[i] = moby;
        }
        moby->pvars = (u8 *)places;
        moby->pclass->seqs[moby->seq] = (AnimSeq *)actor;
        for (k = 0; k < ((unsigned char *)actor)[16]; k++) {
            int *frames = (int *)((unsigned char *)actor + 28);

            frames[k] = (int)actor + frames[k];
        }
    }
}

LINKER_REMNANT("asm/remnants/text", func_00205218);

extern void update_world_object_animation(void *);
extern int render_sequence NOT_SDA;
extern int vu1_chain_buffer_2 NOT_SDA;

extern int current_vu_chain MACRO_ADDR;

/* Makes part `number` of the scene in memory ready. KEPT: the subtraction keeps the order of the sum.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
void parse_space_scene_chunk(int number) {
    char *sequence = (char *)&render_sequence;
    char *chunk = sequence - (-(number * 4));
    ((CutsceneState *)sequence)->memory2 = ((CutsceneState *)chunk)->packed_chunks[0];
    update_world_object_animation(chunk);
    ((CutsceneState *)sequence)->memory2 = vu1_chain_buffer_2 + current_vu_chain;
}

#define ITEM_DEFS 37

extern int runtime_resource_tag MACRO_ADDR;
extern int class_resource_count MACRO_ADDR;
extern int active_class_resource_index MACRO_ADDR;
extern int active_decode_buffer MACRO_ADDR;

extern int class_resource_ids[];
#ifdef OPENRAC_HOSTGEN
/* These parallel class-resource arrays form one block. The first base is paired through its
   level loader; the later arrays do not each have a direct address-forming instruction there,
   so the port (OpenRAC's hostgen) reaches them from the first base and relocates them with it. */
#undef compressed_class_resources
#undef class_material_maps
#undef class_runtime_indices
#define compressed_class_resources ((int *)((char *)class_resource_ids + 0x60))
#define class_material_maps ((char (*)[16])((char *)class_resource_ids + 0x120))
#define class_runtime_indices ((short (*)[16])((char *)class_resource_ids + 0x2A0))
#else
extern int compressed_class_resources[];
extern short class_runtime_indices[][16];
extern char class_material_maps[][16];
#endif
extern unsigned char resident_indexed_textures[];
extern ItemDef item_info_table[];
extern unsigned char gold_weapon_purchased[];
extern long gold_weapon_texture_state[];

/* Unpacks a class that is not in the level all the time, such as the weapons in the vendor. There is room for two of
   them: without a number it takes the one that was not used last. A gold weapon gets its own texture. KEPT: the sum
   with item_info_table changes which registers are used. */
void select_world_object_resource_tables(int oclass, int buffer) {
    int n;
    int resource;
    MobyClassFile *pclass;
    void **classes;
    unsigned char slot;
    int bank;
    int item;

    if (active_class_resource_index >= 0 && class_resource_ids[active_class_resource_index] == oclass) {
        return;
    }
    for (active_class_resource_index = 0; active_class_resource_index < class_resource_count;
         active_class_resource_index++) {
        if (class_resource_ids[active_class_resource_index] == oclass) {
            break;
        }
    }
    if (buffer == -1) {
        buffer = active_decode_buffer == 0;
    }
    active_decode_buffer = buffer;
    pclass = (MobyClassFile *)((char *)level_resource_buffers.class_buffers + buffer * 98304);
    flush_cache(0);
    ((void (*)(int, void *))fast_decompress)(compressed_class_resources[active_class_resource_index], pclass);
    flush_cache(0);
    slot = resident_class_slot_by_id[oclass];
    classes = moby_class_resources;
    classes[slot] = pclass;
    resident_class_original_field_2c[slot] = pclass->callbacks;
    ((void (*)(void *, void *, void *, int))prepare_resident_class_render_data)(
        pclass, resident_indexed_textures, class_material_maps[active_class_resource_index], oclass);
    resource = active_class_resource_index;
    bank = runtime_resource_tag;
    for (n = 0; n < 16; n++) {
        short sound = class_runtime_indices[resource][n];
        if (sound >= 0) {
            ((MobyClassFile *)classes[slot])->sound_defs[n].index = sound;
            ((MobyClassFile *)classes[slot])->sound_defs[n].bank = bank;
        }
    }
    for (item = 0; item < ITEM_DEFS; item++) {
        if (((ItemDef *)((char *)item_info_table + 16 - 16))[item].oclass == oclass) {
            MobyClassFile *gold_class;
            MeshPart *part;
            char *packet;
            if (gold_weapon_purchased[item] == 0)
                return;
            gold_class = (MobyClassFile *)moby_class_resources[slot];
            if (gold_class->part_counts[2] == 0)
                return;
            part = &((MeshPart *)gold_class->parts)[gold_class->first_metal_part];
            packet = part->packet + (part->packet_size - 4) * 16;
            *(long *)(packet + 32) = gold_weapon_texture_state[0];
            *(long *)(packet + 48) = gold_weapon_texture_state[2];
            return;
        }
    }
}
