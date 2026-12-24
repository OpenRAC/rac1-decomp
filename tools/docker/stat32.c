/*
 * Loaded into every program of the build container (LD_PRELOAD in the Dockerfile).
 *
 * The toolchain's old Linux compilers ask for a file's data with the 32-bit __xstat and __fxstat. On folders of Windows
 * and macOS a file's number (inode) can need 64 bits. Then libc answers EOVERFLOW, "Value too large for defined data
 * type", and the compiler stops. These two ask the kernel for the 64-bit answer and cut the number. The compilers only
 * use it to tell files apart. Current programs do not call these two functions, so nothing changes for them.
 *
 * Built without libc, because one of the compilers brings its own old libc.
 */
#include <asm/stat.h>
#include <asm/unistd.h>

/* struct stat of glibc on i386, version 3 */
struct old_stat {
    unsigned long long dev;
    unsigned short pad1;
    unsigned int ino, mode, nlink, uid, gid;
    unsigned long long rdev;
    unsigned short pad2;
    int size, blksize, blocks;
    unsigned int atime, atime_ns, mtime, mtime_ns, ctime, ctime_ns, reserved[2];
};

extern int *__errno_location(void);

static int query(int call, long file, struct old_stat *out)
{
    struct stat64 s;
    int result;

    __asm__ volatile("int $0x80" : "=a"(result) : "0"(call), "b"(file), "c"(&s) : "memory");
    if (result < 0) {
        *__errno_location() = -result;
        return -1;
    }
    *out = (struct old_stat){
        .dev = s.st_dev, .ino = (unsigned int)(s.st_ino ^ (s.st_ino >> 32)), .mode = s.st_mode, .nlink = s.st_nlink,
        .uid = s.st_uid, .gid = s.st_gid, .rdev = s.st_rdev, .size = (int)s.st_size, .blksize = s.st_blksize,
        .blocks = (int)s.st_blocks, .atime = s.st_atime, .atime_ns = s.st_atime_nsec, .mtime = s.st_mtime,
        .mtime_ns = s.st_mtime_nsec, .ctime = s.st_ctime, .ctime_ns = s.st_ctime_nsec,
    };
    return 0;
}

int __xstat(int version, const char *path, struct old_stat *out)
{
    (void)version;
    return query(__NR_stat64, (long)path, out);
}

int __fxstat(int version, int fd, struct old_stat *out)
{
    (void)version;
    return query(__NR_fstat64, fd, out);
}
