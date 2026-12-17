/* The PAL v1.00 version. The shared one, in src/overlays/shared/visibomb_and_pyrocitor.c, says what it does. */
void visibomb_update(Moby *m) {
    VisibombVars *vars;
    struct Hero *hero;
    PadState *pad;
    CameraSystem *camera;
    float launch[4];
    float offset[4];
    float yaw, pitch;

    if (m == 0)
        return;
    vars = (VisibombVars *)m->pvars;
    fast_dec_timer(vars);
    hero = &g_hero;
    pad = &g_controller_state;
    if ((pad->pressed & hero->items[0].button_mask) != 0 && vars->cooldown == 0 && vars->missile == 0 &&
        hero->item_use_locked == 0) {
        int mode = hero->state.control_mode;
        if (mode != HERO_MODE_HURT && mode != HERO_MODE_FALL && mode != HERO_MODE_LEDGE && mode != HERO_MODE_JUMP &&
            mode != HERO_MODE_LAND && mode != HERO_MODE_ATTACK && mode != 16 && mode != HERO_MODE_GRAPPLE_SWING &&
            mode != HERO_MODE_NO_CONTROL && mode != HERO_MODE_PUSHBACK && mode != 11 && mode < HERO_MODE_GRAPPLE) {
            int state = hero->state.current;
            if (state != HERO_STATE_STAND_STILL && state != HERO_STATE_APPROACH_TARGET_POSE) {
                Camera *current;
                camera = &gCameraLvl;
                current = camera->current;
                if (current == 0 || current->id != CAMERA_ID_POSE) {
                    if (hero->grounded_frames != 0) {
                        Moby *ground = (Moby *)hero->ground_moby;
                        if (ground == 0 || (ground->oclass != MOBY_CLASS_TELEPORTER_318 &&
                                            ground->oclass != MOBY_CLASS_TELEPORTER_1135)) {
                            if (use_ammo(-1, 1) != 0) {
                                pitch = 0;
                                yaw = hero->held_pose_rot.f[2];
                                if (hero->state.current == HERO_STATE_LOOK &&
                                    (hero->moby->flags & MOBY_HIDDEN)) { /* In first person it starts at the eye. */
                                    Vec4 *forward = camera->matrix;
                                    yaw = fast_atan2(camera->matrix[0].f[0], camera->matrix[0].f[1]);
                                    pitch = -fast_atan2(vector_length_xy(forward), camera->matrix[0].f[2]);
                                    vec_scale_to_length(launch, forward, 0.3f);
                                    vec_scale_to_length(offset, &camera->matrix[2], -0.35f);
                                    FastVecAdd(launch, launch, offset);
                                    FastVecAdd(launch, launch, &camera->pos);
                                } else {
                                    struct Hero *hero2 = &g_hero;
                                    if (hero2->item_near_wall == 1) {
                                        pitch = fast_atan2(vector_length_xy(&m->rot_row1), m->rot_row1.z);
                                        BuildSphericalOffset(launch, 0.6f, yaw, -pitch);
                                        FastVecAdd(launch, launch, &m->pos);
                                    } else {
                                        BuildSphericalOffset(launch, 0.6f, yaw, -pitch);
                                        FastVecAdd(launch, launch, &m->pos);
                                    }
                                }
                                if (m->next_seq != 3)
                                    MobyBlendAnimation(m, 3, 0, 0);
                                jet_camera_mode();
                                vars->missile = spawn_visibomb_missile(m, (Vec4 *)launch, yaw, pitch);
                                {
                                    MoveUsage *usage = (MoveUsage *)VIA_BASE(item_usage);
                                    COUNT_USE(usage[ITEM_VISIBOMB]);
                                    vars->cooldown = scale_ticks(60);
                                }
                            } else if ((pad->pressed & hero->items[0].button_mask) != 0) {
                                Moby_PlaySound(0, 0, (int)m);
                            }
                        }
                    }
                }
            }
        }
    }
    if ((m->anim_flags & MOBY_ANIM_LOOPED) != 0 && m->next_seq != 1)
        MobyBlendAnimation(m, 1, 0, 0);
    m->flags |= MOBY_NO_BOUNDS;
}
