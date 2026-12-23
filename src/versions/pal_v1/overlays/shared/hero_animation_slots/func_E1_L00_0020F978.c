#include "versions/pal_v1.h"
extern int get_hero_target_pose_status(void);
extern int level_game_mode_v1 MACRO_ADDR; /* level_game_mode */
/* Hero_CanUseGadget as the US and PAL v1.00 versions have it. The later one takes any jump, this one only
   HERO_MODE_JUMP. */
int Hero_CanUseGadget_v1(void) {
    struct Hero *hero;
    int busy;
    int mode;

    busy = get_hero_target_pose_status();
    if (busy == 0) {
        busy = level_game_mode_v1;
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
