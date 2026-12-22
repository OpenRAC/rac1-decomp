/* The Blarg that flies a helicopter (class BLARG_COMMANDER, 1371), on Hoven and Quartu. The helicopter makes it and
   moves it; its code is in water_grid_and_troopers.c and gates_helicopters_ultramechs.c. When the helicopter is
   destroyed, the pilot is thrown out, turns over in the air and bursts where it lands. Also here: shiny textured
   objects of Hoven and Oltanis, and the big head cheat of three levels. Starts at 0x002BD3D0. */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "game/render/draw.h"
#include "asm_functions/level_01.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/sound.h"
#include "game/render/vuchain.h"
#include "asm_functions/level_12.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/cheat.h"
#include "structs/gs_packet.h"
#include "structs/hit_message.h"
#include "structs/cutscene.h"
#include "structs/knockback.h"
#include "structs/manipulator.h"
#include "structs/target_info.h"
#include "enums/game_mode.h"

/* Moby.pvars of the pilot */
typedef struct BlargPilotVars {
    MobyBlocks blocks; /* 0x00: only `knockback` is set */
    Knockback knockback; /* 0x20 */
} BlargPilotVars;

#define PILOT_ANIM_THROWN 1

/* An object that draw_textured_effect_list draws. */
typedef struct TexturedObject {
    Vec4 sphere; /* 0x00: around it, w is the radius */
    s32 places; /* 0x10: of its corners */
    s32 texture_places; /* 0x14 */
    s32 normals; /* 0x18: of its corners */
    s32 count; /* 0x1C: of corners */
} TexturedObject;

#define TEXTURED_OBJECT_RANGE 256.0f
#define TEXTURED_OBJECT_COLOR 0x80808080 /* grey at half strength: the texture as it is */
#define TEXTURED_OBJECT_MAX_CORNERS 180 /* so many colours are filled in */

extern int *l12_render_packet_cursor MACRO_ADDR;
extern char textured_effect_gs_state_packet[];

/* Draws the objects of a list that are in view and near, each with its texture and a second one that shows what is
   around as a mirror would (assumed from the name of compute_reflection_env_uvs). */
void draw_textured_effect_list(void *objects, int count, int texture, int mirror_texture) {
    TexturedObject *object = objects;
    int i;
    int *color;
    int in_view;
    VU1_addGSregister(GS_REG_TEX0, texture);
    VU1_addGSregister(GS_REG_TEX0_2, mirror_texture);
    l12_render_packet_cursor[0] = DMA_REF(9);
    l12_render_packet_cursor[1] = (int)textured_effect_gs_state_packet;
    l12_render_packet_cursor[2] = 0;
    l12_render_packet_cursor[3] = VIF_DIRECT(9);
    l12_render_packet_cursor += 4;
    queue_strip_vu_state();
    color = (int *)SCRATCHPAD;
    for (i = TEXTURED_OBJECT_MAX_CORNERS - 1; i >= 0; i--) {
        *color++ = TEXTURED_OBJECT_COLOR;
    }
    if (count > 0) {
        for (i = count; i != 0; i--) {
            in_view = FastBSphereCheck(object, TEXTURED_OBJECT_RANGE); /* 0: seen, but to be cut off, -1: not seen */
            if (in_view != -1) {
                compute_reflection_env_uvs(object->count, object->places, object->normals, (SCRATCHPAD + 0x1000));
                emit_textured_strip_packet(object->count, object->places, SCRATCHPAD, object->texture_places,
                                           (SCRATCHPAD + 0x1000), in_view == 0);
            }
            object++;
        }
    }
}

extern int hoven_game_mode MACRO_ADDR;
extern unsigned char gCheats[] MACRO_ADDR;
extern CutsceneState hoven_cutscene_state;
extern unsigned char hoven_big_head_manipulator[];

/* The cheat for big heads, in a cutscene: makes the head (joint 1) of the actor that stands in for a character bigger.
   The actor is found by the class of the character. There is one manipulator, so one head at a time. */
void apply_npc_big_head_cheat(Moby *npc) {
    int i;
    if (hoven_game_mode == GAME_MODE_CUTSCENE && gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        for (i = 0; i < hoven_cutscene_state.moby_count; i++) {
            Moby *actor = hoven_cutscene_state.mobys[i];
            if (actor->oclass == npc->oclass) {
                Manip *head = (Manip *)hoven_big_head_manipulator;
                if (head->attached == 0) {
                    AttachManipulator((char *)actor, 1, head);
                    head->scale.f[0] = 2.75f;
                    head->scale.f[1] = 2.75f;
                    head->scale.f[2] = 2.75f;
                }
            }
        }
    }
}

extern void draw_textured_effect_list(void *, int, int, int);
extern char level_12_effect_entries[];

/* Draws the 47 shiny objects of Hoven. */
void draw_level_12_effects(void) {
    draw_textured_effect_list(level_12_effect_entries, 47, GetEffectTex(44), GetEffectTex(45));
}
typedef int u128_8670 __attribute__((mode(TI)));

/* Makes the pilot of a helicopter, at the place of the helicopter.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_vendor_00308670.c, FUN_L12_00308670. */
char *spawn_blarg_commander(Moby *helicopter) {
    Moby *m = (unsigned char *)CreateMoby(MOBY_CLASS_BLARG_COMMANDER);
    if (m != 0) {
        BlargPilotVars *vars = (BlargPilotVars *)m->pvars;
        m->update_dist = 255;
        m->draw_dist = 127;
        m->visible = 1;
        m->state = 0;
        *(u128_8670 *)&m->pos = *(u128_8670 *)&helicopter->pos;
        *(u128_8670 *)&m->rot = *(u128_8670 *)&helicopter->rot;
        m->parent = helicopter;
        FastMemZero16(&vars->blocks, sizeof(MobyBlocks));
        vars->blocks.knockback = &vars->knockback;
        moby_build_matrix(m);
    }
    return (char *)m;
}
extern float g_frame_time_sq MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;

extern int truncate_float_to_s32(float);

extern void InitKnockback_v(float, void *, void *, int, int, int) __asm__("func_L00_0025D5B0");

#define PILOT_BALL_RADIUS 0.7f /* also how far its middle is above Moby.pos */
#define PILOT_GRAVITY 40.0f /* per second per second */
#define PILOT_DRAG 100.0f /* the same, on its way over the ground */
#define PILOT_THROW_HEIGHT 1.0f
#define PILOT_THROW_DISTANCE 3.0f

/* Throws the pilot out of its helicopter, away from where it faces: 2 up and about 7 over the ground, if no wall is in
   the way. One time in three it screams (assumed). `helicopter` is not used.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/vendor/00308670.c, FUN_L12_00308708. */
void start_blarg_commander_knockback(void *helicopter, struct Moby *m) {
    BlargPilotVars *vars = (BlargPilotVars *)m->pvars;
    float push[4];
    float yaw;
    float rise, rise_again;
    float gravity;
    float per_frame;

    if (random_integer_below(3) == 0) {
        Moby_PlaySound(1, 32, m);
    }
    vars->knockback.height = PILOT_BALL_RADIUS;
    vars->knockback.radius = truncate_float_to_s32(PILOT_BALL_RADIUS * 1024.0f);
    vars->knockback.end_speed = 0.0f;
    m->update_dist = 255;
    m->flags &= ~(MOBY_NO_UPDATE | MOBY_NO_BOUNDS);
    yaw = FastAddRots(m->rot.z, DEG(180));
    push[0] = FastCos(yaw);
    push[1] = FastSin(yaw);
    push[2] = 1.0f;
    push[3] = HIT_PUSH_MARK;
    per_frame = g_frame_time_sq;
    vars->knockback.gravity = per_frame * PILOT_GRAVITY;
    vars->knockback.drag = per_frame * PILOT_DRAG;
    /* The rise gets it to twice PILOT_THROW_HEIGHT. Twice the rise, over the gravity, is the time in the air. The speed
       is the distance in that time, and half of what the drag takes off on the way. But the drag stops it before it
       lands, so it gets further than PILOT_THROW_DISTANCE. */
    rise = square_root(vars->knockback.gravity * (PILOT_THROW_HEIGHT * 4.0f));
    rise_again = square_root(g_frame_time_sq * PILOT_GRAVITY * (PILOT_THROW_HEIGHT * 4.0f));
    gravity = g_frame_time_sq * PILOT_GRAVITY;
    vars->knockback.speed = PILOT_THROW_DISTANCE / ((rise + rise) / gravity) +
                            g_frame_time_sq * PILOT_DRAG * 0.5f * ((rise_again + rise_again) / gravity);
    vars->knockback.rise_speed = square_root(gravity * (PILOT_THROW_HEIGHT * 4.0f));
    vars->knockback.unk_3D = 0;
    vars->knockback.flags = 1;
    split_hit_push(push, &yaw, &vars->knockback.speed, &vars->knockback.rise_speed);
    InitKnockback_v(yaw, m, &vars->knockback, PILOT_ANIM_THROWN, 5, 2);
    vars->knockback.end_speed = g_frame_time + g_frame_time; /* 2 per second */
    vars->knockback.top_anim_time = -1.0f;
    vars->knockback.land_anim_time = -1.0f;
    m->flags &= ~MOBY_IS_TARGET;
    MobyBlendAnimation(m, PILOT_ANIM_THROWN, 0, 0);
}

/* The pilot by itself: does nothing until it is thrown out. Then it turns over 250 degrees per second on two axes, and
   bursts when it lands or its animation ends. Below a height of 5 it goes away without that. */
void blarg_commander_update(Moby *m) {
    int anim;
    BlargPilotVars *vars;
    Knockback *knock;
    int touched;
    char place[16];
    anim = m->next_seq;
    vars = (BlargPilotVars *)m->pvars;
    if (anim == PILOT_ANIM_THROWN) {
        knock = &vars->knockback;
        touched = step_moby_motion(m, knock);
        m->rot.x = FastAddRots(m->rot.x, g_frame_time * DEG(250));
        m->rot.y = FastAddRots(m->rot.y, g_frame_time * DEG(250));
        m->flags &= ~MOBY_IS_TARGET;
        if (touched & (KNOCK_HIT_GROUND | KNOCK_NEVER | KNOCK_ANIM_ENDED)) {
            qcopy(place, &m->pos);
            ((float *)place)[2] += 1.0f;
            spawn_explosion(m, knock, place, 0.0f, 0.0f, 5, 2, 4, 2.0f, 1.0f, 9.0f, 1.0f, 0, 15.0f, 1, anim, -1, 0);
            DeleteMoby(m);
        } else if (m->pos.z < 5.0f) {
            DeleteMoby(m);
        }
    }
}
