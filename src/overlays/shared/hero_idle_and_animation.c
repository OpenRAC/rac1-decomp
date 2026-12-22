/* What the hero does around the moves themselves: help boxes, the start of a level, and everything that is laid over
   the animation. Starts at 0x00203E98.

   - Help box: ask for a message, close it, look one up.
   - Start: initialize_hero, reset_hero_to_idle, and the animation for standing still.
   - Joints: 31 records (hero_joint_eases, enum HeroJoint) turn, move or scale one joint each on top of the animation.
     Other code sets a target each frame, and the record eases to it. The blinks work with records of their own.
   - The whole frame: coordinate_hero_frame_update for Ratchet, update_hero_in_vehicle_mode for the other bodies.
   - Looks: glows, colours, bobbing, the squash of the Hologuise, footsteps, water, smoke, shadow.
   - Cheat codes, made of the hero's moves.
   - Probes: a wall ahead, a wall to jump from, a ledge to grab.

   docs/game/hero_motion.md tells how it fits together. */
#include "common.h"
#include "callees.h"
#include "enums/item_id.h"
#include "enums/hero_anim.h"
#include "enums/game_mode.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/vector.h"
#include "structs/hero.h"
#include "structs/target_info.h"
#include "structs/moby_ride.h"
#include "structs/records.h"
#include "structs/item_def.h"
#include "structs/help.h"
#include "structs/music.h"
#include "structs/collision.h"
#include "enums/cheat.h"
#include "structs/moby.h"
#include "game/render/draw.h"
#include "game/ui/help.h"
#include "game/moby/mobyfunc.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/effect_particle_updates.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/level_runtime_and_menus.h"
#include "overlays/shared/moby_ground_collision.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "data/shared_levels.h"
#include "structs/collision.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/hero_state.h"
#include "enums/hero_motion.h"
#include "structs/voice.h"
#include "asm_functions/executable.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_animation_slots.h"
#include "game/math/fastfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/ui/hud.h"
#include "game/system/stub.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "overlays/shared/alpha_fade_particle_updates.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/crates_and_veldin_ship.h"
#include "overlays/shared/hero_item_input_and_hud.h"
#include "enums/ground_type.h"
#include "structs/hero_attack.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/moby_anim.h"
#include "enums/help_record.h"

extern unsigned char hero_globals_base[] NOT_SDA;
extern unsigned char help_stats_base[] NOT_SDA;
extern CollisionHit coll_hit_result;
extern Hero g_hero;
extern struct HeroEase hero_joint_eases[];
extern struct MusicStreamState cd_read_state;

/* The moves that cheat codes are made of (cheat_input_sequences). A wrench attack counts as the first of its three
   swings plus which one it was. */
enum CheatMove {
    CHEAT_MOVE_FLIP_LEFT = 1,
    CHEAT_MOVE_FLIP_RIGHT = 2,
    CHEAT_MOVE_BACKFLIP = 3,
    CHEAT_MOVE_CROUCH_SWING = 4,
    CHEAT_MOVE_DOUBLE_JUMP = 5,
    CHEAT_MOVE_WRENCH_SLAM = 6,
    CHEAT_MOVE_CROUCH = 7, /* held for a second */
    CHEAT_MOVE_GLIDE = 8, /* the same */
    CHEAT_MOVE_WALL_JUMP = 9,
    CHEAT_MOVE_PACK_JUMP = 10,
    CHEAT_MOVE_RISE_THEN_FALL = 11
};
#define CHEAT_MOVE_COUNT 16 /* Hero.cheat_moves */

/* ---- The help box ---- */

extern char help_popup_state[] NOT_SDA;
#define POPUP (*(HelpState *)help_popup_state)
/* Sends the help box away, or forgets the message that waits. */
void HelpPopup_StepClose(void) {
    switch (POPUP.state) {
        case HELP_CLOSED:
            POPUP.pending = -1;
            break;
        case HELP_OPENING:
        case HELP_PROMPT:
            POPUP.state = HELP_CLOSING;
            POPUP.timer = 0;
            break;
        case HELP_GROWING:
            POPUP.state = HELP_CLOSING;
            POPUP.timer = 0;
            break;
        case HELP_FADE_IN:
            POPUP.state = HELP_FADE_OUT;
            POPUP.timer = 4 - POPUP.timer;
            break;
        case HELP_READING:
            POPUP.state = HELP_FADE_OUT;
            POPUP.timer = 0;
            break;
        case HELP_FADE_OUT:
        case HELP_CLOSING:
            break;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_00203ED8);
INCLUDE_ASM("asm/overlays", func_L00_00203F08);

/* Asks for help message `message`, whose use is counted in row `record` of help_records. Returns 1 when it will
   show, 0 when the box is busy, a voice still loads, or the message may not show any more (its count is at the top). */
int help_request(int message, int record) {
    int pending;
    struct MusicStreamState *music;
    if (POPUP.state != HELP_CLOSED)
        return 0;
    pending = POPUP.pending;
    if (pending != -1)
        return 0;
    music = &cd_read_state;
    if (music->secondary.handle != 0)
        return 0;
    if (music->queued_secondary_track != pending)
        return 0;
    if (((MoveUsage *)VIA_BASE(help_records))[record].count == 65535)
        return 0;
    POPUP.record = record;
    POPUP.pending = message;
    push_help_history(message);
    return 1;
}
extern HelpText *help_text_entries MACRO_ADDR;
/* Removes the help box at once, and stops its voice when that is the one that plays. */
void clear_active_help_record(void) {
    if (POPUP.state != HELP_CLOSED) {
        int voice = help_text_entries[POPUP.msg].voice;
        if (voice != -1) {
            struct MusicStreamState *music = &cd_read_state;
            if (voice == music->secondary.track - HELP_VOICE_FIRST_TRACK) {
                if ((unsigned)((unsigned short)music->secondary.state - STREAM_STOPPING) >= 2)
                    music->secondary.state = STREAM_STOP;
            }
        }
        POPUP.state = HELP_CLOSED;
        POPUP.pending = -1;
        POPUP.msg = -1;
        POPUP.timer = 0;
    }
}
/* Clears the top flag of all 148 help records: the second word of each. */
void clear_help_record_high_bits(void) {
    unsigned int *words = (unsigned int *)VIA_BASE(help_records);
    unsigned int *word;
    unsigned int mask = 0x7FFFFFFF /* all but the flag */;
    int i;

    word = words + 1;
    for (i = 147; i >= 0; i--) {
        *word &= mask;
        word += 2;
    }
}

extern void HelpPopup_StepClose(void);
/* Starts the hint of the jet camera: for 60 ticks, in place of the help box. */
void jet_camera_mode(void) {
    HelpState *popup = (HelpState *)help_popup_state;
    if (popup->jet_hint == 0) {
        popup->jet_hint = 1;
        popup->jet_hint_timer = scale_ticks(60);
        HelpPopup_StepClose();
        if (popup->state == HELP_CLOSED)
            popup->state = HELP_WAITING;
    }
}
extern char jet_camera_mode_setup_latch[];
/* Lets the jet camera set itself up again. */
void clear_jet_camera_mode_latch(void) {
    *(short *)jet_camera_mode_setup_latch = 0;
}
extern unsigned char help_id_pair_table[];

/* Finds `id` in one column (0 or 1) of the 150 help id pairs. Returns its row, or -1; *other gets the id in the
   other column. */
int lookup_help_id_pair(short id, int column, unsigned short *other) {
    char *table = (char *)help_id_pair_table;
    int other_offset;
    int row;
    for (row = 0, other_offset = 2; row < 150; other_offset += 4, row++) {
        int row_offset = row * 4;
        if (((short *)(table + row_offset))[column] == id) {
            if (column != 0) {
                other_offset = row_offset;
            }
            if (other != 0) {
                *other = *(unsigned short *)(other_offset + (int)table); /* KEPT: added the other way round */
            }
            return row;
        }
    }
    return -1;
}
INCLUDE_ASM("asm/overlays", func_L00_00205158);
/* Always -1. No C calls it. */
int libc_glue_close_level(void) {
    return -1;
}
/* ---- The start of a level, and standing still ---- */

extern Vec4 hero_spawn_pose[2]; /* position, rotation */

extern struct Moby *moby_array_start MACRO_ADDR;
extern struct Moby *level_mobys_end MACRO_ADDR;
extern s32 ship_level_entry_active MACRO_ADDR;
extern s32 hero_max_health MACRO_ADDR;

extern void update_hero_moby(void);

/* Makes the hero new for a level: all fields 0, then the first Ratchet moby of the level becomes their body. They
   start where it stands, on the ground, and that is also where they come back after dying, unless a ship brought
   them here. Health is full, all joints rest and no sound plays. The item ids are read into saved_items before and
   after the clear and never used.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00204c60.c, FUN_L00_00204c60. */
void initialize_hero(void) {
    s32 saved_items[HERO_ITEM_SLOTS];
    s32 i;
    struct Moby *moby;
    f32 ground_z;

    for (i = 0; i < HERO_ITEM_SLOTS; i++)
        saved_items[i] = g_hero.items[i].item_id;
    FastMemSet(&g_hero, 0, 8976); /* all of it */
    for (i = 0; i < HERO_ITEM_SLOTS; i++)
        saved_items[i] = g_hero.items[i].item_id;

    for (i = 0; &moby_array_start[i] < level_mobys_end; i++) {
        moby = &moby_array_start[i];
        if (moby->oclass == MOBY_CLASS_RATCHET) {
            g_hero.moby = moby;
            ground_z = probe_ground_height(&moby->pos, 0, 0.5f);
            if (ground_z > 0.0f)
                g_hero.moby->pos.z = ground_z;
            g_hero.moby->flags |= MOBY_NO_UPDATE;
            g_hero.own_moby = g_hero.moby;
            g_hero.motion.rot.f[2] = g_hero.moby->rot.z;
            qcopy(&g_hero.motion.pos, &g_hero.moby->pos);
            update_hero_ground_contact_and_surface_slopes();
            update_hero_moby();
            if (ship_level_entry_active == 0) {
                qcopy(&hero_spawn_pose[0], &g_hero.motion.pos);
                qcopy(&hero_spawn_pose[1], &g_hero.motion.rot);
            }
            break;
        }
    }
    if (chosen_items == 0)
        chosen_items = ITEM_BOMB_GLOVE;

    for (i = 0; i < HERO_EASE_COUNT; i++) {
        hero_joint_eases[i].attached = 0;
        clear_u64_value(&hero_joint_eases[i].rot_target);
        clear_u64_value(&hero_joint_eases[i].rot);
        clear_u64_value(&hero_joint_eases[i].rot_vel);
        clear_u64_value(&hero_joint_eases[i].pos_target);
        clear_u64_value(&hero_joint_eases[i].pos);
        clear_u64_value(&hero_joint_eases[i].pos_vel);
    }
    for (i = 0; i < 8; i++)
        g_hero.sound_slots[i] = -1;
    g_hero.health.hp = hero_max_health;
    g_hero.reach_distance = 2.125f;
    g_hero.reach_height = 1.25f;
    g_hero.health.vehicle_mode_hp = 4;
    g_hero.health.saved_hp = g_hero.health.hp;
    g_hero.idle_look_timer = random_int_between(scale_ticks(180), scale_ticks(300));
    g_hero.idle_look_ease_rate = 0.007f;
    g_hero.idle_look_damping = 0.3f;
    g_hero.height_probe_pitch = 0.97f;
}

/* Stands the hero up: the size, the speed and the state of one who stands still. capsule_bottom and capsule_top are
   how high over the feet the middles of the lowest and the highest ball of the collision capsule are. */
void reset_hero_to_idle(void) {
    g_hero.capsule_top = 0.8f;
    g_hero.capsule_radius = 0.45f;
    g_hero.capsule_top_target = 0.8f;
    g_hero.capsule_bottom = 0.7f;
    g_hero.capsule_bottom_target = 0.7f;
    g_hero.vent_updraft = 0;
    g_hero.state.current = HERO_STATE_IDLE;
    ((int *)VIA_BASE(chosen_items))[2] = 0; /* the third word from it */
    g_hero.anim_frame_rate = 1.0f;
    clear_hero_queued_animation();
    HeroEnterMoveState(HERO_STATE_IDLE, 1);
}
extern ItemDef item_defs[] NOT_SDA;

/* The animation for standing still: hurt with one health left, on ice, or 0 (HERO_ANIM_IDLE). With with_item set
   also the one for the item in use, unless a wall is so near that the arms are lifted. Clank, Giant Clank and the
   Hologuise always get 0, which is theirs too. */
int hero_idle_sequence(int with_item){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_idle_sequence.inc"
#undef HERO_LEVEL
}

/* Gives the animation back as it is. */
int return_hero_animation_id_unchanged(int anim) {
    return anim;
}

/* Takes health from the hero and shows what is left. However large the damage, one point goes; a negative one gives
   health back.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00203b18.c, FUN_L00_002050c0. */
void hero_change_health(s32 damage) {
    if (damage) {
        int hp;
        if (damage >= 2)
            damage = 1;
        hp = g_hero.health.hp - damage;
        g_hero.health.hp = hp;
        if (hp < 0)
            g_hero.health.hp = 0;
        show_health_hud();
    }
}
extern int g_hero_moby;
extern int hero_slot_three_secondary_moby;
extern int g_hero_item_slot0_moby;
/* ---- Joints that turn on top of the animation ---- */

/* The moby whose joint a HeroEase record of this kind moves: 0 Ratchet, 1 Clank or the pack on the back, 2 Clank, 3
   Giant Clank, 4 the Hologuise (these three are the hero's moby too, while the player is them), 5 the item in the
   hand. The kinds are read from the records in the data. */
int get_hero_easing_moby_by_kind(int kind) {
    if (kind == 0 || kind == 2 || kind == 3 || kind == 4)
        return g_hero_moby;
    if (kind == 1)
        return hero_slot_three_secondary_moby;
    if (kind == 5) {
        return g_hero_item_slot0_moby;
    } else {
        return 0;
    }
}
INCLUDE_ASM("asm/overlays", func_L00_00205754);
INCLUDE_ASM("asm/overlays", func_L00_00205768);
INCLUDE_ASM("asm/overlays", func_L00_00205778);
extern unsigned char gCheats[] MACRO_ADDR;
extern float g_frame_scale_sq_r __asm__("D_0015EE64") MACRO_ADDR;

extern float SpringAngle_v(void *, void *, float, float, float, float, int) __asm__("func_L00_0025CCF0");

/* Eases one record to its targets and gives the result to its joint. The targets count for one frame: whoever wants
   the joint turned sets them again each frame, and else it eases back. A record at rest (all targets 0 and nearly
   there) lets the joint go, so that the animation alone moves it. As Ratchet the records of the other bodies are left
   alone, and as another body those of Ratchet. */
void update_hero_easing_record(char *record) {
    struct HeroEase *ease = (struct HeroEase *)record;
    int moby = get_hero_easing_moby_by_kind(ease->kind);

    if (moby == 0)
        return;
    if (((Hero *)VIA_BASE(g_hero))->vehicle_mode == 0) {
        if (ease->kind == 4 || ease->kind == 2 || ease->kind == 3)
            return;
    } else {
        if (ease->kind == 0)
            return;
    }
    if (ease->rot_target.f[0] == 0.0f && ease->rot_target.f[1] == 0.0f && ease->rot_target.f[2] == 0.0f &&
        ease->pos_target.f[0] == 0.0f && ease->pos_target.f[1] == 0.0f && ease->pos_target.f[2] == 0.0f &&
        absolute_float(ease->pos.f[0]) < 0.003f && absolute_float(ease->pos.f[1]) < 0.003f &&
        absolute_float(ease->pos.f[2]) < 0.003f && ease->scale == 1.0f && absolute_float(ease->rot.f[0]) < 0.005f &&
        absolute_float(ease->rot.f[1]) < 0.005f && absolute_float(ease->rot.f[2]) < 0.005f) {
        if (ease->attached != 0)
            DetachManipulator(moby, ease);
    } else {
        if (gCheats[CHEAT_MIRRORED_HERO] != 0) {
            ease->rot_target.f[0] = -ease->rot_target.f[0];
            ease->rot_target.f[2] = -ease->rot_target.f[2];
            ease->pos.f[1] = -ease->pos.f[1];
        }
        SpringAngle_v(&ease->rot.f[0], &ease->rot_vel.f[0], ease->rot_target.f[0], ease->accel * g_frame_scale_sq_r,
                      ease->max_speed * g_frame_scale_sq_r, 0.0f, 2);
        SpringAngle_v(&ease->rot.f[1], &ease->rot_vel.f[1], ease->rot_target.f[1], ease->accel * g_frame_scale_sq_r,
                      ease->max_speed * g_frame_scale_sq_r, 0.0f, 2);
        SpringAngle_v(&ease->rot.f[2], &ease->rot_vel.f[2], ease->rot_target.f[2], ease->accel * g_frame_scale_sq_r,
                      ease->max_speed * g_frame_scale_sq_r, 0.0f, 2);
        Spring(&ease->pos.f[0], &ease->pos_vel.f[0], ease->pos_target.f[0], ease->accel, ease->max_speed, 0.0f);
        Spring(&ease->pos.f[1], &ease->pos_vel.f[1], ease->pos_target.f[1], ease->accel, ease->max_speed, 0.0f);
        Spring(&ease->pos.f[2], &ease->pos_vel.f[2], ease->pos_target.f[2], ease->accel, ease->max_speed, 0.0f);
        if (ease->attached == 0)
            AttachManipulator(moby, ease->attach_joint, ease);
        build_quaternion_from_axis_rotations(&ease->quat, &ease->rot);
        qcopy(&ease->translation, &ease->pos);
        ease->scale3.f[0] = ease->scale;
        ease->scale3.f[1] = ease->scale;
        ease->scale3.f[2] = ease->scale;
    }
    clear_u64_value(&ease->pos_target);
    clear_u64_value(&ease->rot_target);
    ease->scale = 1.0f;
}
extern void update_hero_easing_record(char *p);

/* Runs all 31 records. An address in an int, as retail compares them signed. */
void update_hero_easing_records(void) {
    int record = (int)hero_joint_eases;
    int end = (int)hero_joint_eases + HERO_EASE_COUNT * sizeof(struct HeroEase);

    do {
        update_hero_easing_record((char *)record);
        record += sizeof(struct HeroEase);
    } while (record < end);
}

/* Lets all joints go and forgets the targets of all 31 records.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_00203b18.c, FUN_L00_00205538. */
void reset_hero_easing_records(void) {
    s32 i;
    struct HeroEase *eases = (char *)hero_joint_eases;
    char *pos_target = (char *)&eases->pos_target;
    char *rot_target = (char *)&eases->rot_target;
    for (i = 0; i < HERO_EASE_COUNT; i++) {
        struct HeroEase *ease = &hero_joint_eases[i];
        if (ease->attached != 0) {
            s32 moby = get_hero_easing_moby_by_kind(ease->kind);
            if (moby != 0)
                DetachManipulator(moby, ease);
        }
        clear_u64_value(&hero_joint_eases[i].rot);
        clear_u64_value(rot_target);
        rot_target += sizeof(struct HeroEase);
        clear_u64_value(pos_target);
        pos_target += sizeof(struct HeroEase);
        ease->scale = 1.0f;
    }
}
extern int level_frame_counter MACRO_ADDR;

/* The clock of the blinks. When rand_timer.deadline is past it starts one (fired = 1) and picks the next: 20 ticks,
   plus two random numbers below `range`. With range 0 it waits. */
void update_hero_random_timer(void) {
    if (g_hero.rand_timer.fired == 0) {
        if (g_hero.rand_timer.range == 0) {
            g_hero.rand_timer.deadline = level_frame_counter + scale_ticks(30);
        } else if (level_frame_counter > g_hero.rand_timer.deadline) {
            int pause, first_random;
            g_hero.rand_timer.fired = 1;
            pause = scale_ticks(20);
            first_random = random_integer_below(g_hero.rand_timer.range);
            g_hero.rand_timer.deadline =
                level_frame_counter + pause + first_random + random_integer_below(g_hero.rand_timer.range);
        }
    }
}
void update_hero_random_timer(void);
typedef u32 Quad_56a8 __attribute__((mode(TI), aligned(16)));
extern Quad_56a8 l00_hero_random_manipulator_initial_quaternions[];
extern Quad_56a8 l00_hero_random_manipulator_initial_scales[];
extern Quad_56a8 l00_hero_random_manipulator_initial_translations[];
extern s32 hero_random_manipulator_attachment_indices[];
extern f32 hero_random_manipulator_blend_by_phase[];

#define BLINK_FRAMES 11
#define BLINK_JOINTS 7

/* Lets the body follow the head a little: a quarter of its yaw and a third of its pitch, and less while the idle
   fidgets play (animations 1 and 2). Then the blink (assumed): when rand_timer fires, seven joints of the face go to
   another pose and back in 11 frames, as far as hero_random_manipulator_blend_by_phase says.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00203b18.c, FUN_L00_002056a8. */
void update_hero_rotation_targets_and_random_manipulators(void) {

    {
        hero_joint_eases[HERO_JOINT_BODY].rot_target.f[2] = hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] * 0.25f;
        if (hero_joint_eases[HERO_JOINT_BODY].rot_target.f[2] > DEG(8.5))
            hero_joint_eases[HERO_JOINT_BODY].rot_target.f[2] = DEG(8.5);
        else if (hero_joint_eases[HERO_JOINT_BODY].rot_target.f[2] < -DEG(8.5))
            hero_joint_eases[HERO_JOINT_BODY].rot_target.f[2] = -DEG(8.5);
    }
    hero_joint_eases[HERO_JOINT_BODY].rot_target.f[1] = hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] / 2.8f;
    if (hero_joint_eases[HERO_JOINT_BODY].rot_target.f[1] > DEG(17))
        hero_joint_eases[HERO_JOINT_BODY].rot_target.f[1] = DEG(17);
    if (hero_joint_eases[HERO_JOINT_BODY].rot_target.f[1] < -DEG(10))
        hero_joint_eases[HERO_JOINT_BODY].rot_target.f[1] = -DEG(10);
    if ((u32)(g_hero.moby->next_seq - 1) < 2) {
        if (hero_joint_eases[HERO_JOINT_BODY].rot_target.f[2] > DEG(2))
            hero_joint_eases[HERO_JOINT_BODY].rot_target.f[2] = DEG(2);
        if (hero_joint_eases[HERO_JOINT_BODY].rot_target.f[2] < -DEG(2))
            hero_joint_eases[HERO_JOINT_BODY].rot_target.f[2] = -DEG(2);
        if (hero_joint_eases[HERO_JOINT_BODY].rot_target.f[1] > DEG(7))
            hero_joint_eases[HERO_JOINT_BODY].rot_target.f[1] = DEG(7);
        if (hero_joint_eases[HERO_JOINT_BODY].rot_target.f[1] < -DEG(7))
            hero_joint_eases[HERO_JOINT_BODY].rot_target.f[1] = -DEG(7);
    }
    update_hero_random_timer();
    if (g_hero.rand_timer.fired == 0)
        return;
    g_hero.rand_timer.fired++;
    if (g_hero.rand_timer.fired > BLINK_FRAMES)
        g_hero.rand_timer.fired = 0;
    if (g_hero.rand_timer.fired == 0) {
        s32 i;
        for (i = 0; i < BLINK_JOINTS; i++) {
            if (g_hero.manipulators[i].attached != 0)
                DetachManipulator((s32)g_hero.moby, &g_hero.manipulators[i]);
        }
    } else {
        s32 i;
        s32 j;
        for (i = 0; i < BLINK_JOINTS; i++) {
            if (g_hero.manipulators[i].attached == 0) {
                AttachManipulator(g_hero.moby, hero_random_manipulator_attachment_indices[i], &g_hero.manipulators[i]);
                g_hero.manipulators[i].absolute = 1;
                qcopy(&g_hero.manipulators[i].quat, &l00_hero_random_manipulator_initial_quaternions[i]);
                qcopy(&g_hero.manipulators[i].scale, &l00_hero_random_manipulator_initial_scales[i]);
                qcopy(&g_hero.manipulators[i].translation, &l00_hero_random_manipulator_initial_translations[i]);
            }
        }
        for (j = 0; j < BLINK_JOINTS; j++)
            g_hero.manipulators[j].blend = hero_random_manipulator_blend_by_phase[g_hero.rand_timer.fired];
    }
}
#define CLANK_BLINK_FRAMES 21
#define CLANK_BLINK_JOINTS 4

extern s32 truncate_float_to_s32(f32);

extern unsigned char gCheats[] MACRO_ADDR;
extern int sound_volume MACRO_ADDR;
extern short hero_extra_manipulator_attachment_indices;
extern Quad_56a8 hero_extra_manipulator_initial_quaternions[];
extern Quad_56a8 hero_extra_manipulator_initial_scales[];
extern Quad_56a8 hero_extra_manipulator_initial_translations[];
extern f32 hero_extra_manipulator_blend_by_phase[];

/* The glow of Clank, on Ratchet's back or as the player. It goes from dark to light green and back every 110 frames.
   With one health left the red part is stronger, and hurt_glow_timer mixes red in after a hit. Then, only on the
   back, the blink of Clank now and then (assumed), which works like Ratchet's. The cheat for a big head eases to its
   size here too. */
void update_hero_glow_and_extra_manipulators(void) {
    Hero *hero;
    Moby *clank;
    s32 alpha, blue_raw, green_raw, red, blue, green, red_wave, green_wave, blue_wave, period, shortest, delay;
    f32 period_f, phase, wave, wave24;

    if (gCheats[CHEAT_BIG_HEAD_CLANK] != 0)
        ApproachValue((float *)((char *)&sound_volume + 40) /* KEPT: big_head_clank_scale */, 1.8f, 0.05f);
    else
        ApproachValue((float *)((char *)&sound_volume + 40) /* KEPT: big_head_clank_scale */, 1.0f, 0.05f);

    hero = (Hero *)((u8 *)&g_hero);
    if ((u8)(hero->vehicle_mode - HERO_AS_CLANK) < 2)
        clank = *(u8 **)&hero->moby;
    else {
        if (hero->pack_disabled != 0)
            return;
        clank = *(u8 **)&hero->items[3].moby2;
    }
    if (clank == 0)
        return;
    clank->flags |= MOBY_GLOWS;
    alpha = 128;
    green = 136;
    red = 56;
    if (g_hero.health.hp == 1)
        red = green;
    period = scale_ticks(110);
    period_f = IntToFloat(period);
    phase = (f32)(level_frame_counter % period) / period_f;
    phase = phase + phase;
    phase = phase * DEG(180);
    wave = FastSin(phase + -DEG(180));
    wave24 = wave * 24.0f;
    red_wave = truncate_float_to_s32(wave24) + 12;
    red = red + red_wave;
    green_raw = truncate_float_to_s32(wave * 48.0f);
    green_wave = green_raw + 24;
    blue_raw = truncate_float_to_s32(wave24);
    green = green_raw + 160;
    blue_wave = blue_raw + 12;
    blue = blue_raw + 76;
    if (g_hero.hurt_glow_timer != 0) {
        f32 amount = 1.0f;
        s32 fade_in = scale_ticks(5);
        s32 fade_out = scale_ticks(20);
        s32 left = g_hero.hurt_glow_timer;

        if (scale_ticks(45) - fade_in < left) {
            amount = IntToFloat(scale_ticks(45) - g_hero.hurt_glow_timer);
            amount = amount / IntToFloat(fade_in);
        }
        if (g_hero.hurt_glow_timer < fade_out) {
            amount = IntToFloat(g_hero.hurt_glow_timer);
            amount = amount / IntToFloat(fade_out);
        }
        red = red - truncate_float_to_s32((f32)red_wave * amount);
        green = green - truncate_float_to_s32((f32)green_wave * amount);
        blue = blue - truncate_float_to_s32((f32)blue_wave * amount);
        red = red + truncate_float_to_s32(amount * 112.0f);
        green = green - truncate_float_to_s32(amount * 72.0f);
    }
    clank->glow_color = (alpha << 24) | (blue << 16) | (green << 8) | red;
    if (g_hero.vehicle_mode != HERO_AS_RATCHET)
        return;
    if (FastDecTimer(&g_hero.clank_blink_delay) && clank->next_seq == CLANK_ANIM_IDLE_FIDGET) {
        shortest = scale_ticks(50);
        delay = random_int_between(shortest, scale_ticks(200));
        g_hero.clank_blink_delay = delay;
        g_hero.clank_blink_phase = 1;
    }
    if (g_hero.clank_blink_phase == 0)
        return;
    g_hero.clank_blink_phase++;
    if (g_hero.clank_blink_phase > CLANK_BLINK_FRAMES)
        g_hero.clank_blink_phase = 0;
    if (g_hero.clank_blink_phase == 0) {
        s32 i;
        for (i = 0; i < CLANK_BLINK_JOINTS; i++) {
            if (g_hero.clank_manipulators[i].attached != 0)
                DetachManipulator((s32)clank, &g_hero.clank_manipulators[i]);
        }
    } else {
        s32 i;
        s32 j;
        for (i = 0; i < CLANK_BLINK_JOINTS; i++) {
            if (g_hero.clank_manipulators[i].attached == 0) {
                AttachManipulator(clank, ((s32 *)&hero_extra_manipulator_attachment_indices)[i],
                                  &g_hero.clank_manipulators[i]);
                g_hero.clank_manipulators[i].absolute = 1;
                qcopy(&g_hero.clank_manipulators[i].quat, &hero_extra_manipulator_initial_quaternions[i]);
                qcopy(&g_hero.clank_manipulators[i].scale, &hero_extra_manipulator_initial_scales[i]);
                qcopy(&g_hero.clank_manipulators[i].translation, &hero_extra_manipulator_initial_translations[i]);
                FastVecScale(&g_hero.clank_manipulators[i].translation, &g_hero.clank_manipulators[i].translation,
                             clank->scale);
            }
        }
        for (j = 0; j < CLANK_BLINK_JOINTS; j++)
            g_hero.clank_manipulators[j].blend = hero_extra_manipulator_blend_by_phase[g_hero.clank_blink_phase];
    }
}
extern unsigned char gHaveMorphORay[] NOT_SDA;

/* Shows the exclamation mark of the Metal Detector while a hidden bolt spot is within 20 units. The spots put their
   distance into detector_target_dist during the frame, the nearest wins, so it starts far away again here. */
void update_metal_detector_hud(void) {
    if (HAVE_METAL_DETECTOR == 0) {
        g_hero.metal_detector_near = 0;
        return;
    }
    if (g_hero.detector_target_dist < 20.0f && *(int *)&g_hero.metal_detector_target != 0) {
        g_hero.metal_detector_near = 1;
    } else {
        g_hero.metal_detector_near = 0;
    }
    g_hero.detector_target_dist = 100000.0f; /* none */
    *(int *)&g_hero.metal_detector_target = 0;
    if (g_hero.metal_detector_near != 0) {
        show_hud_element(HUD_SLOT_NOTICE, HUD_ICON_NOTICE, (int)init_hud_counter_32x32, (int)update_notice_hud,
                         (int)draw_notice_hud, (int)&g_hero.metal_detector_near, 1);
    }
}

extern int g_current_level_index MACRO_ADDR;

/* Points of the models that moby_point_position finds. */
#define RATCHET_POINT_FEET 22 /* and 23, the other foot */

/* One footstep: the sound for the ground, which is another one in the Magneboots, and on plain snow on Hoven a
   footprint 0.15 ahead of the foot. foot is 0 or 1; they are points 22 and 23 of Ratchet's model. */
void emit_hero_animation_voice_and_ground_particle(int ground, int foot, int with_sound) {
    float print[3];
    if (with_sound != 0) {
        int magneboots = 0;
        Moby *boots = g_hero.items[1].moby;
        if (boots != 0)
            magneboots = boots->oclass == MOBY_CLASS_MAGNEBOOTS;
        play_footstep(ground, foot, magneboots, 0, *(int *)&g_hero.moby);
    }
    if (g_current_level_index == LEVEL_HOVEN) {
        if (g_hero.ground_sound_class == 0 && *(int *)&g_hero.ground_moby == 0) {
            float ahead = 0.15f;
            moby_point_position(*(void **)&g_hero.moby, foot + RATCHET_POINT_FEET, print);
            print[0] += FastCos(g_hero.motion.rot.f[2]) * ahead;
            print[1] += FastSin(g_hero.motion.rot.f[2]) * ahead;
            print[2] = probe_ground_height(print, 0, 0.5f) + 0.04f;
            spawn_footprint_particle(print, g_hero.motion.rot.f[2], foot == 0);
        }
    }
}
extern void emit_hero_animation_voice_and_ground_particle(int, int, int);

/* Makes the footsteps of walking and running, at the frames where a foot comes down. The first quarter of a second
   of a run is still; its first step comes at 22 ticks. */
void dispatch_hero_animation_timed_events(void) {
    int ground;
    int anim;
    if (g_hero.state.current == HERO_STATE_RUN) {
        if (g_hero.state_timer < scale_ticks(15)) {
            return;
        }
    }
    ground = g_hero.ground_sound_class;
    if (g_hero.state.current == HERO_STATE_RUN) {
        if (g_hero.state_timer == scale_ticks(22)) {
            emit_hero_animation_voice_and_ground_particle(ground, 0, 1);
        }
    }
    anim = g_hero.moby->next_seq;
    switch (anim) {
        case HERO_ANIM_WALK:
            if (g_hero.anim_changing != 0) {
                return;
            }
            if (test_hero_animation_frame_window(49.5f) != 0) {
                emit_hero_animation_voice_and_ground_particle(ground, 0, 1);
            }
            if (test_hero_animation_frame_window(17.0f) != 0) {
                emit_hero_animation_voice_and_ground_particle(ground, 1, 1);
            }
            break;
        case HERO_ANIM_RUN:
            if (g_hero.anim_changing != 0) {
                return;
            }
            if (test_hero_animation_frame_window(12.5f) != 0) {
                emit_hero_animation_voice_and_ground_particle(ground, 0, 1);
            }
            if (test_hero_animation_frame_window(1.0f) != 0) {
                emit_hero_animation_voice_and_ground_particle(ground, 1, 1);
            }
            break;
    }
}

/* ---- The frame when the player is not Ratchet ---- */

/* Keeps Ratchet's own moby on the back of Giant Clank (joint 5), sitting still in an animation for it. It hides when
   Giant Clank does. */
void update_hero_bone_attachment(void) {
    long joint[8];
    Hero *hero = &g_hero;
    Moby *ratchet = *(Moby **)&hero->own_moby;
    Moby *giant;
    ((char *)ratchet)[127] = 0;
    giant = hero->moby;
    if (((giant->flags ^ MOBY_HIDDEN) & MOBY_HIDDEN) != 0) {
        get_moby_joint_matrix_in_level(giant, 5, joint);
        qcopy(&ratchet->pos, (char *)joint + 48 /* its place */);
        copy_matrix3x4(&ratchet->rot_row0, joint);
        matrix_to_euler(joint, &ratchet->rot);
        ratchet->flags = ratchet->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM);
        MobyBlendAnimation(ratchet, RATCHET_ANIM_ON_GIANT_CLANK, 0, scale_ticks(10));
        MobyAnimAdvance(ratchet);
        moby_build_matrix(ratchet);
    } else {
        ratchet->flags = ratchet->flags | (MOBY_HIDDEN | MOBY_NO_ANIM);
    }
}

extern void apply_hero_ground_effects(void);
extern void check_ledge_grab(void);

extern void update_hero_easing_records(void);
extern void update_hero_vehicle_moby(void);
extern void update_screen_fade(void);
extern void apply_hero_and_item_scale_sequence(void);
extern void update_hero_glow_and_extra_manipulators(void);
extern void update_hero_bone_attachment(void);

extern void enqueue_hero_glow_draw_callback_once(void);

extern int truncate_float_to_s32(float);

extern void update_hero_moby_probed_height_bounds(void);

extern float sound_volume_r[] __asm__("D_0015EEF0") MACRO_ADDR;
extern float g_frame_time MACRO_ADDR;
extern float frame_scale MACRO_ADDR;


/* The hero's frame when the player is Clank, Giant Clank or in the Hologuise (vehicle_mode). The moves come first,
   and any of them may end it, so it looks at vehicle_mode again. Clank: the two mobys of this body, the pack and the
   glow at the tip of the antenna, which pulses red and flashes in another colour when antenna_flash_request asks for
   it. Giant Clank: Ratchet on the back, and the glow. Hologuise: a green pulse, faster when a Sentrybot is on alert
   (glow_pulse_level), and red at level 2, and taking it off, by choosing another item or by standing on magnet ground
   with the Magneboots owned. */
void update_hero_in_vehicle_mode(void) {
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#define sound_volumes sound_volume_r
#include "overlays/shared/hero_vehicle_frame.inc"
#undef HERO_LEVEL
#undef sound_volumes
}

extern char voice_pool[];

/* Stops the sounds in the hero's eight sound slots and empties the slots. A slot may only be stopped while its voice
   (voice_pool) still plays for the moby that the slot was started for: the voice may have gone to someone else
   since. A slot without a moby means the hero's. Needs -fno-sched-interblock (config/file_cflags.txt). */
void release_and_clear_hero_voice_slots(void) {
    int i;
    int *slot;
    Hero *hero;
    int voice;
    int none;
    int moby_offset;
    Moby **mobys;
    Moby *owner;
    unsigned char playing;
    hero = &g_hero;
    slot = hero->sound_slots;
    moby_offset = 0;
    none = -1;
    mobys = hero->sound_slot_mobys;
    for (i = 7; i >= 0; slot++, i--, moby_offset += 4) {
        voice = *slot;
        owner = *(Moby **)(moby_offset + (int)mobys); /* KEPT: mobys[i], added the other way round */
        if (owner != 0) {
            if (voice != none) {
                if (((VoicePoolRow *)(voice_pool + voice * sizeof(SoundVoice)))->owner != owner) {
                    *slot = none;
                    continue;
                }
                playing = ((VoicePoolRow *)(voice_pool + voice * sizeof(SoundVoice)))->state;
                goto test;
            }
        } else {
            if (voice != none) {
                if (((VoicePoolRow *)(voice_pool + voice * sizeof(SoundVoice)))->owner != hero->moby) {
                    *slot = none;
                    continue;
                }
                playing = ((VoicePoolRow *)(voice_pool + voice * sizeof(SoundVoice)))->state;
            test:
                if (playing != 0) {
                    Sound_StopSlot(voice);
                }
            }
        }
        *slot = none;
    }
}

extern MoveUsage help_records[];
extern unsigned short usage_stats_entry21_count NOT_SDA;
extern unsigned char item_available[] NOT_SDA;

/* Asks for two help messages, each only until it was shown once: the jets of the Hydro-Pack in water, and how to set
   up the quick select once the hero has nine things for the hand besides the wrench and the Drone Device. The second
   is looked at every 128 frames. */
void check_hero_item_reward_conditions(void) {
    int i, owned;
    if (help_records[HELP_RECORD_HYDRO_PACK_JETS].count == 0 && item_available[ITEM_HYDRO_PACK] != 0 &&
        is_hero_in_water_or_dying() != 0) {
        help_request(HELP_HYDRO_PACK_JETS, HELP_RECORD_HYDRO_PACK_JETS);
    }
    if (level_frame_counter <= 0)
        return;
    if (level_frame_counter & 127)
        return;
    if (help_records[HELP_RECORD_QUICK_SELECT_SETUP].count != 0)
        return;
    if (usage_stats_entry21_count != 0)
        return;
    owned = 0;
    for (i = 0; i < 37; i++) {
        if (item_defs[i].slot == 0 && i != ITEM_WRENCH && i != ITEM_DRONE_DEVICE && item_available[i] != 0)
            owned++;
    }
    if (owned >= 9)
        help_request(HELP_QUICK_SELECT_SETUP, HELP_RECORD_QUICK_SELECT_SETUP);
}
extern int challenge_mode MACRO_ADDR;
extern int challenge_mode_count MACRO_ADDR;
extern unsigned char selector_available[] MACRO_ADDR;
extern unsigned char cheat_input_sequences[][16];

/* The cheat codes. Each flip, jump, crouch or swing of the hero is a move, counted once when it has gone on for a
   quarter of a second (a crouch or glide: one second). The last 16 are kept in a ring, and when they end with the
   moves of a cheat (cheat_input_sequences, 0 ends each) it goes on or off. Only in challenge mode. In a mirrored
   level left and right change places, so that the player still presses the same. */
void scan_hero_input_sequences(void) {
    int move;
    int cheat;
    if (challenge_mode == 0 && challenge_mode_count == 0)
        return;
    move = 0;
    if (g_hero.state_timer == scale_ticks(15)) {
        if (g_hero.state.control_mode == HERO_MODE_JUMP) {
            int b = g_hero.state.current;
            if (b == HERO_STATE_HIGH_JUMP) {
                int dir = g_hero.high_jump_dir;
                if (dir == STICK_LEFT) {
                    move = CHEAT_MOVE_FLIP_LEFT;
                    if (gCheats[CHEAT_MIRRORED_LEVELS])
                        move = CHEAT_MOVE_FLIP_RIGHT;
                } else if (dir == STICK_RIGHT) {
                    move = CHEAT_MOVE_FLIP_RIGHT;
                    if (gCheats[CHEAT_MIRRORED_LEVELS])
                        move = CHEAT_MOVE_FLIP_LEFT;
                } else if (dir == STICK_BACK) {
                    move = CHEAT_MOVE_BACKFLIP;
                }
            } else if (b == HERO_STATE_WALL_JUMP) {
                move = CHEAT_MOVE_WALL_JUMP;
            } else if (b == HERO_STATE_PACK_JUMP) {
                move = CHEAT_MOVE_PACK_JUMP;
            } else if (b == HERO_STATE_DOUBLE_JUMP) {
                move = CHEAT_MOVE_DOUBLE_JUMP;
            }
        } else if (g_hero.state.control_mode == HERO_MODE_ATTACK) {
            int b = g_hero.state.current;
            if (b == HERO_STATE_WRENCH_SLAM) {
                move = CHEAT_MOVE_WRENCH_SLAM;
            } else if (b == HERO_STATE_WRENCH_COMBO) {
                move = g_hero.attack_record + WRENCH_ANIM_ATTACK;
            } else if (b == HERO_STATE_WRENCH_THROW) {
                move = CHEAT_MOVE_CROUCH_SWING;
            }
        } else if (g_hero.state.current == HERO_STATE_THRUSTER_SLAM) {
            move = CHEAT_MOVE_RISE_THEN_FALL;
        }
    } else if (g_hero.state_timer == scale_ticks(60)) {
        if (g_hero.state.current == HERO_STATE_CROUCH) {
            move = CHEAT_MOVE_CROUCH;
        } else if (g_hero.state.current == HERO_STATE_PACK_GLIDE) {
            move = CHEAT_MOVE_GLIDE;
        }
    }
    if (move == 0)
        return;
    {
        Hero *record = &g_hero;
        unsigned char *moves = record->cheat_moves;
        moves[record->cheat_moves_index] = move;
        record->cheat_moves_index += 1;
        for (cheat = 0; cheat < 12; cheat++) {
            unsigned char *b = g_hero.cheat_moves;
            int length = 0;
            int matched;
            int at;
            while (cheat_input_sequences[cheat][length] != 0)
                length++;
            if (length == 0)
                continue;
            at = g_hero.cheat_moves_index - length;
            if (at < 0)
                at += CHEAT_MOVE_COUNT;
            for (matched = 0; matched < length; matched++) {
                /* KEPT: b[at], added the other way round */
                if (*(unsigned char *)(at + (int)b) != cheat_input_sequences[cheat][matched]) {
                    matched = -1;
                    break;
                }
                at++;
                if (at >= CHEAT_MOVE_COUNT)
                    at -= CHEAT_MOVE_COUNT;
            }
            if (matched == length) {
                int now_on = gCheats[cheat] == 0;
                selector_available[cheat] = 1;
                gCheats[cheat] = now_on;
                queue_dialogue_message(now_on ? TEXT_CHEAT_ENABLED : TEXT_CHEAT_DISABLED, -1);
                break;
            }
        }
    }
    if (g_hero.cheat_moves_index >= CHEAT_MOVE_COUNT)
        g_hero.cheat_moves_index = 0;
}

extern void update_hero_in_vehicle_mode(void);

extern void update_hero_easing_targets_and_point_effects(void);
extern void lift_hero_arms_near_wall(void);
extern void update_hero_head_look(void);
extern void update_hero_target_tracking(void);
extern void update_hero_idle_tail(void);
extern void update_hero_rotation_targets_and_random_manipulators(void);

extern void update_hero_world_matrices(int);

extern void check_hero_item_reward_conditions(void);
extern void update_metal_detector_hud(void);
extern void dispatch_hero_animation_timed_events(void);
extern void scan_hero_input_sequences(void);

extern void update_hero_color_and_item_tint(void);

/* The hero's whole frame, for Ratchet; the other bodies go through update_hero_in_vehicle_mode. First the moves
   (hero_update, and hero_update_transitions, which changes state), then what the joints should do on top of the
   animation, then the mobys of the hero and the items, then looks, help and cheats. A level is 1024 units wide:
   within 2 of its border the screen fades to black and the hero starts again. */
void coordinate_hero_frame_update(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_frame.inc"
#undef HERO_LEVEL
}

/* ---- Colours and glows ---- */

/* Gives the hero's colour to the mobys of all items. */
void copy_hero_color_to_item_mobys(void) {
    int i, second;
    Hero *hero = (char *)&g_hero;
    for (i = 0; i < HERO_ITEM_SLOTS; i++) {
        for (second = 0; second < 2; second++) {
            Hero *slot_view = (Hero *)((char *)hero + i * sizeof(HeroItemSlot));
            Moby *item = slot_view->items[0].moby;
            if (second == 1) {
                item = slot_view->items[0].moby2;
            }
            if (item != 0) {
                item->spawn_frame = hero->moby->spawn_frame;
            }
        }
    }
}
typedef struct {
    float x, y, z, w;
} Vx __attribute__((aligned(16)));
extern char level_moby_lights_field_310[] NOT_SDA;

/* The shine of a gold weapon: sets up the draw of the weapon from the colour and the light of the hero's moby. The
   three colour parts of the light get the weights 0.5, 0.4 and 0, which makes gold. */
void update_item_tint_from_hero(void *weapon, char *hero_moby) {
    Vx light;
    float *light_bank;
    float brightness;
    unsigned char *color = hero_moby + 56;
    int color_sum = color[4] + color[5] + color[6];
    pack_render_command_fields(weapon, color_sum * 4 / 10 + ((color_sum * 3 / 10) << 8), 12, 12, 0);
    get_moby_light_direction_level(hero_moby, level_moby_lights_field_310);
    get_moby_light_color(hero_moby, &light);
    light_bank = (float *)(level_moby_lights_field_310 - 784);
    brightness = light.x + light.y + light.z;
    light_bank[192] = brightness * 0.5f;
    light_bank[193] = brightness * 0.4f;
    light_bank[194] = brightness * 0.0f;
    light_bank[195] = -0.3f;
}

extern void enqueue_hero_glow_quad(void *vec, int color, float size, float toward_camera);

/* The glow of a Clank who is not the hero, also Giant Clank: a pulse of 100 ticks from dark to light green, a red
   light at the tip of the antenna, and the big head of the cheat, which has its own record for each model. */
void update_moby_pulsing_glow_effects(Moby *clank) {
    float tip[4];
    int color;
    int period, red_wave, green_wave, blue_wave;
    float phase, wave, wave24;
    Manip *head;
    float scale;
    clank->flags |= MOBY_GLOWS;
    period = scale_ticks(100);
    phase = (float)(level_frame_counter % period) / IntToFloat(period);
    phase = phase + phase;
    phase = phase * DEG(180) + -DEG(180);
    wave = FastSin(phase);
    wave24 = wave * 24.0f;
    red_wave = truncate_float_to_s32(wave24);
    green_wave = truncate_float_to_s32(wave * 52.0f);
    blue_wave = truncate_float_to_s32(wave24);
    color = (blue_wave + 76) << 16;
    color |= 0x80000000;
    color |= (green_wave + 162) << 8;
    color |= red_wave + 68;
    clank->glow_color = color;
    if (clank->oclass == MOBY_CLASS_GIANT_CLANK) {
        moby_point_position(clank, 6, tip);
        tip[2] = tip[2] - 0.07f;
        if (absolute_float(clank->pos.z - tip[2]) > 2.0f) {
            enqueue_hero_glow_quad(tip, 0x200000C0, 0.25f, 0.15f);
        }
    } else {
        moby_point_position(clank, 1, tip);
        tip[2] = tip[2] - 0.007f;
        enqueue_hero_glow_quad(tip, 0x200000C0, 0.047f, 0.15f);
    }
    head = (Manip *)cheat_scale_manipulator;
    if (clank->oclass == MOBY_CLASS_GIANT_CLANK) {
        head = (Manip *)cheat_scale_manipulator_giant_clank;
    } else if (clank->oclass == MOBY_CLASS_CLANK_1365) {
        head = (Manip *)clank_cheat_scale_manipulator;
    }
    if (gCheats[CHEAT_BIG_HEAD_CLANK] != 0) {
        if (head->attached == 0) {
            if (clank->oclass == MOBY_CLASS_GIANT_CLANK) {
                AttachManipulator(clank, 1, head);
                scale = big_head_clank_scale;
            } else {
                AttachManipulator(clank, 2, head);
                scale = *(float *)((char *)&sound_volume + 40); /* KEPT: big_head_clank_scale, from the volume table */
            }
            head->scale.f[0] = scale;
            head->scale.f[1] = scale;
            head->scale.f[2] = scale;
        }
    }
}
extern s32 g_current_level_index MACRO_ADDR;
void copy_hero_color_to_item_mobys(void);
void update_item_tint_from_hero(void *a, char *m);

extern u8 gold_weapon_purchased[];

#define TINT_FADE_STEP 7

/* The colour of the hero: makes them darker by 7 a frame while color_fade_active is set, down to black, and blinks
   black and blue while dying or shocked in the water of Quartu and the Fleet, three frames of four black. A gold
   weapon gets its shine.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00203b18.c, FUN_L00_002076a8. */
void update_hero_color_and_item_tint(void) {
    int blink;

    if (g_hero.color_fade_active != 0) {
        int color = g_hero.tint_color;
        int red = color & 0xff;
        int blue = (color >> 16) & 0xff;
        int green = (color >> 8) & 0xff;
        red -= TINT_FADE_STEP;
        green -= TINT_FADE_STEP;
        blue -= TINT_FADE_STEP;
        if (red < 0)
            red = 0;
        if (green < 0)
            green = 0;
        if (blue < 0)
            blue = 0;
        {
            int alpha = (unsigned int)color >> 24;
            set_moby_color(((void *)g_hero.moby), red, green, blue);
            g_hero.tint_color = alpha << 24 | blue << 16 | green << 8 | red;
        }
    }

    blink = 0;
    if (g_hero.state.current == HERO_STATE_ELECTRIC_DEATH || g_hero.state.current == HERO_STATE_DYING_UNDERWATER) {
        blink = g_hero.state_timer < scale_ticks(30);
    }
    if ((g_current_level_index == LEVEL_QUARTU || g_current_level_index == LEVEL_FLEET) &&
        g_hero.state.current == HERO_STATE_SWIM_HURT && g_hero.state_timer < scale_ticks(20)) {
        blink = 1;
    }
    if (blink) {
        int red, green, blue;
        get_moby_color(((void *)g_hero.moby), &red, &green, &blue);
        if (g_hero.state_timer % 4 < 3) {
            red = 0;
            green = 0;
            blue = 0;
        } else {
            red = 144;
            green = 144;
            blue = 240;
        }
        set_moby_color(((void *)g_hero.moby), red, green, blue);
        copy_hero_color_to_item_mobys();
    }
    if (g_hero.items[0].item_id >= 0 && gold_weapon_purchased[g_hero.items[0].item_id] != 0 &&
        ((int)g_hero.items[0].moby) != 0) {
        update_item_tint_from_hero(((void *)g_hero.items[0].moby), ((char *)g_hero.moby));
    }
}
extern char hero_bob_attach_euler[];
extern void bob_moby_v(char *, float *, float *, float, float) __asm__("func_L00_00263B78");

/* Bobs the hero up and down: while sinking, and on the hoverboard, where the board goes along with them, 0.21 off
   along their own up.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00203b18.c, FUN_L00_002078a8. */
void apply_hero_vertical_oscillation(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_bob.inc"
#undef HERO_LEVEL
}

/* Rocks the hero while sinking. */
void apply_hero_rotation_oscillation(void) {
    if (g_hero.state.current == HERO_STATE_FREEZE_IN_WATER) {
        wobble_moby(*(int *)&g_hero.moby, (char *)&g_hero.rock_phase_a, (char *)&g_hero.rock_phase_b, DEG(10),
                    g_frame_time * DEG(90), g_frame_time * DEG(120));
    }
}
extern float hero_scale_sequence_table[];

/* Squashes and stretches the hero and the items while the hero changes into the Hologuise or out of it: one factor
   of hero_scale_sequence_table a frame, -1 ends. They grow by half, shrink to almost nothing, and swing back a
   little too large. Items also move closer to the middle of the body, and the one in the hand never grows. */
void apply_hero_and_item_scale_sequence(void) {
    Hero *hero;
    float scale, item_scale;
    float side[3];
    int slot, part;
    Moby *item;
    if (g_hero.scale_sequence_step == 0)
        return;
    g_hero.scale_sequence_step += 1;
    scale = hero_scale_sequence_table[g_hero.scale_sequence_step];
    if (scale == -1.0f) {
        g_hero.scale_sequence_step = 0;
        return;
    }
    FastVecScale(&g_hero.moby->rot_row0, &g_hero.moby->rot_row0, scale);
    FastVecScale(&g_hero.moby->rot_row1, &g_hero.moby->rot_row1, scale);
    if (g_hero.vehicle_mode != HERO_AS_RATCHET)
        return;
    for (slot = 0; slot < HERO_ITEM_SLOTS; slot++) {
        for (part = 0; part < 3 /* the first moby is scaled again at 2 */; part++) {
            hero = (char *)&g_hero;
            item = ((Hero *)((char *)hero + slot * sizeof(HeroItemSlot)))->items[0].moby;
            if (part == 1) {
                item = ((Hero *)((char *)hero + slot * sizeof(HeroItemSlot)))->items[0].moby2;
            }
            item_scale = scale;
            if (slot == 0 && hero->vehicle_mode == HERO_AS_RATCHET && 1.0f < scale) {
                item_scale = 1.0f;
            }
            if (item != 0) {
                FastVecScale(&item->rot_row0, &item->rot_row0, item_scale);
                FastVecScale(&item->rot_row1, &item->rot_row1, item_scale);
                FastVecSub(side, &item->pos, &g_hero.motion.body_center);
                gravity_set_z(side, side, 0.0f);
                FastVecSub(&item->pos, &item->pos, side);
                FastVecScale(side, side, scale);
                FastVecAdd(&item->pos, &item->pos, side);
            }
        }
    }
}
extern int gFadeLvl MACRO_ADDR;
extern float screen_fade_step SDATA(screen_fade_step);
extern int screen_fade_active SDATA(screen_fade_active);
extern int screen_fade_phase SDATA(screen_fade_phase);

enum ScreenFadePhase { SCREEN_FADES_OUT = 0, SCREEN_FULL = 1, SCREEN_FADES_IN = 2 };

/* Fades the screen out and in again: out, one frame full, in. The three words above are the step of a
   frame (0.1), whether it runs, and where it is: enum ScreenFadePhase. No C starts it. */
void update_screen_fade(void) {
    if (screen_fade_active != 0) {
        int phase = screen_fade_phase;
        if (phase == SCREEN_FADES_OUT) {
            ApproachValue((float *)&gFadeLvl, 1.0f, screen_fade_step);
            if (*(float *)&gFadeLvl == 1.0f) {
                screen_fade_phase = SCREEN_FULL;
            }
        } else if (phase == SCREEN_FULL) {
            screen_fade_phase = SCREEN_FADES_IN;
        } else if (phase == SCREEN_FADES_IN) {
            ApproachValue((float *)&gFadeLvl, 0.0f, screen_fade_step);
            if (*(float *)&gFadeLvl == 0.0f) {
                screen_fade_active = 0;
            }
        }
    }
}

extern void draw_hero_glow_quads(void);
/* Asks for draw_hero_glow_quads at the end of the frame, once. */
void enqueue_hero_glow_draw_callback_once(void) {
    if (g_hero.glow_draw_queued == 0) {
        g_hero.glow_draw_queued = 1;
        AddDrawCallback(draw_hero_glow_quads, *(int *)&g_hero.moby);
    }
}
extern int level_game_mode MACRO_ADDR;

/* Draws the glows: those of the queue, and those of the pack, the antenna or the Hologuise at glow_pos. During
   cinematics of modes 2 and 6 only the queue. A size is in units; the last number moves the glow toward the camera
   (assumed). */
void draw_hero_glow_quads(void) {
    int i;
    float size;
    float lift;
    if (level_game_mode == GAME_MODE_CUTSCENE || level_game_mode == GAME_MODE_SPACE) {
        for (i = 0; i < g_hero.draw_queue_count; i++) {
            draw_glow_facing_camera(&g_hero.draw_queue_vec[i], g_hero.draw_queue_val[i], g_hero.draw_queue_f0[i],
                                    g_hero.draw_queue_f1[i]);
        }
        return;
    }
    if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
        int color = g_hero.hologuise_glow_color;
        Vec4 *point = g_hero.glow_pos;
        int left = 2;
        while (left >= 0) {
            draw_glow_facing_camera(point, color, 0.2f, 0.08f);
            point++;
            left--;
        }
        return;
    }
    if (g_hero.vehicle_mode == HERO_AS_RATCHET) {
        if ((hero_slot_item_id(3) == ITEM_THRUSTER_PACK || hero_slot_item_id(3) == ITEM_HELI_PACK) &&
            g_hero.pack_disabled == 0) {
            lift = 0.015f;
            g_hero.glow_pos[3].f[2] = g_hero.glow_pos[3].f[2] + lift;
            draw_glow_facing_camera(&g_hero.glow_pos[3], 0x280000C0, 0.057f, 0.08f);
            g_hero.glow_pos[3].f[2] = g_hero.glow_pos[3].f[2] - lift;
        }
        for (i = 0; i < g_hero.draw_queue_count; i++) {
            draw_glow_facing_camera(&g_hero.draw_queue_vec[i], g_hero.draw_queue_val[i], g_hero.draw_queue_f0[i],
                                    g_hero.draw_queue_f1[i]);
        }
        return;
    }
    if (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
        lift = 0.07f;
        g_hero.glow_pos[3].f[2] = g_hero.glow_pos[3].f[2] - lift;
        draw_glow_facing_camera(&g_hero.glow_pos[3], 0x300000C0, 0.25f, 0.08f);
        g_hero.glow_pos[3].f[2] = g_hero.glow_pos[3].f[2] + lift;
        return;
    }
    if (g_hero.vehicle_mode == HERO_AS_CLANK) {
        size = 0.06f;
        if (g_hero.antenna_flash_timer != 0)
            size = 0.087f;
        if (gCheats[CHEAT_BIG_HEAD_CLANK] != 0) {
            g_hero.glow_pos[3].f[2] = g_hero.glow_pos[3].f[2] - 0.01f;
            size = size * 1.7f;
        } else {
            g_hero.glow_pos[3].f[2] = g_hero.glow_pos[3].f[2] - 0.02f;
        }
        ApproachValue(&g_hero.antenna_glow_size, size, frame_scale * 0.003f);
        draw_glow_facing_camera(&g_hero.glow_pos[3], g_hero.antenna_glow_color, g_hero.antenna_glow_size, 0.08f);
    }
}

/* Adds a glow at vec to the queue: its colour, its size, and how far it goes toward the camera (assumed). There is
   room for 8 and no test for it. */
void enqueue_hero_glow_quad(void *vec, int color, float size, float toward_camera) {
    Hero *hero = &g_hero;
    Vec4 *queue = hero->draw_queue_vec;
    int count = hero->draw_queue_count;
    qcopy(queue + count, vec);
    hero->draw_queue_val[count] = color;
    hero->draw_queue_f0[hero->draw_queue_count] = size;
    hero->draw_queue_f1[hero->draw_queue_count] = toward_camera;
    enqueue_hero_glow_draw_callback_once();
    hero->draw_queue_count++;
}

extern void HeroDrawQueue_Add_r(void *vec, int a, float f0, float f1) __asm__("func_L00_00208650");

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

extern int level_game_mode_r __asm__("D_L00_0015F6A8") MACRO_ADDR;
extern float g_frame_time_r __asm__("D_0015EE6C") MACRO_ADDR;
extern float frame_scale_r __asm__("D_0015EE60") MACRO_ADDR;
extern int help_popup_state_r[] __asm__("D_L00_00179510");

/* The glows of the hero and the item in the hand: green lights on the Sonic Summoner, the hero's own light (orange
   and faster while the help box shows), and a pulse of its own for the Mine Glove, Pyrocitor, Tesla Claw, Glove of
   Doom and Visibomb. The offsets are places on the gloves. c and g are shared by two cases, for retail's registers. */
void update_hero_and_equipped_item_glows(void) {
    Vec4 v;
    Moby *item;
    int i;
    int c, g;

    if (g_hero.items[2].item_id == ITEM_SONIC_SUMMONER) {
        Moby *summoner = g_hero.items[2].moby;
        if (summoner != 0 && ((summoner->flags ^ MOBY_HIDDEN) & MOBY_HIDDEN)) {
            for (i = 0; i < 2; i++) {
                moby_point_position(summoner, i, &v);
                HeroDrawQueue_Add_r(&v, 0x301EAA1E, 0.057f, 0.15f);
            }
        }
    }

    if (level_game_mode_r == GAME_MODE_PLAY) {
        int bright = 0x806E8C6E;
        int dark = 0x805A3232;
        float phase = FastAddRots(g_hero.glow_phase, g_frame_time_r * DEG(130));
        g_hero.glow_phase = phase;
        if (help_popup_state_r[0] != 0 && help_popup_state_r[0] != HELP_WAITING) {
            bright = 0x806EAAFA;
            dark = 0x80326E5A;
            g_hero.glow_phase = FastAddRots(phase, g_frame_time_r * DEG(320));
        }
        g_hero.moby->glow_color = FastTweenColor(bright, dark, FastSin(g_hero.glow_phase) * 0.5f + 0.5f);
    }

    item = g_hero.items[0].moby;
    if (item == 0)
        return;
    if (!((item->flags ^ MOBY_HIDDEN) & MOBY_HIDDEN))
        return;

    switch (g_hero.items[0].item_id) {
        case ITEM_MINE_GLOVE: {
            int c5;
            int x1, x2, col;
            float fr;
            float f = FastAddRots(g_hero.items[0].glow_phase, g_frame_time_r * DEG(250));
            c5 = 0x28C8C8C8;
            g_hero.items[0].glow_phase = f;
            if (0.0f < f && f < DEG(130))
                c5 = 0x280A0A0A;
            item->glow_color = FastTweenColor(item->glow_color, c5, 0.07f);
            v.q = 0;
            v.f[0] = 0.0173452497f;
            v.f[1] = -0.0391772911f;
            v.f[2] = 0.0962345004f;
            transform_vector_by_basis(&v, &v, &item->rot_row0);
            FastVecAdd(&v, &v, &item->pos);
            c = (*(unsigned char *)&item->glow_color);
            g = ((unsigned char *)&item->glow_color)[1];
            fr = (float)c;
            c = ((unsigned char *)&item->glow_color)[2];
            x1 = truncate_float_to_s32_r(fr * 0.2f);
            x2 = truncate_float_to_s32_r((float)c * 0.2f);
            col = ((g << 5) / 200) << 24;
            col |= x2 << 16;
            g <<= 8;
            col |= g;
            col |= x1;
            HeroDrawQueue_Add_r(&v, col, 0.15f, 0.1f);
            break;
        }
        case ITEM_PYROCITOR:
            if (scale_ticks(50) < g_hero.items[0].ready_frames) {
                float k, f;
                int r, g, b, a, col, col1, bs, gs;
                k = g_frame_time_r * DEG(180);
                if (g_hero.item_anim_active != 0)
                    k = g_frame_time_r * DEG(270);
                f = FastAddRots(g_hero.items[0].glow_phase, k);
                g_hero.items[0].glow_phase = f;
                r = truncate_float_to_s32_r(FastSin(f) * 20.0f) + 30;
                g = truncate_float_to_s32_r(FastSin(f) * 90.0f) + 150;
                b = truncate_float_to_s32_r(FastSin(f) * 20.0f) + 30;
                if (g_hero.item_anim_active != 0) {
                    int tmp = r;
                    r = g;
                    g = tmp;
                }
                bs = b << 16;
                col1 = bs | 0x20000000;
                gs = g << 8;
                col1 |= gs;
                col1 |= r;
                item->glow_color = FastTweenColor(item->glow_color, col1, 0.13f);
                a = g_hero.items[0].ready_frames - scale_ticks(50);
                if (a > 32)
                    a = 32;
                col = (a << 24) | bs | gs | r;
                moby_point_position(item, 1, &v);
                HeroDrawQueue_Add_r(&v, col, 0.15f, 0.04f);
            }
            break;
        case ITEM_TESLA_CLAW: {
            float k, f;
            int r, g, b, col;
            k = g_frame_time_r * DEG(130);
            if (g_hero.item_anim_active != 0)
                k = g_frame_time_r * DEG(420);
            f = FastAddRots(g_hero.items[0].glow_phase, k);
            g_hero.items[0].glow_phase = f;
            if (g_hero.item_anim_active != 0) {
                r = truncate_float_to_s32_r(FastSin(f) * 30.0f) + 50;
                g = truncate_float_to_s32_r(FastSin(f) * 30.0f) + 50;
                b = truncate_float_to_s32_r(FastSin(f) * 90.0f) + 170;
            } else {
                r = truncate_float_to_s32_r(FastSin(f) * 70.0f) + 100;
                g = truncate_float_to_s32_r(FastSin(f) * 40.0f) + 70;
                b = truncate_float_to_s32_r(FastSin(f) * 40.0f) + 70;
            }
            col = b << 16;
            col |= 0x80000000;
            col |= g << 8;
            col |= r;
            item->glow_color = FastTweenColor(item->glow_color, col, 0.15f);
            break;
        }
        case ITEM_GLOVE_OF_DOOM: {
            int c5;
            int x1, x2, col;
            float fr;
            float f = FastAddRots(g_hero.items[0].glow_phase, g_frame_time_r * DEG(250));
            c5 = 0xDCDCDC;
            g_hero.items[0].glow_phase = f;
            if (0.0f < f && f < DEG(140))
                c5 = 0xA0A0A;
            item->glow_color = FastTweenColor(item->glow_color, c5, 0.07f);
            v.q = 0;
            v.f[0] = 0.0171042103f;
            v.f[1] = -0.0939194188f;
            v.f[2] = 0.140954122f;
            transform_vector_by_basis(&v, &v, &item->rot_row0);
            FastVecAdd(&v, &v, &item->pos);
            c = (*(unsigned char *)&item->glow_color);
            g = ((unsigned char *)&item->glow_color)[1];
            fr = (float)c;
            c = ((unsigned char *)&item->glow_color)[2];
            x1 = truncate_float_to_s32_r(fr * 0.2f);
            x2 = truncate_float_to_s32_r((float)c * 0.2f);
            col = ((g << 5) / 200) << 24;
            col |= x2 << 16;
            g <<= 8;
            col |= g;
            col |= x1;
            HeroDrawQueue_Add_r(&v, col, 0.17f, 0.1f);
            break;
        }
        case ITEM_VISIBOMB: {
            int c5;
            float f = FastAddRots(g_hero.items[0].glow_phase, g_frame_time_r * DEG(270));
            c5 = 0x2814D214;
            g_hero.items[0].glow_phase = f;
            if (0.0f < f && f < DEG(120))
                c5 = 0x281414D2;
            item->glow_color = FastTweenColor(item->glow_color, c5, frame_scale_r * 0.05f);
            moby_point_position(item, 0, &v);
            HeroDrawQueue_Add_r(&v, item->glow_color, 0.1f, 0.03f);
            break;
        }
    }
}
typedef struct {
    int a[4];
} Vq4 __attribute__((aligned(16)));

extern void apply_hero_vertical_oscillation(void);
extern void apply_hero_rotation_oscillation(void);

extern void set_moby_local_table_entry_r(void *, int, float, float, void *) __asm__("func_L00_0024FF10");

/* ---- The hero's moby, and its shadow ---- */

/* Puts the hero's moby where the hero is, and sets the two capsules that other mobys collide with: one for the whole
   body, and one that starts at another height: 0.5 over the feet, a little lower than the first, or 0.65 in a jump
   (what each is for is not known). MOBY_MIRRORED is for the cheat that swaps left and right. */
void update_hero_moby(void) {
    Hero *hero;
    Hero *ratchet;
    struct Moby *moby;
    float bottom, height;
    Vq4 place;
    g_hero.moby->hit_slot = MOBY_NO_HIT; /* none */
    if (g_hero.hide_hero != 0) {
        hide_hero_and_items();
    } else {
        show_hero_and_items();
    }
    hero = (char *)&g_hero;
    qcopy(&hero->moby->pos, &hero->motion.pos);
    apply_hero_vertical_oscillation();
    qcopy(&hero->moby->rot, &hero->motion.rot);
    apply_hero_rotation_oscillation();
    copy_memory_by_alignment((int)&hero->moby->rot_row0, hero, 48);
    moby_build_matrix(*(void **)&hero->moby);
    if (hero->collision_off_frames == 0 && hero->moby->collision != 0) {
        qcopy(&place, &hero->motion.pos);
        offset_hero_position_against_gravity((float *)&place, (float *)&place, hero->capsule_bottom);
        height = hero->capsule_top - hero->capsule_bottom;
        if (height < 0.05f)
            height = 0.05f;
        set_moby_local_table_entry_r(*(void **)&hero->moby, 0, hero->capsule_radius, height, &place);
        bottom = hero->capsule_radius + 0.05f;
        if (hero->state.control_mode == HERO_MODE_JUMP)
            bottom += 0.15f;
        if (is_hero_in_water_or_dying() != 0)
            bottom = hero->capsule_bottom;
        qcopy(&place, &hero->motion.pos);
        offset_hero_position_against_gravity((float *)&place, (float *)&place, bottom);
        height = hero->capsule_top - bottom;
        if (height < 0.05f)
            height = 0.05f;
        set_moby_local_table_entry_r(*(void **)&hero->moby, 1, hero->capsule_radius, height, &place);
    }
    ratchet = &g_hero;
    moby = (struct Moby *)(*(char **)&ratchet->moby);
    if (moby->oclass == MOBY_CLASS_RATCHET) {
        if (gCheats[CHEAT_MIRRORED_HERO] != 0) {
            moby->flags |= MOBY_MIRRORED;
        } else {
            moby->flags &= 0xFFFF & ~MOBY_MIRRORED;
        }
    }
}

/* As update_hero_moby, when the player is Clank, Giant Clank or in the Hologuise. The items hide. */
void update_hero_vehicle_moby(void) {
    Hero *hero;
    Moby *moby;
    float place[4];
    float bottom;
    if (g_hero.hide_hero != 0) {
        hide_hero_moby();
    } else {
        show_hero_moby();
    }
    hide_hero_and_items();
    hero = (char *)&g_hero;
    hero->moby->hit_slot = MOBY_NO_HIT; /* none */
    moby = hero->moby;
    qcopy(&moby->pos, &hero->motion.pos);
    qcopy(&moby->rot, &hero->motion.rot);
    copy_memory_by_alignment((int)(&moby->rot_row0), hero, 48);
    moby_build_matrix(*(void **)&hero->moby);
    if (hero->collision_off_frames == 0 && hero->moby->collision != 0) {
        qcopy(place, &hero->motion.pos);
        offset_hero_position_against_gravity(place, place, hero->capsule_bottom);
        set_moby_local_table_entry(*(void **)&hero->moby, 0, place, hero->capsule_radius,
                                   hero->capsule_top - hero->capsule_bottom);
        bottom = hero->capsule_radius + 0.05f;
        qcopy(place, &hero->motion.pos);
        offset_hero_position_against_gravity(place, place, bottom);
        set_moby_local_table_entry(*(void **)&hero->moby, 1, place, hero->capsule_radius, hero->capsule_top - bottom);
    }
}

extern Vec4 l00_hero_height_probe_direction;
extern Vec4f l00_hero_height_probe_offsets[];

/* Finds the lowest and highest ground where the hero's shadow falls. The shadow follows the light, but it is kept
   steep: height_probe_pitch eases to 55 degrees, or 86 in the air, 3 degrees a frame at most. Four rays go from
   corners around the body along that direction to the ground; the bounds get a little room, and are 3 apart at most.
   No shadow in water and on the hoverboard. (data) Two of the four corners are the same.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00203b18.c, FUN_L00_00208b60. */
void update_hero_moby_probed_height_bounds(void) {
    Vec4 dir, from, to;
    f32 pitch, turn, light_yaw, light_cos, light_sin, ground, highest, lowest, size;
    Vec4f *corner;
    CollisionHit *hit;
    Vec4 *from_ptr, *to_ptr;
    s32 i;
    if (g_hero.state.control_mode == HERO_MODE_WATER_SURFACE || g_hero.state.control_mode == HERO_MODE_OLD_HOVERBOARD ||
        g_hero.state.current == HERO_STATE_CLANK_BURN_DEATH || g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
        g_hero.moby->flags &= ~MOBY_HAS_SHADOW;
        return;
    }
    g_hero.moby->flags |= MOBY_HAS_SHADOW;
    g_hero.moby->shadow_light = 1;
    pitch = 0.97f;
    if (g_hero.air_frames.s != 0 || g_hero.state.control_mode == HERO_MODE_JUMP)
        pitch = 1.5f;
    turn = FastSubRots(pitch, g_hero.height_probe_pitch);
    if (0.052f < turn)
        turn = 0.052f;
    else if (turn < -0.052f)
        turn = -0.052f;
    g_hero.height_probe_pitch = FastAddRots(g_hero.height_probe_pitch, turn);
    get_moby_light_direction_level(g_hero.moby, &dir);
    light_yaw = fast_atan2(dir.f[0], dir.f[1]);
    light_cos = FastCos(light_yaw);
    light_sin = FastSin(light_yaw);
    {
        f32 e = FastCos(g_hero.height_probe_pitch);
        dir.f[0] = light_cos * e;
        dir.f[1] = light_sin * e;
    }
    dir.f[2] = -FastSin(g_hero.height_probe_pitch);
    qcopy(&l00_hero_height_probe_direction, &dir);
    ground = g_hero.ground_z.f;
    if (ground < 1.0f) {
        f32 corner = g_hero.water_surface_z;
        if (1.0f <= corner)
            ground = corner;
        else {
            corner = g_hero.sink_surface_z;
            if (1.0f < corner)
                ground = corner;
            else {
                g_hero.moby->height_min = 0.0f;
                g_hero.moby->height_max = 0.0f;
                return;
            }
        }
    }
    highest = ground;
    lowest = highest;
    from_ptr = &from;
    to_ptr = &to;
    corner = l00_hero_height_probe_offsets;
    hit = &coll_hit_result;
    for (i = 3; i >= 0; i--, corner++) {
        Moby *m = ((Hero *)VIA_BASE(g_hero))->moby;
        size = m->bsphere.w * (1.0f / 1024.0f);
        FastVecScale(from_ptr, m, (1.0f / 1024.0f));
        from.f[0] += light_cos * corner->x * size;
        from.f[1] += light_sin * corner->y * size;
        from.f[2] += corner->z * size;
        vec_scale_to_length(to_ptr, &dir, ((from.f[2] - ground) + 0.5f) / -dir.f[2]);
        FastVecAdd(to_ptr, from_ptr, to_ptr);
        if (coll_line(from_ptr, to_ptr, 34, 0, 0)) {
            lowest = min_float(lowest, hit->point.f[2]);
            highest = max_float(highest, hit->point.f[2]);
        }
    }
    g_hero.moby->height_min = lowest - 0.12f;
    g_hero.moby->height_max = highest + 0.24f;
    {
        Moby *m = g_hero.moby;
        f32 z = m->height_min + 3.0f;
        if (z < m->height_max)
            m->height_max = z;
    }
}

/* ---- Timing to the animation, and turning the body ---- */

/* Sets the speed of the animation so that it gets to target_frame just when the move arrives, `frames` frames from
   now. For a frame already behind a round of the animation is added: 0.5 / anim_frame_rate of its length, or two
   while it still blends in. rate is a factor on the speed; all callers seen give 0.5. change is how fast the speed
   may change, -1 at once. Returns what ApproachValue does, -1 when set at once, 0 without a time. */
f32 adjust_hero_animation_speed_for_target_frame(f32 target_frame, f32 frames, f32 rate, f32 change) {
    f32 frame = g_hero.anim_frame;
    f32 to_go;
    f32 at_once = -1.0f;

    if (frame < target_frame) {
        to_go = target_frame - frame;
    } else {
        s32 changing = g_hero.anim_changing;
        f32 rounds = 2.0f;

        if (changing == 0) {
            rounds = 0.5f / g_hero.anim_frame_rate;
        }

        {
            to_go = target_frame + (rounds * (f32)g_hero.moby->pclass->seqs[g_hero.moby->next_seq]->nframes - frame);
        }
    }

    if (frames > 0.0f) {
        f32 frame_rate = g_hero.anim_frame_rate;

        if (g_hero.anim_changing != 0) {
            frame_rate = *(f32 *)g_hero.moby->next_frame_data; /* the first word of a frame is its speed */
        }

        {
            f32 needed = rate * to_go;
            f32 per_speed = frames * frame_rate;
            f32 anim_speed = needed / per_speed;

            if (change == at_once) {
                g_hero.anim_speed = anim_speed;
                return at_once;
            }
            return ApproachValue(&g_hero.anim_speed, anim_speed, change);
        }
    }

    return 0.0f;
}

/* The value of a table with one entry per frame of the animation, for this frame of the game: a mix of the entry
   where the animation is and the one before it, by how much of each went by. When the animation has just started
   over, the one before is the last entry. Used for the speed of swimming strokes. */
float sample_hero_animation_curve(float *table, int count) {
    char whole[16] __attribute__((aligned(16)));
    int at = truncate_float_to_s32(g_hero.anim_frame);
    int last = count - 1;
    int before = (at + last) % count;
    float part;
    if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
        before = last;
    }
    part = split_float_fraction(whole, g_hero.anim_frame);
    return part * table[at] + (g_hero.anim_frame_delta - part) * table[before];
}
typedef unsigned int u128_002090d0 __attribute__((mode(TI), aligned(16)));
/* A matrix that is moved as one. */
typedef struct {
    Vec4A r[4];
} Matrix;
extern Vec4A hero_motion_rotation_for_local_pivot;
void euler_to_matrix_v4(Matrix *, Vec4A *) __asm__("func_001FA218");
void transform_vector_v4(Vec4A *, Vec4A *, Matrix *) __asm__("func_001F9EE8");
void multiply_matrix_v4(Matrix *, Matrix *, Matrix *) __asm__("func_001FA540");
void FastVecSub_v4(Vec4A *, Vec4A *, Vec4A *) __asm__("func_001F9BF0");
void FastVecAdd_v4(Vec4A *, Vec4A *, Vec4A *) __asm__("func_001F9BD8");
void matrix_to_euler_v4(Matrix *, Vec4A *) __asm__("func_002153E8");
/* Turns the hero by x, y and z about a point of their own (pivot) in place of the feet: where the pivot was before
   the turn minus where it is after it is added to the position.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_00203b18.c, FUN_L00_002090d0. */
void rotate_hero_about_local_pivot(float *pivot, float x, float y, float z) {
    u128_002090d0 *in = (u128_002090d0 *)pivot;
    struct {
        Vec4A pivot;
        Vec4A before;
        Vec4A after;
        Vec4A moved;
        Matrix matrix;
        Matrix turn;
        Vec4A angles;
    } l;
    Vec4A *rotation = &hero_motion_rotation_for_local_pivot;
    *(u128_002090d0 *)&l.pivot = *in;
    euler_to_matrix_v4(&l.matrix, rotation);
    transform_vector_v4(&l.before, &l.pivot, &l.matrix);
    l.angles.x = x;
    l.angles.y = y;
    l.angles.z = z;
    euler_to_matrix_v4(&l.turn, &l.angles);
    multiply_matrix_v4(&l.matrix, &l.matrix, &l.turn);
    transform_vector_v4(&l.after, &l.pivot, &l.matrix);
    FastVecSub_v4(&l.moved, &l.before, &l.after);
    /* rotation - 1 is Hero.motion.pos */
    FastVecAdd_v4(rotation - 1, rotation - 1, &l.moved);
    matrix_to_euler_v4(&l.matrix, rotation);
}
typedef float V[4] __attribute__((aligned(16)));

extern void rotate_hero_about_local_pivot(float *, float, float, float);

/* As rotate_hero_about_local_pivot, about the point 0.6 above the hero's position. */
void rotate_hero_about_fixed_local_pivot(float x, float y, float z) {
    V pivot;

    clear_u64_value(pivot);
    pivot[2] = 0.6f;
    rotate_hero_about_local_pivot(pivot, x, y, z);
}
#define WORLD_MATRIX_JOINTS 9

typedef struct {
    int w[WORLD_MATRIX_JOINTS];
} JointList;
extern JointList l00_hero_world_matrix_selection_indices;

/* Works out where nine joints of the hero are in the level (hero_joint_world_matrices), for what hangs on them:
   joints 0 to 6, 29 and 30. moby is the one to take them from, 0 the hero's. */
void update_hero_world_matrices(int moby) {
    JointList joints;
    if (moby == 0)
        moby = *(int *)&g_hero.moby;
    joints = l00_hero_world_matrix_selection_indices;
    compute_selected_world_matrices(moby, WORLD_MATRIX_JOINTS, &joints, VIA_BASE(hero_joint_world_matrices));
}

typedef struct {
    unsigned short unk0, unk2, unk4, size, scale_offset, scale_count, translation_offset, translation_count;
    unsigned long root_rotation;
} PackedPose;
#define PACKED_IDENTITY 0x7fff000000000000UL
#define PACKED_UNIT_SCALE 0x100010001000UL
#define PACKED_XYZ_MASK 0xffffffffffffUL
#define SPR_JOINT_ROTATION SCRATCHPAD
#define SPR_JOINT_SCALE (SCRATCHPAD + 0x10)
#define SPR_JOINT_TRANSLATION (SCRATCHPAD + 0x20)
/* Packs the pose that the blend leaves in the scratchpad into one frame of animation: the rotation of every
   joint, and only the scales and places that are not the model's own. joints lists them and ends with a negative
   one; its first is the root, which gets no turn. padding adds empty rotations. context is the moby, 0 the hero's. */
void pack_pose(int *joints, PackedPose *pose, unsigned char *model, int padding, int context) {
    unsigned long *out;
    int rotation_count;
    int scale_count;
    int translation_count;
    int i;
    int joint;
    int rotation_size;
    unsigned long value;

    if (context == 0)
        context = *(int *)&g_hero.moby;
    out = (unsigned long *)(pose + 1);
    decode_moby_local_pose(context);
    pose->root_rotation = PACKED_IDENTITY;
    rotation_count = 1;
    for (i = 1; joints[i] >= 0; i++) {
        *out++ = pack_vector_s16((joints[i] << 6) + SPR_JOINT_ROTATION, 32768.0f);
        rotation_count++;
    }
    if (padding > 0) {
        int remaining = padding;
        do {
            *out = PACKED_IDENTITY;
            remaining--;
            out++;
            rotation_count++;
        } while (remaining != 0);
    }
    scale_count = 0;
    i = 1;
    rotation_size = rotation_count << 3;
    for (; joints[i] >= 0; i++) {
        value = pack_vector_s16(SPR_JOINT_SCALE + (joints[i] << 6), 4096.0f);
        if ((value & PACKED_XYZ_MASK) != PACKED_UNIT_SCALE) {
            *out = value & PACKED_XYZ_MASK;
            scale_count++;
            ((unsigned short *)out)[3] = i | 0x8000;
            out++;
        }
    }
    translation_count = 0;
    for (joint = 1; joints[joint] >= 0; joint++) {
        value = pack_vector_s16(SPR_JOINT_TRANSLATION + (joints[joint] << 6), 1.0f);
        if ((value & PACKED_XYZ_MASK) !=
            (pack_vector_s16(*(int *)(model + 24) + (joint << 4), 1.0f) & PACKED_XYZ_MASK)) {
            *out = value & PACKED_XYZ_MASK;
            translation_count++;
            ((unsigned short *)out)[3] = joint;
            out++;
        }
    }
    if ((unsigned)out & 0xf)
        *out++ = 0;
    pose->translation_count = translation_count;
    pose->scale_offset = rotation_size;
    pose->size = ((unsigned char *)out - (unsigned char *)&pose->root_rotation) >> 4;
    pose->scale_count = scale_count;
    pose->translation_offset = (rotation_count + scale_count) << 3;
    pose->unk2 = 0;
    pose->unk4 = 0;
    pose->unk0 = 0;
}

/* ---- Water, smoke and sparks ---- */

/* A ripple on the water where the hero is, every `interval` calls or sooner: the count starts again at a random
   value below spread, which is an int in a pointer. BUG: it should return an int and returns nothing; no caller
   looks. */
int emit_hero_periodic_surface_effect(char *spread, int interval) {
    Hero *hero = &g_hero;
    unsigned short *count = (unsigned short *)&hero->puff_count;
    int calls = *count + 1;
    float pos[3];
    float size;
    *count = calls;
    if (interval < (short)calls) {
        pos[0] = hero->motion.pos.f[0] + random_float_between(-0.05f, 0.05f);
        pos[1] = hero->motion.pos.f[1] + random_float_between(-0.05f, 0.05f);
        pos[2] = hero->water_surface_z;
        size = random_float_between(0.4f, 0.6f);
        spawn_ripple_particle(pos, (int)((char *)&hero->water_surface_z), -1, size, 5250.0f);
        *count = random_integer_below((int)spread);
    }
}

#define DEG_45_SHORT 0.785398f /* 45 degrees, rounded down */

/* The bow wave of a hero who swims at the surface: two splashes, 45 degrees to the left and right of where they
   face, every limit calls. seed makes the next ones come sooner, at random.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_00203b18.c, FUN_L00_00209638. */
void emit_hero_swim_bow_wave(int seed, int limit) {
    float velocity[4];
    float pos[4];
    float yaw;
    int side;

    if (limit < ++g_hero.wake_count) {
        for (side = 0; side < 2; side++) {
            if (side == 0) {
                yaw = FastAddRots(g_hero.motion.rot.f[2], DEG_45_SHORT);
            } else {
                yaw = FastSubRots(g_hero.motion.rot.f[2], DEG_45_SHORT);
            }
            velocity[0] = FastCos(yaw) * (g_frame_time * 0.6f);
            velocity[1] = FastSin(yaw) * (g_frame_time * 0.6f);
            velocity[2] = 0.0f;
            pos[0] = g_hero.motion.pos.f[0] + velocity[0] * 18.0f;
            pos[1] = g_hero.motion.pos.f[1] + velocity[1] * 18.0f;
            pos[2] = g_hero.water_surface_z;
            velocity[0] -= FastCos(g_hero.motion.rot.f[2]) * (g_frame_time * 1.5f);
            velocity[1] -= FastSin(g_hero.motion.rot.f[2]) * (g_frame_time * 1.5f);
            {
                float size = random_float_between(0.4f, 0.5f);
                float turn = -2.0f;
                if (side == 0)
                    turn = 2.0f;
                spawn_splash_particle(pos, velocity, &g_hero.water_surface_z, size, turn);
            }
            if (seed) {
                g_hero.wake_count = random_integer_below(seed);
            } else {
                g_hero.wake_count = 0;
            }
        }
    }
}

/* A drop that jumps up from the water at the hero and goes along with them, every limit calls; the count starts
   again at a random value below spread. In shallow water it is another kind of drop.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_00203b18.c, FUN_L00_00209848. */
void emit_hero_periodic_surface_particles(int spread, int limit) {
    if (limit < ++g_hero.spray_count) {
        Vec4 pos, velocity;
        float yaw, speed;
        int life;
        pos.f[0] =
            g_hero.motion.pos.f[0] + random_float_between(-0.15f, 0.15f) + g_hero.motion.displacement.f[0] * 8.0f;
        {
            float y =
                g_hero.motion.pos.f[1] + random_float_between(-0.15f, 0.15f) + g_hero.motion.displacement.f[1] * 8.0f;
            pos.f[2] = g_hero.water_surface_z + 0.1f;
            pos.f[1] = y;
        }
        yaw = random_angle_radians();
        speed = random_float_between(g_frame_time * 0.0f, g_frame_time * 3.0f);
        velocity.f[0] = FastCos(yaw) * speed + g_hero.motion.displacement.f[0] * 0.75f;
        velocity.f[1] = FastSin(yaw) * speed + g_hero.motion.displacement.f[1] * 0.75f;
        velocity.f[2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 6.5f);
        life = random_int_between(90, 120);
        if (g_hero.water_depth < 0.25f)
            spawn_drop_particle(&pos, &velocity, 3, life);
        else
            spawn_drop_particle(&pos, &velocity, 1, life);
        {
            short count = random_integer_below(spread);
            g_hero.spray_count = count;
        }
    }
}

/* n bubbles around the hero under water, which go along with them a little: at a place of enum
   HeroBubblePlace.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui_help_00203b18.c, FUN_L00_00209a40. */
void emit_hero_randomized_motion_effects(int n, int mode) {
    float pos[4];
    Vec4 velocity;
    int i;
    Hero *hero;
    Vec4 *moved;

    for (i = 0; i < n; i++) {
        hero = &g_hero;
        moved = &hero->motion.displacement;
        if (mode == BUBBLES_AT_BODY) {
            pos[0] = hero->motion.pos.f[0] + random_float_between(-0.1f, 0.1f);
            pos[1] = hero->motion.pos.f[1] + random_float_between(-0.1f, 0.1f);
            pos[2] = hero->motion.pos.f[2] + random_float_between(-0.5f, 0.1f);
        } else if (mode == BUBBLES_AT_HANDS) {
            if (!(i & 1)) {
                moby_point_position((void *)hero->moby, 0, pos);
            } else {
                moby_point_position((void *)hero->moby, 14, pos);
            }
        } else if (mode == BUBBLES_AT_FEET) {
            if (!(i & 1)) {
                moby_point_position((void *)hero->moby, RATCHET_POINT_FEET + 1, pos);
            } else {
                moby_point_position((void *)hero->moby, RATCHET_POINT_FEET, pos);
            }
        }
        qcopy(&velocity, moved);
        if (hero->state.current == HERO_STATE_SWIM_IDLE) {
            FastVecScale(&velocity, &velocity, 1.15f);
        } else {
            FastVecScale(&velocity, &velocity, 0.7f);
        }
        velocity.f[0] += random_float_between(g_frame_time * -0.4f, g_frame_time * 0.4f);
        velocity.f[1] += random_float_between(g_frame_time * -0.4f, g_frame_time * 0.4f);
        velocity.f[2] += random_float_between(-g_frame_time, g_frame_time * 0.0f);
        spawn_bubble_particle(pos, &velocity, random_float_between(4200.0f, 7350.0f), -1.0f);
    }
}

extern f32 g_frame_time MACRO_ADDR;

/* The splash of going into the water: with flash set, first a big one at the hero; then ripples within 0.3 of the
   hero, and drops thrown up in random directions. BUG: where a drop starts is moved along its x velocity in both x
   and y; y should use the y velocity.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/help/00203b18.c, FUN_L00_00209ca8. */
void emit_hero_surface_effect_burst(s32 ripples, s32 drops, s32 flash) {
    Vec4 out;
    Vec4 start;
    f32 yaw;
    f32 speed;
    s32 color;
    s32 life;
    s32 i;
    s32 j;

    if (flash) {
        qcopy(&out, &g_hero.motion.pos);
        out.f[2] = g_hero.water_surface_z;
        spawn_burst_moby(&out, 2.25f);
    }
    for (j = 0; j < ripples; j++) {
        out.f[0] = g_hero.motion.pos.f[0] + random_float_between(-0.3f, 0.3f);
        out.f[1] = g_hero.motion.pos.f[1] + random_float_between(-0.3f, 0.3f);
        out.f[2] = g_hero.water_surface_z;
        spawn_ripple_particle(&out, &g_hero.water_surface_z, -1, random_float_between(0.3f, 0.6f), 5250.0f);
    }
    for (i = 0; i < drops; i++) {
        yaw = random_angle_radians();
        speed = random_float_between(g_frame_time * 0.0f, g_frame_time * 3.0f);
        out.f[0] = FastCos(yaw) * speed;
        out.f[1] = FastSin(yaw) * speed;
        out.f[2] = random_float_between(g_frame_time * 3.0f, g_frame_time * 8.0f);
        start.f[0] = g_hero.motion.pos.f[0] + out.f[0] * 8.0f;
        start.f[1] = g_hero.motion.pos.f[1] + out.f[0] * 8.0f;
        start.f[2] = g_hero.water_surface_z - random_float_between(0.0f, 0.2f);
        color = random_integer_below(2);
        life = random_int_between(90, 120);
        spawn_drop_particle(&start, &out, color, life);
    }
}
typedef struct {
    float f[4];
} __attribute__((aligned(16))) V4;

extern float g_frame_time_sq MACRO_ADDR;

/* The smoke and sparks at the hero's feet, one each time foot_smoke_timer or foot_spark_timer runs out. A spark flies
   off to the left. The smoke is a ball of 57 puffs, thinner the longer the state has gone on, over 40 ticks. Then
   come 3 to 7 ticks without.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_00203b18.c, FUN_L00_00209ec8. */
void emit_hero_timed_effects(void) {
    V4 pos;
    V4 velocity;
    char *spark_timer;
    Hero *base;
    float left, speed, spark_speed, amount, yaw, pitch;
    int ticks, alpha, col, life, size_start, size_end, left_to_make;
    V4 *velocity_ptr;
    spark_timer = &g_hero.foot_spark_timer; /* KEPT: the other fields go from it, base is the hero */
    if (FastDecTimer(spark_timer)) {
        qcopy(&pos, spark_timer - 1054 /* Hero.motion.pos */);
        base = spark_timer - 1182;
        left = FastAddRots(base->motion.rot.f[2], DEG(90));
        spark_speed = randf_sym(g_frame_time * 0.2f, g_frame_time * 0.7f);
        velocity.f[0] = FastCos(left) * spark_speed;
        velocity.f[1] = FastSin(left) * spark_speed;
        ((int *)&velocity)[2] = 0;
        velocity.f[3] = g_frame_time_sq * -8.0f;
        spawn_sticking_spark_particle((char *)&pos, (char *)&velocity, 0);
        base->foot_spark_timer = random_int_between(2, 3);
    }
    if (!FastDecTimer(spark_timer - 2))
        return;
    ticks = scale_ticks(40);
    amount = (float)(ticks - *(int *)(spark_timer - 774)) / (float)scale_ticks(40);
    if (1.0f < amount)
        amount = 1.0f;
    if (amount < 0.0f)
        amount = 0.0f;
    alpha = truncate_float_to_s32(amount * 240.0f);
    alpha = alpha < 161 ? alpha : 160;
    alpha = 31 < alpha ? alpha : 32;
    col = (alpha << 24) | 0xC0F0 /* orange */;
    life = scale_ticks(40);
    velocity_ptr = &velocity;
    for (left_to_make = 56; left_to_make >= 0; left_to_make--) {
        size_start = truncate_float_to_s32(random_float_between(4200.0f, 7350.0f) / 1000.0f);
        size_end = truncate_float_to_s32(random_float_between(21000.0f, 31500.001953125f) / 1000.0f);
        speed = random_float_between(g_frame_time * 0.15f, g_frame_time * 0.57f);
        qcopy(&pos, spark_timer - 1054 /* Hero.motion.pos */);
        yaw = random_angle_radians();
        pitch = random_angle_radians();
        BuildSphericalOffset(velocity_ptr, speed, yaw, pitch);
        spawn_growing_spark_particle(&pos, velocity_ptr, col, 28912, life, size_start, size_end, 1);
    }
    ticks = random_int_between(scale_ticks(3), scale_ticks(7));
    g_hero.foot_smoke_timer = ticks;
}
/* ---- Where the joints turn to ---- */

/* How fast and how damped the hero's base joint eases. The same function follows three more times, for the neck, the
   base of the head and the head. The three names below stand for those; hero_idle_and_animation.h has them for the
   other files and tells why they are no symbols of their own. */
void set_hero_base_ease(float accel, float damping) {
    hero_joint_eases[HERO_JOINT_BASE].accel = accel;
    hero_joint_eases[HERO_JOINT_BASE].max_speed = damping;
}
#define set_hero_neck_ease set_hero_base_ease
#define set_hero_head_base_ease set_hero_base_ease
#define set_hero_head_ease set_hero_base_ease
/* From Lombyte's project (GPL-3.0), FUN_L00_0020a240 (PR #66), adapted to PAL. */

/* Whether there is a wall within `reach` ahead of the hero, at `height` over their position. *distance (an int that
   holds a pointer, may be 0) gets how far it is. */
int probe_hero_forward_collision(int distance, float height, float reach) {
    float *out = (float *)distance;
    Vec4f from;
    Vec4f to;
    transform_hero_polar_offset_to_world(&from, g_hero.capsule_radius - 0.02f, 0.0f, height);
    transform_hero_polar_offset_to_world(&to, reach, 0.0f, height);
    if (coll_line(&from, &to, COLL_NO_SHAPES, 0, 0)) {
        if (out != 0)
            *out = vec_distance_xy(&g_hero.motion.pos, &coll_hit_result.point);
        return 1;
    }
    return 0;
}
extern float g_frame_scale_sq MACRO_ADDR;
extern int probe_hero_forward_collision(int, float, float);

/* Lifts the arms with the item when a wall is near, by 30 to 70 degrees, the nearer the more, so that the item does
   not go into the wall; hero_idle_sequence then does not play the item's own pose. While an item is used a crate does
   not count, as it is there to be hit. BUG: item_near_wall is always 0 where it is tested, so the longer reach of
   1.6, against flicker, is never used. Floating on the Thruster-Pack lifts them by 20 degrees anyway. */
void lift_hero_arms_near_wall(void) {
    char *from;
    float height, reach, lift, scale, wall_scale;
    g_hero.item_near_wall = 0;
    if (g_hero.item_hands == 0)
        return;
    if (hero_slot_item_id(0) == ITEM_TRESPASSER)
        return;
    if (g_hero.state.current == HERO_STATE_THRUSTER_HOVER) {
        scale = g_frame_scale_sq;
        hero_joint_eases[HERO_JOINT_ARM_2].rot_target.f[1] = -DEG(20);
        hero_joint_eases[HERO_JOINT_ARM_2].accel = scale * 0.05f;
        hero_joint_eases[HERO_JOINT_ARM_2].max_speed = scale * 0.3f;
    }
    reach = 1.29999995f;
    if (g_hero.item_near_wall != 0)
        reach = 1.5999999f;
    height = 0.569999993f;
    if (g_hero.item_anim_active != 0)
        height = 0.699999988f;
    if (probe_hero_forward_collision(0, height, reach) == 0)
        return;
    if (g_hero.item_anim_active != 0) {
        if (coll_hit_result.moby != 0) {
            if (is_crate_moby(coll_hit_result.moby) != 0)
                return;
        }
    }
    wall_scale = g_frame_scale_sq;
    hero_joint_eases[HERO_JOINT_ARM_2].accel = wall_scale * 0.05f;
    hero_joint_eases[HERO_JOINT_ARM_2].max_speed = wall_scale * 0.3f;
    from = &g_hero.motion.pos;
    lift = fast_vec_dist(from, &coll_hit_result.point);
    lift = lift - g_hero.capsule_radius;
    lift = (1.29999995f - lift) / 1.29999995f;
    lift = lift * 1.25f;
    lift = lift * -DEG(70);
    if (lift > -DEG(30))
        lift = -DEG(30);
    if (lift < -DEG(70))
        lift = -DEG(70);
    hero_joint_eases[HERO_JOINT_ARM_2].rot_target.f[1] = lift;
    g_hero.item_near_wall = 1;
}
/* Forgets where the idle hero looks and how the joints of the tail are turned. */
void clear_hero_idle_rotation_targets(void) {
    Hero *hero = (char *)&g_hero;
    char *view;
    int i;
    hero->idle_look_pitch = 0;
    hero->idle_look_yaw = 0;
    view = hero;
    for (i = 3; i >= 0; i--) {
        ((Hero *)view)->idle_joint_rot[0].i[1] = 0;
        ((Hero *)view)->idle_joint_rot[0].i[2] = 0;
        view += sizeof(Vec4);
    }
}

#define PEEK_PITCH_MAX 0.471238881f /* 27 degrees, one float step less */
#define PEEK_DEPTH 1.4f /* never decides: edge_drop_depth is over 3 at every edge, as it counts from 1 over the feet */

extern float sound_volume_f[] __asm__("D_0015EEF0") MACRO_ADDR;
extern float sound_volume_p[] __asm__("D_0015EEF0") MACRO_ADDR;
extern short g_frame_scale_sq_g __asm__("D_0015EE64");
extern float g_frame_scale_sq_m __asm__("D_0015EE64") MACRO_ADDR;

/* Where the head of the hero turns, and the neck with it at about half. At an edge (edge_ahead) they look down into
   it, more the deeper it is and the nearer the edge, 27 degrees at most. Standing still with nothing to look at
   (update_hero_target_tracking) they look somewhere at random, for 1.5 to 4.7 seconds; the idle fidgets have their
   own movements, so during those the head turns less. First the size of the head, for the two cheats. */
void update_hero_head_look(void) {
    Hero *clank_wearer;
    float pitch;
    float scale;
    float limit;
    float slowness;
    int anim;
    float neck_scale;
    float idle_scale;
    if (gCheats[CHEAT_BIG_HEAD_CLANK] != 0) {
        clank_wearer = &g_hero;
        if (*(int *)&clank_wearer->items[3].moby2 != 0) {
            hero_joint_eases[HERO_JOINT_PACK].scale = big_head_clank_scale;
        }
    }
    hero_joint_eases[HERO_JOINT_BIG_HEAD].scale =
        sound_volume_f[9] /* KEPT: the size of the big head, from the volume table */;
    if (gCheats[CHEAT_BIG_HEAD_RATCHET] != 0) {
        ApproachValue(&sound_volume_p[9], 1.57f, 0.05f);
    } else {
        ApproachValue(&sound_volume_p[9], 0.92f, 0.05f);
    }
    if (g_hero.edge_ahead != 0 && g_hero.edge_drop_depth > PEEK_DEPTH && g_hero.wall_probe_distance > 1.0f) {
        scale = *(float *)&g_frame_scale_sq_g;
        set_hero_head_ease(scale * 0.015f, scale * 0.3f);
        pitch = g_hero.edge_drop_depth * 1.5f * DEG_TO_RAD + DEG(11);
        if (pitch > PEEK_PITCH_MAX)
            pitch = PEEK_PITCH_MAX;
        limit = (1.0f - g_hero.edge_probe_offset) * 35.0f * DEG_TO_RAD;
        if (limit < pitch)
            pitch = limit;
        neck_scale = g_frame_scale_sq_m;
        hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] = pitch;
        set_hero_neck_ease(neck_scale * 0.008f, neck_scale * 0.3f);
        hero_joint_eases[HERO_JOINT_NECK].rot_target.f[1] = hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] * 0.7f;
        return;
    }
    if (g_hero.state.current != HERO_STATE_IDLE)
        return;
    anim = g_hero.moby->next_seq;
    if ((unsigned char)anim >= 3 && (unsigned char)anim != HERO_ANIM_WATER_SURFACE_ENTRY)
        return;
    if (g_hero.look_target != 0)
        return;
    if ((unsigned)(anim - 1) < 2) {
        g_hero.idle_look_timer = random_int_between(scale_ticks(40), scale_ticks(70));
    }
    if (fast_dec_timer((int *)&g_hero.idle_look_timer) != 0) {
        g_hero.idle_look_pitch = -random_float_between(-DEG(9), DEG(25));
        g_hero.idle_look_yaw = randf_sym(DEG(20), 0.99483764f); /* 57 degrees, one float step less */
        slowness = random_float_between(0.0f, 1.0f);
        g_hero.idle_look_ease_rate = lerp_float(0.015f, 0.007f, slowness);
        g_hero.idle_look_damping = lerp_float(0.29f, 0.3f, slowness);
        g_hero.idle_look_timer = random_int_between(scale_ticks(90), scale_ticks(200));
        g_hero.idle_look_timer += truncate_float_to_s32((float)scale_ticks(80) * slowness);
    }
    if ((unsigned)(g_hero.moby->next_seq - 1) < 2) {
        if (g_hero.idle_look_yaw > DEG(20)) {
            g_hero.idle_look_yaw = DEG(20);
        } else if (g_hero.idle_look_yaw < -DEG(20)) {
            g_hero.idle_look_yaw = -DEG(20);
        }
        if (g_hero.idle_look_pitch > DEG(15))
            g_hero.idle_look_pitch = DEG(15);
        if (g_hero.idle_look_pitch < 0.0f)
            g_hero.idle_look_pitch = 0.0f;
    }
    set_hero_head_ease(g_hero.idle_look_ease_rate, g_hero.idle_look_damping);
    idle_scale = g_frame_scale_sq_m;
    hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = g_hero.idle_look_yaw;
    hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] = g_hero.idle_look_pitch;
    set_hero_neck_ease(idle_scale * 0.008f, idle_scale * 0.3f);
    hero_joint_eases[HERO_JOINT_NECK].rot_target.f[2] = hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] * 0.52f;
    hero_joint_eases[HERO_JOINT_NECK].rot_target.f[1] = hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] * 0.55f;
}

/* While the hero stands still: turns the four joints of the tail (assumed) to a random angle, each at its own time,
   0.6 to 2.5 seconds. The first three swing to a side and may go to the same side again. The last also moves up and
   down, and always goes to the other side. */
void update_hero_idle_tail(void) {
    Hero *base = (char *)&g_hero;
    int *timers;
    Hero *hero;
    int joint, record;
    char *eases;

    if (base->state.current != HERO_STATE_IDLE)
        return;
    if (base->moby->next_seq != HERO_ANIM_IDLE)
        return;
    timers = base->idle_joint_timers;
    hero = base;
    eases = (char *)hero_joint_eases;
    for (joint = 0; joint < 4; joint++) {
        Hero *turns;
        if (fast_dec_timer(&timers[joint])) {
            if (joint == 0) {
                int *timer;
                hero->idle_joint_rot[0].f[2] = randf_sym(DEG(10), DEG(30));
                timer = (int *)VIA_BASE(hero_idle_rotation_timers);
                *timer = random_int_between(scale_ticks(70), scale_ticks(150));
            } else if (joint == 1) {
                *(float *)((char *)timers - 40) /* KEPT: idle_joint_rot[1].f[2] */ = randf_sym(DEG(10), DEG(30));
                timers[1] = random_int_between(scale_ticks(40), scale_ticks(90));
            } else if (joint == 2) {
                *(float *)((char *)timers - 24) /* KEPT: idle_joint_rot[2].f[2] */ = randf_sym(DEG(15), DEG(50));
                timers[2] = random_int_between(scale_ticks(40), scale_ticks(90));
            } else {
                float old_yaw, new_yaw;
                ((Hero *)((char *)hero + joint * sizeof(Vec4)))->idle_joint_rot[0].f[1] =
                    random_float_between(-DEG(5), DEG(30));
                old_yaw = ((Hero *)((char *)hero + joint * sizeof(Vec4)))->idle_joint_rot[0].f[2];
                new_yaw = randf_sym(DEG(20), DEG(55));
                ((Hero *)((char *)hero + joint * sizeof(Vec4)))->idle_joint_rot[0].f[2] = new_yaw;
                if ((old_yaw <= 0 && new_yaw <= 0) || (old_yaw >= 0 && new_yaw >= 0))
                    ((Hero *)((char *)hero + joint * sizeof(Vec4)))->idle_joint_rot[0].f[2] =
                        -((Hero *)((char *)hero + joint * sizeof(Vec4)))->idle_joint_rot[0].f[2];
                timers[joint] = random_int_between(scale_ticks(35), scale_ticks(70));
            }
        }
        turns = (char *)hero + joint * sizeof(Vec4);
        record = joint + HERO_JOINT_TAIL_1;
        base = (char *)(record * sizeof(struct HeroEase));
        {
            struct HeroEase *ease = eases + (int)base;
            ease->rot_target.f[2] = turns->idle_joint_rot[0].f[2];
            ease->rot_target.f[1] = turns->idle_joint_rot[0].f[1];
        }
    }
}

extern char *active_mobies[];

/* Turns the head of the hero to the moby that asks for it the most, while they stand, run, jump, fall or are hurt.
   Every seventh frame it picks one: within its own look_range, less than 110 degrees to the side and 60 up or down.
   A higher look_priority wins, and so does a lower score, which is the distance times one plus the angle; the moby it
   has now gets 1.5 off against flicker. BUG: a near moby of low priority also beats one of high priority that came
   before it in the list. It must be in sight of the hero. The angle to it counts up to 59 degrees to the side, 35
   down and 25 up, and right after a hit up to 17 to the side only. The head turns 0.7 of it to the side, and the
   joint under the head about half of that. */
void update_hero_target_tracking(void) {
    char *flincher;
    int i;
    Moby *moby;
    char *best;
    float best_priority, best_score;
    float sight[8];
    Hero *sight_end; /* KEPT: &sight[4], a place; the type gives the order of the code */
    MobyTargetInfo *info, *look_info;
    Moby *target;
    float yaw, pitch;
    int mode = g_hero.state.control_mode;
    if (mode != HERO_MODE_RUN && mode != HERO_MODE_JUMP && mode != HERO_MODE_FALL && mode != HERO_MODE_HURT &&
        mode != HERO_MODE_IDLE) {
        g_hero.look_target = 0;
        return;
    }
    if (g_hero.moby->next_seq == HERO_ANIM_IDLE_HURT)
        return;
    if (level_frame_counter % 7 == 0) {
        best_score = 100000000.0f;
        best_priority = 0.0f;
        best = 0;
        for (i = 0; (moby = (Moby *)active_mobies[i]) != 0; i++) {
            info = (MobyTargetInfo *)get_moby_target_info_lvl(moby);
            if (info != 0) {
                float distance, angle, score, priority;
                distance = vec_distance_xy(&g_hero.motion.pos, &moby->pos);
                if ((float)info->look_range < distance)
                    continue;
                angle =
                    FastDiffRots(fast_atan2(moby->pos.x - g_hero.motion.pos.f[0], moby->pos.y - g_hero.motion.pos.f[1]),
                                 g_hero.motion.rot.f[2]);
                if (DEG(110) < angle)
                    continue;
                if (DEG(60) < absolute_float(fast_atan2(vec_distance_xy(&moby->pos, &g_hero.motion.pos),
                                                        g_hero.motion.pos.f[2] - moby->pos.z)))
                    continue;
                score = angle * distance + distance;
                if ((int)moby == g_hero.look_target) {
                    score -= 1.5f;
                    if (score < 0.0f)
                        score = 0.0f;
                }
                priority = (float)info->look_priority;
                if (best_priority < priority)
                    goto take;
                if (score < best_score) {
                take:
                    if (priority > best_priority)
                        best_priority = priority;
                    best_score = score;
                    best = (char *)moby;
                }
            }
        }
        g_hero.look_target = (int)best;
    }
    if (g_hero.look_target == 0)
        return;
    transform_hero_local_offset_to_world(sight, 0.0f, 0.0f, 1.2f);
    sight_end = (Hero *)((char *)&sight[4]);
    qcopy(sight_end->rot_matrix, &(*(Moby **)&g_hero.look_target)->pos);
    sight[6] += 0.5f;
    if (coll_line(sight, sight_end, COLL_NO_SHAPES, 0, 0))
        g_hero.look_target = 0;
    target = (char *)g_hero.look_target;
    if (target == 0)
        return;
    qcopy(sight, &target->pos);
    look_info = (MobyTargetInfo *)get_moby_target_info_lvl(target);
    if (look_info != 0)
        sight[2] += (float)look_info->look_height * 0.125f /* eighths */;
    transform_hero_local_offset_to_world(&sight[4], 0.3f, 0.0f, 0.85f);
    yaw = FastSubRots(fast_atan2(sight[0] - sight[4], sight[1] - sight[5]), g_hero.motion.rot.f[2]);
    pitch = fast_atan2(vec_distance_xy(sight, sight_end->rot_matrix), sight[6] - sight[2]);
    if (yaw > DEG(59))
        yaw = DEG(59);
    else if (yaw < -DEG(59))
        yaw = -DEG(59);
    if (pitch > DEG(35))
        pitch = DEG(35);
    if (pitch < -DEG(25))
        pitch = -DEG(25);
    flincher = (char *)&g_hero;
    if (scale_ticks(77) - scale_ticks(50) < ((Hero *)flincher)->invulnerable_frames) {
        if (yaw > DEG(17))
            yaw = DEG(17);
        else if (yaw < -DEG(17))
            yaw = -DEG(17);
        pitch = 0.0f;
    }
    set_hero_head_ease(g_frame_scale_sq * 0.021f, g_frame_scale_sq * 0.27f);
    hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[1] = pitch;
    hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] = yaw * 0.7f;
    set_hero_head_base_ease(g_frame_scale_sq * 0.014f, g_frame_scale_sq * 0.3f);
    hero_joint_eases[HERO_JOINT_HEAD_BASE].rot_target.f[2] = hero_joint_eases[HERO_JOINT_HEAD].rot_target.f[2] * 0.55f;
}

extern void configure_hero_point_effect_emission_r(s32, s32, s32, s32, f32, f32) __asm__("func_L00_00233B08");

extern void spawn_jittered_effect_particle_with_optional_basis_v(void *, void *, f32) __asm__("func_L00_0026ED30");
/* HeroItemSlot.dust_flags */
#define DUST_FORWARD 1 /* flies the way the hero faces */
#define DUST_OFF 0x80

/* Puts the feet flat on uneven ground, and bends the legs for it: foot_height is how much higher the ground is under
   each foot, foot_pitch and foot_roll how it slopes there. Not with the Magneboots at work. With boots on, the
   hero's own feet are made tiny, to hide them in the boots. Then dust at the feet, as
   configure_hero_point_effect_emission asked, and of its own accord while stopping and after landing
   (frames_since_landing, assumed).
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_00203b18.c, FUN_L00_0020b1d8. */
void update_hero_easing_targets_and_point_effects(void) {
    u8 foot[16] __attribute__((aligned(16)));
    f32 leg_1, leg_2;
    u8 *basis;
    s32 i;
    if (is_hero_in_water_or_dying())
        return;
    if (0.03f < absolute_float(g_hero.foot_height.f[0]) || 0.03f < absolute_float(g_hero.foot_height.f[1]) ||
        DEG(4) < absolute_float(g_hero.foot_pitch.f[0]) || DEG(4) < absolute_float(g_hero.foot_pitch.f[1]) ||
        DEG(4) < absolute_float(g_hero.foot_roll.f[0]) || DEG(4) < absolute_float(g_hero.foot_roll.f[1])) {
        if (g_hero.magnet_mode != 1 /* held to magnet ground */) {
            hero_joint_eases[HERO_JOINT_FOOT_1].rot_target.f[1] = -g_hero.foot_pitch.f[0];
            hero_joint_eases[HERO_JOINT_FOOT_2].rot_target.f[1] = -g_hero.foot_pitch.f[1];
            leg_1 = fast_atan2(0.2f, g_hero.foot_height.f[0]) * 1.2f;
            leg_2 = -fast_atan2(0.2f, g_hero.foot_height.f[1]) * 1.2f;
            if (DEG(45) < leg_1)
                leg_1 = DEG(45);
            if (leg_1 < -DEG(10))
                leg_1 = -DEG(10);
            if (DEG(10) < leg_2)
                leg_2 = DEG(10);
            if (leg_2 < -DEG(45))
                leg_2 = -DEG(45);
            hero_joint_eases[HERO_JOINT_LEG_1].rot_target.f[0] = leg_1;
            hero_joint_eases[HERO_JOINT_LEG_2].rot_target.f[0] = leg_2;
            hero_joint_eases[HERO_JOINT_FOOT_1].rot_target.f[0] = -FastSubRots(g_hero.foot_roll.f[0], -leg_1);
            hero_joint_eases[HERO_JOINT_FOOT_2].rot_target.f[0] = -FastSubRots(g_hero.foot_roll.f[1], -leg_2);
        }
    }
    if (g_hero.items[1].moby) {
        hero_joint_eases[HERO_JOINT_FOOT_1].scale = 0.01f;
        hero_joint_eases[HERO_JOINT_FOOT_2].scale = 0.01f;
    }
    if (!(g_hero.items[6].dust_flags & DUST_OFF)) {
        if (g_hero.state.current == HERO_STATE_STOP)
            configure_hero_point_effect_emission_r(1, 2, 1, 0, 0.021f, 0.002f);
        if (g_hero.state.control_mode == HERO_MODE_JUMP && g_hero.frames_since_landing > 0 &&
            g_hero.frames_since_landing < scale_ticks(12))
            configure_hero_point_effect_emission_r(1, 2, 0, 1, 0.016f, 0.002f);
        if (g_hero.items[6].dust_frames <= 0)
            return;
        if (g_hero.items[6].dust_count == 0)
            return;
        basis = 0;
        if (g_hero.items[6].dust_flags & DUST_FORWARD)
            basis = (u8 *)&g_hero.moby->rot_row0;
        g_hero.items[6].dust_frames--;
        moby_point_position(g_hero.moby, RATCHET_POINT_FEET, foot);
        for (i = 0; i < g_hero.items[6].dust_count; i++)
            spawn_jittered_effect_particle_with_optional_basis_v(
                foot, basis,
                g_hero.items[6].dust_size +
                    random_float_between(-g_hero.items[6].dust_size_range, g_hero.items[6].dust_size_range));
        moby_point_position(g_hero.moby, RATCHET_POINT_FEET + 1, foot);
        for (i = 0; i < g_hero.items[6].dust_count; i++)
            spawn_jittered_effect_particle_with_optional_basis_v(
                foot, basis,
                g_hero.items[6].dust_size +
                    random_float_between(-g_hero.items[6].dust_size_range, g_hero.items[6].dust_size_range));
    } else
        g_hero.items[6].dust_frames = 0;
}
typedef unsigned int u128_20b5b8 __attribute__((mode(TI)));

/* ---- Walls and ledges in the air ---- */

/* Looks for a wall that the hero can jump from, in the air: steeper than 75 degrees, near, within 50 degrees of
   straight ahead, and not a ledge to grab where they will be in 20 ticks (then ledge_ahead_timer runs instead). It
   is found with a ray at 1.7 or 3 over the hero's position; ground type 10 and GROUND_SLIPPERY_NO_LEDGE do not
   count. After one wall jump the next wall must face the other way (170 degrees). Where all fits, wall_jump_window
   runs for 6 or 7 frames in which Cross is a wall jump.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_help_00203b18.c, FUN_L00_0020b5b8. */
void probe_hero_airborne_wall_contact(void) {
    Vec4 pos, reach, local_normal;
    u8 *normal;
    s32 ticks;
    s32 ground;
    f32 measure;
    f32 height;
    f32 max_distance;
    f32 fall, rise, step_x, step_y;

    if (g_hero.ground_distance < 0.4f) {
        return;
    }
    if (gravity_z(&g_hero.motion.velocity) < g_frame_time * -20.0f) {
        return;
    }
    if (g_hero.ledge_found != 0) {
        g_hero.wall_jump_window = 0;
        return;
    }
    qcopy(&pos, &g_hero.motion);
    ticks = scale_ticks(20);
    {
        f32 ticks_f = (f32)ticks;
        fall = g_hero.jump_gravity * ticks_f;
        rise = g_hero.motion.velocity.f[2] * ticks_f;
        step_x = g_hero.motion.displacement.f[0] * ticks_f;
        step_y = g_hero.motion.displacement.f[1] * ticks_f;
        pos.f[2] = pos.f[2] + rise - fall * ticks_f * 0.5f;
    }
    pos.f[0] = pos.f[0] + step_x;
    pos.f[1] = pos.f[1] + step_y;
    if (probe_hero_ledge_edge(&pos, &g_hero.motion.rot.f[2]) != 0) {
        g_hero.wall_jump_window = 0;
        g_hero.ledge_ahead_timer = ticks + 2;
        return;
    }
    if (probe_hero_forward_collision(0, 0.3f, 1.0f) == 0) {
        return;
    }
    height = 1.7f;
    if (g_hero.state.current != HERO_STATE_WALL_JUMP) {
        if (g_hero.wall_is_moby == 0 || g_hero.wall_is_crate != 0) {
            height = 3.0f;
        }
    }
    transform_hero_polar_offset_to_world(&pos, 0.0f, 0.0f, height);
    transform_hero_polar_offset_to_world(&reach, g_hero.capsule_radius + 1.4f, 0.0f, height);
    if (coll_line(&pos, &reach, COLL_NO_SHAPES, 0, 0) == 0) {
        return;
    }
    ground = CollType();
    if (ground == 10) { /* a kind without a name; what it is is not known */
        return;
    }
    if (ground == GROUND_SLIPPERY_NO_LEDGE) {
        return;
    }
    normal = (u8 *)&coll_hit_result.normal;
    if (compute_gravity_relative_vector_inclination(normal) < DEG(75)) {
        return;
    }
    transform_vector(&local_normal, normal, g_hero.inv_rot_matrix);
    measure = fast_atan2(local_normal.f[0], local_normal.f[1]);
    measure = FastDiffRots(measure, DEG(180));
    if (DEG(50) < measure) {
        return;
    }
    if (g_hero.state.current == HERO_STATE_WALL_JUMP) {
        max_distance = 0.95f;
    } else {
        max_distance = 0.72f;
    }
    measure = vec_distance_xy(normal - 32 /* CollisionHit.point */, &pos);
    if (max_distance < measure) {
        return;
    }
    {
        CollisionHit *hit;
        *(u128_20b5b8 *)&g_hero.wall_plane = *(u128_20b5b8 *)normal;
        hit = (CollisionHit *)(normal - 64);
        measure = fast_atan2(hit->normal.f[0], hit->normal.f[1]);
    }
    g_hero.wall_plane.f[3] = measure;
    if (g_hero.state.control_mode != HERO_MODE_JUMP && g_hero.state.prev_control_mode != HERO_MODE_JUMP &&
        g_hero.state.prev2_control_mode != HERO_MODE_JUMP) {
        return;
    }
    if (g_hero.wall_jump_used != 0) {
        measure = FastDiffRots(g_hero.wall_jump_plane.f[3], g_hero.wall_plane.f[3]);
        if (measure < DEG(170)) {
            return;
        }
    }
    if (g_hero.state.current == HERO_STATE_WALL_JUMP) {
        g_hero.wall_jump_window = scale_ticks(7);
    } else {
        g_hero.wall_jump_window = scale_ticks(6);
    }
}

/* Takes the Hologuise off. */
void take_off_hologuise(void) {
    if (g_hero.vehicle_mode == HERO_AS_HOLOGUISE) {
        exit_hero_vehicle_mode();
    }
}

extern void take_off_hologuise(void);

/* Acts on the kind of ground (ground_type) the hero is on. First a flag for it: water, magnet, ice, slippery and so on.
   Then the states that such ground starts, as sinking, burning and falling to death. */
void apply_hero_ground_effects(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_ground_effects.inc"
#undef HERO_LEVEL
}

/* Looks for an edge ahead that the hero can hang from, and stores where: ledge_hang_pos, ledge_top_z,
   ledge_normal_yaw and ledge_moby. Only for Ratchet and Clank, and only while falling, late in a jump, or moving
   along a ledge.
     1. From where the hero will be in 2 ticks, four rays down, a little further ahead each time, look for a flat top
        (within 20 degrees) at the height of the hands. No water, no ground type that forbids ledges, and a moby only
        when its flags allow it.
     2. Nothing may be between the hero and that top, and it must be high enough over the ground.
     3. Five rays below the top look for the front of the ledge, which gives its direction. The hero must face it
        within 65 degrees.
     4. From the top it steps back out in steps of 0.03 until the top ends: that is the edge. The hero hangs 0.45 in
        front of it and 1.43 below. */
void check_ledge_grab(void){
#define HERO_LEVEL 0
#include "overlays/shared/hero_features.h"
#include "overlays/shared/hero_ledge_grab.inc"
#undef HERO_LEVEL
}
