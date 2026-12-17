extern char D_E1_L07_00208460[];
/* The PAL v1.00 version. The shared one, in src/overlays/l07_umbris/taxi_platform.c, says what it does. */
void ocean_umbris_update(unsigned char *moby) {
    switch (moby[0x20]) {
        case 0:
            prepare_scaled_table_with_byte_128(D_E1_L07_00208460, 0.66666669f);
            moby[0x20] = 1;
            moby[0x30] = 255;
            break;
        case 1:
            if (!is_point_inside_clip_volume(umbris_camera_pos, **(int **)(moby + 0x78))) {
                AddDrawCallback((void *)register_audio_stream_callback, moby);
            }
            break;
    }
}
