#ifndef DATA_LEVEL_18_H
#define DATA_LEVEL_18_H

/* Data declared the same way by several files: level_18. */

#include "common.h"

/* Set when the time of the red lock is over: the boss blows up the arena. */
extern int drek_boss_camera_move_request SDATA(drek_boss_camera_move_request);
/* How often the hero fell to death from the platforms between the arenas; they get slower with it. */
extern int sinking_platform_fall_count SDATA(sinking_platform_fall_count);
extern float veldin2_camera_yaw;
extern int veldin2_cutscene_scene;
extern int veldin2_look_stat_timer SDATA(veldin2_look_stat_timer);

#endif /* DATA_LEVEL_18_H */
