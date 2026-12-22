extern char D_J_L03_001DC860[];
/* The JP version. The shared one, in src/overlays/shared/helicopter_gunship_and_spawners.c, says what it does. */
void moby_draw_callback_update(unsigned char *moby) {
    switch (moby[32]) {
        case MOBY_STARTS:
            setup_textured_grid(D_J_L03_001DC860, 0.6666667f, 32);
            moby[32] = MOBY_RUNS;
            moby[48] = 255;
            break;
        case MOBY_RUNS:
            AddDrawCallback(register_audio_stream_callback, moby);
            break;
    }
}
