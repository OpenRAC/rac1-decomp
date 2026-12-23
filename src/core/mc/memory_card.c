#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/mc/memory_card.h"
#include "core/mc/pad2.h"
#include "asm_functions/executable.h"
#include "core/kernel/kprintf.h"
#include "core/sif/rpc.h"
#include "structs/dma_regs.h"

/*
 * core_text object 0x1236F0-0x125218. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Three Sony libraries back to back, built with Sony's 2.9-ee (Makefile.sn,
 * EE29_CORE):
 * - libmc (sceMc...): files on the memory card, through MC_SERVER.
 *   A call only starts the work; sceMcSync gives the result later. All calls
 *   return 0 when started, -100 without a server, -200 while another call is
 *   running and -210 for an empty name. User: system/memcard.c.
 * - libdbc (sceDbc...): the layer under the pads, through DBC_SERVER
 *   and DBC_TRANSFER_SERVER. Users: libpad2, libvib and init_pads in
 *   audio/stream.c.
 * - libpad2 (scePad2...): the controllers. The IOP writes each pad's state to
 *   EE memory by itself; the library only looks for the newest copy. Users:
 *   init_pads (create) and system/pad.c (read, every frame).
 */

/* RPC servers on the IOP */
#define MC_SERVER 0x80000400
#define DBC_SERVER 0x80000900
#define DBC_TRANSFER_SERVER 0x8000091B

/* The calls of libdbc's server. */
#define DBC_RPC_CREATE_SOCKET 0x80000901
#define DBC_RPC_GET_DEP_NUMBER 0x80000903
#define DBC_RPC_SET_WORK_ADDR 0x80000904
#define DBC_RPC_RECEIVE_DATA 0x8000091A
#define DBC_RPC_GET_MOD_VERSION 0x80000963
#define DBC_BUFFER_SIZE 1024

extern void libc_memset(void *, int, int);

extern void scePrintf();

extern int mc_sema;

extern int sceSifInitRpc(int);
extern struct SifRpcClient mc_rpc_client;
extern int mc_rpc_request[];
extern char mc_rpc_result[];
extern int sceSifBindRpc(void *, int, int);
extern char mc_rpc_bind_error_message[];

extern char mcserv_old_release_message[];
extern char mcman_old_release_message[];

/* The calls of the memory card server on the IOP. */
enum McRpc {
    MC_RPC_GET_INFO = 1,
    MC_RPC_OPEN = 2,
    MC_RPC_CLOSE = 3,
    MC_RPC_SEEK = 4,
    MC_RPC_READ = 5,
    MC_RPC_WRITE = 6,
    MC_RPC_MKDIR = 11, /* only in mc_current_func: sceMcMkdir sends MC_RPC_OPEN */
    MC_RPC_CHDIR = 12, /* PAL v1.00 only */
    MC_RPC_GET_DIR = 13,
    MC_RPC_DELETE = 15,
    MC_RPC_FORMAT = 16,
    MC_RPC_UNFORMAT = 17,
    MC_RPC_INIT = 254
};

/* sceMcInit: makes the semaphore, waits for a command that is still running, and connects to the memory card server
   (MC_SERVER), trying again until it answers. A failed bind prints a message and hangs. Then asks for the versions of
   the two IOP modules (MC_RPC_INIT) and gives up the server when they are too old. */
int sce_mc_init(void) {
    int buf[8];
    int *rbuf;
    int i;
    int r;

    if (mc_sema < 0) {
        buf[5] = 0;
        buf[2] = 1;
        buf[1] = 1;
        mc_sema = create_semaphore(buf);
    }
    sce_mc_sync(0, 0, 0);
    wait_semaphore(mc_sema);
    sceSifInitRpc(0);
    for (;;) {
        if (sceSifBindRpc(&mc_rpc_client, MC_SERVER, 0) < 0) {
            scePrintf(mc_rpc_bind_error_message);
            for (;;)
                ;
        }
        if (mc_rpc_client.server != 0)
            break;
        for (i = 0x100000; i != 0; i--)
            ;
    }
    r = sif_call_rpc(&mc_rpc_client, MC_RPC_INIT, 0, (int)&mc_rpc_request[0], 0x30, (int)mc_rpc_result, 0xC, 0, 0);
    signal_semaphore(mc_sema);
    if (r < 0) {
        mc_rpc_client.server = 0;
        return r - 100;
    }
    rbuf = (int *)mc_rpc_result;
    if (rbuf[1] < 0x20A) {
        scePrintf(mcserv_old_release_message);
        mc_rpc_client.server = 0;
        return -0x78;
    }
    if (rbuf[2] < 0x20E) {
        scePrintf(mcman_old_release_message);
        mc_rpc_client.server = 0;
        return -0x79;
    }
    return *(int *)mc_rpc_result;
}

LINKER_REMNANT("asm/remnants/core_text", func_001238A8);

/* The request of the RPC calls that take a path (open, getdir, delete). */
struct McPathRequest {
    int port; /* 0x00 */
    int slot; /* 0x04 */
    int flags; /* 0x08: open mode, or getdir's flags */
    int max_entries; /* 0x0C: getdir */
    void *table; /* 0x10: getdir */
    char name[1024]; /* 0x14 */
};
extern struct McPathRequest mc_rpc_path_request;

extern int mc_current_func;

/* sceMcOpen: opens file FNAME of the card in PORT and SLOT; MODE is the open mode. The result is the file's number. */
int sce_mc_open(int port, int slot, int fname_, int mode) {
    struct SifRpcClient *cd = &mc_rpc_client;
    char *fname = (char *)fname_;
    struct McPathRequest *fp;
    int r;

    if (cd->server == 0) {
        return -100;
    }
    if (poll_semaphore(mc_sema) < 0) {
        return -200;
    }
    if (fname == 0 || *fname == 0) {
        signal_semaphore(mc_sema);
        return -210;
    }
    libc_strncpy(mc_rpc_path_request.name, fname, sizeof(mc_rpc_path_request.name) - 1);
    fp = &mc_rpc_path_request;
    fp->port = port;
    fp->name[1023] = 0;
    fp->flags = mode;
    fp->slot = slot;
    r = sif_call_rpc(cd, MC_RPC_OPEN, 1, (int)fp, sizeof(struct McPathRequest), (int)mc_rpc_result, 4, 0, 0);
    if (r == 0) {
        mc_current_func = MC_RPC_OPEN;
    } else {
        signal_semaphore(mc_sema);
    }
    return r;
}

extern int sce_mc_open(int, int, int, int);

/* sceMcMkdir: makes directory ARG2 on the card in port ARG0, slot ARG1. */
int sce_mc_mkdir(int port, int slot, int name) {
    int r = sce_mc_open(port, slot, name, 0x40);
    if (r == 0) {
        mc_current_func = MC_RPC_MKDIR;
    }
    return r;
}

/* sceMcClose: closes the open file FD. */
int sce_mc_close(int fd) {
    struct SifRpcClient *cd = &mc_rpc_client;
    int r;

    if (cd->server == 0) {
        return -100;
    }
    if (poll_semaphore(mc_sema) < 0) {
        return -200;
    }
    mc_rpc_request[0] = fd;
    r = sif_call_rpc(cd, MC_RPC_CLOSE, 1, (int)&mc_rpc_request[0], 0x30, (int)mc_rpc_result, 4, 0, 0);
    if (r == 0) {
        mc_current_func = MC_RPC_CLOSE;
    } else {
        signal_semaphore(mc_sema);
    }
    return r;
}

/* sceMcSeek: moves the place of the open file FD to OFFSET from ORIGIN (start, current place or end). */
int sce_mc_seek(int fd, int offset, int origin) {
    struct SifRpcClient *cd = &mc_rpc_client;
    int *buf;
    int r;

    if (cd->server == 0) {
        return -100;
    }
    if (poll_semaphore(mc_sema) < 0) {
        return -200;
    }
    buf = mc_rpc_request;
    buf[0] = fd;
    buf[4] = offset;
    buf[5] = origin;
    r = sif_call_rpc(cd, MC_RPC_SEEK, 1, (int)buf, 0x30, (int)mc_rpc_result, 4, 0, 0);
    if (r == 0) {
        mc_current_func = MC_RPC_SEEK;
    } else {
        signal_semaphore(mc_sema);
    }
    return r;
}

/*
 * mceIntrReadFixAlign: the end of sceMcRead. The IOP sent the pieces at the start and the end of the data that are not
 * 64-byte aligned inside RESULT: copies them to their places. Reads RESULT through its uncached address
 * (| UNCACHED_SEGMENT). The two guards around the loops are written out, as in retail.
 */
void mc_read_fix_align(void *result) {
    CdRecv *p = (CdRecv *)((unsigned int)result | UNCACHED_SEGMENT);
    unsigned char *src;
    char *d;
    int i;

    if (p->n0 != 0) {
        d = p->dst0;
        i = 0;
        if (i < p->n0) {
            src = (unsigned char *)p->buf0;
            do {
                *d++ = src[i];
                i++;
            } while (i < p->n0);
        }
    }
    if (p->n1 != 0) {
        d = p->dst1;
        i = 0;
        if (i < p->n1) {
            src = (unsigned char *)p->buf1;
            do {
                *d++ = src[i];
                i++;
            } while (i < p->n1);
        }
    }
}

extern char mc_rpc_end_data[];
extern int sceSifWriteBackDCache(void *, int);
extern void mc_read_fix_align(void *);

/* sceMcRead: reads NBYTE bytes of the open file FD into BUF; the parts not 64-byte aligned come back apart. */
int sce_mc_read(int fd, void *buf, int nbyte) {
    struct SifRpcClient *cd = &mc_rpc_client;
    int *p;
    char *next;
    int r;

    if (cd->server == 0) {
        return -100;
    }
    if (poll_semaphore(mc_sema) < 0) {
        return -200;
    }
    p = mc_rpc_request;
    next = mc_rpc_end_data;
    p[0] = fd;
    p[7] = (int)next;
    sceSifWriteBackDCache((void *)(p[6] = (int)buf), p[3] = nbyte);
    sceSifWriteBackDCache(next, 0xC0);
    r = sif_call_rpc(cd, MC_RPC_READ, 1, (int)p, 0x30, (int)mc_rpc_result, 4, (int)mc_read_fix_align, (int)next);
    if (r == 0) {
        mc_current_func = MC_RPC_READ;
    } else {
        signal_semaphore(mc_sema);
    }
    return r;
}

struct McWriteReq {
    int file_descriptor;
    int port;
    int slot;
    int size;
    int offset;
    unsigned int origin; /* a write: how many bytes are in data */
    int buffer;
    int reserved_1c;
    unsigned char data[16];
};
/* KEPT: as another type here. */
extern struct McWriteReq mc_rpc_request_r __asm__("D_00159B80");

/* sceMcWrite: copies the unaligned lead of the buffer into the request, sends RPC 6. Adapted from Lombyte's project
   (GPL-3.0) for PAL: src/sdk/storage/memory_card/sce_mc_write.c, sceMcWrite. */
int sce_mc_write_buffer(int fd, unsigned char *buffer, int size) {
    int rpc_result;
    unsigned int i;
    int root_off;
    int base;

    if (mc_rpc_client.server == 0) {
        return -0x64;
    }
    if (poll_semaphore(mc_sema) < 0) {
        return -0xC8;
    }
    mc_rpc_request_r.file_descriptor = fd;
    if (size < 0x11) {
        mc_rpc_request_r.origin = size;
        mc_rpc_request_r.size = 0;
        mc_rpc_request_r.buffer = 0;
    } else {
        base = (int)buffer - 0x10;
        root_off = ((int)(buffer - 1) & 0xFFFFFFF0) - base;
        mc_rpc_request_r.size = size - root_off;
        mc_rpc_request_r.origin = root_off;
        mc_rpc_request_r.buffer = (int)(buffer + root_off);
    }
    for (i = 0; i < mc_rpc_request_r.origin; i++) {
        mc_rpc_request_r.data[i] = buffer[i];
    }
    flush_cache(0);
    rpc_result =
        sif_call_rpc(&mc_rpc_client, MC_RPC_WRITE, 1, (int)&mc_rpc_request_r, 0x30, (int)mc_rpc_result, 4, 0, 0);
    if (rpc_result == 0) {
        mc_current_func = MC_RPC_WRITE;
    } else {
        signal_semaphore(mc_sema);
    }
    return rpc_result;
}

ASM_FUNC("asm/handwritten/core_text", func_00123EC0);

/* mcDelayThread: lets this thread sleep for TIME H-blanks: an alarm wakes it again. */
void mc_delay_thread(int time) {
    set_alarm((unsigned short)time, mc_hear_alarm, get_thread_id());
    sleep_thread();
}

extern void mc_delay_thread(int);

/* sceMcSync: is the memory card command done? MODE 0 waits for it, 1 only asks. Returns -1 without a command, 0 while
   it runs and 1 when done; CMD gets its number (enum McRpc) and RESULT its result. */
int sce_mc_sync(int mode, int *cmd, int *result) {
    int r;

    if (mc_current_func == 0) {
        return -1;
    }
    r = sce_sif_check_stat_rpc(&mc_rpc_client);
    if (mode == 0 && r != 0) {
        while (sce_sif_check_stat_rpc(&mc_rpc_client) != 0) {
            mc_delay_thread(0x3C);
        }
        r = 0;
    }
    r = (r == 0);
    if (cmd != 0) {
        *cmd = mc_current_func;
    }
    if (r != 0) {
        mc_current_func = 0;
        if (result != 0) {
            *result = *(int *)mc_rpc_result;
        }
        signal_semaphore(mc_sema);
    }
    return r;
}

extern int *mc_get_info_type_out;
extern int *mc_get_info_free_out;
extern int *mc_get_info_format_out;

/* What the IOP sends back for sceMcGetInfo. */
typedef struct {
    int type; /* 0x00 */
    int free; /* 0x04: free clusters */
    u8 pad_08[136];
    int format; /* 0x90 */
} McInfoResult;

/* End of sceMcGetInfo: copies the type, free space and format state the IOP sent to the caller's outputs. */
void mc_get_info_end(int result) {
    McInfoResult *p = (McInfoResult *)(result | UNCACHED_SEGMENT);
    if (mc_get_info_type_out != 0)
        *mc_get_info_type_out = p->type;
    if (mc_get_info_free_out != 0)
        *mc_get_info_free_out = p->free;
    if (mc_get_info_format_out != 0)
        *mc_get_info_format_out = p->format;
}

/* sceMcGetInfo: asks for the card's type, its free space and whether it is formatted, each only when its pointer is
   given. mc_get_info_end stores the answers. */
int sce_mc_get_info(int port, int slot, int *type, int *free, int *format) {
    int r;

    {
        struct SifRpcClient *cd = &mc_rpc_client;
        if (cd->server == 0) {
            return -100;
        }
    }
    if (poll_semaphore(mc_sema) < 0) {
        return -200;
    }
    mc_rpc_request[1] = port;
    mc_rpc_request[2] = slot;
    mc_rpc_request[7] = (int)mc_rpc_end_data;
    if (type != 0) {
        mc_rpc_request[5] = 1;
    } else {
        mc_rpc_request[5] = 0;
    }
    if (free != 0) {
        mc_rpc_request[4] = 1;
    } else {
        mc_rpc_request[4] = 0;
    }
    if (format != 0) {
        mc_rpc_request[3] = 1;
    } else {
        mc_rpc_request[3] = 0;
    }
    mc_get_info_type_out = type;
    mc_get_info_free_out = free;
    mc_get_info_format_out = format;
    sceSifWriteBackDCache(mc_rpc_end_data, 0xC0);
    r = sif_call_rpc(&mc_rpc_client, MC_RPC_GET_INFO, 1, (int)mc_rpc_request, 0x30, (int)mc_rpc_result, 4,
                     (int)mc_get_info_end, (int)mc_rpc_end_data);
    if (r == 0) {
        mc_current_func = MC_RPC_GET_INFO;
    } else {
        signal_semaphore(mc_sema);
    }
    return r;
}

LINKER_REMNANT("asm/remnants/core_text", func_001241E8);

/* sceMcGetDir: lists the files that fit NAME into TABLE, at most COUNT; the result is their number. The cache for the
   table is written back first, since the IOP fills it. */
int sce_mc_get_dir(int port, int slot, char *name, int mode, int count, void *table) {
    struct SifRpcClient *cd = &mc_rpc_client;
    struct McPathRequest *fp;
    int r;

    if (cd->server == 0) {
        return -100;
    }
    if (poll_semaphore(mc_sema) < 0) {
        return -200;
    }
    if (name == 0 || *name == 0) {
        signal_semaphore(mc_sema);
        return -210;
    }
    fp = &mc_rpc_path_request;
    fp->port = port;
    fp->slot = slot;
    fp->flags = mode;
    fp->max_entries = count;
    fp->table = table;
    libc_strncpy(fp->name, name, sizeof(fp->name) - 1);
    fp->name[1023] = 0;
    if (count >= 0) {
        sceSifWriteBackDCache(table, count << 6);
    }
    r = sif_call_rpc(cd, MC_RPC_GET_DIR, 1, (int)fp, sizeof(struct McPathRequest), (int)mc_rpc_result, 4, 0, 0);
    if (r == 0) {
        mc_current_func = MC_RPC_GET_DIR;
    } else {
        signal_semaphore(mc_sema);
    }
    return r;
}

LINKER_REMNANT("asm/remnants/core_text", func_00124338);

/* sceMcFormat: formats the card in PORT and SLOT. */
int sce_mc_format(int port, int slot) {
    struct SifRpcClient *cd = &mc_rpc_client;
    int *buf;
    int r;

    if (cd->server == 0) {
        return -100;
    }
    if (poll_semaphore(mc_sema) < 0) {
        return -200;
    }
    buf = mc_rpc_request;
    buf[1] = port;
    buf[2] = slot;
    r = sif_call_rpc(cd, MC_RPC_FORMAT, 1, (int)buf, 0x30, (int)mc_rpc_result, 4, 0, 0);
    if (r == 0) {
        mc_current_func = MC_RPC_FORMAT;
    } else {
        signal_semaphore(mc_sema);
    }
    return r;
}

/* sceMcDelete: deletes file FNAME, or a directory when it is empty. */
int sce_mc_delete(int port, int slot, char *fname) {
    struct SifRpcClient *cd = &mc_rpc_client;
    struct McPathRequest *fp;
    int r;

    if (cd->server == 0) {
        return -100;
    }
    if (poll_semaphore(mc_sema) < 0) {
        return -200;
    }
    if (fname == 0 || *fname == 0) {
        signal_semaphore(mc_sema);
        return -210;
    }
    libc_strncpy(mc_rpc_path_request.name, fname, sizeof(mc_rpc_path_request.name) - 1);
    fp = &mc_rpc_path_request;
    fp->port = port;
    fp->slot = slot;
    fp->name[1023] = 0;
    fp->flags = 0;
    r = sif_call_rpc(cd, MC_RPC_DELETE, 1, (int)fp, sizeof(struct McPathRequest), (int)mc_rpc_result, 4, 0, 0);
    if (r == 0) {
        mc_current_func = MC_RPC_DELETE;
    } else {
        signal_semaphore(mc_sema);
    }
    return r;
}

/* sceMcUnformat: takes the format of the card in PORT and SLOT away. */
int sce_mc_unformat(int port, int slot) {
    struct SifRpcClient *cd = &mc_rpc_client;
    int *buf;
    int r;

    if (cd->server == 0) {
        return -100;
    }
    if (poll_semaphore(mc_sema) < 0) {
        return -200;
    }
    buf = mc_rpc_request;
    buf[1] = port;
    buf[2] = slot;
    r = sif_call_rpc(cd, MC_RPC_UNFORMAT, 1, (int)buf, 0x30, (int)mc_rpc_result, 4, 0, 0);
    if (r == 0) {
        mc_current_func = MC_RPC_UNFORMAT;
    } else {
        signal_semaphore(mc_sema);
    }
    return r;
}

extern struct SifRpcClient dbc_rpc_client;
extern int RpcReceiveData;

/* sceDbcGetModVersion: the version of the DBC module on the IOP. */
int sce_dbc_get_mod_version(void) {
    sif_call_rpc(&dbc_rpc_client, DBC_RPC_GET_MOD_VERSION, 0, (int)&RpcReceiveData, DBC_BUFFER_SIZE,
                 (int)&RpcReceiveData, DBC_BUFFER_SIZE, 0, 0);
    return RpcReceiveData;
}

extern struct SifRpcClient dbc_transfer_rpc_client;
extern char dbc_rpc_bind_failure_message[];
extern char dbc_module_version_mismatch_message[];
extern char str_dbc_version_pair_fmt[];
extern char str_dbc_sif_dma_addr_fmt[];
extern int dbc_port_link_states[];
extern char dbc_work_area[];
extern void libc_exit(int) __attribute__((noreturn)); /* exit */
extern void debug_print_stub(void *, ...);
extern int sceDbcSetWorkAddr(int);

/* sceDbcInit: connects to the two IOP servers of DBC (a failed bind ends the program), checks that the module's version
   is 2.x, clears the table of link states and tells the IOP where to write them (dbc_work_area). Returns 1, or 0 for
   another version. */
int sce_dbc_init(void) {
    int i;
    int v;

    sceSifInitRpc(0);
    for (;;) {
        if (sceSifBindRpc(&dbc_rpc_client, DBC_SERVER, 0) < 0) {
            debug_print_stub(dbc_rpc_bind_failure_message);
            libc_exit(-1);
        }
        if (dbc_rpc_client.server != 0) {
            break;
        }
        i = 0x10000;
        while (i--) {
        }
    }
    for (;;) {
        if (sceSifBindRpc(&dbc_transfer_rpc_client, DBC_TRANSFER_SERVER, 0) < 0) {
            debug_print_stub(dbc_rpc_bind_failure_message);
            libc_exit(-1);
        }
        if (dbc_transfer_rpc_client.server != 0) {
            break;
        }
        i = 0x10000;
        while (i--) {
        }
    }
    v = sce_dbc_get_mod_version();
    if (v >> 8 != 2) {
        scePrintf(dbc_module_version_mismatch_message);
        scePrintf(str_dbc_version_pair_fmt, 2, 0, v >> 8, v & 0xFF);
        return 0;
    }
    for (i = 15; i >= 0; i--) {
        dbc_port_link_states[i] = 0;
    }
    debug_print_stub(str_dbc_sif_dma_addr_fmt, dbc_work_area);
    sceDbcSetWorkAddr((int)dbc_work_area);
    return 1;
}

extern char dbc_set_work_address_rpc_error_message[];

/* sceDbcSetWorkAddr: gives the IOP the address where it has to write the link states. The request word is written
   through BUF, which the call then uses as well, as in retail. */
int sceDbcSetWorkAddr(int address) {
    int *buf = &RpcReceiveData;

    buf[1] = address;
    if (sif_call_rpc(&dbc_rpc_client, DBC_RPC_SET_WORK_ADDR, 0, (int)buf, DBC_BUFFER_SIZE, (int)buf, DBC_BUFFER_SIZE, 0,
                     0) >= 0) {
        return RpcReceiveData;
    } else {
        debug_print_stub(dbc_set_work_address_rpc_error_message);
        return 0;
    }
}

extern char socket_create_rpc_error_message[];

/* sceDbcCreateSocket: asks the IOP for a socket: the data link to one controller. SOCKET describes it: five
   words and a name of 16 characters. DATA_A and DATA_B are the EE addresses of the two copies of the controller's data
   (see sce_pad2_create_socket). Returns the socket's number, 0 when the call fails. The words are
   copied as pointers, as in retail. */
int sceDbcCreateSocket(void *socket, int data_a, int data_b) {
    int *buf = &RpcReceiveData;
    char *namesrc = (char *)socket + 0x14;
    char *namedst = (char *)buf + 0x14;
    int i;

    buf[10] = data_a;
    buf[11] = data_b;
    ((void **)buf)[0] = ((void **)socket)[0];
    ((void **)buf)[1] = ((void **)socket)[1];
    ((void **)buf)[2] = ((void **)socket)[2];
    ((void **)buf)[3] = ((void **)socket)[3];
    ((void **)buf)[4] = ((void **)socket)[4];
    for (i = 0; i < 0x10; i++) {
        namedst[i] = namesrc[i];
    }
    if (sif_call_rpc(&dbc_rpc_client, DBC_RPC_CREATE_SOCKET, 0, (int)&RpcReceiveData, DBC_BUFFER_SIZE,
                     (int)&RpcReceiveData, DBC_BUFFER_SIZE, 0, 0) < 0) {
        debug_print_stub(socket_create_rpc_error_message);
        return 0;
    }
    return buf[9];
}

/* EIntr returns the old interrupt state here; the file declares it void elsewhere. */
extern int enable_interrupts_i(void) __asm__("func_0011D9A8");

extern char dbc_get_dep_number_rpc_error_message[];

/*
 * sceDbcGetDepNumber: the number of the device at SOCKET. Copies the link states that the IOP wrote, with interrupts
 * off; -12 when it is not linked. Otherwise asks the IOP; 0 when the call fails.
 */
int sceDbcGetDepNumber(int socket) {
    int *buf;

    sync_dcache_range(dbc_work_area, dbc_work_area + 0x80);
    disable_interrupts();
    memcpy(dbc_port_link_states, dbc_work_area, 0x40);
    enable_interrupts_i();
    if (dbc_port_link_states[socket] != 1) {
        return -0xC;
    }
    buf = &RpcReceiveData;
    buf[0] = socket;
    if (sif_call_rpc(&dbc_rpc_client, DBC_RPC_GET_DEP_NUMBER, 0, (int)&RpcReceiveData, DBC_BUFFER_SIZE,
                     (int)&RpcReceiveData, DBC_BUFFER_SIZE, 0, 0) < 0) {
        debug_print_stub(dbc_get_dep_number_rpc_error_message);
        return 0;
    }
    return buf[1];
}

LINKER_REMNANT("asm/remnants/core_text", func_00124A68);

extern char dbc_receive_rpc_error_message[];

/* sceDbcReceiveData: sends COMMAND to the controller of SOCKET and copies its answer to DATA, with the length in SIZE.
   Returns the controller's result word, 0 when the call fails. R is set in both arms, as in retail. */
int sceDbcReceiveData(int socket, int command, int *size, char *data) {
    int *buf = &RpcReceiveData;
    unsigned char *src;
    int i;
    int r;

    buf[0] = socket;
    buf[1] = command;
    buf[2] = *size;
    if (sif_call_rpc(&dbc_rpc_client, DBC_RPC_RECEIVE_DATA, 0, (int)buf, DBC_BUFFER_SIZE, (int)buf, DBC_BUFFER_SIZE, 0,
                     0) < 0) {
        debug_print_stub(dbc_receive_rpc_error_message);
        return 0;
    }
    r = buf[0x23];
    if (r >= 0) {
        *size = buf[2];
        i = 0;
        if (i < buf[2]) {
            src = (unsigned char *)buf + 0xC;
            do {
                data[i] = src[i];
                i++;
            } while (i < buf[2]);
            r = buf[0x23];
        } else {
            r = buf[0x23];
        }
    }
    return r;
}

/* The library's debug print, compiled out to an empty varargs function. */
void debug_print_stub(void *fmt, ...) {
}

extern int pad2_initialized;

extern Pad2Socket pad2_sockets[];

/* scePad2Init: marks every pad socket as free. */
int sce_pad2_init(void) {
    Pad2Socket *socket;
    int end;

    pad2_initialized = 1;
    socket = pad2_sockets;
    end = (int)socket + PAD2_SOCKETS * sizeof(Pad2Socket);
    do {
        socket->is_used = 0;
        socket->is_linked = 0;
        socket->device = 0;
        socket++;
    } while ((int)socket < end);
    return 1;
}

extern int sceDbcCreateSocket(void *, int, int);

/* What sceDbcCreateSocket takes. unk_0C and unk_10 are always 0 here (assumed not used). */
typedef struct {
    int type; /* 0x00 PAD_SOCKET_TYPE; bit 0 is always set here */
    int unk_04; /* 0x04 always 1 here */
    int port; /* 0x08 */
    int unk_0C; /* 0x0C always 0 here, as the next one (assumed not used) */
    int unk_10; /* 0x10 always 0 here */
    char name[16]; /* 0x14 */
} Pad2SockParam;

/* scePad2CreateSocket: opens a socket for the controller that PARAM describes (port 0 when there is no PARAM). BUF gets
   the controller's state from the IOP: two copies of 128 bytes. Returns the socket's number. */
int sce_pad2_create_socket(void *param, char *buf) {
    Pad2SockParam desc;
    int r;
    int i;
    Pad2Data *data;

    if (((int)buf & 0x3F) != 0) {
        return -1;
    }
    if (param != 0) {
        int *src = (int *)param;
        desc.type = src[0];
        desc.port = src[1];
        desc.unk_0C = src[2];
        desc.unk_10 = src[3];
        memcpy(desc.name, (char *)param + 0x10, 16);
    } else {
        desc.type = 0;
        desc.port = 0;
        desc.unk_0C = 0;
        desc.unk_10 = 0;
        desc.name[0] = 0;
    }
    desc.type |= 1;
    desc.unk_04 = 1;
    r = sceDbcCreateSocket(&desc, (int)buf, (int)buf + sizeof(Pad2Data));
    if (r < 0) {
        return r;
    }
    pad2_sockets[r].is_used = 1;
    pad2_sockets[r].data = (Pad2Data *)buf;
    data = (Pad2Data *)buf;
    for (i = 1; i >= 0; i--) {
        data->state = 0;
        data->count = 0;
        data->unk_01 = 0;
        data->unk_03 = 0;
        data->length = 0;
        data->is_linked = 0;
        libc_memset(data->buttons, 0xFF, sizeof(data->buttons));
        data++;
    }
    return r;
}

LINKER_REMNANT("asm/remnants/core_text", func_00124D10);

extern char pad2_sockets_button_slots[]; /* pad2_sockets[0].buttons */
extern Pad2Data *sce_pad2_get_side(int);
extern int sce_pad2_link_driver(int);
extern int sce_pad2_set_button_order(unsigned char *, int *);
extern void *libc_memcpy(void *, void *, int);

/* scePad2Read: copies the controller's newest data to DST (buttons, sticks, pressures) as it is, and works out
   from the mask behind it where each button is. Returns its length, or -1 when the controller is not linked. */
int scePad2Read(int id, void *dst) {
    Pad2Data *data;

    if (pad2_sockets[id].is_used == 0) {
        return -1;
    }
    if (pad2_sockets[id].is_linked == 0) {
        if (sce_pad2_link_driver(id) < 0) {
            return -1;
        }
    }
    data = sce_pad2_get_side(id);
    if (data->length != 0) {
        unsigned char *src = data->buttons;

        if (src != 0) {
            libc_memcpy(dst, src, data->length);
            sce_pad2_set_button_order(data->buttons + data->length,
                                      (int *)(pad2_sockets_button_slots + id * sizeof(Pad2Socket)));
        }
    }
    if (data->is_linked == 0) {
        return -1;
    }
    return data->length;
}

/* A command word for sceDbcReceiveData, built from bitfields. */
typedef union {
    struct {
        unsigned long f0 : 14;
        unsigned long f1 : 2;
        unsigned long f2 : 8;
        unsigned long f3 : 8;
    } b;
    int i;
} McCmd;

/* scePad2GetButtonProfile: which buttons the controller has, as a mask of 40 bits in PROFILE. Links the controller when
   that has not happened, and works out from the mask where each button is in the data that scePad2Read gets. */
int sce_pad2_get_button_profile(int socket, void *profile) {
    McCmd cmd;
    int result;
    int r;

    if (pad2_sockets[socket].is_linked == 0) {
        if (sce_pad2_link_driver(socket) < 0) {
            return -1;
        }
    }
    cmd.b.f0 = 2;
    cmd.b.f1 = 3;
    cmd.b.f2 = 2;
    cmd.b.f3 = 1;
    r = sceDbcReceiveData(socket, cmd.i, &result, profile);
    if (r < 0) {
        return r;
    }
    sce_pad2_set_button_order(profile, (int *)pad2_sockets[socket].buttons);
    return result;
}

extern int sce_pad2_check_dma(int);

/* The state byte that scePad2GetState returns, and the length word for sceDbcReceiveData. */
typedef struct {
    unsigned char state;
    char pad[3];
    int result;
} Pad2Buf;

/* scePad2GetState: the state of the controller of SOCKET, 0 when it is not linked. Takes it from the newest data of the
   IOP when something has arrived since the last call, and asks the controller otherwise. */
int sce_pad2_get_state(int socket) {
    Pad2Buf buf;
    Pad2Data *side;
    McCmd cmd;

    if (pad2_sockets[socket].is_linked == 0) {
        if (sce_pad2_link_driver(socket) < 0) {
            return 0;
        }
    }
    if (sce_pad2_check_dma(socket) != 0) {
        side = sce_pad2_get_side(socket);
        if (side->is_linked != 0) {
            buf.state = side->state;
        } else if (sce_pad2_link_driver(socket) >= 0) {
            buf.state = side->state;
        } else {
            pad2_sockets[socket].is_linked = 0;
            return 0;
        }
        return buf.state;
    }
    cmd.b.f0 = 0xC;
    cmd.b.f1 = 2;
    cmd.b.f2 = 1;
    cmd.b.f3 = 1;
    if (sceDbcReceiveData(socket, cmd.i, &buf.result, (char *)&buf) < 0) {
        return 0;
    }
    return buf.state;
}

extern int sceDbcGetDepNumber(int);

/* scePad2LinkDriver: links SOCKET to its controller and keeps the device number. Negative when there is none. */
int sce_pad2_link_driver(int socket) {
    int t = sceDbcGetDepNumber(socket);
    if (t < 0) {
        return t;
    }
    pad2_sockets[socket].device = t;
    pad2_sockets[socket].is_linked = 1;
    return t;
}

/* scePad2GetSide: the newest of the two copies of the controller's data. The IOP writes them in turn and counts up; the
   copy with the higher count is returned. */
Pad2Data *sce_pad2_get_side(int socket) {
    Pad2Data *data = pad2_sockets[socket].data;
    Pad2Data *copy[2];

    copy[0] = data;
    copy[1] = data + 1;
    sync_dcache_range((char *)data, (char *)(data + 2));
    return copy[copy[0]->count < copy[1]->count];
}

extern int pad2_last_dma_counters[];

/* scePad2CheckDma: has the IOP written new data for SOCKET since the last call? Compares the counts of both copies with
   the ones it kept. BUG: there is one pair for all sockets, so with two of them each would hide the other's news; the
   game opens only one. 0 when nothing was ever written. */
int sce_pad2_check_dma(int socket) {
    Pad2Data *data = pad2_sockets[socket].data;
    Pad2Data *copy[2];

    copy[0] = data;
    copy[1] = data + 1;
    if (data->count == 0 || (pad2_last_dma_counters[0] == data->count && pad2_last_dma_counters[1] == copy[1]->count)) {
        return 0;
    }
    pad2_last_dma_counters[0] = copy[0]->count;
    pad2_last_dma_counters[1] = copy[1]->count;
    return 1;
}

/* Works out the place of each of 40 buttons in the controller's data from the mask of those that it has: {present,
   number of bits, byte, bit}. Bits 16-31 and 35-38 are values of a whole byte, the others are single bits. */
int sce_pad2_set_button_order(unsigned char *src, int *out) {
    int bit;
    int a;
    int i;
    int b;

    bit = 0;
    a = 0;
    b = 0;
    for (i = 0; i < PAD2_BUTTONS; i++) {
        if (((*src >> bit) & 1) != 0) {
            out[0] = 1;
            out[2] = a;
            out[3] = b;
            if ((i >= 0x10 && i < 0x20) || (i >= 0x23 && i < 0x27)) {
                out[1] = 8;
                a++;
            } else {
                b++;
                out[1] = 1;
                if ((b & 7) == 0) {
                    a++;
                    b = 0;
                }
            }
        } else {
            out[0] = 0;
            out[2] = 0;
            out[3] = 0;
        }
        bit++;
        if ((bit & 7) == 0) {
            src++;
            bit = 0;
        }
        out += 4;
    }
    return 1;
}

LINKER_REMNANT("asm/remnants/core_text", func_00125210);
