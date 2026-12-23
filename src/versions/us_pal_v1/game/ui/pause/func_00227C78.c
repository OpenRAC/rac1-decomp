/* The US version. The shared one, in src/game/ui/pause.c, says what it does. */
void prepare_save_game(int save_data, int slot) {
    MemoryCardState *card = &memory_card_state;
    int one;

    sce_cd_read_clock(&save_clock_time);
    sce_scf_get_local_time_from_rtc(&save_clock_time);
    one = 1;
    copy_level_object_positions();
    save_map_coverage(map_coverage_pages + g_current_level_index * 2048);
    memcard_MakeWholeSave((char *)save_data);
    card->save_requests = one;
    card->buf = save_data;
    card->card[0].save_index = slot;
    card->chosen_card = 0;
    if (card->job < 0) {
        card->job_card = 0;
        card->job = CARD_JOB_SAVE;
    }
}
