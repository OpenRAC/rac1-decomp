#ifndef GAME_MOBY_MOBYFUNC_H
#define GAME_MOBY_MOBYFUNC_H

/* Functions defined in src/game/moby/mobyfunc.c. */

#include "common.h"

extern void AttachManipulator(void *, int, void *);
extern void *CreateMoby(int);
extern void DeleteMoby(void *);
extern void DetachManipulator(void *, void *);
extern void DrawMobyList(int, int);
extern void DrawMobys(void);
extern void DrawMobysCleanUp(void);
extern void DrawMobysSetup(void);
extern void InitMobyClassDists(void);
extern void InitMobyInstance(void *, int);
extern float get_moby_anim_frame(void *);
extern void get_moby_joint_matrix_in_level(void *, int, void *);
extern void PatchMobyGifs(void);
extern void RestoreMobyClassDists(void);
extern void StashMobyClassDists(void);
extern int find_moby_blend_slot(int);
extern void set_moby_light(void *moby, int color, int light, int second_light, int second_amount);
extern void free_moby_blend_slots(void);
extern void get_moby_joint_places(void *, int, void *, void *);
extern void update_moby_animation_state(void *);
extern void update_shadow_direction(void);

#endif /* GAME_MOBY_MOBYFUNC_H */
