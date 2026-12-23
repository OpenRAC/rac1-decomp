#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/mpeg/motion_comp.h"
#include "core/mpeg/mpeg.h"
#include "core/mpeg/demux.h"
#include "asm_functions/executable.h"
#include "core/mpeg/csc.h"
#include "structs/dma_regs.h"
#include "core/libc/sprintf.h"

/*
 * core_text object 0x125630-0x12A2F0. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's MPEG library (libmpeg), its core: the decoder from the picture
 * header down (mpc.o). The section numbers in the comments are those of the
 * standard, ISO/IEC 13818-2. The IPU (IPU_CMD at 0x10002000,
 * IPU_CTRL at 0x10002010) reads the variable-length codes and turns
 * coefficients into blocks; the CPU adds the prediction from older pictures
 * (the mpeg_mc_... routines, hand-written with the EE's 128-bit
 * instructions). Built with Sony's 2.9-ee like the rest of libmpeg.
 *
 * Used only by demux.c and csc.c.
 *
 * In this file, in order:
 *   Prediction of a macroblock: _motionComp0
 *   Slices, macroblocks and motion vectors: ipu_set_mpeg1
 *   The IPU: commands and bits: send_ipu_command
 *   Headers: next_start_code
 *   Pictures: decoding, and choosing buffers: mpeg_dec_picture
 *   Pictures: copying them out: _cpr8
 */

extern void _errMessage(struct MpegDecoder *decoder, char *fmt, int code);
extern void _getAllRefs(struct MpegDecoder *decoder, int bx, int by, int mb_type, int motion_type, int pmv[2][2][2],
                        int mvfs[2][2], int *dmvector);
extern void dma_ref_image(void *);
extern char str_mpeg_invalid_motion_type[];

/* ---- Prediction of a macroblock ---- */

/* Gets one macroblock ready for _doMC: starts the DMA of the pieces of the reference pictures it needs (an intra one
   needs none) and notes where it goes in the picture. Returns 0 for a bad motion type. */
int _motionComp0(void *decoder_arg, int mbAddr, int mbInc, int mbType, int motionType, void *pmv, void *mvfs,
                 void *dmvector) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int intra;
    int x;
    int y;
    int bx;
    int by;
    struct MpegRefImage *ref;

    intra = mbType & MPEG_MB_INTRA;
    y = mbAddr / decoder->mb_width;
    x = mbAddr % decoder->mb_width;
    by = y * 16;
    bx = x * 16;
    if (intra) {
        while ((HW_REG(DMA_TO_SPR_CONTROL) >> 8) & 1)
            ;
        decoder->mb_buf[decoder->mb_buf_index].predicted = 0;
    } else {
        if ((unsigned int)(motionType - 1) >= 3) {
            _errMessage(decoder, str_mpeg_invalid_motion_type, motionType);
            decoder->slice_error = 1;
            return 0;
        }
        _getAllRefs((struct MpegDecoder *)decoder, bx, by, mbType, motionType, pmv, mvfs, dmvector);
        while ((HW_REG(DMA_TO_SPR_CONTROL) >> 8) & 1)
            ;
        dma_ref_image(decoder);
        decoder->mb_buf[decoder->mb_buf_index].predicted = 1;
    }
    if (mbInc == 1 && (mbType & MPEG_MB_PATTERN)) {
        decoder->mb_buf[decoder->mb_buf_index].unk_134 = mbInc;
    } else {
        decoder->mb_buf[decoder->mb_buf_index].unk_134 = 0;
    }
    decoder->mb_buf[decoder->mb_buf_index].intra = intra;
    if (decoder->picture_structure == MPEG_FRAME_PICTURE) {
        decoder->mb_buf[decoder->mb_buf_index].dest =
            (int)decoder->ref_images[2]->data + (x * decoder->ref_images[2]->mb_height + y) * 0x180;
    } else {
        if (decoder->picture_structure == MPEG_BOTTOM_FIELD) {
            ref = decoder->ref_images[10];
        } else {
            ref = decoder->ref_images[6];
        }
        decoder->mb_buf[decoder->mb_buf_index].dest = (int)ref->data + (x * ref->mb_height + y) * 0x180;
    }
    return 1;
}

extern char str_mpeg_invalid_motion_type_a[];
extern char str_mpeg_invalid_motion_type_b[];
extern char str_mpeg_invalid_motion_type_c[];
extern void dualPrimeVector(void *, int DMV[][2], int *, int, int);
extern void _getRef0(struct MpegDecoder *decoder, struct MpegRefImage *ref, int sfield, int dfield, int yofs, int h,
                     int bx, int by, int dx, int dy, int fieldpred, int avg);

/* Lists what to fetch from the reference pictures for a macroblock: from the one before (MPEG_MB_FORWARD), the one
   after (MPEG_MB_BACKWARD), or both, whose average counts. A frame or a field picture, and the motion type, decide how
   many blocks that are.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/sdk/library/_getAllRefs.c, _getAllRefs. */
void _getAllRefs(struct MpegDecoder *decoder, int bx, int by, int mb_type, int motion_type, int pmv[2][2][2],
                 int mvfs[2][2], int *dmvector) {
    int dmv[2][2];
    struct MpegRefImage *refs[2][2];
    int one = 1;
    int avg;
    int currentfield;
    int same = one;

    avg = 0;

    decoder->mb_buf[decoder->mb_buf_index].fetch_count = 0;

    if ((mb_type & MPEG_MB_FORWARD) || decoder->picture_coding_type == MPEG_PICTURE_P) {
        if (decoder->picture_structure == MPEG_FRAME_PICTURE) {
            if (motion_type == 2 || !(mb_type & MPEG_MB_FORWARD)) {
                _getRef0(decoder, decoder->ref_images[0], 0, 0, 0, 16, bx, by, pmv[0][0][0], pmv[0][0][1], 0, 0);
            } else if (motion_type == same) {
                _getRef0(decoder, decoder->ref_images[0], mvfs[0][0], 0, 0, 8, bx, by, pmv[0][0][0], pmv[0][0][1] >> 1,
                         same, 0);
                _getRef0(decoder, decoder->ref_images[0], mvfs[1][0], 1, 0, 8, bx, by, pmv[1][0][0], pmv[1][0][1] >> 1,
                         same, 0);
            } else if (motion_type == 3) {
                dualPrimeVector(decoder, dmv, dmvector, pmv[0][0][0], pmv[0][0][1] >> 1);
                _getRef0(decoder, decoder->ref_images[0], 0, 0, 0, 8, bx, by, pmv[0][0][0], pmv[0][0][1] >> 1, same, 0);
                _getRef0(decoder, decoder->ref_images[0], 1, 0, 0, 8, bx, by, dmv[0][0], dmv[0][1], same, one);
                _getRef0(decoder, decoder->ref_images[0], 1, 1, 0, 8, bx, by, pmv[0][0][0], pmv[0][0][1] >> 1, same, 0);
                _getRef0(decoder, decoder->ref_images[0], 0, 1, 0, 8, bx, by, dmv[1][0], dmv[1][1], same, one);
            } else {
                _errMessage(decoder, str_mpeg_invalid_motion_type_a, motion_type);
            }
        } else {
            currentfield = decoder->picture_structure == MPEG_BOTTOM_FIELD;
            /* Keep the retail stack order: two field choices per reference set. */
            refs[0][0] = decoder->ref_images[4];
            refs[0][1] = decoder->ref_images[8];
            refs[1][0] = decoder->ref_images[5];
            refs[1][1] = decoder->ref_images[9];
            one = 2;
            same = 0;
            if (decoder->picture_coding_type == one && decoder->second_field) {
                same = currentfield != mvfs[0][0];
            }
            if (motion_type == 1 || !(mb_type & MPEG_MB_FORWARD)) {
                _getRef0(decoder, refs[same][mvfs[0][0]], 0, 0, 0, 16, bx, by, pmv[0][0][0], pmv[0][0][1], 0, 0);
            } else if (motion_type == 2) {
                _getRef0(decoder, refs[same][mvfs[0][0]], 0, 0, 0, 8, bx, by, pmv[0][0][0], pmv[0][0][1], 0, 0);
                same =
                    decoder->picture_coding_type == motion_type && decoder->second_field && currentfield != mvfs[1][0];
                _getRef0(decoder, refs[same][mvfs[1][0]], 0, 0, 8, 8, bx, by, pmv[1][0][0], pmv[1][0][1], 0, 0);
            } else if (motion_type == 3) {
                same = decoder->second_field ? motion_type - 2 : 0;
                dualPrimeVector(decoder, dmv, dmvector, pmv[0][0][0], pmv[0][0][1]);
                _getRef0(decoder, refs[0][currentfield], 0, 0, 0, 16, bx, by, pmv[0][0][0], pmv[0][0][1], 0, 0);
                _getRef0(decoder, refs[same][!currentfield], 0, 0, 0, 16, bx, by, dmv[0][0], dmv[0][1], 0, 1);
            } else {
                _errMessage(decoder, str_mpeg_invalid_motion_type_b, motion_type);
            }
        }
        avg = 1;
    }

    if (mb_type & MPEG_MB_BACKWARD) {
        if (decoder->picture_structure == MPEG_FRAME_PICTURE) {
            same = 1;
            if (motion_type == 2) {
                _getRef0(decoder, decoder->ref_images[1], 0, 0, 0, 16, bx, by, pmv[0][1][0], pmv[0][1][1], 0, avg);
            } else {
                _getRef0(decoder, decoder->ref_images[1], mvfs[0][1], 0, 0, 8, bx, by, pmv[0][1][0], pmv[0][1][1] >> 1,
                         same, avg);
                _getRef0(decoder, decoder->ref_images[1], mvfs[1][1], 1, 0, 8, bx, by, pmv[1][1][0], pmv[1][1][1] >> 1,
                         same, avg);
            }
        } else if (motion_type == 1) {
            _getRef0(decoder, mvfs[0][1] ? decoder->ref_images[9] : decoder->ref_images[5], 0, 0, 0, 16, bx, by,
                     pmv[0][1][0], pmv[0][1][1], 0, avg);
        } else if (motion_type == 2) {
            _getRef0(decoder, mvfs[0][1] ? decoder->ref_images[9] : decoder->ref_images[5], 0, 0, 0, 8, bx, by,
                     pmv[0][1][0], pmv[0][1][1], 0, avg);
            _getRef0(decoder, mvfs[1][1] ? decoder->ref_images[9] : decoder->ref_images[5], 0, 0, 8, 8, bx, by,
                     pmv[1][1][0], pmv[1][1][1], 0, avg);
        } else {
            _errMessage(decoder, str_mpeg_invalid_motion_type_c, motion_type);
        }
    }
}

extern MpegMcFunc mpeg_luma_mc_functions[];
extern MpegMcFunc mpeg_chroma_mc_functions[];

/* Lists one prediction from REF (luma, then both chroma) in the macroblock buffer: what the DMA has to bring, and the
   routines that _doMC runs on it, which average with what is there when AVG is set. */
void _getRef0(struct MpegDecoder *decoder, struct MpegRefImage *ref, int sfield, int dfield, int yofs, int h, int bx,
              int by, int dx, int dy, int fieldpred, int avg) {
    struct MpegMcFetch *luma;
    struct MpegMcFetch *chroma;
    u8 *mc;
    int n, x, y, mbx, mby, ly, lx, v, base, code, mb;
    int cmvx, cmvy, chroma_h, cmbx, cmby;
    int xh, yh, cyo, o0, o1;
    u8 *data;

    n = decoder->mb_buf[decoder->mb_buf_index].fetch_count;
    mc = decoder->mc_work;
    luma = &decoder->mb_buf[decoder->mb_buf_index].luma[n];
    chroma = &decoder->mb_buf[decoder->mb_buf_index].chroma[n];

    x = (dx >> 1) + bx;
    if (fieldpred) {
        y = ((dy >> 1) << 1) + yofs + (by + sfield);
    } else {
        y = (dy >> 1) + yofs + (by + sfield);
    }
    mbx = x >> 4;
    mby = y >> 4;
    mb = mbx * ref->mb_height + mby;
    luma->x = x - (mbx << 4);
    luma->addr = mc + ((dfield + yofs) << 5);
    ly = y - (mby << 4);
    yh = dy & 1;
    xh = dx & 1;
    if (yh) {
        if (ly + (h << fieldpred) >= 16) {
            v = (16 >> fieldpred) - (ly >> fieldpred) - 1;
            luma->n0 = v;
            luma->n1 = h - v;
        } else {
            luma->n0 = h;
            luma->n1 = 0;
        }
    } else {
        if (ly + (h << fieldpred) >= 17) {
            v = (16 >> fieldpred) - (ly >> fieldpred);
            luma->n0 = v;
            luma->n1 = h - v;
        } else {
            luma->n0 = h;
            luma->n1 = 0;
        }
    }
    base = decoder->mb_buf[decoder->mb_buf_index].spr_base + n * 0x600;
    cmvx = dx / 2;
    o0 = ly << 4;
    luma->p0 = (u8 *)(base + o0);
    o1 = o0 + 0x300;
    luma->p1 = (u8 *)(base + o1);
    luma->step = 16 << fieldpred;
    cmvy = dy / 2;
    code = (avg << 2) | (xh << 1) | yh;

    chroma_h = h >> 1;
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
    chroma->x = x - (cmbx << 3);
    chroma->addr = mc + (((dfield + cyo) << 4) + 0x200);
    ly = y - (cmby << 3);
    if (yh) {
        if (ly + (chroma_h << fieldpred) >= 8) {
            v = (8 >> fieldpred) - (ly >> fieldpred) - 1;
            chroma->n0 = v;
            chroma->n1 = chroma_h - v;
        } else {
            chroma->n0 = chroma_h;
            chroma->n1 = 0;
        }
    } else {
        if (ly + (chroma_h << fieldpred) >= 9) {
            v = (8 >> fieldpred) - (ly >> fieldpred);
            chroma->n0 = v;
            chroma->n1 = chroma_h - v;
        } else {
            chroma->n0 = chroma_h;
            chroma->n1 = 0;
        }
    }
    chroma->step = 8 << fieldpred;
    decoder->mb_buf[decoder->mb_buf_index].luma_func[n] = mpeg_luma_mc_functions[code];
    data = ref->data;
    {
        int c0 = (ly << 3) + 0x100;
        int c1 = (ly << 3) + 0x400;
        u8 *a0 = (u8 *)((((cmbx - mbx) << 1) + (cmby - mby)) * 0x180 + base + c0);
        u8 *a1 = (u8 *)((((cmbx - mbx) << 1) + (cmby - mby)) * 0x180 + base + c1);
        chroma->p1 = a1;
        chroma->p0 = a0;
    }
    decoder->mb_buf[decoder->mb_buf_index].luma_ref[n] = data + mb * 0x180;
    decoder->mb_buf[decoder->mb_buf_index].chroma_ref[n] = data + (mb + ref->mb_height) * 0x180;
    decoder->mb_buf[decoder->mb_buf_index].chroma_func[n] = mpeg_chroma_mc_functions[(avg << 2) | (xh << 1) | yh];
    decoder->mb_buf[decoder->mb_buf_index].fetch_count++;
}

extern char intra_skip_mb_error_message[];

/* _doMC: finishes the macroblock in buffer IDX: copies its predictions from the older pictures, then writes it to the
   picture: the IPU's blocks alone (intra), the prediction alone (skipped), or both added together. */
void _doMC(void *decoder_arg, int idx) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int i;

    if (decoder->mb_buf[idx].predicted != 0) {
        for (i = 0; i < decoder->mb_buf[idx].fetch_count; i++) {
            decoder->mb_buf[idx].luma_func[i](&decoder->mb_buf[idx].luma[i]);
            decoder->mb_buf[idx].chroma_func[i](&decoder->mb_buf[idx].chroma[i]);
        }
    }
    if (decoder->mb_buf[idx].intra != 0 && decoder->mb_buf[idx].skipped != 0) {
        _Error(decoder, intra_skip_mb_error_message);
    }
    if (decoder->mb_buf[idx].intra != 0) {
        mpeg_clamp_pack_block(decoder->mb_buf[idx].dest, decoder->mb_buf[idx].ipu_out);
    } else if (decoder->mb_buf[idx].skipped != 0) {
        mpeg_clamp_pack_block(decoder->mb_buf[idx].dest, (int)decoder->mc_work);
    } else {
        mpeg_add_block_clamp(decoder->mb_buf[idx].dest, (int)decoder->mc_work, decoder->mb_buf[idx].ipu_out);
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

/* ---- Slices, macroblocks and motion vectors ---- */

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
#define D3_CHCR ((volatile unsigned int *)DMA_FROM_IPU_CONTROL)
#define D3_QWC ((volatile unsigned int *)DMA_FROM_IPU_COUNT)
#define D4_CHCR ((volatile unsigned int *)DMA_TO_IPU_CONTROL)
#define D4_QWC ((volatile unsigned int *)DMA_TO_IPU_COUNT)
#define D_ENABLER ((volatile unsigned int *)DMA_HOLD_READ)
#define D_ENABLEW ((volatile unsigned int *)DMA_HOLD_WRITE)

/* _waitBdecOut (libmpeg): waits until the IPU has put out the blocks it decoded, and takes over its place in the bit
   stream. After an IPU error it resets the IPU and stops the DMA from it, and returns 0, else 1.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
int _waitBdecOut(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int cb1[8];
    int cb2[8];
    int ret;
    int interrupts_were_on;
    unsigned int bp;
    long top;
    unsigned int bits_used;

    ret = 1;
    wait_ipu_idle(decoder);
    if (*D3_QWC != 0 && !(*IPU_CTRL & 0x4000)) {
        do {
            if (*D4_QWC == 0 && !(*D4_CHCR & 0x100)) {
                cb1[0] = MPEG_CB_NODATA;
                dispatch_mpeg_callback((int)decoder->mpeg, cb1);
            }
        } while (*D3_QWC != 0 && !(*IPU_CTRL & 0x4000));
    }
    bp = *IPU_BP;
    top = *IPU_TOP;
    decoder->bit_buffer = top;
    if (top < 0) {
        bits_used = bp & 0x1F;
        decoder->bit_count = bits_used ? 32 - bits_used : 0;
    } else {
        decoder->bit_count = 32;
    }
    if (*IPU_CTRL & 0x4000) {
        _Error(decoder, bdec_error_message);
        cb2[0] = MPEG_CB_STOP_DMA;
        dispatch_mpeg_callback((int)decoder->mpeg, cb2);
        *(unsigned int *)IPU_CONTROL = 0x40000000; /* IPU_CTRL: reset */
        cb2[0] = MPEG_CB_RESTART_DMA;
        dispatch_mpeg_callback((int)decoder->mpeg, cb2);
        interrupts_were_on = disable_interrupts();
        *D_ENABLEW = *D_ENABLER | 0x10000;
        *D3_CHCR = 0;
        *D_ENABLEW = *D_ENABLER & ~0x10000;
        if (interrupts_were_on) {
            enable_interrupts();
        }
        ret = 0;
        *D3_QWC = 0;
    }
    return ret;
}

/* ipu_vdec returns a short. */
extern short ipu_vdec(int, int);

/* Get_dmvector: the small vector difference of dual prime prediction, by the IPU's code table 3. */
short mpeg_get_dmvector(int decoder) {
    return ipu_vdec(decoder, 3);
}

/* dualPrimeVector (mpc.o): Dual_Prime_Arithmetic() of ISO/IEC 13818-2 7.6.3.6: the vectors for the field of the other
 * parity, from the one in the stream. Same steps as motion.c of the public reference decoder, mpeg2decode. Picture
 * structure 3 is a frame, 1 a top field.
 */
void dualPrimeVector(void *decoder_arg, int DMV[][2], int *dmvector, int mvx, int mvy) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)((char *)decoder_arg);

    if (decoder->picture_structure == MPEG_FRAME_PICTURE) {
        int top_field_first = decoder->top_field_first;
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
        if (decoder->picture_structure == MPEG_TOP_FIELD) {
            DMV[0][1]--;
        } else {
            DMV[0][1]++;
        }
    }
}

extern char str_mpeg_invalid_mb_addr_inc[];
extern int _peepBit(void *, int);
extern void _flushBuf(void *, int);

/* Reads macroblock_address_increment (with escapes and stuffing). Returns 1 on a bad code. */
int mb_address_increment(void *decoder_arg) {
    char *decoder = (char *)decoder_arg;
    unsigned int code;
    int val = 0;
    int cont;
    int ret;

    do {
        code = ipu_vdec((int)decoder, 0);
        switch (code) {
            case MPEG_MBA_ESCAPE:
                cont = 1;
                val += 33;
                break;
            case MPEG_MBA_NO_CODE:
                ret = _peepBit(decoder, 11);
                if (((struct MpegDecoder *)decoder)->is_mpeg2 != 0 && ret == 15) {
                    _flushBuf(decoder, 11);
                    cont = 1;
                } else {
                    _errMessage(decoder, str_mpeg_invalid_mb_addr_inc, code);
                    ((struct MpegDecoder *)decoder)->slice_error = 1;
                    return 1;
                }
                break;
            case MPEG_MBA_STUFFING:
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

/* Decodes the slices of one picture, macroblock by macroblock. Returns 1 when the end of the picture was reached
   without an error. */
int _pictureData0(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)((char *)decoder_arg);
    int count;
    int ret;

    decoder->mb_buf_index = 0;
    decoder->unk_814 = 0;

    count = decoder->mb_width * decoder->mb_height;
    if (decoder->picture_structure != MPEG_FRAME_PICTURE) {
        count >>= 1;
    }

    do {
        ret = _slice0(decoder, count);
    } while (ret == 1 || ret == 3);

    wait_ipu_idle(decoder);
    if (_waitBdecOut(decoder) == 0) {
        ret = 2;
    }

    while (((HW_REG(DMA_TO_SPR_CONTROL) >> 8) & 1) != 0)
        ;

    if (ret == 0) {
        _doMC(decoder, (unsigned int)decoder->mb_buf_index < 1);
    }

    if ((unsigned int)(ret - 1) < 2) {
        _Error(decoder, skip_to_next_picture_error_message);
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
int _sliceA0(void *decoder_arg, int mbCount, int *mbAddrOut, int *mbIncOut, void *pmv) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)((char *)decoder_arg);
    int *PMV = (int *)pmv;
    unsigned int code;
    int sliceB_result;
    int mbInc;
    int row;

    decoder->slice_error = 0;
    next_start_code(decoder);
    code = _peepBit(decoder, 32);

    if ((unsigned int)(code - 0x101) >= 0xAF) {
        _errMessage(decoder, str_mpeg_slice_start_code_range, code);
        return 2;
    }

    _flushBuf(decoder, 0x20);
    sliceB_result = _sliceB(decoder);
    mbInc = mb_address_increment((char *)decoder);
    *mbIncOut = mbInc;

    if (decoder->slice_error != 0) {
        _Error(decoder, slice_setup_error_message);
        return 1;
    }

    row = (sliceB_result << 7) + (int)(code & 0xFF) - 1;
    *mbAddrOut = row * (decoder->mb_width) + mbInc - 1;
    *mbIncOut = 1;
    decoder->dc_reset = 1;
    PMV[5] = 0;
    PMV[4] = 0;
    PMV[1] = 0;
    PMV[0] = 0;
    PMV[7] = 0;
    PMV[6] = 0;
    PMV[3] = 0;
    PMV[2] = 0;
    return 0;
}

extern int _sliceA0(void *, int, int *, int *, void *);
extern int mb_address_increment(void *);

extern char too_many_macroblocks_error_message[];
extern int _decMB0(void *, int *, int *, int *, void *, void *, void *);
extern int _motionComp0(void *, int, int, int, int, void *, void *, void *);

/* _slice0 (mpc.o): decodes the macroblocks from one slice header on. Two run at a time: while the IPU decodes one, the
 * CPU finishes the one before it (_doMC), in the other of the two buffers. Each round waits for the IPU's blocks,
 * looks for a new slice when the last address increment is used up, and decodes the next macroblock (_decMB0) or fills
 * in a skipped one (_skipMB0). Returns 0 at the end of the picture and 1 to 3 on an error or a new slice.
 */
int _slice0(void *decoder_arg, int mbCount) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)((char *)decoder_arg);
    int mbAddr = 0;
    int mbInc = 0;
    int mbType, motionType, dctType;
    int PMV[8];
    int mvfs[4];
    int dmvector[4];
    int r;

    r = _sliceA0(decoder, mbCount, &mbAddr, &mbInc, PMV);
    if (r != 0) {
        return r;
    }
    decoder->slice_error = 0;

    for (;;) {
        int mbIdx;

        if (!(mbAddr < mbCount)) {
            return 0;
        }

        mbIdx = decoder->mb_buf_index;
        decoder->mb_buf[mbIdx].skipped = 0;
        r = _waitBdecOut(decoder);
        if (r == 0) {
            return 2;
        }

        if (mbInc == 0) {
            int nextBits = _peepBit(decoder, 23);
            if (nextBits == 0) {
                decoder->slice_error = 0;
                return 3;
            }
            if (decoder->slice_error != 0) {
                decoder->slice_error = 0;
                return 3;
            }

            mbInc = mb_address_increment((char *)decoder);
            if (decoder->slice_error != 0) {
                decoder->slice_error = 0;
                return 1;
            }
        }

        if (!(mbAddr < mbCount)) {
            _Error(decoder, too_many_macroblocks_error_message);
            return 2;
        }

        if (mbInc == 1) {
            r = _decMB0(decoder, &mbType, &motionType, &dctType, PMV, mvfs, dmvector);
            if (r == 0) {
                decoder->slice_error = 0;
                return 1;
            }
        } else {
            r = _skipMB0((char *)decoder, PMV, &motionType, mvfs, &mbType);
            if (r == 0) {
                decoder->slice_error = 0;
                return 2;
            }
        }

        r = _motionComp0(decoder, mbAddr, mbInc, mbType, motionType, PMV, mvfs, dmvector);
        if (r == 0) {
            decoder->slice_error = 0;
            return 2;
        }

        if (mbAddr != 0) {
            int bufIdx = decoder->mb_buf_index;
            _doMC(decoder, bufIdx ^ 1);
        }

        mbAddr = mbAddr + 1;
        decoder->mb_buf_index ^= 1;
        mbInc = mbInc - 1;
    }
}

extern char skipped_macroblock_in_i_picture_error_message[];

/* A skipped macroblock (ISO/IEC 13818-2 7.6.6): it is the prediction alone, with no difference to add. Clears the
   forward vectors in a P picture, sets the motion type (and the field to take from in a field picture) and takes the
   intra bit off the macroblock type. In an I picture it is an error: it is reported and 0 is returned. */
int _skipMB0(void *decoder_arg, int *pmv, int *motionType, int *mvfs, int *mbType) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int idx;
    int ret = 1;
    int bottom_field;
    int mask;

    idx = decoder->mb_buf_index;
    decoder->mb_buf[idx].skipped = 1;
    decoder->dc_reset = 1;

    if (decoder->picture_coding_type == MPEG_PICTURE_P) {
        pmv[5] = 0;
        pmv[4] = 0;
        pmv[1] = 0;
        pmv[0] = 0;
    }

    if (decoder->picture_structure == MPEG_FRAME_PICTURE) {
        *motionType = 2;
    } else {
        *motionType = 1;
        bottom_field = (decoder->picture_structure == MPEG_BOTTOM_FIELD);
        mvfs[1] = bottom_field;
        *mvfs = bottom_field;
    }

    if (decoder->picture_coding_type == MPEG_PICTURE_I) {
        _Error(decoder_arg, skipped_macroblock_in_i_picture_error_message);
        ret = 0;
    }
    mask = *mbType;
    mask &= ~1;
    *mbType = mask;
    return ret;
}

extern char invalid_macroblock_type_error_message[];

extern void motion_vector(void *, int *, int *, int, int, int, int, int);
extern void motion_vectors(void *, int PMV[][2][2], int *, int mvfs[][2], int, int, int, int, int, int, int);
extern void receive_data_from_ipu(void *, int);
extern void send_ipu_command(char *, unsigned int);

/* Decodes one macroblock's modes and motion vectors through the IPU VLC engine (libmpeg _decMB0). Adapted from
   Lombyte's project (GPL-3.0) for PAL: sdk/library/_decMB0.c, _decMB0. */
int _decMB0(void *decoder_arg, int *mbType, int *motionType, int *dctType, void *pmv, void *mvfs, void *dmvector) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int *PMV = pmv;
    int *dct_type_out;
    int *mvfs_out;
    int mb_type;
    int motion_vector_count;
    int mv_format;
    int mvscale;
    int dual_prime;
    int forward_r_size;
    int backward_r_size;
    int coding_type;
    int dct_type;
    int two;
    unsigned int mb_bits;
    unsigned int dc_bits;

    *IPU_CTRL = (*IPU_CTRL & 0xF8FFFFFF) | (decoder->picture_coding_type << 24);
    dct_type_out = dctType;
    mvfs_out = mvfs;
    mb_type = ipu_vdec((int)decoder, 1);
    *mbType = mb_type;
    if (mb_type == 0) {
        _Error(decoder, invalid_macroblock_type_error_message);
        decoder->slice_error = 1;
        return 0;
    }
    if (mb_type & 0xC) {
        if (decoder->picture_structure == MPEG_FRAME_PICTURE && decoder->frame_pred_frame_dct != 0) {
            *motionType = 2;
        } else {
            *motionType = _nextBit(decoder, 2);
        }
    } else if ((mb_type & 1) && decoder->concealment_motion_vectors != 0) {
        *motionType = ((decoder->picture_structure ^ 3) == 0) ? 2 : 1;
    }
    if (decoder->picture_structure == MPEG_FRAME_PICTURE) {
        motion_vector_count = ((*motionType ^ 1) == 0) ? 2 : 1;
        mv_format = *motionType == 2;
    } else {
        two = 2;
        mv_format = 0;
        motion_vector_count = ((*motionType ^ two) == 0) ? 2 : 1;
    }
    mvscale = 0;
    dual_prime = *motionType == 3;
    if (mv_format == 0) {
        mvscale = decoder->picture_structure == MPEG_FRAME_PICTURE;
    }
    dct_type = 0;
    if (decoder->picture_structure == MPEG_FRAME_PICTURE && decoder->frame_pred_frame_dct == 0 &&
        (*mbType & (MPEG_MB_INTRA | MPEG_MB_PATTERN)) != 0) {
        dct_type = _nextBit(decoder, 1);
    } else {
        dct_type = 0;
    }
    *dct_type_out = dct_type;
    if (*mbType & MPEG_MB_QUANT) {
        decoder->quantiser_scale_code = _nextBit(decoder, 5);
    }
    if ((*mbType & MPEG_MB_FORWARD) || ((*mbType & MPEG_MB_INTRA) && decoder->concealment_motion_vectors != 0)) {
        if (decoder->is_mpeg2 != 0) {
            motion_vectors(decoder, PMV, dmvector, mvfs_out, 0, motion_vector_count, mv_format,
                           decoder->f_code_forward_h - 1, decoder->f_code_forward_v - 1, dual_prime, mvscale);
        } else {
            forward_r_size = decoder->forward_f_code - 1;
            motion_vector(decoder, PMV, dmvector, forward_r_size, forward_r_size, 0, 0,
                          decoder->full_pel_forward_vector);
        }
    }
    if (decoder->slice_error != 0) {
        return 0;
    }
    if (*mbType & MPEG_MB_BACKWARD) {
        if (decoder->is_mpeg2 != 0) {
            motion_vectors(decoder, PMV, dmvector, mvfs_out, 1, motion_vector_count, mv_format,
                           decoder->f_code_backward_h - 1, decoder->f_code_backward_v - 1, 0, mvscale);
        } else {
            backward_r_size = decoder->backward_f_code - 1;
            motion_vector(decoder, PMV + 2, dmvector, backward_r_size, backward_r_size, 0, 0,
                          decoder->full_pel_backward_vector);
        }
    }
    if (decoder->slice_error != 0) {
        return 0;
    }
    if ((*mbType & MPEG_MB_INTRA) && decoder->concealment_motion_vectors != 0) {
        _flushBuf(decoder, 1);
    }
    if ((*mbType & (MPEG_MB_INTRA | MPEG_MB_PATTERN)) != 0) {
        receive_data_from_ipu((void *)decoder->mb_buf[decoder->mb_buf_index].ipu_out, 0x300);
        wait_ipu_idle(decoder);
        mb_bits = ((*mbType & MPEG_MB_INTRA) << 27) | (decoder->quantiser_scale_code << 16);
        dc_bits = (decoder->dc_reset << 26) | 0x20000000;
        send_ipu_command((char *)decoder, (mb_bits | dc_bits) | (*dct_type_out << 25));
    } else {
        decoder->mb_buf[decoder->mb_buf_index].skipped = 1;
    }
    decoder->dc_reset = 0;
    if (decoder->slice_error != 0) {
        return 0;
    }
    if (((*mbType & MPEG_MB_INTRA) || (decoder->dc_reset = 1, (*mbType & MPEG_MB_INTRA) != 0)) &&
        decoder->concealment_motion_vectors == 0) {
        PMV[5] = 0;
        PMV[4] = 0;
        PMV[1] = 0;
        PMV[0] = 0;
        PMV[7] = 0;
        PMV[6] = 0;
        PMV[3] = 0;
        PMV[2] = 0;
    }
    coding_type = decoder->picture_coding_type;
    if (coding_type == 2) {
        if (!(*mbType & (MPEG_MB_INTRA | MPEG_MB_FORWARD))) {
            PMV[0] = (PMV[1] = (PMV[4] = (PMV[5] = 0)));
            if (decoder->picture_structure == MPEG_FRAME_PICTURE) {
                *motionType = coding_type;
            } else {
                *motionType = 1;
                *mvfs_out = decoder->picture_structure == MPEG_BOTTOM_FIELD;
            }
        }
    }
    return 1;
}

/* decode_motion_vector (mpc.o): one component of a motion vector from its code and rest bits, wrapped into the range
 * that R_SIZE allows. Same steps as motion.c of mpeg2decode. FULL_PEL_VECTOR is for MPEG-1.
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

/* motionVectors (mpc.o): motion_vectors() of ISO/IEC 13818-2 6.2.5.2: one vector, or two for the field and 16 x 8
 * kinds, each with the choice of the field it points into. Same steps as motion.c of mpeg2decode.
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

/* motionVector (mpc.o): motion_vector() of ISO/IEC 13818-2 6.2.5.2.1: the codes of both components, read by the IPU
 * (its code table 2 for motion_code), and the dual prime difference when there is one.
 */
void motion_vector(void *decoder_arg, int *PMV, int *dmvector, int h_r_size, int v_r_size, int dmv, int mvscale,
                   int full_pel_vector) {
    char *decoder = (char *)decoder_arg;
    int motion_code;
    int motion_residual;

    motion_code = ipu_vdec((int)decoder, 2);
    motion_residual = (h_r_size != 0 && motion_code != 0) ? _nextBit(decoder, h_r_size) : 0;
    decode_motion_vector(PMV, h_r_size, motion_code, motion_residual, full_pel_vector);
    if (dmv) {
        dmvector[0] = mpeg_get_dmvector((int)decoder);
    }

    motion_code = ipu_vdec((int)decoder, 2);
    motion_residual = (v_r_size != 0 && motion_code != 0) ? _nextBit(decoder, v_r_size) : 0;
    if (mvscale) {
        PMV[1] >>= 1;
    }
    decode_motion_vector(PMV + 1, v_r_size, motion_code, motion_residual, full_pel_vector);
    if (mvscale) {
        PMV[1] <<= 1;
    }
    if (dmv) {
        dmvector[1] = mpeg_get_dmvector((int)decoder);
    }
}

/* ---- The IPU: commands and bits ---- */

extern int IpuCommandTable[];

/* Gives the IPU a command. ipu_cmd_status gets its entry of IpuCommandTable: 1 when the command leaves no bits for
   bit_buffer, so that _peepBit and _nextBit have to ask for them again; 0 for BDEC, VDEC and FDEC. */
void send_ipu_command(char *decoder, unsigned int command) {
    volatile int *reg = (volatile int *)IPU_COMMAND;
    *reg = command;
    ((struct MpegDecoder *)decoder)->ipu_cmd_status = IpuCommandTable[command >> 28];
}

/* Waits until the IPU is idle or reports an error (IPU_CTRL, busy bit 31 and error bit 14). Every 5001 looks it runs
   the no-data callback, since the IPU may be waiting for input. */
void wait_ipu_idle(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int counter = 0;

    while ((*(volatile int *)IPU_CONTROL & 0x80004000) == 0x80000000) {
        if (counter++ >= 0x1389) {
            dispatch_mpeg_cb_nodata((int)decoder->mpeg);
            counter = 0;
        }
    }
}

/*
 * Waits for the result of an IPU command: IPU_CMD stays negative (bit 63) until it is there. Waits as wait_ipu_idle
 * does. Returns the 64-bit register; its low half is the result. Both registers are read in the condition itself, as
 * in retail.
 */
long wait_ipu_cmd_result(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    long v;
    int counter = 0;
    while ((v = *(volatile long *)IPU_COMMAND) < 0 && (*(volatile int *)IPU_CONTROL & 0x4000) == 0) {
        if (counter++ >= 0x1389) {
            dispatch_mpeg_cb_nodata((int)decoder->mpeg);
            counter = 0;
        }
    }
    return v;
}

#define IPU_CMD ((volatile unsigned long *)IPU_COMMAND)
#define IPU_CTRL ((volatile unsigned int *)IPU_CONTROL)
#define IPU_BP ((volatile unsigned int *)IPU_POSITION)
#define IPU_TOP ((unsigned long *)IPU_INPUT_TOP)

/* _ipuVdec (libmpeg): lets the IPU decode the next code of the bit stream with table tbl, and waits for it. Returns
   the value, the low 16 bits of the result; slice_error is set when the whole result is 0 and cleared otherwise.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
short ipu_vdec(int decoder_arg, int tbl) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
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
            dispatch_mpeg_cb_nodata((int)decoder->mpeg);
            j = 0;
        }
    }
    cmd = (tbl << 26) | 0x30000000;
    *(volatile unsigned int *)IPU_CMD = cmd;
    decoder->ipu_cmd_status = IpuCommandTable[(int)cmd >> 28];
    r = *IPU_CMD;
    while (r < 0) {
        if (i++ > 5000) {
            dispatch_mpeg_cb_nodata((int)decoder->mpeg);
            i = 0;
        }
        r = *IPU_CMD;
    }
    bp = *IPU_BP;
    top = *IPU_TOP;
    decoder->bit_buffer = top;
    if (top < 0) {
        decoder->bit_count = -(bp & 0x1F) & 0x1F;
    } else {
        decoder->bit_count = 32;
    }
    decoder->slice_error = (int)r == 0;
    return (short)r;
}

/* _peepBit: return the next count bits of the IPU bit stream without
   consuming them, refilling the 32-bit window from the IPU (FDEC) when
   it runs short and nudging the callback while the IPU stays busy.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
int _peepBit(void *decoder_arg, int count) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int counter;

    if (decoder->ipu_cmd_status == 0 && decoder->bit_count >= count) {
        goto done;
    }
    counter = 0;
    if ((HW_REG(IPU_CONTROL) & 0x80004000) == 0x80000000) {
        do {
            if (counter++ >= 0x1389) {
                dispatch_mpeg_cb_nodata((int)decoder->mpeg);
                counter = 0;
            }
        } while ((HW_REG(IPU_CONTROL) & 0x80004000) == 0x80000000);
    }
    HW_REG(IPU_COMMAND) = 0x40000000;
    decoder->ipu_cmd_status = IpuCommandTable[4];
    decoder->bit_buffer = wait_ipu_cmd_result(decoder);
    decoder->bit_count = 0x20;
done:
    return (unsigned int)decoder->bit_buffer >> (0x20 - count);
}

/*
 * Flush_Buffer: takes BITS bits from the IPU's input (command FDEC, 0x40000000) and keeps the next 32 in bit_buffer.
 */
void _flushBuf(void *decoder_arg, int bits) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int counter = 0;
    unsigned int cmd;

    while ((*(volatile int *)IPU_CONTROL & 0x80004000) == 0x80000000) {
        if (counter++ >= 0x1389) {
            dispatch_mpeg_cb_nodata((int)decoder->mpeg);
            counter = 0;
        }
    }
    cmd = bits | 0x40000000;
    *(volatile int *)IPU_COMMAND = cmd;
    decoder->ipu_cmd_status = IpuCommandTable[cmd >> 28];
    decoder->bit_buffer = wait_ipu_cmd_result(decoder_arg);
    decoder->bit_count = 0x20;
}

/* _nextBit (mpc.o): Get_Bits: the next N bits of the IPU's input, which it takes. Asks the IPU for 32 bits first when
 * too few are known. The index into IpuCommandTable has its own local, as in retail.
 */
int _nextBit(void *decoder_arg, int n) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int counter = 0;
    unsigned int cmd;
    unsigned int idx;
    unsigned int oldBits;
    unsigned int result;

    while ((*(volatile int *)IPU_CONTROL & 0x80004000) == 0x80000000) {
        if (counter++ >= 0x1389) {
            dispatch_mpeg_cb_nodata((int)decoder->mpeg);
            counter = 0;
        }
    }

    if (decoder->ipu_cmd_status != 0 || decoder->bit_count < n) {
        *(volatile int *)IPU_COMMAND = 0x40000000;
        decoder->ipu_cmd_status = IpuCommandTable[4];
        decoder->bit_buffer = wait_ipu_cmd_result(decoder);
    }

    decoder->bit_count = 0x20;
    oldBits = (unsigned int)decoder->bit_buffer;
    cmd = n | 0x40000000;
    idx = cmd >> 28;
    HW_REG(IPU_COMMAND) = cmd;
    result = oldBits >> (0x20 - n);
    decoder->ipu_cmd_status = IpuCommandTable[idx];
    decoder->bit_buffer = wait_ipu_cmd_result(decoder);
    return result;
}

/* ---- Headers ---- */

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

/* _nextHeader (mpc.o): reads headers up to the next picture: sequence (0x1B3), group of pictures (0x1B8), picture
 * (0x100); other start codes are passed over. After a picture header it asks the movie player for the picture's time
 * stamps (callback MPEG_CB_TIME_STAMP, which fills in PTS and DTS). Returns the type of the picture, 0 at the end of
 * the sequence (0x1B7).
 */
int mpeg_next_header(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    unsigned int code;
    Buf18 buf;

    for (;;) {
        next_start_code(decoder);
        code = _nextBit(decoder, 32);
        switch (code) {
            case MPEG_SEQUENCE_HEADER_CODE:
                _sequenceHeader(decoder);
                break;
            case MPEG_GROUP_START_CODE:
                _groupOfPicturesHeader(decoder);
                break;
            case MPEG_PICTURE_START_CODE:
                picture_header(decoder);
                buf.n = MPEG_CB_TIME_STAMP;
                buf.v[0] = -1;
                buf.v[1] = -1;
                dispatch_mpeg_callback((int)decoder->mpeg, &buf);
                decoder->dts = buf.v[1];
                decoder->pts = buf.v[0];
                return decoder->picture_coding_type;
            case MPEG_SEQUENCE_END_CODE:
                return MPEG_PICTURE_NONE;
        }
    }
}

extern void update_temp_track_data(void *, int);

/* _pictureHeader (mpc.o): picture_header() of ISO/IEC 13818-2 6.2.3: the type of the picture, the MPEG-1 vector fields
 * for P (2) and B (3) pictures, the extensions, and then the number of the frame.
 */
void picture_header(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int temporal_reference = _nextBit(decoder, 10);

    decoder->picture_coding_type = _nextBit(decoder, 3); /* picture_coding_type */
    _nextBit(decoder, 16); /* vbv_delay, discarded */

    if ((unsigned int)(decoder->picture_coding_type - MPEG_PICTURE_P) < 2) {
        decoder->full_pel_forward_vector = _nextBit(decoder, 1); /* full_pel_forward_vector */
        decoder->forward_f_code = _nextBit(decoder, 3); /* forward_f_code */
    }
    if (decoder->picture_coding_type == MPEG_PICTURE_B) {
        decoder->full_pel_backward_vector = _nextBit(decoder, 1); /* full_pel_backward_vector */
        decoder->backward_f_code = _nextBit(decoder, 3); /* backward_f_code */
    }

    extra_bit_information(decoder); /* extra_bit_information */
    _extensionAndUserData(decoder); /* extension_and_user_data */
    update_temp_track_data(decoder, temporal_reference); /* Update_Temporal_Reference_Tacking_Data */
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
void _extensionAndUserData(void *decoder_arg) {
    char *decoder = (char *)decoder_arg;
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

    next_start_code(decoder);
    while ((code = _peepBit(decoder, 32)) == MPEG_EXTENSION_START_CODE || code == MPEG_USER_DATA_START_CODE) {
        if (code == MPEG_EXTENSION_START_CODE) {
            _flushBuf(decoder, 32);
            ext_id = _nextBit(decoder, 4);
            ext_id = ext_id <= 10 ? ext_id : 0;
            funcs[ext_id](decoder);
            next_start_code(decoder);
        } else {
            _flushBuf(decoder, 32);
            next_start_code(decoder);
        }
    }
}

/* _pictureCodingExtension: parse an MPEG-2 picture coding extension:
   the four f_codes, intra DC precision, q_scale_type, intra VLC format
   and alternate scan straight into IPU_CONTROL, the rest into
   the decoder state; the composite display fields are skipped. Adapted
   from Lombyte's project (GPL-3.0) for PAL. */
void _pictureCodingExtension(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int structure;
    int ctrl_qst;
    int ctrl_ivf;
    int ctrl_as;

    decoder->f_code_forward_h = _nextBit(decoder, 4);
    decoder->f_code_forward_v = _nextBit(decoder, 4);
    decoder->f_code_backward_h = _nextBit(decoder, 4);
    decoder->f_code_backward_v = _nextBit(decoder, 4);
    *(int *)IPU_CONTROL = (*(int *)IPU_CONTROL & 0xFFFCFFFF) | (_nextBit(decoder, 2) << 0x10);
    structure = _nextBit(decoder, 2);
    decoder->picture_structure = structure;
    if (decoder->first_picture_structure == 0) {
        decoder->first_picture_structure = structure;
    }
    decoder->top_field_first = _nextBit(decoder, 1);
    decoder->frame_pred_frame_dct = _nextBit(decoder, 1);
    decoder->concealment_motion_vectors = _nextBit(decoder, 1);
    ctrl_qst = (HW_REG(IPU_CONTROL) & 0xFFBFFFFF) | (_nextBit(decoder, 1) << 0x16);
    HW_REG(IPU_CONTROL) = ctrl_qst;
    ctrl_ivf = (HW_REG(IPU_CONTROL) & 0xFFDFFFFF) | (_nextBit(decoder, 1) << 0x15);
    HW_REG(IPU_CONTROL) = ctrl_ivf;
    ctrl_as = (HW_REG(IPU_CONTROL) & 0xFFEFFFFF) | (_nextBit(decoder, 1) << 0x14);
    HW_REG(IPU_CONTROL) = ctrl_as;
    decoder->repeat_first_field = _nextBit(decoder, 1);
    _nextBit(decoder, 1);
    decoder->progressive_frame = _nextBit(decoder, 1);
    if (_nextBit(decoder, 1) != 0) {
        _nextBit(decoder, 1);
        _nextBit(decoder, 3);
        _nextBit(decoder, 1);
        _nextBit(decoder, 7);
        _nextBit(decoder, 8);
    }
}

/* Skips extra_information bytes while extra_bit is 1. */
void extra_bit_information(void *decoder) {
    while (_nextBit(decoder, 1) != 0) {
        _flushBuf(decoder, 8);
    }
}

/* updateTempTackData (mpc.o): works out the number of the frame in the stream from the picture's temporal_reference,
 * which starts again in each group of pictures and after 1024.
 * BUG: in mpeg2decode old_reference and wrapped keep their values from picture to picture. Here they start at 0 each
 * time, so the way past 1024 is never seen.
 */
void update_temp_track_data(void *decoder_arg, int temporal_reference) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int wrapped = 0;
    int old_reference = 0;
    int max;

    if (decoder->picture_coding_type != MPEG_PICTURE_B) {
        if (temporal_reference != 0) {
            if (temporal_reference < 0) {
                wrapped = decoder->temporal_reference_gop_reset == 0;
            }
            decoder->temporal_reference_gop_reset = 0;
            old_reference = temporal_reference;
        }
    }

    decoder->temporal_reference_framenum = decoder->temporal_reference_base + temporal_reference;

    if (wrapped) {
        if (old_reference >= temporal_reference) {
            decoder->temporal_reference_framenum += 0x400;
        }
    }

    max = decoder->true_framenum_max;
    if (max < decoder->temporal_reference_framenum) {
        max = decoder->temporal_reference_framenum;
    }
    decoder->true_framenum_max = max;
}

/* _groupOfPicturesHeader (mpc.o): group_of_pictures_header() of ISO/IEC 13818-2 6.2.2.6: a new group starts, so
 * temporal_reference counts from the highest frame number so far. The time code is read and not used.
 */
void _groupOfPicturesHeader(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;

    decoder->unk_E8 = 0;
    decoder->temporal_reference_base = decoder->true_framenum_max + 1;
    decoder->temporal_reference_gop_reset = 1;

    _nextBit(decoder, 1); /* drop_flag */
    _nextBit(decoder, 5); /* hour */
    _nextBit(decoder, 6); /* minute */
    _nextBit(decoder, 1); /* marker_bit */
    _nextBit(decoder, 6); /* sec */
    _nextBit(decoder, 6); /* frame */
    decoder->closed_gop = _nextBit(decoder, 1); /* closed_gop */
    decoder->broken_link = _nextBit(decoder, 1); /* broken_link */

    _extensionAndUserData(decoder);
}

extern char chroma_intra_matrix_error_message[];
extern char str_mpeg_load_chroma_non_intra_qm[];

/* _quantMatrixExtension (mpc.o): quant_matrix_extension() of ISO/IEC 13818-2 6.2.3.2: the IPU takes the new matrices
 * straight from the stream (command SETIQ, 0x50000000 intra and 0x58000000 non-intra). Matrices for colour are not
 * supported and give a message.
 */
void _quantMatrixExtension(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int flag;

    flag = _nextBit(decoder, 1); /* load_intra_quantizer_matrix */
    decoder->load_intra_quantiser_matrix = flag;
    if (flag != 0) {
        wait_ipu_idle(decoder);
        send_ipu_command((char *)decoder, 0x50000000);
        wait_ipu_idle(decoder);
    }

    flag = _nextBit(decoder, 1); /* load_non_intra_quantizer_matrix */
    decoder->load_non_intra_quantiser_matrix = flag;
    if (flag != 0) {
        wait_ipu_idle(decoder);
        send_ipu_command((char *)decoder, 0x58000000);
        wait_ipu_idle(decoder);
    }

    if (_nextBit(decoder, 1) != 0) { /* load_chroma_intra_quantizer_matrix */
        _Error(decoder, chroma_intra_matrix_error_message);
    }

    if (_nextBit(decoder, 1) != 0) { /* load_chroma_non_intra_quantizer_matrix */
        _Error(decoder, str_mpeg_load_chroma_non_intra_qm);
    }
}

/* Reads the frame_centre offsets of picture_display_extension(); how many depends on the picture. */
void picture_display_extension(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int count;
    int i;

    if (decoder->progressive_sequence != 0) {
        if (decoder->repeat_first_field == 0) {
            count = 1;
        } else {
            count = decoder->top_field_first != 0 ? 3 : 2;
        }
    } else {
        if (decoder->picture_structure != MPEG_FRAME_PICTURE) {
            count = 1;
        } else {
            count = decoder->repeat_first_field != 0 ? 3 : 2;
        }
    }

    for (i = 0; i < count; i++) {
        decoder->frame_centre_horizontal_offset[i] = _nextBit(decoder, 16);
        _nextBit(decoder, 1);
        decoder->frame_centre_vertical_offset[i] = _nextBit(decoder, 16);
        _nextBit(decoder, 1);
    }
}

/* _copyrightExtension (mpc.o): reads copyright_extension() of ISO/IEC 13818-2 6.2.3.6 and uses none of it. */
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

/* ---- Pictures: decoding, and choosing buffers ---- */

extern int _pictureData0(void *);
extern char odd_field_picture_count_error_message[];
extern char unknown_picture_structure_error_message[];

/*
 * _decPicture (assumed name): decodes the picture whose header was read, into the frame (3), the top field (1) or the
 * bottom field (2) of the current picture, and marks that one as decoded when all went well. A frame that comes where
 * a second field was due is an error. The order of the cases is retail's.
 */
int mpeg_dec_picture(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int state = decoder->picture_structure;
    struct MpegRefImage *target;
    int r;

    if (state == MPEG_FRAME_PICTURE && decoder->second_field != 0) {
        _Error(decoder, odd_field_picture_count_error_message);
        decoder->second_field = 0;
        state = decoder->picture_structure;
    }
    switch (state) {
        case MPEG_FRAME_PICTURE:
            target = decoder->ref_images[2];
            break;
        case MPEG_TOP_FIELD:
            target = decoder->ref_images[6];
            break;
        case MPEG_BOTTOM_FIELD:
            target = decoder->ref_images[10];
            break;
        default:
            target = decoder->ref_images[2];
            _Error(decoder, unknown_picture_structure_error_message);
            break;
    }
    r = _pictureData0(decoder);
    if (r != 0) {
        target->status = 1;
    }
    return r;
}

extern void _dispRefImage();

/* Picks the picture to show from ref_images and shows it as a frame or as two fields. */
void mpeg_output_frame(void *decoder_arg, int frame, int held) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    struct MpegRefImage *image;
    struct MpegRefImage *bottom_field;

    if (held != 0) {
        if (decoder->picture_structure == MPEG_FRAME_PICTURE) {
            if (decoder->picture_coding_type == MPEG_PICTURE_B) {
                image = decoder->ref_images[3];
            } else {
                image = decoder->ref_images[0];
            }
            _dispRefImage(decoder, image, frame - 1);
        } else {
            if (decoder->picture_coding_type == MPEG_PICTURE_B) {
                image = decoder->ref_images[7];
                bottom_field = decoder->ref_images[11];
            } else {
                image = decoder->ref_images[4];
                bottom_field = decoder->ref_images[8];
            }
            _dispRefImageField(decoder, image, bottom_field, frame - 1);
        }
    }
    if (decoder->replacement_pts_state == 1) {
        decoder->replacement_pts_state = 2;
    }
}

/* Picks the buffer for the next picture. A B picture goes in the third buffer; any other picture becomes the newer of
   the two reference pictures, whose buffers change places (not for a second field). The picture's record then gets its
   type, times and display values. Returns 1 when the reference pictures that it needs are good. */
int mpeg_update_ref_image(void *decoder_arg, int second_field) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    struct MpegRefImage *rec;
    int ret;
    int n;
    struct MpegRefImage *tmp;
    struct MpegRefImage *cur;

    rec = 0;
    ret = 0;
    n = (decoder->picture_structure == MPEG_FRAME_PICTURE) ? 2 : 4;
    if (decoder->picture_coding_type == MPEG_PICTURE_B) {
        decoder->ref_images[2] = decoder->ref_images[3];
        decoder->ref_images[6] = decoder->ref_images[7];
        decoder->ref_images[10] = decoder->ref_images[11];
        if (decoder->i_count + decoder->p_count >= n) {
            decoder->unk_E8 = 0;
            decoder->broken_link = 0;
            decoder->closed_gop = 0;
        }
        if ((decoder->unk_E8 != 0 || decoder->broken_link != 0) && decoder->closed_gop == 0) {
            decoder->ref_images[0]->status = 0;
            decoder->ref_images[4]->status = 0;
            decoder->ref_images[8]->status = 0;
        }
        decoder->unk_E8 = 0;
        decoder->broken_link = 0;
        if (decoder->picture_structure == MPEG_FRAME_PICTURE) {
            if (decoder->ref_images[0]->status == 1 || decoder->closed_gop != 0) {
                if (decoder->ref_images[1]->status == 1) {
                    ret = 1;
                }
            }
        } else {
            if ((decoder->ref_images[4]->status == 1 && decoder->ref_images[8]->status == 1) ||
                decoder->closed_gop != 0) {
                if (decoder->ref_images[5]->status == 1) {
                    if (decoder->ref_images[9]->status == 1) {
                        ret = 1;
                    }
                }
            }
        }
    } else {
        if (second_field == 0) {
            tmp = decoder->ref_images[0];
            decoder->ref_images[0] = decoder->ref_images[1];
            decoder->ref_images[1] = tmp;
            tmp = decoder->ref_images[4];
            decoder->ref_images[4] = decoder->ref_images[5];
            decoder->ref_images[5] = tmp;
            tmp = decoder->ref_images[8];
            decoder->ref_images[8] = decoder->ref_images[9];
            decoder->ref_images[9] = tmp;
        }
        decoder->ref_images[2] = decoder->ref_images[1];
        decoder->ref_images[6] = decoder->ref_images[5];
        decoder->ref_images[10] = decoder->ref_images[9];
        if (decoder->picture_structure == MPEG_FRAME_PICTURE) {
            if (decoder->picture_coding_type != MPEG_PICTURE_P || decoder->ref_images[0]->status == 1) {
                ret = 1;
            }
        } else {
            cur = (decoder->picture_structure == MPEG_TOP_FIELD) ? decoder->ref_images[10] : decoder->ref_images[6];
            if (decoder->picture_coding_type != MPEG_PICTURE_P || (second_field != 0 && cur->status == 1) ||
                (decoder->ref_images[4]->status == 1 && decoder->ref_images[8]->status == 1)) {
                ret = 1;
            }
        }
    }
    switch (decoder->picture_structure) {
        case MPEG_FRAME_PICTURE:
            rec = decoder->ref_images[2];
            break;
        case MPEG_TOP_FIELD:
            rec = decoder->ref_images[6];
            break;
        case MPEG_BOTTOM_FIELD:
            rec = decoder->ref_images[10];
            break;
    }
    {
        struct MpegRefImage *image = rec;
        struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
        image->status = 0;
        image->pts = decoder->pts;
        image->picture_coding_type = decoder->picture_coding_type;
        image->dts = decoder->dts;
        image->picture_structure = decoder->picture_structure;
        image->progressive_sequence = decoder->progressive_sequence;
        image->progressive_frame = decoder->progressive_frame;
        image->top_field_first = decoder->top_field_first;
        image->repeat_first_field = decoder->repeat_first_field;
        image->frame_centre_horizontal_offset[0] = decoder->frame_centre_horizontal_offset[0];
        image->frame_centre_horizontal_offset[1] = decoder->frame_centre_horizontal_offset[1];
        image->frame_centre_horizontal_offset[2] = decoder->frame_centre_horizontal_offset[2];
        image->frame_centre_vertical_offset[0] = decoder->frame_centre_vertical_offset[0];
        image->frame_centre_vertical_offset[1] = decoder->frame_centre_vertical_offset[1];
        image->frame_centre_vertical_offset[2] = decoder->frame_centre_vertical_offset[2];
        image->display_horizontal_size = decoder->display_horizontal_size;
        image->display_vertical_size = decoder->display_vertical_size;
    }
    return ret;
}

extern char str_mpeg_buffer_too_small_fmt[];
extern void _Error(void *, void *);

/* Does the picture REF_IMAGE fit the output limits of DECODER? With out_max_height set, its width and height must be
   at most out_max_width and out_max_height; else its mb_width * mb_height must be at most out_max_size. On a refusal,
   the width and height go into the message at str_mpeg_buffer_too_small_fmt, which is reported. Returns whether it
   fits. */
int _isOutSizeOK(void *decoder_arg, void *ref_image) {
    char buf[256];
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    struct MpegRefImage *image = (struct MpegRefImage *)ref_image;
    int max_height = decoder->out_max_height;
    int ok;

    if (max_height != 0) {
        ok = decoder->out_max_width >= image->width && max_height >= image->height;
    } else {
        ok = decoder->out_max_size >= image->mb_width * image->mb_height;
    }
    if (ok == 0) {
        sprintf(buf, str_mpeg_buffer_too_small_fmt, image->width, image->height);
        _Error(decoder_arg, buf);
    }
    return ok;
}

/* ---- Pictures: copying them out ---- */

/* _cpr8 (libmpeg): copy a decoded picture to its destination with two
   DMA transfers (through the scratchpad) per column of macroblocks, per field (two
   fields for a field picture when out_max_height is set). Adapted from Lombyte's project (GPL-3.0) for PAL; its
   goto-shaped control flow is what matches. */
void _cpr8(void *decoder_arg, void *ref_image) {
    struct MpegDecoder *decoder;
    struct MpegRefImage *image;
    int fields;
    int base;
    int interrupts_were_on2;
    int interrupts_were_on;
    int field_max_height;
    int i;
    int dst;
    int src;
    int qwc;
    int column_bytes;
    int out_column_bytes;
    int max_height;
    int field;

    decoder = (struct MpegDecoder *)decoder_arg;
    image = (struct MpegRefImage *)ref_image;
    src = (int)image->data & 0x0FFFFFFF;
    base = decoder->out_addr & 0x0FFFFFFF;
    if (decoder->picture_structure == MPEG_FRAME_PICTURE) {
        goto block_3;
    }
    field_max_height = decoder->out_max_height;
    max_height = field_max_height;
    if (field_max_height != 0) {
        goto block_8;
    }
    goto block_4;
block_3:
    max_height = decoder->out_max_height;
block_4:
    column_bytes = image->mb_height * 0x180;
    qwc = column_bytes >> 4;
    if (max_height == 0) {
        goto block_6;
    }
    out_column_bytes = (max_height >> 4) * 0x180;
    goto block_7;
block_6:
    out_column_bytes = column_bytes;
block_7:
    fields = 1;
    goto block_9;
block_8:
    out_column_bytes = (field_max_height >> 4) * 0xC0;
    column_bytes = ((int)image->mb_height >> 1) * 0x180;
    fields = 2;
    qwc = column_bytes >> 4;
block_9:
    field = 0;
    while (field < fields) {
        dst = base;
        for (i = 0; i < image->mb_width; i++) {
            interrupts_were_on = disable_interrupts();
            *(volatile int *)DMA_TO_SPR_SPR_ADDRESS = 0;
            *(volatile int *)DMA_TO_SPR_ADDRESS = src;
            *(volatile int *)DMA_TO_SPR_COUNT = qwc;
            *(volatile int *)DMA_TO_SPR_CONTROL = 0x101;
            if (interrupts_were_on == 0) {
                goto block_15;
            }
            enable_interrupts();
        block_15:
            while (HW_REG(DMA_TO_SPR_CONTROL) & 0x100) {
            }
            interrupts_were_on2 = disable_interrupts();
            *(volatile int *)DMA_FROM_SPR_SPR_ADDRESS = 0;
            *(volatile int *)DMA_FROM_SPR_ADDRESS = dst;
            *(volatile int *)DMA_FROM_SPR_COUNT = qwc;
            *(volatile int *)DMA_FROM_SPR_CONTROL = 0x100;
            if (interrupts_were_on2 == 0) {
                goto block_19;
            }
            enable_interrupts();
        block_19:
            while (HW_REG(DMA_FROM_SPR_CONTROL) & 0x100) {
            }
            while (HW_REG(DMA_FROM_SPR_COUNT) != 0) {
            }
            dst += out_column_bytes;
            src += column_bytes;
        }
        field++;
        base += decoder->out_max_size * 0xC0;
    }
    return;
}

/* Notes that a picture was shown; the first one sets frame_base. */
int mpeg_mark_picture_output(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int r = 1;
    if (decoder->started != 2) {
        int v = decoder->frame_count;
        decoder->started = 2;
        decoder->frame_base = v;
    }
    decoder->picture_shown = r;
    return r;
}

/* Writes the PTS, the DTS and the packed picture flags of REF_IMAGE. With guess_pts set, a picture without a PTS gets
   one made up from last_pts. */
long _getPtsDtsFlags(void *decoder_arg, void *ref_image, void *pts_out, void *dts_out, void *flags) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    struct MpegRefImage *image = (struct MpegRefImage *)ref_image;
    long *pts = (long *)pts_out;
    long given_pts;
    long packed;

    if (decoder->guess_pts != 0) {
        int base;
        extern long __muldi3(long, long); /* KEPT: called by name, as a * does not build the same */
        given_pts = image->pts;
        if (given_pts >= 0 || (base = decoder->last_pts) < 0) {
            *pts = given_pts;
        } else {
            int fields = (long)decoder->last_fields;
            long half_tick = __muldi3(fields & 1, decoder->frame_period & 1);
            int rounded = decoder->pts_rounding;
            int extra_tick = __muldi3(half_tick, rounded & 1);
            *pts = base + ((int)(__muldi3(decoder->frame_period, fields) >> 1) + extra_tick);
            if (__muldi3(fields & 1, decoder->frame_period & 1)) {
                decoder->pts_rounding = rounded + 1;
            }
        }
    } else {
        *pts = image->pts;
    }
    if (decoder->replacement_pts_state == 2 && (given_pts = decoder->replacement_pts) >= 0) {
        *pts = given_pts;
        decoder->replacement_pts_state = 0;
        decoder->replacement_pts = -1;
    }
    *(long *)dts_out = image->dts;
    packed = ((long)image->progressive_sequence << 8) | ((long)image->progressive_frame << 7) |
             ((long)image->top_field_first << 6) | ((long)image->repeat_first_field << 5) |
             ((long)image->picture_structure << 3) | image->picture_coding_type;
    *(long *)flags = packed;
    return packed;
}

extern long _getPtsDtsFlags(void *decoder, void *ref_image, void *pts_out, void *dts_out, void *flags);
extern unsigned int display_values_by_picture_flags[];

/* Shows the frame picture IMAGE_ARG: copies its time and display values, then sends it out (csc or copy). */
void _dispRefImage(char *decoder_arg, char *image_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    struct MpegRefImage *image = (struct MpegRefImage *)image_arg;
    struct sceMpeg *mpeg;
    long flags;

    mpeg = decoder->mpeg;
    _getPtsDtsFlags(decoder, image, &mpeg->pts, &mpeg->dts, &mpeg->flags);
    mpeg = decoder->mpeg;
    flags = *(long *)&mpeg->flags;
    decoder->last_pts = *(int *)&mpeg->pts;
    decoder->last_fields = display_values_by_picture_flags[(int)(flags >> 5) & 0xF];
    decoder->out_display_width = image->display_horizontal_size;
    decoder->out_display_height = image->display_vertical_size;
    decoder->out_horizontal_offset[0] = image->frame_centre_horizontal_offset[0];
    decoder->out_horizontal_offset[1] = image->frame_centre_horizontal_offset[1];
    decoder->out_horizontal_offset[2] = image->frame_centre_horizontal_offset[2];
    decoder->out_vertical_offset[0] = image->frame_centre_vertical_offset[0];
    decoder->out_vertical_offset[1] = image->frame_centre_vertical_offset[1];
    decoder->out_vertical_offset[2] = image->frame_centre_vertical_offset[2];
    if (_isOutSizeOK(decoder, image) == 0)
        return;
    if (image->status != 1)
        return;
    if (decoder->csc_output != 0) {
        _csc_storeRefImage(decoder, image);
    } else {
        _cpr8((void *)decoder, (void *)image);
    }
    mpeg_mark_picture_output(decoder);
}

extern long _getPtsDtsFlags(void *decoder, void *ref_image, void *pts_out, void *dts_out, void *flags);

/* _dispRefImageField: shows a picture that was coded as two fields, TOP_FIELD and BOTTOM_FIELD: takes the
   times, flags and offsets of both and the display size of the first, checks that the picture fits, converts or
   copies it, and counts it as shown. */
void _dispRefImageField(struct MpegDecoder *decoder, struct MpegRefImage *top_field,
                        struct MpegRefImage *bottom_field) {
    struct MpegRefImage *top;
    struct MpegRefImage *bottom;
    struct MpegRefImage *first;
    struct MpegRefImage *second;
    struct sceMpeg *mpeg;
    struct sceMpeg *mpeg2;
    struct sceMpeg *mpeg3;
    long first_flags;
    long second_flags;
    int top_first_flag;
    int first_pts;
    int second_pts;
    int fits;

    top = top_field;
    bottom = bottom_field;
    top_first_flag = 0;
    if (decoder->picture_structure == MPEG_BOTTOM_FIELD) {
        first = top;
        second = bottom;
        top_first_flag = 0x40;
    } else {
        first = bottom;
        second = top;
    }
    mpeg = decoder->mpeg;
    _getPtsDtsFlags(decoder, first, &mpeg->pts, &mpeg->dts, &mpeg->flags);
    mpeg2 = decoder->mpeg;
    first_pts = *(int *)&mpeg2->pts;
    ((union {
        long l;
        int i;
    } *)(&decoder->last_fields))
        ->l = 1;
    decoder->last_pts = first_pts;
    _getPtsDtsFlags(decoder, second, &mpeg2->pts2nd, &mpeg2->dts2nd, &mpeg2->flags2nd);
    mpeg3 = decoder->mpeg;
    second_pts = *(int *)&mpeg3->pts2nd;
    ((union {
        long l;
        int i;
    } *)(&decoder->last_fields))
        ->l = 1;
    decoder->last_pts = second_pts;
    first_flags = mpeg3->flags | top_first_flag;
    decoder->out_display_width = first->display_horizontal_size;
    mpeg3->flags = first_flags;
    second_flags = mpeg3->flags2nd | top_first_flag;
    decoder->out_display_height = first->display_vertical_size;
    mpeg3->flags2nd = second_flags;
    decoder->out_horizontal_offset[0] = first->frame_centre_horizontal_offset[0];
    decoder->out_horizontal_offset[1] = second->frame_centre_horizontal_offset[1];
    decoder->out_vertical_offset[0] = first->frame_centre_vertical_offset[0];
    decoder->out_vertical_offset[1] = second->frame_centre_vertical_offset[1];
    fits = _isOutSizeOK(decoder, top);
    if (fits == 0)
        return;
    if (top->status != 1)
        return;
    if (bottom->status != 1)
        return;
    top->mb_height = (int)((unsigned int)top->mb_height << 1);
    if (decoder->csc_output != 0) {
        _csc_storeRefImage(decoder, top);
    } else {
        _cpr8((void *)decoder, (void *)top);
    }
    top->mb_height = top->mb_height >> 1;
    mpeg_mark_picture_output(decoder);
}

extern char mpeg_ref_image_chain[];

/* Starts the DMA to the scratchpad (channel 9) with a chain in the uncached view of mpeg_ref_image_chain: it brings the
   pieces of the reference pictures that the next macroblock needs. */
void dma_ref_image(void *decoder_arg) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)decoder_arg;
    int buf;
    int fetches;
    int i;
    long *tag_pair;
    long tag;
    int luma;
    int chroma;
    int interrupts_were_on;

    buf = decoder->mb_buf_index;
    tag_pair = (long *)(((unsigned int)mpeg_ref_image_chain & PHYSICAL_ADDRESS) | UNCACHED_SEGMENT);
    fetches = decoder->mb_buf[buf].fetch_count;
    i = 0;
    if (fetches > 0)
        do {
            luma = (int)decoder->mb_buf[buf].luma_ref[i] & 0x0FFFFFFF;
            chroma = (int)decoder->mb_buf[buf].chroma_ref[i] & 0x0FFFFFFF;
            tag = 3;
            if (i == fetches - 1)
                tag = 0;
            tag_pair[0] = ((long)luma << 32) | 0x30000030;
            tag_pair[2] = ((long)chroma << 32) | (tag << 28) | 0x30;
            tag_pair += 4;
        } while (++i < fetches);
    interrupts_were_on = disable_interrupts();
    __asm__ __volatile__("sync");
    *(volatile int *)DMA_TO_SPR_SPR_ADDRESS = decoder->mb_buf[decoder->mb_buf_index].spr_base;
    *(volatile int *)DMA_TO_SPR_TAG = (int)mpeg_ref_image_chain;
    *(volatile int *)DMA_TO_SPR_COUNT = 0;
    *(volatile int *)DMA_TO_SPR_CONTROL = 0x105;
    if (interrupts_were_on != 0) {
        enable_interrupts();
    }
}

/* _receiveDataFromIPU (mpc.o): starts the DMA from the IPU (channel 3) for SIZE bytes to BUFFER in the scratchpad, with
 * interrupts off meanwhile.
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
