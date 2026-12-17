/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
void update_skill_point_and_gold_weapon_menu_entries(void) {
    int a = count_skill_points() >= 15;
    int b = count_skill_points() >= 30;
    int c = count_gold_weapons() >= 10;

    {
        char *g = reward_menu_items;
        *(short *)(g + 0x3E) = a ? 3 : 2;
    }
    {
        char *g = reward_menu_items;
        *(short *)(g + 0x4A) = b ? 3 : 2;
    }
    {
        char *g = reward_menu_items;
        *(short *)(g + 0x56) = c ? 10 : 2;
    }
    {
        char *g = reward_menu_items;
        *(short *)(g + 0x62) = c ? 3 : 2;
    }
    {
        char *h = reward_menu_page;
        *(int *)(h + 0x14) = a ? TEXT_GOODIE_ART : TEXT_NEED_15_SKILL_POINTS;
        *(int *)(h + 0x18) = b ? TEXT_GOODIE_EPILOGUE : TEXT_NEED_ALL_SKILL_POINTS;
        *(int *)(h + 0x1C) = c ? TEXT_GOODIE_BEHIND_THE_SCENES : TEXT_NEED_ALL_GOLD_WEAPONS;
        *(int *)(h + 0x20) = c ? TEXT_GOODIE_COMMERCIALS : TEXT_NEED_ALL_GOLD_WEAPONS;
    }
    {
        char *g = reward_menu_items;
        *(short *)(g + 0x60) = 0;
    }
}
