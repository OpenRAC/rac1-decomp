#include "versions/pal_v1.h"
/* Only in the US and PAL v1.00 versions. Runs when the command of mc_change_dir is done: copies the path that came back
   to DST, no more than 1023 characters. */
void mc_copy_new_dir(char *dst) {
    extern char mc_new_dir[];
    int n;

    if (dst != 0) {
        char *p = (char *)((unsigned int)mc_new_dir | 0x20000000);
        if ((unsigned int)libc_strlen(p) < 0x400) {
            n = libc_strlen(p);
        } else {
            n = 0x3FF;
        }
        memcpy(dst, (char *)((unsigned int)mc_new_dir | 0x20000000), n);
        dst[n] = 0;
    }
}
