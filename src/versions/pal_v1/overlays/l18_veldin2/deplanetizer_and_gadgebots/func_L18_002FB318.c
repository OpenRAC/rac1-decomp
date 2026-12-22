extern float D_E1_L18_001DFAD0[4][4];
/* The PAL v1.00 version: the same as the shared one, in src/overlays/l18_veldin2/deplanetizer_and_gadgebots.c, but for
   the address of deplanetizer_beam_quad_corners. */
void draw_deplanetizer_beam(Moby *gun) {
    WorldQuad quad;
    float to_level[4][4];
    float down[4];
    Vec4 corner[4];
    int i;
    int white;

    quad.tex0 = GetEffectTex(GLOW_TEXTURE);
    quad.tex1 = 0xFF9000000260;
    quad.alpha = 0x8000000000 | GS_BLEND_ADD;
    quad.clamp = GS_CLAMP_REPEAT;
    VU1_addGSregister(GS_REG_FBA, 0);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_NO_ALPHA(0) | GS_FAIL_COLOUR_AND_ALPHA | GS_DEPTH_CLOSER);
    transform_vector_by_basis(to_level[3], &deplanetizer_glow_local_offset_x, &gun->rot_row0);
    FastVecAdd(to_level[3], to_level[3], &gun->pos);
    *(VecQuad *)down = 0;
    down[2] = -1.0f;
    down[3] = 1.0f;
    transform_vector_by_basis(to_level[0], down, &gun->rot_row0);
    FastVecSub(to_level[1], to_level[3], &l18_camera.pos);
    FastVecCross(to_level[2], to_level[1], to_level[0]);
    vec_scale_to_length(to_level[2], to_level[2], 1.0f);
    FastVecCross(to_level[1], to_level[0], to_level[2]);

    white = deplanetizer_glow_tint_a | 0xFF000000;
    FULL_TEXTURE(quad)
    ALL_CORNERS(quad, white)
    DRAW_BEAM(D_E1_L18_001DFAD0, deplanetizer_beam_inner_half_width)

    quad.color[3] = deplanetizer_glow_tint_b | 0x7F000000;
    quad.color[2] = quad.color[3];
    quad.color[1] = quad.color[3];
    quad.color[0] = quad.color[3];
    DRAW_BEAM(D_E1_L18_001DFAD0, deplanetizer_beam_middle_half_width)

    quad.color[3] = deplanetizer_glow_tint_b | 0x7F000000;
    quad.color[2] = quad.color[3];
    quad.color[1] = quad.color[3];
    quad.color[0] = quad.color[3];
    DRAW_BEAM(D_E1_L18_001DFAD0, deplanetizer_beam_outer_half_width)
}
