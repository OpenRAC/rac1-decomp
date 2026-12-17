/* The hero's items in use: changing the item of a slot, what the fire button does for each item, the probes for walls
   and edges around the hero, and the hoverboard races of Rilgar and Kalebo III (tricks, boosts, laps, crashes). Starts
   at 0x00237B00. */
#include "common.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "structs/pad.h"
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
#include "pvars/hoverboard.h"
#include "enums/level.h"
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
#include "game/ui/hud.h"
#include "game/gameplay/freeze.h"

extern char hero_pos[];
extern char gSkillPoints[];
extern Hero g_hero;
extern char last_weapon_id[];
extern char usage_stats[];

extern unsigned char hero_globals_base[] NOT_SDA;

/* The stick for the hoverboard, smoothed: p[2] follows the stick to the left and p[1] the stick up, each by at most
   step a frame. out gets the two, from -1 to 1. */
void smooth_and_clamp_value_pair(float *out, float *p, float step) {
    struct Hero *g = &g_hero;
    float v[2];
    v[0] = -g->stick_x;
    v[1] = g->stick_y;
    ApproachValue(p + 2, v[0], step);
    if (p[2] > 1.0f)
        p[2] = 1.0f;
    if (p[2] < -1.0f)
        p[2] = -1.0f;
    out[0] = p[2];
    ApproachValue(p + 1, v[1], step);
    if (p[1] > 1.0f)
        p[1] = 1.0f;
    if (p[1] < -1.0f)
        p[1] = -1.0f;
    out[1] = p[1];
}
/* 1 when animation id needs a tilt of the hero, with the angle in *out (0 for most of them). On the hoverboard with a
   rocket in hand the trick poses count too. Nothing calls it (assumed). */
int hero_anim_tilt_lookup(int id, float *out) {
    struct Hero *g;
    *out = 0.0f;
    g = &g_hero;
    if (g->state.control_mode == HERO_MODE_HOVERBOARD && g->race_ammo != 0 &&
        (unsigned int)(g->moby->prev_seq - HERO_ANIM_BOARD_TRICK_1) < 4)
        return 1;
    switch (id) {
        case 55:
            *out = -0.9599310755729675f;
            return 1;
        case 28:
        case 29:
        case 31: {
            struct Hero *h = &g_hero;
            if (h->anim_frame > 25.0f)
                *out = -1.3089969158172607f;
            return 1;
        }
        case 49:
        case 50:
        case 74:
        case 75:
        case 80:
        case 96:
        case 109:
        case 110:
            return 1;
    }
    return 0;
}
INCLUDE_ASM("asm/overlays", func_L05_0023BA64);
INCLUDE_ASM("asm/overlays", func_L05_0023BAA0);
extern char pad_globals_base[];
extern unsigned char item_available[];
extern int g_game_language[] MACRO_ADDR;
extern int hero_slot0_item_8_selected MACRO_ADDR;

extern ItemDef rilgar_item_defs[];
extern int hero_slot3_mode_3_selected MACRO_ADDR;

/* Slot i of the hero. KEPT: items[i] adds in another order. */
#define ITEM_SLOT(hero, i) (((Hero *)((char *)(hero) + (i) * sizeof(HeroItemSlot)))->items[0])

/* Changes the item of slot i when something asks for it: hero_switch_item for the hoverboard levels. In a race the
   rocket launcher stays in hand while there are rockets, and outside of one the hero puts it away. The order: the
   Wrench (Square, or forced), the last weapon (Circle), what the place needs (Magneboots on magnet ground,
   Grindboots on a rail, the O2 Mask and Hydro-Pack in water), the old item back after that, the Hologuise, and then
   pending_item, which the menus set. In saved_item and pending_item ITEM_TAKE_OFF stands for an empty slot. The old
   moby is put away first; hero_update_items does the rest. */
void apply_hero_item_slot_selection(int i) {
    int changed;
    int flag6;
    int flag4;
    unsigned char st;

    if (i == 0) {
        int v;
        Hero *g = &g_hero;
        v = g->items[0].item_id;
        if (v != ITEM_WRENCH && v != ITEM_RYNO && v != ITEM_SUCK_CANNON && g->items[0].switch_lock == 2) {
            g->items[0].switch_lock = 0;
        }
    }
    if (i == 0) {
        Hero *g = &g_hero;
        if (g->item_select_blocked != 0 && g->items[0].item_id != ITEM_WRENCH) {
            if (g->state.control_mode != HERO_MODE_HOVERBOARD || g->race_ammo == 0) {
                g->force_slot0_item8 = 1;
            }
        }
    }
    {
        Hero *g = &g_hero;
        if (g->items[0].item_id == ITEM_DEVASTATOR_36 && g->state.control_mode != HERO_MODE_HOVERBOARD) {
            g->force_slot0_item8 = 1;
        }
    }
    if (i == 0) {
        Hero *g = &g_hero;
        if (g->item_select_blocked != 0 && g->items[0].item_id == ITEM_WRENCH) {
            if (g->pending_item[0] == ITEM_HOLOGUISE) {
                g->pending_item[0] = 0;
            }
            if (g->pending_item[0] != ITEM_DRONE_DEVICE && g->pending_item[0] != ITEM_DEVASTATOR_36) {
                return;
            }
        }
    }
    {
        Hero *g = &g_hero;
        if (g->item_use_locked != 0 && i == 0) {
            if (g->force_slot0_item8 == 0 || g->items[0].item_id == ITEM_WRENCH) {
                g->force_slot0_item8 = 0;
                return;
            }
        }
    }
    changed = 0;
    {
        char *pad = VIA_BASE(g_controller_state);
        if ((((PadState *)pad)->pressed & PAD_SQUARE) || g_hero.force_slot0_item8 != 0) {
            if (i == 0) {
                int v;
                Hero *g = &g_hero;
                v = g->items[0].item_id;
                if (v != ITEM_WRENCH) {
                    if (g->force_slot0_item8 != 0 && v != 0 && v != ITEM_HOLOGUISE) {
                        g->saved_item[0] = v;
                    }
                    g_hero.selected_item[i] = ITEM_WRENCH;
                    changed = 1;
                }
            }
        }
    }
    if (i == 0) {
        char *pad = VIA_BASE(g_controller_state);
        if (((PadState *)pad)->pressed & PAD_CIRCLE) {
            Hero *g = &g_hero;
            if (g->item_select_blocked == 0) {
                if (g->items[0].item_id != *(int *)last_weapon_id && *(int *)last_weapon_id != 0) {
                    g->selected_item[0] = *(int *)last_weapon_id;
                    changed = 1;
                }
            }
        }
    }
    if (i == 1) {
        Hero *g;
        if (hero_is_in_special_state() || g_hero.state.current == HERO_STATE_WATER_JUMP) {
            int v;
            g = &g_hero;
            v = g->items[1].item_id;
            if (v != 0) {
                g->saved_item[1] = v;
                g->pending_item[1] = ITEM_TAKE_OFF;
            }
        }
        g = &g_hero;
        if (g->state.control_mode == HERO_MODE_GRIND && item_available[ITEM_GRINDBOOTS] != 0) {
            if (((int *)last_weapon_id)[1] != ITEM_GRINDBOOTS || ITEM_SLOT(g, i).item_id == 0) {
                int v;
                g->pending_item[1] = ITEM_GRINDBOOTS;
                v = ITEM_SLOT(g, i).item_id;
                if (v != 0) {
                    g->saved_item[i] = v;
                } else {
                    g->saved_item[i] = ITEM_TAKE_OFF;
                }
            }
        }
        g = &g_hero;
        if (g->on_magnet_ground != 0 && item_available[ITEM_MAGNEBOOTS] != 0) {
            if (((int *)last_weapon_id)[1] != ITEM_MAGNEBOOTS || ITEM_SLOT(g, i).item_id == 0) {
                int v;
                g->pending_item[1] = ITEM_MAGNEBOOTS;
                v = ITEM_SLOT(g, i).item_id;
                if (v != 0) {
                    g->saved_item[i] = v;
                } else {
                    g->saved_item[i] = ITEM_TAKE_OFF;
                }
            }
        }
    }
    flag6 = 0;
    if (i == 2) {
        Hero *g = &g_hero;
        Hero *h;
        Hero *h2;
        if (g->state.control_mode == HERO_MODE_SWIM || g->state.current == HERO_STATE_SWIM_HURT ||
            g->state.current == HERO_STATE_DROWN || g->state.current == HERO_STATE_DYING_ZERO_HEALTH ||
            g->vent_updraft != 0) {
            if (((int *)last_weapon_id)[i] != ITEM_O2_MASK || (h2 = &g_hero, ITEM_SLOT(h2, i).item_id == 0)) {
                h = &g_hero;
                if (ITEM_SLOT(h, i).item_id != ITEM_O2_MASK && h->selected_item[i] != ITEM_O2_MASK &&
                    item_available[ITEM_O2_MASK] != 0) {
                    int v;
                    h->pending_item[i] = ITEM_O2_MASK;
                    flag6 = 1;
                    v = ITEM_SLOT(h, i).item_id;
                    if (v != 0) {
                        h->saved_item[i] = v;
                    } else {
                        h->saved_item[i] = ITEM_TAKE_OFF;
                    }
                }
            }
        } else if (g->items[2].item_id == ITEM_O2_MASK && g->saved_item[2] != 0) {
            g->restore_item[2] = 1;
        }
    }
    flag4 = 0;
    if (i == 3) {
        Hero *g;
        if (hero_is_in_special_state() || g_hero.state.current == HERO_STATE_WATER_JUMP) {
            if (((int *)last_weapon_id)[3] != ITEM_HYDRO_PACK) {
                int v;
                g = &g_hero;
                v = g->items[3].item_id;
                if (v != ITEM_HYDRO_PACK && item_available[ITEM_HYDRO_PACK] != 0) {
                    g->saved_item[3] = v;
                    flag4 = 1;
                    g->pending_item[3] = ITEM_HYDRO_PACK;
                }
            }
        } else if (g_hero.items[3].item_id == ITEM_HYDRO_PACK && g_hero.saved_item[3] != 0) {
            g_hero.restore_item[3] = 1;
        }
        if (g_hero.state.current == HERO_STATE_PACK_GLIDE && ((int *)last_weapon_id)[i] == ITEM_HYDRO_PACK) {
            g_hero.pending_item[i] = ITEM_HELI_PACK;
        }
    }
    {
        Hero *g = &g_hero;
        int *qb = g->restore_item;
        int *q = qb + i;
        if (*q != 0) {
            int *r;
            int *rb;
            int w;
            *q = 0;
            rb = g->saved_item;
            r = rb + i;
            w = *r;
            if (w != 0 && w != ITEM_SLOT(g, i).item_id) {
                if (w == ITEM_TAKE_OFF) {
                    w = 0;
                }
                *r = 0;
                ((int *)last_weapon_id)[i] = w;
                g->selected_item[i] = w;
                if (i == 0) {
                    rilgar_item_defs[g->selected_item[0]].unk20 = 32;
                }
                changed = 1;
            }
        }
    }
    {
        Hero *g = &g_hero;
        int *s;
        int *sb;
        if (g->unk1FF5 != 0) {
            replenish_hero_drones();
            g->pending_item[i] = 0;
        }
        sb = g->pending_item;
        s = sb + i;
        if (*s == ITEM_HOLOGUISE) {
            if (Hero_CanUseGadget()) {
                int v;
                if (g->vehicle_toggle_timer == 0) {
                    allocate_hero_voice_for_entry(24, 0);
                    g->vehicle_toggle_timer = 18;
                    g->scale_sequence_step = 1;
                }
                changed = 1;
                g->selected_item[i] = *s;
                v = ((int *)last_weapon_id)[i];
                ((int *)last_weapon_id)[i] = *s;
                g_game_language[1] = v;
            }
            g_hero.pending_item[i] = 0;
        }
    }
    {
        int v;
        Hero *g = &g_hero;
        int *ab = g->pending_item;
        int *a = ab + i;
        v = *a;
        if (v != 0) {
            int *bb = g->selected_item;
            int *b = bb + i;
            if (v != *b) {
                if (v == ITEM_TAKE_OFF) {
                    *b = 0;
                    ((int *)last_weapon_id)[i] = 0;
                } else {
                    Hero *h;
                    int u;
                    if (i == 0 && g->pending_item[0] != ITEM_DEVASTATOR_36 && g->items[0].item_id != ITEM_WRENCH) {
                        g_game_language[1] = *(int *)last_weapon_id;
                    }
                    h = &g_hero;
                    u = h->pending_item[i];
                    h->selected_item[i] = u;
                    if (u != ITEM_DEVASTATOR_36 && (flag6 == 0 || u != ITEM_O2_MASK) &&
                        (flag4 == 0 || u != ITEM_HYDRO_PACK)) {
                        ((int *)last_weapon_id)[i] = u;
                    }
                    if (i == 0) {
                        Hero *k = &g_hero;
                        rilgar_item_defs[k->selected_item[0]].unk20 = 32;
                    }
                }
                changed = 1;
            } else {
                *a = 0;
            }
        }
    }
    {
        char *s = (char *)&g_hero + i * sizeof(HeroItemSlot);
        st = ((Hero *)s)->items[0].switch_lock;
        if (st == 2) {
            changed = 0;
        }
        if (st == 1 && ((Hero *)s)->items[0].timer == 0) {
            ((Hero *)s)->items[0].timer = ((Hero *)s)->items[0].timer_reload;
        }
    }
    if (FastDecTimer(&g_hero.items[i].timer) == 0) {
        changed = 0;
    }
    if (changed) {
        Hero *g = &g_hero;
        ITEM_SLOT(g, i).ready_frames = 3;
        clear_hero_idle_rotation_targets();
        g->idle_look_timer = random_int_between(scale_ticks(50), scale_ticks(90));
        /* KEPT: selected_item[i] gives other registers. */
        set_hero_item_switch_timer_for_item(*(g_hero.selected_item + i));
        set_hero_condition_animation_timer_for_item(*(g_hero.selected_item + i));
        if (g->item_anim_active != 0) {
            cancel_hero_item_animation();
        }
        if (i == 0) {
            if (*g_hero.selected_item == ITEM_WRENCH) {
                hero_slot0_item_8_selected = 1;
            } else {
                hero_slot0_item_8_selected = 0;
            }
        }
        if (i == 3) {
            if (g_hero.items[3].item_id == ITEM_THRUSTER_PACK) {
                hero_slot3_mode_3_selected = 1;
            } else {
                hero_slot3_mode_3_selected = 0;
            }
        }
        {
            Hero *k = &g_hero;
            char *s = (char *)k + i * sizeof(HeroItemSlot);
            ((Hero *)s)->items[0].thrown = 0;
            k->pending_item[i] = 0;
            k->force_slot0_item8 = 0;
            if (k->hand_anim_slot[0] != 0) {
                k->hand_anim_slot[0]->releasing = 1;
            }
            if (k->hand_anim_slot[1] != 0) {
                k->hand_anim_slot[1]->releasing = 1;
            }
            if (((Hero *)s)->items[0].moby != 0) {
                MobyBlendAnimation(((Hero *)s)->items[0].moby, 2, 0, 2);
            }
            if (((Hero *)s)->items[0].moby2 != 0 && i != 3) {
                MobyBlendAnimation(((Hero *)s)->items[0].moby2, 2, 0, 2);
            }
        }
        {
            Hero *e = &g_hero;
            ITEM_SLOT(e, i).state = HERO_ITEM_RELEASED;
        }
    }
}
typedef int u128_4C558 __attribute__((mode(TI)));

extern struct Hero g_hero_r __asm__("D_0013F450");
extern int rilgar_frame_count_r __asm__("D_L05_0015F6B0") MACRO_ADDR;
extern CollisionHit rilgar_coll_hit_r __asm__("D_L05_00174340") NOT_SDA;
extern u8 rilgar_coll_hit_point[] NOT_SDA;
extern u8 rilgar_hero_bob_attach_euler[] NOT_SDA;

extern void transform_hero_local_offset_to_world_r(float *, float, float, float) __asm__("func_L00_00233EE0");
extern int coll_line_r(void *, void *, int, void *, int) __asm__("func_L00_001EFFF0");

/* Moves the hero for this frame and looks around them. Every third frame: the wall up to 4 in front. Every fifth frame,
   on the ground: whether an edge with a drop of more than 3 is 1.1 ahead, how deep it is and how far away. Last, the
   hoverboard follows the hero, 0.21 under them.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/ui/help/00237488.c, FUN_L05_0024bdc0. */
void update_hero_movement_and_collision_probes(void) {
    float start[4], end[4], probe[4];
    u128_4C558 moby_rotation[4], rotation[4], combined[4];
    float distance;
    float offset;
    int hit;
    if (g_hero_r.tilt_disabled == 0) {
        integrate_hero_motion_with_collisions();
    }
    if (rilgar_frame_count_r % 3 == 0) {
        g_hero_r.wall_probe_distance = 4.0f;
        g_hero_r.wall_probe_moby_in_class_range = 0;
        g_hero_r.wall_probe_hit_moby = 0;
        if (probe_hero_forward_collision(0.7f, 4.0f, &g_hero_r.wall_probe_distance)) {
            CollisionHit *wall = &rilgar_coll_hit_r;
            float normal_xy = vector_length_xy(wall->normal.f);
            g_hero_r.wall_normal_pitch = fast_atan2(wall->normal.f[2], normal_xy);
            if (wall->moby != 0) {
                g_hero_r.wall_probe_hit_moby = 1;
                if (is_moby_in_class_range_500_to_540(wall->moby))
                    g_hero_r.wall_probe_moby_in_class_range = 1;
            }
        }
    }
    if (rilgar_frame_count_r % 5 == 0) {
        g_hero_r.edge_ahead = 0;
        g_hero_r.edge_drop_depth = 0.0f;
        if (g_hero_r.grounded_frames) {
            transform_hero_local_offset_to_world_r(start, 1.1f, 0.0f, 1.0f);
            transform_hero_local_offset_to_world_r(end, 1.1f, 0.0f, -20.0f);
            if (end[2] < 0.5f)
                end[2] = 0.5f;
            distance = 20.0f;
            hit = coll_line_r(start, end, 2, g_hero_r.moby, 0);
            if (hit)
                distance = fast_vec_dist(start, rilgar_coll_hit_point);
            if (!hit || distance > 3.0f) {
                /* Goes forward in steps of 0.1 until the hero would no longer touch the ground. */
                for (offset = -0.4f; offset < 0.5f; offset += 0.1f) {
                    transform_hero_local_offset_to_world_r(probe, 1.1f + offset, 0.0f, 0.0f);
                    if (!coll_sphere(g_hero_r.capsule_radius, probe, 2, 0)) {
                        g_hero_r.edge_ahead = 1;
                        if (!hit)
                            g_hero_r.edge_drop_depth = 20.0f;
                        else
                            g_hero_r.edge_drop_depth = distance;
                        g_hero_r.edge_probe_offset = g_hero_r.capsule_radius + offset;
                        if (g_hero_r.edge_probe_offset < 0.0f)
                            g_hero_r.edge_probe_offset = 0.0f;
                        break;
                    }
                }
            }
        }
    }
    if ((unsigned)(g_hero_r.state.control_mode - HERO_MODE_HOVERBOARD_21) < 2 && g_hero_r.hoverboard_moby) {
        qcopy(&g_hero_r.hoverboard_moby->pos, &g_hero_r.motion.pos);
        *(u128_4C558 *)start = 0;
        start[2] = 0.21f;
        transform_vector_by_basis(start, start, &g_hero_r.moby->rot_row0);
        euler_to_matrix(rotation, rilgar_hero_bob_attach_euler);
        transform_vector(start, start, rotation);
        FastVecAdd(&g_hero_r.hoverboard_moby->pos, &g_hero_r.hoverboard_moby->pos, start);
        copy_matrix_rotation(moby_rotation, &g_hero_r.moby->rot_row0);
        multiply_matrix(combined, moby_rotation, rotation);
        copy_matrix3x4(&g_hero_r.hoverboard_moby->rot_row0, combined);
    }
}
extern short rilgar_frame_count;
extern float rilgar_coll_hit_z;

/* Puts the hero in the water: 1 when they went in this frame. They go in when they fall through the surface where it
   is deeper than 0.8, or are 0.8 under it, or 0.7 in state 18. Now and then it also looks at the ground under the
   hero: with collision type 0 there and no ground right below that, they start to swim (assumed: water with no
   surface). Not on the hoverboard, nor while they drown or crash with it. */
int try_apply_hero_water_and_ground_transitions(void) {
    struct Hero *g = &g_hero;
    int ret;
    int k = g->state.control_mode;
    int s;
    float a[4];
    float b[4];
    if ((unsigned)(k - HERO_MODE_HOVERBOARD_21) < 2)
        return 0;
    s = g->state.current;
    if (s == HERO_STATE_HOVERBOARD_WALL_HIT || s == HERO_STATE_HOVERBOARD_CRASH || s == HERO_STATE_HOVERBOARD_SPLASH ||
        s == HERO_STATE_DROWN)
        return 0;
    ret = 0;
    if (g->base_condition != 0) {
        if (k == HERO_MODE_SWIM) {
            if (g->state.step != 1) {
                if (0.0f < g->motion.displacement.f[2]) {
                    if (g->water_surface_z - 0.4f < g->motion.pos.f[2])
                        ret = 1;
                }
            }
        } else if (k != HERO_MODE_WATER_SURFACE && k != HERO_MODE_LEDGE) {
            float lim = 0.2f;
            float r;
            if (lim < absolute_float(g->motion.velocity.f[2]) + 0.07f)
                lim = absolute_float(g->motion.velocity.f[2]) + 0.07f;
            r = absolute_float(g->water_surface_z - (g->motion.pos.f[2] + 0.45f));
            if (r < lim) {
                int k2 = g->state.control_mode;
                if (!(k2 == HERO_MODE_JUMP && g->past_jump_apex == 0)) {
                    if (0.8f < g->water_depth) {
                        if (g->motion.displacement.f[2] < 0.0f)
                            ret = 1;
                    }
                }
            }
            {
                struct Hero *q = &g_hero;
                if (q->motion.pos.f[2] < q->water_surface_z - 0.8f) {
                    if (q->state.control_mode != HERO_MODE_JUMP || q->past_jump_apex != 0)
                        ret = 1;
                }
            }
        }
    }
    {
        struct Hero *h = &g_hero;
        float lim2 = 0.27f;
        if (lim2 < absolute_float(h->motion.velocity.f[2]) + 0.07f)
            lim2 = absolute_float(h->motion.velocity.f[2]) + 0.07f;
        if (h->state.current == HERO_STATE_WATER_JUMP) {
            if (h->past_jump_apex != 0) {
                if (h->motion.pos.f[2] < h->water_surface_z - 0.7f)
                    ret = 1;
            }
        }
    }
    {
        struct Hero *p = &g_hero;
        int kk = p->state.control_mode;
        int t;
        float f12v;
        int s2;
        if ((unsigned)(kk - HERO_MODE_SWIM) < 2 || kk == HERO_MODE_HURT || kk == HERO_MODE_DYING ||
            p->state.current == HERO_STATE_WATER_JUMP)
            goto done;
        /* Every 16 frames a ray of 4 down, every 64 one of 16. */
        t = *(int *)&rilgar_frame_count;
        if (t % 16u)
            goto done;
        f12v = 4.0f;
        if (t % 64u == 0)
            f12v = 16.0f;
        hero_get_collision_ray_endpoints(a, b, 0, f12v, 1.3f);
        if (coll_line(a, b, 2, (int)p->moby, 0) == 0)
            goto done;
        s2 = CollType();
        p->ground_type = s2;
        if ((s2 << 16) != 0)
            goto done;
        a[2] = rilgar_coll_hit_z - 0.01f;
        if (coll_line(a, b, 2, (int)p->moby, 0) != 0)
            goto done;
        Hero_TryMoveStateL05(HERO_STATE_SWIM_IDLE, 1);
        return 1;
    }
done:
    if (ret) {
        Hero_TryMoveStateL05(HERO_STATE_WATER_SURFACE_ENTRY, 1);
        allocate_hero_voice_for_entry(3, 0);
    }
    return ret;
}
/* Variables of the Blaster (assumed for the rest of them). */
typedef struct {
    u8 pad00[12];
    s32 empty_voice; /* 0x0C the click of the empty gun */
} BlasterItemVars;

/* One wrench attack. */
typedef struct {
    u8 pad00[12];
    s32 buffer_frame; /* 0x0C a press after this frame starts the next attack */
    s32 next_frame; /* 0x10 the next attack starts at this frame */
    u8 pad14[24];
} WrenchAttack;

extern Hero g_hero_h2523C8 __asm__("D_0013F450");
extern PadState g_controller_state;
extern int last_weapon_id_r __asm__("D_00141760");
extern WrenchAttack rilgar_attack_records[];
extern int hero_item_input_r1_double_press_timer_gp SDATA(hero_item_input_r1_double_press_timer_gp);

extern int truncate_float_to_s32(float);

extern unsigned short help_records_131_count[] NOT_SDA;
extern unsigned short usage_stats_entry27_count[] NOT_SDA;

extern Moby *moby_pool_4f60_r __asm__("D_L05_00160098") MACRO_ADDR;
extern int gameplay_event_frame_count_r __asm__("D_0015EFA4") MACRO_ADDR;
extern int g_current_level_index_r __asm__("D_0015EE84") MACRO_ADDR;

/* What the button of the item in hand does: an attack with the Wrench, a swing, a shot, a throw. Each item has its own
   list of modes it works in. Returns 1 when the hero got a new state from it. At the end, whatever the item: R1 pressed
   twice starts the hover of the Thruster-Pack. */
int process_hero_primary_item_input(void) {
    float v[4];
    int out0, out1, out2;
    int start;
    int mask;

    if (g_hero_h2523C8.item_use_locked != 0 && g_hero_h2523C8.items[0].item_id != ITEM_DEVASTATOR_36 &&
        (g_hero_h2523C8.items[0].item_id != ITEM_WRENCH || g_hero_h2523C8.magnet_mode != 1)) {
        return 0;
    }
    if (g_hero_h2523C8.vehicle_mode != HERO_AS_RATCHET) {
        return 0;
    }
    if (((Moby *)g_hero_h2523C8.items[0].moby) == 0) {
        return 0;
    }
    if (g_hero_h2523C8.items[0].state != HERO_ITEM_READY) {
        return 0;
    }
    start = g_hero_h2523C8.state_timer;
    mask = g_hero_h2523C8.items[0].button_mask;
    switch (g_hero_h2523C8.items[0].item_id) {
        case ITEM_WRENCH:
            if (g_hero_h2523C8.state.control_mode < 2U ||
                (g_hero_h2523C8.state.control_mode == HERO_MODE_JUMP && g_hero_h2523C8.rail_land_frames != 0)) {
                Moby *m;

                if (g_hero_h2523C8.on_slip_ground != 0) {
                    break;
                }
                if (!pad_pressed_within(mask, scale_ticks(7), &out0)) {
                    break;
                }
                m = (Moby *)g_hero_h2523C8.items[0].moby;
                if (m == 0) {
                    break;
                }
                if (!is_wrench_moby(m)) {
                    break;
                }
                if (m->state != 0) {
                    break;
                }
                if ((g_controller_state.held & (PAD_R2 | PAD_R1)) ||
                    ((g_hero_h2523C8.state.current == HERO_STATE_LOOK ||
                      g_hero_h2523C8.state.current == HERO_STATE_LOOK_RELEASE_WAIT) &&
                     g_hero_h2523C8.state_timer > scale_ticks(20))) {
                    if ((g_hero_h2523C8.state.current == HERO_STATE_LOOK ||
                         g_hero_h2523C8.state.current == HERO_STATE_LOOK_RELEASE_WAIT) &&
                        g_hero_h2523C8.state_timer > scale_ticks(20)) {
                        launch_hero_wrench();
                        break;
                    }
                    Hero_TryMoveStateL05(HERO_STATE_CROUCH_SWING, 1);
                    break;
                }
                if (g_hero_h2523C8.magnet_mode == 1) {
                    Hero_TryMoveStateL05(HERO_STATE_MAGNET_ATTACK, 1);
                } else {
                    Hero_TryMoveStateL05(HERO_STATE_WRENCH_COMBO, 1);
                }
                break;
            }
            if (g_hero_h2523C8.state.current == HERO_STATE_JUMP ||
                g_hero_h2523C8.state.current == HERO_STATE_RUN_JUMP ||
                g_hero_h2523C8.state.current == HERO_STATE_PACK_GLIDE ||
                g_hero_h2523C8.state.current == HERO_STATE_FALL ||
                (g_hero_h2523C8.state.current == HERO_STATE_DOUBLE_JUMP && g_hero_h2523C8.anim_frame > 32.0f) ||
                (g_hero_h2523C8.state.current == HERO_STATE_HIGH_JUMP && g_hero_h2523C8.unk450 != 3 &&
                 g_hero_h2523C8.anim_frame > 18.0f) ||
                (g_hero_h2523C8.state.current == HERO_STATE_HIGH_JUMP && g_hero_h2523C8.unk450 == 3 &&
                 g_hero_h2523C8.anim_frame > 20.0f) ||
                g_hero_h2523C8.state.current == HERO_STATE_ITEM_RELEASE_FALL ||
                g_hero_h2523C8.state.current == HERO_STATE_WALL_JUMP) {
                if (g_hero_h2523C8.state_timer > scale_ticks(10)) {
                    int t = scale_ticks(10);

                    if (g_hero_h2523C8.state.current == HERO_STATE_HIGH_JUMP ||
                        g_hero_h2523C8.state.current == HERO_STATE_DOUBLE_JUMP) {
                        t = scale_ticks(18);
                    }
                    if (!pad_pressed_within(mask, t, 0)) {
                        break;
                    }
                    if ((g_hero_h2523C8.past_jump_apex == 0 && g_hero_h2523C8.ground_distance > 0.1f) ||
                        (g_hero_h2523C8.past_jump_apex != 0 && g_hero_h2523C8.ground_distance > 0.57f) ||
                        (g_hero_h2523C8.state.current == HERO_STATE_PACK_GLIDE &&
                         g_hero_h2523C8.ground_distance > 0.57f)) {
                        Hero_TryMoveStateL05(HERO_STATE_WRENCH_SLAM, 1);
                        break;
                    }
                    if (g_hero_h2523C8.on_slip_ground != 0) {
                        break;
                    }
                    Hero_TryMoveStateL05(HERO_STATE_WRENCH_COMBO, 1);
                    break;
                }
            }
            if (g_hero_h2523C8.state.control_mode == HERO_MODE_ATTACK) {
                WrenchAttack *rec = &rilgar_attack_records[g_hero_h2523C8.attack_record];
                int t;

                if (g_hero_h2523C8.state.current == HERO_STATE_CROUCH_SWING) {
                    if (g_hero_h2523C8.state_timer > scale_ticks(30)) {
                        if (g_hero_h2523C8.anim_changing != 0) {
                            break;
                        }
                        if (g_hero_h2523C8.anim_frame >= (float)rec->next_frame &&
                            (g_controller_state.held & (PAD_R2 | PAD_R1)) &&
                            pad_pressed_within(mask, scale_ticks(15), 0)) {
                            Hero_TryMoveStateL05(HERO_STATE_CROUCH_SWING, 1);
                            break;
                        }
                    }
                }
                if (g_hero_h2523C8.anim_changing != 0) {
                    break;
                }
                if (!(g_hero_h2523C8.anim_frame >= (float)rec->next_frame)) {
                    break;
                }
                /* The later in the swing, the older the press may be. */
                t = (truncate_float_to_s32(g_hero_h2523C8.anim_frame) - rec->buffer_frame) * 2;
                if (t <= 0) {
                    t = 1;
                }
                if (t > scale_ticks(15)) {
                    t = scale_ticks(15);
                }
                if (g_hero_h2523C8.on_slip_ground != 0) {
                    break;
                }
                if (!pad_pressed_within(mask, t, 0)) {
                    break;
                }
                if (g_controller_state.held & (PAD_R2 | PAD_R1)) {
                    Hero_TryMoveStateL05(HERO_STATE_CROUCH_SWING, 1);
                    break;
                }
                if (g_hero_h2523C8.magnet_mode == 1) {
                    Hero_TryMoveStateL05(HERO_STATE_MAGNET_ATTACK, 1);
                } else {
                    Hero_TryMoveStateL05(HERO_STATE_WRENCH_COMBO, 1);
                }
            }
            break;
        case ITEM_SWINGSHOT: {
            int t;

            select_hero_grapple_swing_target();
            select_hero_grapple_target();
            t = scale_ticks(5);
            if (g_hero_h2523C8.air_frames.s != 0) {
                t = scale_ticks(8);
            }
            if (g_hero_h2523C8.state.control_mode < 2U || g_hero_h2523C8.state.control_mode == HERO_MODE_JUMP ||
                g_hero_h2523C8.state.control_mode == HERO_MODE_FALL ||
                g_hero_h2523C8.state.control_mode == HERO_MODE_GRIND ||
                g_hero_h2523C8.state.control_mode == HERO_MODE_LAND ||
                g_hero_h2523C8.state.current == HERO_STATE_LOOK_RELEASE_WAIT) {
                if (pad_pressed_within(mask, t, 0) ||
                    ((g_controller_state.held & mask) && g_hero_h2523C8.items[0].ready_frames > scale_ticks(15))) {
                    if (g_hero_h2523C8.swing_target_in_sight != 0) {
                        if (g_hero_h2523C8.grapple_target_in_sight != 0) {
                            if (g_hero_h2523C8.swing_target_dist < g_hero_h2523C8.unk984) {
                                g_hero_h2523C8.grapple_target_in_sight = 0;
                            } else {
                                g_hero_h2523C8.swing_target_in_sight = 0;
                            }
                        }
                        if (g_hero_h2523C8.swing_target_in_sight != 0 && g_hero_h2523C8.grapple_lockout_timer == 0 &&
                            g_hero_h2523C8.state.current != HERO_STATE_GRAPPLE_SWING_ENTRY) {
                            Hero_TryMoveStateL05(HERO_STATE_GRAPPLE_SWING_ENTRY, 1);
                            break;
                        }
                    }
                    if (g_hero_h2523C8.grapple_target_in_sight != 0 && g_hero_h2523C8.grapple_lockout_timer == 0) {
                        Hero_TryMoveStateL05(HERO_STATE_GRAPPLE_TARGET_ENTRY, 1);
                    }
                }
            }
        } break;
        case ITEM_HOLOGUISE:
            if (g_hero_h2523C8.vehicle_mode != HERO_AS_RATCHET) {
                break;
            }
            if (!Hero_CanUseGadget()) {
                break;
            }
            if (!pad_pressed_within(mask, scale_ticks(7), 0)) {
                break;
            }
            if (last_weapon_id_r != ITEM_HOLOGUISE) {
                break;
            }
            if (((Moby *)g_hero_h2523C8.items[0].moby)->oclass != MOBY_CLASS_HOLOGUISE) {
                break;
            }
            if (g_hero_h2523C8.vehicle_toggle_timer != 0) {
                break;
            }
            allocate_hero_voice_for_entry(24, 0);
            g_hero_h2523C8.vehicle_toggle_timer = 18;
            g_hero_h2523C8.scale_sequence_step = 1;
            break;
        case ITEM_PDA:
            if (g_hero_h2523C8.state.control_mode < 3U || g_hero_h2523C8.state.control_mode == HERO_MODE_JUMP ||
                g_hero_h2523C8.state.control_mode == HERO_MODE_LAND) {
                if (pad_pressed_within(mask, scale_ticks(8), 0)) {
                    open_vendor_menu(0);
                }
            }
            break;
        case ITEM_BLASTER:
            if (g_hero_h2523C8.state.control_mode < 2U || g_hero_h2523C8.state.control_mode == HERO_MODE_CROUCH ||
                g_hero_h2523C8.state.control_mode == HERO_MODE_FALL ||
                g_hero_h2523C8.state.control_mode == HERO_MODE_JUMP ||
                g_hero_h2523C8.state.control_mode == HERO_MODE_LAND ||
                g_hero_h2523C8.state.control_mode == HERO_MODE_GRIND ||
                g_hero_h2523C8.state.current == HERO_STATE_LOOK_RELEASE_WAIT) {
                BlasterItemVars *pv;

                if (((Moby *)g_hero_h2523C8.items[0].moby) == 0) {
                    break;
                }
                pv = (BlasterItemVars *)((Moby *)g_hero_h2523C8.items[0].moby)->pvars;
                if (((g_controller_state.held & mask) && g_hero_h2523C8.items[0].ready_frames > scale_ticks(5)) ||
                    (g_controller_state.pressed & mask)) {
                    if (get_ammo(-1)) {
                        if (g_hero_h2523C8.item_anim_active == 0) {
                            start_equipped_item_animation();
                        }
                        break;
                    }
                }
                if (g_controller_state.held & mask) {
                    if (!get_ammo(-1)) {
                        if (!voice_is_playing((Moby *)g_hero_h2523C8.items[0].moby, pv->empty_voice)) {
                            pv->empty_voice = Moby_PlaySound(0, 0, (int)((Moby *)g_hero_h2523C8.items[0].moby));
                        }
                    }
                }
            }
            break;
        case ITEM_BOMB_GLOVE:
        case ITEM_MINE_GLOVE:
        case ITEM_GLOVE_OF_DOOM:
        case ITEM_DRONE_DEVICE:
        case ITEM_DECOY_GLOVE:
            if ((g_hero_h2523C8.state.control_mode == HERO_MODE_IDLE &&
                 g_hero_h2523C8.state.current != HERO_STATE_LOOK_RELEASE_WAIT) ||
                g_hero_h2523C8.state.control_mode == HERO_MODE_RUN ||
                g_hero_h2523C8.state.control_mode == HERO_MODE_CROUCH ||
                g_hero_h2523C8.state.control_mode == HERO_MODE_LAND ||
                g_hero_h2523C8.state.control_mode == HERO_MODE_GRIND ||
                (g_hero_h2523C8.state.control_mode == HERO_MODE_JUMP && g_hero_h2523C8.unk4AC != 0) ||
                (g_hero_h2523C8.state.current == HERO_STATE_THROW && g_hero_h2523C8.anim_frame > 25.0f)) {
                int t;
                int n;

                if (g_hero_h2523C8.item_anim_active != 0) {
                    break;
                }
                t = scale_ticks(7);
                n = g_hero_h2523C8.items[0].ready_frames;
                if (pad_pressed_within(mask, t <= n ? t : n, &out1) ||
                    ((g_controller_state.held & PAD_CIRCLE) && n > scale_ticks(8) && n < scale_ticks(17))) {
                    if (get_ammo(-1)) {
                        if (g_hero_h2523C8.state.control_mode == HERO_MODE_CROUCH ||
                            g_hero_h2523C8.state.control_mode == HERO_MODE_IDLE ||
                            g_hero_h2523C8.state.current == HERO_STATE_STOP ||
                            (g_hero_h2523C8.state.control_mode == HERO_MODE_RUN &&
                             g_hero_h2523C8.stick_magnitude < 0.7f)) {
                            Hero_TryMoveStateL05(HERO_STATE_THROW, 1);
                        } else {
                            start_equipped_item_animation();
                        }
                        break;
                    }
                    if (((Moby *)g_hero_h2523C8.items[0].moby) != 0) {
                        Moby_PlaySound(0, 0, (int)((Moby *)g_hero_h2523C8.items[0].moby));
                    }
                }
            }
            break;
        case ITEM_WALLOPER:
            if (g_hero_h2523C8.state.control_mode < 2U ||
                (g_hero_h2523C8.state.control_mode == HERO_MODE_JUMP && g_hero_h2523C8.rail_land_frames != 0)) {
                if (g_hero_h2523C8.state.current != HERO_STATE_LOOK) {
                    int t = scale_ticks(10);
                    int n = g_hero_h2523C8.items[0].ready_frames;

                    if (pad_pressed_within(mask, t <= n ? t : n, &out2)) {
                        if (((Moby *)g_hero_h2523C8.items[0].moby) != 0) {
                            Hero_TryMoveStateL05(HERO_STATE_HELD_ITEM_ATTACK, 1);
                            if (((Moby *)g_hero_h2523C8.items[0].moby) != 0) {
                                Moby_PlaySound(0, 0, (int)((Moby *)g_hero_h2523C8.items[0].moby));
                            }
                        }
                    }
                }
            }
            break;
        case ITEM_MORPH_O_RAY:
            if (((Moby *)g_hero_h2523C8.items[0].moby) != 0) {
                if (g_controller_state.pressed & mask) {
                    start_equipped_item_animation();
                }
            }
            break;
        case ITEM_DEVASTATOR_36: {
            Moby *m;
            Moby *best;
            MoveUsageTable *stats;
            int now, per;

            if (g_hero_h2523C8.race_ammo != 0) {
                if (help_records_131_count[0] == 0 && usage_stats_entry27_count[0] == 0) {
                    if (++g_hero_h2523C8.help_hint_frames > (int)((float)scale_ticks(20) * 60.0f)) {
                        help_request(HELP_FIRE_ROCKET, 131);
                    }
                }
            }
            m = (Moby *)g_hero_h2523C8.items[0].moby;
            if (m == 0) {
                break;
            }
            if (fast_subtract_rotations_cf(&g_hero_h2523C8.shot_cooldown) == 2 && g_hero_h2523C8.race_ammo != 0) {
                g_hero_h2523C8.race_ammo--;
            }
            if (g_hero_h2523C8.race_ammo == 0) {
                break;
            }
            if (g_hero_h2523C8.shot_cooldown != 0) {
                break;
            }
            if (!pad_pressed_within(mask, scale_ticks(7), 0)) {
                break;
            }
            /* Aims at the racer who is nearest, with a penalty for being off to the side. */
            best = 0;
            if (((Moby *)g_hero_h2523C8.hoverboard_moby) != 0) {
                HoverboardVars *pv = (HoverboardVars *)((Moby *)g_hero_h2523C8.hoverboard_moby)->pvars;
                float bestd = 9999999.0f;
                int i;

                i = 0;
                while (i < 5) {
                    int id = pv->racers[i];
                    Moby *o;
                    float a, b, d, s;

                    if (id == -1) {
                        i++;
                        continue;
                    }
                    o = &moby_pool_4f60_r[id];
                    a = FastDiffRots(g_hero_h2523C8.motion.rot.f[2],
                                     fast_atan2(o->pos.x - g_hero_h2523C8.motion.pos.f[0],
                                                o->pos.y - g_hero_h2523C8.motion.pos.f[1]));
                    if (!(a > 0.7853982f)) {
                        b = FastDiffRots(fast_atan2(vec_distance_xy(g_hero_h2523C8.motion.pos.f, &o->pos),
                                                    o->pos.z - g_hero_h2523C8.motion.pos.f[2]),
                                         0.0f);
                        if (!(b > 0.7853982f)) {
                            d = vec_distance_xy(&o->pos, g_hero_h2523C8.motion.pos.f);
                            s = d;
                            s += d * a * 2.0f;
                            s += d * b * 2.0f;
                            if (best == 0 || s < bestd) {
                                best = o;
                                bestd = s;
                            }
                        }
                    }
                    i++;
                }
            }
            stats = (MoveUsageTable *)usage_stats;
            m->command = scale_ticks(7);
            g_hero_h2523C8.shot_cooldown = scale_ticks(50);
            if (stats->e[27].count < 0xFFFF) {
                stats->e[27].count++;
            }
            now = scale_ticks(gameplay_event_frame_count_r);
            per = 600;
            if (now / per > stats->e[27].best_minutes) {
                stats->e[27].best_minutes = scale_ticks(gameplay_event_frame_count_r) / 600;
            }
            stats->e[27].level_mask = stats->e[27].level_mask | (1 << g_current_level_index_r) | 0x80000000;
            Moby_PlaySound(0, 0, (int)m);
            moby_point_position(m, 0, v);
            create_rocket_1475_moby(m, v, best, g_hero_h2523C8.motion.rot.f[2], g_hero_h2523C8.motion.rot.f[1]);
        } break;
    }
    if (g_hero_h2523C8.state_timer == start) {
        if (hero_slot_item_id(3) == ITEM_THRUSTER_PACK && g_hero_h2523C8.state.current != HERO_STATE_THRUSTER_HOVER &&
            (g_hero_h2523C8.magnet_mode == 0 || item_available[ITEM_MAGNEBOOTS] == 0) &&
            g_hero_h2523C8.pack_disabled == 0) {
            fast_dec_timer(&hero_item_input_r1_double_press_timer_gp);
            if (hero_item_input_r1_double_press_timer_gp != 0) {
                if (g_hero_h2523C8.state.control_mode < 2U || g_hero_h2523C8.state.control_mode == HERO_MODE_CROUCH ||
                    ((g_hero_h2523C8.state.control_mode == HERO_MODE_FALL ||
                      g_hero_h2523C8.state.control_mode == HERO_MODE_JUMP) &&
                     g_hero_h2523C8.grounded_frames != 0)) {
                    if ((g_controller_state.held & PAD_R1) && (g_controller_state.pressed & PAD_R1)) {
                        Hero_TryMoveStateL05(HERO_STATE_THRUSTER_HOVER, 1);
                    }
                }
            }
            if ((g_controller_state.pressed & PAD_R1) && g_hero_h2523C8.state.current != HERO_STATE_THRUSTER_HOVER) {
                hero_item_input_r1_double_press_timer_gp = scale_ticks(30);
            }
        } else if (g_hero_h2523C8.state.current != HERO_STATE_WRENCH_COMBO &&
                   g_hero_h2523C8.state.current != HERO_STATE_THRUSTER_HOVER &&
                   g_hero_h2523C8.state.current != HERO_STATE_CROUCH_SWING &&
                   g_hero_h2523C8.state.current != HERO_STATE_HURT) {
            g_hero_h2523C8.unk22CA = 0;
        }
    }
    return g_hero_h2523C8.state_timer < start;
}
/* The frames that a trick animation repeats while the button is held. */
typedef struct {
    s32 first;
    s32 last;
} TrickLoop;
extern TrickLoop l05_hoverboard_trick_animation_frame_bounds[];

extern int select_hero_hoverboard_animation_variant(void);

/* The hero in the air on the hoverboard: L1, R1, L2 and R2 each hold their own trick. A trick counts once its animation
   gets near the loop, and gives points for each frame after that. */
void update_hero_hoverboard_trick_animations(void) {
    Hero *g = (Hero *)VIA_BASE(g_hero);
    int pad;
    g->board_jump_land_frames =
        truncate_float_to_s32(predict_hero_trajectory_intercept_time(60.0f, g->board_gravity, -1.0f));
    if (g->trick_input != 0 && ((pad = *(int *)VIA_BASE(pad_held)) & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1)) != 0) {
        *(char *)&g->air_pose_index = 0;
        if (pad & PAD_R1)
            *(char *)&g->air_pose_index = 1;
        else if (pad & PAD_L2)
            *(char *)&g->air_pose_index = 2;
        else if (pad & PAD_R2)
            *(char *)&g->air_pose_index = 3;
        {
            Hero *h = (Hero *)VIA_BASE(g_hero);
            int a = h->air_pose_index + HERO_ANIM_BOARD_TRICK_1;
            if (h->moby->prev_seq != a) {
                set_hero_animation(a, 2, (float)scale_ticks(5));
                hero_queue_sequence(l05_hoverboard_trick_animation_frame_bounds[h->air_pose_index].first,
                                    l05_hoverboard_trick_animation_frame_bounds[h->air_pose_index].last);
            } else if ((float)h->anim_loop_frame - 2.0f < h->anim_frame) {
                h->tricks_landed[h->air_pose_index] = 1;
                h->trick_frames += 1;
            }
        }
    }
    /* No button held any more and the loop of the trick is over: back to the normal pose, slowly when there is time. */
    {
        Hero *k = (Hero *)VIA_BASE(g_hero);
        if ((k->air_frames.s == 0 || (*(int *)VIA_BASE(pad_held) & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1)) == 0) &&
            (unsigned int)(k->moby->prev_seq - HERO_ANIM_BOARD_TRICK_1) < 4 && k->anim_changing == 0 &&
            k->anim_loop_frame < k->moby->prev_frame && k->moby->prev_frame < k->queued_anim_frame) {
            int t = k->board_jump_land_frames;
            if (t > scale_ticks(30)) {
                int x = select_hero_hoverboard_animation_variant();
                set_hero_animation(x, 9, (float)scale_ticks(17));
            } else {
                t = k->board_jump_land_frames;
                if (t < scale_ticks(10))
                    t = scale_ticks(10);
                set_hero_animation(select_hero_hoverboard_animation_variant(), 13, (float)t);
            }
        }
    }
    /* Off a ramp without a jump. */
    {
        Hero *h = (Hero *)VIA_BASE(g_hero);
        if (h->hoverboard_airborne != 0) {
            int a = h->moby->prev_seq;
            if (a == HERO_ANIM_BOARD_RIDE || a == HERO_ANIM_BOARD_RIDE_ARMED || a == HERO_ANIM_BOARD_BOOST ||
                a == HERO_ANIM_BOARD_BOOST_ARMED) {
                int x = select_hero_hoverboard_animation_variant();
                set_hero_animation(x, 11, (float)scale_ticks(10));
            }
        }
    }
    {
        Hero *h = (Hero *)VIA_BASE(g_hero);
        if ((h->anim_flags & 2) && h->frames_off_ground.s != 0) {
            int x = select_hero_hoverboard_animation_variant();
            set_hero_animation(x, 9, (float)scale_ticks(7));
        }
    }
}

extern unsigned char menu_item_enabled_115[] NOT_SDA;
extern void apply_hero_item_slot_selection(int);

#define HERO ((struct Hero *)VIA_BASE(g_hero))

/* What the hero picks up on the track: boosts from the rings and the boost pads, and rockets. */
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
                if (ring->oclass == MOBY_CLASS_HOVERBOARD_RING && fast_subtract_rotations_cf(&ring->command) != 0) {
                    FastVecSub(delta, &ring->pos, (char *)VIA_BASE(g_hero_body_center));
                    set_identity_matrix(matrix);
                    matrix_from_basis_rows(matrix, &ring->rot_row0);
                    transform_vector(delta, delta, matrix);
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
    wave = FastSin(ratio * 3.1415927f + -3.1415927f);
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
                        pad->flags |= 0x10;
                        *(unsigned int *)&pad->glow_color = color;
                        if (fast_subtract_rotations_cf(&pad->command) != 0) {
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
                if (rocket->oclass == MOBY_CLASS_ROCKET_470 && fast_subtract_rotations_cf(&rocket->command) != 0 &&
                    fast_vec_dist((char *)VIA_BASE(g_hero_body_center), &rocket->pos) < 1.5f) {
                    Hero *g = HERO;
                    rocket->command = scale_ticks(300);
                    if (g->items[0].item_id != ITEM_DEVASTATOR_36) {
                        g->pending_item[0] = ITEM_DEVASTATOR_36;
                        g->item_use_locked = 0;
                        apply_hero_item_slot_selection(0);
                        g->item_use_locked = 1;
                    }
                    g->race_ammo++;
                    if (g->race_ammo > 3)
                        g->race_ammo = 3;
                    g->pending_item[0] = ITEM_DEVASTATOR_36;
                    ammo[ITEM_DEVASTATOR_36]++;
                }
                get_next_moby_in_group((void **)&rocket, rocket, 0, 0);
            } while (rocket != 0);
        }
    }
}
extern unsigned char special_items_base[];
extern char help_stats_base[];
extern int gameplay_event_frame_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;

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
        MoveUsageTable *stats = (MoveUsageTable *)VIA_BASE(usage_stats);
        if (stats->e[ITEM_HOVERBOARD].count < 0xFFFF)
            stats->e[ITEM_HOVERBOARD].count++;
        if (scale_ticks(gameplay_event_frame_count) / 600 > stats->e[ITEM_HOVERBOARD].best_minutes)
            stats->e[ITEM_HOVERBOARD].best_minutes = scale_ticks(gameplay_event_frame_count) / 600;
        stats->e[ITEM_HOVERBOARD].level_mask =
            stats->e[ITEM_HOVERBOARD].level_mask | (1 << g_current_level_index) | 0x80000000;
    }
    /* A turn counts 10 degrees after the half. */
    for (i = 0; i < 3; i++) {
        float *a = &HERO->trick_rot[i];
        if (absolute_float(*a) > 3.3161256f) {
            float value = *a;
            if (value > 0.0f) {
                *a = value - 6.2831855f;
                HERO->trick_turns[i]++;
            } else {
                *a = value + 6.2831855f;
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
        int step = 100;
        HERO->trick_turn_points = 0;
        for (i = 0; i < HERO->trick_most_turns; i++) {
            HERO->trick_turn_points += step;
            step += 50;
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
            truncate_float_to_s32((float)((HERO->trick_frames * 100) / (int)(multiply_global_factor(1.0f) * 60.0f)));
        HERO->trick_points += HERO->trick_count * 25;
        HERO->trick_points = truncate_float_to_s32((float)HERO->trick_points * HERO->trick_multiplier);
        HERO->trick_score = HERO->trick_turn_points + HERO->trick_points;
    }
}
extern LevelPath *rilgar_paths_r[] __asm__("D_L05_001B0CB0");

/* Where the hero comes back after a crash: the nearest point of the race path that they have not passed yet, set
   down on the ground and facing the next point. On Kalebo III the point must also be about as high as the track
   where the hero was (within 4), as the track crosses over itself. Without a hoverboard: where they are. */
void compute_hero_hoverboard_respawn_transform(float *out, float *rot) {
    Hero *g = &g_hero;
    Moby *board = g->hoverboard_moby;
    LevelPath *path;
    float distance;
    int i, best;
    float tmp[4] __attribute__((aligned(16)));

    if (board == 0) {
        qcopy(out, &g->motion.pos);
        qcopy(rot, &g->motion.rot);
        return;
    }
    path = rilgar_paths_r[((HoverboardVars *)board->pvars)->respawn_path];
    distance = 9999999.0f;
    best = 0;
    for (i = 0; i < path->count; i += 2) {
        Hero *h = &g_hero;
        /* KEPT: the header of the path is as long as a point, and retail adds the index first, so this is the path
           moved by i points. */
        LevelPath *p = (LevelPath *)((char *)path + i * sizeof(path->points[0]));
        float limit = 4.0f;
        float angle = fast_atan2(p->points[0].x - h->motion.pos.f[0], p->points[0].y - h->motion.pos.f[1]);
        int n2 = path->count + 2;
        int next = (i + n2) % path->count;
        LevelPath *q = (LevelPath *)((char *)path + next * sizeof(path->points[0]));
        if (FastDiffRots(angle, fast_atan2(q->points[0].x - p->points[0].x, q->points[0].y - p->points[0].y)) >
            1.5707964f) {
            float d;
            if (g_current_level_index_r == LEVEL_KALEBO3 && h->race_path != 0) {
                LevelPath *race = h->race_path;
                LevelPath *here = (LevelPath *)((char *)race + h->wrong_way_path_point * sizeof(race->points[0]));
                LevelPath *node = (LevelPath *)((char *)race + h->race_path_node * sizeof(race->points[0]));
                float z1 = here->points[0].z;
                float z2 = node->points[0].z;
                if (z1 < z2) {
                    if (absolute_float(z2 - p->points[0].z) > limit)
                        goto next_point;
                } else {
                    if (absolute_float(z1 - p->points[0].z) > limit)
                        goto next_point;
                }
            }
            d = vec_distance_xy(hero_pos, (char *)path + i * sizeof(path->points[0]) + 0x10);
            if (d < distance) {
                distance = d;
                best = i;
            }
        }
    next_point:;
    }
    qcopy(out, (char *)path + best * sizeof(path->points[0]) + 0x10);
    qcopy(tmp, out);
    tmp[2] += 2.0f;
    out[2] = probe_ground_height(tmp, 0, 0.5f);
    clear_u64_value(rot);
    {
        LevelPath *a = (LevelPath *)((char *)path + best * sizeof(path->points[0]));
        LevelPath *b = (LevelPath *)((char *)path + (best + 1) * sizeof(path->points[0]));
        rot[2] = fast_atan2(b->points[0].x - a->points[0].x, b->points[0].y - a->points[0].y);
    }
}
typedef int u128_254DE8 __attribute__((mode(TI)));
extern unsigned char gSpecialItems[] NOT_SDA;
extern unsigned char gSkillPoints_r[] __asm__("D_0013D510") NOT_SDA;
extern unsigned char gHaveHologuise_r __asm__("D_0013D5E7") NOT_SDA;
extern LevelPath *rilgar_paths_r2[] __asm__("D_L05_001B0CB0");
extern Moby *moby_pool_4f60_r2 __asm__("D_L05_00160098") MACRO_ADDR;
extern float frame_scale_r __asm__("D_0015EE60") MACRO_ADDR;
extern int rilgar_hoverboard_races_finished_r __asm__("D_0015EF38") MACRO_ADDR;
extern int kalebo3_hoverboard_races_finished_r __asm__("D_0015EF3C") MACRO_ADDR;
extern int pal_mode_r __asm__("D_0015EE80") MACRO_ADDR;
extern int race_best_times_r[2] __asm__("D_0015EF58") MACRO_ADDR;
extern int gBolts_r __asm__("D_0015EE98") MACRO_ADDR;
extern int race_best_records_r[2] __asm__("D_0015EF68") MACRO_ADDR;
extern int race_respawn_request_active SDATA(race_respawn_request_active);
extern int race_respawn_gate_state SDATA(race_respawn_gate_state);
extern float rilgar_off_course_reset_rate SDATA(rilgar_off_course_reset_rate);
extern int hoverboard_race_finished SDATA(hoverboard_race_finished);

extern void compute_hero_hoverboard_respawn_transform_r(void *, void *) __asm__("func_L05_00254B38");

/* The hoverboard race, each frame: moves the hero and the other racers on along the path and counts their laps, gives
   everyone their place, and ends the race after three laps. A hero who goes the wrong way for 180 frames, or fell off
   the track on Kalebo III, is put back on it. */
void update_hero_hoverboard_race_progress(void) {
    float v0[4] __attribute__((aligned(16)));
    float v1[4] __attribute__((aligned(16)));
    HoverboardVars *d;
    LevelPath *path;
    int near;
    int j;
    int k;
    int m;
    float ang;
    float dir;

    g_hero.race_time_frames++;
    if (((Moby *)g_hero.hoverboard_moby) == 0) {
        return;
    }
    d = (HoverboardVars *)((Moby *)g_hero.hoverboard_moby)->pvars;
    if (d->race_path == -1) {
        return;
    }
    path = rilgar_paths_r2[d->race_path];
    g_hero.race_path = path;
    /* Kalebo III: two places where the track comes close to itself. The hero may skip the points before them. */
    if (g_current_level_index_r == LEVEL_KALEBO3) {
        *(u128_254DE8 *)v0 = 0;
        v0[0] = 163.0f;
        v0[1] = 119.0f;
        v0[2] = 80.0f;
        if (fast_vec_dist(g_hero.motion.pos.f, v0) < 11.0f) {
            if (g_hero.race_path_node < 3 || g_hero.race_path_node > 70) {
                if (g_hero.race_path_node >= 3) {
                    g_hero.race_lap++;
                }
                g_hero.race_path_node = 13;
            }
        }
        *(u128_254DE8 *)v1 = 0;
        v1[0] = 223.0f;
        v1[1] = 281.0f;
        v1[2] = 93.0f;
        if (fast_vec_dist(g_hero.motion.pos.f, v1) < 7.0f) {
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
        ang = fast_atan2(path->points[next].x - path->points[i].x, path->points[next].y - path->points[i].y);
        if (FastDiffRots(ang, fast_atan2(g_hero.motion.pos.f[0] - path->points[i].x,
                                         g_hero.motion.pos.f[1] - path->points[i].y)) < 1.5707964f) {
            g_hero.race_path_node = next;
            if (next == 0) {
                g_hero.race_lap++;
            }
        }
    }
    /* Fallen off the track: the same as the wrong way, with 110 of the 180 frames left. */
    near = 0;
    if (g_current_level_index_r == LEVEL_KALEBO3) {
        if (g_hero.motion.pos.f[2] < path->points[g_hero.race_path_node].z - 2.0f) {
            near = 1;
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
        dir = fast_atan2(path->points[next].x - path->points[i].x, path->points[next].y - path->points[i].y);
    }
    if (near != 0 || (FastDiffRots(g_hero.motion.rot.f[2], dir) > 1.5707964f && g_hero.trick_input == 0)) {
        g_hero.off_course_frames++;
        if (g_hero.off_course_frames > scale_ticks(180)) {
            if (race_respawn_request_active == 0) {
                race_respawn_request_active = 1;
                race_respawn_gate_state = 0;
                rilgar_off_course_reset_rate = frame_scale_r * 0.08f;
            }
            g_hero.off_course_reset_pending = 1;
            /* 1: the screen is dark now (assumed). */
            if (race_respawn_gate_state == 1) {
                g_hero.off_course_reset_pending = 0;
                compute_hero_hoverboard_respawn_transform_r(v0, v1);
                g_hero.off_course_frames = 0;
                g_hero.board_air_yaw = v1[2];
                set_race_camera(v0, v1, HERO_STATE_HOVERBOARD, 1);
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
    for (j = 0; j < d->racer_count; j++) {
        int i;
        int n1;
        int next;

        i = g_hero.racer_path_point[j];
        n1 = path->count + 1;
        next = (i + n1) % path->count;
        ang = fast_atan2(path->points[next].x - path->points[i].x, path->points[next].y - path->points[i].y);
        qcopy(v0, &moby_pool_4f60_r2[d->racers[j]].pos);
        if (FastDiffRots(ang, fast_atan2(v0[0] - path->points[i].x, v0[1] - path->points[i].y)) < 1.5707964f) {
            g_hero.racer_path_point[j] = next;
            if (next == 0) {
                g_hero.racer_laps[j]++;
            }
        }
    }
    /* The places: one lower for each racer who is further. */
    g_hero.race_position = 1;
    for (j = 0; j < d->racer_count; j++) {
        if (g_hero.race_lap < g_hero.racer_laps[j] ||
            (g_hero.racer_laps[j] == g_hero.race_lap && g_hero.racer_path_point[j] >= g_hero.race_path_node)) {
            g_hero.race_position++;
        }
    }
    for (k = 0; k < d->racer_count; k++) {
        g_hero.race_rank[k] = 1;
        if (g_hero.race_lap > g_hero.racer_laps[k] ||
            (g_hero.racer_laps[k] == g_hero.race_lap && g_hero.race_path_node > g_hero.racer_path_point[k])) {
            g_hero.race_rank[k] = 2;
        }
        for (m = 0; m < d->racer_count; m++) {
            if (g_hero.racer_laps[k] < g_hero.racer_laps[m] ||
                (g_hero.racer_laps[k] == g_hero.racer_laps[m] &&
                 g_hero.racer_path_point[k] < g_hero.racer_path_point[m])) {
                g_hero.race_rank[k]++;
            }
        }
    }
    /* The end of the race: the best time and score give 1000 bolts each, and the prize giver comes. */
    if (g_hero.race_lap < 3) {
        return;
    }
    if (gSpecialItems[SPECIAL_ITEM_ZOOMERATOR] != 0) {
        hoverboard_race_finished = 1;
    }
    if (g_current_level_index_r == LEVEL_RILGAR) {
        rilgar_hoverboard_races_finished_r++;
    } else if (g_current_level_index_r == LEVEL_KALEBO3) {
        kalebo3_hoverboard_races_finished_r++;
    }
    if (g_current_level_index_r == LEVEL_RILGAR) {
        int t;

        if (pal_mode_r != 0) {
            t = scale_ticks(96 * 60);
        } else {
            t = scale_ticks(95 * 60);
        }
        if (t >= g_hero.race_time_frames) {
            if (gSkillPoints_r[9] == 0) {
                gSkillPoints_r[9] = 1;
                allocate_voice_for_bank_entry(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
        if (d->prize_giver == -1) {
            return;
        }
        if (gSpecialItems[SPECIAL_ITEM_ZOOMERATOR] == 0 && g_hero.race_position == 1) {
            moby_pool_4f60_r2[d->prize_giver].command = 1;
        } else {
            g_hero.race_prize_giver = &moby_pool_4f60_r2[d->prize_giver];
            mode_freeze_init(0, 0, 0);
        }
        if (race_best_times_r[0] == 0) {
            race_best_times_r[0] = g_hero.race_time_frames;
            gBolts_r += 1000;
        } else if (g_hero.race_time_frames < race_best_times_r[0]) {
            race_best_times_r[0] = g_hero.race_time_frames;
            gBolts_r += 1000;
        }
        if (race_best_records_r[0] < g_hero.race_score) {
            race_best_records_r[0] = g_hero.race_score;
            gBolts_r += 1000;
        }
        moby_pool_4f60_r2[d->prize_giver].update_dist = 255;
        if (g_hero.trick_hud_handle != -1) {
            set_animation_parameter(g_hero.trick_hud_handle, 0);
            g_hero.trick_hud_handle = -1;
        }
        decrement_resource_counter();
    } else if (g_current_level_index_r == LEVEL_KALEBO3) {
        if (d->prize_giver == -1) {
            return;
        }
        if (gHaveHologuise_r == 0 && g_hero.race_position == 1) {
            moby_pool_4f60_r2[d->prize_giver].command = 1;
        } else {
            g_hero.race_prize_giver = &moby_pool_4f60_r2[d->prize_giver];
            mode_freeze_init(0, 0, 0);
        }
        if (race_best_times_r[1] == 0) {
            race_best_times_r[1] = g_hero.race_time_frames;
            gBolts_r += 1000;
        } else if (g_hero.race_time_frames < race_best_times_r[1]) {
            race_best_times_r[1] = g_hero.race_time_frames;
            gBolts_r += 1000;
        }
        if (race_best_records_r[1] < g_hero.race_score) {
            race_best_records_r[1] = g_hero.race_score;
            gBolts_r += 1000;
        }
        moby_pool_4f60_r2[d->prize_giver].update_dist = 255;
        if (g_hero.trick_hud_handle != -1) {
            set_animation_parameter(g_hero.trick_hud_handle, 0);
            g_hero.trick_hud_handle = -1;
        }
        decrement_resource_counter();
    }
}
extern unsigned char g_hero_race_ammo NOT_SDA;
/* The animation of the hero in the air on the hoverboard: another one with a rocket in hand. */
int select_hero_hoverboard_animation_variant(void) {
    unsigned char b = g_hero_race_ammo;
    int r = HERO_ANIM_BOARD_AIR_ARMED;
    if (b == 0)
        r = HERO_ANIM_BOARD_AIR;
    return r;
}
extern struct Hero g_hero_r2 __asm__("D_0013F450");
/* The animation of the hero on the hoverboard on the ground: riding or boosting, each with and without a rocket in
   hand.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/ui/help/00237488.c, FUN_L05_002551d0. */
int hero_select_anim_id_by_flags(void) {
    struct Hero *p = &g_hero_r2;
    int f = p->race_ammo;
    if (p->board_boost_active == 0) {
        int r = HERO_ANIM_BOARD_RIDE_ARMED;
        if (f == 0)
            r = HERO_ANIM_BOARD_RIDE;
        return r;
    }
    {
        return f == 0 ? HERO_ANIM_BOARD_BOOST : HERO_ANIM_BOARD_BOOST_ARMED;
    }
}
/* The boost animation on the hoverboard; arg: with a rocket in hand. */
int Hero_SelectAnimIdByFlag(int arg) {
    int r = HERO_ANIM_BOARD_BOOST_ARMED;
    if (arg == 0)
        r = HERO_ANIM_BOARD_BOOST;
    return r;
}
extern short hoverboard_trick_min_frames;
extern float g_frame_time MACRO_ADDR;

/* The hoverboard crashes or lands: 1 when the hero got a new state. They crash when they hit a steep wall head-on,
   hit something that took most of their speed, fall off the track, go into the water (Rilgar at 61.4, Kalebo III at
   76), or land with the board tilted or turned too far, or early in a trick. A landing with all four tricks and 4
   turns on Rilgar is a skill point. */
int update_hero_hoverboard_crash(void) {
    Hero *g;
    CollisionHit *h;
    LevelPath *pp;
    Moby *m;
    float *vp;
    LevelPath *pts;
    float v1[4];
    float v2[4];
    float v3[4];
    float f0;
    float f1;
    float f2;
    float f20;
    int r16;
    int r4;
    int ok;
    int ee;
    unsigned char c;

    g = &g_hero;
    /* A wall right in front, steeper than 70 degrees, and the hero goes faster than 12 a second. */
    if (!(g_frame_time * 12.0f < g->motion.flat_speed))
        goto no_wall;
    f20 = 0.0f;
    transform_hero_local_offset_to_world(v1, f20, f20, 0.75f);
    vp = v2;
    qcopy(vp, v1);
    qcopy(v3, g->motion.velocity.f);
    vec_scale_to_length(v3, v3, 0.55f);
    FastVecAdd(v3, v3, g->motion.velocity.f);
    v3[2] = f20;
    FastVecAdd(vp, v1, v3);
    if (!coll_line(v1, vp, 2, 0, 0))
        goto no_wall;
    h = &rilgar_coll_hit_r;
    if (h->moby != 0)
        goto no_wall;
    if (h->unk1C == 0)
        goto no_wall;
    if (!(1.2217305f < fast_atan2(h->normal.f[2], vector_length_xy(h->normal.f))))
        goto no_wall;
    g->wall_hit_yaw = FastAddRots(fast_atan2(h->normal.f[0], h->normal.f[1]), 3.1415927f);
    if (!(FastDiffRots(fast_atan2(g->motion.velocity.f[0], g->motion.velocity.f[1]), g->wall_hit_yaw) < 0.7853982f))
        goto no_wall;
    if (g->ground_distance < 1.0f) {
        Hero_TryMoveStateL05(HERO_STATE_HOVERBOARD_WALL_HIT, 1);
        return 1;
    }
    Hero_TryMoveStateL05(HERO_STATE_HOVERBOARD_CRASH, 1);
    return 1;

    /* Hit something with the board, or fell too low. */
no_wall:
    if (g_hero.wall_hit != 0) {
        f20 = vector_length_xy(g_hero.motion.displacement.f);
        if (f20 < vector_length_xy(g_hero.motion.velocity.f) * 0.25f) {
            Hero_TryMoveStateL05(HERO_STATE_HOVERBOARD_CRASH, 1);
            return 1;
        }
    }
    ee = g_current_level_index_r;
    if (ee == LEVEL_RILGAR) {
        if (g_hero.motion.pos.f[2] < 61.4f) {
            g_hero.board_floor_z = 61.4f;
            Hero_TryMoveStateL05(HERO_STATE_HOVERBOARD_SPLASH, 1);
            return 1;
        }
    }
    if (ee == LEVEL_KALEBO3) {
        if (g_hero.motion.pos.f[2] < 76.0f) {
            g_hero.board_floor_z = 76.0f;
            Hero_TryMoveStateL05(HERO_STATE_HOVERBOARD_SPLASH, 1);
            return 1;
        }
        if (g_hero.on_slip_ground != 0) {
            if (g_hero.ground_distance < 0.1f) {
                Hero_TryMoveStateL05(HERO_STATE_HOVERBOARD_CRASH, 1);
                return 1;
            }
        }
    }
    if (g_hero.frames_off_ground.s != 0)
        goto landing;
    pp = g_hero.race_path;
    if (pp == 0)
        goto on_track;
    vp = g_hero.motion.pos.f;
    r16 = select_point_index_by_distance(vp, pp, 0.0f);
    r4 = offset_path_index(g_hero.race_path, r16, -1, 1);
    g_hero.wrong_way_path_point = r16;
    if (g_current_level_index_r != LEVEL_RILGAR)
        goto on_track;
    pts = g_hero.race_path;
    f1 = ((LevelPath *)((char *)pts + (r16 << 4)))->points[0].z;
    f0 = ((LevelPath *)((char *)pts + (r4 << 4)))->points[0].z;
    if (f1 < f0)
        f20 = f1;
    else
        f20 = f0;
    f2 = vec_distance_xy(vp, &pts->points[r16]);
    if (0.5f < f20 - g_hero.motion.pos.f[2]) {
        if (4.0f < f2) {
            Hero_TryMoveStateL05(HERO_STATE_HOVERBOARD_CRASH, 1);
            return 1;
        }
    }

    /* Off a ramp without a jump: the pose for the air. */
on_track:
    if (g_hero.frames_off_ground.s != 0)
        goto landing;
    if (g_hero.hoverboard_airborne == 0)
        goto landing;
    if (g_hero.board_jump_frames != 0)
        goto landing;
    m = g_hero.moby;
    if (m->prev_seq != HERO_ANIM_BOARD_AIR && m->prev_seq != HERO_ANIM_BOARD_AIR_ARMED)
        goto landing;
    if (m->prev_frame < 13) {
        int r = select_hero_hoverboard_animation_variant();
        int t = scale_ticks(7);
        set_hero_animation(r, 14, (float)t);
    }

    /* The landing. */
landing:
    ok = (g_hero.frames_off_ground.s == 0);
    if (g_hero.wall_hit != 0) {
        if (absolute_float(g_hero.wall_contact_point.f[2] - g_hero.ground_z.f) < 0.05f)
            ok = 1;
    }
    if (ok == 0)
        return 0;
    if (g_hero.board_jump_frames == 0)
        return 0;
    if (!(g_hero.motion.velocity.f[2] < 0.0f))
        return 0;
    f20 = 1.0471976f;
    if (f20 < absolute_float(g_hero.motion.rot.f[1])) {
        Hero_TryMoveStateL05(HERO_STATE_HOVERBOARD_CRASH, 1);
        return 1;
    }
    if (f20 < absolute_float(g_hero.motion.rot.f[0])) {
        Hero_TryMoveStateL05(HERO_STATE_HOVERBOARD_CRASH, 1);
        return 1;
    }
    if (1.3962634f < FastDiffRots(g_hero.motion.rot.f[2], g_hero.board_air_yaw)) {
        Hero_TryMoveStateL05(HERO_STATE_HOVERBOARD_CRASH, 1);
        return 1;
    }
    if (g_hero.moby->prev_seq >= HERO_ANIM_BOARD_TRICK_1 && g_hero.moby->prev_seq <= HERO_ANIM_BOARD_TRICK_4) {
        if (g_hero.anim_frame < (float)((int *)&hoverboard_trick_min_frames)[g_hero.air_pose_index]) {
            Hero_TryMoveStateL05(HERO_STATE_HOVERBOARD_CRASH, 1);
            return 1;
        }
    }

    if (gSpecialItems[SPECIAL_ITEM_ZOOMERATOR] != 0) {
        if (g_current_level_index_r == LEVEL_RILGAR && g_hero.trick_count == 4 && g_hero.trick_most_turns >= 4) {
            unsigned char *skill_points = (unsigned char *)gSkillPoints;
            if (skill_points[7] == 0) {
                skill_points[7] = 1;
                allocate_voice_for_bank_entry(1, 0, 0);
                queue_dialogue_message(TEXT_GOT_SKILL_POINT, -1);
            }
        }
        g_hero.trick_score = 0;
    }

    if (g_hero.state.current == HERO_STATE_HOVERBOARD_JUMP) {
        Hero_TryMoveStateL05(HERO_STATE_HOVERBOARD, 0);
        ee = (int)g_hero.moby;
        if (((Moby *)ee)->prev_seq != HERO_ANIM_BOARD_AIR && ((Moby *)ee)->prev_seq != HERO_ANIM_BOARD_AIR_ARMED) {
            int r = select_hero_hoverboard_animation_variant();
            int t = scale_ticks(7);
            set_hero_animation(r, 14, (float)t);
        }
        return 1;
    }
    c = g_hero.moby->prev_seq;
    if (c != HERO_ANIM_BOARD_AIR && c != HERO_ANIM_BOARD_AIR_ARMED) {
        int r = select_hero_hoverboard_animation_variant();
        int t = scale_ticks(7);
        set_hero_animation(r, 14, (float)t);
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
        if ((unsigned)(g->state.control_mode - HERO_MODE_HOVERBOARD_21) < 2) {
            g->linked_moby = board;
            g->linked_anims = hero_hoverboard_animation_link_table;
        }
    }
}
