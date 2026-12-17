/* The PAL v1.00 version. The shared one, in src/game/system/memcard.c, says what it does. */
void memcard_RestoreInfo(char *buf, int slot, int idx) {
    struct V1Slot {
        char hdr[32];
        McEntry e[5];
        char pad[12];
    };
    struct V1Card {
        struct V1Slot slots[1];
    };
    ((struct V1Card *)memory_card_state_s)->slots[slot].e[idx].valid = memcard_TestChecksum(buf) == 0;
    buf += 16;
    ((struct V1Card *)memory_card_state_s)->slots[slot].e[idx].a = *(int *)buf;
    buf += 12;
    ((struct V1Card *)memory_card_state_s)->slots[slot].e[idx].b = *(int *)buf;
    buf += 12;
    ((struct V1Card *)memory_card_state_s)->slots[slot].e[idx].c = *(int *)buf;
    buf += 12;
    ((struct V1Card *)memory_card_state_s)->slots[slot].e[idx].d = *(int *)buf;
    buf += 12;
    memcpy(((struct V1Card *)memory_card_state_s)->slots[slot].e[idx].name, buf, 8);
}
