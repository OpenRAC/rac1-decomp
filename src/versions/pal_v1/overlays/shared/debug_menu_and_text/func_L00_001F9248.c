/* The PAL v1.00 version. The shared one, in src/overlays/shared/debug_menu_and_text.c, says what it does. */
void draw_dialog_background_and_text(void) {
    if (skip_frame == 0) {
        if (GetDebugOverlayMode() == GAME_MODE_PLAY) {
            append_gif_transfer_packet();
            debug_profiler_color = PROFILER_RED;
            DrawDebugProfiler();
        } else {
            if (GetDebugOverlayMode() == GAME_MODE_MENU)
                draw_pause_menu_pages(1);
        }
        /* this version makes what is behind the message darker */
        emit_rgba_draw_packet(0, 0, 0, 64);
        draw_freeze_message_box();
    }
}
