#include "versions/us.h"
/* queue_moby_dialogue_line as the US and PAL v1.00 versions have it, with the code of
   src/overlays/l06_blarg/fred_and_commando.c. The search for a line that was not used is written another way. */
void queue_moby_dialogue_line_v1(Moby *moby, int which) {
    int id = -1;
    struct CountdownVars *vars = (struct CountdownVars *)moby->pvars;
    int line, i, next;
    char *lines;

    switch (which) {
        case COUNTDOWN_LINE_START: {
            int language = g_game_language;
            if (language != 0)
                language = language - 1;
            id = vars->start_line[language];
            break;
        }
        case COUNTDOWN_LINE_RANDOM:
            line = random_integer_below(3);
            lines = (char *)vars->random_line;
            i = 0;
            if (((int *)&blarg_random_line_used)[line] != 0)
                goto top;
            ((int *)&blarg_random_line_used)[line] = which;
            goto done;
            do {
            top:
                next = (line + 1) % 3;
                line = next;
                if (i == 2) {
                    *(int *)&blarg_random_line_used = 0;
                    blarg_random_line_used_1 = 0;
                    blarg_random_line_used_2 = 0;
                }
                i++;
                if (i >= 4)
                    goto done;
            } while (((int *)&blarg_random_line_used)[line] != 0);
            ((int *)&blarg_random_line_used)[line] = 1;
        done: {
            int language = g_game_language;
            if (language != 0)
                language = language - 1;
            id = *(int *)(lines + (line * sizeof(vars->random_line[0]) + language * sizeof(s32)));
            break;
        }
        case COUNTDOWN_LINE_HURRY: {
            int language = g_game_language;
            if (language != 0)
                language = language - 1;
            id = vars->hurry_line[language];
            break;
        }
    }
    if (id != -1)
        queued_dialogue_id = id + SPEECH_FIRST_TRACK;
}
