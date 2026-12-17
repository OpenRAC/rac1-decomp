extern int *D_E1_00161180 MACRO_ADDR;
extern void func_E1_002A0738(void);
#undef PK
#define PK ((unsigned char *)D_E1_00161180)

/* The PAL v1.00 version. The shared one, in src/game/render/draw.c, says what it does. */
void queue_framebuffer_upload(unsigned int source) {
    int remaining = frame_size[0];
    int destination = draw_buffer_address >> 8;
    unsigned long pages;
    unsigned long quadwords;
    unsigned char *packet;
    unsigned long *words;

    do {
        pages = (long)remaining;
        if (pages > 128)
            pages = 128;
        *(unsigned int *)(PK + 0) = DMA_CNT(6);
        remaining -= 128;
        *(unsigned int *)(PK + 4) = 0;
        *(unsigned int *)(PK + 8) = 0;
        *(unsigned int *)(PK + 12) = VIF_DIRECT(6);
        packet = PK;
        D_E1_00161180 = (int *)(packet + 16);
        quadwords = (unsigned long)pages << 7;
        words = (unsigned long *)(packet + 16);
        words[0] = 0x4000000000000001UL;
        words[1] = 0x0eeeeeee;
        words[2] = ((unsigned long)(unsigned int)destination << 32) | 0x8000000000000UL;
        words[3] = GS_REG_BITBLTBUF;
        words[4] = 0;
        words[5] = GS_REG_TRXPOS;
        words[6] = ((unsigned long)pages << 32) | 512;
        words[7] = GS_REG_TRXREG;
        words[8] = 0;
        words[9] = GS_REG_TRXDIR;
        words[10] = quadwords | 0x0800000000008000UL;
        words[11] = 0;
        D_E1_00161180 = (int *)(packet + 112);
        *(unsigned int *)(packet + 112) = (unsigned int)(long)(int)(quadwords | DMA_REF(0));
        *(unsigned int *)(PK + 4) = source;
        source += (int)(pages * 2048);
        destination += (int)(pages * 8);
        *(unsigned int *)(PK + 8) = 0;
        *(unsigned int *)(PK + 12) = (unsigned int)quadwords | VIF_DIRECT(0);
        D_E1_00161180 = (int *)(PK + 16);
    } while (remaining > 0);
    func_E1_002A0738();
}
