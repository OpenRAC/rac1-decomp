/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
void start_memory_card_save(int save_data, int slot) {
    load_and_initialize_level_chunk();
    sce_cd_read_clock(save_clock_time);
    sce_scf_get_local_time_from_rtc(save_clock_time);
    memcard_MakeWholeSave((char *)save_data);
    {
        MemoryCardState *card = &memory_card_state;
        card->xC8 = 0;
        card->card[0].save_index = slot;
        card->card[0].slots[slot].id = 0;
        card->unkFC = 1;
        card->save_data = save_data;
        if (card->err < 0) {
            card->errCard = 0;
            card->err = CARD_JOB_SAVE;
        }
    }
}
