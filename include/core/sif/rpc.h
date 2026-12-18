#ifndef CORE_SIF_RPC_H
#define CORE_SIF_RPC_H

#include "common.h"

/* An RPC client (sceSifClientData): bound to a server on the IOP by sceSifBindRpc. */
struct SifRpcClient {
    volatile s32 packet;
    volatile s32 request_id;
    s32 semaphore_id; /* 0x08: signalled when the call ends; -1: none */
    s32 mode; /* 0x0C */
    s32 command; /* 0x10 */
    s32 server_buffer; /* 0x14: the server's buffer on the IOP */
    s32 server_cbuffer; /* 0x18 */
    s32 end_callback; /* 0x1C */
    volatile s32 end_argument;
    s32 server; /* 0x24: 0 until the bind worked */
};

/* SIF commands of the RPC layer */
#define SIF_CMD_RPC_END 0x80000008
#define SIF_CMD_RPC_BIND 0x80000009
#define SIF_CMD_RPC_CALL 0x8000000A
#define SIF_CMD_RPC_RDATA 0x8000000C

/* The mode of sceSifBindRpc and sceSifCallRpc. */
#define SIF_RPC_M_NOWAIT 1 /* do not wait for the end */

/* The packet the IOP sends when a call or bind ends. */
struct SifRpcEndPacket {
    u8 header[28]; /* 0x00: the SIF command header and packet address/id */
    struct SifRpcClient *client; /* 0x1C */
    u32 command; /* 0x20: what ended */
    s32 server; /* 0x24: bind: the server */
    s32 buffer; /* 0x28: bind: its buffers */
    s32 cbuffer; /* 0x2C */
};

/* An RPC packet: a slot of 64 bytes in a packet table. */
struct SifRpcPacket {
    u8 header[16]; /* 0x00: the SIF command header */
    s32 flags; /* 0x10: bit 0: in use; the slot index << 16 */
    s32 packet_address; /* 0x14 */
    s32 request_id; /* 0x18 */
    s32 client; /* 0x1C */
    s32 rpc_number; /* 0x20 */
    s32 send_size; /* 0x24 */
    s32 receive_address; /* 0x28 */
    s32 receive_size; /* 0x2C */
    s32 completion_mode; /* 0x30 */
    s32 server; /* 0x34 */
    u8 pad_38[8];
};

/* A server on the EE (sceSifServeData): only the fields used here. */
struct SifServeData {
    s32 command; /* 0x00: its id */
    u8 pad_04[52];
    struct SifServeData *link; /* 0x38: the next server of the queue */
    struct SifServeData *next; /* 0x3C */
};

/* A queue of servers (sceSifQueueData). */
struct SifQueueData {
    s32 key; /* 0x00 */
    s32 active; /* 0x04 */
    struct SifServeData *link; /* 0x08: its first server */
    void *start; /* 0x0C */
    void *end; /* 0x10 */
    struct SifQueueData *next; /* 0x14 */
};

/* The state of the RPC layer (sif_rpc_data_d). */
typedef struct {
    int pid; /* 0x00: the last request id */
    struct SifRpcPacket *pkt_table; /* 0x04 */
    int pkt_table_len; /* 0x08 */
    int unk0C;
    int unk10;
    struct SifRpcPacket *rdata_table; /* 0x14: the reply packets, used as a ring */
    int rdata_table_len; /* 0x18 */
    void *client_table; /* 0x1C */
    int client_table_len; /* 0x20 */
    int rdata_table_idx; /* 0x24: the next reply packet */
    struct SifQueueData *active_queue; /* 0x28 */
} SifRpcData;

/* The parts of a read that are not 64-byte aligned: the IOP sends them apart, and the end callback copies them. */
typedef struct {
    int n0; /* 0x00: bytes before the first aligned line */
    int n1; /* 0x04: bytes after the last one */
    char *dst0; /* 0x08: where they go */
    char *dst1; /* 0x0C */
    char buf0[64]; /* 0x10 */
    char buf1[64]; /* 0x50 */
} CdRecv;

#endif /* CORE_SIF_RPC_H */
