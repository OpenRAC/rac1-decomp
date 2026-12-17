extern MobyStates D_E1_L00_001BB280;
/* The PAL v1.00 version. The shared one, in src/overlays/shared/pause_menu.c, says what it does. */
void set_checkpoint(void *pos, void *rot) {
    unsigned char *killed;
    int i;
    int level;
    CheckpointState *state;

    copy_memory_by_alignment((int)&D_E1_L00_001BB280, &current_moby_states, 1028);
    level = g_current_level_index;
    for (killed = current_moby_states.killed, i = 0; i < 2047; i++, killed++) {
        int how = *killed;
        if ((unsigned char)how == 0)
            continue;
        if ((unsigned char)how != 1 && saved_mission_state[level][(unsigned char)how - 2] != 255)
            continue;
        D_E1_L00_001BB280.killed[i] = how;
        level_moby_killed[level][i >> 5] |= 1 << (i & 31);
        session_moby_killed[i >> 5] |= 1 << (i & 31);
    }
    state = &checkpoint_level_state;
    state->valid = 1;
    qcopy(&state->hero_position, pos);
    qcopy(&state->hero_rot, rot);
    {
        Hero *hero = &g_hero;
        SoundVoices *voices = &voice_pool;
        struct MusicStreamState *music = &cd_read_state;
        Moby *moby = hero->moby;
        signed char requested_track = music->requested_track;

        state->hero_light[0] = ((int *)&moby->spawn_frame)[0];
        state->hero_light[1] = ((int *)&moby->spawn_frame)[1];
        state->hero_unk80 = moby->unk80;
        state->vehicle_mode = hero->vehicle_mode;
        state->hero_moby = (int)moby;
        state->vehicle_start_state = hero->vehicle_start_state;
        state->reverb_depth = voices->reverb_depth;
        state->reverb_type = voices->reverb_type;
        state->reverb_delay = voices->reverb_delay;
        state->reverb_feedback = voices->reverb_feedback;
        if (requested_track != -1) {
            state->music_track = requested_track;
        } else {
            state->music_track = music->primary.track;
        }
    }
}
