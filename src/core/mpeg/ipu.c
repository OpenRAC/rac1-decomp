#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/kernel/kprintf.h"
#include "core/mpeg/mpeg.h"
#include "asm_functions/executable.h"
#include "structs/dma_regs.h"

/*
 * core_text object 0x12CC90-0x12D868. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Two Sony libraries, built with Sony's 2.9-ee (Makefile.sn, EE29_CORE).
 * libipu: stopping and restarting the DMA of the IPU (the MPEG chip) without
 * losing data, and its set-up; used by libmpeg.
 * From 0x12D2A0 libscf: the settings of the console: language, time zone,
 * summer time, and the clock in local time. Users in the game: InitOnce asks
 * for the language, the pause menu and system/memcard.c for the local time.
 */

extern void scePrintf();

extern void sce_ipu_restart_dma(unsigned int *);

/*
 * setD3_CHCR: starts or stops the DMA from the IPU by its control register, with interrupts off and all DMA held
 * meanwhile (D_ENABLEW bit 16).
 */
void set_d3_chcr(unsigned int chcr) {
    disable_interrupts();
    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) | 0x10000;
    HW_REG(DMA_FROM_IPU_CONTROL) = chcr;
    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) & 0xFFFEFFFF;
    enable_interrupts();
}

/* Writes D4_CHCR (DMA to the IPU) with the DMA held, so the write cannot race it. */
void set_d4_chcr(unsigned int chcr) {
    disable_interrupts();
    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) | 0x10000;
    HW_REG(DMA_TO_IPU_CONTROL) = chcr;
    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) & 0xFFFEFFFF;
    enable_interrupts();
}

extern void set_d4_chcr(unsigned int);
extern void set_d3_chcr(unsigned int);

/* sceIpuStopDMA: stops both DMA channels of the IPU and keeps their registers in ENV, with the IPU's place in its input
   (IPU_BP) and its control register. Waits in between until the DMA has emptied the IPU's output. */
void sce_ipu_stop_dma(unsigned int *env) {
    set_d4_chcr(1);
    env[0] = HW_REG(DMA_TO_IPU_ADDRESS);
    env[1] = HW_REG(DMA_TO_IPU_TAG);
    env[2] = HW_REG(DMA_TO_IPU_COUNT);
    env[3] = HW_REG(DMA_TO_IPU_CONTROL);
    while ((HW_REG(IPU_CONTROL) & 0xF0) != 0) {
    }
    set_d3_chcr(0);
    env[4] = HW_REG(DMA_FROM_IPU_ADDRESS);
    env[5] = HW_REG(DMA_FROM_IPU_COUNT);
    env[6] = HW_REG(DMA_FROM_IPU_CONTROL);
    env[7] = HW_REG(IPU_POSITION);
    env[8] = HW_REG(IPU_CONTROL);
}

/* sceIpuRestartDMA: goes on from what sceIpuStopDMA kept in ENV. The IPU had taken some quadwords that it did not use
 * yet (counted in its place register, bits 8-11 and 16-17): the DMA to the IPU starts again that much earlier, and the
 * IPU skips to the bit where it was. */

void sce_ipu_restart_dma(unsigned int *env) {
    unsigned int bp = env[7];
    unsigned int bpLow = bp & 0x7F;
    unsigned int madrSaved = env[0];
    unsigned int cnt = ((bp >> 16) & 3) + ((bp >> 8) & 0xF);
    unsigned int d3madr = env[4];
    unsigned int qwc4 = env[2] + cnt;
    unsigned int madr4 = madrSaved - (cnt << 4);

    if (d3madr != 0 && env[5] != 0) {
        HW_REG(DMA_FROM_IPU_ADDRESS) = d3madr;
        HW_REG(DMA_FROM_IPU_COUNT) = env[5];
        set_d3_chcr(env[6] | 0x100);
    }

    while (*(volatile int *)IPU_CONTROL < 0) {
    }
    HW_REG(IPU_COMMAND) = bpLow;
    while (*(volatile int *)IPU_CONTROL < 0) {
    }

    if (madr4 == 0) {
        return;
    }
    if (qwc4 == 0) {
        return;
    }
    HW_REG(DMA_TO_IPU_ADDRESS) = madr4;
    HW_REG(DMA_TO_IPU_TAG) = env[1];
    HW_REG(DMA_TO_IPU_COUNT) = qwc4;
    set_d4_chcr(env[3] | 0x100);
}

/* sceIpuSync: waits until the IPU is idle (IPU_SYNC_WAITS), or returns at once whether it is busy (IPU_SYNC_ASKS). */
int sce_ipu_sync(int mode) {
    int ret = 0;

    switch (mode) {
        case IPU_SYNC_WAITS:
            while (*(volatile int *)IPU_CONTROL < 0) {
            }
            ret = 0;
            break;
        case IPU_SYNC_ASKS:
            ret = HW_REG(IPU_CONTROL) >> 31;
            break;
    }

    return ret;
}

/* setD4_CHCR: ipuinit.o's own copy of set_d4_chcr. */
void set_d4_chcr_ipuinit(unsigned int chcr) {
    disable_interrupts();
    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) | 0x10000;
    HW_REG(DMA_TO_IPU_CONTROL) = chcr;
    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) & 0xFFFEFFFF;
    enable_interrupts();
}

typedef unsigned int u128 __attribute__((mode(TI), aligned(16)));

extern void set_d4_chcr_ipuinit(unsigned int chcr);
extern volatile u128 ipu_default_quantization_matrices[];
extern u128 ipu_default_vq_table[];

#define IPU_CMD ((volatile unsigned int *)IPU_COMMAND)
#define IPU_CTRL ((volatile int *)IPU_CONTROL)
#define IPU_IN_FIFO ((volatile u128 *)0x10007010)

/* sceIpuInit: resets the IPU and loads its start values: the default quantiser matrices, the colour table for indexed
   pictures and the thresholds for transparency.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/sdk/dma/sce_ipu_init.c, sceIpuInit. */
void sce_ipu_init(void) {
    set_d4_chcr_ipuinit(1);
    *IPU_CTRL = 0x40000000;
    while (*IPU_CTRL < 0) {
    }
    *IPU_CMD = 0;
    while (*IPU_CTRL < 0) {
    }
    *IPU_IN_FIFO = ipu_default_quantization_matrices[0];
    *IPU_IN_FIFO = ipu_default_quantization_matrices[1];
    *IPU_IN_FIFO = ipu_default_quantization_matrices[2];
    *IPU_IN_FIFO = ipu_default_quantization_matrices[3];
    *IPU_IN_FIFO = ipu_default_quantization_matrices[4];
    *IPU_IN_FIFO = ipu_default_quantization_matrices[4];
    *IPU_IN_FIFO = ipu_default_quantization_matrices[4];
    *IPU_IN_FIFO = ipu_default_quantization_matrices[4];
    *IPU_CMD = 0x50000000;
    while (*IPU_CTRL < 0) {
    }
    *IPU_CMD = 0x58000000;
    while (*IPU_CTRL < 0) {
    }
    *IPU_IN_FIFO = ipu_default_vq_table[0];
    *IPU_IN_FIFO = ipu_default_vq_table[1];
    *IPU_CMD = 0x60000000;
    while (*IPU_CTRL < 0) {
    }
    *IPU_CMD = 0x90000000;
    while (*IPU_CTRL < 0) {
    }
    *IPU_CTRL = 0x40000000;
    while (*IPU_CTRL < 0) {
    }
    *IPU_CMD = 0;
    while (*IPU_CTRL < 0) {
    }
}

/* The second scePrintf gets only the format string, as in retail, so scePrintf has no prototype here. */
extern int sceOpen(void *, int);

extern void sceClose(int);
extern signed char RomNameStateData[];
extern char scf_romver_path[], rom_version_open_error_message[], rom_version_read_error_message[];

/* The version string of the boot ROM (rom0:ROMVER, 14 characters), read on the first call. */
char *scf_read_romver(void) {
    int fd;
    if (RomNameStateData[0] == 0) {
        fd = sceOpen(scf_romver_path, 1);
        if (fd == -1) {
            scePrintf(rom_version_open_error_message, RomNameStateData);
        }
        if (sceRead(fd, RomNameStateData, 0xE) == -1) {
            scePrintf(rom_version_read_error_message);
        }
        sceClose(fd);
    }
    return (char *)RomNameStateData;
}

extern char *scf_read_romver(void);

/* 1 on a T10000 development machine (ROMVER has 'T' after the version). */
int scf_is_t10k(void) {
    if (RomNameStateData[0] == 0) {
        scf_read_romver();
    }
    return RomNameStateData[4] == 'T';
}

/* The settings below come from the console's settings word (ConfigParam). Bits 13-15 are its version: 0 on the first
   consoles, which know only the bit for the language, Japanese or English. */
extern unsigned char ScfLanguage[];

/* sceScfGetLanguage: the console's language: 0 Japanese, 1 English, 2 French, 3 Spanish, 4 German, 5 Italian, 6 Dutch,
   7 Portuguese (the numbers of the public SDK headers). */
int sce_scf_get_language(void) {
    int buf[4];
    unsigned int v;
    int r;

    get_osd_config_param(buf);
    if (scf_is_t10k() != 0) {
        r = ScfLanguage[0];
    } else {
        get_osd_config_param(buf);
        v = buf[0];
        if (((v >> 13) & 7) == 0) {
            r = (v >> 4) & 1;
        } else {
            r = (v >> 16) & 0x1F;
        }
    }
    return r;
}

LINKER_REMNANT("asm/remnants/core_text", func_0012D3E0);

extern short t10k_time_zone NOT_SDA;

/* sceScfGetTimeZone: the time zone in minutes from Greenwich; Japan's, 540, on the first consoles. */
int sce_scf_get_time_zone(void) {
    unsigned int local;
    unsigned int bits;
    int r;

    if (scf_is_t10k() != 0) {
        r = t10k_time_zone;
    } else {
        get_osd_config_param(&local);
        bits = (local >> 13) & 7;
        if (bits == 0) {
            r = 0x21C;
        } else {
            r = (int)local >> 21;
        }
    }
    return r;
}

LINKER_REMNANT("asm/remnants/core_text", func_0012D440);

extern unsigned char t10k_summer_time_setting[];

/* sceScfGetSummerTime: 1 when summer time is on. */
int sce_scf_get_summer_time(void) {
    unsigned char buf[16];
    int r;

    if (scf_is_t10k() != 0) {
        r = t10k_summer_time_setting[0];
    } else {
        get_osd_config_param(buf);
        if (((*(unsigned int *)buf >> 13) & 7) == 0) {
            r = 0;
        } else {
            GetOsdConfigParam2(buf + 4, 1, 1);
            r = (buf[4] >> 4) & 1;
        }
    }
    return r;
}

/* A byte in binary as BCD. */
int scf_bin_to_bcd(int value) {
    unsigned int v = value & 0xFF;
    return ((v / 10) * 6 + v) & 0xFF;
}

/* A BCD byte in binary. The product goes through an unsigned char, as in retail. */
int scf_bcd_to_bin(int value) {
    unsigned char v = value;
    unsigned char t = (v >> 4) * 6;
    return (unsigned char)(v - t);
}

extern int scf_bcd_to_bin(int);

/* Turns the fields of a clock (seconds to year) from BCD into binary. */
void decode_bcd_time_fields(unsigned char *clock) {
    clock[7] = scf_bcd_to_bin(clock[7]);
    clock[6] = scf_bcd_to_bin(clock[6]);
    clock[5] = scf_bcd_to_bin(clock[5]);
    clock[3] = scf_bcd_to_bin(clock[3]);
    clock[2] = scf_bcd_to_bin(clock[2]);
    clock[1] = scf_bcd_to_bin(clock[1]);
}

extern int scf_bin_to_bcd(int);

/* Turns the fields of a clock from binary into BCD. */
void encode_bcd_time_fields(unsigned char *clock) {
    clock[7] = scf_bin_to_bcd(clock[7]);
    clock[6] = scf_bin_to_bcd(clock[6]);
    clock[5] = scf_bin_to_bcd(clock[5]);
    clock[3] = scf_bin_to_bcd(clock[3]);
    clock[2] = scf_bin_to_bcd(clock[2]);
    clock[1] = scf_bin_to_bcd(clock[1]);
}

typedef struct {
    char b[12];
} Cfg12;
extern Cfg12 MonthLengths NOT_SDA;

/*
 * One day later, for a clock in binary ([5] day, [6] month, [7] year), with the length of the month and leap years.
 * Year 99 becomes 0. The leap year test reads the year into an int, as in retail.
 */
void scf_add_day(unsigned char *clock) {
    Cfg12 days;
    unsigned char month;
    int year = clock[7];

    days = MonthLengths;
    clock[5] = clock[5] + 1;
    if ((year & 3) == 0) {
        days.b[1] = 29;
    }
    if (clock[5] > days.b[clock[6] - 1]) {
        clock[5] = 1;
        clock[6] = clock[6] + 1;
        month = clock[6];
        if (month == 13) {
            if (clock[7] == 99) {
                clock[7] = 0;
            } else {
                clock[7] = clock[7] + 1;
            }
            clock[6] = 1;
        }
    }
}

/* One day earlier; year 0 becomes 99. */
void scf_sub_day(unsigned char *clock) {
    Cfg12 days;
    int year = clock[7];

    days = MonthLengths;
    clock[5] = clock[5] - 1;
    if ((year & 3) == 0) {
        days.b[1] = 29;
    }
    if (clock[5] == 0) {
        if (--clock[6] == 0) {
            if (clock[7] == 0) {
                clock[7] = 99;
            } else {
                clock[7] = clock[7] - 1;
            }
            clock[6] = 12;
        }
        clock[5] = days.b[clock[6] - 1];
    }
}

/* One hour later; after 23 comes 0 of the next day. */
void scf_add_hour(unsigned char *clock) {
    clock[3] = clock[3] + 1;
    if (clock[3] == 24) {
        clock[3] = 0;
        scf_add_day(clock);
    }
}

/* One hour earlier; before 0 comes 23 of the day before. */
void scf_sub_hour(unsigned char *clock) {
    unsigned char hour = clock[3];
    if (hour != 0) {
        clock[3] = hour - 1;
        return;
    }
    clock[3] = 0x17;
    scf_sub_day(clock);
}

/*
 * Moves a clock in BCD by DIFF minutes.
 * BUG: the first loop stops at 60 instead of 59. When local time is ahead of Japan's (Australia, or Japan's own zone
 * with summer time on), every whole hour comes out as minute 60 of the hour before.
 */
void scf_adjust_clock_minutes(unsigned char *clock, int diff) {
    int min;

    decode_bcd_time_fields(clock);
    min = clock[2] + diff;
    if (min >= 0) {
        while (min > 60) {
            min -= 60;
            scf_add_hour(clock);
        }
    } else {
        while (min < 0) {
            min += 60;
            scf_sub_hour(clock);
        }
    }
    clock[2] = min;
    encode_bcd_time_fields(clock);
}

/*
 * sceScfGetLocalTimefromRTC: turns the console's clock, which runs in Japan's time (540 minutes from Greenwich), into
 * local time: time zone and summer time.
 */
void sce_scf_get_local_time_from_rtc(unsigned char *clock) {
    int tz, st;
    tz = sce_scf_get_time_zone();
    st = sce_scf_get_summer_time();
    scf_adjust_clock_minutes(clock, tz - 540 + st * 60);
}

/* 8 bytes of post-endlabel nop padding in retail -- see FontPrint. */
__asm__(".section .text\n\tnop\n\tnop\n");
