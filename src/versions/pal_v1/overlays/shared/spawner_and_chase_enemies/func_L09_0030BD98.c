/* The PAL v1.00 version. The shared one, in src/overlays/shared/spawner_and_chase_enemies.c, says what it does. */
void process_spawner_hit_record(char *moby, char *d) {
    int n;
    struct HitMessage *m = (struct HitMessage *)MobyGetHitMessage(moby, 0xC30000, 0);
    ComputeHitResponse(moby, m, d + 32, 0, &n, 0, 0, 4);
    if (n >= 2) {
        float v = *(float *)(d + 32) - m->damage;
        *(float *)(d + 32) = v;
        if (v > 0.0f) {
            d[103] = 90;
            StartColorFade(moby, (short *)(d + 96));
        } else {
            SetDeathBits(moby, 0, -1);
            moby[32] = 2;
            d[103] = 120;
            StartColorFade(moby, (short *)(d + 96));
        }
    }
    ((unsigned char *)moby)[164] = 255;
    StepColorFade(moby, d + 96);
}
