/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
void load_level_zero_preserving_progress(s32 slot) {
    s32 bolts;
    u32 count;
    u8 has_premium_nanotech;
    u8 has_ultra_nanotech;
    s32 *quick_select = KEPT_PROGRESS->quick_select;
    u8 *items;
    s32 i;
    s32 j;

    copy_memory_aligned(KEPT_PROGRESS->gold_weapons, gold_weapon_purchased, 40);
    copy_memory_aligned(KEPT_PROGRESS->items, item_available, 37);
    copy_memory_aligned(KEPT_PROGRESS->ammo, weapon_ammo_counts, 148);
    copy_memory_aligned(KEPT_PROGRESS->gold_bolts, gold_bolts_collected, 80);
    copy_memory_aligned(KEPT_PROGRESS->quick_select, quick_select_items, 32);
    copy_memory_aligned(KEPT_PROGRESS->vendor_stock, vendor_stock, 12);
    copy_memory_aligned(KEPT_PROGRESS->skill_points, gSkillPoints, 32);
    bolts = gBolts;
    count = challenge_mode_count;
    has_premium_nanotech = gSpecialItems[SPECIAL_ITEM_PREMIUM_NANOTECH] != 0;
    has_ultra_nanotech = gSpecialItems[SPECIAL_ITEM_ULTRA_NANOTECH] != 0;
    items = KEPT_PROGRESS->items;
    load_and_initialize_level_chunk();
    copy_memory_aligned(gold_weapon_purchased, KEPT_PROGRESS->gold_weapons, 40);
    for (j = 0; preserved_item_available_indices[j] != -1; j++) {
        item_available[preserved_item_available_indices[j]] = items[preserved_item_available_indices[j]];
    }
    copy_memory_aligned(weapon_ammo_counts, KEPT_PROGRESS->ammo, 148);
    copy_memory_aligned(gold_bolts_collected, KEPT_PROGRESS->gold_bolts, 80);
    for (i = 0; i < 8; i++) {
        s32 item = quick_select[i];
        quick_select_items[i] = item_available[item] ? item : 0;
    }
    copy_memory_aligned(vendor_stock, KEPT_PROGRESS->vendor_stock, 12);
    copy_memory_aligned(gSkillPoints, KEPT_PROGRESS->skill_points, 32);
    gBolts = bolts;
    if (has_premium_nanotech) {
        gSpecialItems[SPECIAL_ITEM_PREMIUM_NANOTECH] = 1;
        hero_max_health = 5;
    }
    if (has_ultra_nanotech) {
        gSpecialItems[SPECIAL_ITEM_ULTRA_NANOTECH] = 1;
        hero_max_health = 8;
    }
    challenge_mode_count = count + 1;
    gHelpDeskVoice[0] = 0;
    gHelpDeskText[0] = 0;
    sce_cd_read_clock(save_clock_time);
    sce_scf_get_local_time_from_rtc(save_clock_time);
    if (slot >= 0) {
        memory_card_state.card[0].save_index = slot;
        memory_card_state.card[0].slots[slot].id = 0;
        memcard_MakeWholeSave(menu_system.kept_save);
        memory_card_state.save_data = menu_system.kept_save;
        memory_card_state.xC8 = 0;
        if (memory_card_state.err < 0) {
            memory_card_state.errCard = 0;
            memory_card_state.err = CARD_JOB_SAVE;
        }
    }
}
