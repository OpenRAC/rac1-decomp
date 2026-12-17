/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int rebuild_configured_text_label_list(void) {
    int cheats[8];
    int texts[7];
    int i, count;

    *(Blk32 *)cheats = cheat_menu_ids_init;
    *(Blk28 *)texts = cheat_menu_text_ids_init;
    count = 0;
    for (i = 0; i < 12; i++) {
        if (cheats[i] != -1 && selector_available[cheats[i]] != 0) {
            cheat_toggle_menu_items[count].text = texts[i];
            cheat_toggle_menu_items[count].flag = &gCheats[cheats[i]];
            cheat_toggle_menu_items[count].on_text = TEXT_ON;
            cheat_toggle_menu_items[count].off_text = TEXT_OFF;
            cheat_toggle_menu_items[count].flags = 0;
            count++;
        }
    }
    cheat_toggle_menu_items[count].text = 0;
    return 0;
}
