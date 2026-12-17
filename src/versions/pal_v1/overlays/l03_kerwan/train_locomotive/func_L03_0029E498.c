/* The PAL v1.00 version. The shared one, in src/overlays/l03_kerwan/train_locomotive.c, says what it does. */
void update_spline_moby_destruction_and_respawn(char *moby, void *vel_in, int flag) {
    float spot[4];
    float vel[4];
    float push[4];
    char *data;
    char *hit;
    int idx;
    unsigned char *e;

    data = *(char **)(moby + 0x78);
    hit = MobyGetHitMessage(moby, 0xA30000, 0);
    if (hit != 0 && *(unsigned short *)(hit + 0x28) != 0x102) {
        clear_u64_value(spot);
        if (*(short *)(moby + 0xA6) == 75) {
            spot[0] = FastCos(*(float *)(moby + 0x48)) * -2.747f;
            spot[1] = FastSin(*(float *)(moby + 0x48)) * -2.747f;
            spot[2] = 0.0f;
        }
        *(Quad_0029E498 *)vel = *(Quad_0029E498 *)vel_in;
        FastVecScale(vel, vel, 0.5f);
        FastVecAdd(spot, spot, moby + 0x10);
        if (*(int *)(hit + 0x24) & 0x800000) {
            spawn_randomized_bolt_drop(moby, 10, 20, 2, -1);
        } else {
            spawn_randomized_bolt_drop(moby, 3, 5, 2, -1);
        }
        *(short *)(data + 0x14A) = scale_ticks(600);
        spawn_explosion_v(moby, vel, spot, 0.0f, 0.0f, 20, 3, 4, 4.0f, 2.0f, 100000.0f, -1, 3.0f, 15.0f, 1, 1, -1, 0);
        FastVecScale(push, moby + 0xC0, frame_scale * 0.075f);
        push[2] += frame_scale * 0.08f;
        switch (*(short *)(moby + 0xA6)) {
            case 115:
                spawn_debris_0029E498(moby, 1705, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1706, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1707, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                break;
            case 116:
                spawn_debris_0029E498(moby, 1708, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1709, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1710, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                break;
            case 117:
                spawn_debris_0029E498(moby, 1711, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1712, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1713, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                break;
            case 118:
                spawn_debris_0029E498(moby, 1714, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1715, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1716, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                break;
            case 119:
                spawn_debris_0029E498(moby, 1717, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1718, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1719, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                break;
            case 120:
                spawn_debris_0029E498(moby, 1720, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1721, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1722, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                break;
            case 132:
                spawn_debris_0029E498(moby, 1724, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1726, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                spawn_debris_0029E498(moby, 1727, (float *)(moby + 0x10), moby + 0x40, scale_ticks(90), 0,
                                      g_frame_time_sq * 12.0f, push, kerwan_zero_vec, kerwan_zero_vec);
                break;
        }
        if (*(short *)(moby + 0xA6) == 795 && gSkillPoints_r[4] == 0) {
            gSkillPoints_r[4] = 1;
            allocate_voice_for_bank_entry(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
        }
        allocate_voice_for_group_entry_r(0, 0, moby);
    }
    kerwan_red_ship_update_slot = (void *)red_ship_1_update;
    ((unsigned char *)moby)[0xA4] = 255;
    if (*(short *)(data + 0x14A) != 0) {
        if (FastDecTimer(data + 0x14A) && flag) {
            *(int *)(moby + 0x94) = *(int *)(*(char **)(moby + 0x24) + 0x10);
            *(unsigned short *)(moby + 0x34) = (*(unsigned short *)(moby + 0x34) & 0xFFBE) | 0x1000;
        } else {
            *(int *)(moby + 0x94) = 0;
            *(unsigned short *)(moby + 0x34) |= 0x41;
            idx = *(int *)(data + 0x150);
            if (idx != -1) {
                e = (unsigned char *)voice_pool_r2 + idx * 112;
                if (*(char **)(e + 0x88) == moby && e[0x74]) {
                    Sound_StopSlot(idx);
                }
            }
            *(int *)(data + 0x150) = -1;
            *(unsigned short *)(moby + 0x34) &= 0xEFFF;
        }
    }
}
