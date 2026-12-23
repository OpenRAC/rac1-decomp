#include "versions/pal_v1.h"
/* sceMcChdir, only in the US and PAL v1.00 versions: goes to directory DIR on the card in PORT and SLOT. CUR gets the
   path of the directory (mc_copy_new_dir). */
int mc_change_dir(int port, int slot, char *dir, char *cur) {
    extern char mc_new_dir[];
    extern void mc_copy_new_dir(char *);
    struct SifRpcClient *cd = &mc_rpc_client;
    struct McPathRequest *fp;
    int r;

    if (cd->server == 0) {
        return -100;
    }
    if (poll_semaphore(mc_sema) < 0) {
        return -200;
    }
    if (dir == 0 || *dir == 0) {
        signal_semaphore(mc_sema);
        return -210;
    }
    fp = &mc_rpc_path_request;
    fp->port = port;
    fp->table = mc_new_dir;
    fp->slot = slot;
    libc_strncpy(fp->name, dir, sizeof(fp->name) - 1);
    fp->name[1023] = 0;
    sceSifWriteBackDCache(mc_new_dir, 0x400);
    r = sif_call_rpc(cd, MC_RPC_CHDIR, 1, fp, sizeof(struct McPathRequest), mc_rpc_result, 4, mc_copy_new_dir, cur);
    if (r == 0) {
        mc_current_func = MC_RPC_CHDIR;
    } else {
        signal_semaphore(mc_sema);
    }
    return r;
}
