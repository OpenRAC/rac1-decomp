/* Turns mobys of Gemlik Base (level 13) on and off by class, when the hero gets into the jet and out of it
   (turrets_and_fighter_jet.c). By group: set_group_updated_drawn_solid in overlays/shared/moby_group_flags.c. Starts at
   0x00266128 (was mobyutil_00266128.c). */
#include "common.h"
#include "structs/moby.h"
#include "overlays/l13_gemlik/moby_group_switches.h"
#include "include_asm.h"

extern Moby *gemlik_mobys MACRO_ADDR;
extern Moby *l13_moby_scan_inclusive_end MACRO_ADDR; /* the last one */

/* The slot of a moby is in use: MOBY_DELETED, MOBY_FREE and 255 are below 0 as an s8. */
#define IS_IN_USE(moby) (*(s8 *)&(moby)->state >= 0)

/* Gives all mobys of a class this Moby.state. */
void set_state_of_class(int a_class, int state) {
    Moby *moby = gemlik_mobys;
    if ((unsigned long)l13_moby_scan_inclusive_end >= (unsigned long)moby) {
        do {
            if (moby->oclass == a_class) {
                if (IS_IN_USE(moby)) {
                    moby->state = state;
                }
            }
            moby++;
        } while ((unsigned long)l13_moby_scan_inclusive_end >= (unsigned long)moby);
    }
}

/* Switches all mobys of the classes in the list, which ends with 0. Each of the three is 1 for on, 0 for off and -1 to
   leave it as it is. */
void switch_base_classes(short *classes, int updates, int shows, int collides) {
    Moby *moby;
    for (moby = gemlik_mobys; moby <= l13_moby_scan_inclusive_end; moby++) {
        int i;
        for (i = 0; classes[i] != 0 && classes[i] < 2048 && i < 224; i++) {
            if (moby->oclass == classes[i] && IS_IN_USE(moby)) {
                u16 flags;
                if (updates != -1) {
                    flags = moby->flags;
                    if (updates != 0) {
                        flags &= 0xFFFF & ~MOBY_NO_UPDATE;
                    } else {
                        flags |= MOBY_NO_UPDATE;
                    }
                    moby->flags = flags;
                }
                if (shows != -1) {
                    flags = moby->flags;
                    if (shows != 0) {
                        moby->visible = 1;
                        flags &= 0xFFFF & ~MOBY_HIDDEN;
                    } else {
                        moby->visible = 0;
                        flags |= MOBY_HIDDEN;
                    }
                    moby->flags = flags;
                }
                if (collides != -1) {
                    if (collides != 0) {
                        moby->collision = moby->pclass->collision;
                    } else {
                        moby->collision = 0;
                    }
                }
            }
        }
    }
}
