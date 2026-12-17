/* The JP version. The shared one, in src/overlays/shared/hero_idle_and_animation.c, says what it does. */
void scan_hero_input_sequences(void) {
    Hero *g;
    int s;
    int i;
    if (challenge_mode == 0 && challenge_mode_count == 0)
        return;
    g = (Hero *)VIA_BASE(g_hero);
    s = 0;
    if (g->state_timer == scale_ticks(15)) {
        if (g->state.control_mode == HERO_MODE_JUMP) {
            int b = g->state.current;
            if (b == HERO_STATE_HIGH_JUMP) {
                int c = g->high_jump_dir;
                if (c == 0) {
                    s = 1;
                    if (gCheats[CHEAT_MIRRORED_LEVELS])
                        s = 2;
                } else if (c == 1) {
                    s = 2;
                    if (gCheats[CHEAT_MIRRORED_LEVELS])
                        s = 1;
                } else if (c == 3) {
                    s = 3;
                }
            } else if (b == HERO_STATE_WALL_JUMP) {
                s = 9;
            } else if (b == HERO_STATE_PACK_JUMP) {
                s = 10;
            } else if (b == HERO_STATE_DOUBLE_JUMP) {
                s = 5;
            }
        } else if (g->state.control_mode == HERO_MODE_ATTACK) {
            int b = g->state.current;
            if (b == HERO_STATE_WRENCH_SLAM) {
                s = 6;
            } else if (b == HERO_STATE_WRENCH_COMBO) {
                s = g->attack_record + 0xC;
            } else if (b == HERO_STATE_CROUCH_SWING) {
                s = 4;
            }
        } else if (g->state.current == HERO_STATE_RISE_THEN_FALL_WITH_AIRBORNE_HIT_QUERY) {
            s = 11;
        }
    } else if (g->state_timer == scale_ticks(60)) {
        if (g->state.current == HERO_STATE_CROUCH) {
            s = 7;
        } else if (g->state.current == HERO_STATE_PACK_GLIDE) {
            s = 8;
        }
    }
    if (s == 0)
        return;
    {
        Hero *q = (Hero *)VIA_BASE(g_hero);
        unsigned char *b0 = q->cheat_moves;
        b0[q->cheat_moves_index] = s;
        q->cheat_moves_index += 1;
        for (i = 0; i < 12; i++) {
            Hero *g2 = (Hero *)VIA_BASE(g_hero);
            unsigned char *b = g2->cheat_moves;
            int n = 0;
            int j;
            int k;
            while (cheat_input_sequences[i][n] != 0)
                n++;
            if (n == 0)
                continue;
            k = g2->cheat_moves_index - n;
            if (k < 0)
                k += 16;
            for (j = 0; j < n; j++) {
                if (*(unsigned char *)(k + (int)b) != cheat_input_sequences[i][j]) {
                    j = -1;
                    break;
                }
                k++;
                if (k >= 16)
                    k -= 16;
            }
            if (j == n) {
                int t = gCheats[i] == 0;
                selector_available[i] = 1;
                gCheats[i] = t;
                queue_dialogue_message(t ? TEXT_CHEAT_ENABLED : TEXT_CHEAT_DISABLED, -1);
                break;
            }
        }
    }
    {
        Hero *r = (Hero *)VIA_BASE(g_hero);
        if (r->cheat_moves_index >= 16)
            r->cheat_moves_index = 0;
    }
}
