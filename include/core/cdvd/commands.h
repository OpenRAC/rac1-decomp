#ifndef CORE_CDVD_COMMANDS_H
#define CORE_CDVD_COMMANDS_H

/* What Sony's libcdvd says to its half on the IOP. The numbers are the same as in the public ps2sdk. */

/* The RPC servers. N commands move the disc, S commands are short questions. */
#define CDVD_SERVER_INIT 0x80000592
#define CDVD_SERVER_S_COMMANDS 0x80000593
#define CDVD_SERVER_N_COMMANDS 0x80000595
#define CDVD_SERVER_DISK_READY 0x8000059A

/* The SIF command that the IOP sends when the power button is pressed */
#define CDVD_CMD_POWER_OFF 0x80000012

/* Functions of the server of the N commands */
enum CdvdNCommand { CDVD_N_READ = 1, CDVD_N_DISK_READY = 14 };

/* Functions of the server of the S commands */
enum CdvdSCommand { CDVD_S_READ_CLOCK = 1, CDVD_S_GET_ERROR = 4, CDVD_S_BREAK = 22, CDVD_S_MEDIA_MODE = 34 };

/* The numbers that the pre-checks get, for the debug messages: only MEDIA_MODE is as above */
enum CdvdCheckId {
    CDVD_CHECK_DISK_READY = 2,
    CDVD_CHECK_GET_ERROR = 3,
    CDVD_CHECK_READ = 4,
    CDVD_CHECK_READ_CLOCK = 15,
    CDVD_CHECK_BREAK = 30,
    CDVD_CHECK_MEDIA_MODE = 34
};

/* cd_callback_num: what runs now; -1 tells the callback thread to end */
enum CdvdRunning { CDVD_RUNS_NOTHING = 0, CDVD_RUNS_READ = 1, CDVD_RUNS_BREAK = 8 };

/* sceCdInit */
enum CdvdInitMode {
    CDVD_INIT = 0,
    CDVD_INIT_NO_CHECK = 1, /* Sony's SCECdINoD: does not look for a disc; here the same as CDVD_INIT */
    CDVD_INIT_EXIT = 5 /* ends the work with the drive */
};

/* sceCdDiskReady */
#define CDVD_COMPLETE 2
#define CDVD_NOT_READY 6

/* The same memory, but not through the cache: for what the IOP wrote */
#define CDVD_UNCACHED 0x20000000

/* CdReadMode.sector_size: how many bytes of each sector are read */
enum CdSectorSize { CD_SECTORS_OF_2048 = 0, CD_SECTORS_OF_2328 = 1, CD_SECTORS_OF_2340 = 2 };

/* sceCdRMode: how to read */
typedef struct {
    char tries;
    char speed;
    char sector_size; /* enum CdSectorSize */
    char pad03;
} CdReadMode;

#define CD_READ_TRIES 32 /* what the game asks for */

#endif /* CORE_CDVD_COMMANDS_H */
