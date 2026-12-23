#ifndef STRUCTS_LIBC_STAT_H
#define STRUCTS_LIBC_STAT_H

/* What kind of file it is: newlib's bits of st_mode */
#define S_IFMT 0xF000
#define S_IFCHR 0x2000 /* a device that reads and writes characters, like the TTY */
#define S_IFREG 0x8000 /* a plain file */

/* newlib's struct stat: what fstat says about an open file */
typedef struct {
    short st_dev;
    short st_ino;
    int st_mode; /* 0x04 the S_IF kind, and the rights */
    unsigned short st_nlink;
    unsigned short st_uid;
    unsigned short st_gid;
    short st_rdev;
    long st_size;
    long st_atime;
    long st_spare1;
    long st_mtime;
    long st_spare2;
    long st_ctime;
    long st_spare3;
    long st_blksize; /* 0x48 the size its calls like best, 0 if it does not matter */
    long st_blocks;
    long st_spare4[2];
} Stat;

#endif
