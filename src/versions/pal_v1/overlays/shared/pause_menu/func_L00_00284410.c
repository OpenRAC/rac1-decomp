/* The PAL v1.00 version. The shared one, in src/overlays/shared/pause_menu.c, says what it does. */
void process_unlock_code_input(void) {
    PadDwords *pad = (PadDwords *)&g_controller_state;
    int count0, code_count;
    int planet, special, skill_point;
    int pressed, key, count, j, code, index, matched;
    if ((pad->unmasked.l & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1)) == (PAD_R2 | PAD_L1)) {
        pressed = pad->unmasked.w.hi;
        if (!(pressed & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT | PAD_SQUARE | PAD_CIRCLE)))
            return;

        if (unlock_code_input_count >= UNLOCK_CODE_LENGTH)
            return;
        if (pressed & PAD_UP)
            key = 0;
        else if (pressed & PAD_DOWN)
            key = 1;
        else if (pressed & PAD_LEFT)
            key = 2;
        else if (pressed & PAD_RIGHT)
            key = 3;
        else
            key = (pressed & PAD_SQUARE) ? 4 : 5;
        count = unlock_code_input_count;
        unlock_code_input[count++] = key;
        unlock_code_input_count = count;
        if (count != UNLOCK_CODE_LENGTH)
            return;
        code = -1;
        index = 2;
        /* FAKEMATCH: the number through memory; as a plain constant it is not kept in a register. */
        count0 = 147;
        code_count = *(int *)&count0;
        for (; index < code_count; index++) {
            matched = 1;
            for (j = 0; j < UNLOCK_CODE_LENGTH; j++) {
                if (unlock_code_input[j] != unlock_code_key_table[(j * index + index) & 255]) {
                    matched = 0;
                    break;
                }
            }
            if (matched) {
                code = index - 2;
                break;
            }
        }
        if (code == -1)
            return;
        planet = code - 36;
        special = code - 55;
        skill_point = code - 61;
        if (code < 37) {
            item_available[code] = 1;
            items_acquired[code] = 1;
        } else if ((unsigned)(code - 37) < 18) {
            unlock_planet(planet);
        } else if ((unsigned)special < 6) {
            u8 *items = gSpecialItems;
            items[special] = 1;
        } else if ((unsigned)skill_point < 30) {
            u8 *done = gSkillPoints + skill_point;
            if (!*done) {
                *done = 1;
                allocate_voice_for_bank_entry(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
    } else {
        unlock_code_input_count = 0;
    }
}
