/* Reads a controller. The first time it is there its profile comes first: which buttons tell how hard they are
   pressed, and which motors it has. The motors are never used: their levels are only set to 0.
   KEPT: two loops for each profile. */
void poll_pad_device_state(void *controller) {
    PadState *pad = controller;
    unsigned char data[64];
    int size, i;

    pad->held = 0;
    pad->prev_held = pad->last_held;
    pad->prev_raw_held = pad->raw_held;
    pad->raw_held = 0;
    pad->device_state = sce_pad2_get_state(pad->socket);
    if (pad->device_state == PAD_STATE_STABLE) {
        switch (pad->profile_state) {
            case PROFILE_ASK:
                size = sce_pad2_get_button_profile(pad->socket, data);
                if (*(unsigned int *)data == PROFILE_ALL_BUTTONS) {
                    pad->model = PAD_DUALSHOCK2;
                } else {
                    pad->model = 0;
                }
                if (size <= 4) {
                    for (i = 0; i < size; i++) {
                        pad->profile[i] = data[i];
                    }
                    pad->profile_state = PROFILE_OK;
                } else {
                    size = 0;
                    pad->profile_state = PROFILE_BAD;
                }
                for (i = size; i < 4; i++) {
                    pad->profile[i] = data[i];
                }
                size = sce_vib_get_profile(pad->socket, data);
                if (size <= 4) {
                    for (i = 0; i < size; i++) {
                        pad->act[i] = data[i];
                    }
                } else {
                    size = 0;
                }
                for (i = size; i < 4; i++) {
                    pad->act[i] = data[i];
                }
                ClearPadInput(pad);
                break;
            case PROFILE_OK:
                size = scePad2Read(pad->socket, data);
                process_pad_input(pad, data, size);
                break;
            case PROFILE_BAD:
                ClearPadInput(pad);
                break;
        }
    } else {
        ClearPadInput(pad);
        pad->profile_state = PROFILE_ASK;
    }
    pad->small_motor = 0;
    pad->large_motor = 0;
}
