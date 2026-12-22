/* Plays a movie: `buffer` is for the pictures, `state` for everything else (MovieState). `language` says which sound.
   KEPT: both names of the state. */
int play_mpeg_movie(int sector, int size, int buffer, char *state, int language) {
    decoder_buffer_address = buffer;
    decoder_state_gp = (MovieState *)state;
    change_thread_priority(get_thread_id(), 1);
    if (initAll(sector, size, language)) {
        MovieState *movie = decoder_state_gp;
        read_mpeg(&movie->video, &movie->read, &movie->file);
    }
    termAll();
    decoder_buffer_address = 0;
    decoder_state = 0;
    return 0;
}
