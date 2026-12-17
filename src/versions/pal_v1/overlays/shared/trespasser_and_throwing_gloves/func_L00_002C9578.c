/* The PAL v1.00 version. The shared one, in src/overlays/shared/trespasser_and_throwing_gloves.c, says what it does. */
Moby *spawn_glove_of_doom_held_moby(Moby *owner, Vec4 *pos, Vec4 *velocity) {
    Moby *m = (Moby *)CreateMoby(MOBY_CLASS_BOMB_230);
    DoomBallVars *vars;
    Hero *hero;

    if (m != 0) {
        vars = (DoomBallVars *)m->pvars;
        m->update_dist = 255;
        m->draw_dist = 255;
        m->visible = 1;
        m->state = DOOM_BALL_STARTS;
        qcopy(&m->pos, pos);
        qcopy(&vars->velocity, velocity);
        vars->owner = owner;
        vars->spark_timer = 0;
        vars->timer = 0;
        m->scale = m->pclass->scale * 0.01f;
        hero = &g_hero;
        if (hero->hide_hero != 0 || hero->hide_item != 0) {
            m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        }
    }
    return m;
}
