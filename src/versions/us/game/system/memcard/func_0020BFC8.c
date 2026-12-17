/* The US version. The shared one, in src/game/system/memcard.c, says what it does. KEPT: its save_requests is read
   at the PAL place. */
int memcard_Save(int slot, int flags) {
    unsigned char visited;

    sce_cd_read_clock(save_clock_time);
    sce_scf_get_local_time_from_rtc(save_clock_time);
    copy_level_object_positions();
    save_map_coverage(map_coverage_pages + (g_current_level_index_m << 11));
    {
        MemoryCardState *card = (MemoryCardState *)memory_card_state;
        int active = card->xC8;
        int requests;

        if (active == -1 || card->card[active].x14 < 0) {
            return slot == 0;
        }
        requests = *(int *)((char *)card + 0xFC) | slot;
        *(int *)((char *)card + 0xFC) = requests;
        if (requests == 0) {
            goto done;
        }
        if (slot == 0) {
            mode_freeze_flags |= CARD_FLAG_AUTO_SAVE;
        }
        if (card->state >= CARD_FORMAT) {
            goto done;
        }
        if (card->job >= 0) {
            goto done;
        }
        card->xD0 = g_current_level_index_m;
        visited = 0;
        if (flags >= 0) {
            g_current_level_index_m = flags;
            visited = level_visit_state[flags];
            if (visited == 0) {
                level_visit_state[flags] = 1;
            }
        }
    }
    {
        MemoryCardState *card = (MemoryCardState *)memory_card_state;
        /* KEPT: the name from a base of its own */
        char *names = card->card[0].slots[0].name.bytes;

        card->card[0].slots[card->card[0].x14].bolts = gBolts;
        card->card[0].slots[card->card[0].x14].level = g_current_level_index_m;
        card->card[0].slots[card->card[0].x14].time = game_clock_ticks;
        memcpy(names + card->card[0].x14 * sizeof(McSaveSlot), save_clock_time, 8);
        card->card[0].slots[card->card[0].x14].challenge_mode_count = challenge_mode_count;
        memcard_PrepData(memcard_game_data_buffer, 0, mc_gamedata);
        memcard_PrepData(memcard_level_data_buffer, card->xD0, mc_leveldata);
        if (flags >= 0) {
            level_visit_state[g_current_level_index_m] = visited;
            g_current_level_index_m = card->xD0;
        }
        if (card->job < 0) {
            card->job = CARD_SAVE_GAME;
            card->job_card = card->xC8;
        }
    }
done: {
    MemoryCardState *card = (MemoryCardState *)memory_card_state;
    return card->job == CARD_SAVE_GAME;
}
}
