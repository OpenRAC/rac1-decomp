/* Puts the icons on the map of a level. Nine icons have fixed places; the others are at a moby of this level, or at a
   point of another one. An icon shows when its mission is open. Its label gets as narrow as it can be without one
   more line. With center_on_hero the map moves to the hero.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/ui/map/update_map_icons.c, update_map_icons.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/ui/map/update_map_icons.c, update_map_icons. */
void update_map_icons(s32 level, s32 center_on_hero) {
    char text[128];
    f32 map_x;
    f32 map_y;
    MapIcon *icon;
    s32 i;

    if (level < LEVEL_COUNT && level_visit_state[level] != 0) {
        level_map_selection.icons = map_icon_lists[level];
    } else {
        level_map_selection.icons = 0;
    }

    if (g_hero.motion.pos.f[2] != 0.0f && level == g_current_level_index && center_on_hero) {
        world_to_map_coords(&map_x, &map_y, map_use_alt_level_layout ? level + OTHER_MAP : level,
                            g_hero.motion.pos.f[0], g_hero.motion.pos.f[1]);
        level_map_selection.pan_x[level] = (s32)(map_x * 4096.0f) << 16;
        level_map_selection.pan_y[level] = (s32)(map_y * 4096.0f) << 16;
    } else {
        /* BUG: this never runs, as the address is not 0. It was to put the map in the middle. */
        s32 *p = map_pan_x;
        if (p == 0) {
            p[level] = PAN_WHOLE_MAP / 2;
            p[level + MAP_COUNT] = PAN_WHOLE_MAP / 2;
        }
    }

    if (level_map_selection.icons == 0) {
        return;
    }

    if (!(level_map_selection.icons->flags & MAP_ICON_END)) {
        i = 0;
        do {
            icon = &level_map_selection.icons[i];
            if (icon->id == -1) {
                icon->x = 0.234375f;
                icon->y = 0.30078125f;
            } else if (icon->id == -2) {
                icon->x = 0.5390625f;
                icon->y = 0.365234375f;
            } else if (icon->id == -3) {
                icon->x = 0.58203125f;
                icon->y = 0.6875f;
            } else if (icon->id == -4) {
                icon->x = 0.720703125f;
                icon->y = 0.728515625f;
            } else if (icon->id == -5) {
                icon->x = 0.384765625f;
                icon->y = 0.396484375f;
            } else if (icon->id == -7) {
                icon->x = 0.8671875f;
                icon->y = 0.23046875f;
            } else if (icon->id == -8) {
                icon->x = 0.48046875f;
                icon->y = 0.5703125f;
            } else if (icon->id == -9) {
                icon->x = 0.625f;
                icon->y = 0.72265625f;
            } else {
                if (level == g_current_level_index) {
                    if (menu_action_messages[icon->id] != 0) {
                        world_to_map_coords(&icon->x, &icon->y, level, menu_action_messages[icon->id]->pos.x,
                                            menu_action_messages[icon->id]->pos.y);
                        level_map_selection.icons[i].angle = menu_action_messages[icon->id]->rot.z;
                    }
                } else {
                    world_to_map_coords(&icon->x, &icon->y, level, map_points_by_name[icon->id].x,
                                        map_points_by_name[icon->id].y);
                    level_map_selection.icons[i].angle = map_points_by_name[icon->id].angle;
                }
            }
            i++;
        } while (!(level_map_selection.icons[i].flags & MAP_ICON_END));
    }

    for (i = 0; !(level_map_selection.icons[i].flags & MAP_ICON_END); i++) {
        icon = &level_map_selection.icons[i];
        icon->flags &= ~MAP_ICON_LABEL;
        icon->active = 0;
        if (icon->link == -1) {
            icon->active = 1;
        } else {
            icon->active = mission_list.missions[icon->link].status == MISSION_IS_OPEN;
        }
        if ((icon->flags & MAP_ICON_SHAPE_C) && (map_icon_flags_table[icon->id * 4] ^ 1) & 1) {
            icon->active = 0;
        }
        if (level_map_selection.icons[i].label_text_id != 0) {
            s32 is_too_narrow = 0;
            s16 height;

            level_map_selection.icons[i].flags |= MAP_ICON_LABEL;
            FormatMenuItemText(i, text);
            {
                FontWindow window = {0,  icon->label_height, 0, icon->label_width, LABEL_BORDER, LABEL_BORDER, 0, 0,
                                     15, FONT_WINDOW_MEASURE};
                font_print_window_small(&window, LABEL_COLOR, text, -1);
                height = window.text_height;
                icon->label_height = window.text_height + 2 * LABEL_BORDER;
                do {
                    window.right -= LABEL_BORDER;
                    font_print_window_small(&window, LABEL_COLOR, text, -1);
                    if (window.text_height != height) {
                        is_too_narrow = 1;
                    }
                } while (!is_too_narrow);
                icon->label_width = window.right + LABEL_BORDER;
            }
        }
    }
}
