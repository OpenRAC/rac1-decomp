/* The PAL v1.00 version. The shared one, in src/overlays/shared/npc_dialog_and_pad_history.c, says what it does. */
/* Calls process_menu_entry before the facing test. */
int Npc_TryStartDialog(Moby *moby, DialogState *dialog) {
    extern float fast_vec_dist(void *, void *);
    extern s32 get_dialogue_entry(Moby *);
    struct Hero *hero = &g_hero;
    SceneTrigger *trigger;
    DialogStep *step;
    SceneTrigger *scene_trigger;
    int scene;
    float angle, distance;
    int point, hud_item;
    MapPoint *points;
    int *point_state;
    if (hero->state.current == HERO_STATE_VISIBOMB || hero->health.hp == 0)
        return 0;
    if (dialog->is_set_up == 0)
        DialogRequest_Init(moby, dialog);
    if (cinematic_mode != GAME_MODE_PLAY)
        return 0;
    if (dialog == 0)
        return 0;
    if (dialog->step == -1)
        return 0;
    if (dialog->starts_itself == 255)
        return 0;
    distance = fast_vec_dist(&moby->pos, &hero->motion.pos);
    angle = dialog->range;
    angle = angle + angle;
    if (angle < distance)
        return 0;
    process_menu_entry(moby, dialog, 0);
    if (dialog->starts_itself == 0) {
        angle = fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y);
        angle = FastDiffRots(angle, moby->rot.z);
        if (dialog->range < angle)
            return 0;
        angle = fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]);
        angle = FastDiffRots(angle, hero->motion.rot.f[2]);
        if (DIALOG_HERO_MAX_TURN < angle)
            return 0;
    }
    trigger = &active_scene_trigger;
    if (level_frame_counter < trigger->wait_until)
        return 0;
    if (dialog->starts_itself != 0 || (pad0_pressed & PAD_TRIANGLE) != 0) {
        point = get_dialogue_entry(moby);
        points = (MapPoint *)VIA_BASE(level_object_states);
        point_state = &points->state;
        point_state += point * (sizeof(MapPoint) / sizeof(s32));
        if (*point_state == 0)
            *point_state = 1;
        trigger->moby = moby;
        trigger->dialog = dialog;
        step = &dialog->steps[dialog->step];
        if (step->flags & DIALOG_TAKES_NEED) {
            if (step->need == DIALOG_NEEDS_PRICE)
                gBolts = gBolts - item_price_table[step->need_item].price;
            else if (step->need == DIALOG_NEEDS_SPECIAL_ITEM) {
                gSpecialItems[step->need_item] = 0;
            }
        }
        if (step->scene == -1) {
            process_menu_entry(moby, dialog, 1);
            return 1;
        }
        scene_trigger = &active_scene_trigger;
        scene_trigger->moby = moby;
        scene_trigger->dialog = dialog;
        if ((u16)step->scene & DIALOG_SCENE_IS_MOVIE) {
            PlayMovieEntryIfIdle((s16)((u16)step->scene ^ DIALOG_SCENE_IS_MOVIE));
            return 1;
        }
        remove_hud_item(bolt_hud_item);
        scene = step->scene;
        bolt_hud_item = -1;
        start_scene(scene);
        return 1;
    }
    if (hud_keep_visible(bolt_hud_item, 10)) {
        bolt_hud_item = show_hud_element(HUD_SLOT_TEXT, 0, (void *)init_hud_counter_short,
                                         (void *)DefaultVtbl_DeleteMoby, (void *)draw_text_hud, 0, 0);
    }
    {
        /* Show the bolts of the player when the step costs some. */
        DialogStep *now = &dialog->steps[dialog->step];
        if (now->need == DIALOG_NEEDS_PRICE || now->need == DIALOG_NEEDS_GOLDEN_WEAPON) {
            hud_item = show_hud_element(HUD_SLOT_BOLTS, HUD_ICON_BOLTS, (void *)init_bolt_hud, (void *)update_bolt_hud,
                                        (void *)draw_bolt_hud, &gBolts, 9999999);
            hud_keep_visible(hud_item, scale_ticks(60));
        }
    }
    return 0;
}
