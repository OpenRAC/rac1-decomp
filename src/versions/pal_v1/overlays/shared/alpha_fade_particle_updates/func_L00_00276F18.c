/* misc_animations is 16 bytes earlier than in PAL v2.00. */
typedef struct {
    char pad[328];
    int misc_animations[MISC_ANIMATIONS];
} MenuSystemOfVersion;
/* The PAL v1.00 version. The shared one, in src/overlays/shared/alpha_fade_particle_updates.c, says what it does. */
void load_misc_animations_into_stash(void) {
    int buffer = lvl_load_scratch_buffer;
    int i;
    for (i = 0; i < MISC_ANIMATIONS; i++) {
        int size = disc_table.misc_animations[i].sectors * 128;
        if (size) {
            Load(buffer, disc_table.misc_animations[i].sector, disc_table.misc_animations[i].sectors);
            ((MenuSystemOfVersion *)&level_menu_system)->misc_animations[i] =
                Stash_SendData(buffer, size, size, (int)&misc_animation_stash_tag);
        }
    }
}
