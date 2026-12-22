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
 * Sony's MPEG library (libmpeg), its outer part: pack.o (sceMpegDemuxPssRing
 * and the stream callbacks: taking a PSS file apart into its video and sound),
 * mpeg.o (sceMpegInit, Create, GetPicture ..., the callback table and the work
 * area) and init.o (the sequence header and the frame buffers). Built with
 * Sony's 2.9-ee like the rest of libmpeg.
 *
 * Users in the game: only the movie player, movie/movie.c and
 * movie/videodec.c (docs/game/movie.md).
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

/* sceMpegDemuxPssRing: takes a stream apart that is in a ring buffer. Each packet goes to the callback of its
   stream, or to the one for all private streams 1. Returns how many bytes are done; a callback that returns 0 stops
   it.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/sdk/dma/sce_mpeg_demux_pss_ring.c, sceMpegDemuxPssRing. */
int sce_mpeg_demux_pss_ring_buffer(struct sceMpeg *mpeg, u8 *start, int size, u8 *bufstart, int bufsize) {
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
    sys = mpeg->sys;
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
                    cont = tbl[i].func(mpeg, &cb, tbl[i].data);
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
                cont = cbfunc(mpeg, &cb, cbdata);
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
int sce_mpeg_add_str_callback(struct sceMpeg *mpeg, int type, int value, MpegCallback func, void *data) {
    MpegCallback old = 0;
    struct MpegDecoder *obj = mpeg->sys;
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
 * _pack_header (pack.o): reads a pack_header() (ISO/IEC 13818-1 2.5.3.3): keeps the clock reference (33 bits, the top
 * one in scr_high), skips the rate and the stuffing bytes, and reads the system header when one follows
 * (start code 0x1BB). Always returns 1. The call of mpeg_system_header has no prototype here because retail passes a
 * second argument that is not used.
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

/* The bits to skip for the parts that the four flags after ESCR_flag say are there: ES_rate (24 bits),
   DSM_trick_mode (8), additional_copy_info (8) and PES_CRC (16). The index is the flags as one number. */
struct PES_TBL {
    unsigned char v[16];
} __attribute__((packed));

/* Parse one MPEG-2 PES packet header from the bit stream into hdr (libmpeg _PES_packet).
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/sdk/library/_PES_packet.c, _PES_packet. */
int mpeg_pes_packet(int context, BitStream *bs, PesHdr *hdr) {
    struct PES_TBL tbl;
    int ctx;
    int escr_flag;
    int len; /* PES_header_data_length */
    int base; /* (int)bs->total, captured before the header fields */
    long now; /* the same stamp, re-read at the sync point */
    int pts_dts_flags;
    int optional_flags; /* the four flags of PES_TBL */
    int extension_flag;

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
        pts_dts_flags = sysbit_get(bs, 2);
        escr_flag = sysbit_get(bs, 1);
        optional_flags = sysbit_get(bs, 4);
        extension_flag = sysbit_get(bs, 1);
        len = sysbit_get(bs, 8);
        base = bs->total;
        if (pts_dts_flags & 2) {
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
        if (pts_dts_flags == 3) {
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
        if (escr_flag == 1) {
            sysbit_get(bs, 48);
        }
        if (optional_flags != 0) {
            sysbit_get(bs, tbl.v[optional_flags]);
        }
        if (extension_flag == 1) {
            int has_private_data;
            int has_pack_header;
            int has_packet_counter;
            int has_buffer_size;
            int has_extension_2;
            has_private_data = sysbit_get(bs, 1);
            has_pack_header = sysbit_get(bs, 1);
            has_packet_counter = sysbit_get(bs, 1);
            has_buffer_size = sysbit_get(bs, 1);
            sysbit_get(bs, 3);
            has_extension_2 = sysbit_get(bs, 1);
            if (has_private_data == extension_flag) {
                sysbit_get(bs, 48);
                sysbit_get(bs, 48);
                sysbit_get(bs, 32);
            }
            if (has_pack_header == extension_flag) {
                _Error_a(ctx, invalid_pack_header_field_message);
                return 0;
            }
            if (has_packet_counter == extension_flag) {
                sysbit_get(bs, 16);
            }
            if (has_buffer_size == extension_flag) {
                sysbit_get(bs, 16);
            }
            if (has_extension_2 == extension_flag) {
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
 * sceMpegInit (mpeg.o): stops the two DMA channels of the IPU, with interrupts off and all DMA held meanwhile
 * (D_ENABLEW bit 16), clears their counts and sets up the IPU.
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

/* memset returns its pointer here, as in the C library. */
extern void *libc_memset(void *, int, unsigned int);
extern char mpeg_work_area_too_small_message[];
extern void mpeg_work_area_init(struct MpegWorkArea *, int, int);
extern unsigned int reserve_aligned_buffer_space(void *, struct MpegWorkArea *, unsigned int, unsigned int);
extern void mpeg_clear_once(void *);

extern int sce_mpeg_clear_ref_buff(void *);
extern void mpeg_work_area_set_mark(struct MpegWorkArea *);

/*
 * sceMpegCreate (mpeg.o): puts a decoder in the caller's WORKAREA: the MpegDecoder first, a small heap after it. Less
 * than 0x10C0 usable bytes is an error, and returns 0. Takes room for the stream callbacks from the heap, sets the
 * callbacks that stop and restart the IPU's DMA, clears the decoder and points ref_images at the nine picture
 * records. The success path ends without a return, as in retail.
 */
int sce_mpeg_create(void *mpeg_arg, void *workarea, int size) {
    struct sceMpeg *mpeg = (struct sceMpeg *)mpeg_arg;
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
    mpeg->sys = decoder;
    avail -= MPEG_DECODER_SIZE;
    mpeg_work_area_init(heap, (int)decoder + MPEG_DECODER_SIZE, (int)avail);
    neg1 = -1;

    mpeg->width = 0;
    mpeg->height = 0;
    mpeg->frameCount = 0;
    mpeg->pts = -1;
    mpeg->dts = -1;
    mpeg->flags = 0;
    mpeg->pts2nd = -1;
    mpeg->dts2nd = -1;
    mpeg->flags2nd = 0;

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
    decoder->unk_E8 = 0;
    decoder->replacement_pts_state = 0;
    decoder->handlers[MPEG_CB_ERROR].func = 0;
    decoder->handlers[MPEG_CB_NODATA].func = 0;
    decoder->handlers[MPEG_CB_BACKGROUND].func = 0;
    decoder->handlers[MPEG_CB_TIME_STAMP].func = 0;
    decoder->handlers[MPEG_CB_STREAM].func = 0;
    decoder->replacement_pts = -1;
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
    decoder->mpeg = mpeg;
    decoder->csc_output = 1;

    mpeg_clear_once(decoder);
    sce_mpeg_reset(mpeg);
    sce_mpeg_clear_ref_buff(mpeg);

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

/* sceMpegGetPicture: decodes the next picture to ADDR (through its uncached address), where there is room for
   MAX_BLOCKS macroblocks. */
int sce_mpeg_get_picture(struct sceMpeg *mpeg, unsigned int addr, int max_blocks) {
    struct MpegDecoder *decoder = mpeg->sys;

    decoder->csc_output = 1;
    decoder->out_addr = (addr & PHYSICAL_ADDRESS) | UNCACHED_SEGMENT;
    decoder->out_max_size = max_blocks;
    decoder->out_max_height = 0;
    decoder->out_max_width = 0;
    return mpeg_getpic(mpeg);
}

LINKER_REMNANT("asm/remnants/core_text", func_0012BB78);

/* Is the movie over? */
int sce_mpeg_is_end(struct sceMpeg *mpeg) {
    return mpeg->sys->is_end;
}

/* Has the decoder no picture left to show? */
int sce_mpeg_is_ref_buff_empty(struct sceMpeg *mpeg) {
    return mpeg->sys->held_pictures == 0;
}

extern void mpeg_clear_each(void *);
extern void mpeg_set_mpeg1_mode(struct MpegDecoder *decoder);

/* sceMpegReset (mpeg.o): starts over for a new stream: no picture held, no time stamp, the IPU stopped, MPEG-1 until an
   extension says otherwise. */
void sce_mpeg_reset(void *mpeg_arg) {
    struct sceMpeg *mpeg = (struct sceMpeg *)mpeg_arg;
    struct MpegDecoder *inner = mpeg->sys;

    inner->is_end = 0;
    inner->held_pictures = 0;
    inner->started = 0;
    mpeg->frameCount = 0;
    inner->frame_base = 0;
    inner->last_pts = -1;
    mpeg_clear_each(inner);
    inner->frame_count = 0;
    mpeg_set_mpeg1_mode(inner);
}

/* sceMpegClearRefBuff: marks the reference pictures (frames and fields) as not decoded. */
int sce_mpeg_clear_ref_buff(void *mpeg) {
    struct MpegDecoder *decoder = ((struct sceMpeg *)mpeg)->sys;
    struct MpegRefImage *image;
    image = decoder->ref_images[0];
    if (image != 0)
        image->status = 0;
    image = decoder->ref_images[4];
    if (image != 0)
        image->status = 0;
    image = decoder->ref_images[8];
    if (image != 0)
        image->status = 0;
    image = decoder->ref_images[1];
    if (image != 0)
        image->status = 0;
    image = decoder->ref_images[5];
    if (image != 0)
        image->status = 0;
    image = decoder->ref_images[9];
    if (image != 0)
        image->status = 0;
    return 1;
}


/* sceMpegAddCallback: sets the callback for event TYPE (an MPEG_CB_ number) and returns the old one. */
int sce_mpeg_add_callback(void *mpeg, int type, int callback, int callback_data) {
    struct MpegDecoder *decoder = ((struct sceMpeg *)mpeg)->sys;
    MpegCallback old;
    decoder->handlers[type].data = (void *)callback_data;
    old = decoder->handlers[type].func;
    decoder->handlers[type].func = (MpegCallback)callback;
    return (int)old;
}

/* Runs the callback for the event in *CALLBACK_DATA (its first word is the type) and returns its result, 0 when there
   is none. The table is indexed anew for each use, as in retail. */
void *dispatch_mpeg_callback(void *mpeg, int *callback_data) {
    int ret = 0;
    if (mpeg != 0) {
        struct MpegDecoder *decoder = ((struct sceMpeg *)mpeg)->sys;
        if (decoder != 0) {
            if (decoder->handlers[*callback_data].func != 0) {
                ret =
                    decoder->handlers[*callback_data].func(mpeg, callback_data, decoder->handlers[*callback_data].data);
            }
        }
    }
    return (void *)ret;
}

/* Runs the callback for "the IPU has no data". Every wait for the IPU does this after 5001 looks, so that the movie
   player can send more. */
void dispatch_mpeg_cb_nodata(int mpeg) {
    int local[8];
    local[0] = MPEG_CB_NODATA;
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

/* Takes SIZE bytes, aligned, from the work area. When there is no room it reports an error, takes nothing and returns
   0. */
unsigned int reserve_aligned_buffer_space(void *decoder, struct MpegWorkArea *heap, unsigned int size,
                                          unsigned int align) {
    unsigned int aligned;
    unsigned int end;

    aligned = ((heap->used + align - 1) / align) * align;
    end = aligned + size;
    if (heap->base + heap->size >= end) {
        heap->used = end;
        return aligned;
    }
    _Error(decoder, work_area_too_small_message);
    return 0;
}

extern int mpeg_flush_last_frame(void *);
extern int mpeg_decode_or_skip(void *, int, int);
/* _errMessage is called without a prototype here, with the value that "%08x" shows. */
extern void _errMessage();
extern char image_buffer_alignment_error_format[];

/*
 * _getpic (mpeg.o): decodes until one picture is ready for the caller. The buffer for it must be 64-byte aligned, else
 * -1. Reads the headers up to the next picture and decodes or skips it by its type: I, P and B pictures each have a
 * count since the last I picture and a limit (i_max, p_max, b_max; sceMpegSetDecodeMode sets them in the public
 * library). Type 4 is treated as a B picture. At the end of the stream it shows the last picture held and sets is_end.
 * Returns 1.
 */
int mpeg_getpic(void *mpeg_arg) {
    int pictureType = 1;
    int lastResult = 0;
    struct sceMpeg *mpeg = (struct sceMpeg *)((char *)mpeg_arg);
    struct MpegDecoder *inner = mpeg->sys;

    inner->is_end = 0;
    if ((inner->out_addr & 63) != 0) { /* not 64-byte aligned */
        _errMessage(inner, image_buffer_alignment_error_format, inner->out_addr);
        return -1;
    }
    inner->picture_shown = 0;

    do {
        if (lastResult != -1) {
            for (;;) {
                pictureType = mpeg_next_header(inner);
                if (pictureType == MPEG_PICTURE_NONE)
                    break;
                if (inner->picture_structure == inner->first_picture_structure)
                    break;
                if (inner->is_mpeg2 == 0)
                    break;
            }
        }

        switch (pictureType) {
            case MPEG_PICTURE_NONE:
                mpeg_flush_last_frame(mpeg);
                inner->is_end = 1;
                break;
            case MPEG_PICTURE_I:
                inner->b_count = 0;
                inner->p_count = 0;
                inner->i_count = 0;
                lastResult = mpeg_decode_or_skip(mpeg, 0, inner->i_max);
                inner->i_count = inner->i_count + 1;
                break;
            case MPEG_PICTURE_P:
                lastResult = mpeg_decode_or_skip(mpeg, inner->p_count, inner->p_max);
                inner->p_count = inner->p_count + 1;
                break;
            case MPEG_PICTURE_B:
            case MPEG_PICTURE_D:
                lastResult = mpeg_decode_or_skip(mpeg, inner->b_count, inner->b_max);
                inner->b_count = inner->b_count + 1;
                break;
        }

        if (inner->picture_shown != 0) {
            return 1;
        }
    } while (inner->is_end == 0);

    return 1;
}

/* _decodeOrSkipFrame (libmpeg): sibling of mpeg_decode_or_skip_field
   (_decodeOrSkipField), for the frame-picture path. Adapted from
   Lombyte's project (GPL-3.0) for PAL. */
int mpeg_decode_or_skip_frame(void *mpeg_arg, int count, int max_count) {
    struct sceMpeg *mpeg = (struct sceMpeg *)mpeg_arg;
    struct MpegDecoder *decoder = mpeg->sys;
    int skipped = 0;
    int decoded;
    int ret;

    if (max_count == -1 || count < max_count) {
        if (decoder->started == 0) {
            mpeg->frameCount = 0;
            decoder->started = 1;
        }
        if (mpeg_update_ref_image(decoder, 0) == 0) {
            decoded = 0;
        } else {
            decoded = 0;
            decoded = mpeg_dec_picture(decoder) != decoded;
        }
        ret = decoded;
    } else {
        skipped = 1;
        ret = mpeg_update_ref_image(decoder, 0);
        dispatch_mpeg_cb_nodata((int)mpeg);
    }
    mpeg_output_frame(decoder, decoder->frame_count, decoder->held_pictures);
    if (decoder->picture_structure != MPEG_FRAME_PICTURE && skipped == 0) {
        decoder->second_field = (decoder->second_field == 0);
    }
    mpeg->frameCount = decoder->frame_count - decoder->frame_base;
    if (decoder->second_field == 0) {
        decoder->frame_count = decoder->frame_count + 1;
        decoder->held_pictures = decoder->held_pictures + 1;
    }
    return ret;
}

extern int mpeg_decode_or_skip_field(void *, int, int);
extern int mpeg_decode_or_skip_frame(void *, int, int);

/* Decodes or skips a picture: one coded as a frame (picture_structure 3) or as a field. */
int mpeg_decode_or_skip(void *mpeg, int count, int max_count) {
    struct MpegDecoder *inner = ((struct sceMpeg *)mpeg)->sys;
    if (inner->picture_structure != MPEG_FRAME_PICTURE) {
        return mpeg_decode_or_skip_field(mpeg, count, max_count);
    } else {
        return mpeg_decode_or_skip_frame(mpeg, count, max_count);
    }
}

/* _decodeOrSkipField (libmpeg): a picture that comes as two fields. Decodes both, or skips them once count has reached
   max_count (-1: no limit). Returns 1 when the second one was decoded, 0 when not, and -1 when the next picture is not
   the other field.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
int mpeg_decode_or_skip_field(void *handle, int count, int max_count) {
    struct sceMpeg *mpeg = handle;
    struct MpegDecoder *decoder;
    int decode;
    unsigned int refs_good;
    int other_field;
    long result;
    int ret;
    int can_decode;
    decode = 0;
    decoder = mpeg->sys;
    decoder->second_field = 0;
    if ((max_count == (-1)) || (count < max_count)) {
        decode = 1;
    }
    if (decoder->started == 0) {
        mpeg->frameCount = 0;
        decoder->started = 1;
    }
    result = mpeg_update_ref_image(decoder, 0);
    if ((result != 0) && (decode != 0)) {
        mpeg_dec_picture(decoder);
    }
    decoder->second_field = 1;
    result = mpeg_next_header(decoder);
    if (result == 0) {
        mpeg_flush_last_frame(mpeg);
        decoder->is_end = 1;
        return 0;
    }
    other_field = 2;
    if (decoder->first_picture_structure != MPEG_TOP_FIELD) {
        other_field = 1;
    }
    if (decoder->picture_structure != other_field) {
        return -1;
    }
    refs_good = mpeg_update_ref_image(decoder, 1);
    can_decode = 0;
    if (refs_good != 0) {
        can_decode = 1;
    }
    ret = 0;
    if (can_decode != 0) {
        if (decode == 0) {
            goto out;
        }
        result = mpeg_dec_picture(decoder);
        if (result != 0) {
            ret = 1;
        }
    }
out:
    mpeg_output_frame(decoder, decoder->frame_count, decoder->held_pictures);

    decoder->second_field = 0;
    mpeg->frameCount = decoder->frame_count - decoder->frame_base;
    decoder->frame_count = decoder->frame_count + 1;
    decoder->held_pictures = decoder->held_pictures + 1;
    if (decode == 0) {
        dispatch_mpeg_cb_nodata((int)mpeg);
    }
    return ret;
}

extern void mpeg_last_frame(struct MpegDecoder *);

/* _flushLastFrame (assumed name): shows the picture that is still held at the end of the stream, once. Returns 1 when
   there was one. */
int mpeg_flush_last_frame(void *mpeg_arg) {
    struct sceMpeg *mpeg = (struct sceMpeg *)mpeg_arg;
    struct MpegDecoder *inner = mpeg->sys;
    int ret = 0;

    if (inner->held_pictures != 0 && inner->started != 0) {
        mpeg_last_frame(inner);
        mpeg->frameCount = inner->frame_count - inner->frame_base;
        inner->held_pictures = 0;
        ret = 1;
    }
    return ret;
}

/* The stream is MPEG-1, until a sequence extension says that it is MPEG-2. */
void mpeg_set_mpeg1_mode(struct MpegDecoder *decoder) {
    decoder->is_mpeg2 = 0;
    ipu_set_mpeg1(1);
}

extern s32 _Error_lf(struct MpegDecoder *, u8 *, s32) __asm__("func_0012C468");
extern s32 _dispRefImage(struct MpegDecoder *, void *, s32);
extern s32 _dispRefImageField_lf(struct MpegDecoder *, void *, void *, s32) __asm__("func_00129F40");
extern u8 missing_second_field_message[];

/* _lastFrame (libmpeg): at the end of the stream, shows the newer reference picture, as a frame or as two fields, with
   the number frame_count - 1. When the second field of a picture is still missing it reports an error instead.
   Adapted from Lombyte's project (GPL-3.0): src/sdk/library/_lastFrame.c, _lastFrame. */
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
 * _clearOnce (init.o): places the two macroblock buffers in the scratchpad (0x70000000 and 0x70001B00), each with the
 * place for the IPU's output behind it, and sets the IPU to MPEG-1. The decoder fills one while it works on the other.
 * A is set before the call, as in retail.
 */
void mpeg_clear_once(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int a = 0x70000000;

    ipu_set_mpeg1(1);
    decoder->mb_buf[0].spr_base = a;
    decoder->mb_buf[0].ipu_out = 0x70001800;
    decoder->mb_buf[1].spr_base = 0x70001B00;
    decoder->mb_buf[1].ipu_out = 0x70003300;
    decoder->mb_buf_index = 0;
}

/*
 * _clearEach (init.o): stops the DMA from the IPU, to the IPU and to the scratchpad, with interrupts off and all DMA
 * held meanwhile, resets the IPU and waits for it.
 */
void mpeg_clear_each(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int r;

    decoder->ipu_cmd_status = 1;
    decoder->dc_reset = 0;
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
    sce_ipu_sync(IPU_SYNC_WAITS, 0);
}

extern char mpeg_error_format[];
/* scePrintf is called without a prototype here. */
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
void _Error(void *decoder_arg, void *message) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    void *mpeg = decoder->mpeg;
    /* the null test of decoder_arg is retail's, after it has already dereferenced
       decoder_arg -- one of the "dead-looking guards" that must be written out */
    if (mpeg != 0 && decoder_arg != 0 && decoder->handlers[MPEG_CB_ERROR].func != 0) {
        int event[4];
        event[0] = MPEG_CB_ERROR;
        event[1] = (int)message;
        dispatch_mpeg_callback(mpeg, event);
    } else {
        mpeg_print_error(message);
    }
}

/* Sets the size of a picture in pixels and in macroblocks of 16 x 16. */
int mpeg_set_frame_size(void *ref_image, int frame_width, int frame_height) {
    struct MpegRefImage *image = (struct MpegRefImage *)((char *)ref_image);
    image->width = frame_width;
    image->height = frame_height;
    image->mb_width = frame_width >> 4;
    image->mb_height = frame_height >> 4;
    return 1;
}

extern char vertical_size_limit_error_message[];

extern void mpeg_set_default_qm(void *, int, int);
extern char default_intra_quantiser_matrix[];
extern char default_non_intra_quantiser_matrix[];

extern void mpeg_init_seq(void *);

/*
 * _sequenceHeader (init.o): reads a sequence_header() (ISO/IEC 13818-2 6.2.2.1): the size, the bit rate and the buffer
 * size are kept, the aspect ratio and the frame rate are not. A height of 2801 or more is an error. The IPU takes the
 * quantiser matrices straight from the stream when they are there, else the default ones are sent to it. Ends with the
 * extensions, and _initSeq for the frame buffers.
 */
void _sequenceHeader(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    unsigned int v;
    int mid;
    unsigned int flag;

    decoder->first_picture_structure = 0;

    v = _nextBit(decoder, 32);
    decoder->horizontal_size = v >> 20;
    mid = (v >> 8) & 0xFFF;
    decoder->vertical_size = mid;
    if (mid >= 2801) {
        _Error(decoder, vertical_size_limit_error_message);
    }

    v = _nextBit(decoder, 30);
    decoder->bit_rate = v >> 12;
    decoder->vbv_buffer_size = (v >> 1) & 0x3FF;

    flag = _nextBit(decoder, 1);
    decoder->load_intra_quantiser_matrix = flag;
    if (flag != 0) {
        wait_ipu_idle(decoder);
        send_ipu_command(decoder, IPU_SETIQ_INTRA);
        wait_ipu_idle(decoder);
    } else {
        mpeg_set_default_qm(decoder, IPU_SETIQ_INTRA, (int)default_intra_quantiser_matrix);
    }

    flag = _nextBit(decoder, 1);
    decoder->load_non_intra_quantiser_matrix = flag;
    if (flag != 0) {
        wait_ipu_idle(decoder);
        send_ipu_command(decoder, IPU_SETIQ_NON_INTRA);
        wait_ipu_idle(decoder);
    } else {
        mpeg_set_default_qm(decoder, IPU_SETIQ_NON_INTRA, (int)default_non_intra_quantiser_matrix);
    }

    _extensionAndUserData(decoder);
    mpeg_init_seq(*(void **)&decoder->mpeg);
}

/* _initSeq: after a sequence header, works out the size in macroblocks and, when it changed, sets up the frame
   buffers and the reference pictures again. */
void mpeg_init_seq(void *mpeg_arg) {
    extern void mpeg_init_ref_image_addrs(unsigned int *, unsigned int *, unsigned int *, unsigned int *,
                                          unsigned int *, unsigned int *, unsigned int *, unsigned int *,
                                          unsigned int *, int, int, int, int, int);
    struct sceMpeg *mpeg = (struct sceMpeg *)mpeg_arg;
    struct MpegDecoder *decoder = mpeg->sys;
    int f = decoder->is_mpeg2;
    int h, mbw, mbh;
    unsigned int n, t;
    unsigned int *q0, *q1, *q2, *q3, *q4, *q5, *q6, *q7, *q8;

    if (f == 0) {
        decoder->picture_structure = MPEG_FRAME_PICTURE;
        decoder->progressive_sequence = 1;
        decoder->chroma_format = 1;
        decoder->progressive_frame = 1;
        decoder->frame_pred_frame_dct = 1;
        decoder->matrix_coefficients = 5;
    }
    decoder->mb_width = (*(int *)&decoder->horizontal_size + 15) >> 4;
    if (f != 0 && decoder->progressive_sequence == 0)
        h = ((decoder->vertical_size + 31) >> 5) << 1;
    else
        h = (decoder->vertical_size + 15) >> 4;
    decoder->mb_height = h;
    mbh = h << 4;
    mbw = decoder->mb_width << 4;
    {
        unsigned int *p;
        if (mbw != mpeg->width) {
            p = (unsigned int *)&decoder->ref_image_store[8];
        } else {
            if (mbh == mpeg->height)
                return;
            p = (unsigned int *)&decoder->ref_image_store[8];
        }
        mpeg->width = mbw;
        mpeg->height = mbh;
        if ((mbw & 0xF) && (mbw & 0xE))
            p = q8;
        q8 = p;
        t = mbh * 384; /* bytes of a macroblock: six 8x8 blocks */
        q0 = (unsigned int *)&decoder->ref_image_store[0];
        q1 = (unsigned int *)&decoder->ref_image_store[1];
        q2 = (unsigned int *)&decoder->ref_image_store[2];
        q3 = (unsigned int *)&decoder->ref_image_store[3];
        q4 = (unsigned int *)&decoder->ref_image_store[4];
        q5 = (unsigned int *)&decoder->ref_image_store[5];
        q6 = (unsigned int *)&decoder->ref_image_store[6];
        q7 = (unsigned int *)&decoder->ref_image_store[7];
        n = (mbw * t) >> 8;
        mpeg_work_area_reset_to_mark(&decoder->heap);
        decoder->frame_buffers[0] = reserve_aligned_buffer_space(decoder, &decoder->heap, n, 64);
        decoder->frame_buffers[1] = reserve_aligned_buffer_space(decoder, &decoder->heap, n, 64);
        decoder->frame_buffers[2] = reserve_aligned_buffer_space(decoder, &decoder->heap, n, 64);
        mpeg_init_ref_image_addrs(q0, q1, q2, q3, q4, q5, q6, q7, q8, decoder->frame_buffers[0],
                                  decoder->frame_buffers[1], decoder->frame_buffers[2], mbw, mbh);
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
    unsigned int x = (a & PHYSICAL_ADDRESS) | UNCACHED_SEGMENT;
    unsigned int y = (b & PHYSICAL_ADDRESS) | UNCACHED_SEGMENT;
    unsigned int z = (c & PHYSICAL_ADDRESS) | UNCACHED_SEGMENT;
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
    *o6 = (s6 & PHYSICAL_ADDRESS) | UNCACHED_SEGMENT;
    *o7 = (s7 & PHYSICAL_ADDRESS) | UNCACHED_SEGMENT;
    *o8 = (s8 & PHYSICAL_ADDRESS) | UNCACHED_SEGMENT;
}

/* _setDefaultQM: sends the default quantiser matrix at ADDR to the IPU with command CMD. The movie player's DMA to the
   IPU has to stop meanwhile (MPEG_CB_STOP_DMA) and goes on afterwards (MPEG_CB_RESTART_DMA). Adapted from
   Lombyte's project (GPL-3.0) for PAL. */
void mpeg_set_default_qm(void *decoder_arg, int cmd, int addr) {
    struct MpegDecoder *decoder = decoder_arg;
    int cb[8];
    int intr;

    cb[0] = MPEG_CB_STOP_DMA;
    dispatch_mpeg_callback(decoder->mpeg, cb);
    wait_ipu_idle(decoder);
    *(volatile int *)IPU_COMMAND = 0;
    wait_ipu_idle(decoder);
    intr = disable_interrupts();
    *(volatile int *)DMA_TO_IPU_ADDRESS = addr & 0x0FFFFFFF;
    *(volatile int *)DMA_TO_IPU_COUNT = 4;
    *(volatile int *)DMA_TO_IPU_CONTROL = 0x101;
    if (intr != 0) {
        enable_interrupts();
    }
    send_ipu_command(decoder, cmd);
    wait_ipu_idle(decoder);
    cb[0] = MPEG_CB_RESTART_DMA;
    dispatch_mpeg_callback(decoder->mpeg, cb);
}

extern char unsupported_chroma_format_message[];
extern char unsupported_profile_level_message[];

/*
 * _sequenceExtension (init.o): reads a sequence_extension() (ISO/IEC 13818-2 6.2.2.3): the stream is MPEG-2. Adds the
 * high bits of the size, the bit rate and the buffer size to those of the sequence header. The colour format has to be
 * 4:2:0 and the profile and level one of 0x48, 0x58 and 0x44 (by the standard's table: main profile at main level,
 * simple profile at main level, main profile at high level), else it reports an error.
 */
void _sequenceExtension(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    unsigned int v1, v2;
    unsigned int chroma_format, h_ext, v_ext, bitrate_ext;
    unsigned int progressive, profile, vbv_ext;

    decoder->is_mpeg2 = 1;
    ipu_set_mpeg1(0);

    v1 = _nextBit(decoder, 28);
    bitrate_ext = (v1 >> 1) & 0xFFF;
    chroma_format = (v1 >> 17) & 3;
    v_ext = (v1 >> 13) & 3;
    h_ext = (v1 >> 15) & 3;

    decoder->chroma_format = chroma_format;
    if (chroma_format != 1) {
        _Error(decoder, unsupported_chroma_format_message);
    }

    progressive = (v1 >> 19) & 1;
    decoder->progressive_sequence = progressive;
    profile = v1 >> 20;

    v2 = _nextBit(decoder, 16);
    vbv_ext = v2 >> 8;

    if (profile != 0x48 && profile != 0x58 && profile != 0x44) {
        _Error(decoder, unsupported_profile_level_message);
    }

    decoder->horizontal_size = (h_ext << 12) | (*(int *)&decoder->horizontal_size & 0xFFF);
    decoder->vertical_size = (v_ext << 12) | (decoder->vertical_size & 0xFFF);
    *(int *)&decoder->bit_rate += bitrate_ext << 18;
    decoder->vbv_buffer_size += vbv_ext << 10;
}

/*
 * _sequenceDisplayExtension: reads a sequence_display_extension(): keeps the colour matrix and the size for display;
 * skips the video format and the two other colour fields.
 */
void _sequenceDisplayExtension(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;

    _nextBit(decoder, 3);
    if (_nextBit(decoder, 1) != 0) {
        _nextBit(decoder, 8);
        _nextBit(decoder, 8);
        decoder->matrix_coefficients = _nextBit(decoder, 8);
    }
    decoder->display_horizontal_size = _nextBit(decoder, 14);
    _nextBit(decoder, 1);
    decoder->display_vertical_size = _nextBit(decoder, 14);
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

/* Not supported: reported through _Error. */
void _pictureTemporalScalableExtension(void *decoder) {
    _Error(decoder, mpeg_picture_temporal_scalable_ext_msg);
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0012CC6C);
