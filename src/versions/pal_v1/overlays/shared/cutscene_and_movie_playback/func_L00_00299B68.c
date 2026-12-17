extern int skip_frame_gp SDATA(skip_frame);
/* The PAL v1.00 version. The shared one, in src/overlays/shared/cutscene_and_movie_playback.c, says what it does. */
void start_scene(int scene) {
    struct Hero *hero;
    Moby *moby;
    struct MusicStreamState *music;
    struct MusicStreamState *stream;
    CutsceneState *cs;
    int i;
    int offset;
    float one;

    if (scene < 0)
        return;
    hero = &g_hero;
    if (hero->health.hp == 0) {
        hero_respawn();
        return;
    }
    music_Pause(0);
    update_audio_stream_until_idle(0);
    skip_frame_gp = 1;
    FastMemSet(&cutscene_state, 0, 448);
    FastMemSet(extra_scale_manipulator, 0, 64);
    FastMemSet(hero_scale_manipulator, 0, 64);
    FastMemSet(cheat_scale_manipulator, 0, 64);
    FastMemSet(cheat_scale_manipulator_class_555, 0, 64);
    FastMemSet(cheat_scale_manipulator_giant_clank, 0, 64);
    cutscene_state.scene = scene;
    offset = lvl_vu_chain_buffer_size - SCENE_PART_MEMORY;
    one = 1.0f;
    big_head_cutscene_fov_scale = one;
    *(int *)((char *)&big_head_cutscene_fov_scale + 4) = 0; /* big_head_cutscene_camera_pullback */
    cutscene_state.frame = 0;
    cutscene_state.chunk = 0;
    lvl_vu_chain_buffer_size = offset;
    cutscene_state.memory = lvl_resource_buffers[1] + offset;
    cutscene_state.memory2 = lvl_resource_buffers[2] + offset;
    clear_active_help_record();
    gFadeLvl = one;
    cinematic_mode = GAME_MODE_CUTSCENE;
    level_white_fade_level = 0;
    HeroEnterMoveState(HERO_STATE_CUTSCENE, 2);
    hero->hide_hero = 1;
    set_hero_item_moby_flag_bit0();
    if (active_scene_trigger_target != 0)
        active_scene_trigger_target->flags |= MOBY_HIDDEN;
    if (level_menu_system_target != 0)
        level_menu_system_target->flags |= MOBY_HIDDEN;
    start_cutscene_chunk_read(0);
    FadeToBlack(scale_ticks(6));
    update_audio_stream_until_idle(1);
    update_world_object_animation();
    for (moby = level_mobys_end; moby->state != MOBY_LIST_END; moby++) {
        if (moby->state & MOBY_GONE)
            continue;
        if (moby->oclass == MOBY_CLASS_MINE_74 || moby->oclass == MOBY_CLASS_DECOY) {
            moby->flags |= MOBY_HIDDEN_BY_SCENE;
        }
    }
    music = &cd_read_state;
    music->queued_secondary_track = cutscene_state.scene;
    while (stream = &cd_read_state, stream->secondary.state != STREAM_READY) {
        sound_update();
        sce_gs_sync_v(0);
    }
    cs = &cutscene_state;
    cs->sound_start = -3;
    ((int (*)(void))continue_audio_stream_if_ready)();
    ((int (*)(int))start_cutscene_chunk_read)(1);
    for (i = 0; cs->sound_start < i; i--) {
        sce_gs_sync_v(0);
    }
}
