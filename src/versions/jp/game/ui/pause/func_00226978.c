/* The JP version. The shared one, in src/game/ui/pause.c, says what it does. */
s32 update_streamed_moby_animation(MenuScreen *screen) {
    Moby *moby;
    AnimationTableHeader *header;
    MobyClass **moby_class;
    MobyClass **classes;
    s32 table_index;
    s32 k;
    u8 *animation_table;
    s32 animation_index;
    u16 class_slot;

    switch (screen->data.scene.step) {
        case HELPER_START:
            if (cd_read_active[0] != 0) {
                break;
            }
            table_index = STREAMED_ANIMATION_SIZE - (disc_table.animation_table.size << 11);
            if (start_audio_stream_read((int)((u8 *)screen->data.scene.buffer + table_index),
                                        disc_table.animation_table.sector, disc_table.animation_table.size) != 0) {
                screen->data.scene.read_offset = table_index;
                screen->data.scene.step = HELPER_READS;
                animation_asset_read_active[0] = 1;
                mark_menu_stream_buffer_read_active((s32)(u8 *)screen->data.scene.buffer);
                return 0;
            }
            screen->data.scene.step = HELPER_FAILED;
            break;
        case HELPER_READS:
            /* Decompress the completed read and relocate three animation tables. */
            if (cd_read_active[0] != 0) {
                break;
            }
            animation_asset_read_active[0] = 0;
            fast_decompress((int)((u8 *)screen->data.scene.buffer + screen->data.scene.read_offset),
                            (int)(u8 *)screen->data.scene.buffer);
            class_slot = resident_class_slot_by_id[MOBY_CLASS_MENU_PREVIEW];
            classes = moby_class_resources;
            header = (AnimationTableHeader *)(u8 *)screen->data.scene.buffer;
            moby_class = &classes[class_slot];
            for (k = 0; k < 3; k++) {
                animation_table =
                    (u8 *)screen->data.scene.buffer + ((AnimationTableHeader *)((u8 *)header + (k << 3)))->offset;
                (*moby_class)->seqs[k + 1] = (struct AnimSeq *)animation_table;
                relocate_asset_entry_pointers((char *)*moby_class, k + 1);
            }
            screen->data.scene.step = HELPER_TALKS;
            if (challenge_mode_count == 0) {
                screen->data.scene.ratchet->state = HELPER_SAYS_1;
            } else {
                screen->data.scene.ratchet->state = HELPER_SAYS_3;
            }
            screen->data.scene.ratchet->command = 0;
            break;
        case HELPER_TALKS:
            moby = screen->data.scene.ratchet;
            switch (moby->state) {
                case HELPER_SAYS_1:
                case HELPER_SAYS_2:
                case HELPER_SAYS_3:
                    animation_index = moby->state >> 1;
                    if (moby->command == 0) {
                        queued_dialogue_id[0] = animation_index * 6 + 60005;
                    }
                    moby->command++;
                    if (moby->command > scale_game_frame_count(120)) {
                        moby->command = scale_game_frame_count(120);
                    }
                    if (moby->command < scale_game_frame_count(120)) {
                        return 0;
                    }
                    if (dialogue_playback_phase[0] != 3) {
                        return 0;
                    }
                    moby->command = 0;
                    moby->state++;
                    MobyBlendAnimation(moby, animation_index + 1, 0, scale_game_frame_count(24));
                    break;
                case HELPER_MOVES_1:
                case HELPER_MOVES_2:
                case HELPER_MOVES_3:
                    if (moby->command == 0 && moby->seq == moby->next_seq) {
                        continue_audio_stream_if_ready();
                        moby->command = 1;
                    }
                    if (moby->anim_flags & 2) {
                        if (moby->state == HELPER_MOVES_1) {
                            moby->state = moby->state + 1;
                        } else {
                            moby->state = HELPER_WAITS;
                        }
                        moby->command = 0;
                        MobyBlendAnimation(moby, 0, 0, scale_game_frame_count(24));
                        break;
                    }
                    break;
                case HELPER_WAITS:
                    moby->command++;
                    if (moby->command > scale_game_frame_count(240)) {
                        moby->command = scale_game_frame_count(240);
                    }
                    if (moby->command < scale_game_frame_count(240)) {
                        return 0;
                    }
                    if (challenge_mode_count == 0) {
                        moby->state = HELPER_SAYS_1;
                    } else {
                        moby->state = HELPER_SAYS_3;
                    }
                    moby->command = 0;
                    break;
            }
            break;
    }
    return 0;
}
