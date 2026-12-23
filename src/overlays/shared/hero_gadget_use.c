/* The hero's items in use: changing the item of a slot, what the fire button does for each item, the probes for walls
   and edges around the hero, and the hoverboard races of Rilgar and Kalebo III (tricks, boosts, laps, crashes). Starts
   at 0x00237B00. */
#include "common.h"
#include "structs/freeze_screen.h"
#include "enums/help_record.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "structs/pad.h"
#include "pvars/blaster.h"
#include "structs/hero.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "overlays/shared/morphoray_chicken_and_drones.h"
#include "overlays/shared/vendor_menu.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_ground_collision.h"
#include "structs/collision.h"
#include "structs/hero_views.h"
#include "structs/item_def.h"
#include "structs/moby_anim.h"
#include "structs/path.h"
#include "structs/usage_stats.h"
#include "structs/hero_attack.h"
#include "pvars/hoverboard.h"
#include "enums/level.h"
#include "enums/ground_type.h"
#include "enums/hero_anim.h"
#include "enums/hero_state.h"
#include "enums/special_item.h"
#include "enums/moby_class.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/audio/sound.h"
#include "overlays/shared/moby_frame_packet.h"
#include "overlays/shared/npc_dialog_and_pad_history.h"
#include "overlays/shared/sound_playback.h"
#include "overlays/shared/particle_spawns_and_path_splines.h"
#include "overlays/shared/trigger_switches_and_hoverboard.h"
#include "overlays/l05_rilgar/hero_idle_and_items.h"
#include "overlays/l05_rilgar/hero_collision.h"
#include "callees.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/frame_counts.h"
#include "game/ui/hud.h"
#include "game/gameplay/freeze.h"

extern unsigned char special_items_base[];
extern unsigned char special_item_veldin2_red_lock_down[] NOT_SDA;
extern unsigned char hero_globals_base[] NOT_SDA;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern char pad_globals_base[];
extern char help_stats_base[];
extern CollisionHit rilgar_coll_hit;
extern Hero g_hero;
extern char hero_pos[];
extern char gSkillPoints[];
extern int chosen_items[];
extern PadState g_controller_state;
extern char usage_stats[];

/* ---- The hoverboard's stick, and poses that tilt ---- */

/* The stick for the hoverboard, smoothed so that the board does not jerk: smoothed[2] follows the stick to the left and
   smoothed[1] the stick down, each by at most step a frame. out gets the two, from -1 to 1. */
void smooth_hoverboard_stick(float *out, float *smoothed, float step) {
    struct Hero *hero = &g_hero;
    float stick[2];
    stick[0] = -hero->stick_x;
    stick[1] = hero->stick_y;
    ApproachValue(smoothed + 2, stick[0], step);
    if (smoothed[2] > 1.0f)
        smoothed[2] = 1.0f;
    if (smoothed[2] < -1.0f)
        smoothed[2] = -1.0f;
    out[0] = smoothed[2];
    ApproachValue(smoothed + 1, stick[1], step);
    if (smoothed[1] > 1.0f)
        smoothed[1] = 1.0f;
    if (smoothed[1] < -1.0f)
        smoothed[1] = -1.0f;
    out[1] = smoothed[1];
}
/* hero_get_state_aim_pitch for the hoverboard levels: 1 when the arms should leave hero animation anim alone, with the
   angle to hold the item at in *pitch (0 for most). The trick poses with a rocket in hand count too.
   update_hero_item_slot_blends calls it on those levels. */
int l05_hero_get_state_aim_pitch(int anim, float *pitch) {
    struct Hero *hero;
    *pitch = 0.0f;
    hero = &g_hero;
    if (hero->state.control_mode == HERO_MODE_HOVERBOARD && hero->race_ammo != 0 &&
        (unsigned int)(hero->moby->next_seq - HERO_ANIM_BOARD_TRICK_1) < 4)
        return 1;
    switch (anim) {
        case HERO_ANIM_ICE_RUN:
            *pitch = -DEG(55);
            return 1;
        case HERO_ANIM_HIGH_JUMP:
        case HERO_ANIM_HIGH_JUMP + 1:
        case HERO_ANIM_HIGH_JUMP + 3: {
            struct Hero *high_jumper = &g_hero;
            if (high_jumper->anim_frame > 25.0f)
                *pitch = -DEG(75);
            return 1;
        }
        case HERO_ANIM_GRIND:
        case HERO_ANIM_GRIND_OTHER_SIDE:
        case HERO_ANIM_GRIND_POSE:
        case HERO_ANIM_GRIND_POSE + 1:
        case HERO_ANIM_GRIND_JUMP:
        case HERO_ANIM_WADE:
        case HERO_ANIM_ICE_STOP:
        case HERO_ANIM_IDLE_ICE:
            return 1;
    }
    return 0;
}
INCLUDE_ASM("asm/overlays", func_L05_0023BA64);
INCLUDE_ASM("asm/overlays", func_L05_0023BAA0);

/* ---- Changing items, the probes ahead, and going into the water ---- */

extern unsigned char item_available[];
extern int quick_swap_item MACRO_ADDR;
extern int wrench_in_hand MACRO_ADDR;

extern ItemDef rilgar_item_defs[];
extern int thruster_pack_chosen MACRO_ADDR;

/* Slot i of the hero. KEPT: items[i] adds in another order. */
#define ITEM_SLOT(hero, i) (((Hero *)((char *)(hero) + (i) * sizeof(HeroItemSlot)))->items[0])

/* Changes the item of slot i when something asks for it: hero_switch_item for the hoverboard levels. In a race the
   rocket launcher stays in hand while there are rockets, and outside of one the hero puts it away. The order: the
   Wrench (Square, or forced), the last weapon (Circle), what the place needs (Magneboots on magnet ground,
   Grindboots on a rail, the O2 Mask and Hydro-Pack in water), the old item back after that, the Hologuise, and then
   pending_item, which the menus set. In saved_item and pending_item ITEM_TAKE_OFF stands for an empty slot. The old
   moby is put away first; hero_update_items does the rest. */
void l05_hero_switch_item(int i) {
#define HERO_LEVEL 5
#include "overlays/shared/hero_features.h"
#define item_defs rilgar_item_defs
#define chosen_item_ids chosen_items
#include "overlays/shared/hero_switch_item.inc"
#undef HERO_LEVEL
#undef item_defs
#undef chosen_item_ids
}

extern int rilgar_frame_count_r __asm__("D_L05_0015F6B0") MACRO_ADDR;
extern u8 rilgar_hero_bob_attach_euler[] NOT_SDA;


/* Moves the hero for this frame and looks around them. Every third frame: the wall up to 4 in front. Every fifth frame,
   on the ground: whether an edge with a drop of more than 2 is 1.1 ahead, how deep it is (from 1 over the feet) and
   how far away. Last, the hoverboard goes to where the hero is, 0.21 up along their own axes.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/ui/help/00237488.c, FUN_L05_0024bdc0. */
void l05_update_hero_motion_and_collision_probes(void) {
#define HERO_LEVEL 5
#include "overlays/shared/hero_features.h"
#define apply_hero_motion_and_resolve_collisions l05_apply_hero_motion_and_resolve_collisions
#define coll_hit_result rilgar_coll_hit
#define hero_bob_attach_euler rilgar_hero_bob_attach_euler
#define level_frame_count rilgar_frame_count_r
#include "overlays/shared/hero_move_and_probe.inc"
#undef HERO_LEVEL
#undef apply_hero_motion_and_resolve_collisions
#undef coll_hit_result
#undef hero_bob_attach_euler
#undef level_frame_count
}

extern short rilgar_frame_count;

/* Brings the hero to the surface of the water: 1 when that starts now. It does when they fall through the surface where
   it is deeper than 0.8, or are 0.8 under it, or 0.7 after a jump out of the water, or swim up to within 0.4 of it. Now
   and then it also looks for a surface over the hero: with GROUND_WATER there and nothing solid between it and them,
   they are under water already and start to swim. Not on the hoverboard, nor while they drown or crash with it. */
int l05_try_enter_hero_water_state(void) {
    struct Hero *hero = &g_hero;
    int enters;
    int mode = hero->state.control_mode;
    int state;
    float ray_start[4];
    float ray_end[4];
    if ((unsigned)(mode - HERO_MODE_OLD_HOVERBOARD) < 2)
        return 0;
    state = hero->state.current;
    if (state == HERO_STATE_HOVERBOARD_WALL_HIT || state == HERO_STATE_HOVERBOARD_CRASH ||
        state == HERO_STATE_HOVERBOARD_SPLASH || state == HERO_STATE_DROWN)
        return 0;
    enters = 0;
    if (hero->in_water != 0) {
        if (mode == HERO_MODE_SWIM) {
            if (hero->state.step != STEP_DIVES) {
                if (0.0f < hero->motion.displacement.f[2]) {
                    if (hero->water_surface_z - 0.4f < hero->motion.pos.f[2])
                        enters = 1;
                }
            }
        } else if (mode != HERO_MODE_WATER_SURFACE && mode != HERO_MODE_LEDGE) {
            /* How near the surface counts: at least as near as they move in a frame. */
            float reach = 0.2f;
            float to_surface;
            if (reach < absolute_float(hero->motion.velocity.f[2]) + 0.07f)
                reach = absolute_float(hero->motion.velocity.f[2]) + 0.07f;
            to_surface = absolute_float(hero->water_surface_z - (hero->motion.pos.f[2] + 0.45f));
            if (to_surface < reach) {
                int mode_now = hero->state.control_mode;
                if (!(mode_now == HERO_MODE_JUMP && hero->past_jump_apex == 0)) {
                    if (0.8f < hero->water_depth) {
                        if (hero->motion.displacement.f[2] < 0.0f)
                            enters = 1;
                    }
                }
            }
            {
                struct Hero *q = &g_hero;
                if (q->motion.pos.f[2] < q->water_surface_z - 0.8f) {
                    if (q->state.control_mode != HERO_MODE_JUMP || q->past_jump_apex != 0)
                        enters = 1;
                }
            }
        }
    }
    {
        struct Hero *h = &g_hero;
        float unused_reach = 0.27f; /* computed as above, and not used */
        if (unused_reach < absolute_float(h->motion.velocity.f[2]) + 0.07f)
            unused_reach = absolute_float(h->motion.velocity.f[2]) + 0.07f;
        if (h->state.current == HERO_STATE_WATER_JUMP) {
            if (h->past_jump_apex != 0) {
                if (h->motion.pos.f[2] < h->water_surface_z - 0.7f)
                    enters = 1;
            }
        }
    }
    {
        struct Hero *p = &g_hero;
        int mode_now = p->state.control_mode;
        int frame;
        float above;
        int ground_type;
        if ((unsigned)(mode_now - HERO_MODE_SWIM) < 2 || mode_now == HERO_MODE_HURT || mode_now == HERO_MODE_DYING ||
            p->state.current == HERO_STATE_WATER_JUMP)
            goto done;
        /* Every 16 frames a ray down to 1.3 over the feet from 4 over them, every 64 from 16. */
        frame = *(int *)&rilgar_frame_count;
        if (frame % 16u)
            goto done;
        above = 4.0f;
        if (frame % 64u == 0)
            above = 16.0f;
        hero_get_collision_ray_endpoints(ray_start, ray_end, 0, above, 1.3f);
        if (coll_line(ray_start, ray_end, COLL_NO_SHAPES, (int)p->moby, 0) == 0)
            goto done;
        ground_type = CollType();
        p->ground_type = ground_type;
        if ((ground_type << 16) != GROUND_WATER)
            goto done;
        ray_start[2] = rilgar_coll_hit.point.f[2] - 0.01f;
        if (coll_line(ray_start, ray_end, COLL_NO_SHAPES, (int)p->moby, 0) != 0)
            goto done;
        l05_HeroEnterMoveState(HERO_STATE_SWIM_IDLE, 1);
        return 1;
    }
done:
    if (enters) {
        l05_HeroEnterMoveState(HERO_STATE_WATER_SURFACE_ENTRY, 1);
        play_hero_sound(3, 0);
    }
    return enters;
}
/* ---- What the button of the item in hand does ---- */

extern int chosen_items_r __asm__("D_00141760");
extern HeroAttack rilgar_attack_records[];
extern int rilgar_hero_hover_start_tap_timer SDATA(rilgar_hero_hover_start_tap_timer);

extern int truncate_float_to_s32(float);

extern unsigned short help_records_131_count[] NOT_SDA;
extern unsigned short usage_stats_entry27_count[] NOT_SDA;

extern Moby *rilgar_mobys_r __asm__("D_L05_00160098") MACRO_ADDR;
extern int g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;

/* What the button of the item in hand does: an attack with the Wrench, a swing, a shot, a throw. Each item has its own
   list of modes it works in. Returns 1 when the hero got a new state from it. At the end, whatever the item: R1 pressed
   twice starts the hover of the Thruster-Pack. */
int l05_process_hero_equipped_item_input(void) {
#define HERO_LEVEL 5
#include "overlays/shared/hero_features.h"
#define HeroEnterMoveState l05_HeroEnterMoveState
#define attack_records rilgar_attack_records
#define hero_hover_start_tap_timer rilgar_hero_hover_start_tap_timer
#define chosen_items chosen_items_r
#define moby_pool rilgar_mobys_r
#include "overlays/shared/hero_item_input.inc"
#undef HERO_LEVEL
#undef HeroEnterMoveState
#undef attack_records
#undef hero_hover_start_tap_timer
#undef chosen_items
#undef moby_pool
}

/* ---- The hoverboard: tricks, races and crashes ---- */

/* Hero.air_pose_index: the trick, by its button. HERO_ANIM_BOARD_TRICK_1 and on, in the same order. */
enum BoardTrick { TRICK_L1, TRICK_R1, TRICK_L2, TRICK_R2 };

/* The frames that a trick animation repeats while the button is held. */
typedef struct {
    s32 first;
    s32 last;
} TrickLoop;
extern TrickLoop l05_hoverboard_trick_animation_frame_bounds[];

extern int select_hero_hoverboard_animation_variant(void);

/* The hero in the air on the hoverboard: L1, R1, L2 and R2 each hold their own trick. A trick counts once its
   animation gets near the loop, and gives points for each frame after that. Without one it goes back to the pose for
   the air, which matters: a landing early in a trick is a crash (update_hero_hoverboard_crash). */
void update_hero_hoverboard_trick_animations(void) {
    Hero *hero = &g_hero;
    int held;
    hero->board_jump_land_frames =
        truncate_float_to_s32(predict_hero_trajectory_intercept_time(60.0f, hero->board_gravity, -1.0f));
    if (hero->trick_input != 0 && ((held = *(int *)VIA_BASE(pad_held)) & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1)) != 0) {
        hero->air_pose_index = TRICK_L1;
        if (held & PAD_R1)
            hero->air_pose_index = TRICK_R1;
        else if (held & PAD_L2)
            hero->air_pose_index = TRICK_L2;
        else if (held & PAD_R2)
            hero->air_pose_index = TRICK_R2;
        {
            Hero *h = &g_hero;
            int trick_anim = h->air_pose_index + HERO_ANIM_BOARD_TRICK_1;
            if (h->moby->next_seq != trick_anim) {
                set_hero_animation(trick_anim, 2, (float)scale_ticks(5));
                hero_queue_sequence(l05_hoverboard_trick_animation_frame_bounds[h->air_pose_index].first,
                                    l05_hoverboard_trick_animation_frame_bounds[h->air_pose_index].last);
            } else if ((float)h->anim_loop_frame - 2.0f < h->anim_frame) {
                h->tricks_landed[h->air_pose_index] = 1;
                h->trick_frames += 1;
            }
        }
    }
    /* No button held any more while the trick is in its loop: back to the pose for the air, or when they land soon
       to one that is done just then. */
    {
        Hero *k = &g_hero;
        if ((k->air_frames.s == 0 || (*(int *)VIA_BASE(pad_held) & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1)) == 0) &&
            (unsigned int)(k->moby->next_seq - HERO_ANIM_BOARD_TRICK_1) < 4 && k->anim_changing == 0 &&
            k->anim_loop_frame < k->moby->next_frame && k->moby->next_frame < k->queued_anim_frame) {
            int frames_left = k->board_jump_land_frames;
            if (frames_left > scale_ticks(30)) {
                int air_anim = select_hero_hoverboard_animation_variant();
                set_hero_animation(air_anim, 9, (float)scale_ticks(17));
            } else {
                frames_left = k->board_jump_land_frames;
                if (frames_left < scale_ticks(10))
                    frames_left = scale_ticks(10);
                set_hero_animation(select_hero_hoverboard_animation_variant(), 13, (float)frames_left);
            }
        }
    }
    /* Off a ramp without a jump. */
    {
        Hero *h = &g_hero;
        if (h->hoverboard_airborne != 0) {
            int anim = h->moby->next_seq;
            if (anim == HERO_ANIM_BOARD_RIDE || anim == HERO_ANIM_BOARD_RIDE_ARMED || anim == HERO_ANIM_BOARD_BOOST ||
                anim == HERO_ANIM_BOARD_BOOST_ARMED) {
                int air_anim = select_hero_hoverboard_animation_variant();
                set_hero_animation(air_anim, 11, (float)scale_ticks(10));
            }
        }
    }
    {
        Hero *h = &g_hero;
        if ((h->anim_flags & MOBY_ANIM_LOOPED) && h->frames_off_ground.s != 0) {
            int air_anim = select_hero_hoverboard_animation_variant();
            set_hero_animation(air_anim, 9, (float)scale_ticks(7));
        }
    }
}

extern void l05_hero_switch_item(int);

#define HERO ((struct Hero *)VIA_BASE(g_hero))

/* The most rockets a racer can have. */
#define MAX_RACE_ROCKETS 3

/* What the hero picks up on the track: boosts from the rings and the boost pads, and rockets. Each works again for the
   hero after its Moby.command ran down: 60 ticks for a boost. (BUG: the 300 ticks of a rocket do not fit in the
   byte at 60 Hz: 44 frames are left. At 50 Hz they are 250 frames, which fit.) */
void process_hero_race_object_interactions(void) {
    HoverboardVars *board;
    Moby *ring;
    Moby *pad;
    Moby *rocket;
    float delta[4];
    float matrix[16];
    int *ammo;
    int count, red, green, blue;
    float period, wave, ratio;

    if (HERO->hoverboard_moby == 0)
        return;
    board = (HoverboardVars *)HERO->hoverboard_moby->pvars;
    /* The rings: flying through one boosts. */
    if (board->ring_group != -1) {
        get_first_moby_in_group((void **)&ring, board->ring_group, 0, 0);
        if (ring != 0) {
            do {
                if (ring->oclass == MOBY_CLASS_HOVERBOARD_RING && fast_dec_byte_timer(&ring->command) != 0) {
                    FastVecSub(delta, &ring->pos, (char *)VIA_BASE(g_hero_body_center));
                    set_identity_matrix(matrix);
                    matrix_from_basis_rows(matrix, &ring->rot_row0);
                    transform_vector(delta, delta, matrix); /* from the ring's own axes: 0 goes through it */
                    if (absolute_float(delta[0]) < 0.5f && absolute_float(delta[1]) < 2.9f &&
                        absolute_float(delta[2]) < 2.9f) {
                        HERO->boost_pad_timer += ((HoverboardBoostVars *)ring->pvars)->frames;
                        ring->command = scale_ticks(60);
                        if (HERO->hoverboard_moby != 0)
                            Moby_PlaySound(1, 0, (int)HERO->hoverboard_moby);
                    }
                }
                get_next_moby_in_group((void **)&ring, ring, 0, 0);
            } while (ring != 0);
        }
    }
    /* The boost pads glow in a wave from green to yellow. */
    count = scale_ticks(50);
    period = IntToFloat(count);
    ratio = (float)(*(int *)&rilgar_frame_count % count) / period;
    ratio += ratio;
    wave = FastSin(ratio * DEG(180) + -DEG(180));
    red = truncate_float_to_s32(wave * 48.0f) + 104;
    green = truncate_float_to_s32(wave * 64.0f) + 208;
    blue = truncate_float_to_s32(wave * 24.0f) + 60;
    if (green > 255)
        green = 255;
    if (board->boost_pad_group != -1) {
        if (HERO->hoverboard_airborne == 0) {
            get_first_moby_in_group((void **)&pad, board->boost_pad_group, 0, 0);
            if (pad != 0) {
                unsigned int color = (blue << 16) | (0x80000000U | (green << 8)) | red;
                do {
                    if (pad->oclass == MOBY_CLASS_HOVERBOARD_BOOST_PAD) {
                        pad->flags |= MOBY_GLOWS;
                        *(unsigned int *)&pad->glow_color = color;
                        if (fast_dec_byte_timer(&pad->command) != 0) {
                            FastVecSub(delta, &pad->pos, (char *)VIA_BASE(hero_pos));
                            set_identity_matrix(matrix);
                            matrix_from_basis_rows(matrix, &pad->rot_row0);
                            transform_vector(delta, delta, matrix);
                            if (absolute_float(delta[0]) < 2.8f && absolute_float(delta[1]) < 1.25f &&
                                absolute_float(delta[2]) < 1.5f) {
                                HERO->boost_pad_timer += ((HoverboardBoostVars *)pad->pvars)->frames;
                                pad->command = scale_ticks(60);
                                if (HERO->hoverboard_moby != 0)
                                    Moby_PlaySound(1, 0, (int)HERO->hoverboard_moby);
                            }
                        }
                    }
                    get_next_moby_in_group((void **)&pad, pad, 0, 0);
                } while (pad != 0);
            }
        }
    }
    /* The rockets: one more shot, 3 at most, and the launcher in hand. */
    if (board->rocket_group != -1) {
        get_first_moby_in_group((void **)&rocket, board->rocket_group, 0, 0);
        if (rocket != 0) {
            ammo = (int *)VIA_BASE(weapon_ammo_counts);
            do {
                if (rocket->oclass == MOBY_CLASS_HOVERBOARD_ROCKET_PICKUP &&
                    fast_dec_byte_timer(&rocket->command) != 0 &&
                    fast_vec_dist((char *)VIA_BASE(g_hero_body_center), &rocket->pos) < 1.5f) {
                    Hero *hero = HERO;
                    rocket->command = scale_ticks(300); /* BUG: more than the byte can hold at 60 Hz */
                    if (hero->items[0].item_id != ITEM_DEVASTATOR_36) {
                        hero->pending_item[0] = ITEM_DEVASTATOR_36;
                        hero->item_use_locked = 0;
                        l05_hero_switch_item(0);
                        hero->item_use_locked = 1;
                    }
                    hero->race_ammo++;
                    if (hero->race_ammo > MAX_RACE_ROCKETS)
                        hero->race_ammo = MAX_RACE_ROCKETS;
                    hero->pending_item[0] = ITEM_DEVASTATOR_36;
                    ammo[ITEM_DEVASTATOR_36]++;
                }
                get_next_moby_in_group((void **)&rocket, rocket, 0, 0);
            } while (rocket != 0);
        }
    }
}

/* The factor for how many of the four tricks were in the jump. */
typedef struct {
    float value[5];
} ScoreWeights;
extern ScoreWeights l05_hoverboard_score_multipliers_by_trick_count;
/* The points of this jump on the hoverboard: how long the tricks were held (100 a second) plus 25 for each kind of
   trick, times a factor for how many kinds, plus the turns around the axis that turned most. Only once the hero has
   the Zoomerator, the prize of the first race. */
void update_hero_hoverboard_trick_score(void) {
    int i;
    if (VIA_BASE(gSpecialItems)[SPECIAL_ITEM_ZOOMERATOR] == 0)
        return;
    if (HERO->race_score != 0) {
        MoveUsage *stats = (MoveUsage *)VIA_BASE(usage_stats);
        COUNT_USE(stats[USAGE_BOARD_TRICK])
    }
    /* A turn counts 10 degrees after the half. */
    for (i = 0; i < 3; i++) {
        float *turned = &HERO->trick_rot[i];
        if (absolute_float(*turned) > DEG(190)) {
            float angle = *turned;
            if (angle > 0.0f) {
                *turned = angle - DEG(360);
                HERO->trick_turns[i]++;
            } else {
                *turned = angle + DEG(360);
                HERO->trick_turns[i]++;
            }
        }
    }
    HERO->trick_most_turns = 0;
    for (i = 0; i < 3; i++) {
        if (HERO->trick_most_turns < HERO->trick_turns[i])
            HERO->trick_most_turns = HERO->trick_turns[i];
    }
    /* 100 points for the first turn, and 50 more for each one after it. */
    {
        int points = 100;
        HERO->trick_turn_points = 0;
        for (i = 0; i < HERO->trick_most_turns; i++) {
            HERO->trick_turn_points += points;
            points += 50;
        }
    }
    HERO->trick_count = 0;
    for (i = 0; i < 4; i++) {
        if (HERO->tricks_landed[i] != 0)
            HERO->trick_count++;
    }
    {
        ScoreWeights weights = l05_hoverboard_score_multipliers_by_trick_count;
        HERO->trick_multiplier = weights.value[HERO->trick_count];
        HERO->trick_points =
            truncate_float_to_s32((float)((HERO->trick_frames * 100) / (int)(scale_frames(1.0f) * 60.0f)));
        HERO->trick_points += HERO->trick_count * 25;
        HERO->trick_points = truncate_float_to_s32((float)HERO->trick_points * HERO->trick_multiplier);
        HERO->trick_score = HERO->trick_turn_points + HERO->trick_points;
    }
}
extern LevelPath *rilgar_paths[];

/* Where the hero comes back after a crash: the nearest point of the respawn path that they have passed already, set
   down on the ground and facing the next point. It looks at every second point. On Kalebo III the point must also be
   about as high as the track where the hero was (within 4), as the track crosses over itself. Without a hoverboard:
   where they are. */
void compute_hero_hoverboard_respawn_transform(float *pos, float *rot) {
    Hero *g = &g_hero;
    Moby *board = g->hoverboard_moby;
    LevelPath *path;
    float distance;
    int i, best;
    float above[4] __attribute__((aligned(16)));

    if (board == 0) {
        qcopy(pos, &g->motion.pos);
        qcopy(rot, &g->motion.rot);
        return;
    }
    path = rilgar_paths[((HoverboardVars *)board->pvars)->respawn_path];
    distance = 9999999.0f;
    best = 0;
    for (i = 0; i < path->count; i += 2) {
        Hero *h = &g_hero;
        /* KEPT: the header of the path is as long as a point, and retail adds the index first, so this is the path
           moved by i points. */
        LevelPath *p = (LevelPath *)((char *)path + i * sizeof(path->points[0]));
        float same_height = 4.0f;
        float from_hero = fast_atan2(p->points[0].x - h->motion.pos.f[0], p->points[0].y - h->motion.pos.f[1]);
        int count_2 = path->count + 2;
        int next = (i + count_2) % path->count;
        LevelPath *following = (LevelPath *)((char *)path + next * sizeof(path->points[0]));
        if (FastDiffRots(from_hero, fast_atan2(following->points[0].x - p->points[0].x,
                                               following->points[0].y - p->points[0].y)) > DEG(90)) {
            float to_point;
            if (g_current_level_index_r == LEVEL_KALEBO3 && h->race_path != 0) {
                LevelPath *race = h->race_path;
                LevelPath *here = (LevelPath *)((char *)race + h->wrong_way_path_point * sizeof(race->points[0]));
                LevelPath *node = (LevelPath *)((char *)race + h->race_path_node * sizeof(race->points[0]));
                float hero_z = here->points[0].z;
                float node_z = node->points[0].z;
                if (hero_z < node_z) {
                    if (absolute_float(node_z - p->points[0].z) > same_height)
                        goto next_point;
                } else {
                    if (absolute_float(hero_z - p->points[0].z) > same_height)
                        goto next_point;
                }
            }
            to_point = vec_distance_xy(hero_pos, (char *)path + i * sizeof(path->points[0]) + 16);
            if (to_point < distance) {
                distance = to_point;
                best = i;
            }
        }
    next_point:;
    }
    qcopy(pos, (char *)path + best * sizeof(path->points[0]) + 16);
    qcopy(above, pos);
    above[2] += 2.0f;
    pos[2] = probe_ground_height(above, 0, 0.5f);
    clear_vector(rot);
    {
        LevelPath *a = (LevelPath *)((char *)path + best * sizeof(path->points[0]));
        LevelPath *b = (LevelPath *)((char *)path + (best + 1) * sizeof(path->points[0]));
        rot[2] = fast_atan2(b->points[0].x - a->points[0].x, b->points[0].y - a->points[0].y);
    }
}
extern unsigned char gSpecialItems[] NOT_SDA;
extern unsigned char gSkillPoints_r[] __asm__("D_0013D510") NOT_SDA;
extern unsigned char gHaveHologuise_r __asm__("D_0013D5E7") NOT_SDA;
extern LevelPath *rilgar_paths_r2[] __asm__("D_L05_001B0CB0");
extern Moby *rilgar_mobys_r2 __asm__("D_L05_00160098") MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern int rilgar_hoverboard_races_finished MACRO_ADDR;
extern int kalebo3_hoverboard_races_finished MACRO_ADDR;
extern int pal_mode MACRO_ADDR;
extern int race_best_times[2] MACRO_ADDR;
extern int gBolts MACRO_ADDR;
extern int race_best_records[2] MACRO_ADDR;
extern int rilgar_screen_fade_active SDATA(rilgar_screen_fade_active);
extern int rilgar_screen_fade_phase SDATA(rilgar_screen_fade_phase);
extern float rilgar_screen_fade_step SDATA(rilgar_screen_fade_step);
extern int hoverboard_race_finished SDATA(hoverboard_race_finished);

#define RACE_BOLTS 1000 /* for a new best time, and for a new best score */

/* Places in gSkillPoints, by what they are for here. */
enum HoverboardSkillPoint { SKILL_POINT_ALL_TRICKS = 7, SKILL_POINT_FAST_RACE = 9 };

/* race_best_times and race_best_records */
enum RaceTrack { RACE_RILGAR = 0, RACE_KALEBO3 = 1 };

/* The hoverboard race, each frame: moves the hero and the other racers on along the path and counts their laps, gives
   everyone their place, and ends the race after three laps. A hero who goes the wrong way for 180 frames, or fell off
   the track on Kalebo III, is put back on it. */
void update_hero_hoverboard_race_progress(void) {
    float place[4] __attribute__((aligned(16)));
    float place_2[4] __attribute__((aligned(16)));
    HoverboardVars *board;
    LevelPath *path;
    int fell_off;
    int j;
    int k;
    int m;
    float segment_yaw;
    float track_yaw;

    g_hero.race_time_frames++;
    if (((Moby *)g_hero.hoverboard_moby) == 0) {
        return;
    }
    board = (HoverboardVars *)((Moby *)g_hero.hoverboard_moby)->pvars;
    if (board->race_path == -1) {
        return;
    }
    path = rilgar_paths_r2[board->race_path];
    g_hero.race_path = path;
    /* Kalebo III: two places where the track comes close to itself. The hero may skip the points before them. */
    if (g_current_level_index_r == LEVEL_KALEBO3) {
        *(VecQuad *)place = 0;
        place[0] = 163.0f;
        place[1] = 119.0f;
        place[2] = 80.0f;
        if (fast_vec_dist(g_hero.motion.pos.f, place) < 11.0f) {
            if (g_hero.race_path_node < 3 || g_hero.race_path_node > 70) {
                if (g_hero.race_path_node >= 3) {
                    g_hero.race_lap++;
                }
                g_hero.race_path_node = 13;
            }
        }
        *(VecQuad *)place_2 = 0;
        place_2[0] = 223.0f;
        place_2[1] = 281.0f;
        place_2[2] = 93.0f;
        if (fast_vec_dist(g_hero.motion.pos.f, place_2) < 7.0f) {
            if (g_hero.race_path_node < 59) {
                g_hero.race_path_node = 59;
            }
        }
    }
    {
        int i;
        int n1;
        int next;

        i = g_hero.race_path_node;
        n1 = path->count + 1;
        next = (i + n1) % path->count;
        segment_yaw = fast_atan2(path->points[next].x - path->points[i].x, path->points[next].y - path->points[i].y);
        if (FastDiffRots(segment_yaw, fast_atan2(g_hero.motion.pos.f[0] - path->points[i].x,
                                                 g_hero.motion.pos.f[1] - path->points[i].y)) < DEG(90)) {
            g_hero.race_path_node = next;
            if (next == 0) {
                g_hero.race_lap++;
            }
        }
    }
    /* Fallen off the track: the same as the wrong way, with 110 of the 180 frames left. */
    fell_off = 0;
    if (g_current_level_index_r == LEVEL_KALEBO3) {
        if (g_hero.motion.pos.f[2] < path->points[g_hero.race_path_node].z - 2.0f) {
            fell_off = 1;
            if (g_hero.off_course_frames < scale_ticks(70)) {
                g_hero.off_course_frames = scale_ticks(70);
            }
        }
    }
    {
        int i;
        int n1;
        int next;

        i = g_hero.wrong_way_path_point;
        n1 = path->count + 1;
        next = (i + n1) % path->count;
        track_yaw = fast_atan2(path->points[next].x - path->points[i].x, path->points[next].y - path->points[i].y);
    }
    if (fell_off != 0 || (FastDiffRots(g_hero.motion.rot.f[2], track_yaw) > DEG(90) && g_hero.trick_input == 0)) {
        g_hero.off_course_frames++;
        if (g_hero.off_course_frames > scale_ticks(180)) {
            if (rilgar_screen_fade_active == 0) {
                rilgar_screen_fade_active = 1;
                rilgar_screen_fade_phase = 0;
                rilgar_screen_fade_step = frame_scale * 0.08f;
            }
            g_hero.off_course_reset_pending = 1;
            /* 1: the screen is dark now (SCREEN_FULL of update_screen_fade). */
            if (rilgar_screen_fade_phase == 1) {
                g_hero.off_course_reset_pending = 0;
                compute_hero_hoverboard_respawn_transform(place, place_2);
                g_hero.off_course_frames = 0;
                g_hero.board_air_yaw = place_2[2];
                place_hero(place, place_2, HERO_STATE_HOVERBOARD, 1);
                if (g_hero.race_path != 0) {
                    int r = select_point_index_by_distance(g_hero.motion.pos.f, g_hero.race_path, 0.0f);

                    if (r < g_hero.race_path_node) {
                        g_hero.race_path_node = r;
                    }
                }
            }
        }
    } else if (g_hero.off_course_reset_pending == 0) {
        g_hero.off_course_frames = 0;
    }
    for (j = 0; j < board->racer_count; j++) {
        int i;
        int n1;
        int next;

        i = g_hero.racer_path_point[j];
        n1 = path->count + 1;
        next = (i + n1) % path->count;
        segment_yaw = fast_atan2(path->points[next].x - path->points[i].x, path->points[next].y - path->points[i].y);
        qcopy(place, &rilgar_mobys_r2[board->racers[j]].pos);
        if (FastDiffRots(segment_yaw, fast_atan2(place[0] - path->points[i].x, place[1] - path->points[i].y)) <
            DEG(90)) {
            g_hero.racer_path_point[j] = next;
            if (next == 0) {
                g_hero.racer_laps[j]++;
            }
        }
    }
    /* The places: one worse for each racer who is further. */
    g_hero.race_position = 1;
    for (j = 0; j < board->racer_count; j++) {
        if (g_hero.race_lap < g_hero.racer_laps[j] ||
            (g_hero.racer_laps[j] == g_hero.race_lap && g_hero.racer_path_point[j] >= g_hero.race_path_node)) {
            g_hero.race_position++;
        }
    }
    for (k = 0; k < board->racer_count; k++) {
        g_hero.race_rank[k] = 1;
        if (g_hero.race_lap > g_hero.racer_laps[k] ||
            (g_hero.racer_laps[k] == g_hero.race_lap && g_hero.race_path_node > g_hero.racer_path_point[k])) {
            g_hero.race_rank[k] = 2;
        }
        for (m = 0; m < board->racer_count; m++) {
            if (g_hero.racer_laps[k] < g_hero.racer_laps[m] ||
                (g_hero.racer_laps[k] == g_hero.racer_laps[m] &&
                 g_hero.racer_path_point[k] < g_hero.racer_path_point[m])) {
                g_hero.race_rank[k]++;
            }
        }
    }
    /* The end of the race: the best time and score give 1000 bolts each, and the prize giver comes. */
    if (g_hero.race_lap < RACE_LAPS) {
        return;
    }
    if (gSpecialItems[SPECIAL_ITEM_ZOOMERATOR] != 0) {
        hoverboard_race_finished = 1;
    }
    if (g_current_level_index_r == LEVEL_RILGAR) {
        rilgar_hoverboard_races_finished++;
    } else if (g_current_level_index_r == LEVEL_KALEBO3) {
        kalebo3_hoverboard_races_finished++;
    }
    if (g_current_level_index_r == LEVEL_RILGAR) {
        int t;

        if (pal_mode != 0) {
            t = scale_ticks(96 * 60);
        } else {
            t = scale_ticks(95 * 60);
        }
        if (t >= g_hero.race_time_frames) {
            if (gSkillPoints_r[SKILL_POINT_FAST_RACE] == 0) {
                gSkillPoints_r[SKILL_POINT_FAST_RACE] = 1;
                Moby_PlayCommonSound(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
        if (board->prize_giver == -1) {
            return;
        }
        if (gSpecialItems[SPECIAL_ITEM_ZOOMERATOR] == 0 && g_hero.race_position == 1) {
            rilgar_mobys_r2[board->prize_giver].command = RACE_WON;
        } else {
            g_hero.race_prize_giver = &rilgar_mobys_r2[board->prize_giver];
            mode_freeze_init(FREEZE_RACE, 0, 0);
        }
        if (race_best_times[RACE_RILGAR] == 0) {
            race_best_times[RACE_RILGAR] = g_hero.race_time_frames;
            gBolts += RACE_BOLTS;
        } else if (g_hero.race_time_frames < race_best_times[RACE_RILGAR]) {
            race_best_times[RACE_RILGAR] = g_hero.race_time_frames;
            gBolts += RACE_BOLTS;
        }
        if (race_best_records[RACE_RILGAR] < g_hero.race_score) {
            race_best_records[RACE_RILGAR] = g_hero.race_score;
            gBolts += RACE_BOLTS;
        }
        rilgar_mobys_r2[board->prize_giver].update_dist = 255;
        if (g_hero.trick_hud_handle != -1) {
            set_hud_element_flags(g_hero.trick_hud_handle, 0);
            g_hero.trick_hud_handle = -1;
        }
        decrement_resource_counter();
    } else if (g_current_level_index_r == LEVEL_KALEBO3) {
        if (board->prize_giver == -1) {
            return;
        }
        if (gHaveHologuise_r == 0 && g_hero.race_position == 1) {
            rilgar_mobys_r2[board->prize_giver].command = RACE_WON;
        } else {
            g_hero.race_prize_giver = &rilgar_mobys_r2[board->prize_giver];
            mode_freeze_init(FREEZE_RACE, 0, 0);
        }
        if (race_best_times[RACE_KALEBO3] == 0) {
            race_best_times[RACE_KALEBO3] = g_hero.race_time_frames;
            gBolts += RACE_BOLTS;
        } else if (g_hero.race_time_frames < race_best_times[RACE_KALEBO3]) {
            race_best_times[RACE_KALEBO3] = g_hero.race_time_frames;
            gBolts += RACE_BOLTS;
        }
        if (race_best_records[RACE_KALEBO3] < g_hero.race_score) {
            race_best_records[RACE_KALEBO3] = g_hero.race_score;
            gBolts += RACE_BOLTS;
        }
        rilgar_mobys_r2[board->prize_giver].update_dist = 255;
        if (g_hero.trick_hud_handle != -1) {
            set_hud_element_flags(g_hero.trick_hud_handle, 0);
            g_hero.trick_hud_handle = -1;
        }
        decrement_resource_counter();
    }
}
extern unsigned char g_hero_race_ammo NOT_SDA;
/* The animation of the hero in the air on the hoverboard: another one with a rocket in hand. */
int select_hero_hoverboard_animation_variant(void) {
    unsigned char rockets = g_hero_race_ammo;
    int anim = HERO_ANIM_BOARD_AIR_ARMED;
    if (rockets == 0)
        anim = HERO_ANIM_BOARD_AIR;
    return anim;
}
/* The animation of the hero on the hoverboard on the ground: riding or boosting, each with and without a rocket in
   hand.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/ui/help/00237488.c, FUN_L05_002551d0. */
int select_board_ground_anim(void) {
    struct Hero *hero = &g_hero;
    int rockets = hero->race_ammo;
    if (hero->board_boost_active == 0) {
        int anim = HERO_ANIM_BOARD_RIDE_ARMED;
        if (rockets == 0)
            anim = HERO_ANIM_BOARD_RIDE;
        return anim;
    }
    {
        return rockets == 0 ? HERO_ANIM_BOARD_BOOST : HERO_ANIM_BOARD_BOOST_ARMED;
    }
}
/* The boost animation on the hoverboard, with or without a rocket in hand. */
int select_board_boost_anim(int armed) {
    int anim = HERO_ANIM_BOARD_BOOST_ARMED;
    if (armed == 0)
        anim = HERO_ANIM_BOARD_BOOST;
    return anim;
}
extern int hoverboard_trick_min_frames[4] SDATA(hoverboard_trick_min_frames);
extern float g_frame_time MACRO_ADDR;

/* The hoverboard crashes or lands: 1 when the hero got a new state. They crash when they hit a steep wall head-on, hit
   something that took most of their speed, fall off the track, come lower than 61.4 on Rilgar (the water) or 76 on
   Kalebo III, or land with the board tilted or turned too far, or early in a trick. A landing with all four tricks and
   4 turns on Rilgar is a skill point. */
int update_hero_hoverboard_crash(void) {
    Hero *g;
    CollisionHit *wall;
    LevelPath *path;
    Moby *m;
    float *point;
    LevelPath *points;
    float start[4];
    float end[4];
    float ahead[4];
    float before_z;
    float nearest_z;
    float path_distance;
    float f20;
    int nearest;
    int before;
    int on_ground;
    Moby *level_or_moby;
    unsigned char anim;

    g = &g_hero;
    /* A wall right in front, steeper than 70 degrees, and the hero goes faster than 12 a second. */
    if (!(g_frame_time * 12.0f < g->motion.flat_speed))
        goto no_wall;
    f20 = 0.0f;
    transform_hero_local_offset_to_world(start, f20, f20, 0.75f);
    point = end;
    qcopy(point, start);
    qcopy(ahead, g->motion.velocity.f);
    vec_scale_to_length(ahead, ahead, 0.55f);
    FastVecAdd(ahead, ahead, g->motion.velocity.f);
    ahead[2] = f20;
    FastVecAdd(point, start, ahead);
    if (!coll_line(start, point, COLL_NO_SHAPES, 0, 0))
        goto no_wall;
    wall = &rilgar_coll_hit;
    if (wall->moby != 0)
        goto no_wall;
    if (wall->surface == 0)
        goto no_wall;
    if (!(DEG(70) < fast_atan2(wall->normal.f[2], vector_length_xy(wall->normal.f))))
        goto no_wall;
    g->wall_hit_yaw = FastAddRots(fast_atan2(wall->normal.f[0], wall->normal.f[1]), DEG(180));
    if (!(FastDiffRots(fast_atan2(g->motion.velocity.f[0], g->motion.velocity.f[1]), g->wall_hit_yaw) < DEG(45)))
        goto no_wall;
    if (g->ground_distance < 1.0f) {
        l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_WALL_HIT, 1);
        return 1;
    }
    l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
    return 1;

    /* Hit something with the board, or fell too low. */
no_wall:
    if (g_hero.wall_hit != 0) {
        f20 = vector_length_xy(g_hero.motion.displacement.f);
        if (f20 < vector_length_xy(g_hero.motion.velocity.f) * 0.25f) {
            l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
            return 1;
        }
    }
    level_or_moby = g_current_level_index_r;
    if (level_or_moby == LEVEL_RILGAR) {
        if (g_hero.motion.pos.f[2] < 61.4f) {
            g_hero.board_floor_z = 61.4f;
            l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_SPLASH, 1);
            return 1;
        }
    }
    if (level_or_moby == LEVEL_KALEBO3) {
        if (g_hero.motion.pos.f[2] < 76.0f) {
            g_hero.board_floor_z = 76.0f;
            l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_SPLASH, 1);
            return 1;
        }
        if (g_hero.on_slip_ground != 0) {
            if (g_hero.ground_distance < 0.1f) {
                l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
                return 1;
            }
        }
    }
    if (g_hero.frames_off_ground.s != 0)
        goto landing;
    path = g_hero.race_path;
    if (path == 0)
        goto on_track;
    point = g_hero.motion.pos.f;
    nearest = select_point_index_by_distance(point, path, 0.0f);
    before = offset_path_index(g_hero.race_path, nearest, -1, 1);
    g_hero.wrong_way_path_point = nearest;
    if (g_current_level_index_r != LEVEL_RILGAR)
        goto on_track;
    /* KEPT: points of 16 bytes behind a header of 16, by shifts (sizeof gives other registers). */
    points = g_hero.race_path;
    nearest_z = ((LevelPath *)((char *)points + (nearest << 4)))->points[0].z;
    before_z = ((LevelPath *)((char *)points + (before << 4)))->points[0].z;
    if (nearest_z < before_z)
        f20 = nearest_z;
    else
        f20 = before_z;
    path_distance = vec_distance_xy(point, &points->points[nearest]);
    if (0.5f < f20 - g_hero.motion.pos.f[2]) {
        if (4.0f < path_distance) {
            l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
            return 1;
        }
    }

    /* Back on the ground after a ramp, without a jump: the pose for the air goes on to its landing, frame 14. */
on_track:
    if (g_hero.frames_off_ground.s != 0)
        goto landing;
    if (g_hero.hoverboard_airborne == 0)
        goto landing;
    if (g_hero.board_jump_frames != 0)
        goto landing;
    m = g_hero.moby;
    if (m->next_seq != HERO_ANIM_BOARD_AIR && m->next_seq != HERO_ANIM_BOARD_AIR_ARMED)
        goto landing;
    if (m->next_frame < 13) {
        int anim = select_hero_hoverboard_animation_variant();
        int blend = scale_ticks(7);
        set_hero_animation(anim, 14, (float)blend);
    }

    /* The landing. */
landing:
    on_ground = (g_hero.frames_off_ground.s == 0);
    if (g_hero.wall_hit != 0) {
        if (absolute_float(g_hero.wall_contact_point.f[2] - g_hero.ground_z.f) < 0.05f)
            on_ground = 1;
    }
    if (on_ground == 0)
        return 0;
    if (g_hero.board_jump_frames == 0)
        return 0;
    if (!(g_hero.motion.velocity.f[2] < 0.0f))
        return 0;
    f20 = DEG(60);
    if (f20 < absolute_float(g_hero.motion.rot.f[1])) {
        l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
        return 1;
    }
    if (f20 < absolute_float(g_hero.motion.rot.f[0])) {
        l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
        return 1;
    }
    if (DEG(80) < FastDiffRots(g_hero.motion.rot.f[2], g_hero.board_air_yaw)) {
        l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
        return 1;
    }
    if (g_hero.moby->next_seq >= HERO_ANIM_BOARD_TRICK_1 && g_hero.moby->next_seq <= HERO_ANIM_BOARD_TRICK_4) {
        if (g_hero.anim_frame < (float)hoverboard_trick_min_frames[g_hero.air_pose_index]) {
            l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
            return 1;
        }
    }

    if (gSpecialItems[SPECIAL_ITEM_ZOOMERATOR] != 0) {
        if (g_current_level_index_r == LEVEL_RILGAR && g_hero.trick_count == 4 && g_hero.trick_most_turns >= 4) {
            unsigned char *skill_points = (unsigned char *)gSkillPoints;
            if (skill_points[SKILL_POINT_ALL_TRICKS] == 0) {
                skill_points[SKILL_POINT_ALL_TRICKS] = 1;
                Moby_PlayCommonSound(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
        g_hero.trick_score = 0;
    }

    if (g_hero.state.current == HERO_STATE_HOVERBOARD_JUMP) {
        l05_HeroEnterMoveState(HERO_STATE_HOVERBOARD, 0);
        level_or_moby = (int)g_hero.moby;
        if (level_or_moby->next_seq != HERO_ANIM_BOARD_AIR && level_or_moby->next_seq != HERO_ANIM_BOARD_AIR_ARMED) {
            int anim = select_hero_hoverboard_animation_variant();
            int blend = scale_ticks(7);
            set_hero_animation(anim, 14, (float)blend);
        }
        return 1;
    }
    anim = g_hero.moby->next_seq;
    if (anim != HERO_ANIM_BOARD_AIR && anim != HERO_ANIM_BOARD_AIR_ARMED) {
        int wanted = select_hero_hoverboard_animation_variant();
        int blend = scale_ticks(7);
        set_hero_animation(wanted, 14, (float)blend);
    }
    return 0;
}
extern short hero_hoverboard_animation_link_table[];

/* Sets the moby whose animation follows the hero's: the hoverboard, while they ride it. */
void hero_update_linked_target(void) {
    struct Hero *g = &g_hero;
    Moby *board = g->hoverboard_moby;

    g->linked_moby = 0;
    g->linked_anims = 0;
    if (board != 0) {
        if ((unsigned)(g->state.control_mode - HERO_MODE_OLD_HOVERBOARD) < 2) {
            g->linked_moby = board;
            g->linked_anims = hero_hoverboard_animation_link_table;
        }
    }
}
