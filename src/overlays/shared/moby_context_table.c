/* What a moby of a level remembers after the hero has gone away: the level keeps some bytes of it in a table.
   Starts at 0x0029C2A0 (was pause_0029C2A0.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/moby.h"

extern void copy_memory_by_alignment(int, void *, int); /* to, from, count */

/* Some bytes of a moby. */
typedef struct SavedMobyBytes {
    int offset; /* 0x00 where they are, in its record or its pvars */
    int bytes; /* 0x04 up to four */
    unsigned short size; /* 0x08 */
    short place; /* 0x0A IN_... */
    short save_id; /* 0x0C of the moby */
    short oclass; /* 0x0E */
} SavedMobyBytes;

typedef struct SavedMobyTable {
    int count;
    SavedMobyBytes entries[1];
} SavedMobyTable;

/* SavedMobyBytes.place. */
#define IN_MOBY 1
#define IN_PVARS 2

/* Keeps `size` bytes (1, 2 or 4) at `from`, a place in the record of a moby or in its pvars. When the table has these
   bytes already, it takes their new value; else it gets a new entry. Nothing looks whether the table is full. */
void save_moby_bytes(char *from, int size, Moby *moby, int place, SavedMobyTable *table) {
    short save_id = moby->save_id;
    short oclass = moby->oclass;
    short offset;
    int i;
    SavedMobyBytes *old;
    SavedMobyBytes *added;
    if (place == IN_MOBY) {
        offset = from - (char *)moby;
    } else {
        offset = (int)from - *(unsigned short *)&moby->pvars; /* KEPT: a short is enough for the difference */
    }
    for (i = 0; i < table->count; i++) {
        old = &table->entries[i];
        if (old->offset == offset && old->size == size && save_id == old->save_id && oclass == old->oclass) {
            place = old->place;
            if (place) {
                copy_memory_by_alignment((int)&old->bytes, from, size);
                return;
            }
        }
    }
    added = &table->entries[table->count];
    table->count = table->count + 1;
    added->offset = offset;
    copy_memory_by_alignment((int)&added->bytes, from, size);
    added->size = size;
    added->place = place;
    added->save_id = save_id;
    added->oclass = oclass;
}
