#ifndef OVERLAYS_SHARED_TRIGGER_SWITCHES_AND_HOVERBOARD_H
#define OVERLAYS_SHARED_TRIGGER_SWITCHES_AND_HOVERBOARD_H

/* Functions defined in src/overlays/shared/trigger_switches_and_hoverboard.c. */

#include "common.h"

struct Camera;
struct Moby;

extern int func_L05_0031AB08(struct Moby *);
extern struct Moby *func_L05_0031AAA8(struct Moby *, int);
extern void func_L05_00308468(struct Moby *);
extern void func_L05_0031AC50(struct Moby *);
extern void attach_big_head_cheat_manipulator(struct Moby *);
extern struct Moby *create_rocket_1475_moby(struct Moby *, void *, struct Moby *, float, float);
extern void func_L05_00319B58(struct Moby *, struct Moby *, void *, void *, int);
extern void func_L05_0031ABA0(struct Moby *);
extern void func_L05_0032ABF0(struct Camera *);
extern void func_L05_0031AA20(struct Moby *);
extern void func_L05_0031ADF8(struct Moby *);

#endif /* OVERLAYS_SHARED_TRIGGER_SWITCHES_AND_HOVERBOARD_H */
