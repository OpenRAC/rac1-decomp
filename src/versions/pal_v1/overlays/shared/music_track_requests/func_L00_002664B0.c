/* The PAL v1.00 version. The shared one, in src/overlays/shared/music_track_requests.c, says what it does. */
void request_music_track(int track, int stinger) {
    char *b = cd_read_state;
    if (*(short *)(b + 56) == track) {
        if (*(signed char *)(b + 34) == -1)
            return;
    }
    if (*(short *)(b + 62))
        goto pending;
    if (*(short *)(b + 118))
        goto pending;
    *(short *)(b + 56) = track;
    return;
pending:
    cd_read_state[34] = track;
    cd_read_state[35] = stinger;
}
