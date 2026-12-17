/* The PAL v1.00 version. The shared one, in src/overlays/shared/cutscene_and_movie_playback.c, says what it does. */
void play_queued_movie(void) {
    flush_cache(0);
    sound_StopAllSounds();
    music_Stop();
    snd_StreamSafeCdSync(0);
    for (;;) {
        MemoryCardState *card = (MemoryCardState *)memory_card_state;
        if (card->state < 3 && card->job < 0) {
            break;
        }
        memcard_update_state();
    }
    play_mpeg_movie(queued_movie_request, movie_request_source_mode, (movie_request_decoder_buffer + 63) & ~63,
                    (movie_request_decoder_state + 63) & ~63, movie_request_audio_context);
    sce_cd_sync_s(0);
    movie_exit_to_gameplay();
}
