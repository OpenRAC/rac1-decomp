#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/cdvd/callbacks.h"
#include "core/cdvd/commands.h"
#include "core/kernel/kprintf.h"
#include "core/sif/rpc.h"
#include "data/executable.h"
#include "asm_functions/executable.h"
#include "core/kernel/semaphore.h"

/*
 * core_text object 0x1208E8-0x121750. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's libcdvd, cdvd000.o (the RPC core: sceCdDelayThread,
 * sceCdCallback, the N/S command pre-checks, sceCdSync/SyncS, sceCdInit,
 * sceCdDiskReady, sceCdMmode ...). Built with Sony's 2.9-ee (Makefile.sn,
 * EE29_CORE), like the prebuilt libcdvd.a it matches. The module sees
 * most of its globals as volatile (cd_ncmd_callback).
 *
 * The drive has two kinds of commands. N commands move the disc (read, seek;
 * RPC server CDVD_SERVER_N_COMMANDS) and end with a callback; S commands are short
 * questions (error, clock, break; CDVD_SERVER_S_COMMANDS). Each kind has its own
 * semaphore, so one of each can run at a time.
 *
 * Users in the game: InitOnce (init, disc ready, media), and everything that
 * waits for a read: space.c, the movie player, the cutscenes, 989snd.
 */

extern void sceSifAddCmdHandler(int, int, int);

ASM_FUNC("asm/handwritten/core_text", func_001208E8);

/* sceCdDelayThread: lets this thread sleep for TIME alarm ticks (H-blanks). The alarm's handler signals a semaphore
   made for the purpose. The handler's address is written as its base plus one instruction, as in retail. */
void sceCdDelayThread(unsigned short time) {
    int buf[8];
    int h;
    buf[2] = 0;
    buf[1] = 1;
    buf[5] = 0;
    h = create_semaphore(buf);
    set_alarm(time, (char *)cd_delay_alarm_handler_base + 4, h);
    wait_semaphore(h);
    delete_semaphore(h);
}

extern int sce_cd_sync(int);

extern void *cd_user_callback;

/* sceCdCallback: sets the callback for the end of a command and returns the old one; 0 while a command is still
   running. */
void *sce_cd_callback(void *func) {
    void *old;
    int r;
    if (sce_cd_sync(1) != 0) {
        return 0;
    }
    r = disable_interrupts();
    old = cd_user_callback;
    cd_user_callback = func;
    if (r != 0) {
        enable_interrupts();
    }
    return old;
}

/*
 * The globals below are read and written as `volatile`, through
 * `__asm__` aliases (the file's plain `extern int` declarations
 * stay as they are): the handler runs in an interrupt.
 */
extern volatile int cd_callback_num_v __asm__("D_00131414");
extern volatile int native_cd_last_command_state;
extern volatile int cd_callback_thread_id_v __asm__("D_001313D4");
extern volatile int cd_callback_sema_v __asm__("D_001313E0");
extern volatile int cd_ncmd_sema_v __asm__("D_001313E8");
extern volatile int cd_ncmd_busy_v __asm__("D_001313F0");
extern void *volatile cd_user_callback_v __asm__("D_00159840");

/* _sceCd_cd_callback: called by the SIF when the IOP ends an N command, whose number is in *RESULT. Lets the next
   command in and, when the game has set a callback, wakes the thread that runs it. */
void cd_ncmd_callback(int *result) {
    cd_callback_num_v = *result;
    native_cd_last_command_state = cd_callback_num_v;
    if (cd_callback_num_v == 11) {
        cd_callback_num_v = 0;
        cd_ncmd_busy_v = 0;
        return;
    }
    i_signal_semaphore(cd_ncmd_sema_v);
    if (cd_callback_thread_id_v != 0 && cd_user_callback_v != 0) {
        i_signal_semaphore(cd_callback_sema_v);
    } else {
        cd_ncmd_busy_v = 0;
    }
    cd_callback_num_v = 0;
}

LINKER_REMNANT("asm/remnants/core_text", func_00120A78);

/* The block that the IOP fills at the end of a read: two short pieces of the data and where they go. It is read
   through its uncached address. */
extern int cd_callback_num;


/* Called at the end of a sceCdRead (an N command): copies the pieces at the start and the end of the data that are not
   64-byte aligned, which the IOP sent apart, into place. Then ends the command as cd_ncmd_callback does. */
void cd_read_end_callback(int result) {
    CdRecv *p = (CdRecv *)(result | CDVD_UNCACHED);
    int i;

    if (p->n0 > 0) {
        char *d0 = p->dst0;
        for (i = 0; i < p->n0; i++) {
            d0[i] = p->buf0[i];
        }
    }
    if (p->n1 > 0) {
        char *d1 = p->dst1;
        for (i = 0; i < p->n1; i++) {
            d1[i] = p->buf1[i];
        }
    }
    cd_ncmd_callback((int *)&cd_callback_num);
}

extern int cd_callback_sema;

extern volatile s32 cd_callback_sema_r[] __asm__("D_001313E0");
extern s32 cd_ncmd_sema_r[] __asm__("D_001313E8");
extern s32 cd_scmd_sema_r[] __asm__("D_001313EC");
extern volatile s32 cd_ncmd_busy_r[] __asm__("D_001313F0");
extern s32 create_semaphore_r(SemaParam *) __asm__("func_00118C70");

/* cmd_sem_init: unless both command semaphores already exist, create them
   (count 1, max 1) and the completion semaphore (count 0) through
   create_semaphore (CreateSema), then clear cd_read_pending.
   Adapted from Lombyte's project (GPL-3.0): src/sdk/library/cmd_sem_init.c, cmd_sem_init. */
void cd_sema_init(void) {
    SemaParam sema;

    if ((cd_ncmd_sema_r[0] != -1) && (cd_scmd_sema_r[0] != -1)) {
        return;
    }
    sema.option = 0;
    sema.init_count = 1;
    sema.max_count = 1;
    /* Both results use the same record; storing the first handle inside
       the second call's argument puts the store in that jal's delay slot,
       as retail has it. */
    cd_scmd_sema_r[0] = create_semaphore_r((cd_ncmd_sema_r[0] = create_semaphore_r(&sema)) ? &sema : &sema);
    sema.init_count = 0;
    cd_callback_sema_r[0] = create_semaphore_r(&sema);
    cd_ncmd_busy_r[0] = 0;
}

extern int cd_callback_thread_id;
/* DeleteSema returns an int here. */
extern int delete_semaphore_i(int) __asm__("func_00118C80");

extern void sceSifRemoveCmdHandler(int);

/*
 * cdvd_exit (cdvd000.o): stops the layer: tells the callback thread to end (command number -1), deletes the three
 * semaphores and takes the handler of the power-off command away.
 *
 * The do-while (0) around the store keeps it ahead of the load of the semaphore's id, as in retail.
 */
void cdvd_exit(void) {
    int di;
    if (cd_callback_thread_id != 0) {
        do {
            cd_callback_num_v = -1;
        } while (0);
        signal_semaphore(cd_callback_sema);
    }
    delete_semaphore_i(cd_ncmd_sema);
    delete_semaphore_i(cd_scmd_sema);
    delete_semaphore_i(cd_callback_sema);
    di = disable_interrupts();
    sceSifRemoveCmdHandler(CDVD_CMD_POWER_OFF);
    if (di != 0) {
        enable_interrupts();
    }
}

LINKER_REMNANT("asm/remnants/core_text", func_00120C58);

extern int cd_poweroff_callback;
extern int cd_poweroff_callback_arg;
extern int cd_poweroff_installing;

/* SIF command handler for the power button: runs the game's power-off callback, if there is one and it is not being
   changed at the moment. */
void cd_poweroff_handler(void) {
    if (cd_poweroff_callback != 0 && cd_poweroff_installing == 0) {
        ((void (*)(int))cd_poweroff_callback)(cd_poweroff_callback_arg);
    }
}

extern int cd_poweroff_installing;
extern int cd_poweroff_installed;

/* Adds the SIF command handler for the power-off message. */
int cd_install_poweroff_handler(void) {
    int r;

    cd_poweroff_installing = 1;
    r = disable_interrupts();
    sceSifAddCmdHandler(CDVD_CMD_POWER_OFF, (int)((char *)cd_poweroff_handler_base + 8), 0);
    if (r != 0) {
        enable_interrupts();
    }
    cd_poweroff_installing = 0;
    cd_poweroff_installed = 1;
    return 1;
}

LINKER_REMNANT("asm/remnants/core_text", func_00120D18);

extern void cd_sema_init(void);

extern void sceSifInitRpc(int);
extern int sceSifBindRpc(void *, unsigned int, int);
extern void scePrintf();

extern int cd_ncmd_keep_cmd;

extern int cd_ncmd_rpc_bound;
extern int cd_thread_id;
extern char cd_thread_status[];
extern char cd_ncmd_sema_fail_msg[];
extern char cd_ncmd_bind_error_message[];

/* _sceCd_ncmd_prechk: gets the drive ready for N command CMD: takes the N-command semaphore, sets the layer up when
   needed and connects to the N-command server. 0 when another N command is running. */
int cd_ncmd_prechk(int cmd) {
    int i;
    volatile int *sem = &cd_ncmd_sema;

    cd_sema_init();
    if (*sem != poll_semaphore(*sem)) {
        if (cd_debug > 0) {
            scePrintf(cd_ncmd_sema_fail_msg, cmd, cd_ncmd_keep_cmd);
        }
        return 0;
    }
    cd_ncmd_keep_cmd = cmd;
    refer_thread_status(cd_thread_id, cd_thread_status);
    if (sce_cd_sync(1) != 0) {
        signal_semaphore(*sem);
        return 0;
    }
    sceSifInitRpc(0);
    if (cd_ncmd_rpc_bound >= 0) {
        return 1;
    }
    while (1) {
        if (sceSifBindRpc(cd_ncmd_client, CDVD_SERVER_N_COMMANDS, 0) < 0) {
            if (cd_debug > 0) {
                scePrintf(cd_ncmd_bind_error_message);
            }
            for (i = 0x100000; i != -1; i--) {
            }
        } else {
            if (((struct SifRpcClient *)cd_ncmd_client)->server != 0) {
                break;
            }
            for (i = 0x100000; i != -1; i--) {
            }
        }
    }
    cd_ncmd_rpc_bound = 0;
    return 1;
}

extern int cd_ncmd_recv_buffer;

/* sceCdNcmdDiskReady: asks through the N-command server whether the drive is ready. 0 when the call cannot be made. The
   answer is read through its uncached address. The failure arm comes first, which keeps its `return 0` apart, as in
   retail. */
int cd_ncmd_disk_ready(void) {
    int r;

    if (cd_ncmd_prechk(CDVD_CHECK_DISK_READY) == 0) {
        return 0;
    }
    if (sif_call_rpc(cd_ncmd_client, CDVD_N_DISK_READY, 0, 0, 0, &cd_ncmd_recv_buffer, 4, 0, 0) < 0) {
        signal_semaphore(cd_ncmd_sema);
        return 0;
    }
    r = *(int *)((unsigned int)&cd_ncmd_recv_buffer | CDVD_UNCACHED);
    signal_semaphore(cd_ncmd_sema);
    return r;
}

extern char cd_sync_wait_debug_message[];

/* sceCdSync: waits until the N command (a read) has ended. MODE 0 waits, 1 only asks: 1 while it is still running, 0
   when done. (Its symbol says sync_s, but it looks at the N commands.) */
int sce_cd_sync(int mode) {
    if (mode == 0) {
        if (cd_debug > 0) {
            scePrintf(cd_sync_wait_debug_message);
        }
        while (cd_read_pending != 0 || sce_sif_check_stat_rpc(cd_ncmd_client) != 0) {
            sceCdDelayThread(60);
        }
        return 0;
    }
    if (cd_read_pending != 0 || sce_sif_check_stat_rpc(cd_ncmd_client) != 0) {
        return 1;
    }
    return 0;
}

extern char cd_s_command_wait_message[];

/* sceCdSyncS: as sceCdSync above, for the S commands. */
int sce_cd_sync_s(int mode) {
    if (mode == 0) {
        if (cd_debug > 0) {
            scePrintf(cd_s_command_wait_message);
        }
        while (sce_sif_check_stat_rpc(cd_scmd_client) != 0) {
            sceCdDelayThread(60);
        }
        return 0;
    }
    return sce_sif_check_stat_rpc(cd_scmd_client);
}

extern int cd_scmd_keep_cmd;
extern char cd_scmd_sema_fail_msg[];
extern char cd_s_command_bind_error_message[];
extern int cd_scmd_rpc_bound;

/* _sceCd_scmd_prechk: as cd_ncmd_prechk, for S command CMD and its server. */
int cd_scmd_prechk(int cmd) {
    int i;
    volatile int *sem = &cd_scmd_sema;

    cd_sema_init();
    if (*sem != poll_semaphore(*sem)) {
        if (cd_debug > 0) {
            scePrintf(cd_scmd_sema_fail_msg, cmd, cd_scmd_keep_cmd);
        }
        return 0;
    }
    cd_scmd_keep_cmd = cmd;
    refer_thread_status(cd_thread_id, cd_thread_status);
    if (sce_cd_sync_s(1) != 0) {
        signal_semaphore(*sem);
        return 0;
    }
    sceSifInitRpc(0);
    if (cd_scmd_rpc_bound >= 0) {
        return 1;
    }
    while (1) {
        if (sceSifBindRpc(cd_scmd_client, CDVD_SERVER_S_COMMANDS, 0) < 0) {
            if (cd_debug > 0) {
                scePrintf(cd_s_command_bind_error_message);
            }
            for (i = 0x100000; i != -1; i--) {
            }
        } else {
            if (((struct SifRpcClient *)cd_scmd_client)->server != 0) {
                break;
            }
            for (i = 0x100000; i != -1; i--) {
            }
        }
    }
    cd_scmd_rpc_bound = 0;
    return 1;
}

extern int cd_initialization_count;
extern int cd_init_rpc_bind_state;
extern int cd_unused_rpc_bound;
extern s32 cd_disk_ready_rpc_bound[];
extern int cd_read_mode_flags;
extern int cd_poweroff_installing;
extern int cd_poweroff_installed;
extern int cd_callback_sema;

extern char cd_init_rpc_client[];
extern int cd_init_mode_request[];

extern char cd_init_bind_error_format[];
extern char cd_exit_message[];
extern void sceSifWriteBackDCache(void *, int);
extern int cd_install_poweroff_handler(void);

/* sceCdInit: connects to the CD server on the IOP and starts it with MODE. The game uses CDVD_INIT, and calls
   it twice: before and after it restarts the IOP. */
int sce_cd_init(int mode) {
    int r;
    int i;
    int ret;
    int a, b, c;
    int *rd;
    int tid;
    int no_wait = 1;

    if (sce_cd_sync_s(no_wait) != 0) {
        return 0;
    }
    sceSifInitRpc(0);
    tid = get_thread_id();
    *(volatile int *)&cd_poweroff_installing = 1;
    *(volatile int *)&cd_thread_id = tid;
    {
        int *p0 = &cd_unused_rpc_bound, *p1 = &cd_ncmd_rpc_bound, *p2 = &cd_scmd_rpc_bound,
            *p3 = cd_disk_ready_rpc_bound, *p6 = &cd_init_rpc_bind_state, *p4 = &cd_poweroff_installed,
            *p5 = &cd_read_mode_flags;
        int m = -1;
        *p4 = m;
        *p0 = m;
        *p1 = m;
        *p2 = m;
        *p3 = m;
        *p5 = 0;
        cd_initialization_count++;
        *p6 = m;
    }
    while (1) {
        r = sceSifBindRpc(cd_init_rpc_client, CDVD_SERVER_INIT, 0);
        if (r < 0) {
            if (cd_debug > 0) {
                scePrintf(cd_init_bind_error_format, r, cd_initialization_count);
            }
            for (i = 0x100000; i != -1; i--) {
            }
            continue;
        }
        if (((struct SifRpcClient *)cd_init_rpc_client)->server != 0) {
            rd = &cd_scmd_result;
            cd_init_mode_request[0] = mode;
            cd_init_rpc_bind_state = 0;
            sceSifWriteBackDCache(cd_init_mode_request, 4);
            if (sif_call_rpc(cd_init_rpc_client, 0, 0, cd_init_mode_request, 4, rd, 0x10, 0, 0) < 0) {
                *(volatile int *)&cd_poweroff_installing = 0;
                return 0;
            }
            break;
        }
        for (i = 0x100000; i != -1; i--) {
        }
    }
    b = *(int *)((unsigned int)&rd[1] | CDVD_UNCACHED);
    c = *(int *)((unsigned int)&rd[2] | CDVD_UNCACHED);
    a = *(int *)((unsigned int)&rd[3] | CDVD_UNCACHED);
    ret = 1;
    if (a != 0xFF) {
        if (a == 0xFE) {
            cd_debug = 1;
        } else if (b / 256 < 2 || c / 256 < 2) {
            ret = 2;
        }
    }
    *(volatile int *)&cd_poweroff_installing = 0;
    switch (mode) {
        case CDVD_INIT_EXIT:
            if (cd_debug > 0) {
                scePrintf(cd_exit_message);
            }
            cdvd_exit();
            *(volatile int *)&cd_ncmd_sema = -1;
            *(volatile int *)&cd_scmd_sema = -1;
            *(volatile int *)&cd_callback_sema = -1;
            break;
        case CDVD_INIT:
        case CDVD_INIT_NO_CHECK:
        default:
            cd_sema_init();
            cd_install_poweroff_handler();
            break;
    }
    return ret;
}

struct sceSifRpcData {
    void *paddr; /* 0x0: packet in flight; released by _request_end */
    u32 pid; /* 0x4 */
    s32 tid; /* 0x8: semaphore signalled by _request_end when >= 0 */
    u32 mode; /* 0xC */
};
struct sceSifClientData {
    struct sceSifRpcData rpcd; /* 0x0 */
    u32 command; /* 0x10 */
    void *buff; /* 0x14 */
    void *cbuff; /* 0x18 */
    void (*func)(void *); /* 0x1C: end function, called with para when the call completes */
    void *para; /* 0x20 */
    void *serve; /* 0x24: server bound by sceSifBindRpc; 0 until bound */
};
extern s32 cd_debug_level_r[] __asm__("D_001313D0");
extern volatile s32 cd_scmd_sema_r2[] __asm__("D_001313EC");
extern s32 cd_disk_ready_rpc_bound[];
extern struct sceSifClientData cd_disk_ready_rpc_client;
extern s32 cd_disk_ready_send_buffer[];
extern u8 cd_scmd_recv_buffer_r[] __asm__("D_001325C0");
extern u8 cd_disk_ready_entry_message[];
extern u8 cd_disk_ready_bind_error_message[];
extern u8 cd_disk_ready_completion_message[];

extern void cd_sema_init_r() __asm__("func_00120B28");
extern s32 sce_cd_sync_s();
extern s32 sceSifBindRpc();
extern void sceSifInitRpc();
extern void sceSifWriteBackDCache();

/* libcdvd disk-ready query (the sceCdDiskReady pattern): take the S-command semaphore, bind the disk-ready server
   once, send mode and return the server's status word. Mode 8 reports -1 on failure, every other mode 6.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/fun_00121190.c, FUN_00121190. */
s32 sce_cd_disk_ready(s32 mode) {
    s32 response;
    s32 spin;

    if (cd_debug_level_r[0] > 0) {
        scePrintf(cd_disk_ready_entry_message);
    }
    cd_sema_init_r();
    if (cd_scmd_sema_r2[0] != poll_semaphore(cd_scmd_sema_r2[0])) {
        return CDVD_NOT_READY;
    }
    if (sce_cd_sync_s(1) != 0) {
        signal_semaphore(cd_scmd_sema_r2[0]);
        if (mode == 8) {
            return -1;
        }
        return CDVD_NOT_READY;
    }
    sceSifInitRpc(0);
    if (cd_disk_ready_rpc_bound[0] < 0) {
        for (;;) {
            if (sceSifBindRpc(&cd_disk_ready_rpc_client, CDVD_SERVER_DISK_READY, 0) < 0) {
                if (cd_debug_level_r[0] > 0) {
                    scePrintf(cd_disk_ready_bind_error_message);
                }
                for (spin = 0x100000; spin != -1; spin--) {
                }
                continue;
            }
            if (cd_disk_ready_rpc_client.serve != 0) {
                cd_disk_ready_rpc_bound[0] = 0;
                break;
            }
            for (spin = 0x100000; spin != -1; spin--) {
            }
        }
    }
    cd_disk_ready_send_buffer[0] = mode;
    sceSifWriteBackDCache(cd_disk_ready_send_buffer, 4);
    if (sif_call_rpc(&cd_disk_ready_rpc_client, 0, 0, cd_disk_ready_send_buffer, 4, cd_scmd_recv_buffer_r, 4, 0, 0) <
        0) {
        signal_semaphore(cd_scmd_sema_r2[0]);
        if (mode == 8) {
            return -1;
        }
        return CDVD_NOT_READY;
    }
    if (cd_debug_level_r[0] > 0) {
        scePrintf(cd_disk_ready_completion_message);
    }
    response = *(s32 *)((u32)cd_scmd_recv_buffer_r | CDVD_UNCACHED);
    signal_semaphore(cd_scmd_sema_r2[0]);
    return response;
}

extern int cd_media_mode_request;

extern void sceSifWriteBackDCache(void *, int);

/* sceCdMmode: tells the drive which kind of disc to expect: 1 CD, 2 DVD (the game's). */
int sce_cd_mmode(int media) {
    int *p = &cd_media_mode_request;
    int r;

    if (cd_scmd_prechk(CDVD_CHECK_MEDIA_MODE) == 0) {
        return 0;
    }
    cd_media_mode_request = media;
    sceSifWriteBackDCache(p, 4);
    if (sif_call_rpc(cd_scmd_client, CDVD_S_MEDIA_MODE, 0, p, 4, &cd_scmd_result, 4, 0, 0) < 0) {
        signal_semaphore(cd_scmd_sema);
        return 0;
    }
    r = *(int *)((unsigned int)&cd_scmd_result | CDVD_UNCACHED);
    signal_semaphore(cd_scmd_sema);
    return r;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0012174C);
