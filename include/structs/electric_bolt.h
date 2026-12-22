#ifndef STRUCTS_ELECTRIC_BOLT_H
#define STRUCTS_ELECTRIC_BOLT_H

#include "structs/vector.h"

/* A bolt of electricity: a line of points, a thinner one that winds around it, and small branches at both ends. */
#define BOLT_POINTS 20
#define BOLT_BRANCHES 4
#define BOLT_BRANCH_POINTS 5

/* The points of a branch as seen from the point before: before[i] is the point before number i + 1. */
typedef struct BranchPointsPrev {
    Vec4 before_first;
    Vec4 before[BOLT_BRANCH_POINTS - 1];
} BranchPointsPrev;

#endif /* STRUCTS_ELECTRIC_BOLT_H */
