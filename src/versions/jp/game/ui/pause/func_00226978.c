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
        case 0:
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
        case 1:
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
                screen->data.scene.ratchet->state = 0;
            } else {
                screen->data.scene.ratchet->state = 4;
            }
            screen->data.scene.ratchet->command = 0;
            break;
        case 2:
            /* He says three things, each followed by its animation; then he waits and says the last again. */
            moby = screen->data.scene.ratchet;
            switch (moby->state) {
                case 0:
                case 2:
                case 4:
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
                case 1:
                case 3:
                case 5:
                    if (moby->command == 0 && moby->seq == moby->next_seq) {
                        continue_audio_stream_if_ready();
                        moby->command = 1;
                    }
                    if (moby->anim_flags & 2) {
                        if (moby->state == 1) {
                            moby->state = moby->state + 1;
                        } else {
                            moby->state = 6;
                        }
                        moby->command = 0;
                        MobyBlendAnimation(moby, 0, 0, scale_game_frame_count(24));
                        break;
                    }
                    break;
                case 6:
                    moby->command++;
                    if (moby->command > scale_game_frame_count(240)) {
                        moby->command = scale_game_frame_count(240);
                    }
                    if (moby->command < scale_game_frame_count(240)) {
                        return 0;
                    }
                    if (challenge_mode_count == 0) {
                        moby->state = 0;
                    } else {
                        moby->state = 4;
                    }
                    moby->command = 0;
                    break;
            }
            break;
    }
    return 0;
}
