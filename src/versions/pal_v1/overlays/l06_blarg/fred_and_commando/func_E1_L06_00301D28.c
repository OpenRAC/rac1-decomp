#include "versions/pal_v1.h"
extern int g_game_language_v1 MACRO_ADDR;
extern int blarg_random_line_used_v1[3] SDATA(D_E1_L06_00162038);
extern int queued_dialogue_id_v1;
extern int blarg_random_line_used_1_v1 MACRO_ADDR;
extern int blarg_random_line_used_2_v1 MACRO_ADDR;
/* queue_moby_dialogue_line as the US and PAL v1.00 versions have it, with the code of
   src/overlays/l06_blarg/fred_and_commando.c. The search for a line that was not used is written another way. */
void queue_moby_dialogue_line_v1(Moby *moby, int which) {
    int id = -1;
    struct CountdownVars *vars = (struct CountdownVars *)moby->pvars;
    int line, i, next;
    char *lines;

    switch (which) {
        case COUNTDOWN_LINE_START: {
            int language = g_game_language_v1;
            if (language != 0)
                language = language - 1;
            id = vars->start_line[language];
            break;
        }
        case COUNTDOWN_LINE_RANDOM:
            line = random_integer_below(3);
            lines = (char *)vars->random_line;
            i = 0;
            if (blarg_random_line_used_v1[line] != 0)
                goto top;
            blarg_random_line_used_v1[line] = which;
            goto done;
            do {
            top:
                next = (line + 1) % 3;
                line = next;
                if (i == 2) {
                    blarg_random_line_used_v1[0] = 0;
                    blarg_random_line_used_1_v1 = 0;
                    blarg_random_line_used_2_v1 = 0;
                }
                i++;
                if (i >= 4)
                    goto done;
            } while (blarg_random_line_used_v1[line] != 0);
            blarg_random_line_used_v1[line] = 1;
        done: {
            int language = g_game_language_v1;
            if (language != 0)
                language = language - 1;
            id = *(int *)(lines + (line * sizeof(vars->random_line[0]) + language * sizeof(s32)));
            break;
        }
        case COUNTDOWN_LINE_HURRY: {
            int language = g_game_language_v1;
            if (language != 0)
                language = language - 1;
            id = vars->hurry_line[language];
            break;
        }
    }
    if (id != -1)
        queued_dialogue_id_v1 = id + SPEECH_FIRST_TRACK;
}
