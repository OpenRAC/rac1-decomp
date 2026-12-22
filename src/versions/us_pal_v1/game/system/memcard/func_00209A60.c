/* The US and PAL v1.00 version. The shared one, in src/game/system/memcard.c, says what it does. */
void memcard_get_name(void *record) {
    unsigned char *a = (unsigned char *)record;
    unsigned char region = a[0x12];
    int i;

    if (region == 'E') {
        memcard_save_dir_name[2] = region;
    }
    for (i = 3; i < 7; i++) {
        memcard_save_dir_name[i] = a[i + 0xD];
    }
    for (i = 8; i < 11; i++) {
        memcard_save_dir_name[i] = a[i + 0xD];
    }
    for (i = 11; i < 13; i++) {
        memcard_save_dir_name[i] = a[i + 0xE];
    }
    libc_strncpy(memcard_dir_search_path, memcard_save_dir_name, 13);
    libc_strncpy(memcard_icon_path_a, memcard_save_dir_name, 13);
    libc_strncpy(memcard_icon_path_b, memcard_save_dir_name, 13);
    libc_strncpy(memcard_folder_named_file_path, memcard_save_dir_name, 13);
    libc_strncpy(memcard_folder_named_file_path + 0x14, memcard_save_dir_name, 13);
    libc_strncpy(memcard_slot_path_format, memcard_save_dir_name, 13);
}
