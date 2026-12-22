/* The PAL v1.00 version. The shared one, in src/game/system/memcard.c, says what it does. */
void memcard_RestoreInfo(char *buf, int slot, int idx) {
    struct V1Slot {
        char hdr[32];
        McSaveSlot slots[5];
        char pad[12];
    };
    struct V1Card {
        struct V1Slot slots[1];
    };
    ((struct V1Card *)memory_card_state_s)->slots[slot].slots[idx].is_broken = memcard_TestChecksum(buf) == 0;
    buf += 16;
    ((struct V1Card *)memory_card_state_s)->slots[slot].slots[idx].level = *(int *)buf;
    buf += 12;
    ((struct V1Card *)memory_card_state_s)->slots[slot].slots[idx].bolts = *(int *)buf;
    buf += 12;
    ((struct V1Card *)memory_card_state_s)->slots[slot].slots[idx].challenge_mode_count = *(int *)buf;
    buf += 12;
    ((struct V1Card *)memory_card_state_s)->slots[slot].slots[idx].time = *(int *)buf;
    buf += 12;
    memcpy(((struct V1Card *)memory_card_state_s)->slots[slot].slots[idx].name.bytes, buf, 8);
}
