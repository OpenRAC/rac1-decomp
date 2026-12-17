/* The PAL v1.00 version. The shared one, in src/overlays/l12_hoven/reservoir_turret_planetbuster.c,
   says what it does. */
void clip_volume_scene_trigger_update(Moby *moby) {
    struct TriggerSceneOnceInClipVolumeVars *data = ((char *)moby->pvars);
    char *base;
    char *p;
    char *q;
    if (hoven_frame_count != 0 && hoven_cinematic_mode == 0) {
        base = gSpecialItems;
        if (*(unsigned char *)(data->unk_04 + base + 92) != 0) {
            DeleteMoby(moby);
            return;
        }
        p = &g_hero.motion.pos;
        if (is_point_in_cuboid(p, *(int *)data) != 0) {
            *(char *)(data->unk_04 + base + 92) = 1;
            qcopy(hoven_cutscene_hero_pos, p);
            q = hoven_cutscene_hero_pos - 16;
            *(float *)(q + 24) = *(float *)(p + 600);
            qcopy(hoven_cutscene_hero_pos + 16, p + 16);
            *(short *)(q + 0x46) = 1;
            start_scene(data->unk_08);
        }
    }
}
