extern u8 D_E1_00186160[];
/* The PAL v1.00 version. The shared one, in src/game/ui/transition.c, says what it does. */
void transition_load_wad(void) {
    u8 load_image[96];
    TitleScreenHeader *hdr;
    u8 *data;
    u8 *images;
    s32 size;
    s32 i;
    s32 j;
    s32 k;
    s32 cnt;
    s32 logo;
    s32 *chunk_address;
    LevelTextureEntry *textures;
    LevelTextureEntry *table;
    u8 *particle_images;
    s32 particle_textures;
    s32 offset;
    LevelClassEntry *class_entry;
    LevelShrubClassEntry *shrub_class;
    SceneChunkEntry *chunk;
    HelpText *text;
    s32 k_800 = DISC_SECTOR_SIZE;
    s32 adj;
    s64 tex0_low;
    s64 tex0_palette;
    intro_overlay_timer = 0;
    i = 0;
    select_level_vu_chain();
    InitMemSlots();
    current_vu_chain = 0x100000;
    g_gs_texture_allocation_base = TITLE_TEXTURES;
    g_gs_texture_allocation_start = TITLE_TEXTURES;
    g_gs_texture_allocation_cursor = TITLE_TEXTURES;
    FastMemSet(coll_output_aux_buffer, 0x87654321, 16);
    FastMemSet(resident_class_slot_by_id, -1, k_800);
    FastMemSet(resident_class_material_maps, -1, 3584);
    FastMemSet(resident_class_original_field_2c, 0, 224);
    InitViewContext();
    UpdateViewContext();
    VU1_initChain();
    start_audio_stream_read(level_resource_buffers.assets + 0x1000000, disc_table.title_screen.sector,
                            disc_table.title_screen.size);
    update_audio_stream_until_idle(1);
    flush_cache(0);
    size = fast_decompress(level_resource_buffers.assets + 0x1000000, level_resource_buffers.assets);
    flush_cache(0);
    hdr = (TitleScreenHeader *)level_resource_buffers.assets;
    upload_texture_images(((u8 *)hdr) + hdr->textures, hdr->texture_count, ((u8 *)hdr) + hdr->texture_table);
    /* TEX0 of the special material: 128 x 128 points of 8 bits. The others are TEX1 and MIPTBP1. */
    tex0_low = ((s64)((g_gs_texture_allocation_base + hdr->special_image) >> 8)) | 0x1D308000;
    tex0_palette = (((s64)((g_gs_texture_allocation_base + hdr->special_palette) >> 8)) << 37) | (((s64)0xB800) << 19);
    data = ((u8 *)hdr) + hdr->data;
    images = data + hdr->texture_images;
    special_material_template[0] = (tex0_low | tex0_palette) | (((s64)(-1)) << 63);
    special_material_template[1] = 0xFFA0000000E0;
    special_material_template[2] = 0x0040000400004000;
    textures = (LevelTextureEntry *)(((u8 *)hdr) + hdr->tfrag_textures);
    tfrag_texture_definition_count = hdr->tfrag_texture_count;
    for (i = 0; i < tfrag_texture_definition_count; i++) {
        tfrag_texture_size_table[i] = TEXTURE_LOOKUP(images, textures[i]);
    }
    /* FAKEMATCH: table, also in the next two; it gives the address a register of its own. */
    textures = (table = (LevelTextureEntry *)(((u8 *)hdr) + hdr->moby_textures));
    resident_indexed_texture_count = hdr->moby_texture_count;
    for (k = 0; k < resident_indexed_texture_count; k++) {
        moby_texture_lookup_table[k] = TEXTURE_LOOKUP(images, textures[k]);
    }
    textures = (table = (LevelTextureEntry *)(((u8 *)hdr) + hdr->tie_textures));
    object_render_texture_definition_count = hdr->tie_texture_count;
    for (k = 0; k < object_render_texture_definition_count; k++) {
        object_render_texture_lookup_table[k] = TEXTURE_LOOKUP(images, textures[k]);
    }
    textures = (table = (LevelTextureEntry *)(((u8 *)hdr) + hdr->shrub_textures));
    shrub_render_texture_definition_count = hdr->shrub_texture_count;
    for (k = 0; k < shrub_render_texture_definition_count; k++) {
        shrub_render_texture_lookup_table[k] = TEXTURE_LOOKUP(images, textures[k]);
    }
    initialize_tfrag_render_data(data + hdr->tfrags, ((u8 *)hdr) + hdr->tfrag_textures);
    relocate_sky_definition(data + hdr->sky);
    class_entry = (LevelClassEntry *)(((u8 *)hdr) + hdr->moby_classes);
    resident_moby_class_count = 0;
    registered_object_render_class_count = 0;
    registered_shrub_render_class_count = 0;
    for (k = 0; k < hdr->moby_class_count; k++) {
        register_moby_class((class_entry->offset != 0) ? (data + class_entry->offset) : (0),
                            ((u8 *)hdr) + hdr->moby_textures, class_entry->texture_map, class_entry->class_id);
        class_entry++;
    }

    class_entry = (LevelClassEntry *)(((u8 *)hdr) + hdr->tie_classes);
    for (k = 0; k < hdr->tie_class_count; k++) {
        register_object_render_class(data + class_entry->offset, ((u8 *)hdr) + hdr->tie_textures,
                                     class_entry->texture_map, class_entry->class_id);
        class_entry++;
    }

    shrub_class = (LevelShrubClassEntry *)(((u8 *)hdr) + hdr->shrub_classes);
    for (k = 0; k < hdr->shrub_class_count; k++) {
        register_shrub_render_class(data + shrub_class->offset, ((u8 *)hdr) + hdr->shrub_textures,
                                    shrub_class->texture_map, shrub_class->flat_picture, shrub_class->class_id);
        shrub_class++;
    }

    level_texture_payload_address = (s32)(data + hdr->texture_payload);
    unpack_point_records(((u8 *)hdr) + hdr->effect_textures, hdr->effect_texture_count);
    /* KEPT: the locals, and offset again for a slot below; they give the order of the loads. */
    particle_images = data + hdr->particle_images;
    particle_textures = hdr->particle_textures;
    ParseParticleTexs(((u8 *)hdr) + (offset = hdr->particle_table), particle_images, ((u8 *)hdr) + particle_textures,
                      hdr->particle_texture_count);
    sceGsSetDefLoadImage(load_image, (g_gs_texture_allocation_cursor << 8) >> 16, 4, 0, 0, 0, 256, 128);
    flush_cache(0);
    sceGsExecLoadImage(load_image, data + hdr->logo);
    wait_for_graphics_pipeline_idle(0, 0);
    level_resource_buffers.assets_end = ((s32)level_resource_buffers.assets) + size;
    logo = g_gs_texture_allocation_cursor;
    intro_overlay_tex0_store = ((logo >> 8) | 0x20010000) | (((s64)0xB800) << 19);
    g_gs_texture_allocation_cursor = logo + 0x20000;
    g_gs_texture_allocation_start = logo + 0x20000;
    level_resource_buffers.end = (s32)initialize_level_render_state((LevelPartsHeader *)(data + hdr->parts));
    FastMemSet(&render_sequence, 0, 448);
    FastMemSet(level_init_cleared_block, 0, 64);
    render_sequence.memory = level_resource_buffers.end;
    render_sequence.memory2 = (level_resource_buffers.end += SCENE_CHUNK_SIZE);
    level_resource_buffers.end += SCENE_CHUNK_SIZE;
    chunk = (SceneChunkEntry *)(data + hdr->scene);
    cnt = 0;
    if (chunk->size != 0) {
        chunk_address = render_sequence.packed_chunks;
        do {
            cnt++;
            *chunk_address = ((s32)(data + hdr->scene)) + (chunk->offset + k_800);
            chunk++;
            chunk_address++;
        } while ((cnt < 70) && (chunk->size != 0));
    }
    parse_space_scene_chunk(0);
    help_msg_data = level_resource_buffers.end;
    Load((u8 *)level_resource_buffers.end, disc_table.help_text.sector, disc_table.help_text.size);
    help_offset_table = help_msg_data;
    level_resource_buffers.end = help_msg_data + disc_table.help_text.size * DISC_SECTOR_SIZE;
    /* The texts are offsets from the header of their language; make them addresses. */
    for (k = 0; k < LANGUAGES; k++) {
        load_help_message_group(k);
        j = 0;
        if (title_help_state.count > 0) {
            text = help_msgs_load;
            adj = ((s32)text) - 8;
            {
                do {
                    text[j].text += adj;
                    j++;
                } while (j < title_help_state.count);
            }
        }
    }

    load_help_message_group(0);
    cnt = (offset = resident_class_slot_by_id[MOBY_CLASS_MENU_PANEL]);
    if (cnt >= 0) {
        moby_class_resources[cnt]->sounds = (struct VoiceDefinition *)D_E1_00186160;
        moby_class_resources[cnt]->sound_count = 5;
    }
}
