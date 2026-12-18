/* The PAL v1.00 version. The shared one, in src/overlays/l18_veldin2/drek_boss_fight.c, says what it does. */
void lift_update_l18(Moby *m) {
    VD *d = ((VD *)m->pvars);
    switch (m->state) {
        case 0:
            if (*(int *)&veldin2_lift_raised_flag != 0) {
                g_hero_field_20a5[11] = *(unsigned char *)&veldin2_lift_raised_flag;
            }
            {
                int c = veldin2_lift_count;
                unsigned short fl;
                *(int *)((char *)d + 28) = c;
                fl = m->flags;
                veldin2_lift_count = c + 1;
                m->update_dist = 255;
                m->state = 1;
                m->flags = fl | 1;
            }
            m->draw_dist = 0;
            *(int *)&m->collision = 0;
            break;
        case 1:
            if (menu_item_enabled_105[9] != 0) {
                d->w8 = (d->w8 + 1) & 1;
            }
            {
                int w = d->w8;
                veldin2_lift_count = 0;
                if (w != 0 && g_hero_field_20a5[11] == 0) {
                    m->state = 2;
                    m->pos.z = d->f0;
                } else {
                    m->state = 3;
                    m->pos.z = d->f4;
                }
            }
            break;
        case 3:
            if (m->command & 4) {
                *(int *)&veldin2_lift_raised_flag = 0;
                m->state = 2;
                if (d->w8 == 0) {
                    menu_item_enabled_105[9] = 1;
                }
            }
            ApproachWithVelocity_v(d->f4, g_frame_time_sq * 4.0f, g_frame_time_sq * 4.0f, g_frame_time * 4.0f,
                                   (float *)((char *)m + 24), (float *)((char *)d + 24));
            synchronize_lift_group_height(m);
            m->command = 1;
            break;
        case 2:
            if (m->command & 8) {
                m->state = 3;
                *(int *)&veldin2_lift_raised_flag = 1;
            }
            m->command = 2;
            synchronize_lift_group_height(m);
            ApproachWithVelocity_v(d->f0, g_frame_time_sq * 4.0f, g_frame_time_sq * 4.0f, g_frame_time * 4.0f,
                                   (float *)((char *)m + 24), (float *)((char *)d + 24));
            break;
    }
    switch (d->w14) {
        case 1: {
            float t = lift_texture_u_offset_gp + veldin2_lift_uv_scroll_speed * g_frame_time;
            lift_texture_u_offset_gp = t;
            if (t > 1.0f) {
                lift_texture_u_offset_gp = t - 1.0f;
            }
            AddDrawCallback((void (*)(void))draw_lift_25_quad_mesh, m);
            break;
        }
        case 2:
            AddDrawCallback((void (*)(void))draw_lift_38_quad_mesh, m);
            break;
        case 0:
            AddDrawCallback((void (*)(void))draw_lift_22_quad_mesh, m);
            break;
    }
}
