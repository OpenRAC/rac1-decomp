/*
 * The US and PAL v1.00 version. The shared one, in src/overlays/l06_blarg/fred_and_commando.c, says what it does.
 * Here the shards always fly.
 */
void containment_tube_break(Moby *tube, int burst) {
    Moby *broken;
    float pos[4];
    float velocity[4];
    int i;
    ((struct ContainmentTubeVars *)tube->pvars)->is_whole = 0;
    broken = CreateMoby(MOBY_CLASS_CONTAINMENT_TUBE_BROKEN);
    broken->draw_dist = 64;
    broken->visible = 1;
    broken->spawn_frame = tube->spawn_frame;
    broken->flags = tube->flags;
    qcopy(&broken->pos, &tube->pos);
    qcopy(&broken->rot, &tube->rot);
    broken->scale = tube->scale;
    moby_build_matrix(broken);
    tube->flags |= MOBY_HIDDEN;
    {
        for (i = 0; i < TUBE_SHARDS; i++) {
            float speed = random_float_between(1.0f, 6.0f) * g_frame_time;
            float angle = random_angle_radians();
            float x = FastCos(angle);
            float y;
            velocity[0] = x + x;
            y = FastSin(angle);
            velocity[1] = y + y;
            velocity[2] = 0.0f;
            FastVecAdd(pos, &tube->pos, velocity);
            pos[2] += random_float_between(blarg_tube_base_z + 0.5f, blarg_tube_base_z + 4.5f);
            vec_scale_to_length(velocity, velocity, speed);
            spawn_spinning_moby_fragment(tube, pos, velocity);
        }
    }
}
