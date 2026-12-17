/* The PAL v1.00 version. The shared one, in src/game/system/loaders.c, says what it does. */
void LoadHudBanks(void) {
    SrcHdr *base;
    int *out;
    int *p;
    int n;
    int v;
    int header_size;
    HudFileHeader *header;
    int bank0;
    unsigned int quadwords0;
    int bank1_size;
    char *bank1;
    unsigned int quadwords2;
    unsigned int quadwords3;
    unsigned int quadwords4;
    char *fname;
    int *buffers;

    base = level_root_src;
    out = hud_bank_sizes;
    p = &base->bank[1].size;
    for (n = 0; n < 5; n++) {
        *out++ = ALIGN64(*p);
        p += 2;
    }

    fname = hud_bank_alloc_file;
    buffers = level_resource_buffers;
    header_size = ALIGN64(base->bank[0].size);
    header = (HudFileHeader *)Hud_HeapAlloc(header_size, 0, fname, 570);
    FastMemCopy(header, (void *)(base->bank[0].off + (int)base), header_size);

    hud_state.header = header;
    hud_state.icons = (HudIcon *)((char *)header + header->icons_offset);
    bank0 = buffers[2] + 0x60000;
    hud_state.frames = (HudFrame *)((char *)header + header->frames_offset);
    hud_state.palettes = (HudTexture *)((char *)header + header->palettes_offset);
    hud_state.images = (HudTexture *)((char *)header + header->images_offset);

    if (header->bank_size[0] != 0) {
        quadwords0 = (unsigned int)ALIGN64(base->bank[1].size) >> 4;
        LoadCompressedHudBank(0, bank0);
        hud_state.header->bank_packed[0] =
            Stash_SendData(base->bank[1].off + (int)base, quadwords0, quadwords0, (int)hud_bank1_stash_comment);
        Hud_SendResidentBank(0, (void *)bank0, 1);
    }

    bank1_size = hud_state.header->bank_size[1];
    if (bank1_size != 0) {
        bank1 = Hud_HeapAlloc(bank1_size, 0, fname, 609);
        LoadCompressedHudBank(1, (int)bank1);
        flush_cache(0);
        LinkHudBank(1, (int)bank1);
    }

    if (hud_state.header->bank_size[2] != 0) {
        quadwords2 = (unsigned int)ALIGN64(base->bank[3].size) >> 4;
        hud_state.header->bank_packed[2] =
            Stash_SendData(base->bank[3].off + (int)base, quadwords2, quadwords2, (int)hud_bank3_stash_comment);
    }

    if (hud_state.header->bank_size[3] != 0) {
        quadwords3 = (unsigned int)ALIGN64(base->bank[4].size) >> 4;
        hud_state.header->bank_packed[3] =
            Stash_SendData(base->bank[4].off + (int)base, quadwords3, quadwords3, (int)hud_bank4_stash_comment);
    }

    if (hud_state.header->bank_size[4] != 0) {
        quadwords4 = (unsigned int)ALIGN64(base->bank[5].size) >> 4;
        hud_state.header->bank_packed[4] =
            Stash_SendData(base->bank[5].off + (int)base, quadwords4, quadwords4, (int)hud_bank5_stash_comment);
    }
}
