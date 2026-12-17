extern char D_E1_L14_001E9BE0[];
/* The PAL v1.00 version. The shared one, in src/overlays/l14_oltanis/bolt_thief_and_path_cameras.c,
   says what it does. */
void audio_stream_callback_keeper_update(unsigned char *moby) {
    switch (moby[0x20]) {
        case 0:
            prepare_scaled_float_table_with_target_byte(D_E1_L14_001E9BE0, 0.6666667f, 64);
            moby[0x20] = 1;
            moby[0x30] = 255;
            break;
        case 1:
            AddDrawCallback(register_audio_stream_callback, moby);
            break;
    }
}
