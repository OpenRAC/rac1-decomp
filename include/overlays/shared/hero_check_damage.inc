/* Takes the hit that is linked to the hero, if there is one and they can be hurt. With arg 0 it only counts the hit,
   takes the health of Giant Clank and says so. Else it starts the right hurt or dying state and pushes the hero away.
   Returns 1 when there was a hit, but 0 on a rail, where it only sets grind_hit. The body of hero_check_damage, for
   every level: see hero_features.h. */
    Moby *moby;
    HitMessage *hit;
    Moby *source;
    s32 push_marked;
    s32 state;
    f32 xy_speed, z_speed;
    Vec4 push;

    if (g_hero.state.control_mode == HERO_MODE_DYING) {
        return 0;
    }
    if (g_hero.state.control_mode == HERO_MODE_HURT) {
        return 0;
    }
    if (g_hero.state.current == HERO_STATE_RIDE) {
        return 0;
    }
    if (g_hero.invulnerable_frames != 0) {
        return 0;
    }
    if (level_game_mode != GAME_MODE_PLAY) {
        return 0;
    }
    g_hero.damage_source_moby = 0;
    moby = g_hero.moby;
    if (moby->hit_slot == MOBY_NO_HIT) {
        return 0;
    }
    hit = &moby_hits[moby->hit_slot];
    if (hit->target != (char *)moby) {
        return 0;
    }
#if HERO_HAS_GIANT_CLANK
    if (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
        if (!(hit->flags & 2)) {
            return 0;
        }
    } else
#endif
        if ((hit->flags ^ 1) & 1) {
        return 0;
    }
    /* The counters go up with arg 0 too, which else only asks. */
    level_hero_hit_counts[g_current_level_index]++;
    g_hero.damage_source_moby = (Moby *)hit->source;
    hero_hit_count++;
#if HERO_HAS_GRIND
    if (g_hero.state.control_mode == HERO_MODE_GRIND) {
        g_hero.grind_hit = 1;
        return 0;
    }
#endif
#if HERO_HAS_GIANT_CLANK
    if (g_hero.vehicle_mode == HERO_AS_GIANT_CLANK) {
        g_hero.vehicle_hp -= truncate_float_to_s32(hit->damage);
        if (g_hero.vehicle_hp < 0) {
            g_hero.vehicle_hp = 0;
        }
    }
#endif
    if (arg == 0) {
        return 1;
    }
    release_and_clear_hero_voice_slots();
    push_marked = 0;
    if (hit->has_push & 1) {
        qcopy(&push, &hit->push);
        if (hit->push.f[3] == HIT_PUSH_MARK) {
            push_marked = 1;
        }
    } else if (hit->source != 0) {
        FastVecSub(&push, &g_hero.motion.pos, &((Moby *)hit->source)->pos);
    } else {
        push.f[0] = FastCos(FastAddRots(g_hero.motion.rot.f[2], DEG(180)));
        push.f[1] = FastSin(FastAddRots(g_hero.motion.rot.f[2], DEG(180)));
        push.f[2] = 0.0f;
    }
    switch (g_hero.vehicle_mode) {
        case HERO_AS_RATCHET:
            source = g_hero.damage_source_moby;
            /* Class 655 below has no name yet. */
            if (source != 0 && (source->oclass == MOBY_CLASS_ELECTRIC_ARC_LIGHT ||
                                source->oclass == MOBY_CLASS_FLEET_TURRET_SHOT)) {
                state = HERO_STATE_ELECTRIC_DEATH;
            /* KEPT: the jumps to here; with a call in each place the code gets longer. */
            die:
                HeroEnterMoveState(state, 1);
                return 1;
            }
            if (g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
                HeroEnterMoveState(HERO_STATE_HOVERBOARD_CRASH, 1);
                g_hero.motion.resolved_velocity_z.f[2] = g_frame_time * 7.0f;
                return 1;
            }
#if HERO_HAS_SWIM
            if (g_hero.state.control_mode == HERO_MODE_WATER_SURFACE) {
                source = g_hero.damage_source_moby;
                if (source != 0 && source->oclass == 655) {
                    state = HERO_STATE_DYING_UNDERWATER;
                    goto die;
                }
                HeroEnterMoveState(HERO_STATE_WATER_SURFACE_HURT, 1);
            } else if (g_hero.state.control_mode == HERO_MODE_SWIM) {
                source = g_hero.damage_source_moby;
                if (source != 0 && source->oclass == 655) {
                    state = HERO_STATE_DYING_UNDERWATER;
                    goto die;
                }
                if (g_current_level_index == LEVEL_QUARTU || g_current_level_index == LEVEL_FLEET) {
                    source = g_hero.damage_source_moby;
                    if (source != 0 &&
                        (source->oclass == 655 || source->oclass == MOBY_CLASS_SPIDERBOT ||
                         source->oclass == MOBY_CLASS_SPINNING_BLADES)) {
                        play_hero_sound(28, 0);
                    }
                }
                HeroEnterMoveState(HERO_STATE_SWIM_HURT, 1);
            } else if (g_hero.state.control_mode == HERO_MODE_LEDGE) {
                source = g_hero.damage_source_moby;
                if (source != 0) {
                    state = HERO_STATE_DYING_UNDERWATER;
                    if (source->oclass == 655) {
                        goto die;
                    }
                }
                HeroEnterMoveState(HERO_STATE_HURT, 1);
            } else
#endif
            {
                HeroEnterMoveState(HERO_STATE_HURT, 1);
            }
            xy_speed = g_frame_time * 5.7f;
            z_speed = g_frame_time * 2.4f;
            if (g_hero.on_magnet_ground != 0) {
                xy_speed = 0.0f;
                z_speed = g_frame_time * 1.7f;
            }
            hero_knockback(&push, push_marked, xy_speed, z_speed);
            if (push_marked != 0 && hit->kind == HIT_KIND_4) {
                push.f[2] += push.f[2];
            }
            break;
#if HERO_HAS_CLANK
        case HERO_AS_CLANK:
            HeroEnterMoveState(HERO_STATE_CLANK_HURT, 1);
            hero_knockback(&push, push_marked, g_frame_time * 5.0f, g_frame_time * 3.0f);
            break;
#endif
#if HERO_HAS_GIANT_CLANK
        case HERO_AS_GIANT_CLANK:
            if ((hit->flags & 4) || g_hero.vehicle_hp <= 0) {
                HeroEnterMoveState(HERO_STATE_GIANT_CLANK_HURT, 1);
                remove_giant_clank_charged_blast();
                if (g_hero.air_frames.s == 0) {
                    hero_knockback(&push, push_marked, g_frame_time * 7.0f, g_frame_time * 3.5f);
                    break;
                }
            }
            clear_vector(&push);
            break;
#endif
        case HERO_AS_HOLOGUISE:
            HeroEnterMoveState(HERO_STATE_HOLOGUISE_HURT, 1);
            hero_knockback(&push, push_marked, g_frame_time * 5.0f, g_frame_time * 2.4f);
            break;
    }
    FastVecAdd(&g_hero.motion.velocity, &g_hero.motion.velocity, &push);
    FastVecAdd(&g_hero.motion.displacement, &g_hero.motion.displacement, &push);
    return 1;
