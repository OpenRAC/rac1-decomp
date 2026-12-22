/* The US and PAL v1.00 version. The shared one, in src/game/system/memcard.c, says what it does. */
int check_memory_card_at_start(void) {
    int type, free, format, cmd, result;

    result = sce_mc_get_info(memory_card_state_i[0], memory_card_state_i[1], &type, &free, &format);
    while (sce_mc_sync(1, &memory_card_state_i[0x2E], &memory_card_state_i[0x2F]) == 0) {
        sce_gs_sync_v(0);
    }
    if (memory_card_state_i[0x2F] == -5 || memory_card_state_i[0x2F] < -9) {
    bad:
        return 1;
    }
    if (memory_card_state_i[0x2F] == MC_NO_FORMAT) {
        return 0;
    }
    if (type != 2) {
        goto bad;
    }
    if (format != 0) {
        result = sce_mc_get_dir(memory_card_state_i[0], memory_card_state_i[1], memcard_save_dir_name, 0, -1, 0);
        while (sce_mc_sync(1, &cmd, &result) == 0) {
            sce_gs_sync_v(0);
        }
        if (result <= 0) {
            int t = free < 350;
            return t << 1;
        }
    }
    return 0;
}
