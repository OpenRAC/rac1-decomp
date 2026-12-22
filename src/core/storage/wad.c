#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/cdvd/read.h"
#include "core/gs/put_draw_env.h"
#include "core/cdvd/callbacks.h"
#include "core/cdvd/commands.h"
#include "structs/disc.h"

/*
 * wad.cpp (0x12F348-0x12F580), the last object in core_text: the game's own
 * code over libcdvd, for reads that wait. Name from the NTSC split.
 *
 * All three ask for 32 tries at the speed of the moment and 2048-byte
 * sectors, wait a frame at a time, and start again until there is no error.
 * Used by InitOnce and space.c. Later reads go through 989snd, which shares
 * the drive (snd_StreamSafeCdRead).
 */

extern unsigned char cd_read_spindle_speed[4] MACRO_ADDR;

/* wad_GetSectors(int, int, void *): reads SECTORS sectors from LBA into BUF. Returns the number of bytes. */
int wad_GetSectors_FiiPv(int lba, int sectors, void *buf) {
    CdReadMode mode;

    mode.tries = CD_READ_TRIES;
    mode.speed = cd_read_spindle_speed[0];
    mode.sector_size = CD_SECTORS_OF_2048;
    mode.pad03 = 0;

    do {
        sce_cd_read(lba, sectors, buf, &mode);
        while (sce_cd_sync(1) != 0) {
            sce_gs_sync_v(0);
        }
    } while (sce_cd_get_error() != 0);

    return sectors << SECTOR_LOG2;
}

extern int disc_table[];

/* Reads the game's table of contents, disc_table, from its fixed place on the disc. */
int load_disc_table(void) {
    char buf[DISC_TABLE_SECTORS << SECTOR_LOG2];
    CdReadMode mode;
    unsigned int i;

    mode.tries = CD_READ_TRIES;
    mode.speed = cd_read_spindle_speed[0];
    mode.sector_size = CD_SECTORS_OF_2048;
    mode.pad03 = 0;

    do {
        sce_cd_read(DISC_TABLE_SECTOR, DISC_TABLE_SECTORS, buf, &mode);
        while (sce_cd_sync(1) != 0) {
            sce_gs_sync_v(0);
        }
    } while (sce_cd_get_error() != 0);

    for (i = 0; i < DISC_TABLE_SIZE; i++) {
        ((char *)disc_table)[i] = buf[i];
    }
    return 1;
}

extern int level_archive_disc_extents[]; /* pairs: sector and size */
extern int pad_globals_base[];

/* Reads the table at the start of level archive INDEX into the memory at pad_globals_base. The archive's
   sector comes from level_archive_disc_extents and is read again on every try. */
int load_level_archive_table(int index) {
    int *sector;
    char buf[LEVEL_TABLE_SECTORS << SECTOR_LOG2];
    CdReadMode mode;
    unsigned int i;

    mode.tries = CD_READ_TRIES;
    mode.speed = cd_read_spindle_speed[0];
    mode.sector_size = CD_SECTORS_OF_2048;
    mode.pad03 = 0;
    sector = &level_archive_disc_extents[index * 2];

    do {
        sce_cd_read(*sector, LEVEL_TABLE_SECTORS, buf, &mode);
        while (sce_cd_sync(1) != 0) {
            sce_gs_sync_v(0);
        }
    } while (sce_cd_get_error() != 0);

    for (i = 0; i < LEVEL_TABLE_SIZE; i++) {
        ((char *)pad_globals_base)[i] = buf[i];
    }
    return 1;
}
