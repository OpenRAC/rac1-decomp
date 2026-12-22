extern char music_track_table_by_language[];
/* The US and PAL v1.00 version. The shared one, in src/game/audio/music.c, says what it does. Its help voices come from
   music_track_table_by_language. */
void music_start_help_voice(int track, int flags, int volume) {
    int *stream = (int *)(music_track_table_by_language + (track * 4 + g_game_language * 600));
    struct MusicStreamState *music;

    if (*stream == 0) {
        return;
    }
    music = &cd_read_state;
    if (music->secondary.handle != 0) {
        return;
    }
    music->secondary.handle = STREAM_PENDING;
    music->secondary.state = STREAM_STARTING;
    music->secondary.track = track;
    music->secondary.flags = flags;
    music->secondary.poll_interval = STREAM_POLL_FRAMES;
    music->secondary.remaining_time = STREAM_TIME_UNKNOWN;
    music->secondary.volume = volume;
    music->secondary.crossfade_enabled = 0;
    snd_PlayVAGStreamByLocEx_CB(*stream, 0, 0, 0, *(u8 *)&voice_help_enabled ? volume : 0, 0, STREAM_GROUP_SPEECH, 0,
                                STREAM_FROM_CD | STREAM_START_PAUSED, music_secondary_start_callback,
                                (long)(unsigned int)&music_player_dialogue);
}
