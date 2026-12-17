/* The JP version. The shared one, in src/game/system/space.c, says what it does. */
void initialize_level_runtime(void) {
    s64 tex0[4];
    SpaceArchive *archive;
    s32 data;
    s32 class_texture_data;
    ClassTextureRow *class_textures;
    ClassTextureRow *unused_row;
    s32 *output;
    SpaceClassRow *class_row;
    s32 *texture_offsets;
    s32 language;
    s32 archive_bytes;
    u8 *memory;
    s32 *scene_offsets;
    s32 *scene_offset;
    SceneChunk *packed;
    s32 n;
    s32 k;
    s32 chunk;
    s32 gs_cursor;
    s32 scene;
    s32 draw_list;

    level_render_state.stage = SPACE_FLIGHT_IN_SPACE;
    level_render_state.timer = -1;
    gFade = 1.0f;
    g_hero_moby = 0;
    current_vu_chain = 0x100000;
    space_load_in_progress_m = 0;
    white_fade_level = 0;
    InitMemSlots();
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_base;
    g_gs_texture_allocation_start = g_gs_texture_allocation_base;
    FastMemSet(coll_output_aux_buffer, 0x87654321, 16);
    FastMemSet(resident_class_slot_by_id, -1, 2048);
    FastMemSet(resident_class_material_maps, -1, 3584);
    FastMemSet(resident_class_original_field_2c, 0, 224);
    InitViewContext();
    UpdateViewContext();
    VU1_initChain();
    submit_audio_stream_io_request(level_resource_buffers.assets + 4194304, disc_table.unk13B8.sector,
                                   disc_table.unk13B8.size);
    FadeToBlack(scale_game_frame_count(12));
    sce_cd_sync_s(0);
    flush_cache(0);
    archive_bytes = fast_decompress(level_resource_buffers.assets + 4194304, level_resource_buffers.assets);
    flush_cache(0);
    archive = (SpaceArchive *)level_resource_buffers.assets;
    upload_texture_images((s32)archive + archive->textures, archive->texture_count,
                          (s32)archive + archive->texture_rows);
    data = (s32)archive + archive->data;
    class_texture_data = data + archive->class_texture_data;
    special_material_template[0] =
        (s32)((g_gs_texture_allocation_base + archive->special_image) >> 8) | 0x1D308000 | ((s64)0xB800 << 19) |
        ((s64)((g_gs_texture_allocation_base + archive->special_palette) >> 8) << 37) | 0x8000000000000000LL;
    special_material_template[1] = 0x0000FFA0000000E0LL;
    special_material_template[2] = 0x0040000400004000LL;
    class_textures = (ClassTextureRow *)((s32)archive + archive->class_textures);
    resident_indexed_texture_count = archive->class_texture_count;
    for (n = 0; n < resident_indexed_texture_count; n++) {
        moby_texture_lookup_table[n] =
            class_texture_data + class_textures[n].offset + (log2dim(class_textures[n].width) << 28);
    }
    FastMemCopy(resident_indexed_textures, class_textures, resident_indexed_texture_count * 16);
    relocate_sky_definition(data + archive->sky);
    class_row = (SpaceClassRow *)((s32)archive + archive->classes);
    resident_moby_class_count = 0;
    for (k = 0; k < archive->class_count; k++) {
        register_moby_class(class_row->offset == 0 ? 0 : data + class_row->offset,
                            (s32)archive + archive->class_textures, (s32)class_row->textures, class_row->oclass);
        class_row++;
    }
    level_texture_payload_address = data + archive->material_data;
    unpack_point_records((s32)archive + archive->points, archive->point_count);
    {
        s32 particle_data_base = data + archive->particle_data;
        s32 particle_entries = (s32)archive + archive->particles;

        ParseParticleTexs((s32)archive + archive->particle_rows, particle_data_base, particle_entries,
                          archive->particle_count);
    }
    texture_offsets = (s32 *)(data + archive->planet_textures);
    language = 5;
    upload_mip_texture((s32)texture_offsets + texture_offsets[g_current_level_index_m + 1], tex0);
    resident_quad_texture = tex0[0];
    upload_mip_texture((s32)texture_offsets + texture_offsets[language * 19 + g_current_level_index_m + 20], tex0);
    gs_cursor = g_gs_texture_allocation_cursor + 8192;
    memory = level_resource_buffers.assets + archive_bytes;
    g_gs_texture_allocation_cursor = gs_cursor;
    level_resource_buffers.assets_end = (s32)memory;
    g_gs_texture_allocation_start = gs_cursor;
    resident_banner_texture = tex0[0];
    FastMemZero16(point_lights, 256);
    FastMemZero16(point_light_data, 384);
    FastMemZero16(dir_lights, 1024);
    FastMemCopy(dir_lights, default_directional_light_template, 64);
    resident_object_pool = memory;
    FastMemSet(memory, 0, 16384);
    memory += 16384;
    moby_instance_end = resident_object_pool;
    resident_object_pool[32] = MOBY_LIST_END;
    g_moby_vars = memory;
    memory += 8192;
    part_instance_pool = memory;
    part_slot_high_water = -1;
    moby_instance_perm_end = resident_object_pool + 16128;
    part_slot_search_start = 0;
    part_active_count = 0;
    FastMemZero16(part_slot_bitmap, 512);
    ResetDrawGlobals();
    occl_fog_count = 500;
    part_clip_dist = 2048000;
    scene = (rand() >> 16) & 3;
    level_render_state.scenes_done = 0;
    level_render_state.scene = scene;
    level_render_state.trail_newest = 0;
    level_render_state.trail_count = 0;
    qcopy(&resident_quad_pos, &resident_quad_start_pos);
    if (g_current_level_index_m == LEVEL_VELDIN1 ||
        (g_current_level_index_m == LEVEL_NOVALIS && level_available[LEVEL_KERWAN] == 0)) {
        level_render_state.scene = SPACE_SCENE_ARRIVES;
        level_render_state.scenes_done = 2;
    }
    FastMemSet(&SEQUENCE, 0, 448);
    FastMemSet(level_init_cleared_block, 0, 64);
    FastMemSet(level_init_cleared_block2, 0, 64);
    scene_offsets = archive->scenes;
    draw_list = current_vu_chain - 0x60000;
    scene_offset = &scene_offsets[level_render_state.scene];
    SEQUENCE.memory = level_resource_buffers.draw_lists[0] + draw_list;
    SEQUENCE.memory2 = level_resource_buffers.draw_lists[1] + draw_list;
    current_vu_chain = draw_list;
    packed = (SceneChunk *)(data + archive->scenes[level_render_state.scene]);
    for (chunk = 0; chunk < SCENE_CHUNKS && packed->size != 0; chunk++) {
        {
            s32 chunk_offset = packed->offset + 2048;
            SEQUENCE.packed_chunks[chunk] = data + *scene_offset + chunk_offset;
        }
        packed++;
    }
    parse_space_scene_chunk(0);
    sound_bank_handle = 0xFFFFFFFF;
    snd_BankLoadFromEE_CB(data + archive->sounds, store_sound_bank_handle_callback, (u32)&sound_bank_handle);
    do {
        flush_cache(0);
        sce_gs_sync_v(0);
        snd_FlushSoundCommands();
    } while (sound_bank_handle == 0xFFFFFFFF);
    snd_ResolveBankXREFS();
}
