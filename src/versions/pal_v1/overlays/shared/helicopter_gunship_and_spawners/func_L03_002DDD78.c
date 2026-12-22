extern char D_E1_L03_001DC0A0[];
/* The PAL v1.00 version. The shared one, in src/overlays/shared/helicopter_gunship_and_spawners.c,
   says what it does. */
void kerwan_ocean_update(unsigned char *moby) {
    switch (moby[32]) {
        case MOBY_STARTS:
            setup_textured_grid(D_E1_L03_001DC0A0, 0.6666667f, 32);
            moby[32] = MOBY_RUNS;
            moby[48] = 255;
            break;
        case MOBY_RUNS:
            AddDrawCallback(draw_grid_of_level, moby);
            break;
    }
}
