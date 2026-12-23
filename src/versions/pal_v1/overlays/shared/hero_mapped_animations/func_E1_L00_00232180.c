extern Moby *D_E1_001413D0; /* Hero.moby */
extern void update_moby_animation_state(void *);
/* Only in the US and PAL v1.00 versions, with the code of src/overlays/shared/hero_mapped_animations.c. Puts the hero on a frame of
   animation seq at once, with no blend. Unlike set_hero_animation_frame it does not look whether the next frame
   exists. */
void func_E1_L00_00232180(int seq, int frame) {
    Moby *p = D_E1_001413D0;

    p->frame = frame;
    p->next_frame = frame + 1;
    p->seq = seq;
    p->next_seq = seq;
    *(int *)&p->anim_time = 0;
    update_moby_animation_state(p);
}
