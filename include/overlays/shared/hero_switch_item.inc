/* Changes the item of slot i when something asks for it. The order: the Wrench (Square, or forced), the last weapon
   (Circle), what the place needs (Magneboots on magnet ground, Grindboots on a rail, the O2 Mask and Hydro-Pack in
   water), the old item back after that, the Hologuise, and then pending_item, which the menus set. In saved_item and
   pending_item ITEM_TAKE_OFF stands for an empty slot. The old moby is put away first; hero_update_items does the
   rest. In a race the rocket launcher stays in hand while there are rockets. The body of hero_switch_item, for every
   level: see hero_features.h. */
    int changed;
    int puts_on_mask;       /* the O2 Mask goes on by itself: chosen_items does not change */
    int puts_on_hydro_pack; /* the same for the Hydro-Pack */
    unsigned char st;

    if (i == 0) {
        int v;
        Hero *g = &g_hero;
        v = g->items[0].item_id;
        if (v != ITEM_WRENCH && v != ITEM_RYNO && v != ITEM_SUCK_CANNON &&
            g->items[0].switch_lock == HERO_SWITCH_LOCKED) {
            g->items[0].switch_lock = HERO_SWITCH_FREE;
        }
    }
    if (i == 0) {
        Hero *g = &g_hero;
        if (g->item_select_blocked != 0 && g->items[0].item_id != ITEM_WRENCH) {
#if HERO_HAS_HOVERBOARD
            if (g->state.control_mode != HERO_MODE_HOVERBOARD || g->race_ammo == 0)
#endif
                g->force_wrench = 1;
        }
    }
#if HERO_HAS_HOVERBOARD
    {
        Hero *g = &g_hero;
        if (g->items[0].item_id == ITEM_DEVASTATOR_36 && g->state.control_mode != HERO_MODE_HOVERBOARD) {
            g->force_wrench = 1;
        }
    }
#endif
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
            if (g->force_wrench == 0 || g->items[0].item_id == ITEM_WRENCH) {
                g->force_wrench = 0;
                return;
            }
        }
    }
    changed = 0;
    {
        if ((g_controller_state.pressed & PAD_SQUARE) || g_hero.force_wrench != 0) {
            if (i == 0) {
                int v;
                Hero *g = &g_hero;
                v = g->items[0].item_id;
                if (v != ITEM_WRENCH) {
                    if (g->force_wrench != 0 && v != 0 && v != ITEM_HOLOGUISE) {
                        g->saved_item[0] = v;
                    }
                    g_hero.selected_item[i] = ITEM_WRENCH;
                    changed = 1;
                }
            }
        }
    }
    if (i == 0) {
        if (g_controller_state.pressed & PAD_CIRCLE) {
            Hero *g = &g_hero;
            if (g->item_select_blocked == 0) {
                if (g->items[0].item_id != chosen_item_ids[0] && chosen_item_ids[0] != 0) {
                    g->selected_item[0] = chosen_item_ids[0];
                    changed = 1;
                }
            }
        }
    }
    if (i == 1) {
        Hero *g;
        if (is_hero_in_water_or_dying() || g_hero.state.current == HERO_STATE_WATER_JUMP) {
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
            if (chosen_item_ids[1] != ITEM_GRINDBOOTS || ITEM_SLOT(g, i).item_id == 0) {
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
            if (chosen_item_ids[1] != ITEM_MAGNEBOOTS || ITEM_SLOT(g, i).item_id == 0) {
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
    puts_on_mask = 0;
    if (i == 2) {
        Hero *g = &g_hero;
        Hero *h;
        Hero *h2;
        if (g->state.control_mode == HERO_MODE_SWIM || g->state.current == HERO_STATE_SWIM_HURT ||
            g->state.current == HERO_STATE_DROWN || g->state.current == HERO_STATE_DYING_UNDERWATER ||
            g->vent_updraft != 0) {
            if (chosen_item_ids[i] != ITEM_O2_MASK || (h2 = &g_hero, ITEM_SLOT(h2, i).item_id == 0)) {
                h = &g_hero;
                if (ITEM_SLOT(h, i).item_id != ITEM_O2_MASK && h->selected_item[i] != ITEM_O2_MASK &&
                    item_available[ITEM_O2_MASK] != 0) {
                    int v;
                    h->pending_item[i] = ITEM_O2_MASK;
                    puts_on_mask = 1;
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
    puts_on_hydro_pack = 0;
    if (i == 3) {
        Hero *g;
        if (is_hero_in_water_or_dying() || g_hero.state.current == HERO_STATE_WATER_JUMP) {
            if (chosen_item_ids[3] != ITEM_HYDRO_PACK) {
                int v;
                g = &g_hero;
                v = g->items[3].item_id;
                if (v != ITEM_HYDRO_PACK && item_available[ITEM_HYDRO_PACK] != 0) {
                    g->saved_item[3] = v;
                    puts_on_hydro_pack = 1;
                    g->pending_item[3] = ITEM_HYDRO_PACK;
                }
            }
        } else if (g_hero.items[3].item_id == ITEM_HYDRO_PACK && g_hero.saved_item[3] != 0) {
            g_hero.restore_item[3] = 1;
        }
        if (g_hero.state.current == HERO_STATE_PACK_GLIDE && chosen_item_ids[i] == ITEM_HYDRO_PACK) {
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
                chosen_item_ids[i] = w;
                g->selected_item[i] = w;
                if (i == 0) {
                    item_defs[g->selected_item[0]].unk_20 = 32;
                }
                changed = 1;
            }
        }
    }
    {
        Hero *g = &g_hero;
        int *s;
        int *sb;
        if (g->refill_drones != 0) {
            replenish_hero_drones();
            g->pending_item[i] = 0;
        }
        sb = g->pending_item;
        s = sb + i;
        if (*s == ITEM_HOLOGUISE) {
            if (Hero_CanUseGadget()) {
                int v;
                if (g->vehicle_toggle_timer == 0) {
                    play_hero_sound(24, 0);
                    g->vehicle_toggle_timer = 18;
                    g->scale_sequence_step = 1;
                }
                changed = 1;
                g->selected_item[i] = *s;
                v = chosen_item_ids[i];
                chosen_item_ids[i] = *s;
                quick_swap_item = v;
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
                    chosen_item_ids[i] = 0;
                } else {
                    Hero *h;
                    int u;
                    if (i == 0 && g->pending_item[0] != ITEM_DEVASTATOR_36 && g->items[0].item_id != ITEM_WRENCH) {
                        quick_swap_item = chosen_item_ids[0];
                    }
                    h = &g_hero;
                    u = h->pending_item[i];
                    h->selected_item[i] = u;
                    if (u != ITEM_DEVASTATOR_36 && (puts_on_mask == 0 || u != ITEM_O2_MASK) &&
                        (puts_on_hydro_pack == 0 || u != ITEM_HYDRO_PACK)) {
                        chosen_item_ids[i] = u;
                    }
                    if (i == 0) {
                        Hero *k = &g_hero;
                        item_defs[k->selected_item[0]].unk_20 = 32;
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
        if (st == HERO_SWITCH_LOCKED) {
            changed = 0;
        }
        if (st == HERO_SWITCH_WAITS && ((Hero *)s)->items[0].timer == 0) {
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
                wrench_in_hand = 1;
            } else {
                wrench_in_hand = 0;
            }
        }
        if (i == 3) {
            if (g_hero.items[3].item_id == ITEM_THRUSTER_PACK) {
                thruster_pack_chosen = 1;
            } else {
                thruster_pack_chosen = 0;
            }
        }
        {
            Hero *k = &g_hero;
            char *s = (char *)k + i * sizeof(HeroItemSlot);
            ((Hero *)s)->items[0].thrown = 0;
            k->pending_item[i] = 0;
            k->force_wrench = 0;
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
