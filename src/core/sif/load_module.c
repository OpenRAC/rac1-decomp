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
 *
 * Offers: starting an IOP module that is already in IOP memory. LoadIRXModule
 * (src/game/system/init.c) sends each module there and starts it with this.
 */

extern int sceSifBindRpc();

extern int sif_load_module_bind_status;
extern struct SifRpcClient lf_rpc_client;
extern char lf_rpc_buffer[];
extern char lf_iop_version[];

/* _lf_bind (eeloadfile.o): connects once to the IOP's module loader (LOAD_FILE_SERVER), trying again until the
 * server answers, and asks for its version (function 0xFF), which goes in lf_iop_version. -1 when the bind fails,
 * -0x10001 when the call fails.
 *
 * The success path has its own `return 0`, as in retail; the already-bound test jumps to the shared one. */
int lf_bind(void) {
    int i;

    if (sif_load_module_bind_status >= 0)
        goto done;

    for (;;) {
        struct SifRpcClient *slot = &lf_rpc_client;

        if (sceSifBindRpc(slot, LOAD_FILE_SERVER, 0) < 0)
            return -1;

        if (slot->server != 0) {
            sif_load_module_bind_status = 0;
            if (sif_call_rpc(slot, 0xFF, 0, 0, 0, (int)lf_rpc_buffer, 4, 0, 0) < 0)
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

/* _lf_version: 1 when the IOP's module loader is of another version than this library, as fs_version_mismatch does for
   the file server. */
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
    int addr; /* the module in IOP memory; reply: the module id */
    int arg_len; /* bytes of arguments, at +0x104; reply: the module's result */
};
#define SIFCMD ((struct SifLoadCmd *)lf_rpc_buffer)
/* _sceSifLoadModuleBuffer: starts a module that is already in the memory of the IOP, with up to 252 bytes of
   arguments. Returns its id, or less than 0; *out gets what the module returned.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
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
    if (sif_call_rpc(&lf_rpc_client, 6, 0, (int)lf_rpc_buffer, 0x200, (int)lf_rpc_buffer, 8, 0, 0) < 0) {
        return 0xFFFEFFFF;
    }
    temp = SIFCMD->addr;
    *result = SIFCMD->arg_len;
    return temp;
}

extern int _sceSifLoadModuleBuffer(int, int, int, void *);

/* sceSifLoadModuleBuffer: starts the IOP module at ADDR in IOP memory with ARG_LEN bytes of arguments. */
int sif_load_iop_module_buffer(int addr, int arg_len, int args) {
    char buf[16];
    return _sceSifLoadModuleBuffer(addr, arg_len, args, buf);
}

LINKER_REMNANT("asm/remnants/core_text", func_0011D098);
