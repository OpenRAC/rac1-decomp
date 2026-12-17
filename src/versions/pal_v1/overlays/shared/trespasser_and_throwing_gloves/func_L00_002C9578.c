/* The PAL v1.00 version. The shared one, in src/overlays/shared/trespasser_and_throwing_gloves.c, says what it does. */
char *spawn_glove_of_doom_held_moby(int a0, char *pos, char *vec) {
    char *m = CreateMoby_m(230);
    struct GloveHeldVars *d;
    struct Hero *g;

    if (m != 0) {
        d = (struct GloveHeldVars *)((Moby *)m)->pvars;
        ((Moby *)m)->update_dist = 255;
        ((Moby *)m)->draw_dist = 255;
        ((struct Moby *)m)->visible = 1;
        ((struct Moby *)m)->state = 0;
        qcopy(&((struct Moby *)m)->pos, pos);
        qcopy(&d->velocity, vec);
        d->owner = a0;
        d->state = 0;
        d->timer = 0;
        ((Moby *)m)->scale = *(float *)(*(char **)&((struct Moby *)m)->pclass + 0x24) * 0.01f;
        g = (struct Hero *)g_hero;
        if (g->hide_hero != 0 || g->hide_item != 0) {
            ((Moby *)m)->flags |= 0x41;
        }
    }
    return m;
}
