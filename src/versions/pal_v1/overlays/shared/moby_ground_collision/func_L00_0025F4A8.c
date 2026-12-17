/* The PAL v1.00 version. The shared one, in src/overlays/shared/moby_ground_collision.c, says what it does. This one does not count the free mobys. */
void spawn_explosion(Moby *m, void *unused, char *pos, float radius, float damage, int sparks, int fires, int smokes,
                     float glow_size, float white_glow_size, float glow_distance, float size, int sound,
                     float light_size, int shakes, int pieces, int simpler, unsigned char gold) {
    PlainVec up;
    PlainVec way;
    float distance;
    float load;
    float near;
    int near_fires;
    int i;

    *(VecQuad *)&way = 0;
    way.f[2] = g_frame_time_r * 8.0f * size;
    load = level_draw_frame_load + cpu_frame_load;
    *(VecQuad *)&up = *(VecQuad *)&way;
    if (simpler == -1) {
        simpler = 0;
        if (1.7f < load)
            simpler = 1;
    }
    if (pos == 0) {
        if (m == 0)
            return;
        pos = (char *)&m->pos;
    }
    {
        if (radius > 0.0f) {
            HitInfo hit;
            initialize_hit_descriptor_r(&hit, m, HIT_FROM_BLAST | 1, damage);
            hit.kind = HIT_KIND_BOMB;
            hit.strength = 1;
            hit.source_class = *(unsigned short *)&m->oclass;
            coll_sphere_mobys(radius, pos, 16, m, &hit);
        }
    }
    for (i = 0; i < sparks; i++) {
        {
            PlainVec way2;
            float a;
            float b;
            a = random_float_between(DEG(15), DEG(80));
            b = random_angle_radians();
            BuildSphericalOffset(&way2, size * (random_float_between(7.0f, 10.5f) * g_frame_time_r), b, a);
            way2.f[2] += g_frame_time_r * 3.0f;
            distance = size * 40000.0f;
            spawn_shrinking_effect_particle_with_gravity_and_secondary_spawns_v(
                pos, &way2, swap_packed_color_channels_r(0x4F007FFF, gold),
                swap_packed_color_channels_r(0x1F00007F, gold),
                rand_range_r(scale_ticks(60), scale_ticks(120)) - simpler * 10, 1, -1, -1, distance);
        }
    }
    FastVecSub(&way, g_debug_camera, pos);
    distance = FastVecLength(&way);
    {
        if (pieces != 0) {
            PlainVec push;
            PlainVec random;
            int i;
            *(VecQuad *)&random = 0;
            random.f[0] = random_float_between(-1.0f, 1.0f);
            random.f[1] = random_float_between(-1.0f, 1.0f);
            random.f[2] = random_float_between(-1.0f, 1.0f);
            *(VecQuad *)&push = *(VecQuad *)&random;
            if (distance < 14.0f) {
                way.f[2] += distance * 0.5f;
                vec_scale_to_length(&push, &push, distance / 5.0f * g_frame_time_r);
                vec_scale_to_length(&way, &way, (distance + distance) * g_frame_time_r);
                FastVecAdd(&push, &push, &way);
                clamp_vec_length(&push, &push, g_frame_time_r * 10.0f);
                SpawnFallingSpark_r(pos, &push, rand_range_r(scale_ticks(60), scale_ticks(90)), 0, 0);
            }
            pieces = pieces - 1;
            for (i = 0; i < pieces; i++) {
                float a;
                float b;
                int smokes2;
                a = random_float_between(DEG(15), DEG(75));
                b = random_angle_radians();
                BuildSphericalOffset(&random, size * (random_float_between(7.0f, 10.5f) * g_frame_time_r), b, a);
                random.f[2] += g_frame_time_r + g_frame_time_r;
                smokes2 = 0;
                if (i % 3 == 0)
                    smokes2 = 1;
                SpawnFallingSpark_r(pos, &random, rand_range_r(scale_ticks(60), scale_ticks(90)), smokes2, 0);
            }
        }
    }
    if (distance < IntToFloat(fires) * 2.0f) {
        near_fires = truncate_float_to_s32_r(distance) / 2;
    } else {
        near_fires = fires;
    }
    near = 0.0f;
    if (distance < 7.0f)
        near = 7.0f - distance;
    {
        int i;
        for (i = 0; i < near_fires; i++) {
            BurstColors colors;
            BurstColors fade_colors;
            float fire_size;
            fire_size = random_float_between(8.0f, 10.0f) * g_frame_time_r;
            colors = color_swapped_burst_colors_r;
            fade_colors = color_swapped_burst_fade_colors_r;
            fire_size = fire_size - near * g_frame_time_r;
            fire_size = fire_size * size;
            spawn_fire_particle(pos, &up, swap_packed_color_channels_r(colors.v[random_integer_below(6)], gold),
                                swap_packed_color_channels_r(fade_colors.v[random_integer_below(6)], gold),
                                size * 400000.0f, rand_range_r(scale_ticks(15), scale_ticks(20)) - simpler * 3,
                                rand_range_r(scale_ticks(30), scale_ticks(45)) - simpler * 5, 0, 0, fire_size);
            spawn_fire_particle(pos, &up, 0x7FFFFFFF, 0xFFFFFF, size * 400000.0f,
                                rand_range_r(scale_ticks(5), scale_ticks(10)) - simpler * 2,
                                rand_range_r(scale_ticks(15), scale_ticks(20)) - simpler * 3, 0, 0, fire_size * 0.5f);
        }
    }
    {
        int i;
        for (i = 0; i < smokes; i++) {
            BurstColors colors = color_swapped_burst_colors_r;
            BurstColors fade_colors = color_swapped_burst_fade_colors_r;
            PlainVec velocity;
            PlainVec random;
            int color;
            int fade_color;
            *(VecQuad *)&random = 0;
            random.f[0] = random_float_between(-1.0f, 1.0f);
            random.f[1] = random_float_between(-1.0f, 1.0f);
            random.f[2] = random_float_between(-1.0f, 1.0f);
            *(VecQuad *)&velocity = *(VecQuad *)&random;
            vec_scale_to_length(&velocity, &velocity, size * (random_float_between(0.0f, 3.0f) * g_frame_time_r));
            color = swap_packed_color_channels_r(colors.v[random_integer_below(6)], gold);
            fade_color = swap_packed_color_channels_r(fade_colors.v[random_integer_below(6)], gold);
            spawn_smoke_particle(pos, &velocity, color, fade_color,
                                 rand_range_r(scale_ticks(30), scale_ticks(45)) - simpler * 5, 200000.0f);
        }
    }
    if (m != 0 && glow_size > 0.0f) {
        int first_red = 150;
        int first_blue = 150;
        int red = 127;
        int red_part;
        if (gold) {
            first_red = 70;
            first_blue = 70;
            red = 60;
        }
        red_part = red & 255;
        if (cpu_frame_load < 0.95f && glow_distance < distance) {
            spawn_glow_particle_r(m, pos, &up, glow_size, scale_ticks(16), first_red, 150, first_blue, 32);
            spawn_glow_particle_r(m, pos, &up, glow_size, scale_ticks(22), red_part, 127, 80, 32);
        }
        spawn_glow_particle_r(m, pos, &up, glow_size, scale_ticks(30), red_part, 127, 0, 48);
    }
    if (m != 0 && white_glow_size > 0.0f) {
        spawn_glow_particle_r(m, pos, &up, white_glow_size, scale_ticks(27), 255, 255, 255, 32);
    }
    {
        if (shakes) {
            PlainVec ball;
            *(VecQuad *)&ball = *(VecQuad *)pos;
            ball.f[3] = 2.0f;
            if (FastBSphereCheck(&ball, 10.0f) != -1) {
                player_camera_r.shake[0].amplitude = (distance < 20.0f) ? 0.4f - distance * 0.0175f : 0.050000012f;
                player_camera_r.shake[0].frames = scale_ticks(25);
            }
        }
    }
    if (m != 0 && sound != -1) {
        Moby_PlaySound_r(sound, 0, m);
    }
    if (light_size != 0.0f) {
        if (simpler == 0) {
            PlainVec ball;
            qcopy(&ball, pos);
            ball.f[3] = light_size;
            if (FastBSphereCheck(&ball, 100.0f) != -1) {
                if (0.0f < light_size) {
                    beam_explosion_blast_params.radius_max = light_size;
                    beam_explosion_blast_params.radius_min = light_size;
                    beam_explosion_blast_params.radius_start = light_size;
                } else {
                    beam_explosion_blast_params.radius_max = 15.0f;
                    beam_explosion_blast_params.radius_min = 15.0f;
                    beam_explosion_blast_params.radius_start = 15.0f;
                }
                if (gold) {
                    mine_camera_blast(&beam_explosion_alt_color_blast_params, pos, 0, 0);
                } else {
                    mine_camera_blast(&beam_explosion_blast_params, pos, 0, 0);
                }
            }
        }
    }
}
