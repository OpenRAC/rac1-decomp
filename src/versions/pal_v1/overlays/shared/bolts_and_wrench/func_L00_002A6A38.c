/* The PAL v1.00 version. The shared one, in src/overlays/shared/bolts_and_wrench.c, says what it does. */
void vendor_update(Moby *moby) {
    struct VendorVars *vars = (struct VendorVars *)moby->pvars;
    Moby *new_ring;
    char *manip;
    int i;
    float pulse;
    float angle;
    float size;
    Moby *ring;

    vendor_glow_pulse_phase += 0.05f;
    if (3.14f < vendor_glow_pulse_phase)
        vendor_glow_pulse_phase = -3.14f;
    pulse = FastSin(vendor_glow_pulse_phase);
    moby->glow_color = (((int)(pulse * 48.0f) + 96) * 0x10101) | 0x80000000;

    switch (moby->state) {
        case VENDOR_MACHINE_NEW:
            moby->state = VENDOR_MACHINE_CLOSED;
            vars->unk00 = 0;
            vars->unk04 = 0;
            i = 0;
            manip = (char *)vars->ring_manip;
            vars->ring = CreateMoby(MOBY_CLASS_VENDOR_ORB);
            vars->ring->flags |= MOBY_NO_UPDATE;
            vars->ring->draw_dist = 64;
            vars->ring->pos.x = moby->pos.x;
            vars->ring->pos.y = moby->pos.y;
            vars->ring->pos.z = moby->pos.z + 2.95f;
            new_ring = vars->ring;
            new_ring->unk73 = 32;
            vars->size = 0.0f;
            for (; i < 2; i++, manip += 64) {
                AttachManipulator(vars->ring, i, manip);
            }
            moby_build_matrix(vars->ring);
            break;
        case VENDOR_MACHINE_CLOSED:
            if (vars->size > 0.0f)
                vars->size -= 0.1f;
            if (vars->size <= 0.0f)
                vars->ring->flags |= MOBY_HIDDEN;
            if ((level_frame_counter & 7) == 0) {
                Vec4 *hero_pos = &g_hero.motion.pos;
                if (vec_distance_xy(&moby->pos, hero_pos) <= 16.0f) {
                    if (absolute_float(moby->pos.z - hero_pos->f[2]) <= 8.0f) {
                        moby->state = VENDOR_MACHINE_OPEN;
                        if (moby->prev_seq != 1)
                            MobyBlendAnimation(moby, 1, 0, 10);
                        vars->ring->flags &= ~MOBY_HIDDEN;
                    }
                }
            }
            AddDrawCallback(draw_vendor_effects, moby);
            build_axis_rotation_quaternion(&vars->ring_manip[0].quat, 2, vendor_ring_a_angle);
            build_axis_rotation_quaternion(&vars->ring_manip[1].quat, 2, vendor_ring_b_angle);
            vendor_ring_a_angle = FastAddRots(vendor_ring_a_angle, 0.01f);
            angle = FastAddRots(vendor_ring_b_angle, -0.02f);
            ring = vars->ring;
            size = vars->size * ring->pclass->scale * 2.5f;
            vendor_ring_b_angle = angle;
            ring->scale = size;
            moby_build_matrix(vars->ring);
            break;
        case VENDOR_MACHINE_OPEN: {
            float distance;
            float height;
            Vec4 *hero_pos;
            int can_open;
            int show_help;
            int help_shown;
            if (vars->size < 1.0f)
                vars->size += 0.1f;
            hero_pos = &g_hero.motion.pos;
            distance = vec_distance_xy(&moby->pos, hero_pos);
            height = absolute_float(moby->pos.z - hero_pos->f[2]);
            if ((level_frame_counter & 7) == 0) {
                if (18.0f < distance || 10.0f < height) {
                    moby->state = VENDOR_MACHINE_CLOSED;
                    if (moby->prev_seq != 0)
                        MobyBlendAnimation(moby, 0, 0, 10);
                    return;
                }
            }
            AddDrawCallback(draw_vendor_effects, moby);
            can_open = 1;
            show_help = 1;
            build_axis_rotation_quaternion(&vars->ring_manip[0].quat, 2, vendor_ring_a_angle);
            build_axis_rotation_quaternion(&vars->ring_manip[1].quat, 2, vendor_ring_b_angle);
            vendor_ring_a_angle = FastAddRots(vendor_ring_a_angle, 0.01f);
            angle = FastAddRots(vendor_ring_b_angle, -0.02f);
            ring = vars->ring;
            size = vars->size * ring->pclass->scale * 2.5f;
            vendor_ring_b_angle = angle;
            ring->scale = size;
            moby_build_matrix(vars->ring);
            if (g_hero.state.control_mode != HERO_MODE_IDLE && g_hero.state.current != HERO_STATE_STOP &&
                g_hero.state.control_mode != HERO_MODE_RUN) {
                can_open = 0;
                show_help = 0;
            }
            if (g_hero.state.current == HERO_STATE_VISIBOMB || g_hero.state.current == HERO_STATE_RIDE) {
                can_open = 0;
                show_help = 0;
            }
            if (g_hero.vehicle_mode) {
                can_open = 0;
                show_help = 0;
            }
            if (moby->seq != 1)
                can_open = 0;
            if (4.0f < distance || 2.0f < height) {
                can_open = 0;
                show_help = 0;
            }
            if (FastDiffRots(g_hero.motion.rot.f[2], fast_atan2(moby->pos.x - g_hero.motion.pos.f[0],
                                                                moby->pos.y - g_hero.motion.pos.f[1])) > DEG(90)) {
                can_open = 0;
                show_help = 0;
            }
            help_shown = 0;
            if (show_help != 0)
                help_shown = try_set_help_message(1, TEXT_ASK_USE_VENDOR) != 0;
            if (pad0_pressed[0] & PAD_TRIANGLE) {
                if (can_open != 0 && help_shown != 0) {
                    open_vendor_menu(moby);
                    moby->state = VENDOR_MACHINE_IN_USE;
                }
            }
            break;
        }
        case VENDOR_MACHINE_IN_USE:
            ring = vars->ring;
            if (ring != 0) {
                vars->size = 0.0f;
                ring->scale = ring->pclass->scale * vars->size * 2.5f;
                moby_build_matrix(vars->ring);
            }
            break;
    }
}
