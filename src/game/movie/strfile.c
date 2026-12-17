#include "common.h"
#include "structs/misc.h"
#include "core/cdvd/callbacks.h"
#include "core/cdvd/read.h"

/*
 * movie/strfile.cpp in the original source; text 0x23CE18-0x23CEC8.
 * Name and boundary from the NTSC split of this game, mapped to PAL by matching function
 * sizes -- see docs/history/decomp-progress.md. Compiled as C for now.
 */

#include "structs/movie.h"

#define SECTOR_LOG2 11 /* a sector of the disc has 2048 bytes */

/* Starts with the file of a movie. */
int mpeg_cd_stream_open(StrFile *file, int sector, int size) {
    file->sector = sector;
    file->size = size;
    return 1;
}

/* Nothing to do. */
int mpeg_cd_stream_close(StrFile *file) {
    return 1;
}

/* Reads the next bytes of the movie and waits for them, or only starts to read (no_wait). Returns how many are there. */
int read_cd_stream_sectors(void *file, int dest, int bytes, int no_wait) {
    struct {
        unsigned char retries, speed, pattern, padding;
    } mode;
    int done = 0;
    int sectors = bytes >> SECTOR_LOG2;

    mode.retries = 100;
    mode.speed = 0;
    mode.pattern = 0;
    sce_cd_read(((StrFile *)file)->sector, sectors, dest, &mode);
    if (no_wait == 0) {
        ((StrFile *)file)->sector = ((StrFile *)file)->sector + sectors;
        sce_cd_sync_s(0);
        done = bytes;
    }
    return done;
}
