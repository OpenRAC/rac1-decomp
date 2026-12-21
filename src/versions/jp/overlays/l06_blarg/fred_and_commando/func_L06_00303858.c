/* The JP version. The shared one, in src/overlays/l06_blarg/fred_and_commando.c, says what it does. */
void queue_moby_dialogue_line(Moby *moby, int which) {
    struct CountdownVars *vars;
    int id;
    int line;
    int i;
    int language = 5;
    vars = (struct CountdownVars *)moby->pvars;
    id = -1;
    switch (which) {
        case COUNTDOWN_LINE_START:
            id = vars->start_line[language];
            break;
        case COUNTDOWN_LINE_RANDOM:
            line = random_integer_below(3);
            for (i = 0; i < 4; i++) {
                if (((int *)&blarg_random_line_used)[line] == 0) {
                    ((int *)&blarg_random_line_used)[line] = 1;
                    break;
                }
                line = (line + 1) % 3;
                /* All three were used: start over. */
                if (i == 2) {
                    *(int *)&blarg_random_line_used = 0;
                    blarg_random_line_used_1 = 0;
                    blarg_random_line_used_2 = 0;
                }
            }
            id = vars->random_line[line][language];
            break;
        case COUNTDOWN_LINE_HURRY:
            id = vars->hurry_line[language];
            break;
    }
    if (id != -1)
        queued_dialogue_id = id + SPEECH_FIRST_TRACK;
}
