/* The PAL v1.00 version. The shared one, in src/overlays/l04_eudora/snow_plow_and_woodcut_bot.c, says what it does. */
void suck_cannon_update(Moby *moby) {
    PortalVars_002E2DF0 *vars = (PortalVars_002E2DF0 *)moby->pvars;
    Exit_002E2DF0 *exit;

    moby->rot.z = FastAddRots(moby->rot.z, g_frame_time_r * DEG(90));
    if (eudora_game_mode_r == 2)
        moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
    else if (moby->flags & MOBY_HIDDEN)
        moby->flags &= ~0x41;
    switch (moby->state) {
        case 0:
            initialize_moby_particle_effect(moby);
            if (*(discount_purchase_pricing_r + 14)) {
                DeleteMoby(moby);
                break;
            }
            moby->state = 1;
            moby->pos.z += 1.0f;
            break;
        case 1:
            update_suck_cannon_particles(moby);
            if (vec_distance_xy(&moby->pos, hero_pos) < 3.0f) {
                moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                start_scene(2);
                moby->state = 2;
            }
            break;
        case 2:
            if (eudora_game_mode_r == 2)
                break;
            if (!*(gHaveHeliPack + 7))
                queue_dialogue_message(TEXT_FOUND_SUCK_CANNON, -1);
            else
                queue_dialogue_message(TEXT_GOT_SUCK_CANNON_AGAIN, -1);
            dialogue_message_duration_frames = 180;
            grant_inventory_item(ITEM_SUCK_CANNON, 1);
            if (vars->exitMoby != -1) {
                exit = &portal_mobys_002E2DF0[vars->exitMoby];
                set_checkpoint(&exit->pos, &exit->rot);
            } else {
                STUB_printf(suck_cannon_no_exit_fmt, *(s16 *)&moby->save_id);
            }
            moby->state = 3;
            memcard_Save(0, -1);
            break;
        case 3:
            DeleteMoby(moby);
            break;
    }
}
