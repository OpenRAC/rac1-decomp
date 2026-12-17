/* The JP version. The shared one, in src/overlays/shared/follow_camera.c, says what it does.
   JP uses a turn blend weight of 0.7 where the others use 0.75. */
void follow_camera_apply_overrides(Camera *o) {
    FollowCameraControl *s;
    FollowCameraTarget *q;
    FollowCameraCollision *t;
    FollowCameraState *m;
    A_y *a;
    A_y *x;
    f32 v[4];
    f32 f, sum;
    s32 flag = 0;
    s32 n, i;
    s16 k;
    s32 *lp;
    u8 *e;

    s = &((FollowCameraState *)o->state_buf)->control;
    if (hero74.camera_id == HERO_CAMERA_LEDGE && s->mode != 333) {
        f = FastAddRots(hero74.ledge_normal_yaw, DEG(180));
        v[0] = FastCos(f);
        v[1] = FastSin(f);
        v[2] = 0.0f;
        set_follow_camera_angle_blend_from_direction(v, DEG(12), v[2]);
        follow_camera_start_slide();
    }
    if (hero74.state.control_mode == HERO_MODE_SWIM) {
        ((FollowCameraState *)o->state_buf)->target.look_height = 0.25f;
        follow_camera_set_height(0.5f, 0.003f);
    }
    if (hero74.state.control_mode == HERO_MODE_LAND) {
        flag = 1;
        {
            FollowCameraTarget *q5 = &((FollowCameraState *)o->state_buf)->target;
            if (hero74.vehicle_mode == HERO_AS_CLANK) {
                q5->look_height = 0.25f;
                follow_camera_set_height(1.5f, 0.003f);
            } else {
                q5->look_height = 0.25f;
                follow_camera_set_height(2.5f, 0.003f);
            }
        }
    }
    if (hero74.state.control_mode == 16)
        ((FollowCameraState *)o->state_buf)->target.look_height = 0.25f;
    if (hero74.vehicle_mode == HERO_AS_CLANK) {
        if (s->volume == 0) {
            q = &((FollowCameraState *)o->state_buf)->target;
            follow_camera_set_distance(3.0f, 0.003f, 1);
            if (flag == 0) {
                q->look_height = 1.0f;
                follow_camera_set_height(1.0f, 0.003f);
            }
        }
        ((FollowCameraState *)o->state_buf)->collision.step_growth = 0.6f;
    }
    if (hero74.vehicle_mode == HERO_AS_GIANT_CLANK) {
        if (s->mode < 2) {
            follow_camera_set_offset_scale(0, g68, 0.005f);
            follow_camera_set_distance(g6C, 0.003f, 1);
            follow_camera_set_height(g70, 0.003f);
        }
        set_follow_camera_flag_226();
        t = &((FollowCameraState *)o->state_buf)->collision;
        {
            f32 u = g78, w = g74;
            t->step_growth = u;
            t->probe_scale = w;
        }
    }
    if (hero74.item_anim_held != 0 && hero74.state.control_mode != HERO_MODE_GRIND) {
        set_follow_camera_orbit_clamp_mode(0);
        follow_camera_start_slide();
        follow_camera_set_lateral_spring(0.04f, 0.2f);
    }
    x = &player_camera_y[1];
    if (x->fn != 0)
        x->fn();
    a = &player_camera_y[0];
    if (a->p25C != 0 && s->mode < 2) {
        if ((s8)a->p25C[0x20] < 0) {
            a->p25C = 0;
        } else {
            if (0.3f <= absolute_float(D_0013C940_y.f100) || 0.3f <= absolute_float(D_0013C940_y.f104)) {
                a->i260 = 0;
            }
            x = &player_camera_y[0];
            x->i260++;
            if (scale_ticks(400) < x->i260)
                x->i260 = scale_ticks(400);
            f = IntToFloat(x->i260) / IntToFloat(scale_ticks(400));
            set_follow_camera_angle_blend_from_position((s32)(x->p25C + 0x10), f * DEG(12), 0.0f);
        }
    }
    s->mode = 0;
    n = coll_sphere_mobys(15.0f, &D_0013F3D0_y, 1, (void *)D_0013F3D0_y.i2000, 0);
    if (n > 0) {
        lp = (s32 *)coll_sphere_moby_hits;
        for (i = 0; i < n; lp++, i++) {
            e = get_moby_target_info_lvl(*lp);
            if (e != 0 && (f32)e[0xD] != 0.0f) {
                s->mode = 1;
                break;
            }
        }
    }
    if (hero74.state.current == HERO_STATE_THRUSTER_HOVER && (D_0013CAE0_y[0] & 3)) {
        set_follow_camera_orbit_clamp_mode(0);
        follow_camera_start_slide();
        follow_camera_set_lateral_spring(0.04f, 0.2f);
        {
            FollowCameraState *mm = (FollowCameraState *)o->state_buf;
            mm->turn_rise_frames = 0;
            mm->turn_frames = 0;
            mm->turn_fade_frames = 0;
        }
        return;
    }
    /* When the hero's heading changes fast, let the camera slide, and follow last frame's position less. */
    if (g64 == 0)
        return;
    m = (FollowCameraState *)o->state_buf;
    sum = 0.0f;
    {
        s32 j = 0, next;
        f32 *qq = v;
        char *gc = camera_view;
        f32 *gq = (f32 *)gc + 44;
        do {
            next = j + 1;
            *qq = FastDiffRots(gq[j - 1], gq[j]);
            sum += *qq;
            qq++;
            j = next;
        } while (j < 4);
    }

    sum *= 0.25f;
    {
        f32 c = sum * 5.0f;
        if (1.0f < c)
            c = 1.0f;
        c = 1.0f - c;
        if (c < g54)
            m->turn_frames = scale_ticks(32);
    }
    if (m->turn_frames != 0) {
        if (FastDecTimer(&m->turn_frames))
            m->turn_fade_frames = scale_ticks(45);
        follow_camera_start_slide();
        k = ++m->turn_rise_frames;
        if (scale_ticks(30) < k)
            m->turn_rise_frames = scale_ticks(30);
        f = IntToFloat(m->turn_rise_frames) / IntToFloat(scale_ticks(30));
        follow_camera_set_lateral_spring((g58 - 0.015f) * f + 0.015f, 0.2f);
        g40 = 0.0f;
    } else if (m->turn_fade_frames != 0) {
        FastDecTimer(&m->turn_fade_frames);
        f = IntToFloat(m->turn_fade_frames) / IntToFloat(scale_ticks(45));
        f *= -0.7f;
        f += 0.7f;
        g40 = f;
        m->turn_rise_frames = 0;
    } else {
        m->turn_rise_frames = 0;
        g40 = 0.7f;
    }
}
