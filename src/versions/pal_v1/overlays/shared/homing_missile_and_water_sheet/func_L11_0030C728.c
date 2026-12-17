extern Vec4 D_E1_L11_001627C0 SDATA(D_E1_L11_001627C0);
/* The PAL v1.00 version. The shared one, in src/overlays/shared/homing_missile_and_water_sheet.c, says what it does. */
void ocean_pokitaru_update(Moby *m) {
    OceanVars *vars = (OceanVars *)m->pvars;
    float moved[4];
    float shift[4];
    int i;

    if (m->state == OCEAN_STARTS) {
        m->state = OCEAN_MOVES;
        m->update_dist = 255;
        for (i = 0; i < WAVE_LAYERS; i++) {
            wave_offset[i].u = 0.0f;
            wave_offset[i].v = 0.0f;
        }
        qcopy(&D_E1_L11_001627C0, camera_pos_b358);
        pokitaru_ocean_base_height = vars->height;
        return;
    }
    FastVecSub(moved, &l11_camera.pos, &D_E1_L11_001627C0);
    qcopy(&D_E1_L11_001627C0, &l11_camera.pos);
    if (!(vars->lowest_camera < l11_camera.pos.f[2])) {
        return;
    }
    for (i = 0; i < WAVE_LAYERS; i++) {
        FastVecScale(shift, moved, (wave_speed[i] + wave_speed[i]) / (vars->cell_size * 5.0f));
        /* (BUG, harmless: the second test was meant to be < -1; like this it is done for every value but 1.) */
        if (1.0f < shift[0] || shift[0] < 1.0f) {
            shift[0] = shift[0] - IntToFloat(truncate_float_to_s32(shift[0]));
        }
        if (1.0f < shift[1] || shift[1] < 1.0f) {
            shift[1] = shift[1] - IntToFloat(truncate_float_to_s32(shift[1]));
        }
        wave_offset[i].u = wave_offset[i].u + shift[0];
        wave_offset[i].v = wave_offset[i].v + shift[1];
        if (1.0f < wave_offset[i].u) {
            wave_offset[i].u = wave_offset[i].u - 1.0f;
        }
        if (wave_offset[i].u < -1.0f) {
            wave_offset[i].u = wave_offset[i].u + 1.0f;
        }
        if (1.0f < wave_offset[i].v) {
            wave_offset[i].v = wave_offset[i].v - 1.0f;
        }
        if (wave_offset[i].v < -1.0f) {
            wave_offset[i].v = wave_offset[i].v + 1.0f;
        }
    }
    pokitaru_ocean_height =
        pokitaru_ocean_base_height + FastSin(IntToFloat(level_frame % 360) * 0.017444445f - 3.14f) * 0.25f;
    for (i = 0; i < WAVE_LAYERS; i++) {
        float offset = wave_offset[i].u + pokitaru_wave_scroll_speed[i].u * frame_delta_time;
        wave_offset[i].u = offset;
        if (1.0f < offset) {
            wave_offset[i].u = offset - 1.0f;
        }
        if (wave_offset[i].u < -1.0f) {
            wave_offset[i].u = wave_offset[i].u + 1.0f;
        }
        offset = wave_offset[i].v + pokitaru_wave_scroll_speed[i].v * frame_delta_time;
        wave_offset[i].v = offset;
        if (1.0f < offset) {
            wave_offset[i].v = offset - 1.0f;
        }
        if (wave_offset[i].v < -1.0f) {
            wave_offset[i].v = wave_offset[i].v + 1.0f;
        }
    }
    AddDrawCallback(draw_pokitaru_ocean, m);
}
