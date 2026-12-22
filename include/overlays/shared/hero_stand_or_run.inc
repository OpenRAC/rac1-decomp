/* What the hero does when a move ends on the ground: slide on ice, crouch while R1 or R2 is held, run when the stick
   is pushed, stop when they are still fast, or stand still once they have been on the ground for a while. Run and
   stop start with their own blend, so that the end of the move flows into them. The body of
   update_hero_locomotion_state, for every level: see hero_features.h. */
    int blend;

    g_hero.camera_id = HERO_CAMERA_FOLLOW;
#if HERO_HAS_ICE
    if (g_hero.on_ice_ground != 0 && g_frame_time_s * 0.5f < g_hero.motion.flat_speed) {
        HeroEnterMoveState(HERO_STATE_ICE_RUN, 1);
        return;
    }
#endif
    stick_target_v(0, 1.0f);
    if (pad_held & (PAD_R2 | PAD_R1)) {
        HeroEnterMoveState(HERO_STATE_CROUCH, 0);
        set_hero_animation(HERO_ANIM_CROUCH, 2, -2.0f);
        hero_queue_sequence(3, 18);
        return;
    }
    if (0.3f < g_hero.stick_magnitude && g_hero.move_lock_timer == 0) {
        if (g_hero.on_ice_ground != 0 || g_hero.wading != 0) {
            HeroEnterMoveState(HERO_STATE_RUN, 1);
            return;
        }
        if (HeroEnterMoveState(HERO_STATE_RUN, 0)) {
            g_hero.state.step = STEP_RUNNING;
            blend = scale_ticks(8);
            if (scale_ticks(5) < g_hero.frames_since_landing)
                blend = scale_ticks(14);
            set_hero_animation(HERO_ANIM_RUN, hero_run_step_start_frames_1, (float)blend);
            g_hero.run_start_blending = 1;
        }
        return;
    }
    if ((g_frame_time_s * 3.0f < g_hero.motion.forward_speed && scale_ticks(3) < g_hero.frames_since_landing) ||
        g_hero.state.current == HERO_STATE_PACK_LONG_JUMP) {
        if (HeroEnterMoveState(HERO_STATE_STOP, 0)) {
            set_hero_animation(HERO_ANIM_STOP_FROM_STEP, 0, -1.0f);
            ClampVectorLength(&g_hero.motion.momentum, g_frame_time * 5.0f);
        }
        return;
    }
    if (scale_ticks(12) < g_hero.frames_since_landing || (g_hero.anim_flags & MOBY_ANIM_LOOPED)) {
        if (HeroEnterMoveState(HERO_STATE_IDLE, 0)) {
            if (hero_idle_sequence(0) == HERO_ANIM_IDLE_HURT) {
                set_hero_animation(hero_idle_sequence(0), 0, (float)scale_ticks(15));
            } else if (g_hero.anim_flags & MOBY_ANIM_LOOPED) {
                set_hero_animation(hero_idle_sequence(0), 0, -2.0f);
            }
        }
    }
