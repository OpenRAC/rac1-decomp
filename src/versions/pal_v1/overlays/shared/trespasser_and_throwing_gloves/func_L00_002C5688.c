/* The PAL v1.00 version. The shared one, in src/overlays/shared/trespasser_and_throwing_gloves.c, says what it does. */
void decoy_update(Moby *m) {
    int gold = hero_globals_base[6]; /* KEPT: gold_weapon_purchased[ITEM_DECOY_GLOVE] */
    DecoyVars *vars = (DecoyVars *)m->pvars;
    Moby *other;
    HitMessage *message;
    Moby *ground;
    float pos[4] __attribute__((aligned(16)));
    float away[4] __attribute__((aligned(16)));
    float normal[4] __attribute__((aligned(16)));
    float turned[4] __attribute__((aligned(16)));
    float length, angle, rate, gold_factor, damage;
    int i, hits;
    short *entry;

    if (m->oclass == MOBY_CLASS_DECOY)
        gold = 0;
    gold_factor = IntToFloat(gold);
    if (OUT_OF_LEVEL(m->pos)) {
        REMOVE_DECOY(m)
        return;
    }
    {
        if ((g_hero.items[0].moby == 0 || g_hero.items[0].moby->oclass != MOBY_CLASS_DECOY_GLOVE) &&
            m->state == DECOY_IN_HAND) {
            REMOVE_DECOY(m)
            return;
        }
    }
    {
        if (g_hero.vehicle_mode != 0 && m->state == DECOY_IN_HAND) {
            REMOVE_DECOY(m)
            return;
        }
    }
    vars->age = vars->age + 1;
    if (g_hero.hide_hero != 0 && m->state < DECOY_FLIES)
        m->flags = m->flags | MOBY_HIDDEN | MOBY_NO_ANIM;
    else
        m->flags = m->flags & ~(MOBY_HIDDEN | MOBY_NO_ANIM);
    if (vars->owner->oclass == MOBY_CLASS_DECOY_GLOVE && vars->released == 0 && FastVecLength(&vars->velocity) > 0.0f) {
        ground = g_hero.ground_moby;
        if (ground == 0 || get_moby_pvars_link(ground) == 0) {
            predict_thrown_moby_landing(vars, m, PREDICT_ANY);
        } else if (predict_thrown_moby_landing(vars, m, PREDICT_MOVING_GROUND) == 0) {
            predict_thrown_moby_landing(vars, m, PREDICT_HIDE_ON_MOVING_GROUND);
        }
    }
    switch (m->state) {
        case DECOY_STARTS:
            m->state = DECOY_IN_HAND;
            vars->timer = 0;
            m->collision_disable = -1;
            vars->hit_timer = 0;
            vars->hit_once = 0;
            break;
        case DECOY_IN_HAND:
            vars->timer = 0;
            {
                Moby *glove = vars->owner;
                if (glove != 0 && (glove->state & 0xF0) != 0xF0 && (glove = g_hero.items[0].moby) != 0 &&
                    glove->oclass == MOBY_CLASS_DECOY_GLOVE)
                    return;
            }
            REMOVE_DECOY(m)
            return;
        case DECOY_FLIES:
            if (m->scale < m->pclass->scale)
                m->scale = m->scale + frame_scale * 0.02f;
            qcopy(pos, &m->pos);
            vars->velocity.f[2] = vars->velocity.f[2] - g_frame_time_sq * DECOY_GRAVITY;
            for (i = 1; i <= decoy_list[0]; i++) {
                entry = decoy_list + i;
                other = moby_array_start + *entry;
                if (other != m && other->state > DECOY_IN_HAND && other != 0 && other->state != 254 &&
                    other->state != 253) {
                    FastVecSub(away, &m->pos, &other->pos);
                    away[2] = 0.0f;
                    {
                        float d = FastVecLength(away);
                        if (d < 1.8f) {
                            FastVecScale(away, away, (1.8f - d) * 0.015f);
                            FastVecAdd(&vars->velocity, &vars->velocity, away);
                        }
                    }
                }
            }
            if (g_hero.state.current == HERO_STATE_LOOK_RELEASE_WAIT)
                g_hero.moby->collision = 0;
            hits = MoveMobyWithCollision_i(m, &vars->velocity, 0.2f, 0.2f, 0.0f, 0);
            if (hits & 1) {
                qcopy(away, &m->pos);
                away[2] = away[2] + 0.2f;
                if (coll_sphere(0.23f, away, 0, m) != 0) {
                    if (vars->velocity.f[2] < 0.0f) {
                        FastVecSub(normal, &m->pos, &g_hero.motion.pos);
                        normal[2] = 0.0f;
                        {
                            float d = FastVecLength(normal);
                            if (d < 1.8f) {
                                FastVecScale(normal, normal, (1.8f - d) * 0.015f);
                                FastVecAdd(&vars->velocity, &vars->velocity, normal);
                            }
                        }
                    }
                    reflect_vector(&vars->velocity, &vars->velocity, &coll_hit_result.normal);
                    if (HIT_MOBY != 0 && coll_hit_result.unk1C <= 0)
                        FastVecScale(&vars->velocity, &vars->velocity, 1.05f);
                    else
                        FastVecScale(&vars->velocity, &vars->velocity, 0.2f);
                    length = FastVecLength(&vars->velocity);
                    if (length < frame_scale * 0.01f ||
                        (g_hero.ground_moby != 0 && get_moby_pvars_link(g_hero.ground_moby) != 0 &&
                         FastVecLength(&vars->velocity) <
                             frame_scale * 0.01f + FastVecLength(&g_hero.motion.displacement))) {
                        angle = fast_atan2(coll_hit_result.normal.f[2], vector_length_xy(&coll_hit_result.normal));
                        if (angle < DEG(35)) {
                            int rest_ticks = (unsigned short)vars->timer + 1;
                            vars->timer = rest_ticks;
                            if (HIT_MOBY == 0 || coll_hit_result.unk1C > 0 || (short)rest_ticks > scale_ticks(240)) {
                                BLEND_TO(m, 1, 10)
                                m->collision = m->pclass->collision;
                                m->collision_disable = 0;
                                qzero(&vars->velocity);
                                m->state = DECOY_STANDS;
                                vars->timer = (short)scale_ticks(600);
                                m->pos.z = coll_hit_result.point.f[2];
                                qcopy(normal, &coll_hit_result.normal);
                                {
                                    float cos, sin;
                                    cos = FastCos(m->rot.z);
                                    sin = FastSin(m->rot.z);
                                    turned[0] = normal[0] * cos + normal[1] * sin;
                                }
                                {
                                    float cos, sin;
                                    cos = FastCos(m->rot.z);
                                    sin = FastSin(m->rot.z);
                                    turned[1] = normal[1] * cos - normal[0] * sin;
                                    turned[2] = normal[2];
                                    vars->pitch = -fast_atan2(
                                        square_root(turned[0] * turned[0] + turned[2] * turned[2]), turned[1]);
                                    vars->yaw = fast_atan2(turned[2], turned[0]);
                                }
                                rate = 0.1f;
                                m->rot.x =
                                    FastAddRots(m->rot.x, FastSubRots(vars->pitch, m->rot.x) * (frame_scale * rate));
                                m->rot.y =
                                    FastAddRots(m->rot.y, FastSubRots(vars->yaw, m->rot.y) * (frame_scale * rate));
                            }
                        }
                    }
                    destroy_decoy_on_selected_materials(m);
                    if (fast_subtract_rotations_cf(&vars->sound_timer) != 0) {
                        Moby_PlaySound(0, 0, m);
                        vars->sound_timer = (unsigned char)scale_ticks(20);
                    } else {
                        add_random_offset_to_vector_xyz_v(g_frame_time, &vars->velocity);
                    }
                }
            }
            if (g_hero.state.current == HERO_STATE_LOOK_RELEASE_WAIT) {
                Moby *hero_moby = g_hero.moby;
                hero_moby->collision = hero_moby->pclass->collision;
            }
            break;
        case DECOY_STANDS:
        case DECOY_AT_WALL:
            message = (HitMessage *)MobyGetHitMessage(m, HIT_DECOY_MASK, 0);
            m->rot.x = FastAddRots(m->rot.x, FastSubRots(vars->pitch, m->rot.x) * (frame_scale * 0.1f));
            m->rot.y = FastAddRots(m->rot.y, FastSubRots(vars->yaw, m->rot.y) * (frame_scale * 0.1f));
            update_decoy_proximity_motion(m);
            fast_dec_timer(&vars->attacker_timer);
            FastDecTimer(&vars->hit_timer);
            if (message != 0) {
                if ((s32)message->source != vars->attacker) {
                    vars->attacker = (s32)message->source;
                    vars->attacker_timer = scale_ticks(30);
                } else if (vars->attacker_timer <= 0) {
                    vars->attacker = (s32)message->source;
                    vars->attacker_timer = scale_ticks(30);
                } else
                    goto skip;
                {
                    if (vars->hit_timer == 0) {
                        if (*(u16 *)&message->kind == 0x101 /* KEPT: kind 1, strength 1 */ && vars->hit_timer == 0 &&
                            vars->hit_once == 0) {
                            vars->hit_timer = (short)scale_ticks(100);
                            vars->hit_once = 1;
                        } else {
                            vars->hit_once = 0;
                        }
                        Moby_PlaySound(0, 0, m);
                        damage = message->damage;
                        vars->fade.color[0] = 250;
                        vars->health = vars->health - damage;
                        RerollEffectCounter(m, vars);
                        if (vars->health < 0.0f) {
                            float a = frame_scale * 0.5f;
                            float b = frame_scale * 0.7f;
                            *(VecQuad *)away = 0;
                            away[0] = a;
                            away[2] = b;
                            away[1] = a;
                            *(VecQuad *)pos = *(VecQuad *)away;
                            add_random_offset_to_vector_xyz_v(a, pos);
                            spawn_explosion_v(m, pos, 0, 0.0f, 0.0f, 0, 0, 0, 4.0f, 3.0f, 9.0f, 2, 1.0f, 12.0f, 1, 1,
                                              -1, gold);
                            if (gold != 0) {
                                initialize_hit_descriptor(gold_factor + gold_factor, away, m, HIT_FROM_BLAST);
                                HIT->kind = 2;
                                HIT->strength = 1;
                                HIT->source_class = m->oclass;
                                coll_sphere_mobys(gold_factor * 3.0f, &m->pos, 16, m, away);
                            }
                            REMOVE_DECOY(m)
                            return;
                        }
                    }
                }
            }
        skip:
            m->hit_slot = 255;
            StepColorFade(m, vars);
            if ((m->anim_flags & 2) != 0) {
                BLEND_TO(m, 2, 10)
                m->anim_speed = random_float_between(0.7f, 1.05f);
            }
            if (m->state != DECOY_AT_WALL) {
                length = probe_ground_height(&m->pos, 0, 0.5f);
                if (length == 0.0f)
                    return;
                destroy_decoy_on_selected_materials(m);
                if (length + 0.02f < m->pos.z) {
                    vars->velocity.f[2] = vars->velocity.f[2] - g_frame_time_sq * 9.8f;
                    FastVecAdd(&m->pos, &m->pos, &vars->velocity);
                    length = probe_ground_height(&m->pos, 0, 0.5f);
                    if (m->pos.z < length) {
                        m->pos.z = length;
                        qzero(&vars->velocity);
                        qcopy(pos, &coll_hit_result.normal);
                        LEAN_WITH_SLOPE(vars, m, pos, away)
                    }
                } else {
                    qzero(&vars->velocity);
                }
                if (HIT_MOBY != 0)
                    RotateWithMoby(m, HIT_MOBY, &m->pos, &m->rot, &m->pos, &m->rot);
            } else {
                if (m->scale < m->pclass->scale)
                    m->scale = m->scale + frame_scale * 0.02f;
                if (FastDecTimer(&vars->timer) != 0) {
                    BLEND_TO(m, 0, 60)
                    moby_index_list_remove(m, decoy_list);
                    m->state = DECOY_FOLDS;
                }
            }
            break;
        case DECOY_FOLDS:
            length = probe_ground_height(&m->pos, 0, 0.5f);
            if (length != 0.0f && HIT_MOBY != 0)
                RotateWithMoby(m, HIT_MOBY, &m->pos, &m->rot, &m->pos, &m->rot);
            if ((m->anim_flags & 2) != 0)
                *(int *)&m->anim_speed = 0;
            if (FastDecTimer(&vars->timer) != 0 || (m->anim_flags & 2) != 0)
                m->state = DECOY_SHRINKS;
            break;
        case DECOY_SHRINKS:
            length = probe_ground_height(&m->pos, 0, 0.5f);
            if (length != 0.0f && HIT_MOBY != 0)
                RotateWithMoby(m, HIT_MOBY, &m->pos, &m->rot, &m->pos, &m->rot);
            m->scale = m->scale - m->scale * (frame_scale * 0.02f);
            if (!(m->scale < m->pclass->scale * 0.1f))
                return;
            DeleteMoby(m);
            break;
        case 7:
        default:
            m->state = DECOY_STARTS;
            break;
    }
}
