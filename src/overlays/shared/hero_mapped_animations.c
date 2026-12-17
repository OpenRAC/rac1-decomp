/* The hero's animation: starting one, moving it on a frame, and making the pack and the linked moby play along. Then
   the helpers that work with the hero's own idea of down (gravity_mode), the ammo counters, the hero on moving
   platforms, and the items that always show. Starts at 0x00232560. */
#include "common.h"
#include "enums/item_id.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/voice.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "structs/cutscene.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "data/shared_levels.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/sound_playback.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "enums/moby_class.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/ui/hud.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "overlays/shared/hero_vehicle_and_collision.h"

extern char g_hero[];
extern int select_hero_slot3_animation_pair(int, int *, int *);

/* Starts the animations that the two mobys of the pack have for the hero's animation 0, when the pack plays its 1. */
void blend_hero_slot3_animation_pair(void) {
    Hero *base = (Hero *)g_hero;
    Moby *a = base->items[3].moby;
    Moby *b = base->items[3].moby2;
    int buf[2];
    int seq;

    if (a == 0 || b == 0) {
        return;
    }
    if (a->prev_seq != 1) {
        return;
    }
    if (select_hero_slot3_animation_pair(0, &buf[0], &buf[1]) == 0) {
        return;
    }
    /* KEPT: each one in a local first, as retail holds it across the scale_ticks call. */
    seq = buf[0];
    MobyBlendAnimation(a, seq, 0, scale_ticks(7));
    seq = buf[1];
    MobyBlendAnimation(b, seq, 0, scale_ticks(7));
}
/* What the pack plays with an animation of the hero. A table ends with hero_anim -1. */
typedef struct {
    s16 hero_anim;
    u8 pack_anim;
    u8 pack_anim2; /* for the second moby */
} PackAnim;

extern PackAnim hero_slot3_item2_seq_table[];
extern PackAnim hero_slot3_item3_seq_table[];
/* A table like the others, but retail reaches it through $gp, which
   under -G2 takes a declaration of at most two bytes. */
extern PackAnim hero_slot3_item4_seq_table SDATA(hero_slot3_item4_seq_table);

/* The other way round: finds the animation of the hero that the pack's animation key belongs to. 0 when the pack has no
   table or key is not in it. */
int lookup_hero_slot3_animation_key(int key, int *out) {
    PackAnim *tbl;
    int i;

    if (hero_slot_item_id(3) == ITEM_HELI_PACK) {
        tbl = hero_slot3_item2_seq_table;
    } else if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK) {
        tbl = hero_slot3_item3_seq_table;
    } else {
        int mode = hero_slot_item_id(3);
        tbl = &hero_slot3_item4_seq_table;
        if (mode != ITEM_HYDRO_PACK) {
            tbl = 0;
        }
    }
    if (tbl != 0) {
        for (i = 0; tbl[i].hero_anim != -1; i++) {
            if (key == tbl[i].pack_anim) {
                *out = tbl[i].hero_anim;
                return 1;
            }
        }
    }
    *out = 0;
    return 0;
}
/* The hero starts animation id, so the pack starts the one that goes with it. With none, it goes back to its
   animation 1 (folded), but not while the hero stands still and the pack still plays one that belongs to the hero's
   animation 0. Folding up the Heli-Pack after a glide takes longer. */
void blend_hero_slot3_mapped_animation_pair(int id, int arg, float t) {
    Hero *base = (Hero *)g_hero;
    struct Hero *blk2;
    struct Hero *blk3;
    Moby *a;
    Moby *b;
    int seq0;
    int seq1;
    int ok;
    int seq;

    if (base->items[3].state != HERO_ITEM_READY) {
        return;
    }
    a = base->items[3].moby;
    b = base->items[3].moby2;
    if (a == 0 || b == 0) {
        return;
    }
    if (select_hero_slot3_animation_pair(id, &seq0, &seq1) != 0 && id != 0) {
        if (a->prev_seq == seq0) {
            return;
        }
        MobyBlendAnimation(a, seq0, arg, (int)t);
        MobyBlendAnimation(b, seq1, arg, (int)t);
        return;
    }
    blk2 = (struct Hero *)g_hero;
    ok = 1;
    if (blk2->state.control_mode == HERO_MODE_IDLE && lookup_hero_slot3_animation_key(a->prev_seq, &id) != 0) {
        if (id == 0) {
            ok = 0;
        }
    }
    if (!ok) {
        return;
    }
    seq = scale_ticks(7);
    blk3 = (struct Hero *)g_hero;
    if (blk3->state.prev == HERO_STATE_PACK_GLIDE && hero_slot_item_id(3) == ITEM_HELI_PACK) {
        seq = scale_ticks(19);
    }
    if (a->prev_seq != 1) {
        MobyBlendAnimation(a, 1, 0, seq);
    }
    if (b->prev_seq != 1) {
        MobyBlendAnimation(b, 1, 0, seq);
    }
}

/* The animations of the pack's two mobys for the hero's animation id; picks at random when the table has more than one.
   With none: 0, and *key is 1, the folded pack. */
int select_hero_slot3_animation_pair(int id, int *key, int *arg) {
    PackAnim *tbl;
    int list[20];
    int count;
    int want;
    int i;
    PackAnim *e;

    count = 0;
    want = return_hero_animation_id_unchanged(id);
    if (hero_slot_item_id(3) == ITEM_HELI_PACK) {
        tbl = hero_slot3_item2_seq_table;
    } else if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK) {
        tbl = hero_slot3_item3_seq_table;
    } else {
        int mode = hero_slot_item_id(3);
        tbl = &hero_slot3_item4_seq_table;
        if (mode != ITEM_HYDRO_PACK) {
            tbl = 0;
        }
    }
    if (tbl != 0) {
        for (i = 0; tbl[i].hero_anim != -1; i++) {
            if (want == tbl[i].hero_anim) {
                list[count++] = i;
            }
        }
    }
    if (count != 0) {
        /* KEPT: tbl + n and &tbl[n] add in another order. */
        e = tbl - -list[random_int_between(0, count - 1)];
        *key = e->pack_anim;
        *arg = e->pack_anim2;
        return 1;
    }
    *key = 1;
    return 0;
}

/* The mobys of the pack animate as fast as the hero, when they have an animation for what the hero does. */
void sync_hero_slot3_animation_speed(void) {
    Hero *base = (Hero *)g_hero;
    int buf[2];

    if (base->vehicle_mode != HERO_AS_RATCHET) {
        return;
    }
    if (base->items[3].state != HERO_ITEM_READY) {
        return;
    }
    if (select_hero_slot3_animation_pair(base->moby->prev_seq, &buf[0], &buf[1]) == 0) {
        return;
    }
    if (base->items[3].moby != 0) {
        base->items[3].moby->anim_speed = base->anim_speed;
    }
    if (base->items[3].moby2 != 0) {
        base->items[3].moby2->anim_speed = base->anim_speed;
    }
}
extern short *key_value_pair_tables; /* Hero.linked_anims */
/* The animation of the linked moby that goes with the hero's animation key. The table is the hero's linked_anims. */
int lookup_s16_pair_value(int key, int *out) {
    short *base = key_value_pair_tables;
    short *p;
    if (!base)
        return 0;
    if (base[0] == -1)
        goto missing;
    p = base;
    do {
        if (key == p[0]) {
            *out = p[1];
            return 1;
        }
        p += 2;
    } while (p[0] != -1);
missing:
    *out = 0;
    return 0;
}
INCLUDE_ASM("asm/overlays", func_L00_00232A30);
INCLUDE_ASM("asm/overlays", func_L00_00232A3C);
extern int lookup_s16_pair_value(int, int *);

/* The hero starts animation a0, so the linked moby (the hoverboard) starts the one that goes with it. With none, it
   goes back to its animation 0. */
void blend_hero_mapped_moby_animation(int a0, int a1, float a2) {
    Hero *base = (Hero *)g_hero;
    int buf[4];
    int ok;

    if (base->linked_moby != 0) {
        if (base->linked_anims != 0) {
            ok = lookup_s16_pair_value(a0, buf);
            if (ok != 0) {
                MobyBlendAnimation(base->linked_moby, buf[0], a1, (int)a2);
            } else if (base->linked_moby->prev_seq != 0) {
                MobyBlendAnimation(base->linked_moby, 0, 0, scale_ticks(7));
            }
        }
    }
}
/* The linked moby animates as fast as the hero, when it has an animation for what the hero does. */
void sync_hero_mapped_moby_animation_speed(void) {
    Hero *base = (Hero *)g_hero;
    int buf[4];

    if (base->linked_moby != 0 && base->linked_anims != 0 && lookup_s16_pair_value(base->moby->prev_seq, buf) != 0) {
        base->linked_moby->anim_speed = base->anim_speed;
    }
}
/* Puts the linked moby on the same frame of its animation as the hero, after the hero jumped to another frame. */
void sync_hero_mapped_moby_animation_frames(void) {
    Hero *base = (Hero *)g_hero;
    Moby *m = base->linked_moby;

    if (m == 0) {
        return;
    }
    *(f32 *)m->pad5C = base->anim_frame_rate;
    m->anim_time = base->moby->anim_time;
    m->frame = base->moby->prev_frame;
    m->prev_frame = base->moby->prev_frame;
    m->cur_frame_data = m->pclass->seqs[m->seq]->frames[m->frame];
    m->prev_frame_data = m->pclass->seqs[m->prev_seq]->frames[m->prev_frame];
}

extern unsigned char draw_map51[4] MACRO_ADDR;
extern char hero_anim_slot_positions[];
extern short hero_blend_curve_frame_counts;

extern int truncate_float_to_s32(float);
extern void clear_hero_queued_animation(void);
extern void blend_hero_slot3_mapped_animation_pair(int, int, float);
extern void clear_hero_mapped_moby_animation_state(void);
extern void blend_hero_mapped_moby_animation(int, int, float);

/* The hero starts animation a0 at frame a1. t is how many frames the blend from the old pose takes; a t below 0 picks a
   blend curve instead: -1 for the first one of hero_anim_blend_curves. The pack and the linked moby follow. */
void set_hero_animation(int a0, int a1, float t) {
    Hero *g2;
    Hero *g3;
    Hero *g1 = (Hero *)g_hero;
    Moby *obj = g1->moby;
    int slot;
    char *e;

    if (g1->anim_flags & 2) {
        *(int *)&obj->anim_time = 0;
    }
    /* Mirror mode swaps the two that lean left and right. */
    if (draw_map51[1] != 0) {
        if (a0 == 49) {
            a0 = 50;
        } else if (a0 == 50) {
            a0 = 49;
        }
    }
    /* Keeps the pose of this moment as a frame of its own (sequence 255), to blend from. */
    slot = SlotTable_Insert(obj);
    if (slot >= 0) {
        moby_blend_anim_frames_to_spr_slot(obj, slot | 0x300);
        flush_cache(0);
        e = hero_anim_slot_positions + slot * 16;
        qcopy(e, obj);
        if (obj->seq != 255) {
            obj->padA5 = obj->seq;
        }
        qcopy(e, obj->padF0);
        obj->seq = 255;
        obj->frame = slot;
    }
    obj->prev_frame = a1;
    obj->prev_seq = a0;
    update_moby_animation_state(obj);
    g2 = (Hero *)g_hero;
    g2->anim_speed = 1.0f;
    if (t > 0.0f) {
        g2->anim_frame_rate = 1.0f / t;
        obj->anim_time = 0.0f;
        g2->anim_blend_curve = -1;
    } else {
        g2->anim_frame_rate = 1.0f;
        g2->anim_blend_curve = truncate_float_to_s32(-t) - 1;
        g2->anim_blend_step = 0;
        obj->anim_time = 0.0f;
    }
    clear_hero_queued_animation();
    g3 = (Hero *)g_hero;
    obj->unk7C = obj->pclass->seqs[a0]->unk11;
    g3->anim_changing = 1;
    if (t < 0.0f) {
        t = ((int *)&hero_blend_curve_frame_counts)[g3->anim_blend_curve];
    }
    if (g3->vehicle_mode == HERO_AS_RATCHET) {
        blend_hero_slot3_mapped_animation_pair(a0, a1, t);
    }
    clear_hero_mapped_moby_animation_state();
    if (g3->linked_moby != 0) {
        blend_hero_mapped_moby_animation(a0, a1, t);
    }
}

/* Puts the hero on a frame of animation seq at once, with no blend. */
void HeroStartSequenceInBank(int seq, int frame) {
    Moby *m = ((Hero *)g_hero)->moby;
    int last;

    m->frame = frame;
    m->prev_frame = frame + 1;
    last = m->pclass->seqs[seq]->nframes - 1;
    if (last < m->prev_frame) {
        m->prev_frame = last;
    }
    m->seq = seq;
    m->prev_seq = seq;
    m->anim_time = 0.0f;
    update_moby_animation_state(m);
}
/* The hero's animation repeats the frames first to last, until another one starts or the loop is cleared. */
void hero_queue_sequence(int first, int last) {
    if (first >= 0) {
        Hero *base = (Hero *)g_hero;
        Moby *m = base->moby;

        if (last < m->pclass->seqs[m->prev_seq]->nframes) {
            base->anim_loop_frame = first;
            base->queued_anim_frame = last;
        }
    }
}

/* Ends the loop of hero_queue_sequence and forgets a jump to another frame. */
void clear_hero_queued_animation(void) {
    struct Hero *b = (struct Hero *)g_hero;
    b->anim_loop_frame = -1;
    b->queued_frame_request = 0;
}
/* The hero's animation jumps to the last frame of the loop at its next frame. id: any number but 0, -1 for a
   default. */
void hero_set_attack_ticks(int id) {
    if (id == -1) {
        id = scale_ticks(5);
    }
    ((Hero *)g_hero)->queued_frame_request = id;
}
extern char voice_pool[];
extern f32 hero_anim_blend_curves[][25];
extern int cinematic_mode MACRO_ADDR;

extern void clear_hero_mapped_moby_animation_state(void);

/* Moves the hero's animation on by one frame. anim_time goes from 0 to 1 between two frames of the sequence, by
   anim_speed times the rate of the frame, or along a blend curve while a new animation blends in. Each time it
   passes 1 the next frame comes: the one after it, the first again at the end (anim_flags 2), or where
   hero_queue_sequence sends it. Then the sounds of the frames passed, the looping sound of the sequence, and the
   speed of the pack and the linked moby.
   Adapted from Lombyte's project (GPL-3.0, 4e1f255e) for PAL: src/overlays/shared/ui/help/00232670.c, FUN_L00_00232670. */
void advance_hero_animation(void) {
    Moby *m = ((Hero *)g_hero)->moby;
    s32 same;
    u8 frame0;
    f32 t0;
    f32 dt;
    f32 prev;

    clear_hero_mapped_moby_animation_state();
    ((Hero *)g_hero)->anim_flags &= ~3;
    same = m->seq == m->prev_seq;
    frame0 = m->frame;
    t0 = m->anim_time;
    if (m->seq == m->prev_seq) {
        m->anim_time = t0 + ((Hero *)g_hero)->anim_speed * ((Hero *)g_hero)->anim_frame_rate;
    } else if (((Hero *)g_hero)->anim_blend_curve >= 0) {
        m->anim_time = hero_anim_blend_curves[((Hero *)g_hero)->anim_blend_curve][((Hero *)g_hero)->anim_blend_step++];
    } else {
        m->anim_time = t0 + ((Hero *)g_hero)->anim_frame_rate;
    }
    if (0.99f < m->anim_time && m->anim_time < 1.01f)
        m->anim_time = 1.0f;
    if (-0.01f < m->anim_time && m->anim_time < 0.01f)
        m->anim_time = 0.0f;
    dt = m->anim_time - t0;
    while (1.0f <= m->anim_time) {
        if (m->seq != m->prev_seq) {
            m->seq = m->prev_seq;
            m->anim_trigger_count = m->pclass->seqs[m->seq]->trigger_count;
        }
        ((Hero *)g_hero)->anim_blend_curve = -1;
        ((Hero *)g_hero)->anim_flags |= 1;
        m->frame = m->prev_frame;
        m->cur_frame_data = m->prev_frame_data;
        m->prev_frame++;
        if (((Hero *)g_hero)->queued_frame_request != 0) {
            ((Hero *)g_hero)->queued_frame_request = 0;
            ((Hero *)g_hero)->anim_frame_rate = 1.0f / 0.0f; /* compiler-generated +inf literal pool */
            /* the just-cleared int, converted: retail holds this 0.0f in a register across the loop,
               which a literal 0.0f (stored from $zero, as in the next branch) does not give */
            m->anim_time = ((Hero *)g_hero)->queued_frame_request;
            m->prev_frame = ((Hero *)g_hero)->queued_anim_frame;
            m->prev_frame_data = m->pclass->seqs[m->prev_seq]->frames[m->prev_frame];
            clear_hero_queued_animation();
            sync_hero_mapped_moby_animation_frames();
        } else if (((Hero *)g_hero)->anim_loop_frame != -1 && ((Hero *)g_hero)->queued_anim_frame < m->prev_frame) {
            ((Hero *)g_hero)->anim_frame_rate = 0.33333334f;
            m->anim_time = 0.0f;
            m->prev_frame = ((Hero *)g_hero)->anim_loop_frame;
            m->prev_frame_data = m->pclass->seqs[m->prev_seq]->frames[m->prev_frame];
            sync_hero_mapped_moby_animation_frames();
        } else {
            if (m->prev_frame >= m->pclass->seqs[m->prev_seq]->nframes) {
                m->prev_frame = 0;
                ((Hero *)g_hero)->anim_flags |= 2;
            }
            m->prev_frame_data = m->pclass->seqs[m->prev_seq]->frames[m->prev_frame];
            m->anim_time -= 1.0f;
            m->anim_time /= ((Hero *)g_hero)->anim_frame_rate;
            ((Hero *)g_hero)->anim_frame_rate = *(f32 *)m->cur_frame_data;
            m->anim_time *= ((Hero *)g_hero)->anim_frame_rate;
        }
    }
    if (same && m->anim_trigger_count != 0) {
        /* Frame numbers with 4 bits after the point. The sounds (number | frame << 16) come after the frames. */
        s32 hi = (m->frame << 4) + truncate_float_to_s32(m->anim_time * 16.0f);
        s32 lo = (frame0 << 4) + truncate_float_to_s32(t0 * 16.0f);
        AnimSeq *seq = m->pclass->seqs[m->seq];
        s32 *trig = (s32 *)&seq->frames[seq->nframes];
        s32 i;
        for (i = 0; i < seq->trigger_count; i++, trig++) {
            s32 at = *trig >> 16;
            if (lo < at && !(hi < at)) {
                Moby_PlaySound(*trig & 0xFFFF, 0, m);
                break;
            }
        }
    }
    if (m->sound_slot != 255) {
        VoicePoolRow *v = (VoicePoolRow *)(voice_pool + m->sound_slot * 112);
        if (v->owner != m) {
            m->sound_slot = 255;
        } else if (v->linked_index != m->unk7C) {
            Sound_StopSlot(m->sound_slot);
            m->sound_slot = 255;
        }
    } else if (m->unk7C != 255 && cinematic_mode != 2 && cinematic_mode != 6) {
        m->sound_slot = Moby_PlaySound(m->unk7C, 4, m);
    }
    sync_hero_slot3_animation_speed();
    sync_hero_mapped_moby_animation_speed();
    prev = ((Hero *)g_hero)->anim_frame;
    ((Hero *)g_hero)->anim_frame = compute_interpolated_record_value(m);
    if (prev <= ((Hero *)g_hero)->anim_frame)
        ((Hero *)g_hero)->anim_frame_delta = ((Hero *)g_hero)->anim_frame - prev;
    else
        ((Hero *)g_hero)->anim_frame_delta = dt;
    ((Hero *)g_hero)->anim_changing = m->seq != m->prev_seq;
}

typedef int V4q_32b90 __attribute__((mode(TI), aligned(16)));
extern Hero g_hero_r __asm__("D_0013F450");
extern u8 coll_hit_normal[];
extern f32 collision_hit_point;

extern f32 compute_gravity_relative_vector_inclination_r(void *) __asm__("func_L00_002345B0");
extern f32 gravity_z_r(void *) __asm__("func_L00_002342F8");

/* In how many frames the hero lands. a: how many frames ahead to look for ground, and the answer when there is none.
   b: the gravity per frame. c: the height of the ground, or -1 to look for it; with gravity that is not down it
   always looks. Ground steeper than 50 degrees does not count. Solves height + speed * n - b * (n * n + n) / 2 =
   ground.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/ui_help_00231d08.c, FUN_L00_00232b90. */
f32 predict_hero_trajectory_intercept_time(f32 a, f32 b, f32 c) {
    f32 t[4];
    Vec4 v;
    Vec4 t1;
    Vec4 v2;
    f32 o[6];
    f32 x, y, z;

    switch (g_hero_r.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            if (c < 0.0f) {
                FastVecScale(t, &g_hero_r.motion.velocity, a);
                t[2] -= ((a * a + a) * 0.5f) * b;
                FastVecAdd(t, t, &g_hero_r.motion.pos);
                v.q = g_hero_r.motion.pos.q;
                clip_negative_segment_endpoint_xyz(&v, t);
                qcopy(&v, &g_hero_r.motion.pos);
                if (coll_line(&v, t, 0x24, 0, 0) != 0) {
                    if (compute_gravity_relative_vector_inclination_r((f32 *)coll_hit_normal) <= 0.87266463f) {
                        c = *(f32 *)(coll_hit_normal - 0x18); /* the z of the point that was hit */
                    }
                }
            }
            if (c > 0.0f) {
                if (solve_quadratic_equation(&o[0], &o[1], b * -0.5f, g_hero_r.motion.velocity.f[2] - b * -0.5f,
                                             g_hero_r.motion.pos.f[2] - c) > 0 &&
                    o[0] > 0.0f) {
                    return o[0];
                }
            }
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
            qcopy(&v, &g_hero_r.ground_normal);
            vec_scale_to_length(&v, &v, b);
            FastVecScale(&v, &v, -1.0f);
            FastVecScale(t, &g_hero_r.motion.velocity, a);
            FastVecScale(&t1, &v, ((a * a + a) * 0.5f) * b);
            FastVecAdd(t, &t1, t);
            FastVecAdd(t, &g_hero_r.motion.pos, t);
            v2.q = g_hero_r.motion.pos.q;
            clip_negative_segment_endpoint_xyz(&v2, t);
            if (coll_line(&g_hero_r.motion.pos, t, 0x24, 0, 0) != 0) {
                f32 nb;
                nb = b * -0.5f;
                z = gravity_z_r(&g_hero_r.motion.velocity) - nb;
                x = gravity_z_r(&g_hero_r.motion.pos);
                y = gravity_z_r(&collision_hit_point);
                if (solve_quadratic_equation(&o[2], &o[3], nb, z, x - y) > 0 && o[2] > 0.0f) {
                    return o[2];
                }
            }
            break;
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            t1.f[2] = 100.0f;
            t1.f[1] = 100.0f;
            t1.f[0] = 100.0f;
            FastVecSub(&v, &g_hero_r.motion.pos, &t1);
            vec_scale_to_length(&v, &v, b);
            FastVecScale(&v, &v, -1.0f);
            FastVecScale(t, &g_hero_r.motion.velocity, a);
            FastVecScale(&t1, &v, ((a * a + a) * 0.5f) * b);
            FastVecAdd(t, &t1, t);
            FastVecAdd(t, &g_hero_r.motion.pos, t);
            v2.q = g_hero_r.motion.pos.q;
            clip_negative_segment_endpoint_xyz(&v2, t);
            if (coll_line(&g_hero_r.motion.pos, t, 0x24, 0, 0) != 0) {
                f32 nb;
                nb = b * -0.5f;
                z = gravity_z_r(&g_hero_r.motion.velocity) - nb;
                x = gravity_z_r(&g_hero_r.motion.pos);
                y = gravity_z_r(&collision_hit_point);
                if (solve_quadratic_equation(&o[4], &o[5], nb, z, x - y) > 0 && o[4] > 0.0f) {
                    return o[4];
                }
            }
            break;
    }
    return a;
}

/* Hides what belongs to the hero: Ratchet's own moby, the items in all slots, the glow of the pack and Clank's antenna
   (flag 1 of a moby). A Wrench that flies stays visible. */
void set_hero_item_moby_flag_bit0(void) {
    Hero *base = (Hero *)g_hero;
    Hero *tail;
    Hero *last;
    Moby *obj;
    int i;

    base->own_moby->flags |= 1;
    for (i = 0; i < 7; i++) {
        if (((HeroItemSlot *)base->items)[i].moby != 0) {
            ((HeroItemSlot *)base->items)[i].moby->flags |= 1;
        }
        if (((HeroItemSlot *)base->items)[i].moby2 != 0) {
            ((HeroItemSlot *)base->items)[i].moby2->flags |= 1;
        }
    }
    tail = (Hero *)g_hero;
    obj = tail->items[3].glow_moby;
    if (obj != 0) {
        obj->flags |= 1;
    }
    if (tail->vehicle_mode == HERO_AS_CLANK) {
        obj = tail->antenna_moby;
        if (obj != 0) {
            obj->flags |= 1;
        }
    }
    last = (Hero *)g_hero;
    if (last->items[0].item_id == ITEM_WRENCH) {
        obj = last->items[0].moby;
        if (obj != 0 && cinematic_mode == 0 && obj->state != 0) {
            obj->flags &= ~0x41;
        }
    }
}
/* Shows again what set_hero_item_moby_flag_bit0 hid, but not the pack while it is disabled (Clank is not there), nor
   the item in hand when hide_wrench (only the Wrench) or hide_item is set. */
void update_hero_item_moby_flags(void) {
    Hero *base = (Hero *)g_hero;
    Hero *blk2;
    Hero *blk3;
    Hero *blk4;
    Moby *obj;
    int i;

    base->own_moby->flags &= ~1;
    for (i = 0; i < 7; i++) {
        if (((HeroItemSlot *)base->items)[i].moby != 0) {
            ((HeroItemSlot *)base->items)[i].moby->flags &= ~1;
        }
        if (((HeroItemSlot *)base->items)[i].moby2 != 0) {
            ((HeroItemSlot *)base->items)[i].moby2->flags &= ~1;
        }
    }
    blk2 = (Hero *)g_hero;
    obj = blk2->items[3].glow_moby;
    if (obj != 0) {
        obj->flags &= ~1;
    }
    if (blk2->vehicle_mode == HERO_AS_CLANK) {
        obj = blk2->antenna_moby;
        if (obj != 0) {
            obj->flags &= ~1;
        }
    }
    blk3 = (Hero *)g_hero;
    if (blk3->pack_disabled != 0) {
        obj = blk3->items[3].moby;
        if (obj != 0) {
            obj->flags |= 0x41;
        }
        obj = blk3->items[3].moby2;
        if (obj != 0) {
            obj->flags |= 0x41;
        }
        obj = blk3->items[3].glow_moby;
        if (obj != 0) {
            obj->flags |= 0x41;
        }
    }
    blk4 = (Hero *)g_hero;
    if ((blk4->hide_wrench != 0 && blk4->items[0].item_id == ITEM_WRENCH) || blk4->hide_item != 0) {
        Hero *blk5 = (Hero *)g_hero;

        obj = blk5->items[0].moby;
        if (obj != 0) {
            obj->flags |= 0x41;
        }
    }
}
/* Hides the moby that the player plays as, and the one on Clank's back. */
void set_hero_moby_flag_bit0(void) {
    Hero *base = (Hero *)g_hero;
    Moby *obj;

    base->moby->flags |= 1;
    obj = base->clank_pack_moby;
    if (obj != 0) {
        obj->flags |= 1;
    }
}
/* Shows them again. */
void clear_hero_moby_flag_bit0(void) {
    Hero *base = (Hero *)g_hero;
    Moby *obj;

    base->moby->flags &= ~1;
    obj = base->clank_pack_moby;
    if (obj != 0) {
        obj->flags &= ~1;
    }
}
/* Dust at the hero's feet for the next c frames: d puffs a frame at each foot, of size a, up to b more or less. e
   are the flags to set out of the mask f: 1 lets them fly the way the hero faces. */
void configure_hero_point_effect_emission(float a, float b, short c, unsigned char d, unsigned char e,
                                          unsigned char f) {
    struct Hero *base = (struct Hero *)g_hero;

    base->items[6].dust_frames = c;
    base->items[6].dust_count = d;
    base->items[6].dust_flags = (base->items[6].dust_flags & ~f) | e;
    base->items[6].dust_size = a;
    base->items[6].dust_size_range = b;
}

typedef struct {
    float v[4];
} __attribute__((aligned(16))) QVec;

/* Which way the hero faces, seen flat on the ground they stand on. On a slope the direction is turned as if the ground
   were made level first. */
float compute_hero_ground_aligned_heading(void) {
    struct Hero *base;
    float m[16] __attribute__((aligned(16)));
    float dir[4] __attribute__((aligned(16)));
    float rz[4] __attribute__((aligned(16)));
    float ry[4] __attribute__((aligned(16)));
    QVec up;
    float zero;

    zero = 0.0f;
    dir[0] = FastCos(zero);
    dir[1] = FastSin(zero);
    dir[2] = zero;
    euler_to_matrix(m, g_hero + 0x90); /* KEPT: motion.rot by its address, which base is then made from. */
    base = (struct Hero *)g_hero;
    transform_vector(dir, dir, m);
    if (base->ground_normal.f[0] != zero || base->ground_normal.f[1] != zero) {
        up = *(QVec *)&base->ground_normal;
        clear_u64_value(rz);
        clear_u64_value(ry);
        rz[2] = -fast_atan2(base->ground_normal.f[0], base->ground_normal.f[1]);
        euler_to_matrix(m, rz);
        transform_vector(dir, dir, m);
        transform_vector(&up, &up, m);
        ry[1] = -fast_atan2(up.v[2], up.v[0]);
        euler_to_matrix(m, ry);
        transform_vector(dir, dir, m);
        rz[2] = -rz[2];
        euler_to_matrix(m, rz);
        transform_vector(dir, dir, m);
    }
    return fast_atan2(dir[0], dir[1]);
}
extern unsigned char gHaveMagneboots NOT_SDA;

/* Which way is down for the hero: 1 (away from the ground they stand on) in the states of walking on magnet walls, and
   when they stand on magnet ground with the Magneboots; otherwise what the ground said (unk308). */
int resolve_hero_gravity_mode(void) {
    Hero *base = (Hero *)g_hero;
    int state = base->state.current;
    int r = base->unk308;

    if (state == 63 || state == HERO_STATE_ANIMATION_FRAME_EXIT_WAIT ||
        state == HERO_STATE_ATTACK_RECORD_FRAME_EXIT_WAIT ||
        (base->on_magnet_ground != 0 && gHaveMagneboots != 0 && state == HERO_STATE_IDLE &&
         base->air_frames.s < scale_ticks(4))) {
        r = 1;
    }
    return r;
}

/* dst is src moved down by h: down is -z, or away from the ground normal, or toward the point that pulls the hero. With
   gravity_mode 0 only z is written. */
void add_hero_gravity_offset(float *dst, float *src, float h) {
    Hero *base = (Hero *)g_hero;
    float d[4] __attribute__((aligned(16)));

    switch (base->gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            dst[2] = src[2] - h;
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
            vec_scale_to_length(d, &base->ground_normal, -h);
            FastVecAdd(dst, src, d);
            break;
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            if (base->state.current == HERO_STATE_HOVERBOARD_62 && base->air_frames.s == 0) {
                vec_scale_to_length(d, &base->ground_normal, -h);
            } else {
                vec_scale_to_length(d, g_hero + 0x290, h); /* KEPT: gravity_dir by its address */
            }
            FastVecAdd(dst, src, d);
            break;
    }
}

/* The point r away from the hero, at an angle from where they face and z above them, in the world. */
void transform_hero_polar_offset_to_world(float *out, float r, float angle, float z) {
    char *base;

    out[0] = FastCos(angle) * r;
    out[1] = FastSin(angle) * r;
    base = g_hero;
    out[2] = z;
    transform_vector(out, out, base);
    FastVecAdd(out, out, base + 0x80);
}

/* The point x in front of the hero, y to the left and z above them, in the world. */
void transform_hero_local_offset_to_world(float *out, float x, float y, float z) {
    char *base;

    clear_u64_value(out);
    base = g_hero;
    out[0] = x;
    out[1] = y;
    out[2] = z;
    transform_vector(out, out, base);
    FastVecAdd(out, out, base + 0x80);
}
/* dst is src moved up by h: add_hero_gravity_offset the other way. */
void offset_hero_position_against_gravity(float *dst, float *src, float h) {
    add_hero_gravity_offset(dst, src, -h);
}

/* dst is src moved by r the way the hero's moby faces. */
void add_hero_forward_offset(float *dst, float *src, float r) {
    Hero *base = (Hero *)g_hero;
    float m[16] __attribute__((aligned(16)));
    float off[4] __attribute__((aligned(16)));
    float angle;

    switch (base->gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            qcopy(dst, src);
            dst[0] += FastCos(base->moby->rot.z) * r;
            dst[1] += FastSin(base->moby->rot.z) * r;
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            angle = 0.0f;
            off[0] = FastCos(angle) * r;
            off[1] = FastSin(angle) * r;
            off[2] = angle;
            euler_to_matrix(m, &base->moby->rot);
            transform_vector(off, off, m);
            FastVecAdd(dst, src, off);
            break;
    }
}

/* dst is src moved up by dz, along the hero's moby when gravity is not straight down. */
void add_hero_up_offset(float *dst, float *src, float dz) {
    Hero *base = (Hero *)g_hero;
    float m[16] __attribute__((aligned(16)));
    float off[4] __attribute__((aligned(16)));

    switch (base->gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            qcopy(dst, src);
            dst[2] += dz;
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            clear_u64_value(off);
            off[2] = dz;
            euler_to_matrix(m, &base->moby->rot);
            transform_vector(off, off, m);
            FastVecAdd(dst, src, off);
            break;
    }
}

/* dst is src without its part up or down, so flat on the hero's ground. */
void gravity_flatten(float *dst, float *src) {
    Hero *base = (Hero *)g_hero;
    float n[4] __attribute__((aligned(16)));

    switch (base->gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            qcopy(dst, src);
            dst[2] = 0.0f;
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
            vec_scale_to_length(n, &base->ground_normal, 1.0f);
            FastVecScale(n, n, FastVecDot(n, src));
            FastVecSub(dst, src, n);
            break;
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            FastVecScale(n, &base->gravity_dir, FastVecDot(&base->gravity_dir, src));
            FastVecSub(dst, src, n);
            break;
    }
}

/* How long v is along the hero's ground. */
float gravity_length_xy(float *v) {
    Hero *base = (Hero *)g_hero;
    float m[16] __attribute__((aligned(16)));
    float inv[16] __attribute__((aligned(16)));
    float out[4] __attribute__((aligned(16)));

    switch (base->gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            return vector_length_xy(v);
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            euler_to_matrix(m, &base->moby->rot);
            matrix_from_basis_rows(inv, m);
            transform_vector(out, v, inv);
            return vector_length_xy(out);
    }
    return 0.0f;
}

/* How far v goes up, as the hero sees it. */
float gravity_z(float *v) {
    Hero *base = (Hero *)g_hero;
    float m[16] __attribute__((aligned(16)));
    float axis[4] __attribute__((aligned(16)));

    switch (base->gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            return v[2];
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            clear_u64_value(axis);
            axis[2] = 1.0f;
            euler_to_matrix(m, &base->moby->rot);
            transform_vector(axis, axis, m);
            return FastVecDot(axis, v);
    }
    return 0.0f;
}

/* dst is src with its part up set to z, as the hero sees it. */
void gravity_set_z(float *dst, float *src, float z) {
    Hero *base = (Hero *)g_hero;

    switch (base->gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            qcopy(dst, src);
            dst[2] = z;
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            transform_vector(dst, src, base->inv_rot_matrix);
            dst[2] = z;
            transform_vector(dst, dst, base->rot_matrix);
            break;
    }
}

/* dst is src made z long along the hero's ground; its part up stays. */
void set_gravity_relative_vector_length_xy(float *dst, float *src, float z) {
    Hero *base = (Hero *)g_hero;

    switch (base->gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            vec_set_length_xy(dst, src, z);
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            transform_vector(dst, src, base->inv_rot_matrix);
            vec_set_length_xy(dst, dst, z);
            transform_vector(dst, dst, base->rot_matrix);
            break;
    }
}

/* How high a jump from pos goes: vel is its speed and step the gravity, both per frame. *steps gets the frames to
   the top. BUG: when gravity is not straight down the height is only a rough guess, pos.z + vel.z / 2. */
float predict_hero_trajectory_z(float *pos, float *vel, int *steps, float step) {
    int n;
    int k;
    float a;
    float r;

    switch (((Hero *)g_hero)->gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            n = truncate_float_to_s32(vel[2] / step);
            a = IntToFloat(n);
            r = pos[2] + vel[2] * a - IntToFloat((n * n + n) >> 1) * step;
            if (steps != 0) {
                *steps = n;
            }
            return r;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            k = truncate_float_to_s32(gravity_z(vel) / step);
            if (steps != 0) {
                *steps = k;
            }
            return pos[2] + vel[2] * 0.5f;
    }
    return 0.0f;
}

/* The angle between v and the hero's up: 0 for the normal of level ground. */
float compute_gravity_relative_vector_inclination(float *v) {
    Hero *base = (Hero *)g_hero;
    float tmp[4] __attribute__((aligned(16)));

    switch (base->gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            return fast_atan2(v[2], vector_length_xy(v));
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            qcopy(tmp, v);
            transform_vector(tmp, tmp, base->inv_rot_matrix);
            return fast_atan2(tmp[2], vector_length_xy(tmp));
    }
    return 0.0f;
}
extern VendorItemPrice item_price_table[];
extern int g_hero_equipped_item_id;
extern int weapon_ammo_counts[];
extern int weapon_ammo_used_counts[];
/* Takes ammo from item id, or the one in hand for -1. 1 when it had enough or needs none. */
int use_ammo(int id, int amount) {
    VendorItemPrice *e;
    if (id == -1)
        id = g_hero_equipped_item_id;
    e = &item_price_table[id];
    if (e->max_ammo == 0)
        return 1;
    if (weapon_ammo_counts[id] < amount)
        return 0;
    weapon_ammo_counts[id] -= amount;
    weapon_ammo_used_counts[id] += amount;
    return 1;
}
INCLUDE_ASM("asm/overlays", func_L00_00234674);
/* Gives b ammo to item a, up to the most it holds. Returns how much did not fit. */
int add_ammo(int a, int b) {
    int *p = &weapon_ammo_counts[a];
    VendorItemPrice *entry = &item_price_table[a];
    int v = *p + b;
    unsigned short t = entry->max_ammo;
    *p = v;
    if (t != 0) {
        t = entry->max_ammo;
        v = v - t;
        if (v > 0) {
            *p = t;
            return v;
        }
    }
    return 0;
}
/* The ammo of item id, or the one in hand for -1; 1 when it needs none. */
int get_ammo(int id) {
    VendorItemPrice *e;
    if (id == -1)
        id = g_hero_equipped_item_id;
    e = &item_price_table[id];
    if (e->max_ammo == 0)
        return 1;
    return weapon_ammo_counts[id];
}

/* The hero walks to pos by themselves and turns to yaw t there. get_hero_target_pose_status tells when they are
   there. */
void request_hero_target_pose(float *pos, int arg, float t) {
    struct Hero *base;
    int state;

    qcopy(g_hero + 0x1640, pos); /* KEPT: target_pose by its address, which base is then made from. */
    base = (struct Hero *)g_hero;
    state = base->state.current;
    base->unk1650 = arg;
    base->target_pose.f[3] = t;
    if (state < HERO_STATE_APPROACH_TARGET_POSE || state > HERO_STATE_AT_TARGET_POSE) {
        HeroEnterMoveState(HERO_STATE_APPROACH_TARGET_POSE, 1);
    }
}

/* The walk of request_hero_target_pose: 0 none, 1 on the way, 2 there. */
int get_hero_target_pose_status(void) {
    switch (hero_current_state) {
        case HERO_STATE_APPROACH_TARGET_POSE:
        case HERO_STATE_BRAKE_AT_TARGET_POSITION:
            return 1;
        case HERO_STATE_AT_TARGET_POSE:
            return 2;
    }
    return 0;
}
/* Always 2. What it was for is not known. */
int shared_return_two(void) {
    return 2;
}

/* What a platform moby says about itself (get_moby_pvars_link). */
typedef struct {
    u8 pad00[60];
    s32 flags; /* 0x3C 2: a jump keeps all of its speed, 4: holds the hero where they stand */
} PlatformInfo;
extern void scale_ticks_r2(int) __asm__("func_001F9850");

extern f32 g_frame_time_sq MACRO_ADDR;

/* The hero on something that moves: carries them along with the platform they stand on or hang from, in place and in
   yaw. While they stand still (attach_flags 1) or do not turn (2) their place is kept relative to the platform, so
   it does not drift. After a jump off it they keep its speed for a while, less each frame.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/hero/set_hero_animation.c, FUN_L00_00233f80. */
void update_hero_attachment(void) {
    Vec4A v0, v10, v20, v30, v40, v50, v60, v70, v80, v90, vA0;
    float sB0, sB4;
    float amt, ang;
    int mode;
    PlatformInfo *plat;

    mode = 0;
    amt = 0.0f;
    ang = ((Hero *)g_hero)->motion.rot.f[2];
    if (((Hero *)g_hero)->air_frames.s == 0) {
        if (((Hero *)g_hero)->ground_moby != 0) {
            mode = 1;
            if (((Hero *)g_hero)->platform_moby != ((Hero *)g_hero)->ground_moby) {
                ((Hero *)g_hero)->attach_flags &= ~1;
            }
            ((Hero *)g_hero)->platform_moby = ((Hero *)g_hero)->ground_moby;
        } else {
            ((Hero *)g_hero)->platform_moby = 0;
            ((Hero *)g_hero)->attach_flags &= ~1;
            ((Hero *)g_hero)->attach_flags &= ~2;
        }
    } else if (((Hero *)g_hero)->state.current == HERO_STATE_LEDGE_JUMP && ((Hero *)g_hero)->ledge_moby != 0) {
        ((Hero *)g_hero)->platform_moby = (void *)((Hero *)g_hero)->ledge_moby;
        mode = 1;
    } else if (((Hero *)g_hero)->state.control_mode == HERO_MODE_LEDGE && ((Hero *)g_hero)->ledge_moby != 0) {
        ((Hero *)g_hero)->platform_moby = (void *)((Hero *)g_hero)->ledge_moby;
        mode = 1;
    } else if (((Hero *)g_hero)->platform_moby != 0) {
        mode = 1;
        IntToFloat(scale_ticks(120) - ((Hero *)g_hero)->air_frames.s);
        scale_ticks_r2(120);
        amt = ((Hero *)g_hero)->air_frames.s;
    } else {
        ((Hero *)g_hero)->platform_moby = 0;
        ((Hero *)g_hero)->attach_flags &= ~1;
        ((Hero *)g_hero)->attach_flags &= ~2;
    }
    if (!mode) {
        return;
    }
    plat = get_moby_pvars_link(((Hero *)g_hero)->platform_moby);
    if (plat == 0) {
        return;
    }
    if (((((Hero *)g_hero)->state.control_mode == HERO_MODE_IDLE ||
          ((Hero *)g_hero)->state.control_mode == HERO_MODE_CROUCH) &&
         FastVecLength(&((Hero *)g_hero)->motion.momentum) == 0.0f && ((Hero *)g_hero)->air_frames.s == 0 &&
         ((Hero *)g_hero)->unk1F6 == 0) ||
        (unsigned int)(((Hero *)g_hero)->state.current - HERO_STATE_LEDGE_HANG_ENTRY) < 2) {
        if ((((Hero *)g_hero)->attach_flags ^ 1) & 1) {
            if ((unsigned int)(((Hero *)g_hero)->state.current - HERO_STATE_LEDGE_HANG_ENTRY) < 2) {
                qcopy(&v20, &((Hero *)g_hero)->ledge_hang_pos);
                v20.x += FastCos(FastAddRots(((Hero *)g_hero)->ledge_normal_yaw, 3.1415925f)) * 0.45f;
                v20.y += FastSin(FastAddRots(((Hero *)g_hero)->ledge_normal_yaw, 3.1415925f)) * 0.45f;
                v20.z -= -1.43f;
                RotateWithMoby((int)((Hero *)g_hero)->moby, ((Hero *)g_hero)->platform_moby,
                               &((Hero *)g_hero)->ledge_hang_pos, &((Hero *)g_hero)->motion.rot, &v30, &v40);
                RotateWithMoby((int)((Hero *)g_hero)->moby, ((Hero *)g_hero)->platform_moby, &v20,
                               &((Hero *)g_hero)->motion.rot, &v20, &v40);
                convert_pose_to_reference_local((int)((Hero *)g_hero)->moby, ((Hero *)g_hero)->platform_moby,
                                                &((Hero *)g_hero)->ledge_hang_pos, &((Hero *)g_hero)->motion.rot,
                                                &((Hero *)g_hero)->platform_local_pos, &v40);
                convert_pose_to_reference_local((int)((Hero *)g_hero)->moby, ((Hero *)g_hero)->platform_moby, &v20,
                                                &((Hero *)g_hero)->motion.rot, &((Hero *)g_hero)->attach_anchor_alt_pos,
                                                &v40);
            } else if (plat->flags & 4) {
                convert_pose_to_reference_local((int)((Hero *)g_hero)->moby, ((Hero *)g_hero)->platform_moby,
                                                &((Hero *)g_hero)->motion.pos, &((Hero *)g_hero)->motion.rot,
                                                &((Hero *)g_hero)->platform_local_pos, &v20);
            } else {
                RotateWithMoby((int)((Hero *)g_hero)->moby, ((Hero *)g_hero)->platform_moby,
                               &((Hero *)g_hero)->motion.pos, &((Hero *)g_hero)->motion.rot, &v30, &v40);
                convert_pose_to_reference_local((int)((Hero *)g_hero)->moby, ((Hero *)g_hero)->platform_moby, &v30,
                                                &v40, &((Hero *)g_hero)->platform_local_pos, &v20);
            }
            ((Hero *)g_hero)->attach_flags |= 1;
        }
    } else {
        ((Hero *)g_hero)->attach_flags &= ~1;
    }
    if ((((Hero *)g_hero)->state.control_mode == HERO_MODE_IDLE ||
         ((Hero *)g_hero)->state.control_mode == HERO_MODE_CROUCH) &&
        ((Hero *)g_hero)->motion.yaw_rate == 0.0f && ((Hero *)g_hero)->air_frames.s == 0) {
        if (!(((Hero *)g_hero)->attach_flags & 2)) {
            convert_pose_to_reference_local((int)((Hero *)g_hero)->moby, ((Hero *)g_hero)->platform_moby,
                                            &((Hero *)g_hero)->motion.pos, &((Hero *)g_hero)->motion.rot, &v20,
                                            &((Hero *)g_hero)->attach_anchor_rot);
            ((Hero *)g_hero)->attach_flags |= 2;
        }
    } else {
        ((Hero *)g_hero)->attach_flags &= ~2;
    }
    if (((Hero *)g_hero)->attach_flags & 3) {
        mode = 2;
    }
    clear_u64_value(&v20);
    clear_u64_value(&v30);
    if (amt != 0.0f) {
        sB4 = vector_length_xy(&((Hero *)g_hero)->attached_moby_move);
        sB0 = ((Hero *)g_hero)->attached_moby_move.f[2];
        if (!(plat->flags & 2)) {
            ApproachValue(&sB0, 0.0f, g_frame_time_sq * 25.0f * amt);
            ApproachValue(&sB4, 0.0f, (g_frame_time_sq + g_frame_time_sq) * amt);
            vec_set_length_xy(&v20, &((Hero *)g_hero)->attached_moby_move, sB4);
            v20.z = sB0;
        } else {
            qcopy(&v20, &((Hero *)g_hero)->attached_moby_move);
        }
        qcopy(&v30, &v20);
    } else if (mode == 1) {
        RotateWithMoby((int)((Hero *)g_hero)->moby, ((Hero *)g_hero)->platform_moby, &((Hero *)g_hero)->motion.pos,
                       &((Hero *)g_hero)->motion.rot, &v0, &v10);
        ((Hero *)g_hero)->motion.rot.f[2] = v10.z;
        FastVecSub(&v20, &v0, &((Hero *)g_hero)->motion.pos);
        qcopy(&((Hero *)g_hero)->attached_moby_move, &v20);
    } else if (mode == 2) {
        RotateWithMoby((int)((Hero *)g_hero)->moby, ((Hero *)g_hero)->platform_moby, &((Hero *)g_hero)->motion.pos,
                       &((Hero *)g_hero)->motion.rot, &v40, &v50);
        transform_attachment_pose((int)((Hero *)g_hero)->moby, ((Hero *)g_hero)->platform_moby,
                                  &((Hero *)g_hero)->platform_local_pos, &((Hero *)g_hero)->attach_anchor_rot, &v60,
                                  &v70);
        transform_attachment_pose((int)((Hero *)g_hero)->moby, ((Hero *)g_hero)->platform_moby,
                                  &((Hero *)g_hero)->attach_anchor_alt_pos, &((Hero *)g_hero)->attach_anchor_rot, &v80,
                                  &v90);
        if ((((Hero *)g_hero)->state.current == HERO_STATE_LOOK ||
             ((Hero *)g_hero)->state.current == HERO_STATE_LOOK_RELEASE_WAIT) &&
            ((Hero *)g_hero)->unk20A5 != 0) {
            ((Hero *)g_hero)->motion.rot.f[2] = v50.z;
        } else if (((Hero *)g_hero)->attach_flags & 2) {
            ((Hero *)g_hero)->motion.rot.f[2] = v70.z;
        } else {
            ((Hero *)g_hero)->motion.rot.f[2] = v50.z;
        }
        if (((Hero *)g_hero)->attach_flags & 1) {
            if ((unsigned int)(((Hero *)g_hero)->state.current - HERO_STATE_LEDGE_HANG_ENTRY) < 2) {
                vA0.x = FastCos(((Hero *)g_hero)->ledge_normal_yaw) * 0.45f;
                vA0.y = FastSin(((Hero *)g_hero)->ledge_normal_yaw) * 0.45f;
                vA0.z = 0.0f;
                FastVecAdd(&vA0, &vA0, &v80);
                vA0.z += -1.43f;
                FastVecSub(&v20, &v40, &((Hero *)g_hero)->motion.pos);
                qcopy(&((Hero *)g_hero)->ledge_hang_pos, &vA0);
                ((Hero *)g_hero)->ledge_normal_yaw = fast_atan2(v60.x - v80.x, v60.y - v80.y);
            } else {
                float len;

                FastVecSub(&v20, &v60, &((Hero *)g_hero)->motion.pos);
                len = FastVecLength(&v20);
                if (len < 0.0001f) {
                    clear_u64_value(&v20);
                    qcopy(&((Hero *)g_hero)->motion.pos, &v60);
                } else if (2.0f < len) {
                    clear_u64_value(&v20);
                    ((Hero *)g_hero)->attach_flags &= ~2;
                    ((Hero *)g_hero)->attach_flags &= ~1;
                }
                FastVecAdd(&((Hero *)g_hero)->ledge_hang_pos, &((Hero *)g_hero)->ledge_hang_pos, &v20);
                FastVecSub(&vA0, &v20, &((Hero *)g_hero)->motion.platform_carry);
                if (0.1f < FastVecLength(&vA0)) {
                    ((Hero *)g_hero)->attach_flags &= ~1;
                }
            }
        } else {
            FastVecSub(&v20, &v40, &((Hero *)g_hero)->motion.pos);
            qcopy(&v30, &v20);
        }
        qcopy(&((Hero *)g_hero)->attached_moby_move, &v20);
    }
    FastVecAdd(&((Hero *)g_hero)->motion.platform_delta, &((Hero *)g_hero)->motion.platform_delta, &v20);
    ((Hero *)g_hero)->motion.platform_delta.f[3] = FastSubRots(((Hero *)g_hero)->motion.rot.f[2], ang);
}

/* Keeps the hero inside the path they may not leave (path_constrain_pending), and notes when it had to push them. */
void resolve_hero_pending_path_clearance(void) {
    Hero *base = (Hero *)g_hero;

    if (resolve_point_path_segment_clearance(base->path_constrain_pending, &base->motion, &base->motion,
                                             base->capsule_radius) != 0) {
        base->unk1F6 = 4;
    }
}
extern Hero g_hero_r2 __asm__("D_0013F450");
extern s32 cinematic_mode MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;

/* The items that always show: the two of slot 4 and the one of slot 5 pulse in colour, and a joint of the last one
   turns. In a cutscene they do it slower. BUG: slot5_glow_phase starts from slot4_glow_phase2 each time, not from
   itself.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/ui_help_00231d08.c, FUN_L00_00234808. */
void animate_hero_slot4_and_slot5_visuals(void) {
    Moby *m0, *m1, *m2;
    f32 k;
    s32 a, b;
    f32 t;
    m0 = g_hero_r2.items[4].moby;
    if (m0) {
        if (cinematic_mode == 2)
            g_hero_r2.slot4_glow_phase = FastAddRots(g_hero_r2.slot4_glow_phase, g_frame_time * 1.2217305f);
        else
            g_hero_r2.slot4_glow_phase = FastAddRots(g_hero_r2.slot4_glow_phase, g_frame_time * 2.0943952f);
        m0->glow_color = FastTweenColor(0xD2D2D2, 0x285050, FastSin(g_hero_r2.slot4_glow_phase) * 0.5f + 0.5f);
    }
    m1 = g_hero_r2.items[4].moby2;
    if (m1) {
        if (cinematic_mode != 2) {
            f32 v;
            g_hero_r2.slot4_glow_phase2 = v = FastAddRots(g_hero_r2.slot4_glow_phase2, g_frame_time * 2.9670596f);
            b = 0x1EE628;
            if (0.0f < v && v < 1.9198622f)
                b = 0x1E1ED2;
            m1->glow_color = FastTweenColor(m1->glow_color, b, 0.07f);
        } else {
            f32 v;
            g_hero_r2.slot4_glow_phase2 = v = FastAddRots(g_hero_r2.slot4_glow_phase2, g_frame_time * 1.5707964f);
            m1->glow_color = FastTweenColor(0x1E1ED2, 0x1E1E50, FastSin(v) * 0.5f + 0.5f);
        }
    }
    m2 = g_hero_r2.items[5].moby;
    if (m2) {
        if (cinematic_mode == 2)
            g_hero_r2.slot5_glow_phase = FastAddRots(g_hero_r2.slot4_glow_phase2, g_frame_time * 1.3962634f);
        else
            g_hero_r2.slot5_glow_phase = FastAddRots(g_hero_r2.slot4_glow_phase2, g_frame_time * 1.9198622f);
        m2->glow_color = FastTweenColor(0xAAC8AA, 0x965050, FastSin(g_hero_r2.slot5_glow_phase) * 0.5f + 0.5f);
        if (m2) {
            if (!g_hero_r2.slot5_spin.attached)
                AttachManipulator(m2, 0, &g_hero_r2.slot5_spin.anim_joint);
            else
                build_axis_rotation_quaternion(&g_hero_r2.slot5_spin.quat, 0, g_hero_r2.slot5_glow_phase);
        }
    }
}
extern char cutscene_state[];

extern void animate_hero_slot4_and_slot5_visuals(void);

/* In a cutscene: puts the items that always show on the hero of the scene (a0) and makes them visible. The O2 Mask and
   the Pilot's Helmet of the scene get flag 0x800. */
void update_hero_slot4_and_slot5_mobys(int a0) {
    CutsceneState *d;
    Hero *base;
    Moby *o;
    Moby *t;
    int i;
    if (cinematic_mode == 2 || cinematic_mode == 6) {
        d = (CutsceneState *)cutscene_state;
        for (i = 0; i < d->moby_count; i++) {
            o = d->mobys[i];
            if ((unsigned short)(o->oclass - MOBY_CLASS_O2_MASK) < 2) {
                o->flags |= 0x800;
            }
        }
        update_hero_world_matrices(a0);
        update_hero_item_mobys();
        animate_hero_slot4_and_slot5_visuals();
        base = (Hero *)g_hero;
        t = base->items[4].moby;
        if (t != 0) {
            t->flags &= 0xFFFE;
        }
        t = base->items[4].moby2;
        if (t != 0) {
            t->flags &= 0xFFFE;
        }
        t = base->items[5].moby;
        if (t != 0) {
            t->flags &= 0xFFFE;
        }
    }
}
extern float hero_scale SDATA(hero_scale);
extern int g_current_level_index MACRO_ADDR;

/* The hero of a cutscene (obj): their size as the game has it (hero_scale, 1.33 at most in mode 6), the same for the
   Sonic Summoner, helmet and mask on the four levels where the scenes show them, and the glow, which turns red and
   fast for a part of the first scene on Veldin. */
void HeroAttachManipulators(char *obj) {
    float f20 = hero_scale;
    HeroManipulator *s0;
    Hero *q;
    Hero *q2;
    CutsceneState *b;
    int c1, c0;
    float t;
    if (cinematic_mode == 6) {
        if (1.33f < f20)
            f20 = 1.33f;
    }
    s0 = (HeroManipulator *)hero_scale_manipulator;
    if (s0->attached == 0) {
        AttachManipulator(obj, 24, s0);
        s0->scale3.f[0] = f20;
        s0->scale3.f[1] = f20;
        s0->scale3.f[2] = f20;
    }
    if (g_current_level_index == LEVEL_ARIDIA || g_current_level_index == LEVEL_GASPAR ||
        g_current_level_index == LEVEL_POKITARU || g_current_level_index == LEVEL_GEMLIK) {
        int i;
        CutsceneState *qq;
        for (i = 0; qq = (CutsceneState *)cutscene_state, i < qq->moby_count; i++) {
            Moby *m = ((CutsceneState *)cutscene_state)->mobys[i];
            if (m != 0) {
                int h = m->oclass;
                if (h == MOBY_CLASS_SONIC_SUMMONER || h == MOBY_CLASS_PILOTS_HELMET || h == MOBY_CLASS_O2_MASK) {
                    m->scale = m->pclass->scale * f20;
                }
            }
        }
    }
    q = (Hero *)g_hero;
    c1 = 0x806E8C6E;
    c0 = 0x805A3232;
    q->glow_phase = FastAddRots(q->glow_phase, g_frame_time * 2.0943951f);
    if (g_current_level_index == LEVEL_VELDIN1) {
        b = (CutsceneState *)cutscene_state;
        if (b->scene == 0) {
            if (b->frame >= scale_ticks(835)) {
                if (b->frame <= scale_ticks(1080)) {
                    c1 = 0x806EAAFA;
                    c0 = 0x80326E5A;
                    q->glow_phase = FastAddRots(q->glow_phase, g_frame_time * 5.9341192245f);
                }
            }
        }
    }
    q2 = (Hero *)g_hero;
    t = FastSin(q2->glow_phase);
    ((Moby *)obj)->glow_color = FastTweenColor(c1, c0, t * 0.5f + 0.5f);
    update_hero_slot4_and_slot5_mobys((int)obj);
}

extern char source_bone4_joints_class1b1[];
extern char source_bone4_pose_buffer[];
extern char source_bone4_joints_default[];

/* Puts moby on joint 4 of the cutscene moby id, on the head, and gives it the pose of the head (the Sonic Summoner has
   more joints than the helmet and the mask). */
void configure_moby_from_source_bone4(int id, char *moby) {
    float m[16] __attribute__((aligned(16)));
    Moby *item = (Moby *)moby;

    build_moby_bone_transform(id, 4, m);
    qcopy(&item->pos, &m[12]);
    copy_matrix3x4(&item->rot_row0, m);
    refresh_moby_spatial_bounds_from_basis(item);
    if (item->oclass == MOBY_CLASS_SONIC_SUMMONER) {
        pack_pose(source_bone4_joints_class1b1, source_bone4_pose_buffer, item->pclass, 6, id);
    } else {
        pack_pose(source_bone4_joints_default, source_bone4_pose_buffer, item->pclass, 0, id);
    }
    /* KEPT: this order, and the four frame and seq bytes cleared as one word. */
    item->cur_frame_data = source_bone4_pose_buffer;
    *(int *)&item->anim_time = 0;
    item->prev_frame_data = source_bone4_pose_buffer;
    *(int *)&item->frame = 0;
}

/* Moves the hero 0.75 back when the ground there is about as high (within 0.3), and lets them walk back to where they
   stood. */
void try_reposition_hero_on_nearby_ground(void) {
    struct Hero *hero_base = (struct Hero *)g_hero;
    Vec4 candidate_ground_position;
    float h;

    FastVecScale(candidate_ground_position.f, hero_base->rot_matrix, -0.75f);
    FastVecAdd(candidate_ground_position.f, candidate_ground_position.f, hero_base->motion.pos.f);
    candidate_ground_position.f[2] += 0.5f;
    h = probe_ground_height(candidate_ground_position.f, 0, 0.5f);
    candidate_ground_position.f[2] = h;
    if (absolute_float(hero_base->motion.pos.f[2] - h) > 0.3f) {
        return;
    }
    request_hero_target_pose(hero_base->motion.pos.f, 1, hero_base->motion.rot.f[2]);
    qcopy(&hero_base->motion.pos, &candidate_ground_position);
}
extern char health_hud_bank_data[];

/* Shows the nanotech at the top of the screen. */
void show_health_hud(void) {
    queue_animation_update(1, 0x7535, initialize_hud_element_with_counters, update_health_hud_animation_and_visibility,
                           draw_health_hud_panel, health_hud_bank_data, 8);
}

/* No linked moby any more. hero_update_linked_target sets it again each frame. */
void clear_hero_mapped_moby_animation_state(void) {
    Hero *base = (Hero *)g_hero;
    *(int *)&base->linked_moby = 0;
    base->linked_anims = 0;
}
