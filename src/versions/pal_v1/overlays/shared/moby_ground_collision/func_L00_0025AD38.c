extern char D_E1_L00_0015F560[] MACRO_ADDR;
/* The PAL v1.00 version. The shared one, in src/overlays/shared/moby_ground_collision.c, says what it does.
   It names the zero vector by its address in v1.00: the shared one does not link there. */
void post_hit_message_without_push(unsigned char *m, int source, int flags, void *place, float damage) {
    PostHitMessage_r(m, source, flags, place, D_E1_L00_0015F560, damage);
}
