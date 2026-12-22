/* The hero's animation, and their own idea of up and down. Starts at 0x00232560.

   - Animation: starting one (set_hero_animation), moving it on a frame (advance_hero_animation), and making the pack
     and the hoverboard ("linked moby") play along, by tables that map the hero's animation to theirs.
   - What shows: hiding and showing the hero and their items.
   - Gravity: with the Magneboots the hero walks on walls, so most of the code does not take z for up. The helpers here
     (gravity_z, gravity_flatten, add_hero_gravity_offset, ...) do it by Hero.gravity_mode.
   - The ammo counters.
   - The hero on platforms that move (update_hero_attachment).
   - The items that always show, and the hero of a cutscene. */
#include "common.h"
#include "enums/item_id.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/voice.h"
#include "structs/moby.h"
#include "structs/moby_ride.h"
#include "enums/hero_anim.h"
#include "enums/game_mode.h"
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
#include "enums/hero_motion.h"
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
#include "structs/collision.h"
#include "enums/ground_type.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "enums/cheat.h"
#include "structs/moby_anim.h"
#include "pvars/wrench.h"

extern CollisionHit coll_hit_result;
extern Hero g_hero;
extern int select_hero_slot3_animation_pair(int, int *, int *);

#define PACK_ANIM_FOLDED 1 /* of both mobys of the pack */
#define SEQ_KEPT_POSE 255 /* Moby.seq: frame is a slot with a pose that was put aside, not a frame of the class */
#define NO_SOUND 255 /* Moby.loop_sound, sound_slot */

/* ---- The pack plays along ---- */

/* Unfolds the pack: starts the animations its two mobys have for the hero standing still, when it is folded now. */
void blend_hero_slot3_animation_pair(void) {
    Moby *pack = g_hero.items[3].moby;
    Moby *pack2 = g_hero.items[3].moby2;
    int anims[2];
    int anim;

    if (pack == 0 || pack2 == 0) {
        return;
    }
    if (pack->next_seq != PACK_ANIM_FOLDED) {
        return;
    }
    if (select_hero_slot3_animation_pair(HERO_ANIM_IDLE, &anims[0], &anims[1]) == 0) {
        return;
    }
    /* KEPT: each one in a local first, as retail holds it across the scale_ticks call. */
    anim = anims[0];
    MobyBlendAnimation(pack, anim, 0, scale_ticks(7));
    anim = anims[1];
    MobyBlendAnimation(pack2, anim, 0, scale_ticks(7));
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

/* The other way round: finds the animation of the hero that the pack's animation `key` belongs to. 0 when the pack
   has no table or key is not in it. */
int lookup_hero_slot3_animation_key(int key, int *out) {
    PackAnim *table;
    int row;

    if (hero_slot_item_id(3) == ITEM_HELI_PACK) {
        table = hero_slot3_item2_seq_table;
    } else if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK) {
        table = hero_slot3_item3_seq_table;
    } else {
        int pack = hero_slot_item_id(3);
        table = &hero_slot3_item4_seq_table;
        if (pack != ITEM_HYDRO_PACK) {
            table = 0;
        }
    }
    if (table != 0) {
        for (row = 0; table[row].hero_anim != -1; row++) {
            if (key == table[row].pack_anim) {
                *out = table[row].hero_anim;
                return 1;
            }
        }
    }
    *out = 0;
    return 0;
}
/* The hero starts animation id at frame `frame`, so the pack starts the one that goes with it, with a blend of t
   frames. With none, and always for standing still (animation 0), it folds up, but not while it still plays the one
   that belongs to standing still. Folding up the Heli-Pack after a glide takes longer. */
void blend_hero_slot3_mapped_animation_pair(int id, int frame, float t) {
    struct Hero *hero;
    struct Hero *glider;
    Moby *pack;
    Moby *pack2;
    int anim;
    int anim2;
    int fold;
    int blend;

    if (g_hero.items[3].state != HERO_ITEM_READY) {
        return;
    }
    pack = g_hero.items[3].moby;
    pack2 = g_hero.items[3].moby2;
    if (pack == 0 || pack2 == 0) {
        return;
    }
    if (select_hero_slot3_animation_pair(id, &anim, &anim2) != 0 && id != HERO_ANIM_IDLE) {
        if (pack->next_seq == anim) {
            return;
        }
        MobyBlendAnimation(pack, anim, frame, (int)t);
        MobyBlendAnimation(pack2, anim2, frame, (int)t);
        return;
    }
    hero = &g_hero;
    fold = 1;
    if (hero->state.control_mode == HERO_MODE_IDLE && lookup_hero_slot3_animation_key(pack->next_seq, &id) != 0) {
        if (id == HERO_ANIM_IDLE) {
            fold = 0;
        }
    }
    if (!fold) {
        return;
    }
    blend = scale_ticks(7);
    glider = &g_hero;
    if (glider->state.prev == HERO_STATE_PACK_GLIDE && hero_slot_item_id(3) == ITEM_HELI_PACK) {
        blend = scale_ticks(19);
    }
    if (pack->next_seq != PACK_ANIM_FOLDED) {
        MobyBlendAnimation(pack, PACK_ANIM_FOLDED, 0, blend);
    }
    if (pack2->next_seq != PACK_ANIM_FOLDED) {
        MobyBlendAnimation(pack2, PACK_ANIM_FOLDED, 0, blend);
    }
}

/* The animations of the pack's two mobys for the hero's animation id; picks at random when the table has more than
   one. Returns 0 with none, and *anim is the folded pack then. */
int select_hero_slot3_animation_pair(int id, int *anim, int *anim2) {
    PackAnim *table;
    int rows[20];
    int count;
    int want;
    int row;
    PackAnim *entry;

    count = 0;
    want = return_hero_animation_id_unchanged(id);
    if (hero_slot_item_id(3) == ITEM_HELI_PACK) {
        table = hero_slot3_item2_seq_table;
    } else if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK) {
        table = hero_slot3_item3_seq_table;
    } else {
        int pack = hero_slot_item_id(3);
        table = &hero_slot3_item4_seq_table;
        if (pack != ITEM_HYDRO_PACK) {
            table = 0;
        }
    }
    if (table != 0) {
        for (row = 0; table[row].hero_anim != -1; row++) {
            if (want == table[row].hero_anim) {
                rows[count++] = row;
            }
        }
    }
    if (count != 0) {
        /* KEPT: table + n and &table[n] add in another order. */
        entry = table - -rows[random_int_between(0, count - 1)];
        *anim = entry->pack_anim;
        *anim2 = entry->pack_anim2;
        return 1;
    }
    *anim = PACK_ANIM_FOLDED;
    return 0;
}

/* The mobys of the pack animate as fast as the hero, when they have an animation for what the hero does. */
void sync_hero_slot3_animation_speed(void) {
    int anims[2];

    if (g_hero.vehicle_mode != HERO_AS_RATCHET) {
        return;
    }
    if (g_hero.items[3].state != HERO_ITEM_READY) {
        return;
    }
    if (select_hero_slot3_animation_pair(g_hero.moby->next_seq, &anims[0], &anims[1]) == 0) {
        return;
    }
    if (g_hero.items[3].moby != 0) {
        g_hero.items[3].moby->anim_speed = g_hero.anim_speed;
    }
    if (g_hero.items[3].moby2 != 0) {
        g_hero.items[3].moby2->anim_speed = g_hero.anim_speed;
    }
}
extern short *key_value_pair_tables; /* Hero.linked_anims */
/* The animation of the linked moby that goes with the hero's animation key. The table (Hero.linked_anims) has pairs
   of the two and ends with -1. */
int lookup_s16_pair_value(int key, int *out) {
    short *table = key_value_pair_tables;
    short *pair;
    if (!table)
        return 0;
    if (table[0] == -1)
        goto missing;
    pair = table;
    do {
        if (key == pair[0]) {
            *out = pair[1];
            return 1;
        }
        pair += 2;
    } while (pair[0] != -1);
missing:
    *out = 0;
    return 0;
}
INCLUDE_ASM("asm/overlays", func_L00_00232A30);
INCLUDE_ASM("asm/overlays", func_L00_00232A3C);
extern int lookup_s16_pair_value(int, int *);

/* The hero starts animation `anim` at frame `frame`, so the linked moby (the hoverboard) starts the one that goes
   with it, with a blend of `blend` frames. With none, it goes back to its animation 0. */
void blend_hero_mapped_moby_animation(int anim, int frame, float blend) {
    int linked_anim[4];
    int found;

    if (g_hero.linked_moby != 0) {
        if (g_hero.linked_anims != 0) {
            found = lookup_s16_pair_value(anim, linked_anim);
            if (found != 0) {
                MobyBlendAnimation(g_hero.linked_moby, linked_anim[0], frame, (int)blend);
            } else if (g_hero.linked_moby->next_seq != 0) {
                MobyBlendAnimation(g_hero.linked_moby, 0, 0, scale_ticks(7));
            }
        }
    }
}
/* The linked moby animates as fast as the hero, when it has an animation for what the hero does. */
void sync_hero_mapped_moby_animation_speed(void) {
    int linked_anim[4];

    if (g_hero.linked_moby != 0 && g_hero.linked_anims != 0 &&
        lookup_s16_pair_value(g_hero.moby->next_seq, linked_anim) != 0) {
        g_hero.linked_moby->anim_speed = g_hero.anim_speed;
    }
}
/* Puts the linked moby on the same frame of its animation as the hero, after the hero jumped to another frame. */
void sync_hero_mapped_moby_animation_frames(void) {
    Moby *linked = g_hero.linked_moby;

    if (linked == 0) {
        return;
    }
    linked->blend_rate = g_hero.anim_frame_rate;
    linked->anim_time = g_hero.moby->anim_time;
    linked->frame = g_hero.moby->next_frame;
    linked->next_frame = g_hero.moby->next_frame;
    linked->cur_frame_data = linked->pclass->seqs[linked->seq]->frames[linked->frame];
    linked->next_frame_data = linked->pclass->seqs[linked->next_seq]->frames[linked->next_frame];
}

extern unsigned char gCheats[] MACRO_ADDR;
extern char hero_anim_slot_positions[];
extern short hero_blend_curve_frame_counts;

extern int truncate_float_to_s32(float);
extern void clear_hero_queued_animation(void);
extern void blend_hero_slot3_mapped_animation_pair(int, int, float);
extern void clear_hero_mapped_moby_animation_state(void);
extern void blend_hero_mapped_moby_animation(int, int, float);

/* ---- The hero's own animation ---- */

/* The hero starts animation `anim` at frame `frame`. blend is how many frames the change from the old pose takes;
   below 0 it picks a blend curve instead: -1 for the first one of hero_anim_blend_curves. The pack follows. The
   linked moby would too, but the call before it has just forgotten it, so in this copy that never happens. The pose
   of this moment is put aside as a frame of its own (SEQ_KEPT_POSE), so that a new animation can start in the middle
   of another blend. */
void set_hero_animation(int anim, int frame, float blend) {
    Hero *hero;
    Hero *changer;
    Moby *moby = g_hero.moby;
    int slot;
    char *slot_pos;

    if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
        *(int *)&moby->anim_time = 0;
    }
    /* Mirror mode swaps the two that lean left and right. */
    if (gCheats[CHEAT_MIRRORED_HERO] != 0) {
        if (anim == HERO_ANIM_GRIND) {
            anim = HERO_ANIM_GRIND_OTHER_SIDE;
        } else if (anim == HERO_ANIM_GRIND_OTHER_SIDE) {
            anim = HERO_ANIM_GRIND;
        }
    }
    slot = SlotTable_Insert(moby);
    if (slot >= 0) {
        moby_blend_anim_frames_to_spr_slot(moby, slot | 0x300);
        flush_cache(0);
        slot_pos = hero_anim_slot_positions + slot * sizeof(Vec4);
        qcopy(slot_pos, moby);
        if (moby->seq != SEQ_KEPT_POSE) {
            moby->default_anim = moby->seq;
        }
        qcopy(slot_pos, &moby->frame_bsphere);
        moby->seq = SEQ_KEPT_POSE;
        moby->frame = slot;
    }
    moby->next_frame = frame;
    moby->next_seq = anim;
    update_moby_animation_state(moby);
    hero = &g_hero;
    hero->anim_speed = 1.0f;
    if (blend > 0.0f) {
        hero->anim_frame_rate = 1.0f / blend;
        moby->anim_time = 0.0f;
        hero->anim_blend_curve = -1;
    } else {
        hero->anim_frame_rate = 1.0f;
        hero->anim_blend_curve = truncate_float_to_s32(-blend) - 1;
        hero->anim_blend_step = 0;
        moby->anim_time = 0.0f;
    }
    clear_hero_queued_animation();
    changer = &g_hero;
    moby->loop_sound = moby->pclass->seqs[anim]->loop_sound;
    changer->anim_changing = 1;
    if (blend < 0.0f) {
        blend = ((int *)&hero_blend_curve_frame_counts)[changer->anim_blend_curve];
    }
    if (changer->vehicle_mode == HERO_AS_RATCHET) {
        blend_hero_slot3_mapped_animation_pair(anim, frame, blend);
    }
    clear_hero_mapped_moby_animation_state();
    if (changer->linked_moby != 0) {
        blend_hero_mapped_moby_animation(anim, frame, blend);
    }
}

/* Puts the hero on a frame of animation seq at once, with no blend. */
void set_hero_animation_frame(int seq, int frame) {
    Moby *moby = g_hero.moby;
    int last;

    moby->frame = frame;
    moby->next_frame = frame + 1;
    last = moby->pclass->seqs[seq]->nframes - 1;
    if (last < moby->next_frame) {
        moby->next_frame = last;
    }
    moby->seq = seq;
    moby->next_seq = seq;
    moby->anim_time = 0.0f;
    update_moby_animation_state(moby);
}
/* The hero's animation repeats the frames first to last, until another one starts or the loop is cleared. A last
   frame that the animation does not have is ignored. */
void hero_queue_sequence(int first, int last) {
    if (first >= 0) {
        Moby *moby = g_hero.moby;

        if (last < moby->pclass->seqs[moby->next_seq]->nframes) {
            g_hero.anim_loop_frame = first;
            g_hero.queued_anim_frame = last;
        }
    }
}

/* Ends the loop of hero_queue_sequence and forgets a jump to another frame. */
void clear_hero_queued_animation(void) {
    g_hero.anim_loop_frame = -1;
    g_hero.queued_frame_request = 0;
}
/* The hero's animation jumps to the last frame of the loop at its next frame, which ends a pose that was held. id
   only says that it should: any number but 0, -1 for a default. */
void hero_release_queued_animation(int id) {
    if (id == -1) {
        id = scale_ticks(5);
    }
    g_hero.queued_frame_request = id;
}
extern char voice_pool[];
extern f32 hero_anim_blend_curves[][25];
extern int level_game_mode MACRO_ADDR;

/* Moves the hero's animation on by one frame of the game. anim_time goes from 0 to 1 between two frames of the
   sequence, by anim_speed times the rate of the frame, or along a blend curve while a new animation blends in. Each
   time it passes 1 the next frame comes: the one after it, the first again at the end (MOBY_ANIM_LOOPED), or where
   hero_queue_sequence sends it. Then the sounds of the frames passed, the looping sound of the sequence, and the
   speed of the pack.
   Adapted from Lombyte's project (GPL-3.0, 4e1f255e) for PAL: src/overlays/shared/ui/help/00232670.c,
   FUN_L00_00232670. */
void advance_hero_animation(void) {
    Moby *moby = g_hero.moby;
    s32 no_blend;
    u8 old_frame;
    f32 old_time;
    f32 time_step;
    f32 old_anim_frame;

    clear_hero_mapped_moby_animation_state();
    g_hero.anim_flags &= ~(MOBY_ANIM_NEXT_FRAME | MOBY_ANIM_LOOPED);
    no_blend = moby->seq == moby->next_seq;
    old_frame = moby->frame;
    old_time = moby->anim_time;
    if (moby->seq == moby->next_seq) {
        moby->anim_time = old_time + g_hero.anim_speed * g_hero.anim_frame_rate;
    } else if (g_hero.anim_blend_curve >= 0) {
        moby->anim_time = hero_anim_blend_curves[g_hero.anim_blend_curve][g_hero.anim_blend_step++];
    } else {
        moby->anim_time = old_time + g_hero.anim_frame_rate;
    }
    if (0.99f < moby->anim_time && moby->anim_time < 1.01f)
        moby->anim_time = 1.0f;
    if (-0.01f < moby->anim_time && moby->anim_time < 0.01f)
        moby->anim_time = 0.0f;
    time_step = moby->anim_time - old_time;
    while (1.0f <= moby->anim_time) {
        if (moby->seq != moby->next_seq) {
            moby->seq = moby->next_seq;
            moby->anim_trigger_count = moby->pclass->seqs[moby->seq]->trigger_count;
        }
        g_hero.anim_blend_curve = -1;
        g_hero.anim_flags |= MOBY_ANIM_NEXT_FRAME;
        moby->frame = moby->next_frame;
        moby->cur_frame_data = moby->next_frame_data;
        moby->next_frame++;
        if (g_hero.queued_frame_request != 0) {
            g_hero.queued_frame_request = 0;
            g_hero.anim_frame_rate = 1.0f / 0.0f; /* compiler-generated +inf literal pool */
            /* the just-cleared int, converted: retail holds this 0.0f in a register across the loop,
               which a literal 0.0f (stored from $zero, as in the next branch) does not give */
            moby->anim_time = g_hero.queued_frame_request;
            moby->next_frame = g_hero.queued_anim_frame;
            moby->next_frame_data = moby->pclass->seqs[moby->next_seq]->frames[moby->next_frame];
            clear_hero_queued_animation();
            sync_hero_mapped_moby_animation_frames();
        } else if (g_hero.anim_loop_frame != -1 && g_hero.queued_anim_frame < moby->next_frame) {
            g_hero.anim_frame_rate = (1.0f / 3.0f);
            moby->anim_time = 0.0f;
            moby->next_frame = g_hero.anim_loop_frame;
            moby->next_frame_data = moby->pclass->seqs[moby->next_seq]->frames[moby->next_frame];
            sync_hero_mapped_moby_animation_frames();
        } else {
            if (moby->next_frame >= moby->pclass->seqs[moby->next_seq]->nframes) {
                moby->next_frame = 0;
                g_hero.anim_flags |= MOBY_ANIM_LOOPED;
            }
            moby->next_frame_data = moby->pclass->seqs[moby->next_seq]->frames[moby->next_frame];
            moby->anim_time -= 1.0f;
            moby->anim_time /= g_hero.anim_frame_rate;
            g_hero.anim_frame_rate = *(f32 *)moby->cur_frame_data;
            moby->anim_time *= g_hero.anim_frame_rate;
        }
    }
    if (no_blend && moby->anim_trigger_count != 0) {
        /* Frame numbers with 4 bits after the point. The sounds (number | frame << 16) come after the frames. */
        s32 now = (moby->frame << 4) + truncate_float_to_s32(moby->anim_time * 16.0f);
        s32 before = (old_frame << 4) + truncate_float_to_s32(old_time * 16.0f);
        AnimSeq *seq = moby->pclass->seqs[moby->seq];
        s32 *trigger = (s32 *)&seq->frames[seq->nframes];
        s32 i;
        for (i = 0; i < seq->trigger_count; i++, trigger++) {
            s32 when = *trigger >> 16;
            if (before < when && !(now < when)) {
                Moby_PlaySound(*trigger & 0xFFFF, 0, moby);
                break;
            }
        }
    }
    if (moby->sound_slot != NO_SOUND) {
        VoicePoolRow *voice = (VoicePoolRow *)(voice_pool + moby->sound_slot * sizeof(SoundVoice));
        if (voice->owner != moby) {
            moby->sound_slot = NO_SOUND;
        } else if (voice->linked_index != moby->loop_sound) {
            Sound_StopSlot(moby->sound_slot);
            moby->sound_slot = NO_SOUND;
        }
    } else if (moby->loop_sound != NO_SOUND && level_game_mode != GAME_MODE_CUTSCENE &&
               level_game_mode != GAME_MODE_SPACE) {
        moby->sound_slot = Moby_PlaySound(moby->loop_sound, 4, moby);
    }
    sync_hero_slot3_animation_speed();
    sync_hero_mapped_moby_animation_speed();
    old_anim_frame = g_hero.anim_frame;
    g_hero.anim_frame = get_moby_anim_frame(moby);
    if (old_anim_frame <= g_hero.anim_frame)
        g_hero.anim_frame_delta = g_hero.anim_frame - old_anim_frame;
    else
        g_hero.anim_frame_delta = time_step;
    g_hero.anim_changing = moby->seq != moby->next_seq;
}


extern f32 compute_gravity_relative_vector_inclination(float *);
extern f32 gravity_z(float *);

/* In how many frames the hero lands. a: how many frames ahead to look for ground, and the answer when there is none.
   b: the gravity per frame. c: the height of the ground, or -1 to look for it; with gravity that is not down it
   always looks. Ground steeper than 50 degrees does not count, but only while gravity is straight down. Solves
   height + speed * n - b * (n * n - n) / 2 = ground; the ray goes to n * n + n.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00231d08.c, FUN_L00_00232b90. */
f32 predict_hero_trajectory_intercept_time(f32 a, f32 b, f32 c){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_landing_time.inc"
#undef HERO_LEVEL
}

/* Hides what belongs to the hero: Ratchet's own moby, the items in all slots, the glow of the pack and Clank's
   antenna. A Wrench that flies stays visible. */
void hide_hero_and_items(void) {
    Hero *hero = &g_hero;
    Hero *wearer;
    Hero *thrower;
    Moby *moby;
    int slot;

    hero->own_moby->flags |= MOBY_HIDDEN;
    for (slot = 0; slot < HERO_ITEM_SLOTS; slot++) {
        if (((HeroItemSlot *)hero->items)[slot].moby != 0) {
            ((HeroItemSlot *)hero->items)[slot].moby->flags |= MOBY_HIDDEN;
        }
        if (((HeroItemSlot *)hero->items)[slot].moby2 != 0) {
            ((HeroItemSlot *)hero->items)[slot].moby2->flags |= MOBY_HIDDEN;
        }
    }
    wearer = &g_hero;
    moby = wearer->items[3].glow_moby;
    if (moby != 0) {
        moby->flags |= MOBY_HIDDEN;
    }
    if (wearer->vehicle_mode == HERO_AS_CLANK) {
        moby = wearer->antenna_moby;
        if (moby != 0) {
            moby->flags |= MOBY_HIDDEN;
        }
    }
    thrower = &g_hero;
    if (thrower->items[0].item_id == ITEM_WRENCH) {
        moby = thrower->items[0].moby;
        if (moby != 0 && level_game_mode == GAME_MODE_PLAY && moby->state != WRENCH_IN_HAND) {
            moby->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
        }
    }
}
/* Shows again what hide_hero_and_items hid, but not the pack while it is disabled (Clank is not there), nor
   the item in hand when hide_wrench (only the Wrench) or hide_item is set. */
void show_hero_and_items(void) {
    Hero *hero = &g_hero;
    Hero *wearer;
    Hero *pack_owner;
    Hero *holder;
    Moby *moby;
    int slot;

    hero->own_moby->flags &= ~MOBY_HIDDEN;
    for (slot = 0; slot < HERO_ITEM_SLOTS; slot++) {
        if (((HeroItemSlot *)hero->items)[slot].moby != 0) {
            ((HeroItemSlot *)hero->items)[slot].moby->flags &= ~MOBY_HIDDEN;
        }
        if (((HeroItemSlot *)hero->items)[slot].moby2 != 0) {
            ((HeroItemSlot *)hero->items)[slot].moby2->flags &= ~MOBY_HIDDEN;
        }
    }
    wearer = &g_hero;
    moby = wearer->items[3].glow_moby;
    if (moby != 0) {
        moby->flags &= ~MOBY_HIDDEN;
    }
    if (wearer->vehicle_mode == HERO_AS_CLANK) {
        moby = wearer->antenna_moby;
        if (moby != 0) {
            moby->flags &= ~MOBY_HIDDEN;
        }
    }
    pack_owner = &g_hero;
    if (pack_owner->pack_disabled != 0) {
        moby = pack_owner->items[3].moby;
        if (moby != 0) {
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        }
        moby = pack_owner->items[3].moby2;
        if (moby != 0) {
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        }
        moby = pack_owner->items[3].glow_moby;
        if (moby != 0) {
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        }
    }
    holder = &g_hero;
    if ((holder->hide_wrench != 0 && holder->items[0].item_id == ITEM_WRENCH) || holder->hide_item != 0) {

        moby = g_hero.items[0].moby;
        if (moby != 0) {
            moby->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
        }
    }
}
/* Hides the moby that the player plays as, and the one on Clank's back. */
void hide_hero_moby(void) {
    Moby *pack;

    g_hero.moby->flags |= MOBY_HIDDEN;
    pack = g_hero.clank_pack_moby;
    if (pack != 0) {
        pack->flags |= MOBY_HIDDEN;
    }
}
/* Shows them again. */
void show_hero_moby(void) {
    Moby *pack;

    g_hero.moby->flags &= ~MOBY_HIDDEN;
    pack = g_hero.clank_pack_moby;
    if (pack != 0) {
        pack->flags &= ~MOBY_HIDDEN;
    }
}
/* Dust at the hero's feet for the next `frames` frames: count puffs a frame at each foot, of a size up to size_range
   more or less. flags are the bits to set out of mask, in HeroItemSlot.dust_flags: 1 lets them fly the way the hero
   faces, 0x80 stops all dust. */
void configure_hero_point_effect_emission(float size, float size_range, short frames, unsigned char count,
                                          unsigned char flags, unsigned char mask) {

    g_hero.items[6].dust_frames = frames;
    g_hero.items[6].dust_count = count;
    g_hero.items[6].dust_flags = (g_hero.items[6].dust_flags & ~mask) | flags;
    g_hero.items[6].dust_size = size;
    g_hero.items[6].dust_size_range = size_range;
}

typedef struct {
    float v[4];
} __attribute__((aligned(16))) QVec;

/* ---- Which way is down ---- */

/* Which way the hero faces, seen flat on the ground they stand on. On a slope the direction is turned as if the
   ground were made level first: turn the slope to face x, tip it level, turn back. */
float compute_hero_ground_aligned_heading(void) {
    struct Hero *hero;
    float matrix[16] __attribute__((aligned(16)));
    float dir[4] __attribute__((aligned(16)));
    float turn[4] __attribute__((aligned(16)));
    float tip[4] __attribute__((aligned(16)));
    QVec normal;
    float zero;

    zero = 0.0f;
    dir[0] = FastCos(zero);
    dir[1] = FastSin(zero);
    dir[2] = zero;
    euler_to_matrix(matrix, (char *)&g_hero + 144); /* KEPT: motion.rot by its address, which base is then made from. */
    hero = &g_hero;
    transform_vector(dir, dir, matrix);
    if (hero->ground_normal.f[0] != zero || hero->ground_normal.f[1] != zero) {
        normal = *(QVec *)&hero->ground_normal;
        clear_u64_value(turn);
        clear_u64_value(tip);
        turn[2] = -fast_atan2(hero->ground_normal.f[0], hero->ground_normal.f[1]);
        euler_to_matrix(matrix, turn);
        transform_vector(dir, dir, matrix);
        transform_vector(&normal, &normal, matrix);
        tip[1] = -fast_atan2(normal.v[2], normal.v[0]);
        euler_to_matrix(matrix, tip);
        transform_vector(dir, dir, matrix);
        turn[2] = -turn[2];
        euler_to_matrix(matrix, turn);
        transform_vector(dir, dir, matrix);
    }
    return fast_atan2(dir[0], dir[1]);
}
extern unsigned char gHaveMagneboots NOT_SDA;

/* Which way is down for the hero (enum HeroGravityMode): into the ground they stand on while they run, jump or
   attack with the Magneboots on a magnet wall, or stand on magnet ground with the Magneboots owned; otherwise what
   the ground said (magnet_mode). */
int resolve_hero_gravity_mode(void) {
    int state = g_hero.state.current;
    int mode = g_hero.magnet_mode;

    if (state == HERO_STATE_MAGNET_RUN || state == HERO_STATE_MAGNET_JUMP || state == HERO_STATE_MAGNET_ATTACK ||
        (g_hero.on_magnet_ground != 0 && gHaveMagneboots != 0 && state == HERO_STATE_IDLE &&
         g_hero.air_frames.s < scale_ticks(4))) {
        mode = HERO_GRAVITY_OPPOSITE_GROUND_NORMAL;
    }
    return mode;
}

/* dst is src moved down by h: down is -z, or into the ground, or toward the point that pulls the hero.
   With gravity straight down only z is written. */
void add_hero_gravity_offset(float *dst, float *src, float h) {
    float down[4] __attribute__((aligned(16)));

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            dst[2] = src[2] - h;
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
            vec_scale_to_length(down, &g_hero.ground_normal, -h);
            FastVecAdd(dst, src, down);
            break;
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            if (g_hero.state.current == HERO_STATE_OLD_HOVERBOARD && g_hero.air_frames.s == 0) {
                vec_scale_to_length(down, &g_hero.ground_normal, -h);
            } else {
                vec_scale_to_length(down, (char *)&g_hero + 656, h); /* KEPT: gravity_dir by its address */
            }
            FastVecAdd(dst, src, down);
            break;
    }
}

/* The point r away from the hero, at an angle from where they face and z above them, in the world. */
void transform_hero_polar_offset_to_world(float *out, float r, float angle, float z) {
    char *hero;

    out[0] = FastCos(angle) * r;
    out[1] = FastSin(angle) * r;
    hero = (char *)&g_hero;
    out[2] = z;
    transform_vector(out, out, hero);
    FastVecAdd(out, out, hero + 128 /* motion.pos */);
}

/* The point x in front of the hero, y to the left and z above them, in the world. */
void transform_hero_local_offset_to_world(float *out, float x, float y, float z) {
    char *hero;

    clear_u64_value(out);
    hero = (char *)&g_hero;
    out[0] = x;
    out[1] = y;
    out[2] = z;
    transform_vector(out, out, hero);
    FastVecAdd(out, out, hero + 128 /* motion.pos */);
}
/* dst is src moved up by h: add_hero_gravity_offset the other way. */
void offset_hero_position_against_gravity(float *dst, float *src, float h) {
    add_hero_gravity_offset(dst, src, -h);
}

/* dst is src moved by r the way the hero's moby faces. */
void add_hero_forward_offset(float *dst, float *src, float r) {
    float matrix[16] __attribute__((aligned(16)));
    float offset[4] __attribute__((aligned(16)));
    float angle;

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            qcopy(dst, src);
            dst[0] += FastCos(g_hero.moby->rot.z) * r;
            dst[1] += FastSin(g_hero.moby->rot.z) * r;
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            angle = 0.0f;
            offset[0] = FastCos(angle) * r;
            offset[1] = FastSin(angle) * r;
            offset[2] = angle;
            euler_to_matrix(matrix, &g_hero.moby->rot);
            transform_vector(offset, offset, matrix);
            FastVecAdd(dst, src, offset);
            break;
    }
}

/* dst is src moved up by dz, along the hero's moby when gravity is not straight down. */
void add_hero_up_offset(float *dst, float *src, float dz) {
    float matrix[16] __attribute__((aligned(16)));
    float offset[4] __attribute__((aligned(16)));

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            qcopy(dst, src);
            dst[2] += dz;
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            clear_u64_value(offset);
            offset[2] = dz;
            euler_to_matrix(matrix, &g_hero.moby->rot);
            transform_vector(offset, offset, matrix);
            FastVecAdd(dst, src, offset);
            break;
    }
}

/* dst is src without its part up or down, so flat on the hero's ground. */
void gravity_flatten(float *dst, float *src) {
    float up[4] __attribute__((aligned(16)));

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            qcopy(dst, src);
            dst[2] = 0.0f;
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
            vec_scale_to_length(up, &g_hero.ground_normal, 1.0f);
            FastVecScale(up, up, FastVecDot(up, src));
            FastVecSub(dst, src, up);
            break;
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            FastVecScale(up, &g_hero.gravity_dir, FastVecDot(&g_hero.gravity_dir, src));
            FastVecSub(dst, src, up);
            break;
    }
}

/* How long v is along the hero's ground. */
float gravity_length_xy(float *v) {
    float matrix[16] __attribute__((aligned(16)));
    float inverse[16] __attribute__((aligned(16)));
    float local[4] __attribute__((aligned(16)));

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            return vector_length_xy(v);
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            euler_to_matrix(matrix, &g_hero.moby->rot);
            matrix_from_basis_rows(inverse, matrix);
            transform_vector(local, v, inverse);
            return vector_length_xy(local);
    }
    return 0.0f;
}

/* How far v goes up, as the hero sees it. */
float gravity_z(float *v) {
    float matrix[16] __attribute__((aligned(16)));
    float axis[4] __attribute__((aligned(16)));

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            return v[2];
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            clear_u64_value(axis);
            axis[2] = 1.0f;
            euler_to_matrix(matrix, &g_hero.moby->rot);
            transform_vector(axis, axis, matrix);
            return FastVecDot(axis, v);
    }
    return 0.0f;
}

/* dst is src with its part up set to z, as the hero sees it. */
void gravity_set_z(float *dst, float *src, float z) {

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            qcopy(dst, src);
            dst[2] = z;
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            transform_vector(dst, src, g_hero.inv_rot_matrix);
            dst[2] = z;
            transform_vector(dst, dst, g_hero.rot_matrix);
            break;
    }
}

/* dst is src made z long along the hero's ground; its part up stays. */
void set_gravity_relative_vector_length_xy(float *dst, float *src, float z) {

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            vec_set_length_xy(dst, src, z);
            break;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            transform_vector(dst, src, g_hero.inv_rot_matrix);
            vec_set_length_xy(dst, dst, z);
            transform_vector(dst, dst, g_hero.rot_matrix);
            break;
    }
}

/* The height a jump from pos reaches: vel is its speed and step the gravity, both per frame. *steps gets the frames
   to the top. BUG: when gravity is not straight down the height is only a rough guess, pos.z + vel.z / 2. */
float predict_hero_trajectory_z(float *pos, float *vel, int *steps, float step) {
    int frames;
    int frames_up;
    float frames_f;
    float height;

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            frames = truncate_float_to_s32(vel[2] / step);
            frames_f = IntToFloat(frames);
            height = pos[2] + vel[2] * frames_f - IntToFloat((frames * frames + frames) >> 1) * step;
            if (steps != 0) {
                *steps = frames;
            }
            return height;
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            frames_up = truncate_float_to_s32(gravity_z(vel) / step);
            if (steps != 0) {
                *steps = frames_up;
            }
            return pos[2] + vel[2] * 0.5f;
    }
    return 0.0f;
}

/* The angle between v and the hero's up. For the normal of a surface that is how steep it is: 0 level, 90 degrees a
   wall. */
float compute_gravity_relative_vector_inclination(float *v) {
    float local[4] __attribute__((aligned(16)));

    switch (g_hero.gravity_mode) {
        case HERO_GRAVITY_WORLD_DOWN:
            return fast_atan2(v[2], vector_length_xy(v));
        case HERO_GRAVITY_OPPOSITE_GROUND_NORMAL:
        case HERO_GRAVITY_TOWARD_REFERENCE_POINT:
            qcopy(local, v);
            transform_vector(local, local, g_hero.inv_rot_matrix);
            return fast_atan2(local[2], vector_length_xy(local));
    }
    return 0.0f;
}
/* ---- Ammo ---- */

extern VendorItemPrice item_price_table[];
extern int g_hero_equipped_item_id;
extern int weapon_ammo_counts[];
extern int weapon_ammo_used_counts[];
/* Takes ammo from item id, or the one in hand for -1. Returns 1 when it had enough or needs none; with too little it
   takes none. */
int use_ammo(int id, int amount) {
    VendorItemPrice *price;
    if (id == -1)
        id = g_hero_equipped_item_id;
    price = &item_price_table[id];
    if (price->max_ammo == 0)
        return 1;
    if (weapon_ammo_counts[id] < amount)
        return 0;
    weapon_ammo_counts[id] -= amount;
    weapon_ammo_used_counts[id] += amount;
    return 1;
}
INCLUDE_ASM("asm/overlays", func_L00_00234674);
/* Gives ammo to an item, up to the most it holds. Returns how much did not fit. */
int add_ammo(int id, int amount) {
    int *count = &weapon_ammo_counts[id];
    VendorItemPrice *price = &item_price_table[id];
    int total = *count + amount;
    unsigned short max = price->max_ammo;
    *count = total;
    if (max != 0) {
        max = price->max_ammo;
        total = total - max;
        if (total > 0) {
            *count = max;
            return total;
        }
    }
    return 0;
}
/* The ammo of item id, or the one in hand for -1; 1 when it needs none. */
int get_ammo(int id) {
    VendorItemPrice *price;
    if (id == -1)
        id = g_hero_equipped_item_id;
    price = &item_price_table[id];
    if (price->max_ammo == 0)
        return 1;
    return weapon_ammo_counts[id];
}

/* ---- Walking to a place, and riding on platforms ---- */

/* The hero walks to pos by themselves and turns to `yaw` there; with quick set they do not wait for the end of the
   stop animation. get_hero_target_pose_status tells when they are there. A walk that goes on only gets the new goal. */
void request_hero_target_pose(float *pos, int quick, float yaw) {
    struct Hero *hero;
    int state;

    qcopy((char *)&g_hero + 5696, pos); /* KEPT: target_pose by its address, which base is then made from. */
    hero = &g_hero;
    state = hero->state.current;
    hero->target_pose_quick = quick;
    hero->target_pose.f[3] = yaw;
    if (state < HERO_STATE_APPROACH_TARGET_POSE || state > HERO_STATE_AT_TARGET_POSE) {
        HeroEnterMoveState(HERO_STATE_APPROACH_TARGET_POSE, 1);
    }
}

#define TARGET_POSE_NONE 0
#define TARGET_POSE_ON_THE_WAY 1
#define TARGET_POSE_REACHED 2

/* The walk of request_hero_target_pose: 0 none, 1 on the way, 2 there. */
int get_hero_target_pose_status(void) {
    switch (hero_current_state) {
        case HERO_STATE_APPROACH_TARGET_POSE:
        case HERO_STATE_BRAKE_AT_TARGET_POSITION:
            return TARGET_POSE_ON_THE_WAY;
        case HERO_STATE_AT_TARGET_POSE:
            return TARGET_POSE_REACHED;
    }
    return TARGET_POSE_NONE;
}
/* Always 2. What it was for is not known. */
int shared_return_two(void) {
    return 2;
}

/* The position of a hanging hero from the edge they hold: this far in front of it, and this much higher. */
#define HANG_FORWARD 0.45f
#define HANG_UP -1.43f

/* How update_hero_attachment moves the hero in this frame. */
enum AttachMode {
    ATTACH_NONE = 0,
    ATTACH_FOLLOW = 1, /* by how far the platform moved */
    ATTACH_HOLD = 2 /* to their place kept in the platform */
};

extern void scale_ticks_r2(int) __asm__("func_001F9850");

extern f32 g_frame_time_sq MACRO_ADDR;

#define PI_LESS_A_STEP 3.1415925f /* 180 degrees, one float step less */

/* The hero on something that moves: carries them along with the platform they stand on or hang from, in place and in
   yaw. The result goes into motion.platform_delta, which apply_hero_motion_and_resolve_collisions adds after the
   hero's own move.
   While they stand still (ATTACH_PLACE) or do not turn (ATTACH_YAW) their place is kept relative to the platform, so
   that it does not drift; otherwise they only move by the platform's step. After a jump off it they keep its speed
   for a while, less each frame, unless the platform says that they keep all (MOBY_RIDE_KEEP_SPEED).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/hero/set_hero_animation.c, FUN_L00_00233f80. */
void update_hero_attachment(void) {
    Vec4A moved_pos, moved_rot, carry, carried_pos, turned_pos, turned_rot, anchor_pos, anchor_rot, edge_pos, edge_rot,
        diff;
    float speed_z, full_speed;
    float frames_off, old_yaw;
    int mode;
    MobyRide *ride;

    mode = ATTACH_NONE;
    frames_off = 0.0f;
    old_yaw = g_hero.motion.rot.f[2];
    if (g_hero.air_frames.s == 0) {
        if (g_hero.ground_moby != 0) {
            mode = ATTACH_FOLLOW;
            if (g_hero.platform_moby != g_hero.ground_moby) {
                g_hero.attach_flags &= ~ATTACH_PLACE;
            }
            g_hero.platform_moby = g_hero.ground_moby;
        } else {
            g_hero.platform_moby = 0;
            g_hero.attach_flags &= ~ATTACH_PLACE;
            g_hero.attach_flags &= ~ATTACH_YAW;
        }
    } else if (g_hero.state.current == HERO_STATE_LEDGE_JUMP && g_hero.ledge_moby != 0) {
        g_hero.platform_moby = (void *)g_hero.ledge_moby;
        mode = ATTACH_FOLLOW;
    } else if (g_hero.state.control_mode == HERO_MODE_LEDGE && g_hero.ledge_moby != 0) {
        g_hero.platform_moby = (void *)g_hero.ledge_moby;
        mode = ATTACH_FOLLOW;
    } else if (g_hero.platform_moby != 0) {
        mode = ATTACH_FOLLOW;
        IntToFloat(scale_ticks(120) - g_hero.air_frames.s);
        scale_ticks_r2(120);
        frames_off = g_hero.air_frames.s;
    } else {
        g_hero.platform_moby = 0;
        g_hero.attach_flags &= ~ATTACH_PLACE;
        g_hero.attach_flags &= ~ATTACH_YAW;
    }
    if (mode == ATTACH_NONE) {
        return;
    }
    ride = get_moby_ride(g_hero.platform_moby);
    if (ride == 0) {
        return;
    }
    if (((g_hero.state.control_mode == HERO_MODE_IDLE || g_hero.state.control_mode == HERO_MODE_CROUCH) &&
         FastVecLength(&g_hero.motion.momentum) == 0.0f && g_hero.air_frames.s == 0 && g_hero.path_push_timer == 0) ||
        (unsigned int)(g_hero.state.current - HERO_STATE_LEDGE_HANG_ENTRY) < 2) {
        if ((g_hero.attach_flags ^ ATTACH_PLACE) & ATTACH_PLACE) {
            if ((unsigned int)(g_hero.state.current - HERO_STATE_LEDGE_HANG_ENTRY) < 2) {
                qcopy(&carry, &g_hero.ledge_hang_pos);
                carry.x += FastCos(FastAddRots(g_hero.ledge_normal_yaw, PI_LESS_A_STEP)) * HANG_FORWARD;
                carry.y += FastSin(FastAddRots(g_hero.ledge_normal_yaw, PI_LESS_A_STEP)) * HANG_FORWARD;
                carry.z -= HANG_UP;
                RotateWithMoby((int)g_hero.moby, g_hero.platform_moby, &g_hero.ledge_hang_pos, &g_hero.motion.rot,
                               &carried_pos, &turned_pos);
                RotateWithMoby((int)g_hero.moby, g_hero.platform_moby, &carry, &g_hero.motion.rot, &carry, &turned_pos);
                pose_to_moby_space((int)g_hero.moby, g_hero.platform_moby, &g_hero.ledge_hang_pos, &g_hero.motion.rot,
                                   &g_hero.platform_local_pos, &turned_pos);
                pose_to_moby_space((int)g_hero.moby, g_hero.platform_moby, &carry, &g_hero.motion.rot,
                                   &g_hero.attach_anchor_alt_pos, &turned_pos);
            } else if (ride->flags & MOBY_RIDE_FULL_STEP) {
                pose_to_moby_space((int)g_hero.moby, g_hero.platform_moby, &g_hero.motion.pos, &g_hero.motion.rot,
                                   &g_hero.platform_local_pos, &carry);
            } else {
                RotateWithMoby((int)g_hero.moby, g_hero.platform_moby, &g_hero.motion.pos, &g_hero.motion.rot,
                               &carried_pos, &turned_pos);
                pose_to_moby_space((int)g_hero.moby, g_hero.platform_moby, &carried_pos, &turned_pos,
                                   &g_hero.platform_local_pos, &carry);
            }
            g_hero.attach_flags |= ATTACH_PLACE;
        }
    } else {
        g_hero.attach_flags &= ~ATTACH_PLACE;
    }
    if ((g_hero.state.control_mode == HERO_MODE_IDLE || g_hero.state.control_mode == HERO_MODE_CROUCH) &&
        g_hero.motion.yaw_rate == 0.0f && g_hero.air_frames.s == 0) {
        if (!(g_hero.attach_flags & ATTACH_YAW)) {
            pose_to_moby_space((int)g_hero.moby, g_hero.platform_moby, &g_hero.motion.pos, &g_hero.motion.rot, &carry,
                               &g_hero.attach_anchor_rot);
            g_hero.attach_flags |= ATTACH_YAW;
        }
    } else {
        g_hero.attach_flags &= ~ATTACH_YAW;
    }
    if (g_hero.attach_flags & (ATTACH_PLACE | ATTACH_YAW)) {
        mode = ATTACH_HOLD;
    }
    clear_u64_value(&carry);
    clear_u64_value(&carried_pos);
    if (frames_off != 0.0f) {
        full_speed = vector_length_xy(&g_hero.attached_moby_move);
        speed_z = g_hero.attached_moby_move.f[2];
        if (!(ride->flags & MOBY_RIDE_KEEP_SPEED)) {
            ApproachValue(&speed_z, 0.0f, g_frame_time_sq * 25.0f * frames_off);
            ApproachValue(&full_speed, 0.0f, (g_frame_time_sq + g_frame_time_sq) * frames_off);
            vec_set_length_xy(&carry, &g_hero.attached_moby_move, full_speed);
            carry.z = speed_z;
        } else {
            qcopy(&carry, &g_hero.attached_moby_move);
        }
        qcopy(&carried_pos, &carry);
    } else if (mode == ATTACH_FOLLOW) {
        RotateWithMoby((int)g_hero.moby, g_hero.platform_moby, &g_hero.motion.pos, &g_hero.motion.rot, &moved_pos,
                       &moved_rot);
        g_hero.motion.rot.f[2] = moved_rot.z;
        FastVecSub(&carry, &moved_pos, &g_hero.motion.pos);
        qcopy(&g_hero.attached_moby_move, &carry);
    } else if (mode == ATTACH_HOLD) {
        RotateWithMoby((int)g_hero.moby, g_hero.platform_moby, &g_hero.motion.pos, &g_hero.motion.rot, &turned_pos,
                       &turned_rot);
        pose_from_moby_space((int)g_hero.moby, g_hero.platform_moby, &g_hero.platform_local_pos,
                             &g_hero.attach_anchor_rot, &anchor_pos, &anchor_rot);
        pose_from_moby_space((int)g_hero.moby, g_hero.platform_moby, &g_hero.attach_anchor_alt_pos,
                             &g_hero.attach_anchor_rot, &edge_pos, &edge_rot);
        if ((g_hero.state.current == HERO_STATE_LOOK || g_hero.state.current == HERO_STATE_LOOK_WITH_WEAPON) &&
            g_hero.hide_hero != 0) {
            g_hero.motion.rot.f[2] = turned_rot.z;
        } else if (g_hero.attach_flags & ATTACH_YAW) {
            g_hero.motion.rot.f[2] = anchor_rot.z;
        } else {
            g_hero.motion.rot.f[2] = turned_rot.z;
        }
        if (g_hero.attach_flags & ATTACH_PLACE) {
            if ((unsigned int)(g_hero.state.current - HERO_STATE_LEDGE_HANG_ENTRY) < 2) {
                diff.x = FastCos(g_hero.ledge_normal_yaw) * HANG_FORWARD;
                diff.y = FastSin(g_hero.ledge_normal_yaw) * HANG_FORWARD;
                diff.z = 0.0f;
                FastVecAdd(&diff, &diff, &edge_pos);
                diff.z += HANG_UP;
                FastVecSub(&carry, &turned_pos, &g_hero.motion.pos);
                qcopy(&g_hero.ledge_hang_pos, &diff);
                g_hero.ledge_normal_yaw = fast_atan2(anchor_pos.x - edge_pos.x, anchor_pos.y - edge_pos.y);
            } else {
                float len;

                FastVecSub(&carry, &anchor_pos, &g_hero.motion.pos);
                len = FastVecLength(&carry);
                if (len < 0.0001f) {
                    clear_u64_value(&carry);
                    qcopy(&g_hero.motion.pos, &anchor_pos);
                } else if (2.0f < len) {
                    clear_u64_value(&carry);
                    g_hero.attach_flags &= ~ATTACH_YAW;
                    g_hero.attach_flags &= ~ATTACH_PLACE;
                }
                FastVecAdd(&g_hero.ledge_hang_pos, &g_hero.ledge_hang_pos, &carry);
                FastVecSub(&diff, &carry, &g_hero.motion.platform_carry);
                if (0.1f < FastVecLength(&diff)) {
                    g_hero.attach_flags &= ~ATTACH_PLACE;
                }
            }
        } else {
            FastVecSub(&carry, &turned_pos, &g_hero.motion.pos);
            qcopy(&carried_pos, &carry);
        }
        qcopy(&g_hero.attached_moby_move, &carry);
    }
    FastVecAdd(&g_hero.motion.platform_delta, &g_hero.motion.platform_delta, &carry);
    g_hero.motion.platform_delta.f[3] = FastSubRots(g_hero.motion.rot.f[2], old_yaw);
}

/* Keeps the hero inside the path they may not leave (path_constrain_pending), and notes when it had to push them. */
void resolve_hero_pending_path_clearance(void) {

    if (push_point_out_of_path_by_gravity(g_hero.path_constrain_pending, &g_hero.motion, &g_hero.motion,
                                          g_hero.capsule_radius) != 0) {
        g_hero.path_push_timer = 4;
    }
}
extern s32 level_game_mode MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;

/* ---- The items that always show, and cutscenes ---- */

/* The items that always show: the two of slot 4 and the one of slot 5 pulse in colour, and a joint of the last one
   turns. In a cutscene they do it slower. BUG: slot5_glow_phase starts from slot4_glow_phase2 each time, not from
   itself.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00231d08.c, FUN_L00_00234808. */
void animate_hero_slot4_and_slot5_visuals(void) {
    Moby *item, *item2, *slot5_item;
    s32 color;
    item = g_hero.items[4].moby;
    if (item) {
        if (level_game_mode == GAME_MODE_CUTSCENE)
            g_hero.slot4_glow_phase = FastAddRots(g_hero.slot4_glow_phase, g_frame_time * DEG(70));
        else
            g_hero.slot4_glow_phase = FastAddRots(g_hero.slot4_glow_phase, g_frame_time * DEG(120));
        item->glow_color = FastTweenColor(0xD2D2D2, 0x285050, FastSin(g_hero.slot4_glow_phase) * 0.5f + 0.5f);
    }
    item2 = g_hero.items[4].moby2;
    if (item2) {
        if (level_game_mode != GAME_MODE_CUTSCENE) {
            f32 phase;
            g_hero.slot4_glow_phase2 = phase = FastAddRots(g_hero.slot4_glow_phase2, g_frame_time * DEG(170));
            color = 0x1EE628;
            if (0.0f < phase && phase < DEG(110))
                color = 0x1E1ED2;
            item2->glow_color = FastTweenColor(item2->glow_color, color, 0.07f);
        } else {
            f32 phase;
            g_hero.slot4_glow_phase2 = phase = FastAddRots(g_hero.slot4_glow_phase2, g_frame_time * DEG(90));
            item2->glow_color = FastTweenColor(0x1E1ED2, 0x1E1E50, FastSin(phase) * 0.5f + 0.5f);
        }
    }
    slot5_item = g_hero.items[5].moby;
    if (slot5_item) {
        if (level_game_mode == GAME_MODE_CUTSCENE)
            g_hero.slot5_glow_phase = FastAddRots(g_hero.slot4_glow_phase2, g_frame_time * DEG(80));
        else
            g_hero.slot5_glow_phase = FastAddRots(g_hero.slot4_glow_phase2, g_frame_time * DEG(110));
        slot5_item->glow_color = FastTweenColor(0xAAC8AA, 0x965050, FastSin(g_hero.slot5_glow_phase) * 0.5f + 0.5f);
        if (slot5_item) {
            if (!g_hero.slot5_spin.attached)
                AttachManipulator(slot5_item, 0, &g_hero.slot5_spin.joint);
            else
                build_axis_rotation_quaternion(&g_hero.slot5_spin.quat, 0, g_hero.slot5_glow_phase);
        }
    }
}
extern char cutscene_state[];

extern void animate_hero_slot4_and_slot5_visuals(void);

/* In a cutscene: puts the items that always show on the hero of the scene (scene_hero) and makes them visible. The
   O2 Mask and the Pilot's Helmet of the scene get flag 0x800, whose meaning is not known. */
void update_hero_slot4_and_slot5_mobys(int scene_hero) {
    CutsceneState *scene;
    Hero *hero;
    Moby *moby;
    Moby *item;
    int i;
    if (level_game_mode == GAME_MODE_CUTSCENE || level_game_mode == GAME_MODE_SPACE) {
        scene = (CutsceneState *)cutscene_state;
        for (i = 0; i < scene->moby_count; i++) {
            moby = scene->mobys[i];
            if ((unsigned short)(moby->oclass - MOBY_CLASS_O2_MASK) < 2) {
                moby->flags |= 0x800;
            }
        }
        update_hero_world_matrices(scene_hero);
        update_hero_item_mobys();
        animate_hero_slot4_and_slot5_visuals();
        hero = &g_hero;
        item = hero->items[4].moby;
        if (item != 0) {
            item->flags &= ~MOBY_HIDDEN;
        }
        item = hero->items[4].moby2;
        if (item != 0) {
            item->flags &= ~MOBY_HIDDEN;
        }
        item = hero->items[5].moby;
        if (item != 0) {
            item->flags &= ~MOBY_HIDDEN;
        }
    }
}
extern float hero_scale SDATA(hero_scale);
extern int g_current_level_index MACRO_ADDR;

#define CUTSCENE_MAX_SCALE 1.33f

/* The hero of a cutscene (obj): their size as the game has it (hero_scale, 1.33 at most in space), the same for the
   Sonic Summoner, helmet and mask on the four levels where the scenes show them, and the glow, which turns orange and
   fast for a part of the first scene on Veldin (4 seconds from second 14). */
void HeroAttachManipulators(Moby *obj) {
    float scale = hero_scale;
    Manip *size;
    Hero *hero;
    Hero *glower;
    CutsceneState *scene;
    int bright, dark;
    float wave;
    if (level_game_mode == GAME_MODE_SPACE) {
        if (CUTSCENE_MAX_SCALE < scale)
            scale = CUTSCENE_MAX_SCALE;
    }
    size = (Manip *)hero_scale_manipulator;
    if (size->attached == 0) {
        AttachManipulator(obj, 24, size);
        size->scale.f[0] = scale;
        size->scale.f[1] = scale;
        size->scale.f[2] = scale;
    }
    if (g_current_level_index == LEVEL_ARIDIA || g_current_level_index == LEVEL_GASPAR ||
        g_current_level_index == LEVEL_POKITARU || g_current_level_index == LEVEL_GEMLIK) {
        int i;
        CutsceneState *scene2;
        for (i = 0; scene2 = (CutsceneState *)cutscene_state, i < scene2->moby_count; i++) {
            Moby *moby = ((CutsceneState *)cutscene_state)->mobys[i];
            if (moby != 0) {
                int oclass = moby->oclass;
                if (oclass == MOBY_CLASS_SONIC_SUMMONER || oclass == MOBY_CLASS_PILOTS_HELMET ||
                    oclass == MOBY_CLASS_O2_MASK) {
                    moby->scale = moby->pclass->scale * scale;
                }
            }
        }
    }
    hero = &g_hero;
    bright = 0x806E8C6E;
    dark = 0x805A3232;
    hero->glow_phase = FastAddRots(hero->glow_phase, g_frame_time * DEG(120));
    if (g_current_level_index == LEVEL_VELDIN1) {
        scene = (CutsceneState *)cutscene_state;
        if (scene->scene == 0) {
            if (scene->frame >= scale_ticks(835)) {
                if (scene->frame <= scale_ticks(1080)) {
                    bright = 0x806EAAFA;
                    dark = 0x80326E5A;
                    hero->glow_phase = FastAddRots(hero->glow_phase, g_frame_time * DEG(340));
                }
            }
        }
    }
    glower = &g_hero;
    wave = FastSin(glower->glow_phase);
    obj->glow_color = FastTweenColor(bright, dark, wave * 0.5f + 0.5f);
    update_hero_slot4_and_slot5_mobys((int)obj);
}

extern char source_bone4_joints_class1b1[];
extern char source_bone4_pose_buffer[];
extern char source_bone4_joints_default[];

/* Puts a moby on joint 4, the head, of the cutscene moby id, and gives it the pose of the head: the helmet, the
   mask, or the Sonic Summoner, which has more joints than those. */
void configure_moby_from_source_bone4(int id, Moby *moby) {
    float head[16] __attribute__((aligned(16)));
    Moby *item = moby;

    get_moby_joint_matrix_in_level(id, 4, head);
    qcopy(&item->pos, &head[12]);
    copy_matrix3x4(&item->rot_row0, head);
    refresh_moby_spatial_bounds_from_basis(item);
    if (item->oclass == MOBY_CLASS_SONIC_SUMMONER) {
        pack_pose(source_bone4_joints_class1b1, source_bone4_pose_buffer, item->pclass, 6, id);
    } else {
        pack_pose(source_bone4_joints_default, source_bone4_pose_buffer, item->pclass, 0, id);
    }
    /* KEPT: this order, and the four frame and seq bytes cleared as one word. */
    item->cur_frame_data = source_bone4_pose_buffer;
    *(int *)&item->anim_time = 0;
    item->next_frame_data = source_bone4_pose_buffer;
    *(int *)&item->frame = 0;
}

/* Moves the hero 0.75 back when the ground there is about as high (within 0.3), and lets them walk back to where they
   stood. */
void try_reposition_hero_on_nearby_ground(void) {
    Vec4 back;
    float ground;

    FastVecScale(back.f, g_hero.rot_matrix, -0.75f);
    FastVecAdd(back.f, back.f, g_hero.motion.pos.f);
    back.f[2] += 0.5f;
    ground = probe_ground_height(back.f, 0, 0.5f);
    back.f[2] = ground;
    if (absolute_float(g_hero.motion.pos.f[2] - ground) > 0.3f) {
        return;
    }
    request_hero_target_pose(g_hero.motion.pos.f, 1, g_hero.motion.rot.f[2]);
    qcopy(&g_hero.motion.pos, &back);
}
extern char health_hud_bank_data[];

/* Shows the nanotech at the top of the screen. */
void show_health_hud(void) {
    show_hud_element(HUD_SLOT_HEALTH, HUD_ICON_HEALTH, init_health_hud, update_health_hud, draw_health_hud,
                     health_hud_bank_data, 8);
}

/* No linked moby. That is all that the levels without a hoverboard need: they call this where Rilgar, which has one,
   calls hero_update_linked_target (assumed). So here the functions for the linked moby never do anything. */
void clear_hero_mapped_moby_animation_state(void) {
    Hero *base = &g_hero;
    *(int *)&base->linked_moby = 0;
    base->linked_anims = 0;
}
