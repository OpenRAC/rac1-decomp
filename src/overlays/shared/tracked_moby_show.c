/* Shows the hero's ship again. Starts at 0x002A3680 (was space_002A3680.c). */
#include "common.h"
#include "structs/moby.h"
#include "include_asm.h"
#include "structs/space_flight.h"

extern SpaceFlight level_render_state;

/* The hero's ship in the level is there again: it can be seen, moves and is solid. hide_hero_ship takes
   it away for a scene. */
void show_hero_ship(void) {
    if (level_render_state.ship != 0) {
        Moby *ship;
        level_render_state.ship->flags &= ~(MOBY_HIDDEN | MOBY_NO_UPDATE);
        ship = level_render_state.ship;
        ship->collision = ship->pclass->collision;
    }
}
