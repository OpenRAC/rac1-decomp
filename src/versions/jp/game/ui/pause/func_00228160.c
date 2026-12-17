/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
void update_skill_point_and_gold_weapon_menu_entries(void) {
    int some_skill_points = count_skill_points() >= 15;
    int all_skill_points = count_skill_points() >= 30;
    int all_gold_weapons = count_gold_weapons() >= 10;

    /* KEPT: a pointer to the list in each block; by the name itself the address is made in another way. */
    {
        MenuTextItem *items = reward_menu_items;
        items[5].action = some_skill_points ? LIST_OPENS_PAGE : LIST_REFUSES;
    }
    {
        MenuTextItem *items = reward_menu_items;
        items[6].action = all_skill_points ? LIST_OPENS_PAGE : LIST_REFUSES;
    }
    {
        MenuTextItem *items = reward_menu_items;
        items[7].action = all_gold_weapons ? LIST_PLAYS_MOVIE_LANGUAGE_0 : LIST_REFUSES;
    }
    {
        MenuTextItem *items = reward_menu_items;
        items[8].action = all_gold_weapons ? LIST_OPENS_PAGE : LIST_REFUSES;
    }
    {
        s32 *help = reward_menu_page;
        help[5] = some_skill_points ? TEXT_GOODIE_ART : TEXT_NEED_15_SKILL_POINTS;
        help[6] = all_skill_points ? TEXT_GOODIE_EPILOGUE : TEXT_NEED_ALL_SKILL_POINTS;
        help[7] = all_gold_weapons ? TEXT_GOODIE_BEHIND_THE_SCENES : TEXT_NEED_ALL_GOLD_WEAPONS;
        help[8] = all_gold_weapons ? TEXT_GOODIE_COMMERCIALS : TEXT_NEED_ALL_GOLD_WEAPONS;
    }
    {
        MenuTextItem *items = reward_menu_items;
        items[8].text = 0;
    }
}
