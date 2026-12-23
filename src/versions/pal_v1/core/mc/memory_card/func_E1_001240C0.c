/* Only in the US and PAL v1.00 versions, with the code of src/core/mc/memory_card.c. */
int func_E1_001240C0(int port, int slot, char *dir, char *cur) {
    extern char D_E1_00159FC0[];
    extern void func_E1_00124038(char *);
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
    fp->table = D_E1_00159FC0;
    fp->slot = slot;
    libc_strncpy(fp->name, dir, sizeof(fp->name) - 1);
    fp->name[1023] = 0;
    sceSifWriteBackDCache(D_E1_00159FC0, 0x400);
    r = sif_call_rpc(cd, MC_RPC_CHDIR, 1, fp, sizeof(struct McPathRequest), mc_rpc_result, 4, func_E1_00124038, cur);
    if (r == 0) {
        mc_current_func = MC_RPC_CHDIR;
    } else {
        signal_semaphore(mc_sema);
    }
    return r;
}
