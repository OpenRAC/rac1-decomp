#ifndef STRUCTS_DISC_H
#define STRUCTS_DISC_H

#include "common.h"

typedef struct DiscFile DiscFile;
typedef struct DiscTable DiscTable;

#define SECTOR_LOG2 11 /* a sector of the disc has 2048 bytes */

/* Where a file is on the disc. */
struct DiscFile {
    s32 sector;
    s32 size;
};

/* disc_table: where every file is on the disc, loaded at boot. */
struct DiscTable {
    u8 pad_0[8];
    struct DiscFile debug_font; /* 0x8 */
    struct DiscFile memcard_data; /* 0x10, read by memcard_update_state and memcard_restore_game */
    struct DiscFile animation_streams[48]; /* 0x18, streamed animations by archive index */
    struct DiscFile shopkeeper; /* 0x198, animations of the robot in the vendor */
    struct DiscFile music_10000[37]; /* 0x1A0, music tracks 10000.. */
    struct DiscFile unk2C8[6]; /* 0x2C8, one per language */
    struct DiscFile unk2F8[6]; /* 0x2F8, one per language */
    u8 pad_328[464];
    struct DiscFile level_chunk; /* 0x4F8, read by load_level_chunk_from_disc */
    u8 pad_500[800];
    struct DiscFile level_maps[19]; /* 0x820, by level */
    struct DiscFile level_maps_with_secrets[19]; /* 0x8B8, the same with what the Map-O-Matic shows */
    u8 pad_950[1456];
    s32 music_50000[40][6]; /* 0xF00, tracks 50000.., one location per language */
    struct DiscFile iop_modules; /* 0x12C0, the drivers for the IOP */
    struct DiscFile level_archives[24]; /* 0x12C8, by level index */
    struct DiscFile loading_slides[6]; /* 0x1388, one per language */
    struct DiscFile unk13B8; /* 0x13B8 */
    struct DiscFile music_40000[36]; /* 0x13C0, music tracks 40000.. */
    s32 sound_bank; /* 0x14E0, passed to load_audio_bank_by_location */
    s32 pad_14E4;
    struct DiscFile title_screen; /* 0x14E8, the flight behind the title */
    u8 pad_14F0[8];
    struct DiscFile wad_chunks[6]; /* 0x14F8, level wad chunks */
    struct DiscFile help_text; /* 0x1528, per-language archive read by update_menu_help_text_load */
    struct DiscFile unk1530[14]; /* 0x1530, overlays: x of an x/y pair picked by D_0015ED80 */
    struct DiscFile unk15A0[14]; /* 0x15A0, the y half of the 0x1530 pair */
    struct DiscFile animation_table; /* 0x1610, read with animation_asset_read_active set */
    struct DiscFile music_60000[18]; /* 0x1618, music tracks 60000.. */
    struct DiscFile slides[20]; /* 0x16A8, the pictures of the slideshow */
    struct DiscFile slides_50hz[20]; /* 0x1748 */
    u8 pad_17E8[32];
    struct DiscFile story_movies[19]; /* 0x1808 */
    struct DiscFile story_movies_50hz[19]; /* 0x18A0 */
    struct DiscFile movies[12]; /* 0x1938, level transition movies */
    struct DiscFile movies_alt[12]; /* 0x1998, picked by the video mode flag */
    struct DiscFile unk19F8[3]; /* 0x19F8, overlays: x/y pair picked by D_0015ED80 */
    struct DiscFile unk1A10[3]; /* 0x1A10, the y half of the 0x19F8 pair */
    struct DiscFile movies_one_language[5]; /* 0x1A28, movies with no speech (assumed) */
    struct DiscFile movies_one_language_50hz[5]; /* 0x1A50 */
    struct DiscFile start_movies[4]; /* 0x1A78, played by start_level */
    struct DiscFile start_movies_alt[4]; /* 0x1A98, while D_0015ED80 is set */
    u8 pad_1AB8[3760];
    struct DiscFile shared_archive; /* 0x2968 */
    struct DiscFile sound_archive; /* 0x2970 */
    struct DiscFile sound_archive_alt; /* 0x2978, while D_0015ED80 is set */
    u8 pad_2980[8];
    struct DiscFile music_20000[36]; /* 0x2988, music tracks 20000.. */
    s32 music_tracks[1]; /* 0x2AA8, by track number */
};

#endif /* STRUCTS_DISC_H */
