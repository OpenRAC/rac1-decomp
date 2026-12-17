/* The PAL v1.00 version. The shared one, in src/overlays/l14_oltanis/bolt_thief_and_path_cameras.c,
   says what it does. */
void SkillPointUpdate(unsigned char *moby) {
    int *d = *(int **)(moby + 0x78);
    unsigned v;
    int i;
    if (d[0] != -1) {
        if (count_active_moby_group_members(d[0], -1) == 0) {
            if (gSkillPoints[0x17] == 0) {
                gSkillPoints[0x17] = 1;
                allocate_voice_for_bank_entry(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
    }
    switch (moby[0x20]) {
        case 0:
            moby[0x30] = 255;
            moby[0x20] = 1;
            break;
        case 1:
            if (oltanis_game_mode == 2) {
                v = oltanis_cutscene_state.state - 3;
                if (v < 3) {
                    i = 0;
                    if (v <= oltanis_game_mode)
                        i = moby[0x20];
                    cutscene_set_camera_target(oltanis_cutscene_state.v178[i]);
                }
            }
            break;
    }
}
