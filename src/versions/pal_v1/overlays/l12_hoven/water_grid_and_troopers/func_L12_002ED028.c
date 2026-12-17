/* The PAL v1.00 version. The shared one, in src/overlays/l12_hoven/water_grid_and_troopers.c, says what it does. */
void process_helicopter_hits_and_reactivation(char *m, int flag) {
    char *d = *(char **)(m + 0x78);
    float a[4];
    float b[4];
    unsigned char *q;
    if (MobyGetHitMessage(m, 0xA30000, 0) != 0) {
        if (*(int *)hero_current_state != 50) {
            helicopter_hit_count += 1;
            if (helicopter_hit_count >= 5) {
                q = (unsigned char *)gSkillPoints;
                if (q[21] == 0) {
                    q[21] = 1;
                    allocate_voice_for_bank_entry(1, 0, 0);
                    queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
                }
            }
        }
        qcopy(a, m + 0x10);
        clear_u64_value(b);
        spawn_randomized_bolt_drop(m, 31, 74, 2, -1);
        *(int *)(d + 0xA4) = scale_ticks(500);
        spawn_explosion_v(m, b, a, 0.0f, 0.0f, 20, 3, 4, 4.0f, 2.0f, 100000.0f, -1, 3.0f, 15.0f, 1, 1, -1, 0);
    }
    *(unsigned char *)(m + 0xA4) = 255;
    if (planetbuster_engaged != 0 && flag != 0) {
        *(int *)(m + 0x94) = 0;
        *(unsigned short *)(m + 0x34) = (*(unsigned short *)(m + 0x34) | (MOBY_HIDDEN | MOBY_NO_ANIM)) & 0xEFFF;
    }
    if (*(int *)(d + 0xA4) == 0 && (*(unsigned short *)(m + 0x34) & MOBY_HIDDEN) == 0)
        return;
    if (fast_dec_timer((int *)(d + 0xA4)) != 0 && flag != 0 && planetbuster_engaged == 0) {
        *(int *)(m + 0x94) = *(int *)(*(char **)(m + 0x24) + 16);
        *(unsigned short *)(m + 0x34) = (*(unsigned short *)(m + 0x34) & ~(MOBY_HIDDEN | MOBY_NO_ANIM)) | 0x1000;
    } else {
        *(int *)(m + 0x94) = 0;
        *(unsigned short *)(m + 0x34) = (*(unsigned short *)(m + 0x34) | (MOBY_HIDDEN | MOBY_NO_ANIM)) & 0xEFFF;
    }
}
