/* The body of a function that draws a beam of light through `count` points: a wide soft band, and over it a thin bright
 * one. The first and the last piece of each band fade out. Both turn their flat side to the camera.
 *
 * The function has the parameters `points`, `outer_alpha`, `inner_alpha`, `inner_half_width`, `inner_overlap` and
 * `count`. Before the include, define
 *   RIBBON_OUTER_TEXTURE, RIBBON_OUTER_COLOR, RIBBON_OUTER_HALF_WIDTH   the wide band
 *   RIBBON_INNER_TEXTURE, RIBBON_INNER_COLOR                            the thin one
 *   RIBBON_SCROLL   only for a wide band whose picture runs along the beam: how far it has run
 * It is used by draw_tesla_ribbon, draw_walloper_arc and draw_morphoray_rail.
 */
    WorldQuad outer __attribute__((aligned(16)));
    WorldQuad inner __attribute__((aligned(16)));
    RibbonVec side, half, to_point, way, from, to, to_from, to_to, to_camera, overlap;
    int i, outer_color, inner_color;
    float length, first_length, inner_length, near, far;
    outer.tex0 = GetEffectTex(RIBBON_OUTER_TEXTURE);
    outer_color = RIBBON_OUTER_COLOR | (outer_alpha << 24);
    outer.alpha = GS_BLEND_ADD | GS_BLEND_FIXED(128);
    outer.tex1 = GS_TEX1_SMOOTH;
    outer.clamp = GS_CLAMP_REPEAT;
    outer.color[3] = outer_color;
    outer.color[2] = outer_color;
    outer.color[1] = outer_color;
    outer.color[0] = outer_color;
    inner.tex0 = GetEffectTex(RIBBON_INNER_TEXTURE);
    inner_color = RIBBON_INNER_COLOR | (inner_alpha << 24);
    inner.alpha = outer.alpha;
    inner.tex1 = outer.tex1;
    inner.clamp = outer.clamp;
    inner.color[3] = inner_color;
    inner.color[2] = inner_color;
    inner.color[1] = inner_color;
    inner.color[0] = inner_color;
    inner.uv[0][0] = 0;
    inner.uv[0][1] = 0;
    inner.uv[1][0] = 0;
    inner.uv[1][1] = 1.0f;
    inner.uv[2][0] = 1.0f;
    inner.uv[2][1] = 0;
    inner.uv[3][0] = 1.0f;
    inner.uv[3][1] = 1.0f;
#ifdef RIBBON_SCROLL
    outer.uv[0][0] = inner.uv[0][0] + RIBBON_SCROLL;
    outer.uv[0][1] = inner.uv[0][1];
    outer.uv[1][0] = inner.uv[1][0] + RIBBON_SCROLL;
    outer.uv[1][1] = inner.uv[1][1];
    outer.uv[2][0] = inner.uv[2][0] + RIBBON_SCROLL;
    outer.uv[2][1] = inner.uv[2][1];
    outer.uv[3][0] = inner.uv[3][0] + RIBBON_SCROLL;
    outer.uv[3][1] = inner.uv[3][1];
#else
    outer.uv[0][0] = 0;
    outer.uv[0][1] = 0;
    outer.uv[1][0] = 0;
    outer.uv[1][1] = 1.0f;
    outer.uv[2][0] = 1.0f;
    outer.uv[2][1] = 0;
    outer.uv[3][0] = 1.0f;
    outer.uv[3][1] = 1.0f;
#endif

    /* The wide band. Its first edge lies across the beam and across the view. */
    FastVecSub(to_point, points, level_camera_pos);
    FastVecSub(way, &points[1], points);
    FastVecCross(side, way, to_point);
    first_length = FastVecLength(side);
    if (first_length != 0)
        first_length = 1.0f / first_length;
    FastVecScale(side, side, RIBBON_OUTER_HALF_WIDTH * first_length);
    FastVecAdd(outer.corner[0], points, side);
    FastVecSub(outer.corner[1], points, side);
    /* Each piece ends at the next point, and the next piece starts where it ended. */
    for (i = 1; i < count - 1; i++) {
        FastVecSub(to_point, &points[i], level_camera_pos);
        FastVecSub(way, &points[i + 1], &points[i]);
        FastVecCross(side, way, to_point);
        length = FastVecLength(side);
        if (length != 0)
            length = 1.0f / length;
        FastVecScale(side, side, RIBBON_OUTER_HALF_WIDTH * length);
        FastVecAdd(outer.corner[2], &points[i], side);
        FastVecSub(outer.corner[3], &points[i], side);
        if (i == 1) {
            outer.color[1] = RIBBON_OUTER_COLOR;
            outer.color[0] = RIBBON_OUTER_COLOR;
        } else if (i == count - 2) {
            outer.color[3] = RIBBON_OUTER_COLOR;
            outer.color[2] = RIBBON_OUTER_COLOR;
        } else if (i == 2) {
            outer.color[1] = outer_color;
            outer.color[0] = outer_color;
        }
        draw_world_quad(&outer, 0, 0);
        qcopy(outer.corner[0], outer.corner[2]);
        qcopy(outer.corner[1], outer.corner[3]);
    }

    /* The thin band, a piece of its own between each two points. */
    for (i = 0; i < count - 1; i++) {
        FastVecSub(to_from, &points[i], level_camera_pos);
        FastVecSub(to_to, &points[i + 1], level_camera_pos);
        near = FastVecLength(to_from);
        far = FastVecLength(to_to);
        /* The nearer end is moved out along the view, so that both are as far away. */
        if (far < near) {
            if (far == 0)
                qcopy(to_to, to_from);
            else
                FastVecScale(to_to, to_to, near / far);
        } else {
            if (near == 0)
                qcopy(to_from, to_to);
            else
                FastVecScale(to_from, to_from, far / near);
        }
        FastVecAdd(from, level_camera_pos, to_from);
        FastVecAdd(to, level_camera_pos, to_to);
        FastVecSub(way, to, from);
        /* Longer at both ends, so that no gap shows at the bends. */
        FastVecScale(overlap, way, inner_overlap);
        FastVecSub(from, from, overlap);
        FastVecAdd(to, to, overlap);
        FastVecSub(to_camera, level_camera_pos, from);
        FastVecCross(side, to_camera, way);
        inner_length = FastVecLength(side);
        if (inner_length != 0)
            inner_length = 1.0f / inner_length;
        FastVecScale(half, side, inner_half_width * inner_length);
        FastVecAdd(inner.corner[0], from, half);
        FastVecSub(inner.corner[1], from, half);
        FastVecAdd(inner.corner[2], to, half);
        FastVecSub(inner.corner[3], to, half);
        if (i == 0) {
            inner.color[1] = RIBBON_INNER_COLOR;
            inner.color[0] = RIBBON_INNER_COLOR;
        } else if (i == count - 2) {
            inner.color[3] = RIBBON_INNER_COLOR;
            inner.color[2] = RIBBON_INNER_COLOR;
        } else if (i == 1) {
            inner.color[1] = inner_color;
            inner.color[0] = inner_color;
        }
        draw_world_quad(&inner, 0, 0);
    }
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
