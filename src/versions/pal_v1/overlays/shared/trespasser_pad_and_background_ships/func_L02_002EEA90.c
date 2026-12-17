extern short D_E1_L02_00161FAC;
/* The PAL v1.00 version. The shared one, in src/overlays/shared/trespasser_pad_and_background_ships.c,
   says what it does. */
void spawn_background_ship_2_level_10_joint_sparks(Moby *moby, void *from) {
    float velocity[4];
    float end_velocity[4];
    float moved[4];
    float random[4];
    float pos[4];
    int i;
    FastVecSub(moved, &moby->pos, from);
    for (i = 0; i < 2; i++) {
        int color, end_color, ticks, second_ticks, third_ticks;
        Particle *flame;
        moby_point_position(moby, i, pos);
        FastVecScale(velocity, moved, background_ship_2_level_10_first_spark_position_delta_scale_gp);
        FastVecScale(end_velocity, moved, background_ship_2_level_10_second_spark_position_delta_scale_gp);
        random_vector(random, 0.0f, background_ship_2_level_10_spark_random_offset_radius_scale_gp * g_frame_time);
        FastVecAdd(end_velocity, end_velocity, random);
        velocity[3] = random_float_between(background_ship_2_first_spark_fourth_component_range_start_gp,
                                           background_ship_2_first_spark_fourth_component_range_end_gp) /
                      1.5f;
        end_velocity[3] = random_float_between(background_ship_2_second_spark_fourth_component_range_start_gp,
                                               background_ship_2_second_spark_fourth_component_range_end_gp) /
                          1.5f;
        color =
            FastTweenColor(background_ship_2_level_10_first_spark_color_tween_start_gp,
                           background_ship_2_level_10_first_spark_color_tween_end_gp, random_float_between(0.0f, 1.0f));
        end_color = FastTweenColor(background_ship_2_level_10_second_spark_color_tween_start_gp,
                                   *(int *)&D_E1_L02_00161FAC, random_float_between(0.0f, 1.0f));
        ticks = truncate_float_to_s32_r(multiply_global_factor(
            (float)background_ship_2_spark_frame_count_random_span_gp * random_float_between(0.0f, 1.0f) + 1.0f));
        second_ticks = truncate_float_to_s32_r(
            multiply_global_factor((float)background_ship_2_spark_second_frame_count_base_gp *
                                   (random_float_between(-background_ship_2_spark_frame_count_variation_fraction_gp,
                                                         background_ship_2_spark_frame_count_variation_fraction_gp) +
                                    1.0f)));
        third_ticks = truncate_float_to_s32_r(
            multiply_global_factor((float)background_ship_2_spark_third_frame_count_base_gp *
                                   (random_float_between(-background_ship_2_spark_frame_count_variation_fraction_gp,
                                                         background_ship_2_spark_frame_count_variation_fraction_gp) +
                                    1.0f)));
        flame = PartType02Spawn(pos, velocity, end_velocity, color, end_color, ticks, second_ticks, third_ticks, -1);
        if (flame != 0) {
            flame->unk_09 = truncate_float_to_s32_r(8.0f) + 96;
        }
    }
}
