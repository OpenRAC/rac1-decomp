/* The PAL v1.00 version. The shared one, in src/game/system/memcard.c, says what it does. */
void memcard_restore_new_game(void) {
    McTemplate *template;
    int end;
    int music;
    int sound;

    calculate_ring_buffer_bounds(disc_table.memcard_data.size << SECTOR_LOG2, &template, &end);
    update_audio_stream_until_idle(1);
    Load((int)template, disc_table.memcard_data.sector, disc_table.memcard_data.size);
    sound = sound_volume;
    music = music_volume;
    memcard_RestoreGame((int)template + template->empty_save);
    sound_volume = sound;
    music_volume = music;
    g_current_level_index_m = 0;
}
