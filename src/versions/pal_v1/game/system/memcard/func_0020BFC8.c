extern char D_E1_001506D0[];
/* The PAL v1.00 version. The shared one, in src/game/system/memcard.c, says what it does. */
int memcard_Save(int slot, int flags) {
    unsigned char saved;

    sce_cd_read_clock(save_clock_time);
    sce_scf_get_local_time_from_rtc(save_clock_time);
    copy_level_object_positions();
    save_map_coverage(map_coverage_pages + (g_current_level_index_m << SECTOR_LOG2));
    {
        char *p = memory_card_state;
        int active = ((struct MemoryCardState *)p)->chosen_card;
        int mask;

        if (active == -1 || *(int *)(p + active * 0xB8 + 0x14) < 0) {
            return slot == 0;
        }
        mask = *(int *)(p + 0xF4) | slot;
        *(int *)(p + 0xF4) = mask;
        if (mask == 0) {
            goto done;
        }
        if (slot == 0) {
            mode_freeze_flags |= CARD_FLAG_AUTO_SAVE;
        }
        if (((struct MemoryCardState *)p)->state >= 3) {
            goto done;
        }
        if (((struct MemoryCardState *)p)->job >= 0) {
            goto done;
        }
        ((struct MemoryCardState *)p)->level_index = g_current_level_index_m;
        saved = 0;
        if (flags >= 0) {
            g_current_level_index_m = flags;
            saved = level_visit_state[flags];
            if (saved == 0) {
                level_visit_state[flags] = 1;
            }
        }
    }
    {
        char *q = memory_card_state;
        char *names = q + 0x30;

        *(int *)(q + *(int *)(q + 0x14) * 0x1C + 0x24) = gBolts;
        *(int *)(q + *(int *)(q + 0x14) * 0x1C + 0x20) = g_current_level_index_m;
        *(int *)(q + *(int *)(q + 0x14) * 0x1C + 0x2C) = game_clock_ticks;
        memcpy(names + *(int *)(q + 0x14) * 28, save_clock_time, 8);
        *(int *)(q + *(int *)(q + 0x14) * 0x1C + 0x28) = challenge_mode_count;
        memcard_PrepData(memcard_game_data_buffer, 0, mc_gamedata);
        memcard_PrepData(D_E1_001506D0, ((struct MemoryCardState *)q)->level_index, mc_leveldata);
        if (flags >= 0) {
            level_visit_state[g_current_level_index_m] = saved;
            g_current_level_index_m = ((struct MemoryCardState *)q)->level_index;
        }
        if (((struct MemoryCardState *)q)->job < 0) {
            ((struct MemoryCardState *)q)->job = 15;
            ((struct MemoryCardState *)q)->job_card = ((struct MemoryCardState *)q)->chosen_card;
        }
    }
done: {
    struct MemoryCardState *r = (struct MemoryCardState *)memory_card_state;
    return r->job == 15;
}
}
