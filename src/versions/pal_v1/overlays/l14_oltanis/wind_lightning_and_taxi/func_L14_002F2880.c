/* The PAL v1.00 version. The shared one, in src/overlays/l14_oltanis/wind_lightning_and_taxi.c, says what it does. */
void request_taxi_stop_prompt(char *moby) {
    char *data = *(char **)(moby + 0x78);
    int v = *(short *)(data + 0xB4);
    if (*(unsigned char *)(moby + 0x20) == 5) {
        v = *(short *)(data + 0xB6);
    }
    switch (v) {
        case 0:
            try_set_help_message(4, TEXT_ASK_TAXI_TO_UPPER_CITY);
            break;
        case 1:
            try_set_help_message(4, TEXT_ASK_TAXI_TO_SHIP);
            break;
        case 2:
            try_set_help_message(4, TEXT_ASK_TAXI_TO_SHIP);
            break;
        case 3:
            try_set_help_message(4, TEXT_ASK_TAXI_TO_SHIP);
            break;
        case 4:
            try_set_help_message(4, TEXT_ASK_GO_TO_RACEWAY);
            break;
        default:
            try_set_help_message(4, TEXT_ASK_TAKE_TAXI);
            break;
    }
}
