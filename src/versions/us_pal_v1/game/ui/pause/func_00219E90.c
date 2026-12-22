/* The PAL v1.00 version. The shared one, in src/game/ui/pause.c, says what it does. */
void initialize_title_menu(void) {
    int i;
    int buffer, background, help_text, packed_picture;

    menu_system.state = MENU_MAIN;
    menu_system.current = &pause_menu_start_page;
    menu_system.next = &pause_menu_start_page;
    menu_system.close_locked = 0;
    /* The panels have one light of their own; its colour is the vector before its direction. */
    FastVecScale((s32)menu_light_direction, (s32)&menu_light_direction_init, 1.0f);
    qcopy(menu_light_direction - 16, &menu_light_color_init);
    qzero(menu_light_direction + 32);
    qzero(menu_second_light_direction);
    VU1_syncChain(1);
    sce_gs_sync_v(0);
    game_frame_counter++;
    buffer = level_resource_buffers.draw_lists[0] + MENU_DRAW_LIST_SIZE;
    background = level_resource_buffers.draw_lists[1] + MENU_DRAW_LIST_SIZE;
    help_text = buffer + 0x3C000;
    packed_picture = background + 0xE0000;
    menu_system.free_memory = help_text + 0xC1000;
    menu_system.free_memory_2 = packed_picture + STREAMED_PICTURE_SIZE;
    current_vu_chain = MENU_DRAW_LIST_SIZE;
    menu_system.memory = buffer;
    menu_system.background = background;
    menu_system.help_text_buffer = help_text;
    menu_system.picture_buffer = packed_picture;
    initialize_menu_stream_buffers(1);
    VU1_initChain();
    menu_system.saved_texture_start = g_gs_texture_allocation_start;
    if (menu_system.current != 0) {
        for (i = 0; i < MENU_PANELS; i++) {
            Moby *panel = create_menu_preview_moby(MOBY_CLASS_MENU_PANEL);
            panel_slots[i] = panel;
            if (panel != 0) {
                int anim;
                panel->flags &= ~MOBY_NO_UPDATE;
                panel_slots[i]->update = (void *)settle_attachment_weight_and_update;
                panel_slots[i]->pos.x = gCamera.pos.f[0];
                panel_slots[i]->pos.y = gCamera.pos.f[1];
                panel_slots[i]->pos.z = gCamera.pos.f[2];
                panel_slots[i]->rot.x = 0;
                panel_slots[i]->rot.y = 0;
                panel_slots[i]->rot.z = 0;
                anim = menu_system.current->moby_anims[i];
                MobySetAnimation(panel_slots[i], anim, panel_slots[i]->pclass->seqs[anim]->nframes - 1);
            }
        }
    }
}
