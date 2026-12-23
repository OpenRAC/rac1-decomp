extern int D_E1_L06_0015ED88 MACRO_ADDR;
extern int D_E1_L06_00162038[3] SDATA(D_E1_L06_00162038);
extern int D_E1_L06_001516EC;
extern int D_E1_L06_0016203C MACRO_ADDR;
extern int D_E1_L06_00162040 MACRO_ADDR;
/* queue_moby_dialogue_line as the US and PAL v1.00 versions have it, with the code of
   src/overlays/l06_blarg/fred_and_commando.c. The search for a line that was not used is written another way. */
void func_E1_L06_00301D28(Moby *moby, int which) {
    int id = -1;
    struct CountdownVars *vars = (struct CountdownVars *)moby->pvars;
    int line, i, next;
    char *lines;

    switch (which) {
        case COUNTDOWN_LINE_START: {
            int language = D_E1_L06_0015ED88;
            if (language != 0)
                language = language - 1;
            id = vars->start_line[language];
            break;
        }
        case COUNTDOWN_LINE_RANDOM:
            line = random_integer_below(3);
            lines = (char *)vars->random_line;
            i = 0;
            if (D_E1_L06_00162038[line] != 0)
                goto top;
            D_E1_L06_00162038[line] = which;
            goto done;
            do {
            top:
                next = (line + 1) % 3;
                line = next;
                if (i == 2) {
                    D_E1_L06_00162038[0] = 0;
                    D_E1_L06_0016203C = 0;
                    D_E1_L06_00162040 = 0;
                }
                i++;
                if (i >= 4)
                    goto done;
            } while (D_E1_L06_00162038[line] != 0);
            D_E1_L06_00162038[line] = 1;
        done: {
            int language = D_E1_L06_0015ED88;
            if (language != 0)
                language = language - 1;
            id = *(int *)(lines + (line * sizeof(vars->random_line[0]) + language * sizeof(s32)));
            break;
        }
        case COUNTDOWN_LINE_HURRY: {
            int language = D_E1_L06_0015ED88;
            if (language != 0)
                language = language - 1;
            id = vars->hurry_line[language];
            break;
        }
    }
    if (id != -1)
        D_E1_L06_001516EC = id + SPEECH_FIRST_TRACK;
}
