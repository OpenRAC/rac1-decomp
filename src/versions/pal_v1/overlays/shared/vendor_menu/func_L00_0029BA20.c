extern int vendor_quantity_increase_hold_frames MACRO_ADDR;
extern float D_E1_L00_00161E24 MACRO_ADDR;
/* The PAL v1.00 version. The shared one, in src/overlays/shared/vendor_menu.c, says what it does. */
void open_vendor_menu(Moby *moby) {
    s32 i;
    Vec4 *v;
    s32 half;
    s32 sel;
    s32 k;
    HeroManipulator *door;

    FastMemSet(&vendor_menu, 0, sizeof(VendorState));
    FastMemSet(vendor_extra, 0, 64);
    if (moby == 0) {
        moby = CreateMoby(MOBY_CLASS_VENDOR);
        moby->draw_dist = 64;
        moby->pos.x = gCameraLvl.pos.f[0] + *(f32 *)&vendor_camera_eye_local_offset;
        /* KEPT: pos.y; written by its name, the next line loads its offset too early. */
        (&moby->pos.x)[1] = gCameraLvl.pos.f[1];
        moby->pos.z = gCameraLvl.pos.f[2] - vendor_camera_eye_local_offset_z;
        clear_u64_value(&moby->rot);
        moby->rot.z = DEG(180);
        moby_build_matrix(moby);
        moby->state = 3;
        vendor_menu.is_portable = 1;
    }
    if ((vendor_menu.voice_language = g_game_language - 1) < 0) {
        vendor_menu.voice_language = 0;
    }
    vendor_menu.status_scroll = 0;
    vendor_menu.bought_item = vendor_menu.bolts_hud = vendor_menu.ammo_hud = -1;
    vendor_menu.selected = 0;
    l00_vendor_close_pending = 0;
    l00_vendor_opening_countdown_active = 0;
    vendor_quantity_increase_hold_frames = 0;
    vendor_menu.buy_step = VENDOR_BUY_NONE;
    vendor_buy_quantity = 0;
    D_E1_L00_00161E24 = 0;
    snd_PauseAllSoundsInGroup(29);
    music_Pause(0);
    snd_FlushSoundCommands();
    build_vendor_menu_rows(vendor_menu.is_portable != 0);
    half = vendor_menu.row_count;
    sel = half / 2;
    if (half < 3)
        sel = 1;
    vendor_menu.selected = half / 2;
    vendor_menu.row_scroll = (sel - half / 2) * 40;
    reset_hud_and_suspend_weapon_updates();
    vendor_menu.bolts_hud = show_hud_element(
        HUD_SLOT_BOLTS | HUD_KEEP_VISIBLE, HUD_ICON_BOLTS, initialize_bolt_counter_hud,
        update_bolt_counter_hud_animation_and_visibility, draw_bolt_counter_hud_panel, &gBolts, 9999999);
    if (vendor_menu.rows[vendor_menu.selected].is_ammo == 1) {
        s32 item = vendor_menu.rows[vendor_menu.selected].item;

        vendor_menu.ammo_hud =
            show_hud_element(HUD_SLOT_AMMO | HUD_KEEP_VISIBLE | HUD_SWAP_AT_ONCE, item + HUD_ICON_WEAPON_FIRST,
                             initialize_numeric_hud_timer_and_base_dimensions, Hud_UpdateCounter,
                             draw_weapon_ammo_hud_panel, &weapon_ammo_counts[item], item_price_table[item].max_ammo);
    }
    skip_frame = 1;
    vendor_menu.step = VENDOR_OPENING;
    vendor_menu.screen_copy = lvl_resource_buffers.memory + VENDOR_DRAW_LIST_SIZE;
    vendor_menu.memory = lvl_resource_buffers.file + VENDOR_DRAW_LIST_SIZE;
    vendor_menu.draw_ready = 0;
    vendor_menu.moby = moby;
    Moby_PlaySound(3, 0, moby);
    if (vendor_menu.is_portable == 0) {
        FadeToBlack(4);
    }
    clear_active_help_record();
    gFadeLvl = 1.0f;
    *(s32 *)((char *)&skip_frame - 0x14) = 5;
    level_white_fade_level = 0;
    HeroEnterMoveState(HERO_STATE_CUTSCENE, 1);
    {
        Hero *hero = &g_hero;
        hero->item_use_locked = 1;
        hero->hide_hero = 1;
    }
    set_hero_item_moby_flag_bit0();
    if (vendor_menu.is_portable != 0) {
        MobySetAnimation(moby, 3, 0);
    } else {
        MobySetAnimation(moby, 2, 0);
    }
    moby->anim_speed = frame_scale * 0.5f;
    if (vendor_menu.is_portable == 0) {
        transform_vector_by_basis(&vendor_menu.camera_pos, &vendor_camera_eye_local_offset,
                                  &vendor_menu.moby->rot_row0);
        FastVecAdd(&vendor_menu.camera_pos, &vendor_menu.camera_pos, &vendor_menu.moby->pos);
        vendor_menu.camera_rot.f[2] = FastAddRots(vendor_menu.moby->rot.z, DEG(180));
        jet_mount(&vendor_menu.camera_pos, &vendor_menu.camera_rot, 1, 0, 0);
        set_camera_position(&vendor_menu.camera_pos);
        set_camera_rotation(&vendor_menu.camera_rot);
    }
    v = &level_moby_lights_14_direction;
    transform_vector_by_basis(v, &vendor_light_local_direction, &vendor_menu.moby->rot_row0);
    qcopy(v - 1, &vendor_light_color);
    v += 2;
    qzero(v);
    qzero(&level_moby_lights_14_field_20);
    for (i = 0; i < 4; i++) {
        door = &vendor_slot_manipulators[i];
        if (door->attached == 0) {
            AttachManipulator(vendor_menu.moby, i + 0x14, door);
        }
    }
    if (vendor_menu.row_count < 8) {
        k = 7 - vendor_menu.row_count;
        vendor_slot_manipulators[0].translation.f[1] = k * 1665;
        vendor_slot_manipulators[1].translation.f[1] = k * -1665;
        vendor_slot_manipulators[2].translation.f[1] = k * 1665;
        vendor_slot_manipulators[3].translation.f[1] = k * -1665;
    } else {
        vendor_slot_manipulators[0].translation.f[1] = 0;
        vendor_slot_manipulators[1].translation.f[1] = 0;
        vendor_slot_manipulators[2].translation.f[1] = 0;
        vendor_slot_manipulators[3].translation.f[1] = 0;
    }
    vendor_auxiliary_moby_active = 0;
    vendor_auxiliary_moby_load_pending = 0;
}
