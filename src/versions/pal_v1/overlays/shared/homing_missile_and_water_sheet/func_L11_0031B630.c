/* The PAL v1.00 version. The shared one, in src/overlays/shared/homing_missile_and_water_sheet.c, says what it does. */
void update_moby_hit_stats_and_state(Moby *m) {
    BlargShipVars *vars = (BlargShipVars *)m->pvars;
    HitMessage *message = (HitMessage *)MobyGetHitMessage(m, HIT_SHIP_MASK, 0);
    Hero *hero;
    m->hit_slot = 255;
    hero = &g_hero;
    if (hero->state.current != HERO_STATE_RIDE) {
        m->flags &= ~MOBY_IS_TARGET;
    } else {
        m->flags |= MOBY_IS_TARGET;
    }
    if (message != 0) {
        MoveUsage *records = help_records;
        int new_state;
        int state;
        /* BUG: this is the number of the message, not its row in help_records, and far behind the end of them. */
        COUNT_USE(records[HELP_JET_MISSILES])
        if (g_current_level_index == LEVEL_POKITARU && message->source != 0 &&
            ((Moby *)message->source)->oclass == MOBY_CLASS_VISIBOMB_MISSILE) {
            if (++skill_point_18_kill_count >= 3 && gSkillPoints[SKILL_POINT_BLARG_SHIPS] == 0) {
                gSkillPoints[SKILL_POINT_BLARG_SHIPS] = 1;
                allocate_voice_for_bank_entry(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
        if (vars->hunter != 0) {
            new_state = BLARG_SHIP_HUNTER_HIT;
            state = m->state;
        } else {
            state = m->state;
            new_state = BLARG_SHIP_SHOT_DOWN;
        }
        if (state != new_state) {
            m->state = new_state;
            BLEND_TO(m, 1, 10)
        }
    } else if (m->state == BLARG_SHIP_HUNTS) {
        Hero *pilot = &g_hero;
        if (pilot->state.current != HERO_STATE_RIDE) {
            m->state = BLARG_SHIP_WAITS;
            m->collision = 0;
            m->flags |= MOBY_HIDDEN;
        }
        if (coll_sphere(1.0f, &m->pos, 0, m)) {
            m->state = BLARG_SHIP_HUNTER_HIT;
            BLEND_TO(m, 1, 10)
        }
    }
}
