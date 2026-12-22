/* What a moby of a level keeps after the hero dies: some bytes of it, in a table (MobyStates).
   Starts at 0x0029C2A0 (was pause_0029C2A0.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/checkpoint.h"
#include "structs/moby.h"

extern void copy_memory_by_alignment(int, void *, int); /* to, from, count */

/* MobyStateEntry.in_moby. */
#define IN_MOBY 1
#define IN_PVARS 2

/* Keeps `size` bytes (1, 2 or 4) at `from`, a place in the record of a moby or in its pvars. When the table has these
   bytes already, it takes their new value; else it gets a new entry. Nothing looks whether the table is full. */
void save_moby_bytes(char *from, int size, Moby *moby, int place, MobyStates *table) {
    short save_id = moby->save_id;
    short oclass = moby->oclass;
    short offset;
    int i;
    MobyStateEntry *old;
    MobyStateEntry *added;
    if (place == IN_MOBY) {
        offset = from - (char *)moby;
    } else {
        offset = (int)from - *(unsigned short *)&moby->pvars; /* KEPT: a short is enough for the difference */
    }
    for (i = 0; i < table->count; i++) {
        old = &table->entries[i];
        if (old->offset == offset && old->size == size && save_id == old->save_id && oclass == old->oclass) {
            place = old->in_moby;
            if (place) {
                copy_memory_by_alignment((int)&old->value, from, size);
                return;
            }
        }
    }
    added = &table->entries[table->count];
    table->count = table->count + 1;
    added->offset = offset;
    copy_memory_by_alignment((int)&added->value, from, size);
    added->size = size;
    added->in_moby = place;
    added->save_id = save_id;
    added->oclass = oclass;
}
