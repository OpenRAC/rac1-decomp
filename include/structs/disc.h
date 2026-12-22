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

/* A part of a file, in bytes. */
typedef struct FilePart {
    s32 offset;
    s32 size;
} FilePart;

/* The start of the file DiscTable.iop_modules: what the game needs before its first level. Pictures are packed. */
typedef struct BootArchive {
    FilePart picture_60hz; /* 0x00 shown while the title loads */
    FilePart picture_50hz; /* 0x08 */
    FilePart no_card_pictures[6]; /* 0x10 by language: there is no memory card */
    FilePart card_full_pictures[6]; /* 0x40 by language: not enough room on it */
    FilePart iop_modules[9]; /* 0x70 the drivers for the IOP */
} BootArchive;

/* The two tables of contents (core/storage/wad.c). They lie one after the other in memory, and DiscTable covers both:
   up to 0x2960 it is the table of the game, loaded at boot; from there on it is the table of the level archive that was
   loaded last. */
#define DISC_TABLE_SECTOR 1500
#define DISC_TABLE_SECTORS 6
#define DISC_TABLE_SIZE 0x2960
#define LEVEL_TABLE_SECTORS 5
#define LEVEL_TABLE_SIZE 0x2434

/* disc_table: where every file is on the disc. */
struct DiscTable {
    u8 pad_0[8];
    struct DiscFile debug_font; /* 0x8 */
    struct DiscFile memcard_data; /* 0x10, read by memcard_update_state and memcard_restore_new_game */
    struct DiscFile animation_streams[48]; /* 0x18, streamed animations by archive index */
    struct DiscFile shopkeeper; /* 0x198, animations of the robot in the vendor */
    struct DiscFile music_10000[37]; /* 0x1A0, speech 10000.. */
    struct DiscFile split_picture_left[6]; /* 0x2C8, one per language (update_menu_split_picture) */
    struct DiscFile split_picture_right[6]; /* 0x2F8, the other half */
    u8 pad_328[464];
    struct DiscFile level_chunk; /* 0x4F8, read by load_level_chunk_from_disc in place of a level */
    u8 pad_500[800];
    struct DiscFile level_maps[19]; /* 0x820, by level */
    struct DiscFile level_maps_with_secrets[19]; /* 0x8B8, the same with what the Map-O-Matic shows */
    u8 pad_950[1456];
    s32 music_50000[40][6]; /* 0xF00, speech 50000.., one location per language */
    struct DiscFile iop_modules; /* 0x12C0, the drivers for the IOP */
    /* Not of levels: [1] to [3] are the ships of the hero (SpaceFlight.ship_model + 1), [4] to [13] the scenes in which
       the hero boards or lands at 60 Hz, [14] to [23] the same at 50 Hz (load_ship_scene). */
    struct DiscFile level_archives[24]; /* 0x12C8 */
    struct DiscFile loading_slides[6]; /* 0x1388, one per language */
    struct DiscFile space_flight; /* 0x13B8, the flight through space, packed (initialize_level_runtime) */
    struct DiscFile music_40000[36]; /* 0x13C0, sounds of the ship scenes, 40000.. */
    s32 sound_bank; /* 0x14E0, passed to load_audio_bank_by_location */
    s32 pad_14E4;
    struct DiscFile title_screen; /* 0x14E8, the flight behind the title */
    u8 pad_14F0[8];
    struct DiscFile wad_chunks[6]; /* 0x14F8, the HUD before a level: [0] the list, the others the pictures */
    struct DiscFile help_text; /* 0x1528, per-language archive read by update_menu_help_text_load */
    struct DiscFile vendor_scenes[14]; /* 0x1530, at 60 Hz (load_vendor_scene) */
    struct DiscFile vendor_scenes_50hz[14]; /* 0x15A0 */
    struct DiscFile animation_table; /* 0x1610, read with animation_asset_read_active set */
    struct DiscFile music_60000[18]; /* 0x1618, speech 60000.. */
    struct DiscFile slides[20]; /* 0x16A8, the pictures of the slideshow */
    struct DiscFile slides_50hz[20]; /* 0x1748 */
    u8 pad_17E8[16];
    struct DiscFile intro_movie; /* 0x17F8 */
    struct DiscFile intro_movie_50hz; /* 0x1800 */
    struct DiscFile story_movies[19]; /* 0x1808 */
    struct DiscFile story_movies_50hz[19]; /* 0x18A0 */
    struct DiscFile movies[12]; /* 0x1938, level transition movies */
    struct DiscFile movies_alt[12]; /* 0x1998, the same at 50 Hz (pal_mode) */
    struct DiscFile extra_movies[3]; /* 0x19F8, at 60 Hz: of Aridia, Batalia and Kalebo III (play_extra_movie) */
    struct DiscFile extra_movies_50hz[3]; /* 0x1A10 */
    struct DiscFile movies_one_language[5]; /* 0x1A28, always with language 0 (queue_language_zero_movie) */
    struct DiscFile movies_one_language_50hz[5]; /* 0x1A50 */
    struct DiscFile start_movies[4]; /* 0x1A78, played by play_title_movie */
    struct DiscFile start_movies_alt[4]; /* 0x1A98, at 50 Hz (pal_mode) */
    s32 help_voices[6][150]; /* 0x1AB8, tracks 30000.., one row for each language */
    u8 pad_28C8[160]; /* from 0x2960 on it is the table of the level archive */
    struct DiscFile shared_archive; /* 0x2968, the core file: what the level is made of (CommonArchive) */
    struct DiscFile gameplay_archive; /* 0x2970, the gameplay file, packed (structs/level_file.h) */
    struct DiscFile gameplay_archive_alt; /* 0x2978, the same for 50 Hz (pal_mode) */
    u8 pad_2980[8];
    struct DiscFile music_20000[36]; /* 0x2988, speech 20000.. */
    s32 music_tracks[1]; /* 0x2AA8, the music, by track number */
};

/* The start of the core file of a level (DiscTable.shared_archive): what it is made of. */
typedef struct CommonArchive {
    FilePart code; /* 0x00 the program of the level */
    int sound_bank; /* 0x08 */
    int sound_bank_size; /* 0x0C not read here */
    FilePart index; /* 0x10 LevelIndex (structs/level_file.h) */
    FilePart textures; /* 0x18 the pictures that stay in the memory of the GS */
    FilePart hud; /* 0x20 the list of the pictures */
    FilePart hud_banks[5]; /* 0x28 */
    FilePart data; /* 0x50 all else, packed */
} CommonArchive;
/* The steps of service_level_archive_load. */
enum LevelLoadStage {
    LEVEL_LOAD_COMMON = 0, /* starts to read the core file of the level */
    LEVEL_LOAD_LEVEL = 1, /* the ship of the hero */
    LEVEL_LOAD_GAMEPLAY = 2, /* the gameplay file */
    LEVEL_LOAD_STOP_SOUNDS = 3,
    LEVEL_LOAD_FREE_BANK = 4,
    LEVEL_LOAD_LINK_SOUNDS = 5,
    LEVEL_LOAD_SEND_BANK = 6,
    LEVEL_LOAD_WAIT_FOR_BANK = 7
};

/* What is loaded for a level (level_archive_load_state). KEPT: one object, for how its parts are addressed. */
typedef struct LevelArchiveLoad {
    u16 stage; /* enum LevelLoadStage */
    s16 busy; /* level_archive_load_busy */
    CommonArchive *shared; /* level_root: the core file */
    u8 *gameplay; /* gameplay_file: the gameplay file */
    u8 *level; /* ship_file: the ship */
} LevelArchiveLoad;

#endif /* STRUCTS_DISC_H */
