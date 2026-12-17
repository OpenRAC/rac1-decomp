/* The JP version. The shared one, in src/overlays/shared/vendor_menu.c, says what it does. */
void update_vendor_purchase(void) {
    float v[4];
    int n;
    int room;
    int price;
    int cost;
    if (vendor_menu.buy_step == VENDOR_BUY_NONE)
        return;
    if (vendor_menu.buy_step == VENDOR_BUY_START) {
        int pr1;
        vendor_buy_quantity = 1;
        vendor_purchase_confirmed = 0;
        InitMobyInstance(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL], MOBY_CLASS_VENDOR_BUY_PANEL);
        vendor_menu.models[VENDOR_MODEL_BUY_PANEL].draw_dist = 64;
        *(u128 *)v = 0;
        FastVecAdd(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL].pos, v, &vendor_menu.moby->pos);
        qcopy_nc(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL].rot, &vendor_menu.moby->rot);
        MobySetAnimation(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL], 0, 0);
        if (vendor_menu.models[VENDOR_MODEL_BUY_PANEL].pclass->seqs[0]->nframes < 2) {
            vendor_menu.models[VENDOR_MODEL_BUY_PANEL].anim_speed = 0;
            vendor_menu.models[VENDOR_MODEL_BUY_PANEL].prev_frame = 0;
            update_moby_animation_state(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL]);
        }
        moby_build_matrix(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL]);
        pack_render_command_fields(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL], 0x101010, 14, 14, 0);
        vendor_quantity_adjustable = 0;
        if (vendor_menu.rows[vendor_menu.selected].is_ammo == 1 &&
            weapon_ammo_counts[vendor_menu.rows[vendor_menu.selected].item] >=
                item_price_table[vendor_menu.rows[vendor_menu.selected].item].max_ammo) {
            Moby_PlaySound(2, 0, vendor_menu.moby);
        } else if (vendor_menu.rows[vendor_menu.selected].is_ammo == 1) {
            pr1 = vendor_menu.is_portable ? item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price_alt
                                          : item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price;
            if (gBolts < pr1) {
                Moby_PlaySound(2, 0, vendor_menu.moby);
            } else {
                vendor_quantity_adjustable = 1;
            }
        } else {
            pr1 = gHavePersuader[0] ? item_price_table[vendor_menu.rows[vendor_menu.selected].item].discount_price
                                    : item_price_table[vendor_menu.rows[vendor_menu.selected].item].price;
            if (gBolts < pr1) {
                Moby_PlaySound(2, 0, vendor_menu.moby);
            }
        }
        vendor_menu.buy_step = VENDOR_BUY_ASK;
    } else if (vendor_menu.buy_step == VENDOR_BUY_ASK) {
        int n2;
        if (vendor_quantity_adjustable == 1) {
            if (g_controller_state.held_unmasked & PAD_LEFT)
                vendor_quantity_decrease_hold_frames++;
            else
                vendor_quantity_decrease_hold_frames = 0;
            if (g_controller_state.held_unmasked & PAD_RIGHT)
                vendor_quantity_increase_hold_frames++;
            else
                vendor_quantity_increase_hold_frames = 0;
            if ((g_controller_state.pressed_unmasked & PAD_LEFT) ||
                (vendor_quantity_decrease_hold_frames >= 16 && !(vendor_quantity_decrease_hold_frames & 7)) ||
                vendor_quantity_decrease_hold_frames >= 48) {
                if (vendor_buy_quantity >= 2) {
                    vendor_buy_quantity--;
                    if (!(vendor_quantity_decrease_hold_frames & 3) || vendor_quantity_decrease_hold_frames < 16) {
                        Moby_PlaySound(1, 0, vendor_menu.moby);
                    }
                }
            }
            if ((g_controller_state.pressed_unmasked & PAD_RIGHT) ||
                (vendor_quantity_increase_hold_frames >= 16 && !(vendor_quantity_increase_hold_frames & 7)) ||
                vendor_quantity_increase_hold_frames >= 48) {
                if ((vendor_menu.is_portable
                         ? item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price_alt
                         : item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price) > 0) {
                    n2 = vendor_menu.is_portable
                             ? gBolts / item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price_alt
                             : gBolts / item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price;
                    room = item_price_table[vendor_menu.rows[vendor_menu.selected].item].max_ammo -
                           weapon_ammo_counts[vendor_menu.rows[vendor_menu.selected].item];
                    if (room < n2)
                        n2 = room;
                    if (vendor_buy_quantity < n2) {
                        vendor_buy_quantity++;
                        if (!(vendor_quantity_increase_hold_frames & 3) || vendor_quantity_increase_hold_frames < 16) {
                            Moby_PlaySound(1, 0, vendor_menu.moby);
                        }
                    }
                }
            }
        }
        if (g_controller_state.pressed_unmasked & PAD_TRIANGLE) {
            Moby *models;
            vendor_menu.buy_step = VENDOR_BUY_ANSWERED;
            models = vendor_menu.models;
            vendor_purchase_confirmed = 0;
            MobyBlendAnimation(&models[VENDOR_MODEL_BUY_PANEL], 0,
                               models[VENDOR_MODEL_BUY_PANEL].pclass->seqs[0]->nframes - 1, 1);
            moby_build_matrix(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL]);
        } else if (g_controller_state.pressed_unmasked & 0x60) {
            Moby *models;
            vendor_menu.buy_step = VENDOR_BUY_ANSWERED;
            models = vendor_menu.models;
            vendor_purchase_confirmed = 1;
            MobyBlendAnimation(&models[VENDOR_MODEL_BUY_PANEL], 0,
                               models[VENDOR_MODEL_BUY_PANEL].pclass->seqs[0]->nframes - 1, 8);
            moby_build_matrix(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL]);
        } else {
            MobyAnimAdvance(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL]);
            if (vendor_menu.models[VENDOR_MODEL_BUY_PANEL].prev_seq == 0 &&
                (vendor_menu.models[VENDOR_MODEL_BUY_PANEL].anim_flags & 2)) {
                MobyBlendAnimation(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL], 1, 0, 1);
            }
            moby_build_matrix(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL]);
        }
    } else if (vendor_menu.buy_step == VENDOR_BUY_ANSWERED) {
        MobyAnimAdvance(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL]);
        if (vendor_menu.models[VENDOR_MODEL_BUY_PANEL].prev_seq == 0 &&
            (vendor_menu.models[VENDOR_MODEL_BUY_PANEL].anim_flags & 2)) {
            vendor_menu.models[VENDOR_MODEL_BUY_PANEL].anim_speed = -1.0f;
            vendor_menu.buy_step = VENDOR_BUY_FINISH;
        }
        moby_build_matrix(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL]);
    } else if (vendor_menu.buy_step == VENDOR_BUY_FINISH) {
        MobyAnimAdvance(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL]);
        if (vendor_menu.models[VENDOR_MODEL_BUY_PANEL].anim_flags & 2) {
            if (vendor_purchase_confirmed == 1) {
                if (vendor_menu.rows[vendor_menu.selected].is_ammo == 1) {
                    cost = vendor_menu.is_portable
                               ? item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price_alt *
                                     vendor_buy_quantity
                               : item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price *
                                     vendor_buy_quantity;
                } else {
                    cost = gHavePersuader[0]
                               ? item_price_table[vendor_menu.rows[vendor_menu.selected].item].discount_price
                               : item_price_table[vendor_menu.rows[vendor_menu.selected].item].price;
                }
                if (gBolts < cost && weapon_ammo_counts[vendor_menu.rows[vendor_menu.selected].item] >=
                                         item_price_table[vendor_menu.rows[vendor_menu.selected].item].max_ammo) {
                    Moby_PlaySound(0, 0, vendor_menu.moby);
                } else if (vendor_menu.rows[vendor_menu.selected].is_ammo == 1) {
                    if (weapon_ammo_counts[vendor_menu.rows[vendor_menu.selected].item] <
                        item_price_table[vendor_menu.rows[vendor_menu.selected].item].max_ammo) {
                        price = (vendor_menu.is_portable
                                     ? item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price_alt
                                     : item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price) *
                                vendor_buy_quantity;
                        if (gBolts >= price) {
                            if (weapon_ammo_counts[vendor_menu.rows[vendor_menu.selected].item] >
                                item_price_table[vendor_menu.rows[vendor_menu.selected].item].max_ammo) {
                                weapon_ammo_counts[vendor_menu.rows[vendor_menu.selected].item] =
                                    item_price_table[vendor_menu.rows[vendor_menu.selected].item].max_ammo;
                            }
                            n = vendor_buy_quantity;
                            n -= add_ammo(vendor_menu.rows[vendor_menu.selected].item, n);
                            price = (vendor_menu.is_portable
                                         ? item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price_alt
                                         : item_price_table[vendor_menu.rows[vendor_menu.selected].item].ammo_price) *
                                    n;
                            ((int *)VIA_BASE(weapon_ammo_bought_totals))[vendor_menu.rows[vendor_menu.selected].item] +=
                                n;
                            handle_vendor_auxiliary_moby_event(VENDOR_EVENT_BOUGHT_AMMO);
                            gBolts = gBolts - price;
                            build_vendor_menu_rows(vendor_menu.is_portable != 0);
                            set_scrolling_status_message(msg_string(TEXT_THANK_YOU));
                            Moby_PlaySound(7, 0, vendor_menu.moby);
                        } else {
                            set_scrolling_status_message(msg_string(TEXT_CANT_AFFORD_THAT));
                            Moby_PlaySound(0, 0, vendor_menu.moby);
                        }
                    } else {
                        Moby_PlaySound(0, 0, vendor_menu.moby);
                    }
                } else {
                    price = gHavePersuader[0]
                                ? item_price_table[vendor_menu.rows[vendor_menu.selected].item].discount_price
                                : item_price_table[vendor_menu.rows[vendor_menu.selected].item].price;
                    if (gBolts >= price) {
                        handle_vendor_auxiliary_moby_event(VENDOR_EVENT_BOUGHT_ITEM);
                        grant_inventory_item(vendor_menu.rows[vendor_menu.selected].item, 1);
                        vendor_menu.bought_item = vendor_menu.rows[vendor_menu.selected].item;
                        if (vendor_menu.rows[vendor_menu.selected].item == ITEM_DRONE_DEVICE) {
                            ((Hero *)VIA_BASE(g_hero))->refill_drones = 1;
                        }
                        gBolts = gBolts - price;
                        build_vendor_menu_rows(vendor_menu.is_portable != 0);
                        if (vendor_menu.ammo_hud != -1)
                            set_hud_element_flags(vendor_menu.ammo_hud, 0);
                        vendor_menu.ammo_hud = -1;
                        if (vendor_menu.rows[vendor_menu.selected].is_ammo == 1) {
                            vendor_menu.ammo_hud = show_hud_element(
                                HUD_SLOT_AMMO | HUD_KEEP_VISIBLE | HUD_SWAP_AT_ONCE,
                                vendor_menu.rows[vendor_menu.selected].item + HUD_ICON_WEAPON_FIRST,
                                initialize_numeric_hud_timer_and_base_dimensions, Hud_UpdateCounter,
                                draw_weapon_ammo_hud_panel,
                                &weapon_ammo_counts[vendor_menu.rows[vendor_menu.selected].item],
                                item_price_table[vendor_menu.rows[vendor_menu.selected].item].max_ammo);
                        } else {
                            if (vendor_menu.row_count - 1 < vendor_menu.selected) {
                                vendor_menu.selected = vendor_menu.row_count - 1;
                            }
                            initialize_vendor_selected_item_mobys();
                        }
                        set_scrolling_status_message(msg_string(TEXT_THANK_YOU));
                        Moby_PlaySound(7, 0, vendor_menu.moby);
                    } else {
                        set_scrolling_status_message(msg_string(TEXT_CANT_AFFORD_THAT));
                        Moby_PlaySound(0, 0, vendor_menu.moby);
                    }
                }
            } else {
                Moby_PlaySound(0, 0, vendor_menu.moby);
            }
            vendor_menu.buy_step = VENDOR_BUY_NONE;
        }
        moby_build_matrix(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL]);
    }
}
