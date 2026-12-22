/* The US and PAL v1.00 version. The shared one, in src/overlays/shared/hero_steering_and_tilt.c, says what it does. */
void apply_hero_reference_tilt(void) {
    HeroMatrix matrix;
    Vec4 up, old_middle, new_middle;
    float damping;
    float up_length = 1.0f, middle_height = 0.8f;

    damping = g_frame_scale_sq * 0.3f;
    up.q = 0;
    old_middle.q = 0;
    new_middle.q = 0;
    up.f[2] = up_length;
    old_middle.f[2] = middle_height;
    new_middle.f[2] = middle_height;
    transform_vector(&old_middle, &old_middle, &g_hero);
    up.q = g_hero.ground_normal.q;
    if (g_hero.gravity_mode == HERO_GRAVITY_TOWARD_REFERENCE_POINT)
        FastVecScale(&up, &g_hero.gravity_dir, -1.0f);
    if (g_hero.gravity_mode == HERO_GRAVITY_OPPOSITE_GROUND_NORMAL) {
        if (g_hero.air_frames.s < scale_ticks(10) || g_hero.ground_distance < up_length)
            up.q = g_hero.ground_normal.q;
    }
    if (g_hero.air_frames.s != 0 && g_hero.ground_tilt_timer != 0) {
        damping = g_frame_scale_sq * 0.001f;
    }
    compute_hero_reference_tilt_rotation(&up, &matrix, damping, damping, 0.0f, 0);
    if (g_hero.gravity_mode == HERO_GRAVITY_OPPOSITE_GROUND_NORMAL && g_hero.air_frames.s != 0) {
        transform_vector(&new_middle, &new_middle, &matrix);
        FastVecSub(&g_hero.motion.pos, &g_hero.motion.pos, &new_middle);
        FastVecAdd(&g_hero.motion.pos, &g_hero.motion.pos, &old_middle);
    }
}
