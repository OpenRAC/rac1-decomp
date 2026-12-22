extern char D_E1_L14_001E9BE0[]; /* the table in this version */
/* The PAL v1.00 version: the shared one, in src/overlays/l14_oltanis/bolt_thief_and_path_cameras.c, with another
   table. */
void textured_grid_update_l14(Moby *moby) {
    switch (moby->state) {
        case MOBY_STARTS:
            setup_textured_grid(D_E1_L14_001E9BE0, 0.6666667f, 64);
            moby->state = MOBY_RUNS;
            moby->update_dist = 255;
            break;
        case MOBY_RUNS:
            AddDrawCallback(register_audio_stream_callback, moby);
            break;
    }
}
