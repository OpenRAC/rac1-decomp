/* The PAL v1.00 version. The shared one, in src/overlays/l12_hoven/reservoir_turret_planetbuster.c,
   says what it does. */
void HovenChallengeUpdate(char *m) {
    int *d = *(int **)(m + 0x78);
    if (count_active_moby_group_members(d[3], -1) == 0) {
        unsigned char *s = gSkillPoints;
        if (s[20] == 0) {
            s[20] = 1;
            allocate_voice_for_bank_entry(1, 0, 0);
            queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
        }
    }
    {
        char *h = help_records;
        if (*(unsigned short *)(h + 872) == 0) {
            char *q = (char *)&g_hero;
            if (*(int *)(q + 0x2084) == 129) {
                *(unsigned short *)(h + 872) = *(unsigned short *)(h + 872) + 1;
            }
            if (scale_ticks(gameplay_event_frame_count) / 600 > *(unsigned short *)(h + 874)) {
                *(unsigned short *)(h + 874) = scale_ticks(gameplay_event_frame_count) / 600;
            }
            *(unsigned int *)(h + 876) = *(unsigned int *)(h + 0x36C) | (1 << g_current_level_index_e) | 0x80000000;
            if (is_point_in_cuboid(q + 0x80, d[0])) {
                help_request(HELP_HOVER, 109);
            }
        }
    }
    {
        char *h = help_records;
        if (*(unsigned short *)(h + 880) == 0 ||
            (*(unsigned short *)(h + 880) < 2 &&
             scale_ticks(gameplay_event_frame_count) - *(unsigned short *)(h + 882) * 600 > scale_ticks(72000))) {
            char *q = (char *)&g_hero;
            if (*(int *)(q + 0x2084) == 129) {
                d[1]++;
                if ((pad_globals_base[2432] & 3) && 0.3f < *(float *)(q + 0x229C)) {
                    d[2]++;
                } else {
                    d[2] = 0;
                }
                if (scale_ticks(40) < d[2]) {
                    char *g = help_records;
                    d[1] = 0;
                    if (*(unsigned short *)(g + 880) <= 65534) {
                        *(unsigned short *)(g + 880) = *(unsigned short *)(g + 880) + 1;
                    }
                    if (scale_ticks(gameplay_event_frame_count) / 600 > *(unsigned short *)(g + 882)) {
                        *(unsigned short *)(g + 882) = scale_ticks(gameplay_event_frame_count) / 600;
                    }
                    *(unsigned int *)(g + 884) =
                        *(unsigned int *)(g + 0x374) | (1 << g_current_level_index_e) | 0x80000000;
                }
                {
                    int a = scale_ticks(7200);
                    int b = scale_ticks(1800);
                    char *k = help_records;
                    if (*(unsigned short *)(k + 880) * a + b < d[1]) {
                        help_request(HELP_HOVER_STRAFE, 110);
                    }
                }
            }
        }
    }
    if (gHaveHeliPack[2] != 0) {
        char *k = help_records;
        if (*(unsigned short *)(k + 496) == 0) {
            help_request(HELP_GOT_HYDRO_PACK, 62);
        }
    }
}
