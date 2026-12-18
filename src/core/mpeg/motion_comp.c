#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/mpeg/motion_comp.h"
#include "core/mpeg/mpeg.h"
#include "core/mpeg/demux.h"
#include "asm_functions/executable.h"
#include "core/mpeg/csc.h"
#include "structs/dma_regs.h"

/*
 * core_text object 0x125630-0x12A2F0. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's MPEG library (libmpeg): the macroblock/slice/picture decoder
 * ("Invalid macroblock_type code", "slice_start_code out of range", ...)
 * over the IPU (0x10002000 IPU_CMD, 0x10002010 IPU_CTRL). Built with
 * Sony's 2.9-ee like the rest of libmpeg (0012A2F0.c, 0012AC80.c): the IPU
 * wait loops that 2.95.3 hoisted into saved registers (_flushBuf,
 * _peepBit) are 2.9-ee's rematerialised constants.
 */

extern void _errMessage(void *, char *, int);
extern void _getAllRefs(struct MpegDecoder *d, int bx, int by, int mb_type, int motion_type, int pmv[2][2][2],
                        int mvfs[2][2], int *dmvector);
extern void dma_ref_image(void *);
extern char str_mpeg_invalid_motion_type[];

/* Motion-compensate one macroblock (or wait for the intra IDCT) and record its output slot. */
int _motionComp0(void *decoder, int mbAddr, int mbInc, int mbType, int motionType, void *pmv, void *mvfs, void *dmv) {
    struct MpegDecoder *d = (struct MpegDecoder *)decoder;
    int intra;
    int x;
    int y;
    int bx;
    int by;
    struct MpegRefImage *ref;

    intra = mbType & 1;
    y = mbAddr / d->mb_width;
    x = mbAddr % d->mb_width;
    by = y * 16;
    bx = x * 16;
    if (intra) {
        while ((HW_REG(DMA_TO_SPR_CONTROL) >> 8) & 1)
            ;
        d->mb_buf[d->mb_buf_index].predicted = 0;
    } else {
        if ((unsigned int)(motionType - 1) >= 3) {
            _errMessage(d, str_mpeg_invalid_motion_type, motionType);
            d->slice_error = 1;
            return 0;
        }
        _getAllRefs((struct MpegDecoder *)d, bx, by, mbType, motionType, pmv, mvfs, dmv);
        while ((HW_REG(DMA_TO_SPR_CONTROL) >> 8) & 1)
            ;
        dma_ref_image(d);
        d->mb_buf[d->mb_buf_index].predicted = 1;
    }
    if (mbInc == 1 && (mbType & 2)) {
        d->mb_buf[d->mb_buf_index].unk134 = mbInc;
    } else {
        d->mb_buf[d->mb_buf_index].unk134 = 0;
    }
    d->mb_buf[d->mb_buf_index].intra = intra;
    if (d->picture_structure == 3) {
        d->mb_buf[d->mb_buf_index].dest = (int)d->ref_images[2]->data + (x * d->ref_images[2]->mb_height + y) * 0x180;
    } else {
        if (d->picture_structure == 2) {
            ref = d->ref_images[10];
        } else {
            ref = d->ref_images[6];
        }
        d->mb_buf[d->mb_buf_index].dest = (int)ref->data + (x * ref->mb_height + y) * 0x180;
    }
    return 1;
}

extern char str_mpeg_invalid_motion_type_a[];
extern char str_mpeg_invalid_motion_type_b[];
extern char str_mpeg_invalid_motion_type_c[];
extern void _errMessage_r(struct MpegDecoder *d, char *fmt, int code) __asm__("func_0012C430");
extern void dualPrimeVector_r(struct MpegDecoder *d, int dmv[2][2], int *dmvector, int mvx,
                              int mvy) __asm__("func_001275C0");
extern void _getRef0(struct MpegDecoder *d, struct MpegRefImage *ref, int sfield, int dfield, int yofs, int h, int bx,
                     int by, int dx, int dy, int fieldpred, int avg);

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/sdk/library/_getAllRefs.c, _getAllRefs. */
void _getAllRefs(struct MpegDecoder *d, int bx, int by, int mb_type, int motion_type, int pmv[2][2][2], int mvfs[2][2],
                 int *dmvector) {
    int dmv[2][2];
    struct MpegRefImage *refs[2][2];
    int one = 1;
    int avg;
    int currentfield;
    int same = one;

    avg = 0;

    d->mb_buf[d->mb_buf_index].fetch_count = 0;

    if ((mb_type & 8) || d->picture_coding_type == 2) {
        if (d->picture_structure == 3) {
            if (motion_type == 2 || !(mb_type & 8)) {
                _getRef0(d, d->ref_images[0], 0, 0, 0, 16, bx, by, pmv[0][0][0], pmv[0][0][1], 0, 0);
            } else if (motion_type == same) {
                _getRef0(d, d->ref_images[0], mvfs[0][0], 0, 0, 8, bx, by, pmv[0][0][0], pmv[0][0][1] >> 1, same, 0);
                _getRef0(d, d->ref_images[0], mvfs[1][0], 1, 0, 8, bx, by, pmv[1][0][0], pmv[1][0][1] >> 1, same, 0);
            } else if (motion_type == 3) {
                dualPrimeVector_r(d, dmv, dmvector, pmv[0][0][0], pmv[0][0][1] >> 1);
                _getRef0(d, d->ref_images[0], 0, 0, 0, 8, bx, by, pmv[0][0][0], pmv[0][0][1] >> 1, same, 0);
                _getRef0(d, d->ref_images[0], 1, 0, 0, 8, bx, by, dmv[0][0], dmv[0][1], same, one);
                _getRef0(d, d->ref_images[0], 1, 1, 0, 8, bx, by, pmv[0][0][0], pmv[0][0][1] >> 1, same, 0);
                _getRef0(d, d->ref_images[0], 0, 1, 0, 8, bx, by, dmv[1][0], dmv[1][1], same, one);
            } else {
                _errMessage_r(d, str_mpeg_invalid_motion_type_a, motion_type);
            }
        } else {
            currentfield = d->picture_structure == 2;
            /* Keep the retail stack order: two field choices per reference set. */
            refs[0][0] = d->ref_images[4];
            refs[0][1] = d->ref_images[8];
            refs[1][0] = d->ref_images[5];
            refs[1][1] = d->ref_images[9];
            one = 2;
            same = 0;
            if (d->picture_coding_type == one && d->second_field) {
                same = currentfield != mvfs[0][0];
            }
            if (motion_type == 1 || !(mb_type & 8)) {
                _getRef0(d, refs[same][mvfs[0][0]], 0, 0, 0, 16, bx, by, pmv[0][0][0], pmv[0][0][1], 0, 0);
            } else if (motion_type == 2) {
                _getRef0(d, refs[same][mvfs[0][0]], 0, 0, 0, 8, bx, by, pmv[0][0][0], pmv[0][0][1], 0, 0);
                same = d->picture_coding_type == motion_type && d->second_field && currentfield != mvfs[1][0];
                _getRef0(d, refs[same][mvfs[1][0]], 0, 0, 8, 8, bx, by, pmv[1][0][0], pmv[1][0][1], 0, 0);
            } else if (motion_type == 3) {
                same = d->second_field ? motion_type - 2 : 0;
                dualPrimeVector_r(d, dmv, dmvector, pmv[0][0][0], pmv[0][0][1]);
                _getRef0(d, refs[0][currentfield], 0, 0, 0, 16, bx, by, pmv[0][0][0], pmv[0][0][1], 0, 0);
                _getRef0(d, refs[same][!currentfield], 0, 0, 0, 16, bx, by, dmv[0][0], dmv[0][1], 0, 1);
            } else {
                _errMessage_r(d, str_mpeg_invalid_motion_type_b, motion_type);
            }
        }
        avg = 1;
    }

    if (mb_type & 4) {
        if (d->picture_structure == 3) {
            same = 1;
            if (motion_type == 2) {
                _getRef0(d, d->ref_images[1], 0, 0, 0, 16, bx, by, pmv[0][1][0], pmv[0][1][1], 0, avg);
            } else {
                _getRef0(d, d->ref_images[1], mvfs[0][1], 0, 0, 8, bx, by, pmv[0][1][0], pmv[0][1][1] >> 1, same, avg);
                _getRef0(d, d->ref_images[1], mvfs[1][1], 1, 0, 8, bx, by, pmv[1][1][0], pmv[1][1][1] >> 1, same, avg);
            }
        } else if (motion_type == 1) {
            _getRef0(d, mvfs[0][1] ? d->ref_images[9] : d->ref_images[5], 0, 0, 0, 16, bx, by, pmv[0][1][0],
                     pmv[0][1][1], 0, avg);
        } else if (motion_type == 2) {
            _getRef0(d, mvfs[0][1] ? d->ref_images[9] : d->ref_images[5], 0, 0, 0, 8, bx, by, pmv[0][1][0],
                     pmv[0][1][1], 0, avg);
            _getRef0(d, mvfs[1][1] ? d->ref_images[9] : d->ref_images[5], 0, 0, 8, 8, bx, by, pmv[1][1][0],
                     pmv[1][1][1], 0, avg);
        } else {
            _errMessage_r(d, str_mpeg_invalid_motion_type_c, motion_type);
        }
    }
}

extern MpegMcFunc mpeg_luma_mc_functions[];
extern MpegMcFunc mpeg_chroma_mc_functions[];

/* Fetches the reference block of one prediction (luma, then both chroma) from REF into the macroblock buffer for the
   IPU, averaging with what is there when AVG is set. */
void _getRef0(struct MpegDecoder *d, struct MpegRefImage *ref, int sfield, int dfield, int yofs, int h, int bx, int by,
              int dx, int dy, int fieldpred, int avg) {
    struct MpegMcFetch *fl;
    struct MpegMcFetch *fc;
    u8 *mc;
    int n, x, y, mbx, mby, ly, lx, v, base, code, mb;
    int cmvx, cmvy, ch, cmbx, cmby;
    int xh, yh, cyo, o0, o1;
    u8 *data;

    n = d->mb_buf[d->mb_buf_index].fetch_count;
    mc = d->mc_work;
    fl = &d->mb_buf[d->mb_buf_index].luma[n];
    fc = &d->mb_buf[d->mb_buf_index].chroma[n];

    x = (dx >> 1) + bx;
    if (fieldpred) {
        y = ((dy >> 1) << 1) + yofs + (by + sfield);
    } else {
        y = (dy >> 1) + yofs + (by + sfield);
    }
    mbx = x >> 4;
    mby = y >> 4;
    mb = mbx * ref->mb_height + mby;
    fl->x = x - (mbx << 4);
    fl->addr = mc + ((dfield + yofs) << 5);
    ly = y - (mby << 4);
    yh = dy & 1;
    xh = dx & 1;
    if (yh) {
        if (ly + (h << fieldpred) >= 16) {
            v = (16 >> fieldpred) - (ly >> fieldpred) - 1;
            fl->n0 = v;
            fl->n1 = h - v;
        } else {
            fl->n0 = h;
            fl->n1 = 0;
        }
    } else {
        if (ly + (h << fieldpred) >= 17) {
            v = (16 >> fieldpred) - (ly >> fieldpred);
            fl->n0 = v;
            fl->n1 = h - v;
        } else {
            fl->n0 = h;
            fl->n1 = 0;
        }
    }
    base = d->mb_buf[d->mb_buf_index].spr_base + n * 0x600;
    cmvx = dx / 2;
    o0 = ly << 4;
    fl->p0 = (u8 *)(base + o0);
    o1 = o0 + 0x300;
    fl->p1 = (u8 *)(base + o1);
    fl->step = 16 << fieldpred;
    cmvy = dy / 2;
    code = (avg << 2) | (xh << 1) | yh;

    ch = h >> 1;
    x = (cmvx >> 1) + (bx >> 1);
    cyo = yofs >> 1;
    if (fieldpred) {
        y = ((cmvy >> 1) << 1) + cyo + ((by >> 1) + sfield);
    } else {
        y = (cmvy >> 1) + cyo + ((by >> 1) + sfield);
    }
    cmby = y >> 3;
    cmbx = x >> 3;
    xh = cmvx & 1;
    yh = cmvy & 1;
    fc->x = x - (cmbx << 3);
    fc->addr = mc + (((dfield + cyo) << 4) + 0x200);
    ly = y - (cmby << 3);
    if (yh) {
        if (ly + (ch << fieldpred) >= 8) {
            v = (8 >> fieldpred) - (ly >> fieldpred) - 1;
            fc->n0 = v;
            fc->n1 = ch - v;
        } else {
            fc->n0 = ch;
            fc->n1 = 0;
        }
    } else {
        if (ly + (ch << fieldpred) >= 9) {
            v = (8 >> fieldpred) - (ly >> fieldpred);
            fc->n0 = v;
            fc->n1 = ch - v;
        } else {
            fc->n0 = ch;
            fc->n1 = 0;
        }
    }
    fc->step = 8 << fieldpred;
    d->mb_buf[d->mb_buf_index].luma_func[n] = mpeg_luma_mc_functions[code];
    data = ref->data;
    {
        int c0 = (ly << 3) + 0x100;
        int c1 = (ly << 3) + 0x400;
        u8 *a0 = (u8 *)((((cmbx - mbx) << 1) + (cmby - mby)) * 0x180 + base + c0);
        u8 *a1 = (u8 *)((((cmbx - mbx) << 1) + (cmby - mby)) * 0x180 + base + c1);
        fc->p1 = a1;
        fc->p0 = a0;
    }
    d->mb_buf[d->mb_buf_index].luma_ref[n] = data + mb * 0x180;
    d->mb_buf[d->mb_buf_index].chroma_ref[n] = data + (mb + ref->mb_height) * 0x180;
    d->mb_buf[d->mb_buf_index].chroma_func[n] = mpeg_chroma_mc_functions[(avg << 2) | (xh << 1) | yh];
    d->mb_buf[d->mb_buf_index].fetch_count++;
}

extern char intra_skip_mb_error_message[];

void func_001263A8_r(void *, int idx) __asm__("func_001263A8");

/* Run a channel's per-block callbacks, then hand its buffer to the output routine. */
void func_001263A8_r(void *decoder, int idx) {
    struct MpegDecoder *p = (struct MpegDecoder *)decoder;
    int i;

    if (p->mb_buf[idx].predicted != 0) {
        for (i = 0; i < p->mb_buf[idx].fetch_count; i++) {
            p->mb_buf[idx].luma_func[i](&p->mb_buf[idx].luma[i]);
            p->mb_buf[idx].chroma_func[i](&p->mb_buf[idx].chroma[i]);
        }
    }
    if (p->mb_buf[idx].intra != 0 && p->mb_buf[idx].skipped != 0) {
        _Error(p, intra_skip_mb_error_message);
    }
    if (p->mb_buf[idx].intra != 0) {
        mpeg_clamp_pack_block(p->mb_buf[idx].dest, p->mb_buf[idx].ipu_out);
    } else if (p->mb_buf[idx].skipped != 0) {
        mpeg_clamp_pack_block(p->mb_buf[idx].dest, (int)p->mc_work);
    } else {
        mpeg_add_block_clamp(p->mb_buf[idx].dest, (int)p->mc_work, p->mb_buf[idx].ipu_out);
    }
}

ASM_FUNC("asm/handwritten/core_text", func_001265C8);

ASM_FUNC("asm/handwritten/core_text", func_00126640);

ASM_FUNC("asm/handwritten/core_text", func_001266D8);

ASM_FUNC("asm/handwritten/core_text", func_00126790);

ASM_FUNC("asm/handwritten/core_text", func_00126860);

ASM_FUNC("asm/handwritten/core_text", func_00126910);

ASM_FUNC("asm/handwritten/core_text", func_001269C8);

ASM_FUNC("asm/handwritten/core_text", func_00126AC0);

ASM_FUNC("asm/handwritten/core_text", func_00126BC0);

ASM_FUNC("asm/handwritten/core_text", func_00126C60);

ASM_FUNC("asm/handwritten/core_text", func_00126D10);

ASM_FUNC("asm/handwritten/core_text", func_00126DF0);

ASM_FUNC("asm/handwritten/core_text", func_00126ED8);

ASM_FUNC("asm/handwritten/core_text", func_00126FB0);

ASM_FUNC("asm/handwritten/core_text", func_00127080);

ASM_FUNC("asm/handwritten/core_text", func_001271A0);

ASM_FUNC("asm/handwritten/core_text", func_001272B8);

ASM_FUNC("asm/handwritten/core_text", func_00127318);

/* Sets the MPEG-1 bit of IPU_CTRL. */
void ipu_set_mpeg1(int mpeg1) {
    unsigned int *p = (unsigned int *)IPU_CONTROL;
    *p = (*p & 0xFF7FFFFF) | (mpeg1 << 23);
}

extern char bdec_error_message[];

extern void dispatch_mpeg_callback(int, void *);

#define IPU_CTRL ((volatile unsigned int *)IPU_CONTROL)
#define IPU_BP ((volatile unsigned int *)IPU_POSITION)
#define IPU_TOP ((unsigned long *)IPU_INPUT_TOP)
#define D3_CHCR ((volatile unsigned int *)DMA_TO_IPU_CONTROL)
#define D3_QWC ((volatile unsigned int *)DMA_TO_IPU_COUNT)
#define D4_CHCR ((volatile unsigned int *)DMA_FROM_IPU_CONTROL)
#define D4_QWC ((volatile unsigned int *)DMA_FROM_IPU_COUNT)
#define D_ENABLER ((volatile unsigned int *)DMA_HOLD_READ)
#define D_ENABLEW ((volatile unsigned int *)DMA_HOLD_WRITE)

/* _waitBdecOut (libmpeg). Adapted from Lombyte's project (GPL-3.0) for PAL. */
int _waitBdecOut(void *decoder) {
    struct MpegDecoder *d = (struct MpegDecoder *)decoder;
    int cb1[8];
    int cb2[8];
    int ret;
    int intr;
    unsigned int bp;
    long top;
    unsigned int rest;

    ret = 1;
    wait_ipu_idle(d);
    if (*D4_QWC != 0 && !(*IPU_CTRL & 0x4000)) {
        do {
            if (*D3_QWC == 0 && !(*D3_CHCR & 0x100)) {
                cb1[0] = 1;
                dispatch_mpeg_callback((int)d->mpeg, cb1);
            }
        } while (*D4_QWC != 0 && !(*IPU_CTRL & 0x4000));
    }
    bp = *IPU_BP;
    top = *IPU_TOP;
    d->bit_buffer = top;
    if (top < 0) {
        rest = bp & 0x1F;
        d->bit_count = rest ? 32 - rest : 0;
    } else {
        d->bit_count = 32;
    }
    if (*IPU_CTRL & 0x4000) {
        _Error(d, bdec_error_message);
        cb2[0] = MPEG_CB_STOP_DMA;
        dispatch_mpeg_callback((int)d->mpeg, cb2);
        *(unsigned int *)IPU_CONTROL = 0x40000000; /* IPU_CTRL: reset */
        cb2[0] = MPEG_CB_RESTART_DMA;
        dispatch_mpeg_callback((int)d->mpeg, cb2);
        intr = disable_interrupts();
        *D_ENABLEW = *D_ENABLER | 0x10000;
        *D4_CHCR = 0;
        *D_ENABLEW = *D_ENABLER & ~0x10000;
        if (intr) {
            enable_interrupts();
        }
        ret = 0;
        *D4_QWC = 0;
    }
    return ret;
}

/* ipu_vdec returns a short: its epilogue sign-extends $v0. */
extern short ipu_vdec(int, int);

/* Returns its callee's value: retail keeps the frame and calls, and
   2.9-ee turns a void one-call function into a bare tail jump (8 bytes
   against 28). */
short mpeg_get_dmvector(int decoder) {
    return ipu_vdec(decoder, 3);
}

/* dualPrimeVector (libmpeg.a:mpc.o): ISO/IEC 13818-2 7.6.3.6
 * Dual_Prime_Arithmetic(), matching mpeg2decode reference source
 * (motion.c) line for line. picture_structure and
 * top_field_first come from the bitstream-state struct instead
 * of globals; FRAME_PICTURE == 3, TOP_FIELD == 1 (ISO encoding).
 */
void dualPrimeVector(void *decoder, int DMV[][2], int *dmvector, int mvx, int mvy) {
    struct MpegDecoder *s = (struct MpegDecoder *)((char *)decoder);

    if (s->picture_structure == 3) {
        int top_field_first = s->top_field_first;
        if (top_field_first) {
            DMV[0][0] = ((mvx + (mvx > 0)) >> 1) + dmvector[0];
            DMV[0][1] = ((mvy + (mvy > 0)) >> 1) + dmvector[1] - 1;
            DMV[1][0] = ((3 * mvx + (mvx > 0)) >> 1) + dmvector[0];
            DMV[1][1] = ((3 * mvy + (mvy > 0)) >> 1) + dmvector[1] + 1;
        } else {
            DMV[0][0] = ((3 * mvx + (mvx > 0)) >> 1) + dmvector[0];
            DMV[0][1] = ((3 * mvy + (mvy > 0)) >> 1) + dmvector[1] - 1;
            DMV[1][0] = ((mvx + (mvx > 0)) >> 1) + dmvector[0];
            DMV[1][1] = ((mvy + (mvy > 0)) >> 1) + dmvector[1] + 1;
        }
    } else {
        DMV[0][0] = ((mvx + (mvx > 0)) >> 1) + dmvector[0];
        DMV[0][1] = ((mvy + (mvy > 0)) >> 1) + dmvector[1];
        if (s->picture_structure == 1) {
            DMV[0][1]--;
        } else {
            DMV[0][1]++;
        }
    }
}

extern char str_mpeg_invalid_mb_addr_inc[];
extern int _peepBit(void *, int);
extern void _flushBuf(void *, int);
extern void _errMessage(void *, char *, int);

/* Reads macroblock_address_increment (with escapes and stuffing). Returns 1 on a bad code. */
int mb_address_increment(void *decoder) {
    char *s = (char *)decoder;
    unsigned int code;
    int val = 0;
    int cont;
    int ret;

    do {
        code = ipu_vdec((int)s, 0);
        switch (code) {
            case 35:
                cont = 1;
                val += 33;
                break;
            case 0:
                ret = _peepBit(s, 11);
                if (((struct MpegDecoder *)s)->is_mpeg2 != 0 && ret == 15) {
                    _flushBuf(s, 11);
                    cont = 1;
                } else {
                    _errMessage(s, str_mpeg_invalid_mb_addr_inc, code);
                    ((struct MpegDecoder *)s)->slice_error = 1;
                    return 1;
                }
                break;
            case 34:
                cont = 1;
                break;
            default:
                val += code;
                cont = 0;
                break;
        }
    } while (cont);

    return val;
}

extern char skip_to_next_picture_error_message[];
extern int _slice0(void *, int);
extern int _waitBdecOut(void *);

/* Decodes the slices of one picture, macroblock by macroblock. */
int _pictureData0(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)((char *)decoder);
    int count;
    int ret;

    s->mb_buf_index = 0;
    s->unk814 = 0;

    count = s->mb_width * s->mb_height;
    if (s->picture_structure != 3) {
        count >>= 1;
    }

    do {
        ret = _slice0(s, count);
    } while (ret == 1 || ret == 3);

    wait_ipu_idle(s);
    if (_waitBdecOut(s) == 0) {
        ret = 2;
    }

    while (((HW_REG(DMA_TO_SPR_CONTROL) >> 8) & 1) != 0)
        ;

    if (ret == 0) {
        _doMC(s, (unsigned int)s->mb_buf_index < 1);
    }

    if ((unsigned int)(ret - 1) < 2) {
        _Error(s, skip_to_next_picture_error_message);
    }

    return (unsigned int)ret < 1;
}

extern void next_start_code(void *);
extern int _sliceB(void *);

extern char str_mpeg_slice_start_code_range[];
extern char slice_setup_error_message[];

/* sliceA0 (libmpeg.a:mpc.o): ISO/IEC 13818-2 6.2.4 slice_header(), the hardware-VLC variant. Finds the next start
   code; if it is not a slice_start_code (0x101..0x1AF) it is reported and 2 is returned. Otherwise it runs sliceB and
   mb_address_increment and keeps the increment in *mbIncOut; if that set slice_error, it is reported and 1 is
   returned. Else *mbAddrOut gets the first macroblock address (from the row in the start code and mb_width),
   *mbIncOut becomes 1, dc_reset is set and the PMV are cleared. */
int _sliceA0(void *decoder, int mbCount, int *mbAddrOut, int *mbIncOut, void *pmv) {
    struct MpegDecoder *s = (struct MpegDecoder *)((char *)decoder);
    int *p5 = (int *)pmv;
    unsigned int code;
    int sliceB_result;
    int mbInc;
    int row;

    s->slice_error = 0;
    next_start_code(s);
    code = _peepBit(s, 32);

    if ((unsigned int)(code - 0x101) >= 0xAF) {
        _errMessage(s, str_mpeg_slice_start_code_range, code);
        return 2;
    }

    _flushBuf(s, 0x20);
    sliceB_result = _sliceB(s);
    mbInc = mb_address_increment((char *)s);
    *mbIncOut = mbInc;

    if (s->slice_error != 0) {
        _Error(s, slice_setup_error_message);
        return 1;
    }

    row = (sliceB_result << 7) + (int)(code & 0xFF) - 1;
    *mbAddrOut = row * (s->mb_width) + mbInc - 1;
    *mbIncOut = 1;
    s->dc_reset = 1;
    p5[5] = 0;
    p5[4] = 0;
    p5[1] = 0;
    p5[0] = 0;
    p5[7] = 0;
    p5[6] = 0;
    p5[3] = 0;
    p5[2] = 0;
    return 0;
}

extern int _sliceA0(void *, int, int *, int *, void *);
extern int mb_address_increment(void *);

extern char too_many_macroblocks_error_message[];
extern int _decMB0(void *, int *, int *, int *, void *, void *, void *);
extern int _motionComp0(void *, int, int, int, int, void *, void *, void *);

/* slice0 (libmpeg.a:mpc.o): the per-picture macroblock loop -- sliceA0
 * (_sliceA0) parses the first slice header and starting mb address
 * (local "mbAddr"/"mbInc" pair, plus the zeroed 8-word block-info struct
 * at local0); then while mbAddr < mbCount: waitBdecOut (_waitBdecOut)
 * must succeed; if this macroblock doesn't already have a pending
 * mbAddressIncrement (mbInc==0, i.e. a fresh slice), peek 23 bits looking
 * for the next slice_start_code prefix, and if found read the next
 * mbAddressIncrement (mb_address_increment) -- both faulting through slice_error;
 * decode (decMB0, _decMB0) when mbInc==1, else skip (skipMB0,
 * _skipMB0) the run of skipped macroblocks; run motion compensation
 * (motionComp0, _motionComp0) on the result; for every macroblock after
 * the first, run the previous macroblock's IPU motion-comp dispatch
 * (doMC, _doMC) using the alternating mb_buf_index buffer index before
 * flipping it; advance mbAddr and consume one mbInc, looping until the
 * picture's macroblocks are exhausted (return 0) or a fault (1/2/3)
 * happens along the way.
 */
int _slice0(void *decoder, int mbCount) {
    struct MpegDecoder *s = (struct MpegDecoder *)((char *)decoder);
    int mbAddr = 0;
    int mbInc = 0;
    int local48, local4C, local50;
    int local0[8];
    int scratch20[4];
    int scratch30[4];
    int r;

    r = _sliceA0(s, mbCount, &mbAddr, &mbInc, local0);
    if (r != 0) {
        return r;
    }
    s->slice_error = 0;

    for (;;) {
        int mbIdx;
        char *entry;

        if (!(mbAddr < mbCount)) {
            return 0;
        }

        mbIdx = s->mb_buf_index;
        s->mb_buf[mbIdx].skipped = 0;
        r = _waitBdecOut(s);
        if (r == 0) {
            return 2;
        }

        if (mbInc == 0) {
            int peeked = _peepBit(s, 23);
            if (peeked == 0) {
                s->slice_error = 0;
                return 3;
            }
            if (s->slice_error != 0) {
                s->slice_error = 0;
                return 3;
            }

            mbInc = mb_address_increment((char *)s);
            if (s->slice_error != 0) {
                s->slice_error = 0;
                return 1;
            }
        }

        if (!(mbAddr < mbCount)) {
            _Error(s, too_many_macroblocks_error_message);
            return 2;
        }

        if (mbInc == 1) {
            r = _decMB0(s, &local48, &local4C, &local50, local0, scratch20, scratch30);
            if (r == 0) {
                s->slice_error = 0;
                return 1;
            }
        } else {
            r = _skipMB0((char *)s, local0, &local4C, scratch20, &local48);
            if (r == 0) {
                s->slice_error = 0;
                return 2;
            }
        }

        r = _motionComp0(s, mbAddr, mbInc, local48, local4C, local0, scratch20, scratch30);
        if (r == 0) {
            s->slice_error = 0;
            return 2;
        }

        if (mbAddr != 0) {
            int fault = s->mb_buf_index;
            _doMC(s, fault ^ 1);
        }

        mbAddr = mbAddr + 1;
        s->mb_buf_index ^= 1;
        mbInc = mbInc - 1;
    }
}

extern char skipped_macroblock_in_i_picture_error_message[];

/* A skipped macroblock (ISO/IEC 13818-2 7.6.6): marks the slot skipped, sets dc_reset, clears the PMV in a P
   picture, sets the motion type (and the field selects of a field picture) and clears bit 0 of the macroblock
   type. A skipped macroblock in an I picture is an error: it is reported and 0 is returned. */
int _skipMB0(void *decoder, int *pmv, int *motionType, int *mvfs, int *mbType) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    int idx;
    int ret = 1;
    int c;
    int mask;

    idx = s->mb_buf_index;
    s->mb_buf[idx].skipped = 1;
    s->dc_reset = 1;

    if (s->picture_coding_type == 2) {
        pmv[5] = 0;
        pmv[4] = 0;
        pmv[1] = 0;
        pmv[0] = 0;
    }

    if (s->picture_structure == 3) {
        *motionType = 2;
    } else {
        *motionType = 1;
        c = (s->picture_structure == 2);
        mvfs[1] = c;
        *mvfs = c;
    }

    if (s->picture_coding_type == 1) {
        _Error(decoder, skipped_macroblock_in_i_picture_error_message);
        ret = 0;
    }
    mask = *mbType;
    mask &= ~1;
    *mbType = mask;
    return ret;
}

extern char invalid_macroblock_type_error_message[];

extern void motion_vector(void *, int *, int *, int, int, int, int, int);
extern void motion_vectors_x(void *, int *, int *, int *, int, int, int, int, int, int, int) __asm__("func_00128270");
extern void receive_data_from_ipu(void *, int);
extern void send_ipu_command(char *, unsigned int);

/* Decodes one macroblock's modes and motion vectors through the IPU VLC engine (libmpeg _decMB0). Adapted from Lombyte's project (GPL-3.0) for PAL: sdk/library/_decMB0.c, _decMB0. */
int _decMB0(void *decoder, int *mbType, int *motionType, int *dctType, void *pmv, void *mvfs, void *dmv) {
    struct MpegDecoder *d = (struct MpegDecoder *)decoder;
    int *mb = pmv;
    int *dct_type_out;
    int *mvfs_out;
    int v;
    int var19;
    int var20;
    int var23;
    int motion_flag;
    int t7;
    int t7b;
    int t4;
    int var103;
    int new_var;
    unsigned int g1;
    unsigned int g2;

    *IPU_CTRL = (*IPU_CTRL & 0xF8FFFFFF) | (d->picture_coding_type << 24);
    dct_type_out = dctType;
    mvfs_out = mvfs;
    v = ipu_vdec((int)d, 1);
    *mbType = v;
    if (v == 0) {
        _Error(d, invalid_macroblock_type_error_message);
        d->slice_error = 1;
        return 0;
    }
    if (v & 0xC) {
        if (d->picture_structure == 3 && d->frame_pred_frame_dct != 0) {
            *motionType = 2;
        } else {
            *motionType = _nextBit(d, 2);
        }
    } else if ((v & 1) && d->concealment_motion_vectors != 0) {
        *motionType = ((d->picture_structure ^ 3) == 0) ? 2 : 1;
    }
    if (d->picture_structure == 3) {
        var19 = ((*motionType ^ 1) == 0) ? 2 : 1;
        var20 = *motionType == 2;
    } else {
        new_var = 2;
        var20 = 0;
        var19 = ((*motionType ^ new_var) == 0) ? 2 : 1;
    }
    var23 = 0;
    motion_flag = *motionType == 3;
    if (var20 == 0) {
        var23 = d->picture_structure == 3;
    }
    var103 = 0;
    if (d->picture_structure == 3 && d->frame_pred_frame_dct == 0 && (*mbType & 3) != 0) {
        var103 = _nextBit(d, 1);
    } else {
        var103 = 0;
    }
    *dct_type_out = var103;
    if (*mbType & 0x10) {
        d->quantiser_scale_code = _nextBit(d, 5);
    }
    if ((*mbType & 8) || ((*mbType & 1) && d->concealment_motion_vectors != 0)) {
        if (d->is_mpeg2 != 0) {
            motion_vectors_x(d, mb, dmv, mvfs_out, 0, var19, var20, d->f_code_forward_h - 1, d->f_code_forward_v - 1,
                             motion_flag, var23);
        } else {
            t7 = d->forward_f_code - 1;
            motion_vector(d, mb, dmv, t7, t7, 0, 0, d->full_pel_forward_vector);
        }
    }
    if (d->slice_error != 0) {
        return 0;
    }
    if (*mbType & 4) {
        if (d->is_mpeg2 != 0) {
            motion_vectors_x(d, mb, dmv, mvfs_out, 1, var19, var20, d->f_code_backward_h - 1, d->f_code_backward_v - 1,
                             0, var23);
        } else {
            t7b = d->backward_f_code - 1;
            motion_vector(d, mb + 2, dmv, t7b, t7b, 0, 0, d->full_pel_backward_vector);
        }
    }
    if (d->slice_error != 0) {
        return 0;
    }
    if ((*mbType & 1) && d->concealment_motion_vectors != 0) {
        _flushBuf(d, 1);
    }
    if ((*mbType & 3) != 0) {
        receive_data_from_ipu((void *)d->mb_buf[d->mb_buf_index].ipu_out, 0x300);
        wait_ipu_idle(d);
        g1 = ((*mbType & 1) << 27) | (d->quantiser_scale_code << 16);
        g2 = (d->dc_reset << 26) | 0x20000000;
        send_ipu_command((char *)d, (g1 | g2) | (*dct_type_out << 25));
    } else {
        d->mb_buf[d->mb_buf_index].skipped = 1;
    }
    d->dc_reset = 0;
    if (d->slice_error != 0) {
        return 0;
    }
    if (((*mbType & 1) || (d->dc_reset = 1, (*mbType & 1) != 0)) && d->concealment_motion_vectors == 0) {
        mb[5] = 0;
        mb[4] = 0;
        mb[1] = 0;
        mb[0] = 0;
        mb[7] = 0;
        mb[6] = 0;
        mb[3] = 0;
        mb[2] = 0;
    }
    t4 = d->picture_coding_type;
    if (t4 == 2) {
        if (!(*mbType & 9)) {
            mb[0] = (mb[1] = (mb[4] = (mb[5] = 0)));
            if (d->picture_structure == 3) {
                *motionType = t4;
            } else {
                *motionType = 1;
                *mvfs_out = d->picture_structure == 2;
            }
        }
    }
    return 1;
}

/* decode_motion_vector (libmpeg.a:mpc.o): ISO/IEC 13818-2 motion_vector()
 * component reconstruction, matching mpeg2decode reference source
 * (motion.c) decode_motion_vector() line for line. full_pel_vector is
 * MPEG-1 (ISO/IEC 11172-1) support; called from motion_vector
 * (motionVector, already matched in this file).
 */
void decode_motion_vector(int *pred, int r_size, int motion_code, int motion_residual, int full_pel_vector) {
    int lim, vec;

    lim = 16 << r_size;
    vec = full_pel_vector ? (*pred >> 1) : (*pred);

    if (motion_code > 0) {
        vec += ((motion_code - 1) << r_size) + motion_residual + 1;
        if (vec >= lim)
            vec -= lim + lim;
    } else if (motion_code < 0) {
        vec -= ((-motion_code - 1) << r_size) + motion_residual + 1;
        if (vec < -lim)
            vec += lim + lim;
    }
    *pred = full_pel_vector ? (vec << 1) : vec;
}

/* motionVectors (libmpeg.a:mpc.o): ISO/IEC 13818-2 6.2.5.2/6.3.17.2/7.6.3
 * motion_vectors(), matching mpeg2decode reference source (motion.c)
 * almost line for line, with the bitstream-state pointer threaded through
 * explicitly as the new first argument (this file's convention) instead
 * of read from a global. motion_vector is motionVector (already matched
 * in this file); _nextBit is Get_Bits.
 */
void motion_vectors(void *decoder, int PMV[][2][2], int *dmvector, int mvfs[][2], int s_idx, int motion_vector_count,
                    int mv_format, int h_r_size, int v_r_size, int dmv, int mvscale) {
    if (motion_vector_count == 1) {
        if (mv_format == 0 && dmv == 0) {
            mvfs[1][s_idx] = mvfs[0][s_idx] = _nextBit(decoder, 1);
        }
        motion_vector(decoder, PMV[0][s_idx], dmvector, h_r_size, v_r_size, dmv, mvscale, 0);
        PMV[1][s_idx][0] = PMV[0][s_idx][0];
        PMV[1][s_idx][1] = PMV[0][s_idx][1];
    } else {
        mvfs[0][s_idx] = _nextBit(decoder, 1);
        motion_vector(decoder, PMV[0][s_idx], dmvector, h_r_size, v_r_size, dmv, mvscale, 0);
        mvfs[1][s_idx] = _nextBit(decoder, 1);
        motion_vector(decoder, PMV[1][s_idx], dmvector, h_r_size, v_r_size, dmv, mvscale, 0);
    }
}

extern void decode_motion_vector(int *, int, int, int, int);

/* motionVector (libmpeg.a:mpc.o): ISO/IEC 13818-2 7.6.3.1 motion_vector(),
 * hardware-VLC variant of mpeg2decode's motion.c. ipu_vdec(s, 2) is
 * Get_motion_code (IPU VLC table 2); mpeg_get_dmvector is Get_dmvector (table
 * 3, already matched in this file). decode_motion_vector is decode_motion_vector.
 */
void motion_vector(void *decoder, int *PMV, int *dmvector, int h_r_size, int v_r_size, int dmv, int mvscale,
                   int full_pel_vector) {
    char *s = (char *)decoder;
    int motion_code;
    int motion_residual;

    motion_code = ipu_vdec((int)s, 2);
    motion_residual = (h_r_size != 0 && motion_code != 0) ? _nextBit(s, h_r_size) : 0;
    decode_motion_vector(PMV, h_r_size, motion_code, motion_residual, full_pel_vector);
    if (dmv) {
        dmvector[0] = mpeg_get_dmvector((int)s);
    }

    motion_code = ipu_vdec((int)s, 2);
    motion_residual = (v_r_size != 0 && motion_code != 0) ? _nextBit(s, v_r_size) : 0;
    if (mvscale) {
        PMV[1] >>= 1;
    }
    decode_motion_vector(PMV + 1, v_r_size, motion_code, motion_residual, full_pel_vector);
    if (mvscale) {
        PMV[1] <<= 1;
    }
    if (dmv) {
        dmvector[1] = mpeg_get_dmvector((int)s);
    }
}

extern int IpuCommandTable[];

/* Writes CMD to IPU_CMD and keeps what it returns from IpuCommandTable. */
void send_ipu_command(char *decoder, unsigned int command) {
    volatile int *reg = (volatile int *)IPU_COMMAND;
    *reg = command;
    ((struct MpegDecoder *)decoder)->ipu_cmd_status = IpuCommandTable[command >> 28];
}

/* Spins until the VIF1 DMA channel (D_CHCR 0x10002010) reports idle,
   nudging the IOP via dispatch_mpeg_cb_nodata every 5001 spins so a stalled
   stream cannot deadlock. Same wait loop documented on _peepBit. */
void wait_ipu_idle(void *decoder) {
    struct MpegDecoder *d = (struct MpegDecoder *)decoder;
    int counter = 0;

    while ((*(volatile int *)IPU_CONTROL & 0x80004000) == 0x80000000) {
        if (counter++ >= 0x1389) {
            dispatch_mpeg_cb_nodata((int)d->mpeg);
            counter = 0;
        }
    }
}

/*
 * IPU wait: the same spin as wait_ipu_idle, while IPU_CMD (0x10002000,
 * read as a 64-bit word) is negative (busy) and IPU_CTRL (0x10002010)
 * bit 0x4000 is clear, kicking dispatch_mpeg_cb_nodata every 5001 spins. Returns
 * the raw 64-bit IPU_CMD word; _peepBit and _flushBuf narrow it
 * with dsll32/dsra32, so the return type is `long`.
 *
 * Exact under both compilers once BOTH MMIO reads are spelled inline in
 * the condition: both addresses are then loop invariants that loop.c
 * hoists into $17/$16 as retail has them. The old note's
 * `volatile long *chcr` local made the compiler use the constant as an
 * absolute `ld` address instead (160 against 176 bytes).
 */
long wait_ipu_cmd_result(void *decoder) {
    struct MpegDecoder *d = (struct MpegDecoder *)decoder;
    long v;
    int counter = 0;
    while ((v = *(volatile long *)IPU_COMMAND) < 0 && (*(volatile int *)IPU_CONTROL & 0x4000) == 0) {
        if (counter++ >= 0x1389) {
            dispatch_mpeg_cb_nodata((int)d->mpeg);
            counter = 0;
        }
    }
    return v;
}

#define IPU_CMD ((volatile unsigned long *)IPU_COMMAND)
#define IPU_CTRL ((volatile unsigned int *)IPU_CONTROL)
#define IPU_BP ((volatile unsigned int *)IPU_POSITION)
#define IPU_TOP ((unsigned long *)IPU_INPUT_TOP)

/* _ipuVdec (libmpeg). Adapted from Lombyte's project (GPL-3.0) for PAL. */
short ipu_vdec(int decoder, int tbl) {
    struct MpegDecoder *d = (struct MpegDecoder *)decoder;
    int i;
    int j;
    unsigned int cmd;
    long r;
    long top;
    unsigned int bp;

    i = 0;
    j = 0;
    while ((*IPU_CTRL & 0x80004000) == 0x80000000) {
        if (j++ > 5000) {
            dispatch_mpeg_cb_nodata((int)d->mpeg);
            j = 0;
        }
    }
    cmd = (tbl << 26) | 0x30000000;
    *(volatile unsigned int *)IPU_CMD = cmd;
    d->ipu_cmd_status = IpuCommandTable[(int)cmd >> 28];
    r = *IPU_CMD;
    while (r < 0) {
        if (i++ > 5000) {
            dispatch_mpeg_cb_nodata((int)d->mpeg);
            i = 0;
        }
        r = *IPU_CMD;
    }
    bp = *IPU_BP;
    top = *IPU_TOP;
    d->bit_buffer = top;
    if (top < 0) {
        d->bit_count = -(bp & 0x1F) & 0x1F;
    } else {
        d->bit_count = 32;
    }
    d->slice_error = (int)r == 0;
    return (short)r;
}

/* _peepBit: return the next count bits of the IPU bit stream without
   consuming them, refilling the 32-bit window from the IPU (FDEC) when
   it runs short and nudging the callback while the IPU stays busy.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
int _peepBit(void *arg, int count) {
    struct MpegDecoder *ctx = (struct MpegDecoder *)arg;
    int counter;

    if (ctx->ipu_cmd_status == 0 && ctx->bit_count >= count) {
        goto done;
    }
    counter = 0;
    if ((HW_REG(IPU_CONTROL) & 0x80004000) == 0x80000000) {
        do {
            if (counter++ >= 0x1389) {
                dispatch_mpeg_cb_nodata((int)ctx->mpeg);
                counter = 0;
            }
        } while ((HW_REG(IPU_CONTROL) & 0x80004000) == 0x80000000);
    }
    HW_REG(IPU_COMMAND) = 0x40000000;
    ctx->ipu_cmd_status = IpuCommandTable[4];
    ctx->bit_buffer = wait_ipu_cmd_result(ctx);
    ctx->bit_count = 0x20;
done:
    return (unsigned int)ctx->bit_buffer >> (0x20 - count);
}

/*
 * IPU command send: wait_ipu_idle's wait (IPU_CTRL & 0x80004000 ==
 * 0x80000000, a dispatch_mpeg_cb_nodata kick every 5001 spins) inlined, then
 * cmd = arg1 | 0x40000000 to IPU_CMD, s->ipu_cmd_status = IpuCommandTable[cmd >> 28]
 * (send_ipu_command inlined), s->bit_buffer = the narrowed wait_ipu_cmd_result result,
 * s->bit_count = 0x20.
 *
 * Written plainly it is exact under 2.9-ee, which rematerialises the
 * MMIO constants inside the loop and keeps only %hi(IpuCommandTable) in $18,
 * like retail; 2.95.3 hoists them into saved registers (SIZE 252/240).
 * The stores go in source order 0x838 then 0x83C.
 */
void _flushBuf(void *decoder, int bits) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    int counter = 0;
    unsigned int cmd;

    while ((*(volatile int *)IPU_CONTROL & 0x80004000) == 0x80000000) {
        if (counter++ >= 0x1389) {
            dispatch_mpeg_cb_nodata((int)s->mpeg);
            counter = 0;
        }
    }
    cmd = bits | 0x40000000;
    *(volatile int *)IPU_COMMAND = cmd;
    s->ipu_cmd_status = IpuCommandTable[cmd >> 28];
    s->bit_buffer = wait_ipu_cmd_result(decoder);
    s->bit_count = 0x20;
}

/* _nextBit (libmpeg.a:mpc.o), Get_Bits: waits for the IPU, refills the
 * bit cache when it is empty or short, returns the top n bits and tells
 * the IPU to consume them. The IpuCommandTable index needs its own local,
 * computed before the command store, or the allocator swaps $v1 and $a0.
 */
int _nextBit(void *decoder, int n) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    int counter = 0;
    unsigned int cmd;
    unsigned int idx;
    unsigned int oldBits;
    unsigned int result;

    while ((*(volatile int *)IPU_CONTROL & 0x80004000) == 0x80000000) {
        if (counter++ >= 0x1389) {
            dispatch_mpeg_cb_nodata((int)s->mpeg);
            counter = 0;
        }
    }

    if (s->ipu_cmd_status != 0 || s->bit_count < n) {
        *(volatile int *)IPU_COMMAND = 0x40000000;
        s->ipu_cmd_status = IpuCommandTable[4];
        s->bit_buffer = wait_ipu_cmd_result(s);
    }

    s->bit_count = 0x20;
    oldBits = (unsigned int)s->bit_buffer;
    cmd = n | 0x40000000;
    idx = cmd >> 28;
    HW_REG(IPU_COMMAND) = cmd;
    result = oldBits >> (0x20 - n);
    s->ipu_cmd_status = IpuCommandTable[idx];
    s->bit_buffer = wait_ipu_cmd_result(s);
    return result;
}

/* Skips to the byte boundary, then to the next start code prefix. */
void next_start_code(void *decoder) {
    int pad;

    wait_ipu_idle(decoder);
    pad = -(*(volatile int *)IPU_POSITION & 7) & 7;
    if (pad != 0) {
        _flushBuf(decoder, pad);
    }
    while (_peepBit(decoder, 24) != 1) {
        _flushBuf(decoder, 8);
    }
}

extern void extra_bit_information(void *);

/* The slice header after slice_vertical_position: quantiser_scale_code and the extra slice information. */
int _sliceB(void *decoder) {
    ((struct MpegDecoder *)decoder)->quantiser_scale_code = _nextBit(decoder, 5);
    if (_nextBit(decoder, 1) != 0) {
        _nextBit(decoder, 1);
        _flushBuf(decoder, 7);
        extra_bit_information(decoder);
    }
    return 0;
}

extern void _sequenceHeader(void *);
extern void _groupOfPicturesHeader(void *);
extern void picture_header(void *);

typedef struct {
    int n;
    long long v[2];
} Buf18;

/* nextHeader (libmpeg.a:mpc.o): ISO/IEC 13818-2 6.2.2.1 Get_Hdr() loop --
 * nextStartCode, Get_Bits32, dispatch on the start code: sequence_header
 * (0x1B3, _sequenceHeader), group_start (0x1B8, _groupOfPicturesHeader groupOf...),
 * picture_start (0x100, picture_header pictureHeader then a PTS/DTS-style
 * query through dispatch_mpeg_callback, whose two 64-bit outputs land at pts/
 * dts), sequence_end (0x1B7, returns 0), anything else loops again.
 * On picture_start it returns picture_coding_type.
 */
int mpeg_next_header(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    unsigned int code;
    Buf18 buf;

    for (;;) {
        next_start_code(s);
        code = _nextBit(s, 32);
        switch (code) {
            case 0x1B3:
                _sequenceHeader(s);
                break;
            case 0x1B8:
                _groupOfPicturesHeader(s);
                break;
            case 0x100:
                picture_header(s);
                buf.n = 5;
                buf.v[0] = -1;
                buf.v[1] = -1;
                dispatch_mpeg_callback((int)s->mpeg, &buf);
                s->dts = buf.v[1];
                s->pts = buf.v[0];
                return s->picture_coding_type;
            case 0x1B7:
                return 0;
        }
    }
}

extern void update_temp_track_data(void *, int);

/* pictureHeader (libmpeg.a:mpc.o): ISO/IEC 13818-2 6.2.3 picture_header().
 * temporal_reference (+bits 10) is kept live across the whole function to
 * feed update_temp_track_data (updateTempTackData) at the end. picture_coding_type
 * is re-read from the struct at each use rather than kept in a
 * local -- it must survive calls that could (as far as the compiler
 * knows) touch the struct. P_TYPE/B_TYPE (2/3) is the classic
 * (x-2)<2u range check; B_TYPE alone is a plain ==3.
 */
void picture_header(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    int temporal_reference = _nextBit(s, 10);

    s->picture_coding_type = _nextBit(s, 3); /* picture_coding_type */
    _nextBit(s, 16); /* vbv_delay, discarded */

    if ((unsigned int)(s->picture_coding_type - 2) < 2) {
        s->full_pel_forward_vector = _nextBit(s, 1); /* full_pel_forward_vector */
        s->forward_f_code = _nextBit(s, 3); /* forward_f_code */
    }
    if (s->picture_coding_type == 3) {
        s->full_pel_backward_vector = _nextBit(s, 1); /* full_pel_backward_vector */
        s->backward_f_code = _nextBit(s, 3); /* backward_f_code */
    }

    extra_bit_information(s); /* extra_bit_information */
    _extensionAndUserData(s); /* extension_and_user_data */
    update_temp_track_data(s, temporal_reference); /* Update_Temporal_Reference_Tacking_Data */
}

extern void report_unknown_mpeg_extension(void *);
extern void _sequenceExtension(void *);
extern void _sequenceDisplayExtension(void *);
extern void _quantMatrixExtension(void *);
extern void _copyrightExtension(void *);
extern void _sequenceScalableExtension(void *);
extern void picture_display_extension(void *);
extern void _pictureCodingExtension(void *);
extern void _pictureSpatialScalableExtension(void *);
extern void _pictureTemporalScalableExtension(void *);

/* _extensionAndUserData (libmpeg.a:mpc.o): extension_and_user_data */
void _extensionAndUserData(void *decoder) {
    char *s = (char *)decoder;
    void (*funcs[])(void *) = {
        report_unknown_mpeg_extension,
        _sequenceExtension,
        _sequenceDisplayExtension,
        _quantMatrixExtension,
        _copyrightExtension,
        _sequenceScalableExtension,
        report_unknown_mpeg_extension,
        picture_display_extension,
        _pictureCodingExtension,
        _pictureSpatialScalableExtension,
        _pictureTemporalScalableExtension,
    };
    int code;
    unsigned int ext_id;

    next_start_code(s);
    while ((code = _peepBit(s, 32)) == 0x1B5 || code == 0x1B2) {
        if (code == 0x1B5) {
            _flushBuf(s, 32);
            ext_id = _nextBit(s, 4);
            ext_id = ext_id <= 10 ? ext_id : 0;
            funcs[ext_id](s);
            next_start_code(s);
        } else {
            _flushBuf(s, 32);
            next_start_code(s);
        }
    }
}

/* _pictureCodingExtension: parse an MPEG-2 picture coding extension:
   the four f_codes, intra DC precision, q_scale_type, intra VLC format
   and alternate scan straight into IPU_CONTROL, the rest into
   the decoder state; the composite display fields are skipped. Adapted
   from Lombyte's project (GPL-3.0) for PAL. */
void _pictureCodingExtension(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    int structure;
    int ctrl_qst;
    int ctrl_ivf;
    int ctrl_as;

    s->f_code_forward_h = _nextBit(s, 4);
    s->f_code_forward_v = _nextBit(s, 4);
    s->f_code_backward_h = _nextBit(s, 4);
    s->f_code_backward_v = _nextBit(s, 4);
    *(int *)IPU_CONTROL = (*(int *)IPU_CONTROL & 0xFFFCFFFF) | (_nextBit(s, 2) << 0x10);
    structure = _nextBit(s, 2);
    s->picture_structure = structure;
    if (s->first_picture_structure == 0) {
        s->first_picture_structure = structure;
    }
    s->top_field_first = _nextBit(s, 1);
    s->frame_pred_frame_dct = _nextBit(s, 1);
    s->concealment_motion_vectors = _nextBit(s, 1);
    ctrl_qst = (HW_REG(IPU_CONTROL) & 0xFFBFFFFF) | (_nextBit(s, 1) << 0x16);
    HW_REG(IPU_CONTROL) = ctrl_qst;
    ctrl_ivf = (HW_REG(IPU_CONTROL) & 0xFFDFFFFF) | (_nextBit(s, 1) << 0x15);
    HW_REG(IPU_CONTROL) = ctrl_ivf;
    ctrl_as = (HW_REG(IPU_CONTROL) & 0xFFEFFFFF) | (_nextBit(s, 1) << 0x14);
    HW_REG(IPU_CONTROL) = ctrl_as;
    s->repeat_first_field = _nextBit(s, 1);
    _nextBit(s, 1);
    s->progressive_frame = _nextBit(s, 1);
    if (_nextBit(s, 1) != 0) {
        _nextBit(s, 1);
        _nextBit(s, 3);
        _nextBit(s, 1);
        _nextBit(s, 7);
        _nextBit(s, 8);
    }
}

/* Skips extra_information bytes while extra_bit is 1. */
void extra_bit_information(void *decoder) {
    while (_nextBit(decoder, 1) != 0) {
        _flushBuf(decoder, 8);
    }
}

/* updateTempTackData (libmpeg.a:mpc.o): Update_Temporal_Reference_Tracking_Data
 * Updates bitstream frame numbers based on picture_coding_type,
 * temporal_reference_base, and temporal_reference_gop_reset.
 */
void update_temp_track_data(void *decoder, int temporal_reference) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    int flag = 0;
    int x = 0;
    int max;

    if (s->picture_coding_type != 3) {
        if (temporal_reference != 0) {
            if (temporal_reference < 0) {
                flag = s->temporal_reference_gop_reset == 0;
            }
            s->temporal_reference_gop_reset = 0;
            x = temporal_reference;
        }
    }

    s->temporal_reference_framenum = s->temporal_reference_base + temporal_reference;

    if (flag) {
        if (x >= temporal_reference) {
            s->temporal_reference_framenum += 0x400;
        }
    }

    max = s->true_framenum_max;
    if (max < s->temporal_reference_framenum) {
        max = s->temporal_reference_framenum;
    }
    s->true_framenum_max = max;
}

/* groupOfPicturesHeader (libmpeg.a:mpc.o): ISO/IEC 13818-2 6.2.2.6
 * group_of_pictures_header(). The reference decoder's "if (ld == &base)"
 * scalable-layer bookkeeping collapses to unconditional field updates here
 * (this port keeps one bitstream state, not a base/enhancement pair):
 * temporal_reference_base = true_framenum_max + 1,
 * temporal_reference_gop_reset = 1, plus a unkE8 reset.
 * Then drop_flag(1), hour(5), minute(6), marker_bit(1), sec(6), frame(6)
 * are read and discarded (dead outside VERBOSE), while closed_gop(1) and
 * broken_link(1) are kept at closed_gop/broken_link; ends with a tail call into
 * extensionAndUserData.
 */
void _groupOfPicturesHeader(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;

    s->unkE8 = 0;
    s->temporal_reference_base = s->true_framenum_max + 1;
    s->temporal_reference_gop_reset = 1;

    _nextBit(s, 1); /* drop_flag */
    _nextBit(s, 5); /* hour */
    _nextBit(s, 6); /* minute */
    _nextBit(s, 1); /* marker_bit */
    _nextBit(s, 6); /* sec */
    _nextBit(s, 6); /* frame */
    s->closed_gop = _nextBit(s, 1); /* closed_gop */
    s->broken_link = _nextBit(s, 1); /* broken_link */

    _extensionAndUserData(s);
}

extern char chroma_intra_matrix_error_message[];
extern char str_mpeg_load_chroma_non_intra_qm[];

/* quantMatrixExtension (libmpeg.a:mpc.o): ISO/IEC 13818-2 6.2.3.2
 * quant_matrix_extension(). Unlike the reference decoder's 64-coefficient
 * software copy loops, this hardware-assisted port just flags the IPU to
 * pull the following intra/non-intra matrix straight off the bitstream
 * (waitIpuIdle, sendIpuCommand(0x50000000 / 0x58000000), waitIpuIdle) when
 * load_intra/non_intra_quantizer_matrix is set, storing the flag in
 * load_intra_quantiser_matrix/load_non_intra_quantiser_matrix either way.
 * The chroma variants aren't hardware-supported: setting either just logs
 * a warning through _Error.
 */
void _quantMatrixExtension(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    int flag;

    flag = _nextBit(s, 1); /* load_intra_quantizer_matrix */
    s->load_intra_quantiser_matrix = flag;
    if (flag != 0) {
        wait_ipu_idle(s);
        send_ipu_command((char *)s, 0x50000000);
        wait_ipu_idle(s);
    }

    flag = _nextBit(s, 1); /* load_non_intra_quantizer_matrix */
    s->load_non_intra_quantiser_matrix = flag;
    if (flag != 0) {
        wait_ipu_idle(s);
        send_ipu_command((char *)s, 0x58000000);
        wait_ipu_idle(s);
    }

    if (_nextBit(s, 1) != 0) { /* load_chroma_intra_quantizer_matrix */
        _Error(s, chroma_intra_matrix_error_message);
    }

    if (_nextBit(s, 1) != 0) { /* load_chroma_non_intra_quantizer_matrix */
        _Error(s, str_mpeg_load_chroma_non_intra_qm);
    }
}

/* Reads the frame_centre offsets of picture_display_extension(); how many depends on the picture. */
void picture_display_extension(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    int count;
    int i;

    if (s->progressive_sequence != 0) {
        if (s->repeat_first_field == 0) {
            count = 1;
        } else {
            count = s->top_field_first != 0 ? 3 : 2;
        }
    } else {
        if (s->picture_structure != 3) {
            count = 1;
        } else {
            count = s->repeat_first_field != 0 ? 3 : 2;
        }
    }

    for (i = 0; i < count; i++) {
        s->frame_centre_horizontal_offset[i] = _nextBit(s, 16);
        _nextBit(s, 1);
        s->frame_centre_vertical_offset[i] = _nextBit(s, 16);
        _nextBit(s, 1);
    }
}

/* copyrightExtension (libmpeg.a:mpc.o) -- ISO/IEC 13818-2 6.2.3.6: skip the
 * copyright_extension() fields with _nextBit (nextBit, "get n bits").
 * Reference decoder (mpeg2decode gethdr.c copyright_extension()) assigns
 * each field to a local only used by its VERBOSE printf, which this port
 * drops entirely, so every nextBit's result is a dead store the compiler
 * elides -- the sequence is bare `nextBit(s, width)` calls, and the final
 * one, its value discarded, becomes 2.9-ee's bare tail jump.
 */
void _copyrightExtension(void *decoder) {
    _nextBit(decoder, 1); /* copyright_flag */
    _nextBit(decoder, 8); /* copyright_identifier */
    _nextBit(decoder, 1); /* original_or_copy */
    _nextBit(decoder, 7); /* reserved */
    _nextBit(decoder, 1); /* marker_bit */
    _nextBit(decoder, 20); /* copyright_number_1 */
    _nextBit(decoder, 1); /* marker_bit */
    _nextBit(decoder, 22); /* copyright_number_2 */
    _nextBit(decoder, 1); /* marker_bit */
    _nextBit(decoder, 22); /* copyright_number_3 */
}

extern int _pictureData0(void *);
extern char odd_field_picture_count_error_message[];
extern char unknown_picture_structure_error_message[];

/*
 * Decoder state step: if the picture state (s->picture_structure) is 3 and s->second_field is
 * set, report odd_field_picture_count_error_message through _Error, clear s->second_field and re-read
 * the state; pick the target pointer by state (3 -> ref_images[2], 1 -> ref_images[6],
 * 2 -> ref_images[10], anything else -> ref_images[2] plus a unknown_picture_structure_error_message report; the
 * field is a POINTER, the target of the final status write); then
 * r = _pictureData0(s), and if r, target->status = 1. Exact under both
 * compilers.
 *
 * It is a `switch`, with the case bodies in the order 3, 1, 2, default.
 * GCC's decision tree is fixed (==2, <3, ==1 / ==3), but the body that
 * follows the dispatch is the first case in source order, and jump.c
 * then turns `beq 3,case3; b default` into retail's `bne 3,default` plus
 * fall-through (the nested-if decode was 200 against 204). The state is
 * re-read into the local after the report, as 2.95.3 needs; switching on
 * the memory re-read is exact under 2.9-ee too.
 */
int mpeg_dec_picture(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    int state = s->picture_structure;
    struct MpegRefImage *target;
    int r;

    if (state == 3 && s->second_field != 0) {
        _Error(s, odd_field_picture_count_error_message);
        s->second_field = 0;
        state = s->picture_structure;
    }
    switch (state) {
        case 3:
            target = s->ref_images[2];
            break;
        case 1:
            target = s->ref_images[6];
            break;
        case 2:
            target = s->ref_images[10];
            break;
        default:
            target = s->ref_images[2];
            _Error(s, unknown_picture_structure_error_message);
            break;
    }
    r = _pictureData0(s);
    if (r != 0) {
        target->status = 1;
    }
    return r;
}

extern void _dispRefImage();

/* Picks the picture to show from ref_images and shows it as a frame or as two fields. */
void mpeg_output_frame(void *decoder, int frame, int held) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    struct MpegRefImage *v;
    struct MpegRefImage *w;

    if (held != 0) {
        if (s->picture_structure == 3) {
            if (s->picture_coding_type == 3) {
                v = s->ref_images[3];
            } else {
                v = s->ref_images[0];
            }
            _dispRefImage(s, v, frame - 1);
        } else {
            if (s->picture_coding_type == 3) {
                v = s->ref_images[7];
                w = s->ref_images[11];
            } else {
                v = s->ref_images[4];
                w = s->ref_images[8];
            }
            _dispRefImageField(s, v, w, frame - 1);
        }
    }
    if (s->unkF8 == 1) {
        s->unkF8 = 2;
    }
}

/* libmpeg picture-buffer update: for a B picture refresh the current
   frame pointers and decide from the status of the
   reference frames whether the picture can be output; otherwise rotate
   forward/backward pairs (when SECOND_FIELD is 0). Then stamp the selected
   frame record with the picture's parameters. */
int mpeg_update_ref_image(void *p, int second_field) {
    struct MpegDecoder *s = (struct MpegDecoder *)p;
    struct MpegRefImage *rec;
    int ret;
    int n;
    struct MpegRefImage *tmp;
    struct MpegRefImage *cur;

    rec = 0;
    ret = 0;
    n = (s->picture_structure == 3) ? 2 : 4;
    if (s->picture_coding_type == 3) {
        s->ref_images[2] = s->ref_images[3];
        s->ref_images[6] = s->ref_images[7];
        s->ref_images[10] = s->ref_images[11];
        if (s->i_count + s->p_count >= n) {
            s->unkE8 = 0;
            s->broken_link = 0;
            s->closed_gop = 0;
        }
        if ((s->unkE8 != 0 || s->broken_link != 0) && s->closed_gop == 0) {
            s->ref_images[0]->status = 0;
            s->ref_images[4]->status = 0;
            s->ref_images[8]->status = 0;
        }
        s->unkE8 = 0;
        s->broken_link = 0;
        if (s->picture_structure == 3) {
            if (s->ref_images[0]->status == 1 || s->closed_gop != 0) {
                if (s->ref_images[1]->status == 1) {
                    ret = 1;
                }
            }
        } else {
            if ((s->ref_images[4]->status == 1 && s->ref_images[8]->status == 1) || s->closed_gop != 0) {
                if (s->ref_images[5]->status == 1) {
                    if (s->ref_images[9]->status == 1) {
                        ret = 1;
                    }
                }
            }
        }
    } else {
        if (second_field == 0) {
            tmp = s->ref_images[0];
            s->ref_images[0] = s->ref_images[1];
            s->ref_images[1] = tmp;
            tmp = s->ref_images[4];
            s->ref_images[4] = s->ref_images[5];
            s->ref_images[5] = tmp;
            tmp = s->ref_images[8];
            s->ref_images[8] = s->ref_images[9];
            s->ref_images[9] = tmp;
        }
        s->ref_images[2] = s->ref_images[1];
        s->ref_images[6] = s->ref_images[5];
        s->ref_images[10] = s->ref_images[9];
        if (s->picture_structure == 3) {
            if (s->picture_coding_type != 2 || s->ref_images[0]->status == 1) {
                ret = 1;
            }
        } else {
            cur = (s->picture_structure == 1) ? s->ref_images[10] : s->ref_images[6];
            if (s->picture_coding_type != 2 || (second_field != 0 && cur->status == 1) ||
                (s->ref_images[4]->status == 1 && s->ref_images[8]->status == 1)) {
                ret = 1;
            }
        }
    }
    switch (s->picture_structure) {
        case 3:
            rec = s->ref_images[2];
            break;
        case 1:
            rec = s->ref_images[6];
            break;
        case 2:
            rec = s->ref_images[10];
            break;
    }
    {
        struct MpegRefImage *r = rec;
        struct MpegDecoder *s = (struct MpegDecoder *)p;
        r->status = 0;
        r->pts = s->pts;
        r->picture_coding_type = s->picture_coding_type;
        r->dts = s->dts;
        r->picture_structure = s->picture_structure;
        r->progressive_sequence = s->progressive_sequence;
        r->progressive_frame = s->progressive_frame;
        r->top_field_first = s->top_field_first;
        r->repeat_first_field = s->repeat_first_field;
        r->frame_centre_horizontal_offset[0] = s->frame_centre_horizontal_offset[0];
        r->frame_centre_horizontal_offset[1] = s->frame_centre_horizontal_offset[1];
        r->frame_centre_horizontal_offset[2] = s->frame_centre_horizontal_offset[2];
        r->frame_centre_vertical_offset[0] = s->frame_centre_vertical_offset[0];
        r->frame_centre_vertical_offset[1] = s->frame_centre_vertical_offset[1];
        r->frame_centre_vertical_offset[2] = s->frame_centre_vertical_offset[2];
        r->display_horizontal_size = s->display_horizontal_size;
        r->display_vertical_size = s->display_vertical_size;
    }
    return ret;
}

extern char str_mpeg_buffer_too_small_fmt[];
extern void sprintf_4(void *, char *, int, int) __asm__("func_00116248");
extern void _Error(void *, void *);

/* Does the picture REF_IMAGE fit the output limits of DECODER? With out_max_height set, its width and height must be
   at most out_max_width and out_max_height; else its mb_width * mb_height must be at most out_max_size. On a refusal,
   the width and height go into the message at str_mpeg_buffer_too_small_fmt, which is reported. Returns whether it
   fits. */
int _isOutSizeOK(void *decoder, void *ref_image) {
    char buf[256];
    struct MpegDecoder *h = (struct MpegDecoder *)decoder;
    struct MpegRefImage *q = (struct MpegRefImage *)ref_image;
    int e = h->out_max_height;
    int ok;

    if (e != 0) {
        ok = h->out_max_width >= q->width && e >= q->height;
    } else {
        ok = h->out_max_size >= q->mb_width * q->mb_height;
    }
    if (ok == 0) {
        sprintf_4(buf, str_mpeg_buffer_too_small_fmt, q->width, q->height);
        _Error(decoder, buf);
    }
    return ok;
}

/* _cpr8 (libmpeg): copy a decoded picture to its destination with two
   chained DMA transfers per row, per field (two fields when out_max_height gives
   an interlaced width). Adapted from Lombyte's project (GPL-3.0) for PAL; its
   goto-shaped control flow is what matches. */
void _cpr8(void *decoder, void *ref_image) {
    struct MpegDecoder *m;
    struct MpegRefImage *pic;
    int fields;
    int base;
    int intr2;
    int intr1;
    int width;
    int i;
    int dst;
    int src;
    int qwc;
    int row;
    int stride;
    int w;
    int f;

    m = (struct MpegDecoder *)decoder;
    pic = (struct MpegRefImage *)ref_image;
    src = (int)pic->data & 0x0FFFFFFF;
    base = m->out_addr & 0x0FFFFFFF;
    if (m->picture_structure == 3) {
        goto block_3;
    }
    width = m->out_max_height;
    w = width;
    if (width != 0) {
        goto block_8;
    }
    goto block_4;
block_3:
    w = m->out_max_height;
block_4:
    row = pic->mb_height * 0x180;
    qwc = row >> 4;
    if (w == 0) {
        goto block_6;
    }
    stride = (w >> 4) * 0x180;
    goto block_7;
block_6:
    stride = row;
block_7:
    fields = 1;
    goto block_9;
block_8:
    stride = (width >> 4) * 0xC0;
    row = ((int)pic->mb_height >> 1) * 0x180;
    fields = 2;
    qwc = row >> 4;
block_9:
    f = 0;
    while (f < fields) {
        dst = base;
        for (i = 0; i < pic->mb_width; i++) {
            intr1 = disable_interrupts();
            *(volatile int *)DMA_TO_SPR_SPR_ADDRESS = 0;
            *(volatile int *)DMA_TO_SPR_ADDRESS = src;
            *(volatile int *)DMA_TO_SPR_COUNT = qwc;
            *(volatile int *)DMA_TO_SPR_CONTROL = 0x101;
            if (intr1 == 0) {
                goto block_15;
            }
            enable_interrupts();
        block_15:
            while (HW_REG(DMA_TO_SPR_CONTROL) & 0x100) {
            }
            intr2 = disable_interrupts();
            *(volatile int *)DMA_FROM_SPR_SPR_ADDRESS = 0;
            *(volatile int *)DMA_FROM_SPR_ADDRESS = dst;
            *(volatile int *)DMA_FROM_SPR_COUNT = qwc;
            *(volatile int *)DMA_FROM_SPR_CONTROL = 0x100;
            if (intr2 == 0) {
                goto block_19;
            }
            enable_interrupts();
        block_19:
            while (HW_REG(DMA_FROM_SPR_CONTROL) & 0x100) {
            }
            while (HW_REG(DMA_FROM_SPR_COUNT) != 0) {
            }
            dst += stride;
            src += row;
        }
        f++;
        base += m->out_max_size * 0xC0;
    }
    return;
}

/* Notes that a picture was shown; the first one sets frame_base. */
int mpeg_mark_picture_output(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    int r = 1;
    if (s->started != 2) {
        int v = s->frame_count;
        s->started = 2;
        s->frame_base = v;
    }
    s->unk820 = r;
    return r;
}

/* Writes the PTS (made up from last_pts when the picture has none), the DTS and the packed picture flags of T. */
long _getPtsDtsFlags(void *decoder, void *ref_image, void *pts_out, void *dts_out, void *flags) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    struct MpegRefImage *t = (struct MpegRefImage *)ref_image;
    long *o1 = (long *)pts_out;
    long v;
    long packed;

    if (s->guess_pts != 0) {
        int base;
        extern long __muldi3(long, long); /* KEPT: called by name, as a * does not build the same */
        v = t->pts;
        if (v >= 0 || (base = s->last_pts) < 0) {
            *o1 = v;
        } else {
            int n = (long)s->last_fields;
            long r = __muldi3(n & 1, s->frame_period & 1);
            int cnt = s->pts_rounding;
            int a = __muldi3(r, cnt & 1);
            *o1 = base + ((int)(__muldi3(s->frame_period, n) >> 1) + a);
            if (__muldi3(n & 1, s->frame_period & 1)) {
                s->pts_rounding = cnt + 1;
            }
        }
    } else {
        *o1 = t->pts;
    }
    if (s->unkF8 == 2 && (v = s->unkF0) >= 0) {
        *o1 = v;
        s->unkF8 = 0;
        s->unkF0 = -1;
    }
    *(long *)dts_out = t->dts;
    packed = ((long)t->progressive_sequence << 8) | ((long)t->progressive_frame << 7) |
             ((long)t->top_field_first << 6) | ((long)t->repeat_first_field << 5) | ((long)t->picture_structure << 3) |
             t->picture_coding_type;
    *(long *)flags = packed;
    return packed;
}

extern long _getPtsDtsFlags(void *s, void *t, void *o1, void *o3, void *o4);
extern unsigned int display_values_by_picture_flags[];

/* Shows the frame picture T: copies its time and display values, then sends it out (csc or copy). */
void _dispRefImage(char *s_arg, char *t_arg) {
    struct MpegDecoder *s = (struct MpegDecoder *)s_arg;
    struct MpegRefImage *t = (struct MpegRefImage *)t_arg;
    struct sceMpeg *base;
    long x;

    base = s->mpeg;
    _getPtsDtsFlags(s, t, &base->pts, &base->dts, &base->flags);
    base = s->mpeg;
    x = *(long *)&base->flags;
    s->last_pts = *(int *)&base->pts;
    s->last_fields = display_values_by_picture_flags[(int)(x >> 5) & 0xF];
    s->out_display_width = t->display_horizontal_size;
    s->out_display_height = t->display_vertical_size;
    s->out_horizontal_offset[0] = t->frame_centre_horizontal_offset[0];
    s->out_horizontal_offset[1] = t->frame_centre_horizontal_offset[1];
    s->out_horizontal_offset[2] = t->frame_centre_horizontal_offset[2];
    s->out_vertical_offset[0] = t->frame_centre_vertical_offset[0];
    s->out_vertical_offset[1] = t->frame_centre_vertical_offset[1];
    s->out_vertical_offset[2] = t->frame_centre_vertical_offset[2];
    if (_isOutSizeOK(s, t) == 0)
        return;
    if (t->status != 1)
        return;
    if (s->csc_output != 0) {
        _csc_storeRefImage(s, t);
    } else {
        _cpr8((void *)s, (void *)t);
    }
    mpeg_mark_picture_output(s);
}

extern long _getPtsDtsFlags(void *s, void *t, void *o1, void *o3, void *o4);

/* Transcribed from the assembly. Two calls to _getPtsDtsFlags (one for each record,
   with the flag at +0x88 set to 1 for the second), a third that copies fields of
   both records into the object and calls _isOutSizeOK, then either a halving of
   p1+0x10 with a tail call to mpeg_mark_picture_output, or an early return. Retail's $2 return
   value is not read by the caller (mpeg_output_frame declares this function void), so
   the early returns just return. */
void _dispRefImageField(struct MpegDecoder *s, struct MpegRefImage *a1, struct MpegRefImage *a2) {
    struct MpegRefImage *p1;
    struct MpegRefImage *p2;
    struct MpegRefImage *t1;
    struct MpegRefImage *t2;
    struct sceMpeg *base;
    struct sceMpeg *base2;
    struct sceMpeg *base3;
    long v2;
    long v3;
    int f22;
    int w;
    int w2;
    int r;

    p1 = a1;
    p2 = a2;
    f22 = 0;
    if (s->picture_structure == 2) {
        t1 = p1;
        t2 = p2;
        f22 = 0x40;
    } else {
        t1 = p2;
        t2 = p1;
    }
    base = s->mpeg;
    _getPtsDtsFlags(s, t1, &base->pts, &base->dts, &base->flags);
    base2 = s->mpeg;
    w = *(int *)&base2->pts;
    ((union {
        long l;
        int i;
    } *)(&s->last_fields))
        ->l = 1;
    s->last_pts = w;
    _getPtsDtsFlags(s, t2, &base2->pts2nd, &base2->dts2nd, &base2->flags2nd);
    base3 = s->mpeg;
    w2 = *(int *)&base3->pts2nd;
    ((union {
        long l;
        int i;
    } *)(&s->last_fields))
        ->l = 1;
    s->last_pts = w2;
    v2 = base3->flags | f22;
    s->out_display_width = t1->display_horizontal_size;
    base3->flags = v2;
    v3 = base3->flags2nd | f22;
    s->out_display_height = t1->display_vertical_size;
    base3->flags2nd = v3;
    s->out_horizontal_offset[0] = t1->frame_centre_horizontal_offset[0];
    s->out_horizontal_offset[1] = t2->frame_centre_horizontal_offset[1];
    s->out_vertical_offset[0] = t1->frame_centre_vertical_offset[0];
    s->out_vertical_offset[1] = t2->frame_centre_vertical_offset[1];
    r = _isOutSizeOK(s, p1);
    if (r == 0)
        return;
    if (p1->status != 1)
        return;
    if (p2->status != 1)
        return;
    p1->mb_height = (int)((unsigned int)p1->mb_height << 1);
    if (s->csc_output != 0) {
        _csc_storeRefImage(s, p1);
    } else {
        _cpr8((void *)s, (void *)p1);
    }
    p1->mb_height = p1->mb_height >> 1;
    mpeg_mark_picture_output(s);
}

extern char mpeg_ref_image_chain[];

/* Builds a DMA tag chain (two 64-bit tags per entry) at the uncached alias of mpeg_ref_image_chain, then starts DMA
   channel 9 (to scratchpad) on it. */
void dma_ref_image(void *decoder) {
    struct MpegDecoder *s = (struct MpegDecoder *)decoder;
    int m;
    int n;
    int i;
    long *p;
    long tag;
    int lo;
    int hi;
    int r;

    m = s->mb_buf_index;
    p = (long *)(((unsigned int)mpeg_ref_image_chain & 0x0FFFFFFF) | 0x20000000);
    n = s->mb_buf[m].fetch_count;
    i = 0;
    if (n > 0)
        do {
            lo = (int)s->mb_buf[m].luma_ref[i] & 0x0FFFFFFF;
            hi = (int)s->mb_buf[m].chroma_ref[i] & 0x0FFFFFFF;
            tag = 3;
            if (i == n - 1)
                tag = 0;
            p[0] = ((long)lo << 32) | 0x30000030;
            p[2] = ((long)hi << 32) | (tag << 28) | 0x30;
            p += 4;
        } while (++i < n);
    r = disable_interrupts();
    __asm__ __volatile__("sync");
    *(volatile int *)DMA_TO_SPR_SPR_ADDRESS = s->mb_buf[s->mb_buf_index].spr_base;
    *(volatile int *)DMA_TO_SPR_TAG = (int)mpeg_ref_image_chain;
    *(volatile int *)DMA_TO_SPR_COUNT = 0;
    *(volatile int *)DMA_TO_SPR_CONTROL = 0x105;
    if (r != 0) {
        enable_interrupts();
    }
}

/* receiveDataFromIPU (libmpeg.a:mpc.o): kicks off an IPU->main-memory DMA
 * receive. disable_interrupts presumably starts/queries the DMA channel; its
 * result gates whether enable_interrupts (presumably a completion/kick) runs.
 * The three MMIO stores (0x1000B000/10/20 -- D2_CHCR/D2_MADR/D2_QWC, the
 * IPU_to_RAM DMA channel) queue the transfer: MADR = (arg0 physical addr)
 * | 0x80000000 (spr flag), QWC = arg1 >> 4 (bytes -> qwords), CHCR = 0x100
 * (start, from-memory... actually to-memory chain/normal mode).
 */
void receive_data_from_ipu(void *buffer, int size) {
    int r = disable_interrupts();
    HW_REG(DMA_FROM_IPU_ADDRESS) = ((unsigned int)buffer & 0x0FFFFFFF) | 0x80000000;
    HW_REG(DMA_FROM_IPU_COUNT) = size >> 4;
    HW_REG(DMA_FROM_IPU_CONTROL) = 0x100;
    if (r != 0) {
        enable_interrupts();
    }
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0012A2EC);
