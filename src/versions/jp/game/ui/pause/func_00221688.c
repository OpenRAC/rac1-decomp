/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
int advance_audio_stream_state(MenuScreen *screen) {
    switch (screen->data.stream.state) {
        case STREAM_START:
            if (screen->data.stream.buffer[0] != 0 && cd_read_state.read_state == 0) {
                if (start_audio_stream_read(screen->data.stream.buffer[0], disc_table.unk2C8[5].sector,
                                            disc_table.unk2C8[5].size) != 0) {
                    screen->data.stream.state++;
                } else {
                    screen->data.stream.state = STREAM_FAILED;
                }
            }
            break;
        case STREAM_FIRST_READS:
            if (cd_read_state.read_state == 0) {
                screen->data.stream.state = STREAM_FIRST_READY;
            }
            break;
        case STREAM_FIRST_READY:
            if (screen->data.stream.buffer[1] != 0 && cd_read_state.read_state == 0) {
                if (start_audio_stream_read(screen->data.stream.buffer[1], disc_table.unk2F8[5].sector,
                                            disc_table.unk2F8[5].size) != 0) {
                    screen->data.stream.state++;
                } else {
                    screen->data.stream.state = STREAM_FAILED;
                }
            }
            break;
        case STREAM_SECOND_READS:
            if (cd_read_state.read_state == 0) {
                screen->data.stream.state = STREAM_SECOND_READY;
            }
            break;
    }
    return 0;
}
