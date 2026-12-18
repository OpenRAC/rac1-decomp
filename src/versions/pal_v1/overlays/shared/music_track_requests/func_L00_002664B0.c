/* The PAL v1.00 version. The shared one, in src/overlays/shared/music_track_requests.c, says what it does. */
void request_music_track(int track, int stinger) {
    struct MusicStreamState *b = &cd_read_state;
    if (b->primary.track == track) {
        if (b->requested_track == -1)
            return;
    }
    if (b->primary.state)
        goto pending;
    if (b->transition.state)
        goto pending;
    b->primary.track = track;
    return;
pending:
    cd_read_state.requested_track = track;
    cd_read_state.requested_transition_track = stinger;
}
