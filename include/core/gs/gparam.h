#ifndef CORE_GS_GPARAM_H
#define CORE_GS_GPARAM_H

/* libgraph's GS settings (sceGsGetGParam). */
typedef struct {
    short interlace; /* 0x00 */
    short omode; /* 0x02: video mode: 2 NTSC, 3 PAL, ... */
    short ffmode; /* 0x04: 1: frame mode, 0: field mode */
    short version; /* 0x06: the GS revision */
    volatile int (*vsync_callback)(int); /* 0x08 */
    int vsync_handler_id; /* 0x0C */
} GsGParam;

/* sceGsResetGraph: what it does */
enum GsResetMode {
    GS_RESET_ALL = 0,
    GS_RESET_FIFO = 1, /* only empties the FIFO */
    GS_RESET_OUTPUT = 5 /* only sets the output */
};

#endif /* CORE_GS_GPARAM_H */
