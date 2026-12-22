extern char D_J_L07_00208C20[];
/* The JP version. The shared one, in src/overlays/l07_umbris/taxi_platform.c, says what it does. */
void ocean_umbris_update(Moby *moby) {
    switch (moby->state) {
        case OCEAN_STARTS:
            prepare_scaled_table_with_byte_128(D_J_L07_00208C20, 0.66666669f);
            moby->state = OCEAN_RUNS;
            moby->update_dist = 255;
            break;
        case OCEAN_RUNS:
            if (!is_point_in_cuboid(umbris_camera_pos, *(s32 *)moby->pvars)) {
                add_draw_callback_before_shrubs((void *)draw_grid_of_level, moby);
            }
            break;
    }
}
