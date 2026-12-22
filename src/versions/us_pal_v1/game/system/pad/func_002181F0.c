/* Reads what a controller sent. The left stick counts as the four directions too. With mirrored levels left and right
   change places, but not in the values for the menus (..._unmasked). It also finds quick moves of the left stick
   (PAD_STICK_FLICK): pushed within 4 frames, or turned by 55 degrees within 5; and it repeats a button that is held,
   for pads with rep_rate.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/input/pad/process_pad_input.c, process_pad_input.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/input/pad/process_pad_input.c, process_pad_input. */
void func_002181F0_r(PadState *pad, u8 *data, s32 size) {
    float stick[2];
    s32 i, j, k;
    s32 held;
    float push, angle;
    s32 quiet = 0;

    pad->raw_held = pad->held = ((data[0] << 8) | data[1]) ^ 0xFFFF;
    for (i = 15; i >= 0; i--) {
        pad->analog[i] = 0;
    }
    if (size >= 6) {
        for (i = 0; i < 4; i++) {
            s32 distance = data[i + 2] - STICK_MIDDLE;
            if (distance < 0)
                distance = -distance;
            if (distance >= STICK_DEAD_ZONE) {
                float value = IntToFloat(distance - STICK_DEAD_ZONE) / IntToFloat(STICK_FULL - STICK_DEAD_ZONE);
                pad->analog[i] = value;
                if (value > 1.0f) {
                    pad->analog[i] = 1.0f;
                }
                if (data[i + 2] < STICK_MIDDLE) {
                    pad->analog[i] = -pad->analog[i];
                }
            }
        }
    }
    if (size >= 18) {
        for (i = 4; i < 16; i++) {
            pad->analog[i] = IntToFloat(data[i + 2]) * (1.0f / 255.0f);
        }
    }
    if (gCheats.mirror) {
        pad->analog[LEFT_X] = -pad->analog[LEFT_X];
        pad->analog[RIGHT_X] = -pad->analog[RIGHT_X];
        if (pad->held & PAD_LEFT) {
            pad->held = (pad->held & ~PAD_LEFT) | PAD_RIGHT;
        } else if (pad->held & PAD_RIGHT) {
            pad->held = (pad->held & ~PAD_RIGHT) | PAD_LEFT;
        }
        pad->raw_held = pad->held;
    }
    {
        float *to = pad->analog_prev, *from = pad->analog;
        for (i = 15; i >= 0; i--) {
            *to++ = *from++;
        }
    }
    if (pad->analog[LEFT_X] != 0.0f || pad->analog[LEFT_Y] != 0.0f) {
        pad->stick_moved = 1;
    } else {
        pad->stick_moved = 0;
    }
    if (pad->analog[LEFT_X] < 0.0f)
        pad->held |= PAD_LEFT;
    if (pad->analog[LEFT_X] > 0.0f)
        pad->held |= PAD_RIGHT;
    if (pad->analog[LEFT_Y] < 0.0f)
        pad->held |= PAD_UP;
    if (pad->analog[LEFT_Y] > 0.0f)
        pad->held |= PAD_DOWN;
    /* FAKEMATCH: a guess standing in for the input lock test of PAL. `quiet` and these stores are invented: nothing in
       retail shows them, because the branch folds away. They only add the instructions that size GCSE's hash table
       (400-403 here, against 388 without), which sets retail's spill slot order. */
    if (quiet != 0) {
        pad->pressed = 0;
        pad->released = 0;
        pad->raw_pressed = 0;
        pad->raw_released = 0;
        pad->pressed_unmasked = 0;
        pad->released_unmasked = 0;
        pad->held_unmasked = 0;
        pad->last_held = 0;
        pad->no_buttons = 0;
        pad->no_direction = 0;
    }
    pad->pressed = ~pad->prev_held & pad->held;
    pad->released = ~pad->held & pad->prev_held;
    pad->no_buttons = pad->held == 0;
    pad->no_direction = (pad->held & PAD_DIRECTIONS) == 0;
    pad->raw_pressed = ~pad->prev_held & pad->raw_held;
    pad->raw_released = ~pad->held & pad->prev_raw_held;
    pad->pressed_unmasked = pad->pressed;
    pad->released_unmasked = pad->released;
    pad->held_unmasked = pad->held;
    pad->last_held = pad->held;
    if (gCheats.mirror) {
        pad->analog_prev[LEFT_X] = -pad->analog_prev[LEFT_X];
        pad->analog_prev[RIGHT_X] = -pad->analog_prev[RIGHT_X];
        if (((s32)pad->held_unmasked) & PAD_LEFT) {
            pad->held_unmasked = (((s32)pad->held_unmasked) & ~PAD_LEFT) | PAD_RIGHT;
        } else if (((s32)pad->held_unmasked) & PAD_RIGHT) {
            pad->held_unmasked = (((s32)pad->held_unmasked) & ~PAD_RIGHT) | PAD_LEFT;
        }
        if (((s32)pad->pressed_unmasked) & PAD_LEFT) {
            pad->pressed_unmasked = (((s32)pad->pressed_unmasked) & ~PAD_LEFT) | PAD_RIGHT;
        } else if (((s32)pad->pressed_unmasked) & PAD_RIGHT) {
            pad->pressed_unmasked = (((s32)pad->pressed_unmasked) & ~PAD_RIGHT) | PAD_LEFT;
        }
        if (((s32)pad->released_unmasked) & PAD_LEFT) {
            pad->released_unmasked = (((s32)pad->released_unmasked) & ~PAD_LEFT) | PAD_RIGHT;
        } else if (((s32)pad->released_unmasked) & PAD_RIGHT) {
            pad->released_unmasked = (((s32)pad->released_unmasked) & ~PAD_RIGHT) | PAD_LEFT;
        }
    }
    if (pad->mode == PAD_MODE_NO_MOVES) {
        pad->held &= ~(PAD_UP | PAD_DOWN | PAD_TRIANGLE | PAD_CIRCLE);
        pad->pressed &= ~(PAD_UP | PAD_DOWN | PAD_TRIANGLE | PAD_CIRCLE);
        pad->released &= ~(PAD_UP | PAD_DOWN | PAD_TRIANGLE | PAD_CIRCLE);
        pad->analog[RIGHT_X] = 0.0f;
        pad->analog[RIGHT_Y] = 0.0f;
        pad->mode = 0;
    }
    if (pad->mode == PAD_MODE_MENU_ONLY) {
        pad->held &= (PAD_START | PAD_SELECT);
        pad->pressed &= (PAD_START | PAD_SELECT);
        pad->released &= (PAD_START | PAD_SELECT);
        pad->raw_held &= (PAD_START | PAD_SELECT);
        pad->no_direction = 1;
        pad->analog[LEFT_X] = 0.0f;
        pad->analog[LEFT_Y] = 0.0f;
        pad->mode = 0;
    }
    stick[0] = pad->analog[LEFT_X];
    stick[1] = pad->analog[LEFT_Y];
    push = vector_length_xy(stick);
    angle = fast_arc_tan(stick[0], stick[1]);
    pad->hist_mag[pad->hist_idx] = push;
    pad->hist_ang[pad->hist_idx] = angle;
    if (push > 0.9f) {
        for (j = 1; j < scale_game_frame_count(4); j++) {
            float old_push = pad->hist_mag[(pad->hist_idx - j + PAD_HISTORY) % PAD_HISTORY];
            if (old_push > 0.9f)
                break;
            if (old_push < 0.25f) {
                pad->pressed |= PAD_STICK_FLICK;
                break;
            }
        }
        if (!(pad->pressed & PAD_STICK_FLICK)) {
            for (k = 1; k < scale_game_frame_count(5); k++) {
                if (FastDiffRots(pad->hist_ang[(pad->hist_idx - k + PAD_HISTORY) % PAD_HISTORY], angle) > DEG(55)) {
                    pad->pressed |= PAD_STICK_FLICK;
                    break;
                }
            }
        }
    }
    pad->hist_btn[pad->hist_idx] = pad->pressed;
    pad->hist_idx = (pad->hist_idx + 1) % PAD_HISTORY;
    if (++pad->hist_count > PAD_HISTORY) {
        pad->hist_count = PAD_HISTORY;
    }
    if (pad->rep_rate) {
        held = pad->held;
        if (held != 0 && held == pad->prev_held) {
            u8 left = --pad->rep_timer;
            if (0 == left || left == 255) {
                pad->rep_timer = pad->rep_rate;
                pad->pressed = held;
            }
        } else {
            pad->rep_timer = pad->rep_delay;
        }
    }
}
