/* The PAL v1.00 version. The shared one, in src/overlays/l13_gemlik/scene_controller.c, says what it does. */
char *spawn_hit_proxy(char *owner, void *position, float scale) {
    Moby *moby = CreateMoby(1632);
    if (moby != 0) {
        struct HitProxyVars *data = ((char *)moby->pvars);
        moby->update_dist = 255;
        moby->draw_dist = 255;
        moby->visible = 1;
        moby->state = 0;
        data->owner = owner;
        moby->scale = *(float *)(*(char **)&moby->pclass + 36) * scale;
        qcopy(&moby->pos, position);
        if (owner != 0) {
            data->owner_id = *(short *)(owner + 166);
        }
        moby_build_matrix(moby);
    }
    return moby;
}
