/* The PAL v1.00 version. The shared one, in src/overlays/shared/debug_menu_and_text.c, says what it does. */
void draw_framebuffer_with_timed_text(void) {
    TimedText *entry;
    int left;

    if (skip_frame == 0) {
        queue_framebuffer_upload(slideshow.shown);
        if (0.0f < gFadeLvl) {
            if (1.0f < gFadeLvl) {
                gFadeLvl = 1.0f;
            }
            emit_rgba_draw_packet(0, 0, 0, truncate_float_to_s32(gFadeLvl * 128.0f));
        }
        ResetGsRegisters();
        ((void (*)(int))SetupGifPaging)(0);
        entry = timed_text_records;
        left = 182; /* a fixed number of texts here, not a list with an end */
        do {
            draw_timed_text(entry, slideshow.time);
            entry++;
        } while (--left >= 0);
        DoGifPaging();
    }
}
