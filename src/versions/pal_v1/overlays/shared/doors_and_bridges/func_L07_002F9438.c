extern char umbris_ocean_grid[];
/* The PAL v1.00 version. The shared one, in src/overlays/shared/doors_and_bridges.c, says what it does. */
void moby_draw_registration_update(unsigned char *moby) {
    switch (moby[32]) {
        case 0:
            moby[32] = 1;
            moby[48] = 255;
            prepare_scaled_float_table_with_target_byte(umbris_ocean_grid, 128, 1.0f);
            break;
        case 1:
            AddDrawCallback(register_audio_stream_callback, moby);
            break;
    }
}
