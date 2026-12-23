extern Moby *g_hero_moby;
extern void update_moby_animation_state(void *);
/* Only in the US and PAL v1.00 versions, with the code of src/overlays/shared/hero_mapped_animations.c. Puts the hero on a frame of
   animation seq at once, with no blend. Unlike set_hero_animation_frame it does not look whether the next frame
   exists. */
void func_U_L00_002325A0(int seq, int frame) {
    Moby *p = g_hero_moby;

    p->frame = frame;
    p->next_frame = frame + 1;
    p->seq = seq;
    p->next_seq = seq;
    *(int *)&p->anim_time = 0;
    update_moby_animation_state(p);
}
