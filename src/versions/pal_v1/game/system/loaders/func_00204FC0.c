/* The PAL v1.00 version. The shared one, in src/game/system/loaders.c, says what it does. */
void update_world_object_animation(void *unused) {
    SceneChunkFile *chunk;
    struct Moby *moby;
    int *actor_offset;
    int *actor;
    int i;
    int k;
    int seq;
    int oclass;
    int offset;
    int places;
    int subtitles;

    flush_cache(0);
    fast_decompress(render_sequence_t.memory2, render_sequence_t.memory);
    flush_cache(0);

    chunk = (SceneChunkFile *)render_sequence_t.memory;
    render_sequence_t.camera_frame = 0;
    actor_offset = chunk->actors;
    render_sequence_t.length = chunk->length;
    subtitles = chunk->subtitles;
    render_sequence_t.sound_start = chunk->sound_start;
    render_sequence_t.moby_count = chunk->moby_count;
    render_sequence_t.camera_path = (CutsceneCameraKey *)((int)chunk + chunk->camera_path);
    if (subtitles < 1024) {
        render_sequence_t.subtitles = 0;
    } else {
        render_sequence_t.subtitles = (struct Subtitle *)((int)chunk + subtitles);
    }

    for (i = 0; i < render_sequence_t.moby_count; i++) {
        offset = *actor_offset++;
        actor = (int *)((unsigned char *)chunk + offset);
        oclass = actor[0];
        actor = (int *)((unsigned char *)actor + 12);
        places = (int)chunk + actor[0];
        actor = (int *)((unsigned char *)actor + 4);
        if (g_game_mode == GAME_MODE_SPACE && i == 0 && oclass == MOBY_CLASS_PURPLE_SHIP_533) {
            oclass = cutscene_moby_ids_by_content_variant[level_render_state.ship_model];
        }
        moby = render_sequence_t.mobys[i];
        if (moby == 0) {
            moby = CreateMoby(oclass);
            seq = moby->pclass->seq_count;
            moby->pclass->seq_count = seq + 1;
            moby->seq = seq;
            moby->next_seq = seq;
            moby->draw_dist = 511;
            moby->flags |= MOBY_NO_UPDATE | MOBY_NO_BOUNDS;
            moby->unk72 = 255;
            moby->collision = 0;
            if (g_hero.moby == 0) {
                moby->spawn_frame = 0x38383800000000;
            } else {
                moby->spawn_frame = g_hero.moby->spawn_frame;
            }
            if (moby->pclass->unk06) {
                moby->unk73 = 24;
            }
            render_sequence_t.mobys[i] = moby;
        }
        moby->pvars = (u8 *)places;
        moby->pclass->seqs[moby->seq] = (AnimSeq *)actor;
        for (k = 0; k < ((unsigned char *)actor)[16]; k++) {
            int *frames = (int *)((unsigned char *)actor + 28);

            frames[k] = (int)actor + frames[k];
        }
    }
}
