extern int get_hero_target_pose_status(void);
extern int level_game_mode MACRO_ADDR;
/* Only in the US and PAL v1.00 versions, with the code of src/overlays/shared/hero_animation_slots.c: Hero_CanUseGadget, which there takes
   any jump. */
int func_U_L00_0020FE30(void) {
    struct Hero *hero;
    int busy;
    int mode;

    busy = get_hero_target_pose_status();
    if (busy == 0) {
        busy = level_game_mode;
        if (busy == 0) {
            hero = &g_hero;
            if (hero->vehicle_mode == HERO_AS_RATCHET) {
                mode = hero->state.control_mode;
                if (mode < 3u || mode == HERO_MODE_JUMP) {
                    return hero->in_water == 0;
                }
            }
        }
    }
    return 0;
}
