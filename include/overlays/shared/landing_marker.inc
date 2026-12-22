/* The body of a function that draws the mark on the ground where a thrown thing will come down: two pictures on top of
 * each other that turn in opposite ways, one turn in three seconds. Nothing is drawn while a scene plays.
 *
 * The function has one parameter, `moby`. Before the include, define
 *   LANDING_VARS   the type of its pvars; the fields `landing` and `landing_normal` say where the mark goes
 * If the turn of the pictures is not a local variable, also define
 *   LANDING_TURN     its first number
 *   LANDING_TURN_AT  the same place as an array
 * It is used by draw_bomb_landing_marker (Bomb Glove), draw_decoy_landing_marker (Decoy) and
 * draw_mine_predicted_impact_marker (Mine Glove).
 */
#ifndef LANDING_TURN
#define LANDING_TURN turn[0]
#define LANDING_TURN_AT turn
#define LANDING_TURN_IS_LOCAL
#endif
    WorldQuad quad;
    float ground[4][4];
    float spin[4][4];
    float slope[4];
#ifdef LANDING_TURN_IS_LOCAL
    float turn[4];
#endif
    LANDING_VARS *vars = (LANDING_VARS *)moby->pvars;
    s32 i;

    if (level_game_mode == GAME_MODE_CUTSCENE)
        return;
    for (i = 0; i < 2; i++) {
        s32 second = i & 1;
        f32 angle;
        f32 frames;
        f32 turned;
        s32 texture;
        f32 x = vars->landing_normal.f[0];
        f32 z = vars->landing_normal.f[2];
        slope[0] = FastAddRots(-fast_atan2(square_root(x * x + z * z), vars->landing_normal.f[1]), DEG(90));
        slope[1] = fast_atan2(vars->landing_normal.f[2], vars->landing_normal.f[0]);
        slope[2] = 0;
        slope[3] = 0;
        LANDING_TURN = 0;
        angle = IntToFloat(level_frame_counter % scale_ticks(180));
        frames = scale_by_frame_scale_sq(180.0f);
        angle *= DEG(360);
        turned = FastNormalizeAngle(angle / frames);
        if (second)
            turned = -turned;
        LANDING_TURN_AT[1] = turned;
        LANDING_TURN_AT[2] = 0;
        LANDING_TURN_AT[3] = 0;
        euler_to_matrix(spin, &LANDING_TURN);
        euler_to_matrix(ground, slope);
        multiply_matrix(ground, ground, spin);
        qcopy(ground[3], &vars->landing);
        texture = 17;
        if (second)
            texture = 18;
        quad.color[0] = 0x80808080;
        quad.color[1] = 0x80808080;
        quad.color[2] = 0x80808080;
        quad.color[3] = 0x80808080;
        quad.tex0 = GetEffectTex(texture);
        quad.tex1 = GS_TEX1_SMOOTH;
        quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
        quad.clamp = GS_CLAMP_REPEAT;
        quad.corner[0][0] = -1.0f;
        quad.corner[0][1] = 0;
        quad.corner[0][2] = 1.0f;
        quad.corner[0][3] = 1.0f;
        quad.corner[1][0] = 1.0f;
        quad.corner[1][1] = 0;
        quad.corner[1][2] = 1.0f;
        quad.corner[1][3] = 1.0f;
        quad.corner[2][0] = -1.0f;
        quad.corner[2][1] = 0;
        quad.corner[2][2] = -1.0f;
        quad.corner[2][3] = 1.0f;
        quad.corner[3][0] = 1.0f;
        quad.corner[3][1] = 0;
        quad.corner[3][2] = -1.0f;
        quad.corner[3][3] = 1.0f;
        quad.uv[0][0] = 0;
        quad.uv[0][1] = 1.0f;
        quad.uv[1][0] = 1.0f;
        quad.uv[1][1] = 1.0f;
        quad.uv[2][0] = 0;
        quad.uv[2][1] = 0;
        quad.uv[3][0] = 1.0f;
        quad.uv[3][1] = 0;
        draw_world_quad(&quad, ground, 1);
    }
#ifdef LANDING_TURN_IS_LOCAL
#undef LANDING_TURN
#undef LANDING_TURN_AT
#undef LANDING_TURN_IS_LOCAL
#endif
