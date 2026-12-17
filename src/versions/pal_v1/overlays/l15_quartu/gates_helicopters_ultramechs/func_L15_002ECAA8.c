/* The PAL v1.00 version. The shared one, in src/overlays/l15_quartu/gates_helicopters_ultramechs.c,
   says what it does. */
void draw_quartu_cutscene_messages(void) {
    char buf[80];
    int flag = 0;
    int val = 0;
    char *s = g_mission;
    int n;
    char *s2;
    char *s3;
    if (*(int *)(s + 0x30) == 3) {
        if (scale_ticks(181) < *(int *)(s + 0x34)) {
            if (*(int *)(s + 0x34) < scale_ticks(0x104)) {
                flag = 1;
                sprintf(buf, quartu_cutscene_msg_format, msg_string(TEXT_QUARTU_SON));
                val = (*(int *)(s + 0x34) - scale_ticks(181)) >> 2;
            }
        }
        s2 = g_mission;
        if (scale_ticks(450) < *(int *)(s2 + 0x34)) {
            if (*(int *)(s2 + 0x34) < scale_ticks(0x280)) {
                flag = 1;
                sprintf(buf, quartu_cutscene_msg_format, msg_string(TEXT_QUARTU_DONE_WELL));
                val = (*(int *)(s2 + 0x34) - scale_ticks(450)) >> 2;
            }
        }
        s3 = g_mission;
        if (scale_ticks(750) < *(int *)(s3 + 0x34)) {
            if (*(int *)(s3 + 0x34) < scale_ticks(930)) {
                flag = 1;
                sprintf(buf, quartu_cutscene_msg_format, msg_string(TEXT_QUARTU_MORE_TO_DO));
                val = (*(int *)(s3 + 0x34) - scale_ticks(750)) >> 2;
            }
        }
    } else if (*(int *)(s + 0x30) == 4) {
        if (scale_ticks(2300) < *(int *)(s + 0x34)) {
            if (*(int *)(s + 0x34) < scale_ticks(2400)) {
                flag = 1;
                sprintf(buf, quartu_cutscene_msg_format, msg_string(TEXT_ALREADY_HAVE));
                val = (*(int *)(s + 0x34) - scale_ticks(2300)) >> 2;
            }
        }
    }
    if (flag == 0)
        return;
    n = libc_strlen(buf);
    if (val < n) {
        n = val;
    } else if (n < val) {
        if ((n - val) & 4)
            n = n - 1;
    }
    print_text_with_texture_3((void *)(quartu_cutscene_msg_x + 1), (void *)(quartu_cutscene_msg_y + 1),
                              (void *)quartu_cutscene_msg_shadow_color, buf, (void *)n);
    print_text_with_texture_3((void *)quartu_cutscene_msg_x, (void *)quartu_cutscene_msg_y,
                              (void *)quartu_cutscene_msg_color, buf, (void *)n);
}
