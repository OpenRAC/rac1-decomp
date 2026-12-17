extern Moby *D_E1_001413D0; /* Hero.moby */
extern void func_0020D6D0(void *);
/* Only in PAL v1.00, with the code of src/overlays/shared/hero_mapped_animations.c. Puts the hero on a frame of
   animation seq at once, with no blend. Unlike HeroStartSequenceInBank it does not look whether the next frame
   exists. */
void func_E1_L00_00232180(int seq, int frame) {
    Moby *p = D_E1_001413D0;

    p->frame = frame;
    p->prev_frame = frame + 1;
    p->seq = seq;
    p->prev_seq = seq;
    *(int *)&p->anim_time = 0;
    func_0020D6D0(p);
}
