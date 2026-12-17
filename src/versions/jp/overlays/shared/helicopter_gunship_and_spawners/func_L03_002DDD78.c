extern char D_J_L03_001DC860[];
/* The JP version. The shared one, in src/overlays/shared/helicopter_gunship_and_spawners.c, says what it does. */
void moby_draw_callback_update(unsigned char *moby) {
    switch (moby[0x20]) {
        case 0:
            prepare_scaled_float_table_with_target_byte(D_J_L03_001DC860, 0.6666667f, 32);
            moby[0x20] = 1;
            moby[0x30] = 255;
            break;
        case 1:
            AddDrawCallback(register_audio_stream_callback, moby);
            break;
    }
}
