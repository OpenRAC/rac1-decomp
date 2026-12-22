/* The US and PAL v1.00 version. The shared one, in src/overlays/shared/hero_gadget_use.c, says what it does. */
void update_hero_hoverboard_race_progress(void) {
    float place[4] __attribute__((aligned(16)));
    float place_2[4] __attribute__((aligned(16)));
    HoverboardVars *board;
    LevelPath *path;
    int fell_off;
    int j;
    int k;
    int m;
    float segment_yaw;
    float track_yaw;

    g_hero.race_time_frames++;
    if (((Moby *)g_hero.hoverboard_moby) == 0) {
        return;
    }
    board = (HoverboardVars *)((Moby *)g_hero.hoverboard_moby)->pvars;
    if (board->race_path == -1) {
        return;
    }
    path = rilgar_paths_r2[board->race_path];
    g_hero.race_path = path;
    /* Kalebo III: two places where the track comes close to itself. The hero may skip the points before them. */
    if (g_current_level_index_r == LEVEL_KALEBO3) {
        *(VecQuad *)place = 0;
        place[0] = 163.0f;
        place[1] = 119.0f;
        place[2] = 80.0f;
        if (fast_vec_dist(g_hero.motion.pos.f, place) < 11.0f) {
            if (g_hero.race_path_node < 3 || g_hero.race_path_node > 70) {
                if (g_hero.race_path_node >= 3) {
                    g_hero.race_lap++;
                }
                g_hero.race_path_node = 13;
            }
        }
        *(VecQuad *)place_2 = 0;
        place_2[0] = 223.0f;
        place_2[1] = 281.0f;
        place_2[2] = 93.0f;
        if (fast_vec_dist(g_hero.motion.pos.f, place_2) < 7.0f) {
            if (g_hero.race_path_node < 59) {
                g_hero.race_path_node = 59;
            }
        }
    }
    {
        int i;
        int n1;
        int next;

        i = g_hero.race_path_node;
        n1 = path->count + 1;
        next = (i + n1) % path->count;
        segment_yaw = fast_atan2(path->points[next].x - path->points[i].x, path->points[next].y - path->points[i].y);
        if (FastDiffRots(segment_yaw, fast_atan2(g_hero.motion.pos.f[0] - path->points[i].x,
                                                 g_hero.motion.pos.f[1] - path->points[i].y)) < DEG(90)) {
            g_hero.race_path_node = next;
            if (next == 0) {
                g_hero.race_lap++;
            }
        }
    } /* Fallen off the track: the same as the wrong way, with 110 of the 180 frames left. */
    fell_off = 0;
    if (g_current_level_index_r == LEVEL_KALEBO3) {
        if (g_hero.motion.pos.f[2] < path->points[g_hero.race_path_node].z - 2.0f) {
            fell_off = 1;
            if (g_hero.off_course_frames < scale_ticks(70)) {
                g_hero.off_course_frames = scale_ticks(70);
            }
        }
    }
    {
        int i;
        int n1;
        int next;

        i = g_hero.wrong_way_path_point;
        n1 = path->count + 1;
        next = (i + n1) % path->count;
        track_yaw = fast_atan2(path->points[next].x - path->points[i].x, path->points[next].y - path->points[i].y);
    }
    if (fell_off != 0 || (FastDiffRots(g_hero.motion.rot.f[2], track_yaw) > DEG(90) && g_hero.trick_input == 0)) {
        g_hero.off_course_frames++;
        if (g_hero.off_course_frames > scale_ticks(180)) {
            if (race_respawn_request_active == 0) {
                race_respawn_request_active = 1;
                race_respawn_gate_state = 0;
                rilgar_off_course_reset_rate = frame_scale * 0.08f;
            }
            g_hero.off_course_reset_pending = 1; /* 1: the screen is dark now (assumed). */
            if (race_respawn_gate_state == 1) {
                g_hero.off_course_reset_pending = 0;
                compute_hero_hoverboard_respawn_transform(place, place_2);
                g_hero.off_course_frames = 0;
                g_hero.board_air_yaw = place_2[2];
                place_hero(place, place_2, HERO_STATE_HOVERBOARD, 1);
                if (g_hero.race_path != 0) {
                    int r = select_point_index_by_distance(g_hero.motion.pos.f, g_hero.race_path, 0.0f);

                    if (r < g_hero.race_path_node) {
                        g_hero.race_path_node = r;
                    }
                }
            }
        }
    } else if (g_hero.off_course_reset_pending == 0) {
        g_hero.off_course_frames = 0;
    }
    for (j = 0; j < board->racer_count; j++) {
        int i;
        int n1;
        int next;

        i = g_hero.racer_path_point[j];
        n1 = path->count + 1;
        next = (i + n1) % path->count;
        segment_yaw = fast_atan2(path->points[next].x - path->points[i].x, path->points[next].y - path->points[i].y);
        qcopy(place, &moby_pool_4f60_r2[board->racers[j]].pos);
        if (FastDiffRots(segment_yaw, fast_atan2(place[0] - path->points[i].x, place[1] - path->points[i].y)) <
            DEG(90)) {
            g_hero.racer_path_point[j] = next;
            if (next == 0) {
                g_hero.racer_laps[j]++;
            }
        }
    } /* The places: one lower for each racer who is further. */
    g_hero.race_position = 1;
    for (j = 0; j < board->racer_count; j++) {
        if (g_hero.race_lap < g_hero.racer_laps[j] ||
            (g_hero.racer_laps[j] == g_hero.race_lap && g_hero.racer_path_point[j] >= g_hero.race_path_node)) {
            g_hero.race_position++;
        }
    }
    for (k = 0; k < board->racer_count; k++) {
        g_hero.race_rank[k] = 1;
        if (g_hero.race_lap > g_hero.racer_laps[k] ||
            (g_hero.racer_laps[k] == g_hero.race_lap && g_hero.race_path_node > g_hero.racer_path_point[k])) {
            g_hero.race_rank[k] = 2;
        }
        for (m = 0; m < board->racer_count; m++) {
            if (g_hero.racer_laps[k] < g_hero.racer_laps[m] ||
                (g_hero.racer_laps[k] == g_hero.racer_laps[m] &&
                 g_hero.racer_path_point[k] < g_hero.racer_path_point[m])) {
                g_hero.race_rank[k]++;
            }
        }
    } /* The end of the race: the best time and score give 1000 bolts each, and the prize giver comes. */
    if (g_hero.race_lap < RACE_LAPS) {
        return;
    }
    if (gSpecialItems[SPECIAL_ITEM_ZOOMERATOR] != 0) {
        hoverboard_race_finished = 1;
    }
    if (g_current_level_index_r == LEVEL_RILGAR) {
        rilgar_hoverboard_races_finished++;
    } else if (g_current_level_index_r == LEVEL_KALEBO3) {
        kalebo3_hoverboard_races_finished++;
    }
    if (g_current_level_index_r == LEVEL_RILGAR) {
        int t;

        if (pal_mode != 0) {
            t = scale_ticks(96 * 60);
        } else {
            t = scale_ticks(95 * 60);
        }
        if (t >= g_hero.race_time_frames) {
            if (gSkillPoints_r[SKILL_POINT_FAST_RACE] == 0) {
                gSkillPoints_r[SKILL_POINT_FAST_RACE] = 1;
                allocate_voice_for_bank_entry(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
        if (board->prize_giver == -1) {
            return;
        }
        if (gSpecialItems[SPECIAL_ITEM_ZOOMERATOR] == 0 && g_hero.race_position == 1) {
            moby_pool_4f60_r2[board->prize_giver].command = RACE_WON;
        } else {
            g_hero.race_prize_giver = &moby_pool_4f60_r2[board->prize_giver];
            ((void (*)(int, int))mode_freeze_init)(0, 0);
        }
        if (race_best_times[RACE_RILGAR] == 0) {
            race_best_times[RACE_RILGAR] = g_hero.race_time_frames;
            gBolts += RACE_BOLTS;
        } else if (g_hero.race_time_frames < race_best_times[RACE_RILGAR]) {
            race_best_times[RACE_RILGAR] = g_hero.race_time_frames;
            gBolts += RACE_BOLTS;
        }
        if (race_best_records[RACE_RILGAR] < g_hero.race_score) {
            race_best_records[RACE_RILGAR] = g_hero.race_score;
            gBolts += RACE_BOLTS;
        }
        moby_pool_4f60_r2[board->prize_giver].update_dist = 255;
        if (g_hero.trick_hud_handle != -1) {
            set_hud_element_flags(g_hero.trick_hud_handle, 0);
            g_hero.trick_hud_handle = -1;
        }
        decrement_resource_counter();
    } else if (g_current_level_index_r == LEVEL_KALEBO3) {
        if (board->prize_giver == -1) {
            return;
        }
        if (gHaveHologuise_r == 0 && g_hero.race_position == 1) {
            moby_pool_4f60_r2[board->prize_giver].command = RACE_WON;
        } else {
            g_hero.race_prize_giver = &moby_pool_4f60_r2[board->prize_giver];
            ((void (*)(int, int))mode_freeze_init)(0, 0);
        }
        if (race_best_times[RACE_KALEBO3] == 0) {
            race_best_times[RACE_KALEBO3] = g_hero.race_time_frames;
            gBolts += RACE_BOLTS;
        } else if (g_hero.race_time_frames < race_best_times[RACE_KALEBO3]) {
            race_best_times[RACE_KALEBO3] = g_hero.race_time_frames;
            gBolts += RACE_BOLTS;
        }
        if (race_best_records[RACE_KALEBO3] < g_hero.race_score) {
            race_best_records[RACE_KALEBO3] = g_hero.race_score;
            gBolts += RACE_BOLTS;
        }
        moby_pool_4f60_r2[board->prize_giver].update_dist = 255;
        if (g_hero.trick_hud_handle != -1) {
            set_hud_element_flags(g_hero.trick_hud_handle, 0);
            g_hero.trick_hud_handle = -1;
        }
        decrement_resource_counter();
    }
}
