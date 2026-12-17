/* The PAL v1.00 version. The shared one, in src/game/gameplay/missionfunc.c, says what it does. */
int collect_mission_ids(int *texts, int *done_mask, int *map_points, int want_steps) {
    Mission *mission = current_mission_nodes;
    int count = 0;
    int all_done = 1;

    *texts = 0;
    if (done_mask != 0) {
        *done_mask = 0;
    }
    if (map_points != 0) {
        *map_points = -1;
    }
    if (mission == 0) {
        return 0;
    }
    while (mission->id != 0) {
        unsigned short flags = mission->flags;
        short status = mission->status;

        if (status != MISSION_DONE && !(flags & MISSION_HIDDEN)) {
            all_done = 0;
        }
        if (!(flags & MISSION_HIDDEN) && status != MISSION_UNKNOWN &&
            !((flags & MISSION_HIDE_WHEN_DONE) && status == MISSION_DONE)) {
            texts[count] = mission->id;
            if (want_steps != 0) {
                texts[count] =
                    (mission->status == MISSION_DONE) ? TEXT_MISSION_COMPLETED : mission->texts[mission->step];
            }
            if (done_mask != 0 && mission->status == MISSION_DONE) {
                *done_mask |= 1 << count;
            }
            if (map_points != 0) {
                *map_points++ = mission->first_map_point + mission->step;
            }
            count++;
        }
        mission++;
    }
    if (done_mask != 0 && all_done != 0) {
        *done_mask |= ALL_MISSIONS_DONE;
    }
    return count;
}
