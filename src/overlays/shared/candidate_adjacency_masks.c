/* The strongest of the hits on a moby that has parts, and which points of a path an enemy can go to in a straight line.
   Starts at 0x0028AA68 (was mobyutil_0028AA68.c). */
#include "common.h"
#include "include_asm.h"
#include "data/level_05.h"
#include "structs/hit_message.h"
#include "structs/path.h"
#include "overlays/shared/moby_path_and_manipulators.h"

/* The hit with the most damage of up to four, each of which can be 0. Of two that are the same the later one wins. A
   tank asks this for itself and its two tracks. */
HitMessage *get_strongest_hit(HitMessage *a, HitMessage *b, HitMessage *c, HitMessage *d) {
    HitMessage *best = a;

    /* KEPT: the jumps, or the bytes change. */
    if (best == 0) {
        goto none;
    }
    if (b != 0 && !(best->damage > b->damage)) {
        best = b;
    }
check_c:
    if (c != 0 && !(best->damage > c->damage)) {
        best = c;
    }
check_d:
    if (d != 0 && !(best->damage > d->damage)) {
        best = d;
    }
    return best;

none:
    if (b != 0) {
        best = b;
        goto check_c;
    }
    if (c != 0) {
        best = c;
        goto check_d;
    }
    return d;
}
/* This is not a function: it is the end of the code above. */
INCLUDE_ASM("asm/overlays", func_L05_0028AADC);

/* Finds for each two points of a path if an enemy can go from one to the other in a straight line, so without crossing
   one of the `wall_count` paths that are walls. w of a point then has a bit for each point that it can go to. */
void find_straight_ways_between_path_points(int *walls, int wall_count, int path_number) {
    LevelPath *path = (LevelPath *)rilgar_paths[path_number];
    int i, j, k, crosses;
    {
        int point;
        for (point = 0; point < path->count; point++) {
            ((Vec4 *)path->points)[point].i[3] = 0;
        }
    }
    for (i = 0; i < path->count; i++) {
        for (j = i + 1; j < path->count; j++) {
            crosses = 0;
            for (k = 0; k < wall_count; k++) {
                if (line_crosses_path(walls[k], (char *)&path->points[i], (char *)&path->points[j]) != 0) {
                    crosses = 1;
                    break;
                }
            }
            if (crosses == 0) {
                int *from = (int *)&path->points[i];
                int *to = (int *)&path->points[j];
                from[3] |= 1 << j;
                to[3] |= 1 << i;
            }
        }
    }
}
