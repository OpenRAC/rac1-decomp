extern int skip_frame_gp SDATA(skip_frame);
/* The PAL v1.00 version. The shared one, in src/overlays/shared/cutscene_and_movie_playback.c, says what it does. */
void finish_cutscene(void) {
    Moby *moby;
    struct MusicStreamState *music = &cd_read_state;
    float *pos;
    Hero *hero;
    float ground, floor;
    int i;

    if ((unsigned short)(music->secondary.state - 6) >= 2)
        music->secondary.state = 5;
    skip_frame_gp = 1;
    select_level_vu_chain();
    FadeToBlack(12);
    render_view_tan_half_fov = 0.63f;
    cinematic_mode = GAME_MODE_PLAY;
    gFadeLvl = 0;
    UpdateViewContext();
    for (i = 0; i < cutscene_state_c.moby_count; i++) {
        Moby *actor = cutscene_state_c.mobys[i];
        if (actor) {
            /* its animation is the last one of the class */
            actor->pclass->seq_count--;
            actor->pclass->seqs[actor->pclass->seq_count] = 0;
            DeleteMoby(actor);
        }
    }
    for (moby = level_mobys_end; moby->state != MOBY_LIST_END; moby++) {
        if (!(moby->state & MOBY_GONE) && (moby->oclass == MOBY_CLASS_MINE_74 || moby->oclass == MOBY_CLASS_DECOY))
            moby->flags &= 0xFFFF ^ MOBY_HIDDEN_BY_SCENE;
    }
    pos = &g_hero.motion.pos.f[0];
    HeroEnterMoveState(HERO_STATE_IDLE, 1);
    ground = probe_ground_height(pos, 0, 0.5f);
    if (2.0f < ground) {
        /* KEPT: back from the place to the start of the hero; with pos[2] the code is different. */
        pos -= 32;
        if (absolute_float(((Hero *)pos)->motion.pos.f[2] - ground) < 4.5f)
            ((Hero *)pos)->motion.pos.f[2] = ground;
    }
    hero = &g_hero;
    hero->hide_hero = 0;
    update_hero_item_moby_flags();
    if (cutscene_state_c.moves_hero) {
        floor = probe_ground_height(&cutscene_state_c.hero_pos, 0, 0.5f);
        if (2.0f < floor && absolute_float(cutscene_state_c.hero_pos.f[2] - floor) < 2.0f)
            cutscene_state_c.hero_pos.f[2] = floor;
        place_hero(cutscene_hero_pos, cutscene_hero_pos + 16, HERO_STATE_IDLE, 1);
    }
    if (active_scene_trigger.moby)
        active_scene_trigger.moby->flags &= ~MOBY_HIDDEN;
    if (level_menu_system.scene_moby) {
        ((Moby *)level_menu_system.scene_moby)->flags &= ~MOBY_HIDDEN;
        level_menu_system.scene_moby = 0;
    }
    if (active_scene_trigger.moby) {
        Moby *trigger = active_scene_trigger.moby;
        void *entry = active_scene_trigger.entry;
        active_scene_trigger.moby = 0;
        active_scene_trigger.entry = 0;
        process_menu_entry(trigger, entry, 1);
    }
    music_set_active_track_value(scale_ticks(30));
}
