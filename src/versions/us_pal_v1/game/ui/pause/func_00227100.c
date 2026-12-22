/* The US and PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
int update_preview_animation_and_attachments(Moby *ratchet, Moby *hand_item, Moby *helmet, Moby **attachment0,
                                             Moby **attachment1, Moby **attachment2) {
    int ended = 0;
    int next_may_start = 0;
    int result = 0;
    Moby *moby;

    if (preview_animation_request_count == 0) {
        return 0;
    }
    {
        if (ratchet->anim_flags & 2) {
            ended = 1;
            if (current_preview_animation_request[0].delay == 0 || --current_preview_animation_request[0].delay == 0) {
                next_may_start = 1;
            }
        }
        {
            /* The read has ended. */
            if (menu_system.pending_buffer != 0) {
                if (cd_read_state.read_state == 0) {
                    int index = menu_system.pending_buffer - 1;
                    int *slot = menu_system.stream_buffer + index;
                    int buffer = *slot;
                    fast_decompress(buffer + menu_system.read_offset, buffer);
                    menu_system.read_offset = 0;
                    clear_menu_stream_buffer_read_active(buffer);
                    menu_system.loaded_animation[index] = preview_animation_requests[0].animation;
                    preview_animation_requests[0].state = REQUEST_LOADED;
                    moby_class_resources[0]->seqs[preview_animation_requests[0].animation] = (struct AnimSeq *)*slot;
                    relocate_asset_entry_pointers(moby_class_resources[0], preview_animation_requests[0].animation);
                    menu_system.pending_buffer = 0;
                }
            }
        }
        /* Starts the read of the first of the queue, if it is not there yet. */
        if (menu_system.pending_buffer == 0 && cd_read_state.read_state == 0 && preview_animation_request_count > 0 &&
            preview_animation_requests[0].state == REQUEST_WAITS) {
            int index = menu_system.read_buffer_index;
            u8 *loaded = menu_system.loaded_animation;
            u32 animation = preview_animation_requests[0].animation;
            if (loaded[index] == animation || loaded[index == 0] == animation) {
                preview_animation_requests[0].state = REQUEST_LOADED;
            } else if (animation < menu_system.streamed_animation_base) {
                preview_animation_requests[0].state = REQUEST_ALWAYS_THERE;
            } else {
                int stream = animation - menu_system.streamed_animation_base;
                int buffer = menu_system.stream_buffer[index];
                int size = disc_table.animation_streams[stream].size << 11;
                int address = buffer + get_menu_stream_buffer_size(buffer) - size;
                menu_system.read_offset = address - buffer;
                if (start_audio_stream_read(address, disc_table.animation_streams[stream].sector,
                                            disc_table.animation_streams[stream].size) == 0) {
                    raise_kernel_trap();
                }
                mark_menu_stream_buffer_read_active(buffer);
                menu_system.pending_buffer = menu_system.read_buffer_index + 1;
                loaded[menu_system.read_buffer_index] = 255;
                preview_animation_requests[0].state = REQUEST_READS;
            }
        }
        if (preview_animation_request_count > 0 && (u32)(preview_animation_requests[0].state - REQUEST_LOADED) < 2) {
            /* Drops the animation of an item that is not in use any more. */
            int item = preview_animation_requests[0].item;
            if (item != 0 && menu_system.equipped[ITEM_IN_HAND] != item && menu_system.equipped[ITEM_ON_HEAD] != item &&
                menu_system.equipped[ITEM_ON_FEET] != item) {
                result = 0;
                advance_preview_animation_queue();
            } else if (preview_animation_requests[0].start == START_NOW) {
                result = 1;
            } else if (preview_animation_requests[0].start == START_AFTER_LAST && ended != 0) {
                result = 1;
            } else if (preview_animation_requests[0].start == START_AFTER_DELAY && next_may_start != 0) {
                result = 1;
            } else if (preview_animation_requests[0].start == START_NEVER) {
                result = 0;
                advance_preview_animation_queue();
            }
        }
        if (result != 0) {
            current_preview_animation_request[0] = preview_animation_requests[0];
            advance_preview_animation_queue();
            clear_preview_resource_bindings();
            load_preview_resource_bindings(current_preview_animation_request[0].first_binding,
                                           current_preview_animation_request[0].binding_count);
            blend_moby_animation_ex(ratchet, current_preview_animation_request[0].animation, 0, 10, 5);
            if (current_preview_animation_request[0].animation == menu_system.loaded_animation[0]) {
                menu_system.read_buffer_index = 1;
            } else if (current_preview_animation_request[0].animation == menu_system.loaded_animation[1]) {
                menu_system.read_buffer_index = 0;
            }
            if (item_info_table[current_preview_animation_request[0].item].slot == ITEM_ON_HEAD) {
                if (helmet != 0) {
                    blend_moby_animation_ex(helmet, current_preview_animation_request[0].item_animation, 0, 10, 5);
                }
                if (hand_item != 0) {
                    MobySetAnimation(hand_item, 1, 0);
                }
            } else if (hand_item != 0) {
                blend_moby_animation_ex(hand_item, current_preview_animation_request[0].item_animation, 0, 10, 5);
            }
            *attachment0 = (Moby *)delete_moby((int)*attachment0);
            *attachment1 = (Moby *)delete_moby((int)*attachment1);
            *attachment2 = (Moby *)delete_moby((int)*attachment2);
            if (current_preview_animation_request[0].attachment0_class != -1) {
                if ((*attachment0 = create_menu_preview_moby(current_preview_animation_request[0].attachment0_class)) !=
                    0) {
                    MobySetAnimation(*attachment0, current_preview_animation_request[0].attachment0_animation, 0);
                    MobyBlendAnimation(*attachment0, current_preview_animation_request[0].attachment0_animation, 0, 10);
                    (*attachment0)->flags = 0;
                    moby = *attachment0;
                    qcopy(&moby->pos, &ratchet->pos);
                    qcopy(&moby->rot, &ratchet->rot);
                    if (moby->oclass == MOBY_CLASS_MINE_74) {
                        moby->scale = moby->scale * 3.0f;
                    }
                    refresh_moby_spatial_bounds(*attachment0);
                    (*attachment0)->update = (void (*)(Moby *))attachment_update_callback;
                }
            }
            if (current_preview_animation_request[0].attachment1_class != -1) {
                if ((*attachment1 = create_menu_preview_moby(current_preview_animation_request[0].attachment1_class)) !=
                    0) {
                    MobySetAnimation(*attachment1, current_preview_animation_request[0].attachment1_animation, 0);
                    MobyBlendAnimation(*attachment1, current_preview_animation_request[0].attachment1_animation, 0, 10);
                    (*attachment1)->flags = 0;
                    moby = *attachment1;
                    qcopy(&moby->pos, &ratchet->pos);
                    qcopy(&moby->rot, &ratchet->rot);
                    if (moby->oclass == MOBY_CLASS_MINE_74) {
                        moby->scale = moby->scale * 3.0f;
                    }
                    refresh_moby_spatial_bounds(*attachment1);
                    (*attachment1)->update = (void (*)(Moby *))attachment_update_callback;
                }
            }
            if (current_preview_animation_request[0].attachment2_class != -1) {
                if ((*attachment2 = create_menu_preview_moby(current_preview_animation_request[0].attachment2_class)) !=
                    0) {
                    MobySetAnimation(*attachment2, current_preview_animation_request[0].attachment2_animation, 0);
                    MobyBlendAnimation(*attachment2, current_preview_animation_request[0].attachment2_animation, 0, 10);
                    (*attachment2)->flags = 0;
                    moby = *attachment2;
                    qcopy(&moby->pos, &ratchet->pos);
                    qcopy(&moby->rot, &ratchet->rot);
                    if (moby->oclass == MOBY_CLASS_MINE_74) {
                        moby->scale = moby->scale * 3.0f;
                    }
                    refresh_moby_spatial_bounds(*attachment2);
                    (*attachment2)->update = (void (*)(Moby *))attachment_update_callback;
                }
            }
        }
    }
    return 0;
}
