typedef struct {
    char pad0[16];
    float p[4];
    float q[2];
    float a;
    char pad1[26];
    short f;
} GGv1;
/* The PAL v1.00 version. The shared one, in src/overlays/shared/move_control_and_clear_path.c, says what it does. */
void begin_dialogue_camera_transition(float scale, char *moby) {
    GGv1 *c = (GGv1 *)&fx_cutscene;
    c->f = 1;
    qcopy(c->p, moby + 0x10);
    c->p[0] += FastCos(*(float *)(moby + 0x48)) * scale;
    c->p[1] += FastSin(*(float *)(moby + 0x48)) * scale;
    clear_u64_value(c->q);
    c->a = FastAddRots(*(float *)(moby + 0x48), 3.14159274101257324f);
}
