extern s32 D_J_0015F050 MACRO_ADDR;
extern s32 D_J_0015F054 MACRO_ADDR;
extern s32 D_J_0015F058 MACRO_ADDR;
extern s32 D_J_0015F05C MACRO_ADDR;
/* The JP version. The shared one, in src/game/ui/transition.c, says what it does. */
void update_gameplay_frame(void) {
    Vec4A first_position;
    Vec4A next_position;
    RenderSequenceActor *actor;
    Vec4A *animation_positions;
    s32 actor_index;
    f32 fade;

    noop_callback_i();
    fade = gFade_r - 0.0625f;
    render_sequence_r2.frame++;
    render_sequence_r2.time++;
    gFade_r = fade;
    if (fade < 0.0f) {
        gFade_r = 0.0f;
    }
    if (render_sequence_r2.time >= render_sequence_r2.end_time) {
        render_sequence_r2.time = 0;
        render_sequence_r2.sequence_frame = 0;
        parse_space_scene_chunk(0);
    } else if (render_sequence_r2.frame >= 96) {
        parse_space_scene_chunk(++render_sequence_r2.sequence_frame);
    }
    Transition_UpdateMovieCamera_r();
    for (actor_index = 0; actor_index < render_sequence_r2.count; actor_index++) {
        u8 frame_index;
        actor = render_sequence_r2.actors[actor_index];
        frame_index = render_sequence_r2.frame >> 1;
        actor->current_frame = render_sequence_r2.frame >> 1;
        actor->next_frame = frame_index + 1;
        update_moby_animation_state_r(actor);
        actor->frame_fraction = IntToFloat(render_sequence_r2.frame & 1) * 0.5f;
        animation_positions = ((RenderSequenceSidecar *)actor)->animation_positions;
        FastVecScale_r(&first_position, &animation_positions[actor->current_frame], 1.0f - actor->frame_fraction);
        FastVecScale_r(&next_position, &animation_positions[actor->next_frame], actor->frame_fraction);
        FastVecAdd_r(&actor->position, &first_position, &next_position);
        actor->cached_frame = 255;
        refresh_moby_spatial_bounds_r(actor);
        actor->update_enabled = 0;
        if (actor->class_id == 0) {
            noop_callback_e_r(actor);
        }
    }
    noop_callback_h();
    if (g_game_mode_r == 0) {
        D_J_0015F058++;
        if (scale_game_frame_count(30) < D_J_0015F058) {
            if (++D_J_0015F050 > 64) {
                D_J_0015F050 = 64;
            }
        }
        if (scale_game_frame_count(120) < D_J_0015F058) {
            D_J_0015F054 =
                (s32)(FastCos((D_J_0015F058 - scale_game_frame_count(120)) % 60 * 0.10471976f + -3.1415927f) * 32.0f) +
                0x60;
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
        if (pad0_pressed_r[0] & 0x860) {
            enter_main_menu();
        }
        sound_update();
    } else if (g_game_mode_r == 3) {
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
        update_menu_system();
        sound_update();
    } else if (g_game_mode_r == 4) {
        update_mode_freeze();
        sound_update();
    }
}
