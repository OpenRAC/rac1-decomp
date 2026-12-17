/* The PAL v1.00 version. The shared one, in src/overlays/l08_batalia/commando_deserter_and_effects.c,
   says what it does. */
void GroupClearUpdate(Moby *m) {
    extern unsigned char special_items_base[];
    extern char ApproachValue_b[] __asm__("func_00214D28");
    struct HeightFollowerVars *d = (struct HeightFollowerVars *)m->pvars;
    Moby *o;
    int i;
    unsigned char *g2;
    switch (m->state) {
        case 0:
            d->base_z = m->pos.z;
            m->state = 1;
            break;
        case 1: {
            extern short batalia_mobys;
            i = d->driver;
            if (i < 0)
                break;
            o = (char *)((i << 8) + *(int *)&batalia_mobys);
        }
            if (o->oclass == MOBY_CLASS_TRESSPASSER_PAD || o->oclass == 575) {
                if (o->state != 4)
                    break;
                g2 = VIA_BASE(gSpecialItems);
                g2[53] = 1;
                Moby_PlaySound_r(0, 0, m);
                m->state = 2;
            } else {
                ((void (*)(char *, float, float))(void *)ApproachValue_b)(
                    (char *)m + 24, (d->top_z - d->base_z) * *((float *)o->pvars) + d->base_z, g_frame_time_r * 10.0f);
            }
            break;
        case 2:
            ((void (*)(char *, float, float))(void *)ApproachValue_b)((char *)m + 24, d->top_z, g_frame_time_r * 10.0f);
            break;
    }
}
