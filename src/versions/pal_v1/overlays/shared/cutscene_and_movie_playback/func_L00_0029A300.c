/* The PAL v1.00 version. The shared one, in src/overlays/shared/cutscene_and_movie_playback.c, says what it does. */
void update_cutscene_playback(void) {
    CutsceneState *cs;
    Moby *actor;
    s32 done;
    s32 cut;
    s32 i;
    s32 frame;
    s32 chunk_frames;
    Vec4 *places;
    f32 fade;
    f32 from[4] __attribute__((aligned(16)));
    f32 to[4] __attribute__((aligned(16)));

    if (SCENE_RUNS(DEBUG_RUN_MOBYS)) {
        reset_frame_counters();
    }
    if (!(g_debug_menu_r.run_flags & DEBUG_RUN_STEPS) || (pad0_pressed & (PAD_CIRCLE | PAD_L3))) {
        apply_level_specific_cutscene_moby_effects();
    }
    if (SCENE_RUNS(DEBUG_RUN_MOBYS)) {
        update_visible_resident_objects();
        enqueue_voice_request();
    }
    Profile_Mark_v(level_profile_mark_after_mobys_r, 3);
    if (SCENE_RUNS(DEBUG_RUN_HERO)) {
        coordinate_hero_frame_update();
    }
    Profile_Mark_v(level_profile_mark_after_hero_r, 7);
    if (SCENE_RUNS(DEBUG_RUN_PARTS)) {
        UpdateParts();
    }
    Profile_Mark_v(level_profile_mark_after_parts_r, 5);
    cs = &cutscene_state_r;
    fade = gFadeLvl_r - 0.34f;
    cs->frame++;
    cs->camera_frame++;
    gFadeLvl_r = fade;
    if (gFadeLvl_r < 0.0f) {
        gFadeLvl_r = 0.0f;
    }
    if (cs->frame >= cs->sound_start) {
        continue_audio_stream_if_ready();
    }
    done = cs->frame >= cs->length;
    if (cs->frame >= scale_ticks(18) && gFadeLvl_r == 0.0f) {
        if ((challenge_mode || challenge_mode_count || decode_mode || g_current_level_index <= LEVEL_VELDIN1) &&
            (g_controller_state_r.pressed & PAD_START)) {
            done = 1;
        } else if ((SCENE_PAD_KEYS & SKIP_SCENE_KEYS) == SKIP_SCENE_KEYS) {
            done = 1;
        }
    }
    if (done) {
        finish_cutscene();
    } else {
        chunk_frames = pal_mode ? SCENE_CHUNK_FRAMES_50HZ : SCENE_CHUNK_FRAMES;
        if (cutscene_state_r.camera_frame >= chunk_frames) {
            update_audio_stream_until_idle(1);
            cutscene_state_r.chunk++;
            update_world_object_animation();
            start_cutscene_chunk_read(cutscene_state_r.chunk + 1);
        }
        cut = apply_cutscene_camera_key_s();
        for (i = 0; i < cutscene_state_r.moby_count; i++) {
            actor = cutscene_state_r.mobys[i];
            frame = cutscene_state_r.camera_frame >> 1;
            actor->frame = frame;
            actor->prev_frame = frame + 1;
            update_moby_animation_state(actor);
            actor->anim_time = IntToFloat(cutscene_state_r.camera_frame & 1) * 0.5f;
            if (cut && (cutscene_state_r.camera_frame & 1)) {
                actor->anim_time = 1.0f;
            }
            places = (Vec4 *)actor->pvars;
            FastVecScale(from, &places[actor->frame], 1.0f - actor->anim_time);
            FastVecScale(to, &places[actor->prev_frame], actor->anim_time);
            FastVecAdd(&actor->pos, from, to);
            actor->unk71 = 255;
            moby_build_matrix(actor);
            if (actor->shadow_range) {
                update_moby_shadow_range(actor);
            }
            if (actor->oclass == MOBY_CLASS_RATCHET) {
                HeroAttachManipulators(actor);
            }
            /* 10 and 1365 are Clank too (assumed) */
            if (actor->oclass == 10 || actor->oclass == MOBY_CLASS_GIANT_CLANK || actor->oclass == 1365) {
                update_moby_pulsing_glow_effects(actor);
            }
        }
    }
    Profile_Mark_v(level_profile_mark_after_camera_r, 8);
    sound_update();
    Profile_Mark_v(level_profile_mark_after_sound_r, 6);
    UpdateAllPointLights();
    update_resident_packed_direction();
    if (SCENE_RUNS(DEBUG_RUN_MOBYS)) {
        update_game_frame_and_idle_counters();
    }
}
