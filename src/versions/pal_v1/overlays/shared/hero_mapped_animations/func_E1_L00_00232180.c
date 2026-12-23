#include "versions/pal_v1.h"
extern Moby *g_hero_moby_v1; /* Hero.moby */
extern void update_moby_animation_state(void *);
/* Only in the US and PAL v1.00 versions. Puts the hero on a frame of animation seq at once, with no blend. Unlike
   set_hero_animation_frame it does not look whether the next frame exists. */
void snap_hero_to_animation_frame(int seq, int frame) {
    Moby *p = g_hero_moby_v1;

    p->frame = frame;
    p->next_frame = frame + 1;
    p->seq = seq;
    p->next_seq = seq;
    *(int *)&p->anim_time = 0;
    update_moby_animation_state(p);
}
