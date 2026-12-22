/* Drek's Fleet (level 17): switches all mobys of a class on or off. The code after mobyutil starts here. */
#include "common.h"
#include "include_asm.h"
#include "structs/moby.h"

extern Moby *fleet_mobys MACRO_ADDR;
extern Moby *fleet_moby_array_last MACRO_ADDR;

/* Switches three things of the mobys of a class that are there: whether they update, are drawn, and can be touched.
   0 is off, 1 on, and -1 leaves it as it is. */
void set_class_mobys_flags_and_collision(int oclass, int updates, int is_drawn, int has_collision) {
    Moby *moby;
    for (moby = fleet_mobys; moby <= fleet_moby_array_last; moby++) {
        if (moby->oclass == oclass && moby->state < MOBY_GONE) {
            if (updates != -1) {
                if (updates != 0)
                    moby->flags &= ~MOBY_NO_UPDATE;
                else
                    moby->flags |= MOBY_NO_UPDATE;
            }
            if (is_drawn != -1) {
                if (is_drawn != 0) {
                    moby->visible = 1;
                    moby->flags &= ~MOBY_HIDDEN;
                } else {
                    moby->visible = 0;
                    moby->flags |= MOBY_HIDDEN;
                }
            }
            if (has_collision != -1) {
                if (has_collision != 0)
                    moby->collision = moby->pclass->collision;
                else
                    moby->collision = 0;
            }
        }
    }
}
