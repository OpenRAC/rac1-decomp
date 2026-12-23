/* The US version. The shared one, in src/game/ui/pause.c, says what it does. */
void save_new_game(int save_data, int slot) {
    memcard_restore_new_game();
    sce_cd_read_clock(&save_clock_time);
    sce_scf_get_local_time_from_rtc(&save_clock_time);
    memcard_MakeWholeSave((char *)save_data);
    {
        MemoryCardState *card = &memory_card_state;
        card->chosen_card = 0;
        card->card[0].save_index = slot;
        card->card[0].slots[slot].level = 0;
        card->save_requests = 1;
        card->buf = save_data;
        if (card->job < 0) {
            card->job_card = 0;
            card->job = CARD_JOB_SAVE;
        }
    }
}
