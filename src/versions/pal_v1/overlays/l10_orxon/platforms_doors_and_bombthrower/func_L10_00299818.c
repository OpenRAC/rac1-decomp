/* The PAL v1.00 version. The shared one, in src/overlays/l10_orxon/platforms_doors_and_bombthrower.c,
   says what it does. */
void magnetboots_update(Moby *m) {
    char *d = (char *)m->pvars;
    m->rot.z = FastAddRots(m->rot.z, g_frame_time_x * DEG(90));
    switch (m->state) {
        case 0:
            initialize_moby_particle_effect(m);
            if (*(race_gates_base + 7) != 0) {
                DeleteMoby(m);
                return;
            }
            m->state = 1;
            m->pos.z = m->pos.z + 0.5f;
            m->scale = m->scale * 0.667f;
            break;
        case 1:
            emit_moby_sprite_particles(m);
            if (vec_distance_xy(&m->pos, g_hero_r + 128) < 3.0f) {
                char *h = g_hero_r;
                if (absolute_float(m->pos.z - *(float *)(h + 0x88)) < 2.0f && *(int *)(h + 0x22A8) != 0) {
                    m->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    start_scene(2);
                    m->state = 2;
                }
            }
            break;
        case 2:
            if (orxon_cinematic_mode_r != 2) {
                queue_dialogue_message(TEXT_FOUND_MAGNEBOOTS, -1);
                dialogue_message_duration = 180;
                grant_inventory_item(ITEM_MAGNEBOOTS, 1);
                if (*(int *)(d + 4) != -1) {
                    char *o = orxon_mobys_r + (*(int *)(d + 4) << 8);
                    set_checkpoint(o + 16, o + 64);
                }
                memcard_Save(0, -1);
                m->state = 3;
            }
            break;
        case 3:
            DeleteMoby(m);
            break;
    }
}
