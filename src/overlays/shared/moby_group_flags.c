/* One function that switches a whole group of mobys on or off. Gemlik (level 13) uses it for the parts of its fighter
   jet scenes (turrets_and_fighter_jet.c), Kalebo (level 16) in gadgetron_ceo_and_env_maps.c. Starts at 0x00266060. */
#include "common.h"
#include "structs/moby.h"
#include "include_asm.h"
#include "data/level_13.h"

extern char *gemlik_mobys MACRO_ADDR;

/* The rows of a level's group table are lists of moby numbers. The last number has the bit 0x8000. */
#define GROUP_MOBY(number) ((struct Moby *)((char *)((((number) & 0x7FFF) << 8) + (int)gemlik_mobys)))

/* Switches three things of all mobys of a group that are still there: whether they are updated, whether they are drawn
   and whether they can be touched. 1 switches it on, 0 off, -1 leaves it as it is. */
void set_group_updated_drawn_solid(int group, int updated, int drawn, int solid) {
    short *list = gemlik_moby_groups[group];
    if (list) {
        short *number = list;
        do {
            struct Moby *m = GROUP_MOBY(*(unsigned short *)number);
            if (*(char *)&m->state >= 0) { /* below MOBY_GONE */
                if (updated != -1) {
                    if (updated)
                        m->flags &= ~MOBY_NO_UPDATE;
                    else
                        m->flags |= MOBY_NO_UPDATE;
                }
                if (drawn != -1) {
                    if (drawn) {
                        m->visible = 1;
                        m->flags &= ~MOBY_HIDDEN;
                    } else {
                        m->visible = 0;
                        m->flags |= MOBY_HIDDEN;
                    }
                }
                if (solid != -1) {
                    if (solid)
                        m->collision = m->pclass->collision;
                    else
                        m->collision = 0;
                }
            }
        } while (*number++ >= 0);
    }
}
