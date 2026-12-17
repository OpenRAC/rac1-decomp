extern int slideshow_image_end_times[];
/* The PAL v1.00 version. The shared one, in src/overlays/shared/cutscene_and_movie_playback.c, says what it does. */
void update_slideshow(void) {
    int s0, t, i, r, one;
    int *src, *dst;
    float f;
    update_audio_stream_until_idle(0);
    f = *(float *)&gFadeLvl - 0.05f;
    *(float *)&gFadeLvl = f;
    if (f < 0.0f) {
        *(float *)&gFadeLvl = 0.0f;
    }
    s0 = *(unsigned char *)(pad_globals_base + 0x2CF2) == 65;
    one = 1;
    if (IST == 0) {
        if (ITMR >= slideshow_image_end_times[IIDX] - 0x24) {
            if (*(short *)cd_read_active != 0) {
                update_audio_stream_until_idle(1);
            }
            if (!s0 && IIDX == 39) {
            quit:
                end_slideshow();
                return;
            }
            if (IIDX >= 43)
                goto quit;
            ICNT = -1;
            IST = 1;
        }
    } else if (IST == one) {
        VU1_syncChain(1);
        t = ICNT;
        if (t < 32) {
            src = (int *)slideshow[3];
            dst = (int *)slideshow[2];
            src += t;
            dst += t;
            for (i = 0; i <= 0x37FFF; i += 32) {
                *dst = *src;
                dst += 32;
                src += 32;
            }
        } else if (t >= 36) {
            if (!s0) {
                if (IIDX == 8) {
                    IIDX = 17;
                    ITMR = 0x1590;
                }
            } else {
                if (IIDX == 17) {
                    IIDX = 27;
                    ITMR = 0x2238;
                }
                if (IIDX == 37) {
                    IIDX = 39;
                    ITMR = 0x32B4;
                }
            }
            IST = 0;
            ICNT = -1;
            IIDX = IIDX + 1;
            r = IIDX % 20;
            if (pal_mode != 0) {
                start_audio_stream_read(slideshow[3], disc_table.alt[r].a, disc_table.alt[r].b);
            } else {
                start_audio_stream_read(slideshow[3], disc_table.normal[r].a, disc_table.normal[r].b);
            }
        }
    }
    ICNT = ICNT + 1;
    ITMR = ITMR + 1;
    if (*(int *)(&pad0_pressed) & 0x800) {
        end_slideshow();
    }
    sound_update();
}
