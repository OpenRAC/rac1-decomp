extern int D_E1_L15_0015ED84 MACRO_ADDR;
extern int D_E1_0015F5A4 MACRO_ADDR;
extern Moby *D_E1_L15_0015FF58 MACRO_ADDR;
extern Moby *pads_gp SDATA(D_E1_L15_0015FF58);
extern int D_E1_L15_0015F574 SDATA(D_E1_L15_0015F574);
/* The PAL v1.00 version. The shared one, in src/overlays/shared/electric_water.c, says what it does. */
void giant_clank_pad_update(Moby *m) {
    GiantClankPadVars *vars = (GiantClankPadVars *)m->pvars;
    Moby *giant;
    Moby *hidden;
    int next_state;
    MobyClass *class;
    unsigned char *mission;
    unsigned char *missions;
    float pos[4];
    float ground;
    int state;
    int number;
    int mode;
    int level;

    state = m->state;
    switch (state) {
        case GIANT_PAD_STARTS:
            number = vars->giant;
            if (number == -1) {
                DeleteMoby(m);
                return;
            }
            hidden = &pads_gp[number];
            hidden->flags = hidden->flags | MOBY_HIDDEN;
            hidden->collision = 0;
            hidden->visible = 0;
            if (D_E1_L15_0015ED84 != LEVEL_VELDIN2 ||
                (missions = saved_mission_state, mission = missions + m->mission, mission[LEVEL_VELDIN2 * 16] != 255)) {
                next_state = GIANT_PAD_WAITS;
                m->state = next_state;
            } else {
                next_state = GIANT_PAD_IS_USED;
                m->state = next_state;
            }
            vars->unk_68 = -1;
            return;
        case GIANT_PAD_WAITS:
            m->state = GIANT_PAD_IS_ON;
            return;
        case GIANT_PAD_IS_ON:
            if (g_hero_r.ground_moby != m)
                break;
            if (g_hero_r.air_frames.s != 0)
                break;
            /* KEPT: `state` is 2 here: GAME_MODE_CUTSCENE, and below HERO_AS_GIANT_CLANK */
            if (D_E1_0015F5A4 == state)
                break;
            if (g_hero_r.state.current == HERO_STATE_VISIBOMB)
                break;
            mode = g_hero_r.vehicle_mode;
            if (mode == HERO_AS_RATCHET) {
                try_set_help_message(PROMPT_GIANT_PAD, TEXT_ASK_BECOME_GIANT);
            } else if (mode == state) {
                if (D_E1_L15_0015ED84 != LEVEL_VELDIN2)
                    try_set_help_message(PROMPT_GIANT_PAD, TEXT_ASK_BECOME_SMALL);
            }
            if ((g_controller_state.pressed & PAD_TRIANGLE) == 0)
                return;
            if (D_E1_L15_0015F574 != PROMPT_GIANT_PAD)
                return;
            if (g_hero_r.vehicle_mode == HERO_AS_GIANT_CLANK && (level = D_E1_L15_0015ED84) == LEVEL_QUARTU) {
                giant = D_E1_L15_0015FF58;
                giant += vars->giant;
                giant->flags = giant->flags | MOBY_HIDDEN;
                giant->collision = 0;
                giant->visible = 0;
                restore_saved_hero_moby_and_clear_vehicle_mode();
                MobySetAnimation(giant, 0, 0);
                if (D_E1_L15_0015ED84 == level) {
                    start_scene(9);
                    request_music_track(0, 5);
                }
                return;
            }
            if (g_hero_r.vehicle_mode != HERO_AS_RATCHET)
                return;

            giant = D_E1_L15_0015FF58;
            giant += vars->giant;
            *(Quad128 *)pos = *(Quad128 *)&m->pos;
            ground = probe_ground_height(pos, 0, 0.5f);
            pos[2] = ground + 0.1f;
            place_hero(pos, &m->rot, HERO_STATE_IDLE, 1);
            class = giant->pclass;
            giant->collision = class->collision;
            giant->visible = 1;
            giant->flags = giant->flags & (0xFFFF & ~MOBY_HIDDEN);
            enter_hero_vehicle_mode(HERO_AS_GIANT_CLANK, HERO_STATE_GIANT_CLANK_IDLE, (char *)giant);
            if (D_E1_L15_0015ED84 == LEVEL_QUARTU) {
                start_scene(8);
                *(Quad128 *)g_hero_r.saved_pos_rot = *(Quad128 *)&g_hero_r.motion.pos;
                *(Quad128 *)(g_hero_r.saved_pos_rot + 16) = *(Quad128 *)&g_hero_r.motion.rot;
                request_music_track(2, 4);
                return;
            }
            if (D_E1_L15_0015ED84 == LEVEL_VELDIN2) {
                start_scene(6);
                *(Quad128 *)g_hero_r.saved_pos_rot = *(Quad128 *)&g_hero_r.motion.pos;
                *(Quad128 *)(g_hero_r.saved_pos_rot + 16) = *(Quad128 *)&g_hero_r.motion.rot;
                m->state = GIANT_PAD_IS_USED;
            }
            return;
        default:
            return;
    }
    vars->unk_68 = -1;
}
