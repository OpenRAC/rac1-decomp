#include "common.h"
#include "core/sif/rpc.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "data/executable.h"

/*
 * core_text object 0x11CCE0-0x11D0D0. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's EE kernel library (libkernl), eeloadfile.o: _lf_bind,
 * _lf_version, _sceSifLoadModuleBuffer and sceSifLoadModuleBuffer. The
 * linker dead-stripped the rest of the member; func_0011D098 is the seven
 * one-word remnants it left. Built with Sony's 2.9-ee (Makefile.sn,
 * EE29_CORE), like the prebuilt libkernl.a.
 */

extern int sceSifBindRpc();

extern int sif_load_module_bind_status;
extern struct SifRpcClient lf_rpc_client;
extern char lf_rpc_buffer[];
extern char lf_iop_version[];

/* _lf_bind (libkernl.a eeloadfile.o): unless already bound (sif_load_module_bind_status
 * >= 0), bind the IOP loadfile RPC server (sceSifBindRpc, 0x80000006),
 * busy-waiting 0x100000 counts between tries until its server pointer
 * (+0x24) is set; a failed bind returns -1. Then mark it bound, call
 * function 0xFF (sif_call_rpc) for the 4-byte reply at lf_rpc_buffer
 * (-0x10001 if the call fails) and copy it to lf_iop_version.
 *
 * The success path has its own `return 0`: its $v0 = 0 is scheduled
 * ahead of the inlined memcpy, which moves the copy's registers up by
 * one as in retail. The already-bound test jumps to the shared one. */
int lf_bind(void) {
    int i;

    if (sif_load_module_bind_status >= 0)
        goto done;

    for (;;) {
        struct SifRpcClient *slot = &lf_rpc_client;

        if (sceSifBindRpc(slot, 0x80000006, 0) < 0)
            return -1;

        if (slot->server != 0) {
            sif_load_module_bind_status = 0;
            if (sif_call_rpc(slot, 0xFF, 0, 0, 0, lf_rpc_buffer, 4, 0, 0) < 0)
                return 0xFFFEFFFF;
            memcpy(lf_iop_version, lf_rpc_buffer, 4);
            return 0;
        }

        for (i = 0x100000; i != -1; i--)
            ;
    }

done:
    return 0;
}

extern int sif_load_module_version_reference;

/* Twin of fs_version_mismatch on a different slot/handle pair. */
int lf_version_mismatch(void) {
    char *buf = sif_lib_version_string;
    char *slot = lf_iop_version;
    int r = 0;

    if (libc_memcmp(slot, buf, 4) != 0 && libc_memcmp(slot, sif_load_module_version_reference, 4) != 0) {
        r = libc_memcmp(buf, sif_load_module_version_reference, 4) != 0;
    }
    return r;
}

/* The start of the load request in lf_rpc_buffer; the IOP's reply comes back in the same words. */
struct SifLoadCmd {
    int addr; /* the module in EE memory; reply: the module id */
    int arg_len; /* bytes of arguments, at +0x104; reply: the module's result */
};
#define SIFCMD ((struct SifLoadCmd *)lf_rpc_buffer)
/* _sceSifLoadModuleBuffer. Adapted from Lombyte's project (GPL-3.0) for PAL. */
int _sceSifLoadModuleBuffer(int addr, int arg_len, int args, void *out) {
    int *result = out;
    int var_2_18;
    int temp;

    var_2_18 = 0xFFFF0000;
    if (lf_bind() < 0) {
        return var_2_18;
    }
    if (lf_version_mismatch() != 0) {
        return 0xFFFEFFFC;
    }
    SIFCMD->addr = addr;
    if (args != 0) {
        if (arg_len >= 0xFD) {
            memcpy(lf_rpc_buffer + 0x104, (void *)args, 0xFC);
            SIFCMD->arg_len = 0xFC;
        } else {
            memcpy(lf_rpc_buffer + 0x104, (void *)args, arg_len);
            SIFCMD->arg_len = arg_len;
        }
    } else {
        SIFCMD->arg_len = 0;
    }
    if (sif_call_rpc(&lf_rpc_client, 6, 0, lf_rpc_buffer, 0x200, lf_rpc_buffer, 8, 0, 0) < 0) {
        return 0xFFFEFFFF;
    }
    temp = SIFCMD->addr;
    *result = SIFCMD->arg_len;
    return temp;
}

extern int _sceSifLoadModuleBuffer(int, int, int, void *);

/* Loads an IOP module that is in EE memory. */
int sif_load_iop_module_buffer(int addr, int arg_len, int args) {
    char buf[16];
    return _sceSifLoadModuleBuffer(addr, arg_len, args, buf);
}

LINKER_REMNANT("asm/remnants/core_text", func_0011D098);
