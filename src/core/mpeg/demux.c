#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/mpeg/motion_comp.h"
#include "core/mpeg/demux.h"
#include "core/mpeg/mpeg.h"
#include "asm_functions/executable.h"
#include "core/mpeg/csc.h"
#include "core/mpeg/ipu.h"
#include "core/mpeg/ipu_dma_restart.h"
#include "structs/dma_regs.h"

/*
 * core_text object 0x12AC80-0x12CC70. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's MPEG library (libmpeg): sceMpegInit/Create/Delete-style setup,
 * the callback table (sceMpegAddCallback, sce_mpeg_add_callback) and its
 * dispatcher, the work-area allocator, the picture/field steps and the
 * error reporter ("[MPEG ERROR]%s"). Built with Sony's 2.9-ee like the
 * rest of libmpeg (0012A2F0.c): see sce_mpeg_add_callback, whose match needs
 * 2.9-ee's type-based alias analysis.
 */

extern void _Error_a(void *, void *) __asm__("func_0012C468");

/* {base id, field mask} per type; the mask selects the shift of value. */
struct TypeEntry {
    u64 id;
    u64 mask;
};

extern struct TypeEntry mpeg_stream_type_keys_r[] __asm__("D_00132FD8");

/* _type2id (libmpeg): for a type below 10, the 64-bit stream key
   mpeg_stream_type_keys[type].id with value shifted into the field its mask selects
   (0, 24 or 32 bits up); 0 for any other type.
   Adapted from Lombyte's project (GPL-3.0): src/sdk/library/type2id.c, _type2id. */
long mpeg_type2id(int id, int value) {
    u64 result = 0;
    s32 shift = 0;

    if ((u32)id < 10) {
        switch (mpeg_stream_type_keys_r[id].mask) {
            case 0xFFFFFFFFFF:
                shift = 0;
                break;
            case 0xFFFF000000:
                shift = 24;
                break;
            case 0xFF00000000:
                shift = 32;
                break;
        }
        result = mpeg_stream_type_keys_r[id].id | ((u64)value << shift);
    }
    return result;
}

LINKER_REMNANT("asm/remnants/core_text", func_0012AD08);

/* What mpeg_pack_header keeps of a pack_header(). */
typedef struct {
    s32 scr_extension; /* 0x00 */
    u32 scr; /* 0x04: the low 32 bits of system_clock_reference_base */
    u32 scr_high; /* 0x08: its bit 32 */
    s32 has_system_header; /* 0x0C */
    s32 pad10[2];
} PackHdr;
typedef struct {
    u64 id;
    s32 len;
    s32 scrambling;
    s64 pts;
    s64 dts;
    s32 data;
    s32 datalen;
    s32 header;
    s32 pad2C;
} PesHdr;
typedef struct {
    PackHdr pack;
    PesHdr pes;
} PssHdr;

extern s32 sysbit_show_r(BitStream *bs, s32 n) __asm__("func_0012AAA8");

extern s32 mpeg_pack_header_r(BitStream *bs, PackHdr *pack) __asm__("func_0012B100");
extern s32 mpeg_pes_packet_r(struct MpegDecoder *sys, BitStream *bs, PesHdr *pes) __asm__("func_0012B2C0");

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/sdk/dma/sce_mpeg_demux_pss_ring.c, sceMpegDemuxPssRing. */
int sce_mpeg_demux_pss_ring_buffer(struct sceMpeg *mp, u8 *start, int size, u8 *bufstart, int bufsize) {
    BitStream bs;
    PssHdr hdr;
    BitStream *b;
    PssHdr *h;
    sceMpegCbData cb;
    MpegCallback cbfunc = 0;
    void *cbdata = 0;
    struct MpegStrCallback *tbl;
    int ret;
    int i;
    int cont;
    struct MpegDecoder *sys;
    int headerpos;

    cont = 1;
    h = &hdr;
    sys = mp->sys;
    tbl = sys->str_callbacks;
    sysbit_init(&bs, start, bufstart, bufsize);
    ret = 0;
    i = 0;
    b = &bs;
    if (i < sys->str_callback_count) {
        do {
            if (tbl[i].key == MPEG_KEY_ALL_PRIVATE_1) {
                cbfunc = tbl[i].func;
                cbdata = tbl[i].data;
            }
            if (cbfunc != 0) {
                break;
            }
            i++;
        } while (i < sys->str_callback_count);
    }
    for (;;) {
        if (sysbit_show_r(b, 32) == MPEG_PACK_START_CODE) {
            mpeg_pack_header_r(b, &h->pack);
        }
        while (sysbit_show_r(b, 24) == 1 && sysbit_show_r(b, 32) != MPEG_PACK_START_CODE &&
               sysbit_show_r(b, 32) != MPEG_END_CODE && b->total < size * 8 && cont) {
            mpeg_pes_packet_r(sys, b, &h->pes);
            if (b->total > size * 8) {
                continue;
            }
            for (i = 0; i < sys->str_callback_count; i++) {
                if (tbl[i].key == (h->pes.id & tbl[i].mask)) {
                    headerpos = h->pes.header;
                    cb.type = MPEG_CB_STREAM;
                    cb.header = sysbit_ptr(b, headerpos);
                    cb.data = sysbit_ptr(b, h->pes.data);
                    cb.len = h->pes.datalen;
                    cb.pts = h->pes.pts;
                    cb.dts = h->pes.dts;
                    cont = tbl[i].func(mp, &cb, tbl[i].data);
                    break;
                }
            }
            if (i == sys->str_callback_count && cbfunc != 0) {
                headerpos = h->pes.header;
                cb.type = MPEG_CB_STREAM;
                cb.header = sysbit_ptr(b, headerpos);
                cb.data = sysbit_ptr(b, h->pes.data);
                cb.len = h->pes.datalen;
                cb.pts = h->pes.pts;
                cb.dts = h->pes.dts;
                cont = cbfunc(mp, &cb, cbdata);
            }
            if (cont) {
                ret = b->total >> 3;
            }
        }
        if (b->total > size * 8 || sysbit_show_r(b, 32) != MPEG_PACK_START_CODE) {
            break;
        }
    }
    return ret;
}

extern long mpeg_type2id(int, int);

extern struct TypeEntry mpeg_stream_type_keys[];

/* sceMpegAddStrCallback (libmpeg.a:pack.o): set FUNC as the callback for the packets of the stream TYPE/VALUE (key:
   mpeg_type2id). An old callback of the stream is replaced in its row; a new one takes the next row while there is
   room, and the count goes up either way (a game bug only if a stream is set twice). Returns the old callback, or
   0. */
int sce_mpeg_add_str_callback(struct sceMpeg *mp, int type, int value, MpegCallback func, void *data) {
    MpegCallback old = 0;
    struct MpegDecoder *obj = mp->sys;
    struct MpegStrCallback *tbl = obj->str_callbacks;
    long key = mpeg_type2id(type, value);
    int count = obj->str_callback_count;
    int i;

    for (i = 0; i < count; i++) {
        if (key == tbl[i].key) {
            old = tbl[i].func;
            break;
        }
    }
    if (i < MPEG_STR_CALLBACKS) {
        obj->str_callback_count = count + 1;
        tbl[i].key = key;
        tbl[i].data = data;
        tbl[i].func = func;
        tbl[i].mask = mpeg_stream_type_keys[type].mask;
    }
    return old;
}

extern int mpeg_system_header();

/*
 * _pack_header (libmpeg.a:pack.o): ISO/IEC 11172-1 2.4.3.3 pack_header().
 * sysbit_get is nextBit ("get n bits"), sysbit_marker a marker-bit
 * skip, sysbit_show a 32-bit peek (nextStartCode-style). Reads the pack
 * start code's fixed fields (34 then 3, marker, 15, marker, 15, marker,
 * 9, marker), discarding the SCR/mux_rate pieces except for three: the
 * low bit of the first 3-bit group goes to +0x8, and the three groups
 * combine into +0x4 as (first<<30)|(second<<15)|third. The last field
 * read (3 bits) is pack_stuffing_length: that many stuffing bytes are
 * then skipped. Peeks the next 32 bits; a system_header_start_code
 * (0x1BB) sets +0xC and hands off into mpeg_system_header (system_header
 * parsing -- called prototype-less here since retail's call site passes
 * it a second, unused argument, the same K&R situation as _dispRefImageField
 * elsewhere in this file), otherwise clears +0xC. Always returns 1.
 */
int mpeg_pack_header(void *bs, void *pack_hdr) {
    PackHdr *p = (PackHdr *)pack_hdr;
    unsigned int first, second, third, stuffing;
    unsigned int i;

    sysbit_get(bs, 34);
    first = sysbit_get(bs, 3);
    sysbit_marker(bs);
    second = sysbit_get(bs, 15);
    sysbit_marker(bs);
    third = sysbit_get(bs, 15);
    sysbit_marker(bs);
    p->scr_extension = sysbit_get(bs, 9);
    sysbit_get(bs, 30);
    stuffing = sysbit_get(bs, 3);

    p->scr_high = (first >> 2) & 1;
    p->scr = (first << 30) | (second << 15) | third;

    for (i = 0; i < stuffing; i++) {
        sysbit_get(bs, 8);
    }

    if (sysbit_show(bs, 32) == MPEG_SYSTEM_HEADER_START_CODE) {
        p->has_system_header = 1;
        mpeg_system_header(bs, p);
    } else {
        p->has_system_header = 0;
    }
    return 1;
}

/* _system_header: skips a system_header() (its fixed fields, then a 24-bit entry for each stream). */
int mpeg_system_header(void *bs) {
    sysbit_get(bs, 56);
    sysbit_get(bs, 40);
    while (sysbit_show(bs, 1) == 1) {
        sysbit_get(bs, 24);
    }
    return 1;
}

extern char pes_header_skip_bit_counts[];
extern char invalid_pack_header_field_message[];

/* PES stream ids, as mpeg_pes_packet keeps them: the byte after the start code, at bit 32. */
#define PES_ID(id) ((unsigned long)(id) << 32)
#define PES_PROGRAM_STREAM_MAP 0xBC
#define PES_PRIVATE_1 0xBD
#define PES_PADDING 0xBE
#define PES_PRIVATE_2 0xBF
#define PES_ECM 0xF0
#define PES_EMM 0xF1
#define PES_DSMCC 0xF2
#define PES_H222_1_TYPE_E 0xF8
#define PES_DIRECTORY 0xFF

/* The skip in bits for each value of the 4-bit length after the flags (the private and extension parts). */
struct PES_TBL {
    unsigned char v[16];
} __attribute__((packed));

/* Parse one MPEG-2 PES packet header from the bit stream into hdr (libmpeg _PES_packet).
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/sdk/library/_PES_packet.c, _PES_packet. */
int mpeg_pes_packet(int context, BitStream *bs, PesHdr *hdr) {
    struct PES_TBL tbl;
    int ctx;
    int flag1;
    int len; /* PES_header_data_length */
    int base; /* (int)bs->total, captured before the header fields */
    long now; /* the same stamp, re-read at the sync point */
    int v7; /* PTS_DTS_flags */
    int v8; /* 4-bit length, indexes tbl */
    int v5; /* PES_extension_flag */

    ctx = context;
    hdr->header = (int)bs->total;
    tbl = *(struct PES_TBL *)pes_header_skip_bit_counts;
    sysbit_get(bs, 24);
    hdr->id = (long)sysbit_get(bs, 8) << 32;
    hdr->len = sysbit_get(bs, 16);
    hdr->dts = -1;
    hdr->pts = -1;
    if (hdr->id != PES_ID(PES_PROGRAM_STREAM_MAP) && hdr->id != PES_ID(PES_PADDING) &&
        hdr->id != PES_ID(PES_PRIVATE_2) && hdr->id != PES_ID(PES_ECM) && hdr->id != PES_ID(PES_EMM) &&
        hdr->id != PES_ID(PES_DIRECTORY) && hdr->id != PES_ID(PES_DSMCC) && hdr->id != PES_ID(PES_H222_1_TYPE_E)) {
        sysbit_get(bs, 2);
        hdr->scrambling = sysbit_get(bs, 2);
        sysbit_get(bs, 4);
        v7 = sysbit_get(bs, 2);
        flag1 = sysbit_get(bs, 1);
        v8 = sysbit_get(bs, 4);
        v5 = sysbit_get(bs, 1);
        len = sysbit_get(bs, 8);
        base = bs->total;
        if (v7 & 2) {
            unsigned int a, b, c;
            sysbit_get(bs, 4);
            a = sysbit_get(bs, 3);
            sysbit_marker(bs);
            b = sysbit_get(bs, 15);
            sysbit_marker(bs);
            c = sysbit_get(bs, 15);
            sysbit_marker(bs);
            hdr->pts = ((long)((a >> 2) & 1) << 32) | (long)(unsigned int)(a << 30 | b << 15 | c);
        }
        if (v7 == 3) {
            unsigned int a, b, c;
            sysbit_get(bs, 4);
            a = sysbit_get(bs, 3);
            sysbit_marker(bs);
            b = sysbit_get(bs, 15);
            sysbit_marker(bs);
            c = sysbit_get(bs, 15);
            sysbit_marker(bs);
            hdr->dts = ((long)((a >> 2) & 1) << 32) | (long)(unsigned int)(a << 30 | b << 15 | c);
        }
        if (flag1 == 1) {
            sysbit_get(bs, 48);
        }
        if (v8 != 0) {
            sysbit_get(bs, tbl.v[v8]);
        }
        if (v5 == 1) {
            int a1;
            int a2;
            int a3;
            int a4;
            int a5;
            a1 = sysbit_get(bs, 1);
            a2 = sysbit_get(bs, 1);
            a3 = sysbit_get(bs, 1);
            a4 = sysbit_get(bs, 1);
            sysbit_get(bs, 3);
            a5 = sysbit_get(bs, 1);
            if (a1 == v5) {
                sysbit_get(bs, 48);
                sysbit_get(bs, 48);
                sysbit_get(bs, 32);
            }
            if (a2 == v5) {
                _Error_a(ctx, invalid_pack_header_field_message);
                return 0;
            }
            if (a3 == v5) {
                sysbit_get(bs, 16);
            }
            if (a4 == v5) {
                sysbit_get(bs, 16);
            }
            if (a5 == v5) {
                unsigned int i;
                unsigned int n;
                sysbit_marker(bs);
                n = sysbit_get(bs, 7);
                for (i = 0; i < n; i++) {
                    sysbit_get(bs, 8);
                }
            }
        }
        now = bs->total;
        {
            int delta = len - (int)((now - base) >> 3);
            if (delta != 0) {
                sysbit_jump(bs, delta);
            }
        }
        {
            int n = hdr->len - len;
            int m;
            hdr->datalen = n - 3;
            hdr->data = (int)bs->total;
            if (hdr->id == PES_ID(PES_PRIVATE_1)) {
                hdr->id |= (unsigned long)(unsigned int)sysbit_get(bs, 32);
                m = n - 7;
            } else {
                m = n - 3;
            }
            if (m != 0) {
                sysbit_jump(bs, m);
            }
        }
    } else if (hdr->id == PES_ID(PES_PROGRAM_STREAM_MAP) || hdr->id == PES_ID(PES_PRIVATE_2) ||
               hdr->id == PES_ID(PES_ECM) || hdr->id == PES_ID(PES_EMM) || hdr->id == PES_ID(PES_DIRECTORY) ||
               hdr->id == PES_ID(PES_DSMCC) || hdr->id == PES_ID(PES_H222_1_TYPE_E)) {
        int n = hdr->len;
        if (hdr->id == PES_ID(PES_PRIVATE_2)) {
            n -= 4;
            hdr->id |= (unsigned long)(unsigned int)sysbit_get(bs, 32);
        }
        if (n != 0) {
            sysbit_jump(bs, n);
        }
    } else if (hdr->id == PES_ID(PES_PADDING)) {
        if (hdr->len != 0) {
            sysbit_jump(bs, hdr->len);
        }
    }
    return 1;
}

/*
 * sceMpegInit (libmpeg.a:mpeg.o): one-time IOP/EE SIF hardware bring-up.
 * disable_interrupts presumably queries the DMA/SIF state, gating whether
 * enable_interrupts (a kick) runs; the SIF flag register at 0x1000F590 is set
 * then cleared (bit 0x10000, re-reading 0x1000F520 fresh each time), two
 * DMA channel control registers (0x1000B000/0x1000B400) have bit 0x100
 * masked off, and two more (0x1000B020/0x1000B420) are zeroed before the
 * tail call into sce_ipu_init.
 */
void sce_mpeg_init(void) {
    int r = disable_interrupts();

    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) | 0x10000;
    HW_REG(DMA_FROM_IPU_CONTROL) &= ~0x100;
    HW_REG(DMA_TO_IPU_CONTROL) &= ~0x100;
    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) & ~0x10000;

    if (r != 0) {
        enable_interrupts();
    }

    HW_REG(DMA_FROM_IPU_COUNT) = 0;
    HW_REG(DMA_TO_IPU_COUNT) = 0;
    sce_ipu_init();
}

/* memset returns its pointer: the unused return moves the first temporary
   after the call from $v0 to $v1. */
extern void *func_001153FC(void *, int, unsigned int);
extern char mpeg_work_area_too_small_message[];
extern void mpeg_work_area_init(struct MpegWorkArea *, int, int);
extern unsigned int reserve_aligned_buffer_space(void *, struct MpegWorkArea *, unsigned int, unsigned int);
extern void mpeg_clear_once(void *);

extern int sce_mpeg_clear_ref_buff(void *);
extern void mpeg_work_area_set_mark(struct MpegWorkArea *);

/*
 * sceMpegCreate (libmpeg.a:mpeg.o): clear the caller's work area
 * (memset), align it up to 4 and carve the decoder object out of it. Less
 * than 0x10C0 usable bytes is reported through _Error and returns
 * 0. Otherwise: wrapper->0x40 = the object; a heap descriptor at +0x108
 * (mpeg_work_area_init) covers the space past 0x10C0; the fields are reset
 * (-1 "unset" sentinels or 0); 0x600 bytes are allocated from that heap
 * (reserve_aligned_buffer_space) into +0x44; handler slots +0x1C/+0x24 get the two
 * callback trampolines (mpeg_stop_ipu_dma/mpeg_restart_ipu_dma); mpeg_clear_once,
 * sceMpegReset (sce_mpeg_reset) and sce_mpeg_clear_ref_buff run; the three 0x10-byte
 * entries at +0x1B8 get pointers into nine 0x68-byte regions; and
 * mpeg_work_area_set_mark closes the heap. Success falls off the end (retail
 * leaves 0x70003600 in $v0).
 *
 * The trampoline store at +0x24 is written before the allocation so it
 * fills that call's delay slot, and the last four stores are in the
 * order that schedules as retail's.
 */
int sce_mpeg_create(void *mpeg, void *workarea, int size) {
    struct sceMpeg *mp = (struct sceMpeg *)mpeg;
    unsigned int wa = (unsigned int)workarea;
    struct MpegDecoder *decoder;
    struct MpegWorkArea *heap;
    unsigned int avail;
    int neg1;

    libc_memset(workarea, 0, size);

    decoder = (struct MpegDecoder *)(((wa + 3) >> 2) << 2);
    avail = (unsigned int)size - ((unsigned int)decoder - wa);

    if (avail < MPEG_DECODER_SIZE) {
        _Error(decoder, mpeg_work_area_too_small_message);
        return 0;
    }

    heap = &decoder->heap;
    mp->sys = decoder;
    avail -= MPEG_DECODER_SIZE;
    mpeg_work_area_init(heap, (int)decoder + MPEG_DECODER_SIZE, (int)avail);
    neg1 = -1;

    mp->width = 0;
    mp->height = 0;
    mp->frameCount = 0;
    mp->pts = -1;
    mp->dts = -1;
    mp->flags = 0;
    mp->pts2nd = -1;
    mp->dts2nd = -1;
    mp->flags2nd = 0;

    decoder->out_horizontal_offset[0] = 0;
    decoder->out_horizontal_offset[1] = 0;
    decoder->out_horizontal_offset[2] = 0;
    decoder->out_vertical_offset[0] = 0;
    decoder->out_vertical_offset[1] = 0;
    decoder->out_vertical_offset[2] = 0;
    decoder->out_display_width = 0;
    decoder->out_display_height = 0;
    decoder->first_picture_structure = 0;
    decoder->out_addr = 0;
    decoder->out_max_width = 0;
    decoder->out_max_height = 0;
    decoder->out_max_size = 0;
    decoder->unkE8 = 0;
    decoder->unkF8 = 0;
    decoder->handlers[MPEG_CB_ERROR].func = 0;
    decoder->handlers[MPEG_CB_NODATA].func = 0;
    decoder->handlers[MPEG_CB_BACKGROUND].func = 0;
    decoder->handlers[MPEG_CB_IMAGE_BUF].func = 0;
    decoder->handlers[MPEG_CB_STREAM].func = 0;
    decoder->unkF0 = -1;
    decoder->handlers[MPEG_CB_STOP_DMA].func = (MpegCallback)mpeg_stop_ipu_dma;
    decoder->handlers[MPEG_CB_RESTART_DMA].func = (MpegCallback)mpeg_restart_ipu_dma;

    decoder->str_callbacks = (struct MpegStrCallback *)reserve_aligned_buffer_space(
        decoder, heap, MPEG_STR_CALLBACKS * sizeof(struct MpegStrCallback), 8);

    decoder->str_callback_count = 0;
    decoder->frame_buffers[0] = 0;
    decoder->frame_buffers[1] = 0;
    decoder->frame_buffers[2] = 0;
    decoder->guess_pts = 0;
    decoder->frame_period = 0;
    decoder->last_pts = neg1;
    decoder->last_fields = 0;
    decoder->pts_rounding = 0;
    decoder->frame_base = 0;
    decoder->i_max = neg1;
    decoder->p_max = neg1;
    decoder->b_max = neg1;
    decoder->mpeg = mp;
    decoder->csc_output = 1;

    mpeg_clear_once(decoder);
    sce_mpeg_reset(mp);
    sce_mpeg_clear_ref_buff(mp);

    decoder->ref_images[0] = &decoder->ref_image_store[0];
    decoder->ref_images[1] = &decoder->ref_image_store[1];
    decoder->ref_images[3] = &decoder->ref_image_store[2];
    decoder->ref_images[4] = &decoder->ref_image_store[3];
    decoder->ref_images[5] = &decoder->ref_image_store[4];
    decoder->ref_images[7] = &decoder->ref_image_store[5];
    decoder->ref_images[8] = &decoder->ref_image_store[6];
    decoder->ref_images[9] = &decoder->ref_image_store[7];
    decoder->ref_images[11] = &decoder->ref_image_store[8];

    mpeg_work_area_set_mark(heap);

    decoder->true_framenum_max = neg1;
    decoder->temporal_reference_base = 0;
    decoder->mc_work = (u8 *)0x70003600; /* the scratchpad */
    decoder->temporal_reference_gop_reset = 0;
}

/* sceMpegDelete: nothing to free, as the work area belongs to the caller. */
int sce_mpeg_delete(void) {
    return 1;
}

LINKER_REMNANT("asm/remnants/core_text", func_0012BB28);

extern int mpeg_getpic(void *);

/* sceMpegGetPicture: decodes the next picture into the SIZE bytes at ADDR (through its uncached address). */
int sce_mpeg_get_picture(struct sceMpeg *p, unsigned int addr, int size) {
    struct MpegDecoder *t = p->sys;

    t->csc_output = 1;
    t->out_addr = (addr & 0x0FFFFFFF) | 0x20000000;
    t->out_max_size = size;
    t->out_max_height = 0;
    t->out_max_width = 0;
    return mpeg_getpic(p);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012BB78);

/* Is the movie over? */
int sce_mpeg_is_end(struct sceMpeg *mp) {
    return mp->sys->is_end;
}

/* Has the decoder no picture left to show? */
int sce_mpeg_is_ref_buff_empty(struct sceMpeg *mp) {
    return mp->sys->held_pictures == 0;
}

extern void mpeg_clear_each(void *);
extern void mpeg_set_mpeg1_mode(struct MpegDecoder *decoder);

/*
 * sceMpegReset (libmpeg.a:mpeg.o): clear the object's decode state
 * (unk000/004/008/0AC, the handler-table slot at +0x80, and +0x118), and
 * the wrapper's own +0x08, then call _clearEach (mpeg_clear_each) and hand
 * the object to mpeg_set_mpeg1_mode (zero +0x848, kick the IPU chain via
 * ipu_set_mpeg1).
 */
void sce_mpeg_reset(void *mpeg) {
    struct sceMpeg *w = (struct sceMpeg *)mpeg;
    struct MpegDecoder *inner = w->sys;

    inner->is_end = 0;
    inner->held_pictures = 0;
    inner->started = 0;
    w->frameCount = 0;
    inner->frame_base = 0;
    inner->last_pts = -1;
    mpeg_clear_each(inner);
    inner->frame_count = 0;
    mpeg_set_mpeg1_mode(inner);
}

/* sceMpegClearRefBuff: marks the held pictures (frames and fields) as not shown. */
int sce_mpeg_clear_ref_buff(void *mpeg) {
    struct MpegDecoder *b = ((struct sceMpeg *)mpeg)->sys;
    struct MpegRefImage *p;
    p = b->ref_images[0];
    if (p != 0)
        p->status = 0;
    p = b->ref_images[4];
    if (p != 0)
        p->status = 0;
    p = b->ref_images[8];
    if (p != 0)
        p->status = 0;
    p = b->ref_images[1];
    if (p != 0)
        p->status = 0;
    p = b->ref_images[5];
    if (p != 0)
        p->status = 0;
    p = b->ref_images[9];
    if (p != 0)
        p->status = 0;
    return 1;
}


/*
 * sceMpegAddCallback: install (callback arg2, data arg3) for type arg1 and
 * return the old callback.
 *
 * Typing the entry as {function pointer, void *} is the lever: 2.9-ee's
 * type-based alias analysis (-fstrict-aliasing is its default) then knows
 * the `data` store cannot alias the `func` load, so sched1 computes
 * `t + 0xC` before `t + off` and the registers fall as in retail. Under
 * 2.95.3 (no type-based aliasing) the same C is 17/36; the old int-offset
 * spelling was 12/36 under both.
 */
int sce_mpeg_add_callback(void *mpeg, int type, int callback, int callback_data) {
    struct MpegDecoder *t = ((struct sceMpeg *)mpeg)->sys;
    MpegCallback old;
    t->handlers[type].data = (void *)callback_data;
    old = t->handlers[type].func;
    t->handlers[type].func = (MpegCallback)callback;
    return (int)old;
}

/*
 * Dispatch the callback registered for *arg1 (the callback data's type
 * field) with its data; returns the callback's result, 0 if none.
 *
 * The table entry is indexed afresh for each use (test `.func`, call
 * `.func(arg0, arg1, .data)`) instead of through one `entry` pointer. CSE
 * merges the two `.func` loads, but the `.data` address is rebuilt after
 * the branch, which is retail's second `addu` in a plain beqz slot, and
 * `ret` then lands in $a3 with the table in $a2. Exact under both
 * compilers (one `entry` pointer is SIZE 84/80; the old spelling 12/80).
 */
void *dispatch_mpeg_callback(void *mpeg, int *callback_data) {
    int ret = 0;
    if (mpeg != 0) {
        struct MpegDecoder *t = ((struct sceMpeg *)mpeg)->sys;
        if (t != 0) {
            if (t->handlers[*callback_data].func != 0) {
                ret = t->handlers[*callback_data].func(mpeg, callback_data, t->handlers[*callback_data].data);
            }
        }
    }
    return (void *)ret;
}

/* No declaration needed: the definition above precedes this caller. The
   extern that used to sit here guessed `void (int, void *)` and now
   conflicts with the real signature. */
void dispatch_mpeg_cb_nodata(int mpeg) {
    int local[8];
    local[0] = 1;
    dispatch_mpeg_callback(mpeg, local);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012BCF0);

/* Starts the allocator over SIZE bytes at BASE, all free. */
void mpeg_work_area_init(struct MpegWorkArea *heap, int base, int size) {
    heap->size = size;
    heap->base = base;
    heap->used = base;
    heap->mark = base;
}

/* What is reserved up to now stays after mpeg_work_area_reset_to_mark. */
void mpeg_work_area_set_mark(struct MpegWorkArea *heap) {
    heap->mark = heap->used;
}

/* Frees all that was reserved after the mark. */
void mpeg_work_area_reset_to_mark(struct MpegWorkArea *heap) {
    heap->used = heap->mark;
}

extern char work_area_too_small_message[];

/* Bump allocator out of a region {base, size, used}: round `used` up to
   `align`, reserve `size` bytes, and hand back the aligned offset. On
   overflow it reports through _Error and returns 0 WITHOUT
   touching `used`.

   The fitting case is written first (`>=`): 2.9-ee then branches to the
   report on the true side (bnel) and puts the `used` store in the slot
   of the fall-through `b`, as retail. Written overflow-first, as 2.95.3
   needed, 2.9-ee inverts the test and puts the store in a beql slot,
   one instruction short (SIZE 104/108). */
unsigned int reserve_aligned_buffer_space(void *decoder, struct MpegWorkArea *r, unsigned int size,
                                          unsigned int align) {
    unsigned int aligned;
    unsigned int end;

    aligned = ((r->used + align - 1) / align) * align;
    end = aligned + size;
    if (r->base + r->size >= end) {
        r->used = end;
        return aligned;
    }
    _Error(decoder, work_area_too_small_message);
    return 0;
}

extern int mpeg_flush_last_frame(void *);
extern int mpeg_decode_or_skip(void *, int, int);
/* _errMessage sprintf's its format and passes the
   format's arguments on untouched in $a1-$a3, so it is called here
   without a prototype, with the value the "%08x" reports. */
extern void _errMessage();
extern char image_buffer_alignment_error_format[];

/*
 * _getpic (libmpeg.a:mpeg.o): fetch and start decoding one picture.
 * The image buffer (inner +0xD8) must be 64-byte aligned; if not, it is
 * reported through _errMessage with the address and the call fails with
 * -1. Otherwise loop: fetch headers (mpeg_next_header) until one yields no
 * picture (0), the picture counter reaches its target (+0x174 == +0xD4)
 * or the fault flag (+0x848) clears, skipping the fetch when the last
 * decode returned -1. picture_coding_type 1/2/3 call mpeg_decode_or_skip with
 * that type's running index (+0xA0/+0xA4/+0xA8, I resetting all three)
 * and slot (+0x94/+0x98/+0x9C) and bump the index; type 4 shares the B
 * arm (retail's jump table maps 3 and 4 to one handler); 0 ends the
 * stream through mpeg_flush_last_frame and sets inner->0; anything above 4 does
 * nothing. Returns 1 once +0x820 or inner->0 is set.
 *
 * pictureType's initializer and lastResult declared first put both in
 * retail's saved registers and hoist lastResult's 0 into the prologue.
 */
int mpeg_getpic(void *mpeg) {
    int pictureType = 1;
    int lastResult = 0;
    struct sceMpeg *w = (struct sceMpeg *)((char *)mpeg);
    struct MpegDecoder *inner = w->sys;

    inner->is_end = 0;
    if ((inner->out_addr & 63) != 0) { /* not 64-byte aligned */
        _errMessage(inner, image_buffer_alignment_error_format, inner->out_addr);
        return -1;
    }
    inner->unk820 = 0;

    do {
        if (lastResult != -1) {
            for (;;) {
                pictureType = mpeg_next_header(inner);
                if (pictureType == 0)
                    break;
                if (inner->picture_structure == inner->first_picture_structure)
                    break;
                if (inner->is_mpeg2 == 0)
                    break;
            }
        }

        switch (pictureType) {
            case 0:
                mpeg_flush_last_frame(w);
                inner->is_end = 1;
                break;
            case 1:
                inner->b_count = 0;
                inner->p_count = 0;
                inner->i_count = 0;
                lastResult = mpeg_decode_or_skip(w, 0, inner->i_max);
                inner->i_count = inner->i_count + 1;
                break;
            case 2:
                lastResult = mpeg_decode_or_skip(w, inner->p_count, inner->p_max);
                inner->p_count = inner->p_count + 1;
                break;
            case 3:
            case 4:
                lastResult = mpeg_decode_or_skip(w, inner->b_count, inner->b_max);
                inner->b_count = inner->b_count + 1;
                break;
        }

        if (inner->unk820 != 0) {
            return 1;
        }
    } while (inner->is_end == 0);

    return 1;
}

/* _decodeOrSkipFrame (libmpeg): sibling of mpeg_decode_or_skip_field
   (_decodeOrSkipField), for the frame-picture path. Adapted from
   Lombyte's project (GPL-3.0) for PAL. */
int mpeg_decode_or_skip_frame(void *mpeg, int count, int max_count) {
    struct sceMpeg *w = (struct sceMpeg *)mpeg;
    struct MpegDecoder *p = w->sys;
    int flag = 0;
    int t;
    int ret;

    if (max_count == -1 || count < max_count) {
        if (p->started == 0) {
            w->frameCount = 0;
            p->started = 1;
        }
        if (mpeg_update_ref_image(p, 0) == 0) {
            t = 0;
        } else {
            t = 0;
            t = mpeg_dec_picture(p) != t;
        }
        ret = t;
    } else {
        flag = 1;
        ret = mpeg_update_ref_image(p, 0);
        dispatch_mpeg_cb_nodata((int)w);
    }
    mpeg_output_frame(p, p->frame_count, p->held_pictures);
    if (p->picture_structure != 3 && flag == 0) {
        p->second_field = (p->second_field == 0);
    }
    w->frameCount = p->frame_count - p->frame_base;
    if (p->second_field == 0) {
        p->frame_count = p->frame_count + 1;
        p->held_pictures = p->held_pictures + 1;
    }
    return ret;
}

extern int mpeg_decode_or_skip_field(void *, int, int);
extern int mpeg_decode_or_skip_frame(void *, int, int);

/* Hands the call on by the inner object's +0x174 mode: mpeg_decode_or_skip_frame for
   mode 3, mpeg_decode_or_skip_field otherwise, with the caller's arguments.

   Returns its callees' values: retail keeps the frame and calls both, and
   2.9-ee tail-calls each arm (bare `j`, SIZE 40/68) when it is void. */
int mpeg_decode_or_skip(void *mpeg, int count, int max_count) {
    struct MpegDecoder *inner = ((struct sceMpeg *)mpeg)->sys;
    if (inner->picture_structure != 3) {
        return mpeg_decode_or_skip_field(mpeg, count, max_count);
    } else {
        return mpeg_decode_or_skip_frame(mpeg, count, max_count);
    }
}

/* _decodeOrSkipField (libmpeg). Adapted from Lombyte's project (GPL-3.0) for PAL. */
int mpeg_decode_or_skip_field(void *handle, int count, int max_count) {
    struct sceMpeg *mp = handle;
    struct MpegDecoder *p;
    int decode;
    unsigned int ref;
    int want;
    long r;
    int ret;
    int gate;
    decode = 0;
    p = mp->sys;
    p->second_field = 0;
    if ((max_count == (-1)) || (count < max_count)) {
        decode = 1;
    }
    if (p->started == 0) {
        mp->frameCount = 0;
        p->started = 1;
    }
    r = mpeg_update_ref_image(p, 0);
    if ((r != 0) && (decode != 0)) {
        mpeg_dec_picture(p);
    }
    p->second_field = 1;
    r = mpeg_next_header(p);
    if (r == 0) {
        mpeg_flush_last_frame(mp);
        p->is_end = 1;
        return 0;
    }
    want = 2;
    if (p->first_picture_structure != 1) {
        want = 1;
    }
    if (p->picture_structure != want) {
        return -1;
    }
    ref = mpeg_update_ref_image(p, 1);
    gate = 0;
    if (ref != 0) {
        gate = 1;
    }
    ret = 0;
    if (gate != 0) {
        if (decode == 0) {
            goto out;
        }
        r = mpeg_dec_picture(p);
        if (r != 0) {
            ret = 1;
        }
    }
out:
    mpeg_output_frame(p, p->frame_count, p->held_pictures);

    p->second_field = 0;
    mp->frameCount = p->frame_count - p->frame_base;
    p->frame_count = p->frame_count + 1;
    p->held_pictures = p->held_pictures + 1;
    if (decode == 0) {
        dispatch_mpeg_cb_nodata((int)mp);
    }
    return ret;
}

extern void mpeg_last_frame(struct MpegDecoder *);

/* At the end of the stream: show the picture still held, once. Returns 1 when there was one. */
int mpeg_flush_last_frame(void *mpeg) {
    struct sceMpeg *w = (struct sceMpeg *)mpeg;
    struct MpegDecoder *inner = w->sys;
    int ret = 0;

    if (inner->held_pictures != 0 && inner->started != 0) {
        mpeg_last_frame(inner);
        w->frameCount = inner->frame_count - inner->frame_base;
        inner->held_pictures = 0;
        ret = 1;
    }
    return ret;
}

/* Tail call: the constant argument setup lands in the jump's delay slot,
   so the field store precedes it. ipu_set_mpeg1 is defined above. */
void mpeg_set_mpeg1_mode(struct MpegDecoder *decoder) {
    decoder->is_mpeg2 = 0;
    ipu_set_mpeg1(1);
}

/* _lastFrame (libmpeg): at the end of the stream, report an error if a
   second field is still pending, else display the last reference picture
   (whole frame when the picture structure is 3, else its two fields) as
   frame count - 1; then clear the pending-field flag.
   Adapted from Lombyte's project (GPL-3.0): src/sdk/library/_lastFrame.c, _lastFrame. */
extern s32 _Error_lf(struct MpegDecoder *, u8 *, s32) __asm__("func_0012C468");
extern s32 _dispRefImage(struct MpegDecoder *, void *, s32);
extern s32 _dispRefImageField_lf(struct MpegDecoder *, void *, void *, s32) __asm__("func_00129F40");
extern u8 D_00153BB8[];

/* At the end of the stream, show the last picture that is still held. */
void mpeg_last_frame(struct MpegDecoder *decoder) {
    s32 count;
    count = decoder->frame_count;
    if (decoder->second_field != 0) {
        _Error_lf(decoder, missing_second_field_message, count);
    } else {
        if (decoder->picture_structure == MPEG_FRAME_PICTURE) {
            _dispRefImage(decoder, decoder->ref_images[1], count - 1);
        } else {
            _dispRefImageField_lf(decoder, decoder->ref_images[5], decoder->ref_images[9], count - 1);
        }
    }
    decoder->second_field = 0;
}

/*
 * Point the object's four scratchpad pointers at 0x70000000 and clear a
 * flag. Exact under 2.9-ee. Under 2.95.3 it was 2 of 24 words off:
 * that compiler saved $ra before $s1 in the prologue, where retail (and
 * 2.9-ee) saves $s1 first -- the prologue-order residual of the core
 * spill rewrite, not a source question.
 *
 * What does matter: `int a = 0x70000000;` must be written
 * BEFORE the call. An earlier round reverted this at 8 bytes short
 * having tried binding the constants to locals declared AFTER the call,
 * which changes nothing because gcc folds them straight back into the
 * stores. Declared before the call, the pseudo's live range crosses the
 * call, so the allocator gives it a CALLEE-SAVED register and the
 * function pays retail's sd/ld $s1 pair -- 8 bytes. gcc still
 * rematerialises the `lui` after the call, exactly as retail does, so
 * the only trace of the earlier definition is the register class.
 *
 * That is the general point: a constant hoisted above a call does not
 * survive as a value (constant propagation puts it back), but it does
 * survive as a register-class decision. Where retail spends a
 * callee-saved register on something that looks like it needs no
 * register at all, the source defined it before the call.
 */
void mpeg_clear_once(void *decoder) {
    struct MpegDecoder *p = (struct MpegDecoder *)decoder;
    int a = 0x70000000;

    ipu_set_mpeg1(1);
    p->mb_buf[0].spr_base = a;
    p->mb_buf[0].ipu_out = 0x70001800;
    p->mb_buf[1].spr_base = 0x70001B00;
    p->mb_buf[1].ipu_out = 0x70003300;
    p->mb_buf_index = 0;
}

/*
 * _clearEach (libmpeg.a:init.o): per-stream hardware reset shared by
 * sceMpegInit's shape -- flag the bitstream state "in use" (+0x818 = 1),
 * clear its slice-address latch (+0x1B0), then the same SIF-flag toggle
 * (0x1000F590 set/cleared around bit 0x10000, re-reading 0x1000F520 fresh
 * each time) and three DMA channel registers zeroed (0x1000B000/B400/D400),
 * gated IOP kick via disable_interrupts/enable_interrupts, three more registers
 * zeroed (0x1000B020/B420/D420), IPU_CTRL (0x10002010) set to 0x40000000,
 * and a tail call into sce_ipu_sync(0, 0).
 */
void mpeg_clear_each(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    int r;

    s->ipu_cmd_status = 1;
    s->dc_reset = 0;
    r = disable_interrupts();

    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) | 0x10000;
    HW_REG(DMA_FROM_IPU_CONTROL) = 0;
    HW_REG(DMA_TO_IPU_CONTROL) = 0;
    HW_REG(DMA_TO_SPR_CONTROL) = 0;
    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) & ~0x10000;

    if (r != 0) {
        enable_interrupts();
    }

    HW_REG(DMA_FROM_IPU_COUNT) = 0;
    HW_REG(DMA_TO_IPU_COUNT) = 0;
    HW_REG(DMA_TO_SPR_COUNT) = 0;
    HW_REG(IPU_CONTROL) = 0x40000000;
    sce_ipu_sync(0, 0);
}

extern char mpeg_error_format[];
/* Unprototyped: scePrintf is a varargs definition (blocked as such),
   but calling one is fine -- only defining one needs stdarg.h. */
extern void scePrintf();

/* Prints an error with the "[MPEG ERROR]" format. */
void mpeg_print_error(void *message) {
    scePrintf(mpeg_error_format, message);
}

extern int sprintf_f(char *, char *, int) __asm__("func_00116248");

/* _Error with a message made from FMT and CODE. */
void _errMessage(void *decoder, char *fmt, int code) {
    char buf[256];
    sprintf_f(buf, fmt, code);
    _Error(decoder, buf);
}

extern void mpeg_print_error(void *);

/* Sends an error to the MPEG_CB_ERROR callback, or prints it when there is none. */
void _Error(void *decoder, void *message) {
    struct MpegDecoder *a = (struct MpegDecoder *)decoder;
    void *t = a->mpeg;
    /* the decoder null test is retail's, after it has already dereferenced
       decoder -- one of the "dead-looking guards" that must be written out */
    if (t != 0 && decoder != 0 && a->handlers[MPEG_CB_ERROR].func != 0) {
        int buf[4];
        buf[0] = 0;
        buf[1] = (int)message;
        dispatch_mpeg_callback(t, buf);
    } else {
        mpeg_print_error(message);
    }
}

/* Store the two sizes and their 16-pixel macroblock counts. (An old note
   here recorded 4/32 with the 0x4/0x8 stores swapped; the function is
   exact under both compilers now.) */
int mpeg_set_frame_size(void *ref_image, int frame_width, int frame_height) {
    struct MpegRefImage *p = (struct MpegRefImage *)((char *)ref_image);
    p->width = frame_width;
    p->height = frame_height;
    p->mb_width = frame_width >> 4;
    p->mb_height = frame_height >> 4;
    return 1;
}

extern char vertical_size_limit_error_message[];

extern void mpeg_set_default_qm(void *, int, int);
extern char default_intra_quantiser_matrix[];
extern char default_non_intra_quantiser_matrix[];

extern void mpeg_init_seq(void *);

/*
 * _sequenceHeader (libmpeg.a:init.o): ISO/IEC 13818-2 6.2.2.1
 * sequence_header(), hardware-VLC variant matching mpeg2decode's
 * gethdr.c almost line for line but reading combined bitfields in one
 * Get_Bits (_nextBit) call each: a 32-bit fetch for
 * horizontal_size/vertical_size/aspect_ratio_information/frame_rate_code
 * (only the two sizes are kept, at +0x124/+0x128; a vertical_size
 * reading >= 0xAF1 is reported through _Error) and a 30-bit fetch
 * for bit_rate_value/marker_bit/vbv_buffer_size/constrained_parameters_
 * flag (bit_rate_value kept at +0x134, vbv_buffer_size at +0x138).
 * load_intra/non_intra_quantizer_matrix (+0x840/+0x844) gate the IPU
 * matrix load (wait_ipu_idle/send_ipu_command) or, when clear, _setDefaultQM
 * (mpeg_set_default_qm) with the reference decoder's default table. Ends with
 * extensionAndUserData (_extensionAndUserData) and a tail call into _initSeq
 * (mpeg_init_seq) with the object read back from +0x858.
 */
void _sequenceHeader(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    unsigned int v;
    int mid;
    unsigned int flag;

    s->first_picture_structure = 0;

    v = _nextBit(s, 32);
    s->horizontal_size = v >> 20;
    mid = (v >> 8) & 0xFFF;
    s->vertical_size = mid;
    if (mid >= 2801) {
        _Error(s, vertical_size_limit_error_message);
    }

    v = _nextBit(s, 30);
    s->bit_rate = v >> 12;
    s->vbv_buffer_size = (v >> 1) & 0x3FF;

    flag = _nextBit(s, 1);
    s->load_intra_quantiser_matrix = flag;
    if (flag != 0) {
        wait_ipu_idle(s);
        send_ipu_command(s, IPU_SETIQ_INTRA);
        wait_ipu_idle(s);
    } else {
        mpeg_set_default_qm(s, IPU_SETIQ_INTRA, (int)default_intra_quantiser_matrix);
    }

    flag = _nextBit(s, 1);
    s->load_non_intra_quantiser_matrix = flag;
    if (flag != 0) {
        wait_ipu_idle(s);
        send_ipu_command(s, IPU_SETIQ_NON_INTRA);
        wait_ipu_idle(s);
    } else {
        mpeg_set_default_qm(s, IPU_SETIQ_NON_INTRA, (int)default_non_intra_quantiser_matrix);
    }

    _extensionAndUserData(s);
    mpeg_init_seq(*(void **)&s->mpeg);
}

/* _initSeq: after a sequence header, works out the size in macroblocks and, when it changed, sets up the frame
   buffers and the reference pictures again. */
void mpeg_init_seq(void *mpeg) {
    extern void mpeg_init_ref_image_addrs(unsigned int *, unsigned int *, unsigned int *, unsigned int *,
                                          unsigned int *, unsigned int *, unsigned int *, unsigned int *,
                                          unsigned int *, int, int, int, int, int);
    struct sceMpeg *mp = (struct sceMpeg *)mpeg;
    struct MpegDecoder *s = mp->sys;
    int f = s->is_mpeg2;
    int h, mbw, mbh;
    unsigned int n, t;
    unsigned int *q0, *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8;

    if (f == 0) {
        s->picture_structure = MPEG_FRAME_PICTURE;
        s->progressive_sequence = 1;
        s->chroma_format = 1;
        s->progressive_frame = 1;
        s->frame_pred_frame_dct = 1;
        s->matrix_coefficients = 5;
    }
    s->mb_width = (*(int *)&s->horizontal_size + 15) >> 4;
    if (f != 0 && s->progressive_sequence == 0)
        h = ((s->vertical_size + 31) >> 5) << 1;
    else
        h = (s->vertical_size + 15) >> 4;
    s->mb_height = h;
    mbh = h << 4;
    mbw = s->mb_width << 4;
    {
        unsigned int *p;
        if (mbw != mp->width) {
            p = (unsigned int *)&s->ref_image_store[8];
        } else {
            if (mbh == mp->height)
                return;
            p = (unsigned int *)&s->ref_image_store[8];
        }
        mp->width = mbw;
        mp->height = mbh;
        if ((mbw & 0xF) && (mbw & 0xE))
            p = q8;
        q8 = p;
        t = mbh * 384; /* bytes of a macroblock: six 8x8 blocks */
        q0 = (unsigned int *)&s->ref_image_store[0];
        q1 = (unsigned int *)&s->ref_image_store[1];
        q2 = (unsigned int *)&s->ref_image_store[2];
        q3 = (unsigned int *)&s->ref_image_store[3];
        q4 = (unsigned int *)&s->ref_image_store[4];
        q5 = (unsigned int *)&s->ref_image_store[5];
        q6 = (unsigned int *)&s->ref_image_store[6];
        q7 = (unsigned int *)&s->ref_image_store[7];
        n = (mbw * t) >> 8;
        mpeg_work_area_reset_to_mark(&s->heap);
        s->frame_buffers[0] = reserve_aligned_buffer_space(s, &s->heap, n, 64);
        s->frame_buffers[1] = reserve_aligned_buffer_space(s, &s->heap, n, 64);
        s->frame_buffers[2] = reserve_aligned_buffer_space(s, &s->heap, n, 64);
        mpeg_init_ref_image_addrs(q0, q1, q2, q3, q4, q5, q6, q7, q8, s->frame_buffers[0], s->frame_buffers[1],
                                  s->frame_buffers[2], mbw, mbh);
        mpeg_set_frame_size(q0, mbw, mbh);
        mpeg_set_frame_size(q1, mbw, mbh);
        mpeg_set_frame_size(q2, mbw, mbh);
        mpeg_set_frame_size(q3, mbw, mbh >> 1);
        mpeg_set_frame_size(q4, mbw, mbh >> 1);
        mpeg_set_frame_size(q5, mbw, mbh >> 1);
        mpeg_set_frame_size(q6, mbw, mbh >> 1);
        mpeg_set_frame_size(q7, mbw, mbh >> 1);
        mpeg_set_frame_size(q8, mbw, mbh >> 1);
    }
}

/* Points the nine reference pictures at the three frame buffers A, B and C (uncached), as frames and as fields. */
void mpeg_init_ref_image_addrs(unsigned int *o0, unsigned int *o1, unsigned int *o2, unsigned int *o3, unsigned int *o4,
                               unsigned int *o5, unsigned int *o6, unsigned int *o7, unsigned int *o8, int a, int b,
                               int c, int w, int h) {
    unsigned int x = (a & 0xFFFFFFF) | 0x20000000;
    unsigned int y = (b & 0xFFFFFFF) | 0x20000000;
    unsigned int z = (c & 0xFFFFFFF) | 0x20000000;
    int q = (w * h) / 512;
    int s6, s7, s8;
    s6 = q * 384;
    s6 += a;
    s7 = q * 384;
    s7 += b;
    s8 = q * 384;
    s8 += c;
    *o0 = x;
    *o1 = y;
    *o2 = z;
    *o3 = x;
    *o4 = y;
    *o5 = z;
    *o6 = (s6 & 0xFFFFFFF) | 0x20000000;
    *o7 = (s7 & 0xFFFFFFF) | 0x20000000;
    *o8 = (s8 & 0xFFFFFFF) | 0x20000000;
}

/* _setDefaultQM: tell the callback (MPEG_CB_STOP_DMA) that the default quantiser
   matrix load starts, then with the IPU idle and reset, DMA the matrix
   at addr to IPU_TO (tag 4 qwords, chcr 0x101) with interrupts held
   off, send command cmd and wait, and report MPEG_CB_RESTART_DMA. Adapted from
   Lombyte's project (GPL-3.0) for PAL. */
void mpeg_set_default_qm(void *arg, int cmd, int addr) {
    struct MpegDecoder *mp = arg;
    int cb[8];
    int intr;

    cb[0] = MPEG_CB_STOP_DMA;
    dispatch_mpeg_callback(mp->mpeg, cb);
    wait_ipu_idle(mp);
    *(volatile int *)IPU_COMMAND = 0;
    wait_ipu_idle(mp);
    intr = disable_interrupts();
    *(volatile int *)DMA_TO_IPU_ADDRESS = addr & 0x0FFFFFFF;
    *(volatile int *)DMA_TO_IPU_COUNT = 4;
    *(volatile int *)DMA_TO_IPU_CONTROL = 0x101;
    if (intr != 0) {
        enable_interrupts();
    }
    send_ipu_command(mp, cmd);
    wait_ipu_idle(mp);
    cb[0] = MPEG_CB_RESTART_DMA;
    dispatch_mpeg_callback(mp->mpeg, cb);
}

extern char unsupported_chroma_format_message[];
extern char unsupported_profile_level_message[];

/*
 * _sequenceExtension (libmpeg.a:init.o): ISO/IEC 13818-2 6.2.2.3
 * sequence_extension(), matching mpeg2decode's gethdr.c almost line for
 * line but reading two combined bitfields with _nextBit: a 28-bit
 * fetch covers profile_and_level_indication(8) + progressive_sequence(1)
 * + chroma_format(2) + horizontal_size_extension(2) +
 * vertical_size_extension(2) + bit_rate_extension(12) + marker_bit(1); a
 * 16-bit fetch covers vbv_buffer_size_extension(8) + low_delay(1) +
 * frame_rate_extension_n(2) + frame_rate_extension_d(5) (the last three
 * read and dropped). chroma_format must be 1 (4:2:0) and
 * profile_and_level_indication one of three literal bytes (0x48/0x58/
 * 0x44); either failing reports through _Error. Ends by folding
 * the extension bits into sequenceHeader's fields exactly as the
 * reference decoder's
 * `horizontal_size = (horizontal_size_extension<<12) | (horizontal_size&0xfff)`
 * et al.
 */
void _sequenceExtension(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    unsigned int v1, v2;
    unsigned int chroma_format, h_ext, v_ext, bitrate_ext;
    unsigned int progressive, profile, vbv_ext;

    s->is_mpeg2 = 1;
    ipu_set_mpeg1(0);

    v1 = _nextBit(s, 28);
    bitrate_ext = (v1 >> 1) & 0xFFF;
    chroma_format = (v1 >> 17) & 3;
    v_ext = (v1 >> 13) & 3;
    h_ext = (v1 >> 15) & 3;

    s->chroma_format = chroma_format;
    if (chroma_format != 1) {
        _Error(s, unsupported_chroma_format_message);
    }

    progressive = (v1 >> 19) & 1;
    s->progressive_sequence = progressive;
    profile = v1 >> 20;

    v2 = _nextBit(s, 16);
    vbv_ext = v2 >> 8;

    if (profile != 0x48 && profile != 0x58 && profile != 0x44) {
        _Error(s, unsupported_profile_level_message);
    }

    s->horizontal_size = (h_ext << 12) | (*(int *)&s->horizontal_size & 0xFFF);
    s->vertical_size = (v_ext << 12) | (s->vertical_size & 0xFFF);
    *(int *)&s->bit_rate += bitrate_ext << 18;
    s->vbv_buffer_size += vbv_ext << 10;
}

/*
 * MPEG-2 sequence_display_extension(): video_format (3 bits), then
 * colour_description (1) and, when set, colour_primaries,
 * transfer_characteristics and matrix_coefficients (8 each; the last is
 * kept at +0x144); display_horizontal_size (14) to +0x148, a marker
 * bit, display_vertical_size (14) to +0x14C.
 *
 * Plain C, exact under 2.9-ee. (Under 2.95.3 it needed the marker bit's
 * read to go through a void view of the reader, `func_00128A58_v`: as a
 * value call it reset $v0's readers and the +0x148 store lost the
 * scheduler tie to the next call's argument setup, 8/140.)
 */
void _sequenceDisplayExtension(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;

    _nextBit(s, 3);
    if (_nextBit(s, 1) != 0) {
        _nextBit(s, 8);
        _nextBit(s, 8);
        s->matrix_coefficients = _nextBit(s, 8);
    }
    s->display_horizontal_size = _nextBit(s, 14);
    _nextBit(s, 1);
    s->display_vertical_size = _nextBit(s, 14);
}

extern char mpeg_sequence_scalable_ext_msg[];
extern char mpeg_unknown_extension_msg[];
extern char mpeg_picture_spatial_scalable_ext_msg[];

/* Not supported: reported through _Error. */
void _sequenceScalableExtension(void *decoder) {
    _Error(decoder, mpeg_sequence_scalable_ext_msg);
}

/* An extension the decoder does not know. */
void report_unknown_mpeg_extension(void *decoder) {
    _Error(decoder, mpeg_unknown_extension_msg);
}

/* Not supported: reported through _Error. */
void _pictureSpatialScalableExtension(void *decoder) {
    _Error(decoder, mpeg_picture_spatial_scalable_ext_msg);
}

extern char mpeg_picture_temporal_scalable_ext_msg[];

/* Tail call: arg0 passes straight through, arg1 is &mpeg_picture_temporal_scalable_ext_msg whose
   %lo half retail schedules into the jump's delay slot. */
void _pictureTemporalScalableExtension(void *decoder) {
    _Error(decoder, mpeg_picture_temporal_scalable_ext_msg);
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0012CC6C);
