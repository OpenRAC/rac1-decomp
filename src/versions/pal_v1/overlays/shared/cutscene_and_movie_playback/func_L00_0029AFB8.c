extern int slideshow_image_end_times[];
/* The PAL v1.00 version. The shared one, in src/overlays/shared/cutscene_and_movie_playback.c, says what it does. */
void update_slideshow(void) {
    int american, column, i, file, changes;
    int *source, *destination;
    float fade;

    update_audio_stream_until_idle(0);
    fade = gFadeLvl - 0.05f;
    gFadeLvl = fade;
    if (fade < 0.0f) {
        gFadeLvl = 0.0f;
    }
    american = *(unsigned char *)(pad_globals_base + 0x2CF2) == 'A'; /* memcard_save_dir_name[2] */
    changes = SLIDESHOW_CHANGES;
    if (slideshow.state == SLIDESHOW_SHOWS) {
        if (slideshow.time >= slideshow_image_end_times[slideshow.slide] - SLIDE_CHANGE_FRAMES) {
            if (*(short *)cd_read_active != 0) {
                update_audio_stream_until_idle(1);
            }
            if (!american && slideshow.slide == 39) {
            quit:
                end_slideshow();
                return;
            }
            if (slideshow.slide >= 43)
                goto quit;
            slideshow.column = -1;
            slideshow.state = SLIDESHOW_CHANGES;
        }
    } else if (slideshow.state == changes) {
        VU1_syncChain(1);
        column = slideshow.column;
        if (column < SLIDE_COLUMNS) {
            source = (int *)slideshow.next;
            destination = (int *)slideshow.shown;
            source += column;
            destination += column;
            for (i = 0; i < SLIDE_MEMORY / 4; i += SLIDE_COLUMNS) {
                *destination = *source;
                destination += SLIDE_COLUMNS;
                source += SLIDE_COLUMNS;
            }
        } else if (column >= SLIDE_CHANGE_FRAMES) {
            if (!american) {
                if (slideshow.slide == 8) {
                    slideshow.slide = 17;
                    slideshow.time = 5520;
                }
            } else {
                if (slideshow.slide == 17) {
                    slideshow.slide = 27;
                    slideshow.time = 8760;
                }
                if (slideshow.slide == 37) {
                    slideshow.slide = 39;
                    slideshow.time = 12980;
                }
            }
            slideshow.state = SLIDESHOW_SHOWS;
            slideshow.column = -1;
            slideshow.slide = slideshow.slide + 1;
            file = slideshow.slide % 20;
            if (pal_mode != 0) {
                start_audio_stream_read(slideshow.next, disc_table.slides_50hz[file].sector,
                                        disc_table.slides_50hz[file].size);
            } else {
                start_audio_stream_read(slideshow.next, disc_table.slides[file].sector, disc_table.slides[file].size);
            }
        }
    }
    slideshow.column = slideshow.column + 1;
    slideshow.time = slideshow.time + 1;
    if (*(int *)(&pad0_pressed) & PAD_START) {
        end_slideshow();
    }
    sound_update();
}
