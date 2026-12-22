extern float D_E1_L18_001624DC MACRO_ADDR;
/* The PAL v1.00 version: the same as the shared one, in src/overlays/l18_veldin2/deplanetizer_and_gadgebots.c, but for
   the address of deplanetizer_flare_cam_offset_w. */
void draw_deplanetizer_flash(void) {
    WorldQuad quad;
    float to_level[4][4];
    float up[4];
    int i;
    int color;
    float height;

    if (SCENE_FRAME == scale_ticks(deplanetizer_flash_start_tick + 1)) {
        deplanetizer_camera_quad_local_offset_x = 1.0f;
        l18_deplanetizer_camera_quad_local_offset_y = 0.0f;
        if (veldin2_cutscene_state.scene == SCENE_TIME_IS_OVER) {
            height = -0.15f;
        } else {
            height = 0.15f;
        }
        deplanetizer_flare_cam_offset_z = height;
        D_E1_L18_001624DC = 1.0f;
    }
    quad.tex0 = GetEffectTex(GLOW_TEXTURE);
    quad.tex1 = 0xFF9000000260;
    quad.alpha = 0x8000000000 | GS_BLEND_ADD;
    quad.clamp = GS_CLAMP_REPEAT;
    VU1_addGSregister(GS_REG_FBA, 0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    transform_vector_by_basis(to_level[3], &deplanetizer_camera_quad_local_offset_x, l18_camera.matrix);
    FastVecAdd(to_level[3], to_level[3], &l18_camera.pos);
    FastVecSub(to_level[0], to_level[3], &l18_camera.pos);
    vec_scale_to_length(to_level[0], to_level[0], 1.0f);
    *(VecQuad *)up = 0;
    up[2] = 1.0f;
    up[3] = 1.0f;
    FastVecCross(to_level[1], to_level[0], up);
    vec_scale_to_length(to_level[1], to_level[1], 1.0f);
    FastVecCross(to_level[2], to_level[1], to_level[0]);
    FULL_TEXTURE(quad)
    color = deplanetizer_flare_outer_color;
    ALL_CORNERS(quad, color)
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], veldin2_deplanetizer_quad_corners[i], deplanetizer_camera_quad_base_scale);
        transform_vector(quad.corner[i], quad.corner[i], to_level);
    }
    draw_world_quad(&quad, 0, 0);
    color = deplanetizer_flare_inner_color;
    ALL_CORNERS(quad, color)
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], veldin2_deplanetizer_quad_corners[i], deplanetizer_camera_quad_base_scale * 0.75f);
        transform_vector(quad.corner[i], quad.corner[i], to_level);
    }
    draw_world_quad(&quad, 0, 0);
    for (i = 0; i < 4; i++) {
        FastVecScale(quad.corner[i], veldin2_deplanetizer_quad_corners[i], deplanetizer_camera_quad_base_scale * 0.5f);
        transform_vector(quad.corner[i], quad.corner[i], to_level);
    }
    draw_world_quad(&quad, 0, 0);
}
