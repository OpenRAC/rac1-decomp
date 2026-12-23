/* The US and PAL v1.00 version. The shared one, in src/game/system/memcard.c, says what it does. MemoryCardStateV1 and
   the buffer are declared with memcard_update_state (func_00209E68.c). */
int memcard_Save(int slot, int flags) {
    unsigned char visited;

    sce_cd_read_clock(save_clock_time);
    sce_scf_get_local_time_from_rtc(save_clock_time);
    copy_level_object_positions();
    save_map_coverage(map_coverage_pages + (g_current_level_index_m << SECTOR_LOG2));
    {
        MemoryCardStateV1 *card = (MemoryCardStateV1 *)memory_card_state;
        int active = card->chosen_card;
        int requests;

        if (active == -1 || card->card[active].save_index < 0) {
            return slot == 0;
        }
        requests = card->save_requests | slot;
        card->save_requests = requests;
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
        card->level_index = g_current_level_index_m;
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
        MemoryCardStateV1 *card = (MemoryCardStateV1 *)memory_card_state;
        /* KEPT: the name from a base of its own */
        char *names = card->card[0].slots[0].name.bytes;

        card->card[0].slots[card->card[0].save_index].bolts = gBolts;
        card->card[0].slots[card->card[0].save_index].level = g_current_level_index_m;
        card->card[0].slots[card->card[0].save_index].time = game_clock_ticks;
        memcpy(names + card->card[0].save_index * sizeof(McSaveSlot), save_clock_time, 8);
        card->card[0].slots[card->card[0].save_index].challenge_mode_count = challenge_mode_count;
        memcard_PrepData(memcard_game_data_buffer, 0, mc_gamedata);
        memcard_PrepData(level_data_buffer_v1, card->level_index, mc_leveldata);
        if (flags >= 0) {
            level_visit_state[g_current_level_index_m] = visited;
            g_current_level_index_m = card->level_index;
        }
        if (card->job < 0) {
            card->job = CARD_SAVE_GAME;
            card->job_card = card->chosen_card;
        }
    }
done: {
    MemoryCardStateV1 *card = (MemoryCardStateV1 *)memory_card_state;
    return card->job == CARD_SAVE_GAME;
}
}
