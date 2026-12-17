/* The JP version. The shared one, in src/overlays/shared/follow_camera.c, says what it does.
   JP uses a turn blend weight of 0.7 where the others use 0.75. */
void follow_camera_setup(Camera *m) {
    FollowCameraTarget *a;
    FollowCameraOrbit *b;
    FollowCameraState *c;
    FollowCameraState *e;
    FollowCameraView *f;
    FollowCameraState *d;
    FollowCameraCollision *g;
    char *q1;
    char *q2;
    char *q3;
    FollowCameraUnused2 *p240;
    int r;
    float t;
    float v0[4];
    float v1[4];

    D_L00_00161E5C_2E8210 = 0;
    D_L00_00161E60_2E8210 = 0;
    a = &((FollowCameraState *)m->state_buf)->target;
    qcopy(&a->pos, gHeroPos_r);
    a->look_height = 1.5f;
    a->moby = (struct Moby *)g_hero_r.moby;
    a->mode = 0;
    a->sliding = 0;
    a->side_damping = 0.2f;
    a->side_stiffness = D_L00_00161D70_2E8210;
    a->up_stiffness = D_L00_00161D70_2E8210;
    a->up_damping = 0.2f;
    a->look_height_stiffness = 0.005f;
    a->blend_frames = 0;
    a->slide_frames = 0;
    CLEAR_BITS(a->look_height_goal);
    a->look_height_set = 0;
    CLEAR_BITS(a->look_height_vel);

    b = &((FollowCameraState *)m->state_buf)->orbit;
    b->distance = 4.64f;
    b->distance_stiffness = 0.003f;
    b->height_stiffness = 0.003f;
    b->height = 2.0f;
    b->rest_distance = 4.64f;
    CLEAR_BITS(b->yaw_step);
    CLEAR_BITS(b->pitch_step);
    CLEAR_BITS(b->dist_vel);
    CLEAR_BITS(b->yaw_vel);
    CLEAR_BITS(b->pitch_vel);
    b->distance_set = 0;
    b->height_set = 0;
    CLEAR_BITS(b->distance_vel);
    CLEAR_BITS(b->height_vel);

    c = (FollowCameraState *)m->state_buf;
    c->keep_orbit = 1;
    c->turn_frames = 0;
    c->turn_fade_frames = 0;
    c->turn_rise_frames = 0;
    follow_cam_turn_blend_weight_r = 0.7f;

    e = (FollowCameraState *)m->state_buf;
    e->view.blend_frames = 0;
    f = &e->view;
    CLEAR_BITS(f->height_vel);
    CLEAR_BITS(f->look_height_vel);
    f->pitch_down = 0;
    CLEAR_BITS(f->tilt);
    CLEAR_BITS(f->tilt_vel);

    q1 = (char *)m->state_buf;
    ((FollowCameraState *)q1)->unk190.unk00 = 0;
    q1 = (char *)&((FollowCameraState *)q1)->unk190;
    ((FollowCameraUnused *)q1)->unk08 = 0.005f;
    ((FollowCameraUnused *)q1)->unk0C = 0.2f;
    ((FollowCameraUnused *)q1)->unk10 = 0.15707964f;
    ((FollowCameraUnused *)q1)->unk04 = 0;
    ((FollowCameraUnused *)q1)->unk14 = 14.2857f;

    q2 = (char *)m->state_buf;
    CLEAR_BITS(((FollowCameraState *)q2)->turn.yaw);
    q2 = (char *)&((FollowCameraState *)q2)->turn;
    ((FollowCameraTurn *)q2)->yaw_speed = follow_cam_setting_value_r2;
    ((FollowCameraTurn *)q2)->unk18 = 0.5235988f;
    CLEAR_BITS(((FollowCameraTurn *)q2)->pitch);
    CLEAR_BITS(((FollowCameraTurn *)q2)->yaw_vel);
    CLEAR_BITS(((FollowCameraTurn *)q2)->pitch_vel);
    ((FollowCameraTurn *)q2)->flags = 0;
    CLEAR_BITS(((FollowCameraTurn *)q2)->auto_yaw);
    CLEAR_BITS(((FollowCameraTurn *)q2)->carry_yaw);
    CLEAR_BITS(((FollowCameraTurn *)q2)->auto_pitch);

    q3 = (char *)m->state_buf;
    ((FollowCameraState *)q3)->control.volume = 0;
    q3 = (char *)&((FollowCameraState *)q3)->control;
    ((FollowCameraControl *)q3)->mode = 0;
    ((FollowCameraControl *)q3)->pull_back_frames = 0;
    ((FollowCameraControl *)q3)->no_pull_back = 0;
    ((FollowCameraControl *)q3)->pull_back = b->distance;
    ((FollowCameraControl *)q3)->pull_back_goal = D_L00_00161DEC_2E8210;

    d = (FollowCameraState *)m->state_buf;
    r = scale_ticks(2000);
    g = &d->collision;
    g->pull_in = 0.0f;
    g->let_out = 0;
    g->unk36 = 0;
    g->surface = 0;
    g->blocked_frames = 0;
    g->pull_in_frames = r;
    g->probe_scale = D_L00_00161DAC_2E8210;
    g->step_growth = D_L00_00161DB4_2E8210;
    g->steps = D_L00_00161DB0_2E8210;
    g->mask = gCamSphereMaskBaseLvl_r2;
    clear_u64_value(d->collision.unk10);

    p240 = &((FollowCameraState *)m->state_buf)->unk240;
    p240->unk28 = 0;
    p240->unk24 = 0;
    qcopy(p240->unk00, gHeroPos_r);
    qcopy(p240->unk10, gHeroPos_r);

    if (m->handoff_state == 2) {
        reset_follow_camera_state_from_position_r(m);
        qcopy(m->type_data, m->basis);
        if (camera_cross_axis_ptr->id == 7 && g_hero_r.frames_off_ground.s == 0) {
            e->view.blend_frames = 0;
        } else {
            f->blend_frames = scale_ticks(D_L00_00161DF4_2E8210);
        }
    } else {
        follow_camera_reset_r(m);
        rebuild_follow_camera_pose_r(1);
    }
    FastVecSub(&b->offset, &m->pos, &a->origin);
    qcopy(&b->eased_offset, &b->offset);
    qcopy(&c->eye, &m->pos);
    qcopy(&g->eye, &m->pos);
    FastVecScale(v0, hero_gravity_dir_r, FastVecDot(&b->offset, hero_gravity_dir_r));
    FastVecSub(v1, &b->offset, v0);
    t = b->distance - FastVecLength(v1);
    g->pull_in = t;
    if (t < -0.1f) {
        g->let_out = 1;
    }
    f->height = b->height;
    f->look_height = a->look_height;
    m->transition_state = CAMERA_TRANSITION_NONE;
}
