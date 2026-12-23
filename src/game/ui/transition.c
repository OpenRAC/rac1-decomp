/*
 * The title screen: loading it, drawing it and running it until the player starts a game. The scene behind the menu
 * is one of the space flights (space.c), so this file also sets up a small level for it: fog, lights, ties, shrubs,
 * mobys and particles.
 *
 * startlevel (system/bmain.c) calls transition_do_transition once after start-up. It returns when a
 * new or a loaded game has asked for its level (space_load_pending). See docs/game/ui.md.
 *
 * transition.cpp in the original source; text 0x1E9E70-0x1EC038. Name and boundary from the NTSC split of this
 * game, mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/data/game_ui_transition.h"
#include "structs/disc.h"
#include "callees.h"
#include "structs/moby.h"
#include "structs/misc.h"
#include "structs/camera.h"
#include "structs/collision.h"
#include "structs/debug_menu.h"
#include "structs/draw.h"
#include "structs/cutscene.h"
#include "structs/help.h"
#include "structs/level_geometry.h"
#include "structs/level_memory.h"
#include "structs/pad.h"
#include "structs/sky.h"
#include "structs/view.h"
#include "structs/voice.h"
#include "enums/game_mode.h"
#include "enums/moby_class.h"
#include "game/math/fastfunc.h"
#include "game/render/skyfunc.h"
#include "game/audio/stream.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "game/audio/sound.h"
#include "game/render/vuchain.h"
#include "game/ui/hud.h"
#include "game/system/stub.h"
#include "core/sound/989snd.h"
#include "game/system/loaders.h"
#include "game/render/framebuf.h"
#include "core/gs/put_draw_env.h"
#include "game/ui/pause.h"
#include "core/gs/vif1_gif_reset.h"
#include "core/gs/def_load_image.h"
#include "game/ui/menu.h"
#include "core/gs/load_image.h"
#include "core/gs/gparam.h"
#include "game/render/tiefunc.h"
#include "game/system/stash.h"
#include "game/render/tfragfunc.h"
#include "game/render/shrubfunc.h"
#include "game/system/bmain.h"
#include "game/gameplay/freeze.h"
#include "game/system/memcard.h"
#include "game/system/pad.h"
#include "game/system/initonce.h"
#include "structs/gs_packet.h"
#include "structs/level_file.h"

extern int depth_buffer_address MACRO_ADDR;

/* Draws the sky, and then sets the depth test for everything in front of it. */
void Transition_DrawSky(void) {
    SetupSkyGifPaging();
    draw_sky_and_stars();
    DoSkyGifPaging();
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    VU1_addGSregister(GS_REG_ZBUF, GS_ZBUF_24(depth_buffer_address));
}

/* The file with the parts of a level. Each is the offset of a part from the start of the file. */
typedef struct {
    int settings; /* 0x00 colours and fog */
    int dir_lights; /* 0x04 */
    unsigned char pad08[44];
    int ties; /* 0x34 */
    unsigned char pad38[4];
    int shrubs; /* 0x3C */
} LevelPartsHeader;

/* Memory for the mobys of a scene, behind the parts of the level. */
#define SCENE_MOBYS 64
#define SCENE_MOBY_VARS_SIZE 0x2000
#define SCENE_PARTICLES_SIZE 0x20000

#define MAX_DIR_LIGHTS 12
#define SHRUB_COLORS 24
#define MIN_SHRUB_DISTANCE 16.0f
#define FLAT_SHRUB_RANGE 24.0f
/* The numbers of the tfrags for the light code: as many at a time as fit in 2 KB of the scratchpad, from 12 KB on. */
#define TFRAG_LIST (SCRATCHPAD + 12288)
#define TFRAG_LIST_SIZE 1023
/* A list of numbers for the light code ends with this. */
#define LIST_END 0xFFFF
/* Moves an address up to a multiple of 64. */
#define ALIGN_64(p) ((unsigned char *)(((unsigned int)(p) + 63) & ~63U))

extern int truncate_float_to_s32(float);

extern int pal_mode MACRO_ADDR;
extern float frame_scale MACRO_ADDR;
extern int requested_video_mode MACRO_ADDR;
extern unsigned char *level_resource_buffers_data_end;
extern unsigned char g_hero[];
extern CameraSystem gCamera;
extern unsigned char level_start_cleared_state[];
extern CollisionHit coll_output;
extern unsigned char image_clear_buffer[];
extern unsigned char coll_output_aux_buffer[];
extern unsigned char moby_grids[];
extern unsigned char moby_grid_block_bitmap[];
extern ViewParams view_context;
extern int level_fog MACRO_ADDR;
extern int fog_color_green MACRO_ADDR;
extern int fog_color_blue MACRO_ADDR;
extern float fog_near_distance MACRO_ADDR;
extern float fog_far_distance MACRO_ADDR;
extern float fog_near_intensity MACRO_ADDR;
extern float fog_far_intensity MACRO_ADDR;
extern float tfrag_draw_distance MACRO_ADDR;
extern float tie_draw_distance MACRO_ADDR;
extern float occl_fog_density_set MACRO_ADDR;
extern int occl_fog_count MACRO_ADDR;
extern int part_clip_dist MACRO_ADDR;
extern unsigned char frame_vu0_micro_program[];
extern unsigned char point_lights[];
extern unsigned char point_light_data[];
extern unsigned char dir_lights[];
extern char too_many_directional_lights_message[];
extern int tfrag_render_record_count MACRO_ADDR;
extern TfragRecord *tfrag_render_records MACRO_ADDR;
extern int tie_count MACRO_ADDR;
extern TieInstance *ties MACRO_ADDR;
extern TieInstance *ties_end MACRO_ADDR;
extern TieMatrix *tie_data_table MACRO_ADDR;
extern unsigned char object_render_class_slot_by_id[];
extern ObjectRenderClass *object_render_classes[];
extern unsigned char shrub_render_class_slot_by_id[];
extern ShrubClass *shrub_render_classes[];
extern int shrub_count MACRO_ADDR;
extern ShrubInstance *shrubs MACRO_ADDR;
extern ShrubInstance *shrubs_end MACRO_ADDR;
extern ShrubMatrix *shrub_data_table MACRO_ADDR;
extern unsigned char *shrub_colors MACRO_ADDR;
extern struct DmaTag shrub_color_dma_ref_tag;
extern Moby *moby_instances MACRO_ADDR;
extern Moby *moby_instance_end MACRO_ADDR;
extern Moby *moby_instance_perm_end MACRO_ADDR;
extern unsigned char *g_moby_vars MACRO_ADDR;
extern unsigned char *part_instance_pool MACRO_ADDR;
extern int part_slot_search_start MACRO_ADDR;
extern int part_slot_high_water MACRO_ADDR;
extern int part_active_count MACRO_ADDR;
extern unsigned char part_slot_bitmap[];
extern DebugMenu debug_menu_state;
extern int world_update_time MACRO_ADDR;
extern float gFade MACRO_ADDR;

/* Sets up everything that a level needs from its file: fog, lights, ties and shrubs, and then room for the mobys and
   the particles. Puts all of it behind the file in memory, and returns where that ends. */
unsigned char *initialize_level_render_state(LevelPartsHeader *hdr) {
    unsigned char *p;
    unsigned char *settings;
    unsigned char *lights;
    unsigned char *tie_file;
    unsigned char *shrub_file;
    unsigned short *tfrag_list;
    unsigned short *tie_list;
    unsigned short *shrub_list;
    int n;
    int i;
    int i0;
    int i1;
    int i2;
    int i3;
    int i5;
    int i6;
    int j;
    int k;
    int occlusion;
    int slot;
    int last_tie_slot;
    int last_shrub_slot;
    int ties_size;
    int tie_matrices_size;
    int shrubs_size;
    int shrub_matrices_size;
    int shrub_colors_size;
    int red;
    int green;
    int blue;
    int width;
    int height;
    float longest;
    float mean_width;
    float length_z;
    float len0;
    float len1;
    float len2;
    float nearest;
    TieInstance *tie;
    TieMatrix *tie_matrix;
    ShrubInstance *shrub;
    ShrubMatrix *shrub_matrix;
    Moby *moby;
    TieInstance *o;
    MatrixRow *row1;
    MatrixRow *row2;
    MatrixRow *row3;
    MatrixRowInt *shrub_row1;
    MatrixRowInt *shrub_row2;
    MatrixRow *shrub_row3;

    /* Clears what the last level left: the hero, the camera, the grids of the mobys. */
    p = level_resource_buffers_data_end;
    FastMemSet(g_hero, 0, 8976);
    FastMemSet(&gCamera, 0, sizeof(CameraSystem));
    FastMemSet(level_start_cleared_state, 0, 384);
    if (pal_mode != 0) {
        if (frame_scale == 1.0f) {
            set_video_timing(1);
        }
    } else if (frame_scale != 1.0f) {
        set_video_timing(0);
    }
    *(unsigned char *)&requested_video_mode = *(unsigned char *)&pal_mode;
    coll_output.memory = image_clear_buffer;
    coll_output.mobys = coll_output_aux_buffer;
    coll_output.next_moby = 0;
    coll_output.flags = 0;
    coll_output.next_message = 0;
    FastMemZero16(moby_grids, 0x10000);
    FastMemZero16(moby_grid_block_bitmap, 96);

    /* The settings of the level: the background and the fog. */
    settings = (unsigned char *)hdr + hdr->settings;
    view_context.background[0] = *(int *)settings;
    settings += 4;
    view_context.background[1] = *(int *)settings;
    settings += 4;
    view_context.background[2] = *(int *)settings;
    settings += 4;
    *(unsigned char *)&level_fog = *settings;
    settings += 4;
    *(unsigned char *)&fog_color_green = *settings;
    settings += 4;
    *(unsigned char *)&fog_color_blue = *settings;
    settings += 4;
    fog_near_distance = ((float *)settings)[0];
    fog_far_distance = ((float *)settings)[1];
    fog_near_intensity = ((float *)settings)[2];
    fog_far_intensity = ((float *)settings)[3];
    UpdateFog();
    /* So far away things are still drawn. The first and the last are in 1/1024. */
    tfrag_draw_distance = 500.0f * 1024;
    tie_draw_distance = 720.0f;
    occl_fog_density_set = 500.0f;
    occl_fog_count = 500;
    part_clip_dist = 2000 * 1024;
    SetBackgroundColor(view_context.background[0], view_context.background[1], view_context.background[2]);
    VU0_loadMicroProgram(frame_vu0_micro_program);
    /* The lights. */
    FastMemZero16(point_lights, 256);
    FastMemZero16(point_light_data, 384);
    FastMemZero16(dir_lights, 1024);

    lights = (unsigned char *)hdr + hdr->dir_lights;
    n = *(int *)lights;
    lights += 16;
    if (n >= MAX_DIR_LIGHTS) {
        STUB_printf(too_many_directional_lights_message);
        n = MAX_DIR_LIGHTS;
    }
    if (n != 0) {
        copy_memory_aligned(dir_lights, lights, n * 64);
    }

    /* The ground (tfrags): lights all of it, one list after the other. */
    for (i0 = 0; i0 < tfrag_render_record_count; i0++) {
        tfrag_render_records[i0].point_lights = NO_POINT_LIGHTS;
    }
    i1 = 0;
    while (i1 < tfrag_render_record_count) {
        tfrag_list = (unsigned short *)TFRAG_LIST;
        for (j = 0; j < TFRAG_LIST_SIZE && i1 < tfrag_render_record_count; j++, i1++) {
            *tfrag_list++ = (unsigned short)i1;
        }
        *tfrag_list = LIST_END;
        LightTfrags((void *)TFRAG_LIST);
    }

    /* The ties: a record for each and a matrix, from the file. Each knows its class, and each class its first tie. */
    tie_file = (unsigned char *)hdr + hdr->ties;
    tie_count = *(int *)tie_file;
    tie_file += 16;
    ties = (TieInstance *)p;
    ties_size = tie_count * sizeof(TieInstance);
    p += ties_size;
    if (tie_count != 0) {
        FastMemSet(ties, 0, ties_size);
    }
    tie_matrices_size = tie_count * sizeof(TieMatrix);
    p = ALIGN_64(p);
    tie_data_table = (TieMatrix *)p;
    p += tie_matrices_size;
    if (tie_count != 0) {
        FastMemSet(tie_data_table, 0, tie_matrices_size);
    }
    last_tie_slot = -1;
    ties_end = &ties[tie_count];
    for (i2 = 0; i2 < tie_count; i2++) {
        tie = &ties[i2];
        tie_matrix = &tie_data_table[i2];
        tie->class_slot = object_render_class_slot_by_id[((LevelTieRecord *)tie_file)->class_id];
        /* The file has all ties of one class after each other. */
        if (tie->class_slot != last_tie_slot) {
            object_render_classes[tie->class_slot]->first_instance = tie;
            object_render_classes[tie->class_slot]->instance_count = 0;
            last_tie_slot = tie->class_slot;
        }
        object_render_classes[tie->class_slot]->instance_count++;
        tie->matrix = tie_matrix;
        tie->draw_distance = (float)((LevelTieRecord *)tie_file)->draw_distance;
        tie->point_lights = NO_POINT_LIGHTS;
        tie->light_changed = 0;
        tie->dir_lights = 0;
        occlusion = ((LevelTieRecord *)tie_file)->occlusion;
        qcopy(tie_matrix, ((LevelTieRecord *)tie_file)->matrix[0]);
        row1 = &tie_matrix->axes[1];
        qcopy(row1, ((LevelTieRecord *)tie_file)->matrix[1]);
        row2 = &tie_matrix->axes[2];
        qcopy(row2, ((LevelTieRecord *)tie_file)->matrix[2]);
        row3 = &tie_matrix->pos;
        qcopy(row3, ((LevelTieRecord *)tie_file)->matrix[3]);
        tie->occlusion = (short)occlusion;
        tie_file += sizeof(LevelTieRecord);
        tie_matrix->pos.w = object_render_classes[tie->class_slot]->unit;
        transform_vector_by_basis(tie, object_render_classes[tie->class_slot]->center, tie_matrix);
        longest = FastVecLength(tie_matrix);
        len1 = FastVecLength(row1);
        longest = max_float(longest, len1);
        len2 = FastVecLength(row2);
        longest = max_float(longest, len2);
        tie->radius = object_render_classes[tie->class_slot]->radius * longest;
        scale_vector(tie, tie, tie_matrix->pos.w);
        FastVecAdd(tie, tie, row3);
        tie_data_table[i2].axes[0].w = 1.0f / FastVecLength(&tie_data_table[i2].axes[0]);
        tie_data_table[i2].axes[1].w = 1.0f / FastVecLength(&tie_data_table[i2].axes[1]);
        tie_data_table[i2].axes[2].w = 1.0f / FastVecLength(&tie_data_table[i2].axes[2]);
        copy_memory_aligned(tie_matrix->colors, tie_file, sizeof(tie_matrix->colors));
        tie_file += sizeof(tie_matrix->colors);
        tie->dir_lights = *(unsigned short *)tie_file;
        tie_file += 16;
    }
    tie_list = (unsigned short *)SCRATCHPAD;
    for (i3 = 0; i3 < tie_count; i3++) {
        *tie_list++ = (unsigned short)i3;
    }
    *tie_list = LIST_END;
    LightTies((void *)SCRATCHPAD);

    /* The shrubs, in the same way. They have a room for their colours too. */
    shrub_file = (unsigned char *)hdr + hdr->shrubs;
    shrub_count = *(int *)shrub_file;
    shrub_file += 16;
    shrubs = (ShrubInstance *)p;
    shrubs_size = shrub_count * sizeof(ShrubInstance);
    p += shrubs_size;
    if (shrub_count != 0) {
        FastMemSet(shrubs, 0, shrubs_size);
    }
    p = ALIGN_64(p);
    shrub_data_table = (ShrubMatrix *)p;
    shrub_matrices_size = shrub_count * sizeof(ShrubMatrix);
    p += shrub_matrices_size;
    if (shrub_count != 0) {
        FastMemSet(shrub_data_table, 0, shrub_matrices_size);
    }
    shrub_colors = p;
    shrub_colors_size = shrub_count * (SHRUB_COLORS * 4);
    p += shrub_colors_size;
    p = ALIGN_64(p);
    if (shrub_count != 0) {
        FastMemSet(shrub_colors, 0, shrub_colors_size);
    }
    last_shrub_slot = -1;
    shrub_color_dma_ref_tag.addr = (int)shrub_colors;
    shrubs_end = shrubs + shrub_count;

    for (i = 0; i < shrub_count; i++) {
        shrub = &shrubs[i];
        shrub_matrix = &shrub_data_table[i];
        slot = shrub_render_class_slot_by_id[((LevelShrubRecord *)shrub_file)->class_id];
        shrub->class_slot = (unsigned char)slot;
        if (slot != last_shrub_slot) {
            last_shrub_slot = slot;
            shrub_render_classes[slot]->first_instance = shrub;
            shrub_render_classes[slot]->instance_count = 0;
        }
        shrub_render_classes[slot]->instance_count++;
        shrub->index = (short)i;
        shrub->draw_distance = ((LevelShrubRecord *)shrub_file)->draw_distance;
        if (shrub->draw_distance < MIN_SHRUB_DISTANCE) {
            shrub->draw_distance = MIN_SHRUB_DISTANCE;
        }
        shrub->light_changed = 0;
        shrub->point_lights = NO_POINT_LIGHTS;
        if (shrub_render_classes[slot]->flat_picture != 0) {
            /* The flat picture must show for FLAT_SHRUB_RANGE before the shrub is gone. */
            shrub->flat_distance = (unsigned char)truncate_float_to_s32(*shrub_render_classes[slot]->flat_picture);
            nearest = IntToFloat(shrub->flat_distance) + FLAT_SHRUB_RANGE;
            if (shrub->draw_distance < nearest) {
                shrub->draw_distance = nearest;
            }
        }
        qcopy(shrub_matrix, ((LevelShrubRecord *)shrub_file)->matrix[0]);
        shrub_row1 = &shrub_matrix->y_axis;
        qcopy(shrub_row1, ((LevelShrubRecord *)shrub_file)->matrix[1]);
        shrub_row2 = &shrub_matrix->z_axis;
        qcopy(shrub_row2, ((LevelShrubRecord *)shrub_file)->matrix[2]);
        shrub_row3 = &shrub_matrix->pos;
        qcopy(shrub_row3, ((LevelShrubRecord *)shrub_file)->matrix[3]);
        shrub_file += sizeof(LevelShrubRecord);
        shrub_matrix->pos.w = shrub_render_classes[slot]->unit;
        len0 = FastVecLength(shrub_matrix);
        len1 = FastVecLength(shrub_row1);
        mean_width = (len0 + len1) * 0.5f;
        length_z = FastVecLength(shrub_row2);
        width = truncate_float_to_s32(mean_width * 4096.0f);
        height = truncate_float_to_s32(length_z * 4096.0f);
        if (width > 0x10000) {
            width = 0x10000;
        }
        if (height > 0x10000) {
            height = 0x10000;
        }
        shrub_matrix->z_axis.w = (int)((unsigned int)width | ((unsigned int)height << 16));
        red = *(int *)shrub_file;
        shrub_file += 4;
        green = *(int *)shrub_file;
        shrub_file += 4;
        blue = *(int *)shrub_file;
        shrub_file += 8;
        green = (int)(((unsigned int)green << 8) | 0x80000000U);
        shrub_matrix->x_axis.w = (int)(((unsigned int)blue << 16) | (unsigned int)green | (unsigned int)red);
        shrub->dir_lights = *(unsigned short *)shrub_file;
        shrub_file += 16;
        transform_vector_by_basis(shrub, shrub_render_classes[slot], shrub_matrix);
        longest = FastVecLength(shrub_matrix);
        len1 = FastVecLength(shrub_row1);
        longest = max_float(longest, len1);
        len2 = FastVecLength(shrub_row2);
        longest = max_float(longest, len2);
        shrub->radius = shrub_render_classes[slot]->radius * longest;
        scale_vector(shrub, shrub, shrub_matrix->pos.w);
        FastVecAdd(shrub, shrub, shrub_row3);
    }
    shrub_list = (unsigned short *)SCRATCHPAD;
    for (i5 = 0; i5 < shrub_count; i5++) {
        *shrub_list++ = (unsigned short)i5;
    }
    *shrub_list = LIST_END;
    LightShrubs((void *)SCRATCHPAD);

    /* LightShrubs gave each shrub 24 colours. The flat picture uses the mean of them. */
    for (i6 = 0; i6 < shrub_count; i6++) {
        unsigned char *color;
        int red_sum;
        int green_sum;
        int blue_sum;

        color = shrub_colors + i6 * (SHRUB_COLORS * 4);
        red_sum = 0;
        green_sum = 0;
        blue_sum = 0;
        for (k = 0; k < SHRUB_COLORS; k++) {
            red_sum += color[0];
            green_sum += color[1];
            blue_sum += color[2];
            color += 4;
        }
        red_sum /= SHRUB_COLORS;
        green_sum /= SHRUB_COLORS;
        blue_sum /= SHRUB_COLORS;
        /* KEPT: y_axis.w; written by its name, the loop reads shrub_colors only once. */
        ((int *)&shrub_data_table[i6])[7] = (blue_sum << 16) | (green_sum << 8) | red_sum;
    }

    /* Room for the mobys of the level and their data, and for the particles. */
    moby_instances = (Moby *)p;
    FastMemSet(p, 0, SCENE_MOBYS * sizeof(Moby));
    p += SCENE_MOBYS * sizeof(Moby);
    moby_instance_end = moby_instances;
    moby_instances->state = MOBY_LIST_END;
    g_moby_vars = p;
    p += SCENE_MOBY_VARS_SIZE;
    part_instance_pool = p;
    moby_instance_perm_end = &moby_instances[SCENE_MOBYS - 1];
    p += SCENE_PARTICLES_SIZE;
    part_slot_high_water = -1;
    part_slot_search_start = 0;
    part_active_count = 0;
    FastMemZero16(part_slot_bitmap, 512);
    /* Nothing is hidden by walls yet: all counts as visible from everywhere. */
    for (moby = moby_instances; moby != moby_instance_perm_end; moby++) {
        moby->occlusion = OCCLUSION_ALWAYS_VISIBLE;
    }
    for (o = ties; o != ties_end; o++) {
        o->occlusion = OCCLUSION_ALWAYS_VISIBLE;
    }
    for (i0 = 0; i0 < tfrag_render_record_count; i0++) {
        tfrag_render_records[i0].occlusion = OCCLUSION_ALWAYS_VISIBLE;
    }
    debug_menu_state.occlusion_mode = 0;
    ResetDrawGlobals();
    reset_pad_history();
    enable_font_color_codes();
    world_update_time = 0;
    gFade = 1.0f;
    return p;
}

/* The start of the file of the title screen. Offsets are from here, or from `data` where the comment says so. */
typedef struct {
    s32 textures;
    s32 data; /* 0x04 */
    s32 texture_count;
    s32 texture_table; /* 0x0C */
    s32 tfrags; /* 0x10 in data */
    s32 sky; /* in data */
    s32 moby_class_count; /* 0x18 */
    s32 moby_classes;
    s32 tie_class_count; /* 0x20 */
    s32 tie_classes;
    s32 shrub_class_count; /* 0x28 */
    s32 shrub_classes;
    s32 tfrag_texture_count; /* 0x30 */
    s32 tfrag_textures;
    s32 moby_texture_count; /* 0x38 */
    s32 moby_textures;
    s32 tie_texture_count; /* 0x40 */
    s32 tie_textures;
    s32 shrub_texture_count; /* 0x48 */
    s32 shrub_textures;
    s32 particle_texture_count; /* 0x50 */
    s32 particle_textures;
    s32 effect_texture_count; /* 0x58 */
    s32 effect_textures;
    s32 texture_images; /* 0x60 in data */
    s32 particle_images; /* in data */
    s32 texture_payload; /* 0x68 in data */
    s32 particle_table;
    s32 special_image; /* 0x70 in GS memory, from the first texture */
    s32 special_palette; /* 0x74 the same */
    s32 x78;
    s32 parts; /* 0x7C in data: LevelPartsHeader */
    s32 scene; /* 0x80 in data: SceneChunkEntry */
    s32 logo; /* 0x84 in data */
} TitleScreenHeader;
typedef struct {
    s32 offset; /* from the end of the first 2048 bytes */
    s32 size; /* 0 at the end of the list */
} SceneChunkEntry;

/* GS memory from here on is for textures. */
#define TITLE_TEXTURES 0x2C0000
/* Every part of a scene is unpacked to a buffer of this size. */
#define SCENE_CHUNK_SIZE 0x40000
#define DISC_SECTOR_SIZE 2048
#define LANGUAGES 8
#define LOGO_WIDTH 256
#define LOGO_HEIGHT 128
#define TITLE_PACKED ((u8 *)0x1400000) /* the packed file is read here */
#define SCENE_CHUNKS 70
#define SEQUENCE_CLEARED 448 /* the part of a CutsceneState that starts from 0 */

extern struct DiscTable disc_table;
extern s32 g_gs_texture_allocation_cursor MACRO_ADDR;
extern s32 g_gs_texture_allocation_start MACRO_ADDR;
extern s32 g_gs_texture_allocation_base MACRO_ADDR;
/* KEPT: the functions below read these in another way. */
extern s64 intro_overlay_tex0_store __asm__("D_0015F048") MACRO_ADDR;
extern HelpText *help_msgs_load __asm__("D_0015F780") MACRO_ADDR;
extern s32 intro_overlay_timer MACRO_ADDR;
extern s32 help_msg_data MACRO_ADDR;
extern s32 help_offset_table MACRO_ADDR;
extern s32 level_texture_payload_address MACRO_ADDR;
extern s32 resident_moby_class_count MACRO_ADDR;
extern s32 resident_indexed_texture_count MACRO_ADDR;
extern s32 registered_shrub_render_class_count MACRO_ADDR;
extern s32 shrub_render_texture_definition_count MACRO_ADDR;
extern s32 tfrag_texture_definition_count MACRO_ADDR;
extern s32 current_vu_chain MACRO_ADDR;
extern s32 registered_object_render_class_count MACRO_ADDR;
extern s32 object_render_texture_definition_count MACRO_ADDR;
extern u8 menu_panel_sound_defs[];
extern u8 level_init_cleared_block[];
extern CutsceneState render_sequence;
extern LevelMemory level_resource_buffers;
extern HelpState g_help_state;
extern u64 special_material_template[];
extern MobyClass *moby_class_resources[];
extern u8 resident_class_slot_by_id[];
extern s32 moby_texture_lookup_table[];
extern s32 resident_class_file_callbacks[];
extern u8 resident_class_material_maps[];
extern s32 shrub_render_texture_lookup_table[];
extern s32 tfrag_texture_size_table[];
extern s32 object_render_texture_lookup_table[];

extern void load_help_message_group(int language);

extern void start_audio_stream_read(u8 *, s32, s32);
extern unsigned int Load(u8 *, s32, s32);
extern void update_audio_stream_until_idle(s32);

/* A texture in the lookup tables: its address, with log2 of its width in the top four bits. */
#define TEXTURE_LOOKUP(images, texture) ((((s32)(images)) + (texture).pixels) + (log2dim((texture).width) << 28))

/* Loads the title screen: its textures and classes, its level parts, the scene that flies through them, the logo, and
   the help texts of every language.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/gameplay/state/transition_load_wad.c, transition_load_wad. */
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
    LevelTextureRow *textures;
    LevelTextureRow *table;
    u8 *particle_images;
    s32 particle_textures;
    s32 offset;
    LevelClassRow *class_entry;
    LevelShrubClassRow *shrub_class;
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
    current_vu_chain = 1024 * 1024;
    g_gs_texture_allocation_base = TITLE_TEXTURES;
    g_gs_texture_allocation_start = TITLE_TEXTURES;
    g_gs_texture_allocation_cursor = TITLE_TEXTURES;
    FastMemSet(coll_output_aux_buffer, 0x87654321, 16);
    FastMemSet(resident_class_slot_by_id, -1, k_800);
    FastMemSet(resident_class_material_maps, -1, 3584);
    FastMemSet(resident_class_file_callbacks, 0, 224);
    InitViewContext();
    UpdateViewContext();
    VU1_initChain();
    start_audio_stream_read(TITLE_PACKED, disc_table.title_screen.sector, disc_table.title_screen.size);
    update_audio_stream_until_idle(1);
    flush_cache(0);
    size = fast_decompress(TITLE_PACKED, level_resource_buffers.assets);
    flush_cache(0);
    hdr = (TitleScreenHeader *)level_resource_buffers.assets;
    upload_texture_images(((u8 *)hdr) + hdr->textures, hdr->texture_count, ((u8 *)hdr) + hdr->texture_table);
    /* The registers of the texture that mirrors its surroundings (TEXTURE_MIRROR in loaders.c). */
    tex0_low = ((s64)((g_gs_texture_allocation_base + hdr->special_image) >> 8)) |
               (s32)(GS_TEX0_BUFFER_WIDTH(128 / 64) | GS_TEX0_PIXELS(GS_PIXELS_8) | GS_TEX0_WIDTH_LOG2(7));
    tex0_palette = (((s64)((g_gs_texture_allocation_base + hdr->special_palette) >> 8)) << 37) |
                   (s64)(GS_TEX0_HEIGHT_LOG2(7) | GS_TEX0_HAS_ALPHA);
    data = ((u8 *)hdr) + hdr->data;
    images = data + hdr->texture_images;
    special_material_template[0] = (tex0_low | tex0_palette) | (s64)GS_TEX0_LOAD_PALETTE;
    special_material_template[1] = 0xFFA0000000E0; /* TEX1: linear filter */
    special_material_template[2] = 0x0040000400004000; /* MIPTBP1: no smaller copies */
    textures = (LevelTextureRow *)(((u8 *)hdr) + hdr->tfrag_textures);
    tfrag_texture_definition_count = hdr->tfrag_texture_count;
    for (i = 0; i < tfrag_texture_definition_count; i++) {
        tfrag_texture_size_table[i] = TEXTURE_LOOKUP(images, textures[i]);
    }
    table = (LevelTextureRow *)(((u8 *)hdr) + hdr->moby_textures);
    resident_indexed_texture_count = hdr->moby_texture_count;
    for (k = 0; k < resident_indexed_texture_count; k++) {
        moby_texture_lookup_table[k] = TEXTURE_LOOKUP(images, table[k]);
    }
    table = (LevelTextureRow *)(((u8 *)hdr) + hdr->tie_textures);
    object_render_texture_definition_count = hdr->tie_texture_count;
    for (k = 0; k < object_render_texture_definition_count; k++) {
        object_render_texture_lookup_table[k] = TEXTURE_LOOKUP(images, table[k]);
    }
    table = (LevelTextureRow *)(((u8 *)hdr) + hdr->shrub_textures);
    shrub_render_texture_definition_count = hdr->shrub_texture_count;
    for (k = 0; k < shrub_render_texture_definition_count; k++) {
        shrub_render_texture_lookup_table[k] = TEXTURE_LOOKUP(images, table[k]);
    }
    initialize_tfrag_render_data(data + hdr->tfrags, ((u8 *)hdr) + hdr->tfrag_textures);
    relocate_sky_definition(data + hdr->sky);
    class_entry = (LevelClassRow *)(((u8 *)hdr) + hdr->moby_classes);
    resident_moby_class_count = 0;
    registered_object_render_class_count = 0;
    registered_shrub_render_class_count = 0;
    for (k = 0; k < hdr->moby_class_count; k++) {
        register_moby_class((class_entry->data != 0) ? (data + class_entry->data) : (0),
                            ((u8 *)hdr) + hdr->moby_textures, class_entry->textures, class_entry->class_id);
        class_entry++;
    }

    class_entry = (LevelClassRow *)(((u8 *)hdr) + hdr->tie_classes);
    for (k = 0; k < hdr->tie_class_count; k++) {
        register_object_render_class(data + class_entry->data, ((u8 *)hdr) + hdr->tie_textures, class_entry->textures,
                                     class_entry->class_id);
        class_entry++;
    }

    shrub_class = (LevelShrubClassRow *)(((u8 *)hdr) + hdr->shrub_classes);
    for (k = 0; k < hdr->shrub_class_count; k++) {
        register_shrub_render_class(data + shrub_class->data, ((u8 *)hdr) + hdr->shrub_textures, shrub_class->textures,
                                    shrub_class->flat_picture, shrub_class->class_id);
        shrub_class++;
    }

    level_texture_payload_address = (s32)(data + hdr->texture_payload);
    unpack_effect_texture_rows(((u8 *)hdr) + hdr->effect_textures, hdr->effect_texture_count);
    /* KEPT: the locals, and offset again for a slot below; they give the order of the loads. */
    particle_images = data + hdr->particle_images;
    particle_textures = hdr->particle_textures;
    ParseParticleTexs(((u8 *)hdr) + (offset = hdr->particle_table), particle_images, ((u8 *)hdr) + particle_textures,
                      hdr->particle_texture_count);
    sceGsSetDefLoadImage(load_image, (g_gs_texture_allocation_cursor << 8) >> 16, 256 / 64, GS_PIXELS_32, 0, 0,
                         LOGO_WIDTH, LOGO_HEIGHT);
    flush_cache(0);
    sceGsExecLoadImage(load_image, data + hdr->logo);
    wait_for_graphics_pipeline_idle(0, 0);
    level_resource_buffers.assets_end = ((s32)level_resource_buffers.assets) + size;
    logo = g_gs_texture_allocation_cursor;
    intro_overlay_tex0_store =
        ((logo >> 8) | (s32)(GS_TEX0_BUFFER_WIDTH(256 / 64) | GS_TEX0_PIXELS(GS_PIXELS_32) | GS_TEX0_WIDTH_LOG2(8))) |
        (s64)(GS_TEX0_HEIGHT_LOG2(7) | GS_TEX0_HAS_ALPHA);
    g_gs_texture_allocation_cursor = logo + LOGO_WIDTH * LOGO_HEIGHT * 4;
    g_gs_texture_allocation_start = logo + LOGO_WIDTH * LOGO_HEIGHT * 4;
    level_resource_buffers.end = (s32)initialize_level_render_state((LevelPartsHeader *)(data + hdr->parts));
    FastMemSet(&render_sequence, 0, SEQUENCE_CLEARED);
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
        } while ((cnt < SCENE_CHUNKS) && (chunk->size != 0));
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
        if (g_help_state.count > 0) {
            text = help_msgs_load;
            adj = ((s32)text) - 8;
            {
                do {
                    text[j].text += adj;
                    j++;
                } while (j < g_help_state.count);
            }
        }
    }

    load_help_message_group(0);
    cnt = (offset = resident_class_slot_by_id[MOBY_CLASS_MENU_PANEL]);
    if (cnt >= 0) {
        moby_class_resources[cnt]->sounds = (struct VoiceDefinition *)menu_panel_sound_defs;
        moby_class_resources[cnt]->sound_count = 5;
    }
}

extern int help_msg_count;
extern HelpText *help_msgs SDATA(help_msgs);

/* Makes help_msgs the help texts of one language. */
void load_help_message_group(int language) {
    int *entry = (int *)(language * 4 + help_offset_table);
    int off = *entry;
    char *p = (char *)(help_msg_data + off);

    help_msg_count = *(int *)p;
    p += 8;
    help_msgs = (HelpText *)p;
}

extern float view_tan_half_fov;

/* Puts the camera where the scene has it in this frame. Returns 1 when the next frame is another shot. */
unsigned char Transition_UpdateMovieCamera(void) {
    CutsceneCameraKey *key = &render_sequence.camera_path[render_sequence.camera_frame];
    unsigned char cut = key->cut;
    float *rot = key->rot;
    CameraSystem *camera;
    float m[4][4];

    view_tan_half_fov = 0.63f; /* a field of view of 64 degrees */
    UpdateViewContext();
    qcopy(&gCamera.pos, key);
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixX(m, m, key->rot[0]);
    sceVu0RotMatrixY(m, m, rot[1]);
    sceVu0RotMatrixZ(m, m, rot[2]);
    camera = &gCamera;
    camera->matrix[0].f[0] = -m[2][0];
    camera->matrix[1].f[0] = -m[0][0];
    camera->matrix[2].f[0] = m[1][0];
    camera->matrix[0].f[1] = -m[2][1];
    camera->matrix[1].f[1] = -m[0][1];
    camera->matrix[2].f[1] = m[1][1];
    camera->matrix[0].f[2] = -m[2][2];
    camera->matrix[1].f[2] = -m[0][2];
    camera->matrix[2].f[2] = m[1][2];
    return cut;
}

extern s32 intro_overlay_alpha MACRO_ADDR;
extern s32 language_intro_overlay_alpha MACRO_ADDR;
extern s32 g_game_mode MACRO_ADDR;
extern PadState g_controller_state;

/* One frame of the title screen: the flight goes on (and starts again at its end), its actors move, the logo fades
   in, and the text to press Start gets stronger and weaker once in 60 frames. With the menu open both fade out.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/textbin/fun_001eb0a8.c, update_gameplay_frame. */
void update_gameplay_frame(void) {
    Vec4 first_position;
    Vec4 next_position;
    Moby *actor;
    Vec4 *positions;
    s32 actor_index;
    f32 fade;

    noop_callback_i();
    fade = gFade - 0.0625f;
    render_sequence.camera_frame++;
    render_sequence.frame++;
    gFade = fade;
    if (fade < 0.0f) {
        gFade = 0.0f;
    }
    if (render_sequence.frame >= render_sequence.length) {
        render_sequence.frame = 0;
        render_sequence.chunk = 0;
        parse_space_scene_chunk(0);
    } else if (render_sequence.camera_frame >= SCENE_CHUNK_FRAMES) {
        parse_space_scene_chunk(++render_sequence.chunk);
    }
    Transition_UpdateMovieCamera();
    /* The actors have a frame for every two frames of the game; in between it takes the middle. */
    for (actor_index = 0; actor_index < render_sequence.moby_count; actor_index++) {
        u8 frame;
        actor = render_sequence.mobys[actor_index];
        frame = render_sequence.camera_frame >> 1;
        actor->frame = render_sequence.camera_frame >> 1;
        actor->next_frame = frame + 1;
        update_moby_animation_state(actor);
        actor->anim_time = IntToFloat(render_sequence.camera_frame & 1) * 0.5f;
        positions = (Vec4 *)actor->pvars;
        FastVecScale(&first_position, &positions[actor->frame], 1.0f - actor->anim_time);
        FastVecScale(&next_position, &positions[actor->next_frame], actor->anim_time);
        FastVecAdd(&actor->pos, &first_position, &next_position);
        actor->bounds_frame = 255;
        refresh_moby_spatial_bounds(actor);
        actor->shadow_range = 0;
        if (actor->oclass == MOBY_CLASS_RATCHET) {
            noop_callback_e(actor);
        }
    }
    noop_callback_h();
    if (g_game_mode == GAME_MODE_PLAY) {
        intro_overlay_timer++;
        if (scale_game_frame_count(30) < intro_overlay_timer) {
            if (++intro_overlay_alpha > 64) {
                intro_overlay_alpha = 64;
            }
        }
        if (scale_game_frame_count(120) < intro_overlay_timer) {
            language_intro_overlay_alpha =
                (s32)(FastCos((intro_overlay_timer - scale_game_frame_count(120)) % 60 * DEG(6) + -DEG(180)) * 32.0f) +
                96;
        }
        if (g_controller_state.pressed & (PAD_START | PAD_CROSS)) {
            open_title_menu();
        }
        sound_update();
    } else if (g_game_mode == GAME_MODE_MENU) {
        intro_overlay_timer = scale_game_frame_count(60);
        if ((intro_overlay_alpha -= 16) < 0) {
            intro_overlay_alpha = 0;
        }
        if ((language_intro_overlay_alpha -= 16) < 0) {
            language_intro_overlay_alpha = 0;
        }
        update_title_menu();
        sound_update();
    } else if (g_game_mode == GAME_MODE_MESSAGE) {
        update_mode_freeze();
        sound_update();
    }
}

extern s32 frame_size[];
extern s32 g_game_language SDATA(g_game_language);
extern s64 intro_overlay_tex0 SDATA(intro_overlay_tex0);
extern s32 draw_callback_count MACRO_ADDR;
extern s32 loaded_vu1_program MACRO_ADDR;
extern Sky *level_sky_effect_data MACRO_ADDR;
extern s32 transition_draw_particles[];
extern u8 occl_visibility[];
extern u8 shrub_scratchpad_copy[];
extern u8 tfrag_dma_block[];
extern u8 tie_light_data[];

#define TEXTURE_PRESS_START 4 /* by language: the title screen has its own textures of the effects */

/* Draws a frame of the title screen: sky, level, mobys and particles, then the logo, the text to press Start and the
   fade. After that it works out the light of what it put in the list.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/gameplay/state/transition_default_draw.c, transition_default_draw. */
void Transition_DefaultDraw(void) {
    s32 language;

    if (level_sky_effect_data == 0 || level_sky_effect_data->is_new != 0) {
        clear_large_picture();
    }
    FastMemSet(occl_visibility, -1, 128);
    Transition_UpdateMovieCamera();
    update_camera_view_matrices();
    free_moby_blend_slots();
    ResetGsRegisters();
    loaded_vu1_program = VU_PROGRAM_NONE;
    if (level_sky_effect_data != 0) {
        Transition_DrawSky();
    }
    DrawTfrag();
    append_dma_tag(CHAIN_PART_DONE(CHAIN_TFRAGS));
    DrawTies_1();
    append_dma_tag(CHAIN_PART_DONE(CHAIN_TIES));
    DrawShrubs();
    append_dma_tag(CHAIN_PART_DONE(CHAIN_SHRUBS));
    if (g_game_mode == GAME_MODE_MENU) {
        draw_title_menu_pages();
    } else {
        DrawMobys();
    }
    append_dma_tag(CHAIN_PART_DONE(CHAIN_MOBYS));
    SetupGifPaging(0);
    vu1_gs_regs_alt();
    if (draw_callback_count != 0) {
        run_draw_callbacks();
    }
    vu1_gs_regs_alt();
    if (transition_draw_particles[0] != 0) {
        VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_EDGE);
        vu1_gs_regs_alt();
        flush_cache(0);
        PartProc();
        loaded_vu1_program = VU_PROGRAM_PARTS;
    }
    AA_BlurPass();
    ResetGsRegisters();
    if (intro_overlay_alpha != 0) {
        DrawTexturedQuad(236, 16, 256, 128, 0, 0, 256, 128, (long)(intro_overlay_alpha << 24 | 0x808080),
                         intro_overlay_tex0);
    }
    if (language_intro_overlay_alpha != 0) {
        language = g_game_language - 1;
        if (language < 0) {
            language = 0;
        }
        DrawTexturedQuad(160, frame_size[0] - 80, 192, 96, 0, 0, 256, 128,
                         (long)(language_intro_overlay_alpha << 24 | 0x808080),
                         GetEffectTex64(language + TEXTURE_PRESS_START));
    }
    DoGifPaging();
    if (gFade > 0.0f) {
        if (gFade > 1.0f) {
            gFade = 1.0f;
        }
        emit_rgba_draw_packet(0, 0, 0, truncate_float_to_s32(gFade * 128.0f));
    }
    VU0_loadMicroProgram(frame_vu0_micro_program);
    flush_cache(0);
    if (g_game_mode == GAME_MODE_MESSAGE) {
        draw_freeze_message_box();
    }
    /* The VU1 still draws the frame before. As soon as it is done with one kind of object, that kind is lit for this
       frame. */
    VU1_syncChain(CHAIN_TFRAGS);
    LightTfrags(tfrag_dma_block);
    PatchTfragGifs();
    VU1_syncChain(CHAIN_TIES);
    LightTies(tie_light_data);
    PatchTieGifs();
    VU1_syncChain(CHAIN_SHRUBS);
    LightShrubs(shrub_scratchpad_copy);
    patch_shrub_gifs();
    VU1_syncChain(CHAIN_MOBYS);
    PatchMobyGifs();
    UpdateFog();
}

extern char voice_pool[];
extern int bank_sound_count MACRO_ADDR;

/* Does this voice still play this sound? */
int is_voice_active(int voice, int sound) {
    if (voice >= 0) {
        VoicePoolRow *row = (VoicePoolRow *)(voice_pool + voice * sizeof(SoundVoice));
        if (row->linked_index == sound + bank_sound_count) {
            unsigned char state = row->state;
            if (state == VOICE_STARTING || state == VOICE_PLAYING) {
                return 1;
            }
        }
    }
    return 0;
}

/* A sound of the title screen, from frame start to frame end of the flight. The list ends with start -1. */

/* EE timer 0 counts the lines of the picture here. */
#define TIMER0_COUNT (*(volatile u32 *)0x10000000)
#define TIMER0_MODE (*(volatile u32 *)0x10000010)
#define TIMER_COUNTS_LINES 131 /* 128: on */
#define LINES_PER_FRAME 265 /* about: 262.5 at 60 Hz and 312.5 at 50 Hz */

#define COMMON_ARCHIVE_HEAD 96
#define LOGO_FRAMES 180
#define MENU_WAIT_FRAMES 1500
#define START_MOVIES 3

extern s32 g_current_level_index MACRO_ADDR;
extern s32 playback_mode MACRO_ADDR;
extern CommonArchive *volatile vu1_chain_buffer_2[];
extern CommonArchive *level_root MACRO_ADDR;
extern s32 space_load_pending MACRO_ADDR;
extern s32 frame_drawing_stops MACRO_ADDR;
extern s32 g_game_language_t __asm__("D_0015EE88") MACRO_ADDR; /* KEPT: the function above reads it in another way */
/* KEPT: the last line of transition_do_transition reads it again after the write. */
extern volatile s32 g_gs_texture_allocation_base_v __asm__("D_0015EF8C") MACRO_ADDR;
extern SceneSoundCue transition_sound_cues[];
extern s32 game_frame_counter MACRO_ADDR;

/* The title screen: loads it and the files that stay in memory, shows the logos for at least LOGO_FRAMES, and runs
   until the menu starts a game. After MENU_WAIT_FRAMES without the menu (25 seconds) it plays one of three films in
   turn (play_title_movie) and then begins the flight again. It also carries out a change between 50 and 60 Hz that was
   made in the menu.
   Adapted from Lombyte's project (GPL-3.0): src/gameplay/state/transition_do_transition.c, transition_do_transition. */
void transition_do_transition(void) {
    CommonArchive *hdr;
    u8 *p;
    s32 n;
    s32 movie;
    s32 wait;
    s32 i;
    s32 old;
    s32 saved;
    s32 first_size;
    u32 alignment_mask = 0xFFFFFFF0;
    DiscTable *disc;

    g_current_level_index = 0;
    TIMER0_MODE = TIMER_COUNTS_LINES;
    TIMER0_COUNT = 0;
    /* A new game, from the empty save on the disc; the choice of stereo or mono stays. */
    saved = playback_mode;
    memcard_restore_new_game();
    playback_mode = saved;
    transition_load_wad();
    disc = &disc_table;
    /* The packed files of the HUD go into the second draw list (this is level_resource_buffers.draw_lists[1]). Nothing
       is drawn before the loop below, and LoadHudBanks has then copied them to where they stay. */
    p = (u8 *)vu1_chain_buffer_2[0];
    hdr = (CommonArchive *)p;
    p = (u8 *)hdr + COMMON_ARCHIVE_HEAD;
    level_root = hdr;
    first_size = Load(p, disc->wad_chunks[1].sector, disc->wad_chunks[1].size);
    hdr->hud_banks[0].size = first_size;
    hdr->hud_banks[0].offset = p - (u8 *)hdr;
    p += ((u32)first_size + 15) & alignment_mask;
    hdr->hud_banks[1].size = Load(p, disc->wad_chunks[2].sector, disc->wad_chunks[2].size);
    hdr->hud_banks[1].offset = p - (u8 *)hdr;
    p += ((u32)hdr->hud_banks[1].size + 15) & alignment_mask;
    hdr->hud_banks[2].size = Load(p, disc->wad_chunks[3].sector, disc->wad_chunks[3].size);
    hdr->hud_banks[2].offset = p - (u8 *)hdr;
    p += ((u32)hdr->hud_banks[2].size + 15) & alignment_mask;
    hdr->hud_banks[3].size = Load(p, disc->wad_chunks[4].sector, disc->wad_chunks[4].size);
    hdr->hud_banks[3].offset = p - (u8 *)hdr;
    p += ((u32)hdr->hud_banks[3].size + 15) & alignment_mask;
    hdr->hud_banks[4].size = Load(p, disc->wad_chunks[5].sector, disc->wad_chunks[5].size);
    hdr->hud_banks[4].offset = p - (u8 *)hdr;
    p += ((u32)hdr->hud_banks[4].size + 15) & alignment_mask;
    hdr->hud.size = Load(p, disc->wad_chunks[0].sector, disc->wad_chunks[0].size);
    hdr->hud.offset = p - (u8 *)hdr;
    Hud_HeapReset();
    initialize_sif_rpc();
    init_stash();
    init_hud();
    LoadHudBanks();
    for (n = TIMER0_COUNT / LINES_PER_FRAME; n < scale_game_frame_count(LOGO_FRAMES); n++) {
        sce_gs_sync_v(0);
    }
    snd_release_command_batches();
    while (snd_FlushSoundCommands() != 0) {
    }
    snd_hold_command_batches();
    movie = 1;
    wait = 0;
    while (space_load_pending == 0) {
        VU1_sendChain();
        VU1_swapChain();
        PutDrawBufferSmall();
        make_small_picture();
        PutDrawBufferLarge();
        memcard_update_state();
        Menu_RunStateHandler();
        UpdatePad();
        load_help_message_group(g_game_language_t);
        frame_drawing_stops = 0;
        for (i = 0; transition_sound_cues[i].start != -1; i++) {
            if (transition_sound_cues[i].end == -1) {
                if (render_sequence.frame < transition_sound_cues[i].start) {
                    transition_sound_cues[i].voice = -1;
                    continue;
                }
                if (transition_sound_cues[i].voice != -1) {
                    continue;
                }
            } else if (render_sequence.frame < transition_sound_cues[i].start ||
                       transition_sound_cues[i].end < render_sequence.frame) {
                goto stop;
            } else if (is_voice_active(transition_sound_cues[i].voice, transition_sound_cues[i].sound) != 0) {
                continue;
            }
            transition_sound_cues[i].voice = Moby_PlayLevelSound(transition_sound_cues[i].sound, 0, 0);
            continue;
        stop:
            if (is_voice_active(transition_sound_cues[i].voice, transition_sound_cues[i].sound) != 0) {
                release_voice_slot(transition_sound_cues[i].voice);
            }
            transition_sound_cues[i].voice = -1;
        }
        update_gameplay_frame();
        Transition_DefaultDraw();
        if (g_game_mode != GAME_MODE_PLAY) {
            wait = 0;
        } else if (++wait >= scale_game_frame_count(MENU_WAIT_FRAMES)) {
            play_title_movie(movie);
            wait = 0;
            movie = (movie + 1) % (START_MOVIES + 1);
            if (movie == 0) {
                movie++;
            }
            gFade = 1.0f;
            render_sequence.frame = 0;
            render_sequence.chunk = 0;
            parse_space_scene_chunk(0);
            intro_overlay_alpha = 0;
            language_intro_overlay_alpha = 0;
            intro_overlay_timer = 0;
            VU1_initChain();
            continue;
        }
        if ((u8)requested_video_mode != pal_mode) {
            pal_mode = pal_mode == 0;
            FadeToBlack(4);
            sceGsResetPath();
            sceGsResetGraph(GS_RESET_ALL, 1, pal_mode != 0 ? GS_MODE_PAL : GS_MODE_NTSC, 0);
            old = g_gs_texture_allocation_start;
            gFade = 1.0f;
            SetPalMode();
            g_gs_texture_allocation_start = old;
        }
        VU1_syncChain(CHAIN_END);
        sce_gs_sync_v(0);
        game_frame_counter++;
    }
    if (pal_mode == 0) {
        g_gs_texture_allocation_base_v = 0x280000; /* as SetPalMode: at 60 Hz the pictures of the screen are smaller */
    }
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_start = g_gs_texture_allocation_base_v;
}

/* Not a function: one instruction that the linker left here. */
LINKER_REMNANT("asm/remnants/text", func_001EC030);
