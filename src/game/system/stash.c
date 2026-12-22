/*
 * The stash: a part of the memory of the IOP that the game uses as a store for packed data (parts of the HUD, maps,
 * animations), because the memory of the EE is full. It only ever grows: data goes to the next free place, and
 * there is no way to give a block back; init_stash starts it again for each level. The driver on the IOP side is
 * IOPSTASH.IRX.
 *
 * stash.cpp in the original source; text 0x233FF8-0x234380. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "core/kernel/kprintf.h"
#include "asm_functions/executable.h"

extern void sceSifInitRpc(int);

/* Starts the library with which the EE calls functions on the IOP. */
void initialize_sif_rpc(void) {
    sceSifInitRpc(0);
}

extern int sceSifBindRpc(void *client, int id, int mode);

/* What the driver can do. */
#define IOP_STASH_SERVER 17
#define STASH_BLOCKS 64

/* KEPT: names of their own; with stash_state here the code changes. */
extern StashInfo stash_state_alias __asm__("D_001DD530");
extern StashBlock stash_entries_alias[] __asm__("D_001DD568");

/* Finds the driver on the IOP (IOP_STASH_SERVER), asks it where its memory is and how large, and forgets all blocks. It
   tries until the driver answers; after an error in the call it hangs. `stash` is set inside the loop for the match. */
void init_stash(void) {
    StashInfo *stash;
    int reply[4];
    int i;

    for (;;) {
        if (sceSifBindRpc(&stash_state_alias.cd, IOP_STASH_SERVER, 1) < 0) {
            for (;;) {
            }
        }
        while (sce_sif_check_stat_rpc(&stash_state_alias.cd) != 0) {
        }
        stash = &stash_state_alias;
        if (stash->cd.server != 0) {
            break;
        }
        i = 0xFFFF;
        while (i--) {
        }
    }
    sif_call_rpc(&stash_state_alias.cd, IOP_STASH_INFO, 0, 0, 0, reply, 16, 0, 0);
    stash_state_alias.base = reply[0];
    stash_state_alias.size = reply[1];
    stash_state_alias.free = reply[0];
    stash_state_alias.block = 0;
    for (i = 0; i < STASH_BLOCKS; i++) {
        stash_entries_alias[i].ram = 0;
        stash_entries_alias[i].qwc = 0;
    }
}
__asm__(".section .text\n\tnop\n");

extern StashBlock stash_entries[];

/* The memory of the stash, and what is free; its blocks are in stash_entries. */
extern StashInfo stash_state;

/* Puts data into the stash and returns the number of its block: -1 when there is no room, -2 when all 64 blocks are
   taken. The block gets `reserve_qwc` units of 16 bytes, of which `qwc` are filled now. `comment` is a text that
   says what it is. The copy still runs when this returns. */
int Stash_SendData(int address, int qwc, int reserve_qwc, int comment) {
    StashInfo *h = &stash_state;
    int dma[4];
    int n;

    if (h->size - (h->free - h->base) < reserve_qwc * 16) {
        return -1;
    }
    if (h->block == STASH_BLOCKS) {
        return -2;
    }
    dma[0] = address;
    dma[1] = h->free;
    dma[2] = qwc * 16;
    dma[3] = 0;
    sce_sif_set_dma(dma, IOP_STASH_FETCH);
    n = h->block++;
    stash_entries[n].ram = h->free;
    stash_entries[n].qwc = reserve_qwc;
    stash_entries[n].comment = comment;
    h->free += reserve_qwc * 16;
    return n;
}

extern int stash_get_reserved_qwords(unsigned int);

extern char stash_rpc_client_address[];

/* Copies a block, or a part of it, back to `dest`. `offset` and `size` are in units of 16 bytes; size -1 is the
   whole block. Returns -3 when there is no such block and -1 when the part goes past its end. `mode` is that of
   sceSifCallRpc: 0 waits for the data, 1 does not. */
int stash_receive_data(void *dest, unsigned int slot, int offset, int size, int mode) {
    int src;
    int chunk;

    if (size == -1) {
        size = stash_get_reserved_qwords(slot);
    }
    if (slot >= STASH_BLOCKS) {
        return -3;
    }
    if (stash_entries[slot].qwc == 0) {
        return -3;
    }
    if (stash_entries[slot].qwc < offset + size) {
        return -1;
    }
    src = stash_entries[slot].ram + offset * 16;
    while (size != 0) {
        chunk = (size > 0xFFFF) ? 0xFFFF : size;
        sif_call_rpc(stash_rpc_client_address, IOP_STASH_FETCH, mode, &src, 16, dest, chunk * 16, 0, 0);
        size -= chunk;
        dest = (char *)dest + chunk * 16;
        src += chunk * 16;
    }
    return 0;
}

/* The size of a block in units of 16 bytes; -3 when there is no such block. */
int stash_get_reserved_qwords(unsigned int block) {
    if (block >= STASH_BLOCKS) {
        return -3;
    }
    return stash_entries[block].qwc;
}
