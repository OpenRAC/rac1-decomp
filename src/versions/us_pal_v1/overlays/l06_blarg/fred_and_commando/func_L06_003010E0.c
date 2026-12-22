/* The call of this version has one argument. */
#define containment_tube_break_v1(tube) (((void (*)(Moby *))containment_tube_break)(tube))
/* The US and PAL v1.00 version. The shared one, in src/overlays/l06_blarg/fred_and_commando.c, says what it does. */
void containment_tube_update(Moby *moby) {
    struct ContainmentTubeVars *vars = (struct ContainmentTubeVars *)moby->pvars;
    float pos[4], rot[4], tube_rot[4], hero_rot[4], offset[4];

    moby->scale = moby->pclass->scale * blarg_tube_scale;
    switch (moby->state) {
        case TUBE_SETUP:
            vars->is_whole = 1;
            moby->state = TUBE_WAITS;
            break;
        case TUBE_WAITS:
            /* A tube with a snapper waits for the sphere, an empty one does not. */
            if ((vars->energy_sphere < 0 || level_mobys_q[vars->energy_sphere].command == 0) && vars->contents != -1) {
                break;
            }
            if (vec_distance_xy(&moby->pos, VIA_BASE(hero_pos)) < 32.0f) {
                moby->state = TUBE_FADES;
                vars->timer = scale_ticks(30);
            } else {
                containment_tube_break_v1(moby);
                moby->state = TUBE_BROKE_FAR_AWAY;
            }
            break;
        case TUBE_FADES:
            if (fast_dec_timer(&vars->timer)) {
                moby->state = TUBE_IS_WATCHED;
                scripted_camera_sequence_active = 1;
                scripted_camera_sequence_mode = 18;
                {
                    int cuboid;
                    int base;
                    cuboid = vars->camera_cuboid;
                    cuboid <<= 7;
                    base = (int)blarg_cuboids;
                    qcopy(pos, &CUBOID_AT(cuboid + base)->pos);
                    qcopy(rot, &CUBOID_AT(cuboid + base)->rot);
                }
                pose_camera_start(pos, rot, POSE_CAMERA_SNAP, scale_ticks(300), 0);
                pose_camera_set_springs(0.001f, 1.0f, 1.0f, 0.001f, 1.0f, 1.0f);
                set_camera_position(pos);
                set_camera_rotation(rot);
                vars->camera_blend = 0.0f;
                /* The hero stands with his face to the tube. */
                blarg_cuboids[vars->stand_cuboid].rot.f[2] =
                    fast_atan2(moby->pos.x - blarg_cuboids[vars->stand_cuboid].pos.f[0],
                               moby->pos.y - blarg_cuboids[vars->stand_cuboid].pos.f[1]);
                place_hero(&blarg_cuboids[vars->stand_cuboid].pos, &blarg_cuboids[vars->stand_cuboid].rot,
                           HERO_STATE_STAND_STILL, 0);
            }
            if (vars->timer < blarg_tube_fade_ticks) {
                blarg_fade_level = 1.0f - IntToFloat(vars->timer) / (float)blarg_tube_fade_ticks;
            }
            break;
        case TUBE_IS_WATCHED:
            if (vars->timer < blarg_tube_fade_ticks) {
                vars->timer++;
                blarg_fade_level = 1.0f - IntToFloat(vars->timer) / (float)blarg_tube_fade_ticks;
            }
            if (vars->camera_blend >= 0.99999f) {
                moby->state = TUBE_DONE;
                HeroL06_TrySetMoveState(HERO_STATE_IDLE, 0);
                pose_camera_end(2);
                scripted_camera_sequence_active = 0;
            } else {
                /* This wakes the snapper. */
                if (vars->camera_blend >= 0.05f && vars->hero_cuboid >= 0) {
                    {
                        int cuboid;
                        int base;
                        cuboid = vars->hero_cuboid;
                        cuboid <<= 7;
                        base = (int)blarg_cuboids;
                        qcopy(&CUBOID_AT(cuboid + base)->pos, VIA_BASE(hero_pos));
                        CUBOID_AT(cuboid + base)->pos.f[2] -= 0.5f;
                    }
                    vars->hero_cuboid = -1;
                }
                /*
                 * The snapper has moved: it breaks the glass.
                 * BUG: an empty tube gets here too when the hero is near, and then reads the moby before the first one.
                 */
                if (vars->is_whole == 1 && vec_distance_xy(&moby->pos, &level_mobys_q[vars->contents].pos) > 0.1f) {
                    Moby_PlaySound(0, 0, (int)moby);
                    containment_tube_break_v1(moby);
                }
                ApproachWithVelocity(&vars->camera_blend, &vars->camera_blend_velocity, 1.0f, g_frame_time_sq,
                                     g_frame_time_sq, g_frame_time * 1.5f);
                /* The camera goes from the tube to 2 units behind the hero. rot is that place, hero_rot its angles. */
                {
                    int cuboid;
                    int base;
                    cuboid = vars->camera_cuboid;
                    cuboid <<= 7;
                    base = (int)blarg_cuboids;
                    qcopy(pos, &CUBOID_AT(cuboid + base)->pos);
                    qcopy(tube_rot, &CUBOID_AT(cuboid + base)->rot);
                }
                tube_rot[0] = blarg_tube_camera_pitch_deg * DEG_TO_RAD;
                qcopy(rot, VIA_BASE(hero_pos));
                qcopy(hero_rot, VIA_BASE(hero_motion_rotation_for_local_pivot));
                hero_rot[1] = tube_rot[1];
                vec_scale_to_length(offset, VIA_BASE(g_hero), -2.0f); /* the first row of his matrix: where he looks */
                FastVecAdd(rot, rot, offset);
                rot[2] += 0.85f;
                lerp_vector(pos, pos, rot, vars->camera_blend);
                lerp_vector(tube_rot, tube_rot, hero_rot, vars->camera_blend);
                set_camera_position(pos);
                set_camera_rotation(tube_rot);
            }
            break;
        case TUBE_BROKE_FAR_AWAY:
            if (vec_distance_xy(&moby->pos, VIA_BASE(hero_pos)) < 16.0f) {
                {
                    int cuboid;
                    int base;
                    cuboid = vars->hero_cuboid;
                    cuboid <<= 7;
                    base = (int)blarg_cuboids;
                    qcopy(&CUBOID_AT(cuboid + base)->pos, VIA_BASE(hero_pos));
                    CUBOID_AT(cuboid + base)->pos.f[2] -= 0.5f;
                }
                vars->hero_cuboid = -1;
                moby->state = TUBE_DONE;
            }
            break;
    }
    if (vars->is_whole != 0) {
        if (vars->variant != 0) {
            AddDrawCallback(draw_tube_glass, moby);
        } else {
            AddDrawCallback(draw_tube_glass_twin, moby);
        }
    } else {
        if (vars->variant != 0) {
            AddDrawCallback(draw_broken_tube_glass, moby);
        } else {
            AddDrawCallback(draw_broken_tube_glass_twin, moby);
        }
    }
}
