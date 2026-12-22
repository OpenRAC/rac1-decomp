extern s32 D_J_0015F050 MACRO_ADDR;
extern s32 D_J_0015F054 MACRO_ADDR;
extern s32 D_J_0015F058 MACRO_ADDR;
extern s32 D_J_0015F05C MACRO_ADDR;
/* The JP version. The shared one, in src/game/ui/transition.c, says what it does. */
void update_gameplay_frame(void) {
    Vec4 first_position;
    Vec4 next_position;
    Moby *actor;
    Vec4 *positions;
    s32 actor_index;
    f32 fade;

    noop_callback_i();
    fade = gFade - 0.0625f;
    render_sequence.camera_frame++;
    render_sequence.frame++;
    gFade = fade;
    if (fade < 0.0f) {
        gFade = 0.0f;
    }
    if (render_sequence.frame >= render_sequence.length) {
        render_sequence.frame = 0;
        render_sequence.chunk = 0;
        parse_space_scene_chunk(0);
    } else if (render_sequence.camera_frame >= SCENE_CHUNK_FRAMES) {
        parse_space_scene_chunk(++render_sequence.chunk);
    }
    Transition_UpdateMovieCamera();
    /* The actors have a frame for every two frames of the game; in between it takes the middle. */
    for (actor_index = 0; actor_index < render_sequence.moby_count; actor_index++) {
        u8 frame;
        actor = render_sequence.mobys[actor_index];
        frame = render_sequence.camera_frame >> 1;
        actor->frame = render_sequence.camera_frame >> 1;
        actor->next_frame = frame + 1;
        update_moby_animation_state(actor);
        actor->anim_time = IntToFloat(render_sequence.camera_frame & 1) * 0.5f;
        positions = (Vec4 *)actor->pvars;
        FastVecScale(&first_position, &positions[actor->frame], 1.0f - actor->anim_time);
        FastVecScale(&next_position, &positions[actor->next_frame], actor->anim_time);
        FastVecAdd(&actor->pos, &first_position, &next_position);
        actor->bounds_frame = 255;
        refresh_moby_spatial_bounds(actor);
        actor->shadow_range = 0;
        if (actor->oclass == MOBY_CLASS_RATCHET) {
            noop_callback_e(actor);
        }
    }
    noop_callback_h();
    if (g_game_mode == GAME_MODE_PLAY) {
        D_J_0015F058++;
        if (scale_game_frame_count(30) < D_J_0015F058) {
            if (++D_J_0015F050 > 64) {
                D_J_0015F050 = 64;
            }
        }
        if (scale_game_frame_count(120) < D_J_0015F058) {
            D_J_0015F054 =
                (s32)(FastCos((D_J_0015F058 - scale_game_frame_count(120)) % 60 * DEG(6) + -DEG(180)) * 32.0f) + 96;
        }
        if (scale_game_frame_count(180) < D_J_0015F058) {
            if ((D_J_0015F05C -= 4) < 4) {
                D_J_0015F05C = 4;
            }
        } else if (scale_game_frame_count(30) < D_J_0015F058) {
            if ((D_J_0015F050 += 2) > 128) {
                D_J_0015F050 = 128;
            }
        }
        if (g_controller_state.pressed & (PAD_START | PAD_CROSS | PAD_CIRCLE)) {
            open_title_menu();
        }
        sound_update();
    } else if (g_game_mode == GAME_MODE_MENU) {
        D_J_0015F058 = scale_game_frame_count(60);
        if ((D_J_0015F050 -= 16) < 0) {
            D_J_0015F050 = 0;
        }
        if ((D_J_0015F054 -= 16) < 0) {
            D_J_0015F054 = 0;
        }
        if ((D_J_0015F05C -= 16) < 0) {
            D_J_0015F05C = 0;
        }
        update_title_menu();
        sound_update();
    } else if (g_game_mode == GAME_MODE_MESSAGE) {
        update_mode_freeze();
        sound_update();
    }
}
