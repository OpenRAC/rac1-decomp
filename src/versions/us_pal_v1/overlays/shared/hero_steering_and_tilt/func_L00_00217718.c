/* The US and PAL v1.00 version. The shared one, in src/overlays/shared/hero_steering_and_tilt.c, says what it does. */
void place_hero(Vec4 *pos, Vec4 *rot, int state, int reset_camera) {
    qcopy(&g_hero.motion.pos, pos);
    qcopy(&g_hero.moby->pos, pos);
    qcopy(&g_hero.motion.rot, rot);
    euler_to_matrix(&g_hero, &g_hero.motion.rot);
    euler_rotation_basis(&g_hero.moby->rot_row0, &g_hero.motion.rot);
    clear_hero_target_and_ground_speeds();
    end_moby_trail(&g_hero.trail);
    g_hero.attach_flags &= ~1; /* no place kept in a platform */
    g_hero.air_frames.s = 1; /* as if in the air, until the ground is looked for */
    g_hero.attach_flags &= ~2; /* nor a direction */
    g_hero.platform_moby = 0;
    clear_u64_value(&g_hero.motion.platform_delta);
    clear_u64_value(&g_hero.motion.velocity);
    clear_u64_value(&g_hero.motion.displacement);
    clear_u64_value(&g_hero.motion.resolved_velocity);
    clear_u64_value(&g_hero.motion.resolved_velocity_z);
    clear_u64_value(&g_hero.motion.momentum);
    clear_u64_value(&g_hero.motion.rot_spring_vel);
    g_hero.motion.yaw_rate = 0.0f;
    g_hero.hover_active = 0;
    reset_pad_history();
    cancel_hero_item_animation();
    reset_hero_easing_records();
    if (state != -1)
        HeroEnterMoveState(state, 1);
    set_hero_animation_frame(g_hero.moby->next_seq, g_hero.moby->next_frame);
    if (g_hero.state.control_mode == HERO_MODE_SWIM)
        camera_is_underwater_lvl = 1;
    else
        camera_is_underwater_lvl = 0;
    update_hero_ground_contact_and_surface_slopes();
    if (reset_camera)
        init_camera_system();
    apply_nearest_environment_sample(g_hero.moby);
}
