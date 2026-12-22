/* The US and PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int clear_menu_preview_pair(MenuScreen *screen) {
    /* The game deletes the second with what is left of the first. */
    screen->data.preview.second_moby =
        (Moby *)delete_moby((int)(screen->data.preview.moby = (Moby *)delete_moby((int)screen->data.preview.moby)));
    return 0;
}
