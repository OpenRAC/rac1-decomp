/* The US and PAL v1.00 version. The shared one, in src/game/system/loaders.c, says what it does. */
void LoadHudBanks(void) {
    CommonArchive *archive;
    int *size;
    int *packed_size;
    int bank;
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
    char *file_name;
    LevelMemory *buffers;

    archive = (CommonArchive *)level_root;
    size = hud_bank_sizes;
    packed_size = &archive->hud_banks[0].size;
    for (bank = 0; bank < 5; bank++) {
        *size++ = ALIGN64(*packed_size);
        packed_size += 2;
    }

    file_name = hud_bank_alloc_file;
    buffers = &level_resource_buffers;
    header_size = ALIGN64(archive->hud.size);
    header = (HudFileHeader *)Hud_HeapAlloc(header_size, 0, file_name, 570);
    FastMemCopy(header, (void *)(archive->hud.offset + (int)archive), header_size);

    hud_state.header = header;
    hud_state.icons = (HudIcon *)((char *)header + header->icons_offset);
    bank0 = buffers->draw_lists[1] + 393216;
    hud_state.frames = (HudFrame *)((char *)header + header->frames_offset);
    hud_state.palettes = (HudTexture *)((char *)header + header->palettes_offset);
    hud_state.images = (HudTexture *)((char *)header + header->images_offset);

    if (header->bank_size[0] != 0) {
        quadwords0 = (unsigned int)ALIGN64(archive->hud_banks[0].size) >> 4;
        LoadCompressedHudBank(0, bank0);
        hud_state.header->bank_packed[0] = Stash_SendData(archive->hud_banks[0].offset + (int)archive, quadwords0,
                                                          quadwords0, (int)hud_bank1_stash_comment);
        Hud_SendResidentBank(0, (void *)bank0, 1);
    }

    bank1_size = hud_state.header->bank_size[1];
    if (bank1_size != 0) {
        bank1 = Hud_HeapAlloc(bank1_size, 0, file_name, 609);
        LoadCompressedHudBank(1, (int)bank1);
        flush_cache(0);
        LinkHudBank(1, (int)bank1);
    }

    if (hud_state.header->bank_size[2] != 0) {
        quadwords2 = (unsigned int)ALIGN64(archive->hud_banks[2].size) >> 4;
        hud_state.header->bank_packed[2] = Stash_SendData(archive->hud_banks[2].offset + (int)archive, quadwords2,
                                                          quadwords2, (int)hud_bank3_stash_comment);
    }

    if (hud_state.header->bank_size[3] != 0) {
        quadwords3 = (unsigned int)ALIGN64(archive->hud_banks[3].size) >> 4;
        hud_state.header->bank_packed[3] = Stash_SendData(archive->hud_banks[3].offset + (int)archive, quadwords3,
                                                          quadwords3, (int)hud_bank4_stash_comment);
    }

    if (hud_state.header->bank_size[4] != 0) {
        quadwords4 = (unsigned int)ALIGN64(archive->hud_banks[4].size) >> 4;
        hud_state.header->bank_packed[4] = Stash_SendData(archive->hud_banks[4].offset + (int)archive, quadwords4,
                                                          quadwords4, (int)hud_bank5_stash_comment);
    }
}
