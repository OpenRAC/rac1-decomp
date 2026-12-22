/* Plays the movie until it ends or the player skips it with Start: only one that was seen before, or with all four
   shoulder buttons held. Returns 1 when it was skipped. */
int read_mpeg(VideoDec *video, ReadBuf *ring, StrFile *file) {
    int aborted = 0;
    int started = 0;
    int bytes_left = file->size;
    int bytes_to_read;
    int space;
    int bytes_read;
    int bytes_ready;
    int used;
    int write_at;
    int read_at;

    flush_cache(0);
    bytes_to_read = bytes_left;
    flush_cache(2);
    sce_gs_sync_v(0);

    while (bytes_left >= 5 && videoDecGetState(video) != VIDEO_DONE) {
        int is_skipped;

        UpdatePad();
        if (decode_mode != MOVIE_NO_SKIP) {
            if (decode_mode == MOVIE_ANY_BUTTON && g_controller_state.pressed != 0) {
                is_skipped = 1;
            } else if ((challenge_mode || challenge_mode_count || decode_mode || g_current_level_index <= 0) &&
                       (g_controller_state.pressed & PAD_START)) {
                is_skipped = 1;
            } else if ((g_controller_state.held & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1)) ==
                           (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1) &&
                       (g_controller_state.pressed & PAD_START)) {
                is_skipped = 1;
            } else {
                is_skipped = 0;
            }
            if (is_skipped) {
                aborted = 1;
                videoDecAbort(&decoder_state_gp->video);
            }
        }
        space = readBufBeginPut(ring, &write_at);
        if (bytes_to_read > 0 && space >= READ_BYTES) {
            bytes_read = read_cd_stream_sectors(file, write_at, READ_BYTES, 0);
            readBufEndPut(ring, bytes_read);
            bytes_to_read -= bytes_read;
        }
        proceedAudio();
        switchThread();
        bytes_ready = readBufBeginGet(ring, &read_at);
        if (bytes_ready > 0) {
            int size = ring->state.size;

            used = sce_mpeg_demux_pss_ring_buffer(video, read_at, bytes_ready, ring, size);
            readBufEndGet(ring, used);
            bytes_left -= used;
        }
        proceedAudio();
        if (!started && voBufIsFull(&decoder_state->output) && isAudioOK()) {
            started = 1;
            startDisplay(1);
            audioDecStart(&decoder_state->audio);
        }
    }

    while (!videoDecFlush(video)) {
        proceedAudio();
        switchThread();
    }
    while (!videoDecIsFlushed(video) && videoDecGetState(video) != VIDEO_DONE) {
        proceedAudio();
        switchThread();
    }
    endDisplay();
    audioDecReset(&decoder_state->audio);
    snd_SetMasterVolume(VOLUME_MOVIE, voice_pool.group_volume[VOLUME_MOVIE]);
    snd_FlushSoundCommands();
    return aborted;
}
