/* Loads a level: turns the files that service_level_archive_load read into textures, classes, mobys, lights and
   paths. Starts at 0x00240398 (was loaders_00240398.c).

   start_level_from_files does all of it. First comes the core file (LevelIndex), then the ship of the hero,
   then the gameplay file (GameplayFile); structs/level_file.h has the layout of both. All of it goes behind the
   unpacked core data, one part after the other: "mem" is where the free memory starts, and it is a multiple of 64
   again after each part. When the hero dies only the gameplay file is loaded again.

   The last three functions read scenes from the disc: a cutscene, the scene of a vendor, a flight of the ship.

   In this file, in order:
     Ship of the hero: load_hero_ship
     Texture registers of a class: SetupVisGifViewer
     Collision, and the sizes of the classes: use_level_collision
     The gameplay file: load_level_gameplay
     The start of a level: start_level_from_files
     Scenes from the disc: start_cutscene_chunk_read */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/disc.h"
#include "structs/moby.h"
#include "structs/voice.h"
#include "structs/hero.h"
#include "structs/level_rail.h"
#include "game/render/draw.h"
#include "game/math/fastfunc.h"
#include "game/moby/mobyfunc.h"
#include "game/ui/pause.h"
#include "game/audio/stream.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "core/libc/printf_rand.h"
#include "data/shared_levels.h"
#include "game/render/framebuf.h"
#include "enums/level.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "overlays/shared/sound_playback.h"
#include "game/system/loaders.h"
#include "core/gs/vif1_gif_reset.h"
#include "core/gs/def_load_image.h"
#include "core/gs/load_image.h"
#include "overlays/shared/debug_menu_and_text.h"
#include "overlays/shared/ship_mode_and_level_entry.h"
#include "overlays/shared/pause_menu.h"
#include "overlays/shared/map_menu_filters.h"
#include "overlays/shared/light_header_loading.h"
#include "overlays/shared/level_camera_setup.h"
#include "overlays/shared/help_message_removal.h"
#include "structs/collision.h"
#include "structs/point_light.h"
#include "structs/cutscene.h"
#include "structs/debug_menu.h"
#include "structs/dialog.h"
#include "structs/gs.h"
#include "structs/gs_packet.h"
#include "structs/help.h"
#include "structs/level_file.h"
#include "structs/level_geometry.h"
#include "structs/level_memory.h"
#include "structs/space_flight.h"
#include "structs/view.h"

/* The next multiple of 64: the DMA sends whole lines of the cache. */
#define ALIGN64(address) ((char *)(((u32)(address) + 63) & ~63))

/* Ends a list of 16-bit numbers. */
#define LIST_END 0xFFFF

/* No class has been registered under this number (g_class_slot). */
#define NO_CLASS_SLOT 255

/* KEPT: disc_table as a DiscTable. Further down it is a ShipSceneTable. */
extern DiscTable disc_table_r __asm__("D_00137C80");
/* KEPT: level_render_state from an address below it, to have the offsets that the original has. */
extern char level_render_state_base[];
#define HERO_SHIP_MODEL (((SpaceFlight *)(level_render_state_base + 706))->ship_model)
extern char *ship_file MACRO_ADDR; /* the packed ship */
extern int depth_buffer_address[2] MACRO_ADDR;
extern LevelTextureRow moby_texture_table[];
extern int moby_texture_count MACRO_ADDR;
/* The textures of the ship and of its other part, in small data and with a full address. KEPT: the store and the copy
   of each go through different addresses. */
extern LevelTextureRow ship_texture_sda SDATA(D_L00_0015FCC0);
extern LevelTextureRow ship_part_texture_sda SDATA(D_L00_0015FCD0);
extern LevelTextureRow ship_texture MACRO_ADDR;
extern LevelTextureRow ship_part_texture MACRO_ADDR;
/* The number of the texture, as LevelClassRow.textures. */
extern unsigned char ship_texture_number SDATA(ship_texture_number);
extern unsigned char g_class_slot[];
extern unsigned int moby_texture_addrs[];
extern int ship_class_ids[];
extern int ship_part_class_ids[];
extern int ship_loaded_flag_628 MACRO_ADDR;
extern int ship_loaded_flag_624 MACRO_ADDR;
extern int ship_loaded_flag_62c MACRO_ADDR;

/* The address of a texture, with log2 of its width in the top four bits (moby_texture_addrs and the like). */
#define TEXTURE_SIZE_SHIFT 28

/* How far the parts of a picture are from its start. */
#define PICTURE_PALETTE 0x30
#define PICTURE_PIXELS 0x430
#define SHIP_IMAGE_64 0x14430 /* smaller copies: 256x256 and 128x128 come before them */
#define SHIP_IMAGE_32 0x15430
#define SHIP_PIXELS_SIZE 0x14000 /* the first two sizes, which stay in the main memory */
#define SHIP_PART_PIXELS_SIZE 0x4000

/* The start of the file of a ship. */
typedef struct ShipFile {
    int ship; /* 0x00 its class */
    int texture; /* 0x04 */
    int part; /* 0x08 the class of its other part */
    int part_texture; /* 0x0C */
} ShipFile;

/* ---- Ship of the hero ---- */

/* Makes the ship of the hero ready, one of three: its two classes and their textures. The small sizes and the palettes
   go to the memory of the GS and stay there; the large sizes go to `buf`, over the file that was there. Returns the
   end of them. */
char *load_hero_ship(char *buf, LevelIndex *index) {
    int img[24]; /* GsLoadImage */
    int i = 0;
    int ship;
    int texture;
    int part;
    int part_texture;
    char *picture;
    char *src;
    char *data;
    char *base;
    int slot;
    int part_slot;

    FastMemCopy(buf, ship_file, disc_table_r.level_archives[HERO_SHIP_MODEL + 1].size << SECTOR_LOG2);
    ship = ((ShipFile *)buf)->ship;
    texture = ((ShipFile *)buf)->texture;
    picture = buf + texture;
    part = ((ShipFile *)buf)->part;
    part_texture = ((ShipFile *)buf)->part_texture;
    do {
        if (i == 0) {
            sceGsSetDefLoadImage(img, (depth_buffer_address[1] + index->ship_image_64) >> 8, 1, GS_PIXELS_8, 0, 0, 64,
                                 64);
            src = buf + texture;
            data = picture + SHIP_IMAGE_64;
        } else if (i == 1) {
            sceGsSetDefLoadImage(img, (depth_buffer_address[1] + index->ship_image_32) >> 8, 1, GS_PIXELS_8, 0, 0, 32,
                                 32);
            src = buf + texture;
            data = picture + SHIP_IMAGE_32;
        } else if (i == 2) {
            sceGsSetDefLoadImage(img, (depth_buffer_address[1] + index->ship_palette) >> 8, 1, GS_PIXELS_32, 0, 0, 16,
                                 16);
            data = picture + PICTURE_PALETTE;
            src = buf + texture;
        } else {
            sceGsSetDefLoadImage(img, (depth_buffer_address[1] + index->ship_part_palette) >> 8, 1, GS_PIXELS_32, 0, 0,
                                 16, 16);
            src = buf + texture;
            data = buf + part_texture + PICTURE_PALETTE;
        }
        flush_cache(0);
        i++;
        sceGsExecLoadImage(img, data);
        wait_for_graphics_pipeline_idle(0, 0);
    } while (i < 4);
    base = buf;
    buf = src;
    ship_texture.palette_block = index->ship_palette >> 8;
    slot = moby_texture_count;
    ship_texture.level_blocks[0] = index->ship_image_64 >> 8;
    ship_texture.level_blocks[1] = index->ship_image_32 >> 8;
    qcopy(&moby_texture_table[slot], &ship_texture_sda);
    /* 256 is 1 << 8. KEPT: "-", which gives the same as "+" with this number, but other code. */
    moby_texture_addrs[slot] = (unsigned int)buf - (8U << TEXTURE_SIZE_SHIFT);
    FastMemCopy(buf, base + texture + PICTURE_PIXELS, SHIP_PIXELS_SIZE);
    buf += SHIP_PIXELS_SIZE;
    ship_texture_number = moby_texture_count;
    if (g_class_slot[ship_class_ids[HERO_SHIP_MODEL]] == NO_CLASS_SLOT) {
        /* the number of its texture is moby_texture_count, so the list starts that many rows before it */
        register_moby_class(base + ship, &ship_texture_sda - moby_texture_count, &ship_texture_number,
                            ship_class_ids[HERO_SHIP_MODEL]);
    }
    part_slot = moby_texture_count + 1;
    ship_part_texture.palette_block = index->ship_part_palette >> 8;
    moby_texture_count = part_slot;
    qcopy(&moby_texture_table[part_slot], &ship_part_texture_sda);
    moby_texture_addrs[part_slot] = (unsigned int)buf + (7U << TEXTURE_SIZE_SHIFT);
    FastMemCopy(buf, base + part_texture + PICTURE_PIXELS, SHIP_PART_PIXELS_SIZE);
    buf += SHIP_PART_PIXELS_SIZE;
    ship_texture_number = moby_texture_count;
    if (g_class_slot[ship_part_class_ids[HERO_SHIP_MODEL]] == NO_CLASS_SLOT) {
        register_moby_class(base + part, &ship_part_texture_sda - moby_texture_count, &ship_texture_number,
                            ship_part_class_ids[HERO_SHIP_MODEL]);
    }
    ship_loaded_flag_624 = 1; /* read by nothing that is known, as the next two */
    ship_loaded_flag_628 = 1;
    moby_texture_count = moby_texture_count + 1;
    ship_loaded_flag_62c = 0;
    return buf;
}

/* ---- Texture registers of a class ---- */

/* Three registers of the GS for each texture that stays in its memory: TEX0, TEX1 and MIPTBP1. */
extern u64 vis_gif_tex_regs_table[];
/* The same for the two mirror pictures. */
extern u64 level_mirror_1_gs_regs[];
extern u64 level_mirror_2_gs_regs[];

/* The number of a texture, or below 0 a special one. The mirrors are pictures of the world around (assumed). */
#define TEXTURE_NONE (-1)
#define TEXTURE_MIRROR (-2)
#define TEXTURE_MIRROR_2 (-3)

#define GS_TEX1_SMOOTH_NEAR 0x20 /* TEX1: between the pixels when the texture is larger on the screen */
#define GS_TEX1_LEVELS 0x1C /* TEX1: how many smaller copies there are */
#define DUMMY_TEX0 0x80000004cc007ffbULL /* 8 by 8 pixels at the end of the memory */

/* Writes the four registers of the GS that put a texture on a class: TEX1, CLAMP, TEX0 and MIPTBP1. Each has 16 bytes,
   the second half of which stays as it is. The number of the texture goes into free bits of CLAMP. (SetUpVisGifViewer
   in src/game/system/loaders.c is the same for the menus.) */
void SetupVisGifViewer(char *out, int lod_constant, int filter, u64 clamp_x, int clamp_y, int texture) {
    u64 tex0 = vis_gif_tex_regs_table[texture * 3];
    u64 tex1 = vis_gif_tex_regs_table[texture * 3 + 1];
    u64 miptbp1 = vis_gif_tex_regs_table[texture * 3 + 2];
    if (texture >= 0) {
        u64 filter_bits = ((u64)filter << 6) | GS_TEX1_SMOOTH_NEAR;
        u64 word = (tex1 & GS_TEX1_LEVELS) | filter_bits;
        word |= (u64)lod_constant << 32;
        *(u64 *)out = word;
        out += 16;
        *(u64 *)out = clamp_x | ((u64)clamp_y << 2) | ((u64)texture << 24);
        out += 16;
        *(u64 *)out = tex0;
        *(u64 *)(out + 16) = miptbp1;
    } else if (texture < TEXTURE_NONE) {
        u64 *mirror = level_mirror_1_gs_regs;
        u64 hi, lo;
        if (texture == TEXTURE_MIRROR_2)
            mirror = level_mirror_2_gs_regs;
        hi = (u64)lod_constant << 32;
        lo = (u64)filter;
        hi |= GS_TEX1_SMOOTH_NEAR;
        lo <<= 6;
        lo |= hi;
        *(u64 *)out = lo;
        out += 16;
        *(u64 *)out = GS_CLAMP_EDGE;
        out += 16;
        *(u64 *)out = mirror[0];
        *(u64 *)(out + 16) = mirror[2];
    } else {
        u64 lo = (u64)filter;
        u64 hi = (u64)lod_constant << 32;
        hi |= GS_TEX1_SMOOTH_NEAR;
        lo <<= 6;
        lo |= hi;
        *(u64 *)out = lo;
        out += 16;
        *(u64 *)out = GS_CLAMP_EDGE;
        out += 16;
        *(u64 *)out = DUMMY_TEX0;
        *(u64 *)(out + 16) = 0;
    }
}
/* The rest of SetupVisGifViewer. */
INCLUDE_ASM("asm/overlays", func_L00_00240D80);
INCLUDE_ASM("asm/overlays", func_L00_00240DE0);

/* ---- Collision, and the sizes of the classes ---- */

extern CollisionHit coll_hit_result;
extern const int *level_collision_row_list SDATA(level_collision_row_list);

/* Takes the collision of the level into use. The part starts with two offsets, 0 for none: the triangles
   (CollisionHit.mesh), and a list of rows of 16 bytes with an offset at 0x0C in each, that become addresses. Nothing
   that is known reads that list. */
void use_level_collision(char *data) {
    const int *list;
    int i;
    int *offset;
    int count;

    if (*(int *)data != 0) {
        *(int *)&coll_hit_result = (int)(data + *(int *)data);
    }
    if (*(int *)(data + 4) != 0) {
        list = (const int *)(data + *(int *)(data + 4));
        count = list[0];
        level_collision_row_list = list;
        i = 0;
        if (count > 0) {
            offset = (int *)list + 7; /* the first row is at 0x10 */
            do {
                *offset = (int)list + *offset;
                offset += 4;
                i++;
            } while (i < *list);
        }
    }
}

extern int truncate_float_to_s32(float);

extern char moby_class_size_format[];

/* A class and how much memory it takes. */
struct ClassSize {
    float class_id;
    float kilobytes;
};

#define CLASS_ROW_WORDS 8 /* sizeof(LevelClassRow) / 4 */

/* Debug: prints how many KB each class takes, the largest first. The size of a class is where the next one starts, or
   the one after that when the next is not in the file.
   BUG: the caller gives the offset of the list as `count`, so rows behind its end are printed too. */
void print_moby_class_sizes(int *row, int count) {
    struct ClassSize sizes[512];
    int i, j, k, sorted;

    for (i = 0; i < count; i++, row += CLASS_ROW_WORDS) {
        sizes[i].class_id = (float)row[1];
        if (row[0] == 0) {
            sizes[i].kilobytes = 0;
        } else {
            if (row[CLASS_ROW_WORDS] != 0) {
                sizes[i].kilobytes = IntToFloat(row[CLASS_ROW_WORDS] - row[0]) * (1.0f / 1024.0f);
            } else {
                sizes[i].kilobytes = IntToFloat(row[2 * CLASS_ROW_WORDS] - row[0]) * (1.0f / 1024.0f);
            }
            sizes[i + 1].class_id = -1.0f;
            sizes[i + 1].kilobytes = 0;
        }
    }
    do {
        sorted = 1;
        for (j = 0; j < count; j++) {
            if (sizes[j].kilobytes < sizes[j + 1].kilobytes) {
                float class_id = sizes[j].class_id;
                float kilobytes = sizes[j].kilobytes;
                sorted = 0;
                sizes[j].class_id = sizes[j + 1].class_id;
                sizes[j].kilobytes = sizes[j + 1].kilobytes;
                sizes[j + 1].class_id = class_id;
                sizes[j + 1].kilobytes = kilobytes;
            }
        }
    } while (!sorted);
    for (k = 0; k < count; k++) {
        int class_id = truncate_float_to_s32(sizes[k].class_id);
        STUB_printf(moby_class_size_format, class_id, float_to_double(sizes[k].kilobytes));
    }
}

/* ---- The gameplay file ---- */

/* A light of an environment zone: the zones have two each, and a number to mix them (apply_env_zone_lighting). */
typedef struct EnvironmentLight {
    char pad00[72];
    int first_light; /* 0x48 directional lights */
    int second_light; /* 0x4C */
    char pad50[48];
} EnvironmentLight;

/* A camera of the level (CameraDef in structs/camera.h, with the fields that the file fills). */
typedef struct LevelCameraRow {
    float pos[3];
    int id;
    float rot[3]; /* 0x10 */
    int info; /* 0x1C its variables: first the row in the var_table, then the address */
} LevelCameraRow;

/* What one row of the var_table says: where in var_data, or later in the memory, and how large. */
typedef FilePart VarPart;

/* KEPT: other argument types, no result. */
extern void Load_r(void *, int, int) __asm__("func_002176C8");

extern int truncate_float_to_s32(float);

extern LevelMemory lvl_resource_buffers;
extern int pal_mode MACRO_ADDR;
/* The two pointers at 0x15EF4C and 0x15EF50, as one object. The assembly names the second gameplay_file; under a
   name of its own its store lands in a branch delay slot where retail has a nop (8 bytes short), so it is
   reached as element 1 of the pair. Nothing else in the project names gameplay_file. */
extern char *level_root[2] MACRO_ADDR;
extern Hero g_hero;
extern char gCameraLvl[];
extern char moby_animation_slots[];
extern float frame_scale MACRO_ADDR;
extern char coll_hit_vector_buffer[];
extern char coll_cell_grid[];
extern char coll_cell_slot_bitmap[];
extern ViewParams render_view_params;
extern int level_fog_color_red MACRO_ADDR;
extern int level_fog_color_green MACRO_ADDR;
extern int level_fog_color_blue MACRO_ADDR;
extern float level_fog_near_distance MACRO_ADDR;
extern float level_fog_far_distance MACRO_ADDR;
extern float level_fog_near_intensity MACRO_ADDR;
extern float level_fog_far_intensity MACRO_ADDR;
extern float level_death_height MACRO_ADDR;
extern SpaceFlight level_render_state;
extern float level_tfrag_draw_distance MACRO_ADDR;
extern float level_tie_draw_distance MACRO_ADDR;
extern float shrub_draw_distance MACRO_ADDR;
extern int moby_draw_distance MACRO_ADDR;
extern int level_particle_clip_dist MACRO_ADDR;
extern u8 frame_vu0_micro_program[];
extern PointLight level_point_lights[];

extern char level_directional_lights[];
extern char too_many_moby_lights_msg[];
extern char env_zone_spheres[];
extern int env_zone_count MACRO_ADDR;
extern EnvironmentLight env_zone_lights[];
extern int tfrag_count MACRO_ADDR;
extern TfragRecord *tfrag_records MACRO_ADDR;
extern int g_game_language MACRO_ADDR;
extern HelpState help_popup_state;
extern HelpText *help_text_entries MACRO_ADDR;
extern TieInstance *level_tie_instances MACRO_ADDR;
extern TieInstance *tie_instances_end MACRO_ADDR;
extern TieMatrix *level_tie_matrices MACRO_ADDR;
extern int tie_instance_count MACRO_ADDR;
extern unsigned char tie_class_slot_by_id[];
extern ObjectRenderClass *level_tie_classes[];
extern ShrubInstance *level_shrub_instances MACRO_ADDR;
extern ShrubInstance *shrub_instances_end MACRO_ADDR;
extern ShrubMatrix *shrub_matrices MACRO_ADDR;
extern unsigned char *shrub_vertex_colors MACRO_ADDR;
extern int level_shrub_count MACRO_ADDR;
extern int shrub_color_buffer_descriptor[];
extern unsigned char shrub_class_slot_by_id[];
extern ShrubClass *shrub_class_table[];
extern LevelCameraRow *camera_descriptors MACRO_ADDR;
extern int gCameraDefCountLvl MACRO_ADDR;
extern SoundVoices voice_pool;
extern Moby *moby_array_start MACRO_ADDR;
extern Moby *level_mobys_end MACRO_ADDR;
extern Moby *moby_array_last MACRO_ADDR;
extern char *level_moby_memory_end MACRO_ADDR;
extern short gameplay_moby_index_remap[];
extern unsigned char checkpoint_level_state_killed[];
extern unsigned char mission_state[] MACRO_ADDR;

extern int level_moby_killed[][64];
extern int g_current_level_index MACRO_ADDR;
extern int level_moby_groups[];
extern int moby_group_count MACRO_ADDR;

/* The port may give an edited level a larger guest RAM arena. Check its aggregate
 * level-heap allocations before touching them; the retail build has no such hook. */
#ifdef OPENRAC_HAS_DISC

#define EXPANDED_LEVEL_RAM expanded_ram
#define CHECK_LEVEL_HEAP(cursor, bytes)                         \
    do {                                                        \
        if (EXPANDED_LEVEL_RAM) {                               \
            rac1_check_level_heap((u32)(cursor), (u64)(bytes)); \
        }                                                       \
    } while (0)
#else
#define EXPANDED_LEVEL_RAM 0 /* the console's 32 MiB: the retail code, unchanged */
#define CHECK_LEVEL_HEAP(cursor, bytes) ((void)0)
#endif
extern int level_path_count MACRO_ADDR;
extern char *level_path_data MACRO_ADDR;
extern char *level_paths[];
extern int level_rail_count MACRO_ADDR;
extern LevelRail *level_rails MACRO_ADDR;
extern char *level_clip_volumes MACRO_ADDR;
extern int level_clip_volume_count MACRO_ADDR;
extern char *level_cuboids MACRO_ADDR;
extern int level_cuboid_count MACRO_ADDR;
extern char *level_spheres MACRO_ADDR;
extern int level_sphere_count MACRO_ADDR;
extern char *level_cylinders MACRO_ADDR;
extern int level_cylinder_count MACRO_ADDR;
extern char *camera_collision_grid MACRO_ADDR;
extern char *level_circle_zone_grid MACRO_ADDR;
extern char *level_circle_zones MACRO_ADDR;
extern int level_circle_zone_count MACRO_ADDR;
extern char *environment_samples MACRO_ADDR;
extern int environment_sample_count MACRO_ADDR;
extern char *particle_pool MACRO_ADDR;
extern char particle_slot_bitmap[];
extern int particle_pool_field_8 MACRO_ADDR;
extern int particle_pool_field_4 MACRO_ADDR;
extern int level_particle_count MACRO_ADDR;
extern int ship_level_entry_active MACRO_ADDR;
extern int occlusion_grid MACRO_ADDR;
extern char occlusion_moby_mismatch_fmt[];
extern char occlusion_tfrag_mismatch_msg[];
extern char occlusion_tie_mismatch_fmt[];
extern char no_occlusion_data_msg[];
extern int gDebugFreeCamLvl[];

extern short thrown_mine_list[];
extern short decoy_list[];
extern int level_frame_count MACRO_ADDR;
extern int nanotech_main_ball MACRO_ADDR;
extern int glove_of_doom_ring_index MACRO_ADDR;
extern char level_render_setup_packet_default[];
extern char level_render_setup_packet_alt[];
extern char *level_render_setup_packet MACRO_ADDR;
extern char *level_render_setup_packet_copy MACRO_ADDR;

/* The numbers of the pieces of the ground that LightTfrags works on at once, in the scratchpad. */
#define TFRAG_LIST ((void *)(SCRATCHPAD + 0x3000))
#define TFRAG_LIST_LENGTH 1023

/* The part of the gameplay file at the offset with this name. */
#define PART(name) ((char *)file + file->name)

/* Reads the next value of the file at p. */
#define TAKE(type, into) \
    (into) = *(type *)p; \
    p += 4
#define TAKE_VECTOR(vector_x, vector_y, vector_z) \
    (vector_x) = ((float *)p)[0];                 \
    (vector_y) = ((float *)p)[1];                 \
    (vector_z) = ((float *)p)[2];                 \
    p += 12

/* The 24 colours of a shrub, 4 bytes for each corner. */
#define SHRUB_COLORS 24
#define SHRUB_COLORS_SIZE (SHRUB_COLORS * 4)

#define MAX_DIRECTIONAL_LIGHTS 12
/* Stands for "none": the last one. The lights are cleared before those of the level come in, so it is black as long as
   a level has fewer. */
#define NO_DIRECTIONAL_LIGHT (MAX_DIRECTIONAL_LIGHTS - 1)

/* The mission of a moby is done (mission_state). */
#define IS_MARKED(flags, id) (((flags)[(id) >> 5] >> ((id) & 0x1F)) & 1)

/* Moby.bolt_source: the row that counts the bolts that came out of it (find_or_assign_bolt_source_slot), or one of
   these. */
#define BOLTS_NOT_COUNTED 255
#define DEATH_NOT_REMEMBERED 254 /* it is always there again */

/* The numbers of an entry of a moby group, and the mark of its last one. */
#define GROUP_END 0x8000
#define GROUP_NUMBER 0x7FFF
#define MOBY_GROUPS 112

/* Occlusion: the number of a bit becomes the byte that has it in the high half, and the bit in the low half. */
#define OCCLUSION_BIT(number) ((((number) >> 3) << 8) | (1 << ((number) & 7)))

#define GLOVE_OF_DOOM_RING 20 /* length of glove_of_doom_ring */
#define CLIP_VOLUME_SIZE 144
#define ENVIRONMENT_SAMPLE_SIZE 48
#define CIRCLE_ZONE_SIZE 32
#define PARTICLE_POOL_SIZE 0x20000

/* What was gone already when the hero reached the checkpoint. The other versions have it at another place. */
#if defined(VERSION_US)
extern unsigned char D_U_L00_001BB684[];
#define MOBYS_GONE_AT_CHECKPOINT D_U_L00_001BB684
#elif defined(VERSION_PAL_V1)
extern unsigned char D_E1_L00_001BB684[];
#define MOBYS_GONE_AT_CHECKPOINT D_E1_L00_001BB684
#else
#define MOBYS_GONE_AT_CHECKPOINT checkpoint_level_state_killed
#endif
/* KEPT: PAL v1.00 reaches tfrag_records another way in two places. */
#if defined(VERSION_PAL_V1)
extern TfragRecord *D_E1_L00_00160F0C SDATA(D_E1_L00_00160F0C);
#define TFRAGS D_E1_L00_00160F0C
#else
#define TFRAGS tfrag_records
#endif

/* Takes the gameplay file into use, part by part: settings, lights, texts, ties, shrubs, cameras, sound boxes, mobys
   with their variables, groups, paths, rails, boxes, zones, the ship and the occlusion. Then it starts the hero and
   the camera. With `full` 0 it reads the file from the disc first: the hero died, and the level starts again.
   Returns the end of the memory that is used. */
char *load_level_gameplay(int full) {
    GameplayFile *file;
    char *mem;
    float *ship; /* place and turn of the ship */
#ifdef OPENRAC_HAS_DISC
    int expanded_ram;
#endif
    short *idx = gameplay_moby_index_remap; /* for each moby of the file its number in the level, -1: it is not there */
    int tmp; /* the level in the loop of the mobys; the offset and the end mark in the loop of the groups */

    file = (GameplayFile *)lvl_resource_buffers.draw_lists[0];
    mem = (char *)lvl_resource_buffers.assets_end;
#ifdef OPENRAC_HAS_DISC
    expanded_ram = get_memory_size() > 0x02000000;
#endif
    /* The hero died: read the file again, the one for 50 or 60 Hz. */
    if (full == 0) {
        if (pal_mode != 0) {
            CHECK_LEVEL_HEAP(mem, disc_table_r.gameplay_archive_alt.size);
            Load_r(mem, disc_table_r.gameplay_archive_alt.sector, disc_table_r.gameplay_archive_alt.size);
        } else {
            CHECK_LEVEL_HEAP(mem, disc_table_r.gameplay_archive.size);
            Load_r(mem, disc_table_r.gameplay_archive.sector, disc_table_r.gameplay_archive.size);
        }
        level_root[1] = mem; /* gameplay_file */
    }
    flush_cache(0);
    /* the first draw list is free as long as the level loads */
    fast_decompress(level_root[1], file);
    flush_cache(0);
    /* Empties what the last life left: the hero, the camera, the animation slots and the collision. */
    FastMemSet(&g_hero, 0, sizeof(Hero));
    FastMemSet(gCameraLvl, 0, 928);
    FastMemSet(moby_animation_slots, 0, 384);
    srand(1234); /* the same random numbers each time that the level starts */
    if (pal_mode != 0) {
        if (frame_scale == 1.0f) {
            SetUpdateModeTiming(1);
        }
    } else {
        if (frame_scale != 1.0f) {
            SetUpdateModeTiming(0);
        }
    }
    coll_hit_result.memory = coll_hit_vector_buffer;
    coll_hit_result.mobys = coll_hit_moby_record;
    coll_hit_result.next_moby = 0;
    coll_hit_result.flags = 0;
    coll_hit_result.next_message = 0;
    FastMemZero16(coll_cell_grid, 0x10000);
    FastMemZero16(coll_cell_slot_bitmap, 96);
    {
        /* The settings: background, fog, the height of death, the place of the ship, and the path and cameras for
           its scenes. */
        int *p = (int *)PART(settings);
        int *c;

        render_view_params.background[0] = *p++;
        render_view_params.background[1] = *p++;
        render_view_params.background[2] = *p++;
        *(unsigned char *)&level_fog_color_red = *p++;
        *(unsigned char *)&level_fog_color_green = *p++;
        *(unsigned char *)&level_fog_color_blue = *p++;
        level_fog_near_distance = ((float *)p)[0];
        level_fog_far_distance = ((float *)p)[1];
        level_fog_near_intensity = ((float *)p)[2];
        level_fog_far_intensity = ((float *)p)[3];
        level_death_height = ((float *)p)[4]; /* below it the hero dies, on all levels */
        ship = (float *)(p + 5);
        c = p + 9;
        p += 12;
        level_render_state.path = c[0];
        level_render_state.camera_from = c[1];
        level_render_state.camera_to = c[2];
    }
    UpdateFog();
    level_tfrag_draw_distance = 500 * 1024.0f; /* 500 units, in 1/1024 */
    level_tie_draw_distance = 720.0f;
    shrub_draw_distance = 500.0f;
    moby_draw_distance = 500;
    level_particle_clip_dist = 2000 * 1024;
    SetBackgroundColor(render_view_params.background[0], render_view_params.background[1],
                       render_view_params.background[2]);
    VU0_loadMicroProgram(frame_vu0_micro_program);
    FastMemZero16(level_point_lights, 256);
    FastMemZero16(level_point_light_data, 384);
    FastMemZero16(level_directional_lights, 1024);
    /* Directional lights: as far away as the sun. */
    {
        char *p = PART(directional_lights);
        int n = *(int *)p;

        p += PART_HEAD_SIZE;
        if (n >= MAX_DIRECTIONAL_LIGHTS) {
            STUB_printf(too_many_moby_lights_msg);
            n = MAX_DIRECTIONAL_LIGHTS;
        }
        if (n != 0) {
            copy_memory_by_alignment(level_directional_lights, p, n << 6);
        }
    }
    /* Environment zones: balls in which the light on the mobys changes, first all the balls, then their lights. */
    if (file->environment_zones != 0) {
        char *p = PART(environment_zones);

        env_zone_count = *(int *)p;
        p += PART_HEAD_SIZE;
        if (env_zone_count != 0) {
            EnvironmentLight *light;
            int i;

            copy_memory_by_alignment(env_zone_spheres, p, env_zone_count << 4);
            copy_memory_by_alignment(env_zone_lights, p + (env_zone_count << 4), env_zone_count << 7);
            for (i = 0; i < env_zone_count; i++) {
                light = &env_zone_lights[i];
                if (light->first_light < 0) {
                    light->first_light = NO_DIRECTIONAL_LIGHT;
                }
                if (light->second_light < 0) {
                    light->second_light = NO_DIRECTIONAL_LIGHT;
                }
            }
        }
    } else {
        env_zone_count = 0;
    }
    /* The ground starts without point lights, and gets its light in lists of 1023 pieces. */
    {
        int i;

        for (i = 0; i < tfrag_count; i++) {
            tfrag_records[i].point_lights = NO_POINT_LIGHTS;
        }
    }
    {
        int i = 0;

        while (i < tfrag_count) {
            unsigned short *q = (unsigned short *)TFRAG_LIST;
            int j;

            for (j = 0; j < TFRAG_LIST_LENGTH && i < tfrag_count; j++) {
                *q = i;
                q++;
                i++;
            }
            *q = LIST_END;
            LightTfrags(TFRAG_LIST);
        }
    }
    /* The help texts of this language; their offsets are from the start of the part. */
    if (file->help_texts[0] != 0) {
        int language = g_game_language * 4;
        char *p = (char *)file + *(int *)((char *)file + language + 16); /* file->help_texts[g_game_language] */
        int size;
        int i;

        help_popup_state.count = *(int *)p;
        p += 4;
        size = *(int *)p; /* of the part, with these two numbers */
        p += 4;
        help_text_entries = (HelpText *)mem;
        size += 3;
        size &= ~3;
        size -= 8;
        CHECK_LEVEL_HEAP(mem, size);
        copy_memory_by_alignment(mem, p, size);
        for (i = 0; i < help_popup_state.count; i++) {
            int delta = (int)help_text_entries - 8;

            help_text_entries[i].text += delta;
        }
        mem = (char *)(((u32)mem + size + 0x3F) & 0xFFFFFFC0);
    }
    /* Ties. They are sorted by class, so a class only has to know its first one and their number. */
    {
        char *p = PART(ties);
        int n = *(int *)p;
        int i;
        int last;

        level_tie_instances = (TieInstance *)mem;
        p += PART_HEAD_SIZE;
        tie_instance_count = n;
        CHECK_LEVEL_HEAP(mem, (u64)n << 5);
        mem += n << 5;
        if (n != 0) {
            FastMemSet(level_tie_instances, 0, n << 5);
        }
        mem = ALIGN64(mem);
        level_tie_matrices = (TieMatrix *)mem;
        CHECK_LEVEL_HEAP(mem, (u64)tie_instance_count * sizeof(TieMatrix));
        mem += tie_instance_count * sizeof(TieMatrix);
        if (tie_instance_count != 0) {
            FastMemSet(level_tie_matrices, 0, tie_instance_count * sizeof(TieMatrix));
        }
        last = -1;
        tie_instances_end = level_tie_instances + tie_instance_count;
        for (i = 0; i < tie_instance_count; i++) {
            TieInstance *inst = level_tie_instances + i;
            TieMatrix *mtx = level_tie_matrices + i;
            LevelTieRecord *record = (LevelTieRecord *)p;
            int id;
            float scale;

            inst->class_slot = tie_class_slot_by_id[record->class_id];
            if (inst->class_slot != last) {
                level_tie_classes[inst->class_slot]->first_instance = inst;
                level_tie_classes[inst->class_slot]->instance_count = 0;
                last = inst->class_slot;
            }
            level_tie_classes[inst->class_slot]->instance_count++;
            inst->matrix = mtx;
            inst->draw_distance = (float)record->draw_distance;
            inst->point_lights = NO_POINT_LIGHTS;
            inst->light_changed = 0;
            inst->dir_lights = 0;
            id = record->occlusion;
            qcopy(mtx, record->matrix[0]);
            qcopy(&mtx->axes[1], record->matrix[1]);
            qcopy(&mtx->axes[2], record->matrix[2]);
            qcopy(&mtx->pos, record->matrix[3]);
            inst->occlusion = id; /* its number in the occlusion part, until that is read */
            p += sizeof(LevelTieRecord);
            mtx->pos.w = level_tie_classes[inst->class_slot]->unit;
            transform_vector_by_basis(inst, level_tie_classes[inst->class_slot]->center, mtx);
            scale = FastVecLength(mtx);
            scale = max_float(scale, FastVecLength(&mtx->axes[1]));
            inst->radius = level_tie_classes[inst->class_slot]->radius * max_float(scale, FastVecLength(&mtx->axes[2]));
            scale_vector(inst, inst, mtx->pos.w);
            FastVecAdd(inst, inst, &mtx->pos);
            level_tie_matrices[i].axes[0].w = 1.0f / FastVecLength(&level_tie_matrices[i]);
            level_tie_matrices[i].axes[1].w = 1.0f / FastVecLength(&level_tie_matrices[i].axes[1]);
            level_tie_matrices[i].axes[2].w = 1.0f / FastVecLength(&level_tie_matrices[i].axes[2]);
            copy_memory_by_alignment(mtx->colors, p, sizeof(mtx->colors));
            p += sizeof(mtx->colors);
            inst->dir_lights = *(unsigned short *)p;
            p += 16;
        }
    }
    {
        unsigned short *q = (unsigned short *)SCRATCHPAD;
        int i;

        for (i = 0; i < tie_instance_count; i++) {
            *q++ = i;
        }
        *q = LIST_END;
        LightTies((void *)SCRATCHPAD);
    }
    /* Shrubs, in the same way. */
    {
        char *p = PART(shrubs);
        int n = *(int *)p;
        int last;
        int i;

        level_shrub_instances = (ShrubInstance *)mem;
        p += PART_HEAD_SIZE;
        level_shrub_count = n;
        CHECK_LEVEL_HEAP(mem, (u64)n << 5);
        mem += n << 5;
        if (n != 0) {
            FastMemSet(level_shrub_instances, 0, n << 5);
        }
        mem = ALIGN64(mem);
        shrub_matrices = (ShrubMatrix *)mem;
        CHECK_LEVEL_HEAP(mem, (u64)level_shrub_count << 6);
        mem += level_shrub_count << 6;
        if (level_shrub_count != 0) {
            FastMemSet(shrub_matrices, 0, level_shrub_count << 6);
        }
        shrub_vertex_colors = (unsigned char *)mem;
        CHECK_LEVEL_HEAP(mem, (u64)level_shrub_count * SHRUB_COLORS_SIZE);
        mem += level_shrub_count * SHRUB_COLORS_SIZE;
        mem = ALIGN64(mem);
        if (level_shrub_count != 0) {
            FastMemSet(shrub_vertex_colors, 0, level_shrub_count * SHRUB_COLORS_SIZE);
        }
        last = -1;
        shrub_color_buffer_descriptor[1] = (int)shrub_vertex_colors;
        shrub_instances_end = level_shrub_instances + level_shrub_count;
        for (i = 0; i < level_shrub_count; i++) {
            ShrubInstance *inst = level_shrub_instances + i;
            ShrubMatrix *mtx = shrub_matrices + i;
            LevelShrubRecord *record = (LevelShrubRecord *)p;
            int cls = shrub_class_slot_by_id[record->class_id];
            float scale;

            inst->class_slot = cls;
            if (cls != last) {
                last = cls;
                shrub_class_table[cls]->first_instance = inst;
                shrub_class_table[cls]->instance_count = 0;
            }
            shrub_class_table[cls]->instance_count++;
            inst->index = i;
            inst->draw_distance = record->draw_distance;
            if (inst->draw_distance < 16.0f) {
                inst->draw_distance = 16.0f;
            }
            inst->light_changed = 0;
            inst->point_lights = NO_POINT_LIGHTS;
            if (shrub_class_table[cls]->flat_picture != 0) {
                float d;

                inst->flat_distance = truncate_float_to_s32(*shrub_class_table[cls]->flat_picture);
                d = IntToFloat(inst->flat_distance) + 24.0f; /* the picture shows for at least 24 units */
                if (inst->draw_distance < d) {
                    inst->draw_distance = d;
                }
            }
            qcopy(mtx, record->matrix[0]);
            qcopy(&mtx->y_axis, record->matrix[1]);
            qcopy(&mtx->z_axis, record->matrix[2]);
            qcopy(&mtx->pos, record->matrix[3]);
            p += sizeof(LevelShrubRecord);
            mtx->pos.w = shrub_class_table[cls]->unit;
            {
                /* its width and height for the flat picture, 1.0 is 0x1000 */
                float width = (FastVecLength(mtx) + FastVecLength(&mtx->y_axis)) * 0.5f;
                float height = FastVecLength(&mtx->z_axis);
                int width_fixed = truncate_float_to_s32(width * 4096.0f);
                int height_fixed = truncate_float_to_s32(height * 4096.0f);

                if (height_fixed > 0x10000) {
                    height_fixed = 0x10000;
                }
                if (width_fixed > 0x10000) {
                    width_fixed = 0x10000;
                }
                mtx->z_axis.w = width_fixed | (height_fixed << 16);
            }
            {
                int r;
                int g;
                int b;

                r = *(int *)p;
                p += 4;
                g = *(int *)p;
                p += 4;
                b = *(int *)p;
                p += 8; /* blue, and 4 bytes that are not used */
                g = (g << 8) | 0x80000000; /* 0x80 is a full alpha */
                mtx->x_axis.w = (b << 16) | g | r;
            }
            inst->dir_lights = *(unsigned short *)p;
            p += 16;
            transform_vector_by_basis(inst, shrub_class_table[cls], mtx);
            scale = FastVecLength(mtx);
            scale = max_float(scale, FastVecLength(&mtx->y_axis));
            inst->radius = shrub_class_table[cls]->radius * max_float(scale, FastVecLength(&mtx->z_axis));
            scale_vector(inst, inst, mtx->pos.w);
            FastVecAdd(inst, inst, &mtx->pos);
        }
    }
    {
        unsigned short *q = (unsigned short *)SCRATCHPAD;
        int i;

        for (i = 0; i < level_shrub_count; i++) {
            *q++ = i;
        }
        *q = LIST_END;
        LightShrubs((void *)SCRATCHPAD);
    }
    /* The mean colour of the light on each shrub, for its flat picture. */
    {
        int i;

        for (i = 0; i < level_shrub_count; i++) {
            unsigned char *q = shrub_vertex_colors + i * SHRUB_COLORS_SIZE;
            int r = 0;
            int g = 0;
            int b = 0;
            int n = SHRUB_COLORS;
            int j;

            for (j = 0; j < n; j++) {
                r += q[0];
                g += q[1];
                b += q[2];
                q += 4;
            }
            g /= n;
            b /= n;
            r /= n;
            /* KEPT: shrub_matrices[i].y_axis.w */
            *(int *)((char *)shrub_matrices + i * 64 + 28) = (b << 16) | (g << 8) | r;
        }
    }
    /* Cameras: the places with a camera of their own (setup_level_cameras). */
    if (file->cameras != 0) {
        char *p = PART(cameras);
        int n = *(int *)p;
        int i;

        camera_descriptors = (LevelCameraRow *)mem;
        p += PART_HEAD_SIZE;
        gCameraDefCountLvl = n;
        CHECK_LEVEL_HEAP(mem, (u64)n << 5);
        mem += n << 5;
        if (n != 0) {
            FastMemSet(camera_descriptors, 0, n << 5);
        }
        mem = ALIGN64(mem);
        for (i = 0; i < gCameraDefCountLvl; i++) {
            TAKE(int, camera_descriptors[i].id);
            TAKE_VECTOR(camera_descriptors[i].pos[0], camera_descriptors[i].pos[1], camera_descriptors[i].pos[2]);
            TAKE_VECTOR(camera_descriptors[i].rot[0], camera_descriptors[i].rot[1], camera_descriptors[i].rot[2]);
            TAKE(int, camera_descriptors[i].info);
        }
    }
    /* Sound boxes. set_sound_box_update finds the function for the type of each. */
    if (file->sound_boxes != 0) {
        char *p = PART(sound_boxes);
        int n = *(int *)p;

        p += PART_HEAD_SIZE;
        voice_pool.updater_count = n;
        if (n != 0) {
            int size = n * sizeof(SoundUpdater);
            int i;

            voice_pool.updaters = (SoundUpdater *)mem;
            CHECK_LEVEL_HEAP(mem, size);
            mem += size;
            mem = ALIGN64(mem);
            FastMemSet(voice_pool.updaters, 0, size);
            for (i = 0; i < voice_pool.updater_count; i++) {
                SoundUpdater *box = voice_pool.updaters + i;

                copy_memory_by_alignment(box, p, sizeof(SoundUpdater));
                p += sizeof(SoundUpdater);
                set_sound_box_update((short *)box);
            }
        } else {
            voice_pool.updaters = 0;
        }
    }
    /* The mobys, and room for `spare` more that come and go while the hero plays. Which of them are there depends on
       what was killed before and on the missions (enum MobySpawnFlags). */
    {
        char *p = PART(mobys);
        int spare;
        int count = 0; /* of those that are there */
        int n;
        char *next;
        int i;

        n = *(int *)p;
        p += 4;
        spare = *(int *)p;
        p += 12;
        /* Keep the retail overlay buffer in use for the vanilla arena. Expanded
         * mod streams can give larger file-order maps their own level memory. */
        if (EXPANDED_LEVEL_RAM && n > 64) {
            idx = (short *)mem;
            mem += n * sizeof(*idx);
            mem = ALIGN64(mem);
        }
        moby_array_start = (Moby *)mem;
        CHECK_LEVEL_HEAP(mem, (((u64)n + (u64)spare) << 8) + ((u64)spare << 7));
        FastMemSet(mem, 0, (n + spare) << 8);
        for (i = 0; i < n; i++) {
            int mission;
            int flags;
            int uid;
            int bolts;
            int bolts_after_mission;
            int full_bolts;
            int bolts_now;
            unsigned char bolt_source = DEATH_NOT_REMEMBERED;
            int skip = 0;

            next = p + ((*(int *)p >> 2) << 2); /* a record starts with its size */
            p += 4;
            TAKE(int, mission);
            TAKE(int, flags);
            TAKE(int, uid);
            TAKE(int, bolts);
            TAKE(int, bolts_after_mission);
            full_bolts = bolts;
            bolts_now = full_bolts;
            /* Is it there now? And how many bolts does it hold: half of them when it was killed before. */
            if (flags != 0) {
                tmp = g_current_level_index; /* read before the test: see the loop of the groups */
                if (flags & MOBY_SPAWN_BOLT_SOURCE) {
                    bolt_source = find_or_assign_bolt_source_slot(tmp, uid);
                } else {
                    bolt_source = BOLTS_NOT_COUNTED;
                }
                if (MOBYS_GONE_AT_CHECKPOINT[uid] != 0) {
                    skip = 1;
                } else if (flags & (MOBY_SPAWN_UNTIL_MISSION | MOBY_SPAWN_AFTER_MISSION)) {
                    if (mission_state[mission] == MISSION_DONE) {
                        if (flags & MOBY_SPAWN_AFTER_MISSION) {
                            full_bolts = bolts_after_mission;
                            if (IS_MARKED(session_moby_killed, uid)) {
                                bolts_now = (full_bolts + 1) / 2;
                            } else {
                                bolts_now = full_bolts;
                            }
                        } else {
                            skip = 1;
                        }
                    } else {
                        if (flags & MOBY_SPAWN_UNTIL_MISSION) {
                            if (IS_MARKED(level_moby_killed[g_current_level_index], uid)) {
                                bolts_now = (bolts + 1) / 2;
                            }
                        } else {
                            skip = 1;
                        }
                    }
                } else if (flags & MOBY_SPAWN_ONCE_A_VISIT) {
                    if (IS_MARKED(session_moby_killed, uid)) {
                        skip = 1;
                    }
                } else if ((flags & (MOBY_SPAWN_UNTIL_KILLED | MOBY_SPAWN_ONCE_A_VISIT)) == MOBY_SPAWN_UNTIL_KILLED) {
                    if (IS_MARKED(level_moby_killed[g_current_level_index], uid)) {
                        skip = 1;
                    }
                }
            }
            if (skip) {
                idx[i] = -1;
            } else {
                Moby *m;
                int on_ground;
                float height;
                int var_row;
                int red;
                int green;
                int blue;
                int lights;

                /* It is there: fills its Moby from the record. */
                idx[i] = count;
                m = moby_array_start + count;
                InitMobyInstance(m, *(int *)p);
                p += 4;
                m->bolt_source = bolt_source;
                m->save_id = uid;
                m->mission = mission;
                m->bolts = bolts_now;
                m->full_bolts = full_bolts;
                if (m->pclass != 0) {
                    m->scale = m->pclass->scale * *(float *)p;
                }
                p += 4;
                TAKE(unsigned short, m->draw_dist);
                m->update_dist = *(unsigned char *)p;
                p += 12;
                TAKE_VECTOR(m->pos.x, m->pos.y, m->pos.z);
                TAKE_VECTOR(m->rot.x, m->rot.y, m->rot.z);
                TAKE(unsigned char, m->group);
                TAKE(int, on_ground);
                TAKE(float, height);
                if (on_ground != 0) {
                    float ground = probe_ground_height(&m->pos.x, 0, 0.5f);

                    if (0.0f < ground) {
                        m->pos.z = ground + height;
                    }
                }
                p += 4;
                var_row = *(int *)p;
                m->occlusion = OCCLUSION_ALWAYS_VISIBLE;
                p += 4;
                (*(int *)&m->pvars) = var_row; /* the variables follow below */
                if (*(int *)p == 0) {
                    m->occlusion = 0; /* the occlusion part has a row for it */
                }
                p += 4;
                if (m->pclass != 0) {
                    m->pclass->flags |= *(unsigned short *)p;
                }
                m->flags |= *(unsigned short *)p;
                p += 4;
                if (m->pclass != 0) {
                    moby_build_matrix(m);
                }
                TAKE(int, red);
                TAKE(int, green);
                TAKE(int, blue);
                TAKE(int, lights);
                m->ambient_color = (blue << 16) + (green << 8) + red;
                set_moby_light(m, m->ambient_color, 0, 0, 0);
                (*(int *)&m->light) = lights;
                if (*(int *)p != -1) {
                    set_map_point_moby((int)m, *(int *)p);
                }
                count++;
            }
            p = next;
        }
        level_mobys_end = moby_array_start + count;
        level_mobys_end->state = MOBY_LIST_END;
        CHECK_LEVEL_HEAP(mem, ((u64)count + (u64)spare) << 8);
        mem += (count + spare) << 8;
        level_moby_memory_end = mem;
        /* 128 bytes more for each of these, for their variables (MOBY_VARS_SIZE of CreateMoby) */
        CHECK_LEVEL_HEAP(mem, (u64)spare << 7);
        mem += spare << 7;
        mem = ALIGN64(mem);
        moby_array_last = (Moby *)((int)moby_array_start + ((count + spare) << 8) - 256);
    }
    /* The variables of cameras, sound boxes and mobys: each gets its own copy, and the table then says where. */
    if (file->var_data != 0) {
        char *data = PART(var_data);
        VarPart *table = (VarPart *)PART(var_table);
        int i;
        Moby *m;

        for (i = 0; i < gCameraDefCountLvl; i++) {
            int row = camera_descriptors[i].info;

            if (row < 0) {
                camera_descriptors[i].info = 0;
            } else {
                int size = table[row].size;
                char *src = data + table[row].offset;

                camera_descriptors[i].info = (int)mem;
                CHECK_LEVEL_HEAP(mem, size);
                FastMemCopy(mem, src, size);
                table[row].offset = (int)mem;
                CHECK_LEVEL_HEAP(mem, size);
                mem += size;
            }
        }
        for (i = 0; i < voice_pool.updater_count; i++) {
            int row = (int)voice_pool.updaters[i].vars;

            if (row < 0) {
                voice_pool.updaters[i].vars = 0;
            } else {
                int size = table[row].size;
                char *src = data + table[row].offset;

                voice_pool.updaters[i].vars = mem;
                CHECK_LEVEL_HEAP(mem, size);
                FastMemCopy(mem, src, size);
                table[row].offset = (int)mem;
                CHECK_LEVEL_HEAP(mem, size);
                mem += size;
            }
        }
        for (m = moby_array_start; m != level_mobys_end; m++) {
            int row = (*(int *)&m->pvars);

            if (row < 0) {
                (*(int *)&m->pvars) = 0;
            } else {
                int size = table[row].size;
                char *src = data + table[row].offset;

                (*(int *)&m->pvars) = (int)mem;
                CHECK_LEVEL_HEAP(mem, size);
                FastMemCopy(mem, src, size);
                table[row].offset = (int)mem;
                CHECK_LEVEL_HEAP(mem, size);
                mem += size;
            }
        }
        mem = ALIGN64(mem);
    }
    /* Variables that hold the number of a moby in the file: now its number in the level, or -1. A row of the table that
       still has an offset belongs to nothing that is there. */
    if (file->moby_links != 0) {
        VarFixup *fixup = (VarFixup *)PART(moby_links);
        VarPart *table = (VarPart *)PART(var_table);

        while (fixup->row >= 0) {
            int vars = table[fixup->row].offset;
            int offset = fixup->offset;

            if (vars >= (int)file) {
                int *link = (int *)(vars + offset);

                if (*link >= 0) {
                    *link = idx[*link];
                }
            }
            fixup++;
        }
    }
    /* Variables that point to others of the same moby. */
    if (file->var_pointers != 0) {
        VarFixup *fixup = (VarFixup *)PART(var_pointers);
        VarPart *table = (VarPart *)PART(var_table);

        while (fixup->row >= 0) {
            int vars = table[fixup->row].offset;
            int offset = fixup->offset;

            if (vars >= (int)file) {
                int *link = (int *)(vars + offset);

                *link += vars;
            }
            fixup++;
        }
    }
    /* The groups of mobys: lists of their numbers. The ones that are not there are taken out; a list without any is
       0. */
    if (file->moby_groups != 0) {
        char *q = PART(moby_groups);
        char *base = mem;
        int *offset;
        int n;
        int size;
        int i;

        n = *(int *)q;
        q += 4;
        size = *(int *)q;
        offset = (int *)(q + 12);
        CHECK_LEVEL_HEAP(mem, size);
        mem += size;
        q = (char *)offset + (n << 2);
        mem = ALIGN64(mem);
        if (size != 0) {
            FastMemCopy(base, q, size);
        }
        FastMemSet(level_moby_groups, 0, MOBY_GROUPS * sizeof(int));
        for (i = 0; i < n; i++, offset++) {
            tmp = *offset;
            if (tmp >= 0) {
                int g = (int)(base + tmp);
                unsigned short *src;
                short *dst;

                level_moby_groups[i] = g;
                src = (unsigned short *)g;
                dst = (short *)src;
                moby_group_count = i + 1;
                do {
                    int entry = *src;
                    short number;

                    tmp = *(short *)src;
                    g = (entry & GROUP_NUMBER) << 1; /* the entry's slot in the moby index, in two steps */
                    g += (int)idx;
                    tmp &= GROUP_END;
                    number = *(short *)g;
                    if (number >= 0) {
                        *dst++ = number;
                    }
                    if (tmp) {
                        if (level_moby_groups[i] < (int)dst) {
                            dst[-1] |= GROUP_END;
                        } else {
                            level_moby_groups[i] = 0;
                        }
                        break;
                    }
                    src++;
                } while (!tmp);
            }
        }
    }
    /* Data that several mobys have in common, and the variables that point to it. */
    if (file->shared_vars != 0) {
        char *q = PART(shared_vars);
        char *base = mem;
        VarPart *table;
        int size;
        int n;
        int i;

        size = *(int *)q;
        q += 4;
        n = *(int *)q;
        q += 12;
        CHECK_LEVEL_HEAP(mem, size);
        mem += size;
        mem = ALIGN64(mem);
        if (size != 0) {
            FastMemCopy(base, q, size);
        }
        q += size;
        table = (VarPart *)PART(var_table);
        for (i = 0; i < n; i++) {
            int w = *(int *)q;
            int hi = w >> 16;
            int x = table[w & 0xFFFF].offset;

            if (x >= (int)file) {
                *(int *)(x + hi) = (int)(base + *(int *)(q + 4));
            }
            q += 8;
        }
    }
    /* Paths. */
    if (file->paths != 0) {
        char *q = PART(paths);
        char *src;
        int size;
        int i;

        level_path_count = *(int *)q;
        src = q + *(int *)(q + 4);
        size = *(int *)(q + 8);
        level_path_data = mem;
        CHECK_LEVEL_HEAP(mem, size);
        mem += size;
        q += 16;
        mem = ALIGN64(mem);
        if (size != 0) {
            FastMemCopy(level_path_data, src, size);
        }
        for (i = 0; i < level_path_count; i++) {
            level_paths[i] = level_path_data + *(int *)q;
            q += 4;
        }
    }
    /* Rails: a row with the ball around each and if it is a loop, then the offsets of the curves, then the curves. */
    if (file->rails != 0) {
        char *q = PART(rails);
        char *src;
        char *base;
        int n;
        int size;
        int i;

        n = *(int *)q;
        level_rail_count = n;
        src = q + *(int *)(q + 4);
        size = *(int *)(q + 8);
        level_rails = (LevelRail *)mem;
        CHECK_LEVEL_HEAP(mem, (u64)n << 5);
        mem += n << 5;
        q += 16;
        mem = ALIGN64(mem);
        if (n > 0) {
            LevelRail *e = level_rails;

            i = n;
            do {
                qcopy(e, q);
                q += 16;
                e->loops = *(int *)q;
                q += 16;
                e++;
            } while (--i != 0);
        }
        base = mem;
        CHECK_LEVEL_HEAP(mem, size);
        mem += size;
        mem = ALIGN64(mem);
        if (size != 0) {
            FastMemCopy(base, src, size);
        }
        for (i = 0; i < level_rail_count; i++) {
            level_rails[i].spline = (Spline *)(base + *(int *)q);
            q += 4;
        }
    }
    /* Clip volumes (what for: collision_queries.c), cuboids, spheres and cylinders. The last three have the layout of a
       LevelCuboid. */
    if (file->clip_volumes != 0) {
        char *q = PART(clip_volumes);
        int n = *(int *)q;
        int i;

        level_clip_volumes = mem;
        level_clip_volume_count = n;
        q += PART_HEAD_SIZE;
        CHECK_LEVEL_HEAP(mem, (u64)n * CLIP_VOLUME_SIZE);
        mem += n * CLIP_VOLUME_SIZE;
        mem = ALIGN64(mem);
        if (n != 0) {
            FastMemSet(level_clip_volumes, 0, n * CLIP_VOLUME_SIZE);
        }
        for (i = 0; i < level_clip_volume_count; i++) {
            /* BUG: copies 144 bytes, but the next one starts 128 further, so the last 16 are the start of that one. */
            copy_memory_by_alignment(level_clip_volumes + i * CLIP_VOLUME_SIZE, q, CLIP_VOLUME_SIZE);
            q += 128;
        }
    }
    if (file->cuboids != 0) {
        char *q = PART(cuboids);
        int n = *(int *)q;
        int i;

        level_cuboids = mem;
        q += PART_HEAD_SIZE;
        level_cuboid_count = n;
        CHECK_LEVEL_HEAP(mem, (u64)n << 7);
        mem += n << 7;
        mem = ALIGN64(mem);
        if (n != 0) {
            FastMemSet(level_cuboids, 0, n << 7);
        }
        for (i = 0; i < level_cuboid_count; i++) {
            copy_memory_by_alignment(level_cuboids + (i << 7), q, 128);
            q += 128;
        }
    }
    if (file->spheres != 0) {
        char *q = PART(spheres);
        int n = *(int *)q;
        int i;

        level_spheres = mem;
        q += PART_HEAD_SIZE;
        level_sphere_count = n;
        CHECK_LEVEL_HEAP(mem, (u64)n << 7);
        mem += n << 7;
        mem = ALIGN64(mem);
        if (n != 0) {
            FastMemSet(level_spheres, 0, n << 7);
        }
        for (i = 0; i < level_sphere_count; i++) {
            copy_memory_by_alignment(level_spheres + (i << 7), q, 128);
            q += 128;
        }
    }
    if (file->cylinders != 0) {
        char *q = PART(cylinders);
        int n = *(int *)q;
        int i;

        level_cylinders = mem;
        q += PART_HEAD_SIZE;
        level_cylinder_count = n;
        CHECK_LEVEL_HEAP(mem, (u64)n << 7);
        mem += n << 7;
        mem = ALIGN64(mem);
        if (n != 0) {
            FastMemSet(level_cylinders, 0, n << 7);
        }
        for (i = 0; i < level_cylinder_count; i++) {
            copy_memory_by_alignment(level_cylinders + (i << 7), q, 128);
            q += 128;
        }
    }
    /* Cells of 16 x 16 units, 64 x 64 of them: what stops the camera, and the circle zones in each. */
    if (file->camera_collision_grid != 0) {
        char *q = PART(camera_collision_grid);
        int size = *(int *)q;

        camera_collision_grid = mem;
        q += PART_HEAD_SIZE;
        size += CELL_LIST_SIZE;
        CHECK_LEVEL_HEAP(mem, size);
        mem += size;
        copy_memory_by_alignment(camera_collision_grid, q, size);
        mem = ALIGN64(mem);
    }
    if (file->circle_zone_grid != 0) {
        char *q = PART(circle_zone_grid);
        int size = *(int *)q;

        level_circle_zone_grid = mem;
        q += PART_HEAD_SIZE;
        size += CELL_LIST_SIZE;
        CHECK_LEVEL_HEAP(mem, size);
        mem += size;
        copy_memory_by_alignment(level_circle_zone_grid, q, size);
        mem = ALIGN64(mem);
    }
    /* The circle zones that the last grid speaks of. */
    if (file->circle_zones != 0) {
        char *q = PART(circle_zones);
        int n = *(int *)q;

        level_circle_zones = mem;
        q += PART_HEAD_SIZE;
        level_circle_zone_count = n;
        CHECK_LEVEL_HEAP(mem, (u64)n << 5);
        mem += n << 5;
        mem = ALIGN64(mem);
        if (n != 0) {
            copy_memory_by_alignment(level_circle_zones, q, n << 5);
        }
    }
    /* Places with the light of the surroundings: a moby can take the nearest one (apply_nearest_environment_sample). */
    if (file->environment_samples != 0) {
        char *q = PART(environment_samples);
        int n = *(int *)q;

        environment_samples = mem;
        environment_sample_count = n;
        q += PART_HEAD_SIZE;
        CHECK_LEVEL_HEAP(mem, (u64)n * ENVIRONMENT_SAMPLE_SIZE);
        mem += n * ENVIRONMENT_SAMPLE_SIZE;
        mem = ALIGN64(mem);
        if (n != 0) {
            copy_memory_by_alignment(environment_samples, q, n * ENVIRONMENT_SAMPLE_SIZE);
        }
    }
    /* No particles yet. */
    particle_pool = mem;
    CHECK_LEVEL_HEAP(mem, PARTICLE_POOL_SIZE);
    mem += PARTICLE_POOL_SIZE;
    particle_pool_field_8 = -1;
    particle_pool_field_4 = 0;
    level_particle_count = 0;
    FastMemZero16(particle_slot_bitmap, 512);
    level_render_state.ship = 0;
    /* The ship of the hero, on the levels where it has a place. On Gemlik the purple ship is one of the mobys of the
       file when the hero comes with it. */
    if (0.0f < ship[0]) {
        Moby *m;

        if (g_current_level_index == LEVEL_GEMLIK && level_render_state.ship_model == SHIP_MODEL_PURPLE) {
            if (ship_level_entry_active != 0) {
                for (m = moby_array_start; m->state != MOBY_LIST_END; m++) {
                    if (m->oclass == ship_class_ids[level_render_state.ship_model]) {
                        set_hero_ship((char *)m);
                        MobySetAnimation(m, 1, 0);
                        break;
                    }
                }
            }
        }
        if (level_render_state.ship == 0) {
            float rot;

            m = CreateMoby(ship_class_ids[level_render_state.ship_model]);
            m->pos.x = ship[0];
            m->pos.y = ship[1];
            m->pos.z = ship[2];
            rot = ship[3];
            (*(void **)&m->update) = update_hero_ship;
            m->draw_dist = 255; /* always */
            m->rot.z = rot;
            m->update_dist = 16;
            m->flags &= ~MOBY_NO_UPDATE;
            MobySetAnimation(m, 1, 0);
            moby_build_matrix(m);
            level_render_state.ship = m;
            set_map_point_moby((int)m, 0);
        }
    }
    /* Occlusion: what cannot be seen from where the camera is. Rows of two numbers for the ground, the ties and the
       mobys: the number of a bit, and which one it is for. When the level was changed after this part was made the
       rows do not fit: then all of the ground can always be seen, and a tie or a moby too that has no row. */
    if (occlusion_grid != 0 && file->occlusion != 0) {
        int *row = (int *)PART(occlusion);
        int *head;
        int tfrag_rows;
        int tie_rows;
        int moby_rows;
        int tfrags_wrong = 1;
        int ties_wrong;

        head = row;
        tfrag_rows = row[0];
        tie_rows = row[1];
        moby_rows = row[2];
        row += 4;
        if (tfrag_count == tfrag_rows) {
            int i;

            tfrags_wrong = 0;
            for (i = 0; i < tfrag_rows; i++) {
                if (tfrag_records[i].occlusion_id != row[1]) {
                    tfrags_wrong = 1;
                }
                row += 2;
            }
        } else {
            row += tfrag_rows * 2;
        }
        ties_wrong = 1;
        if (tie_instances_end - level_tie_instances == tie_rows) {
            int i;

            ties_wrong = 0;
            for (i = 0; i < tie_rows; i++) {
                int id = (unsigned short)row[1];

                if (level_tie_instances[i].occlusion != id) {
                    ties_wrong = 1;
                }
                row += 2;
            }
        } else {
            row += tie_rows * 2;
        }
        {
            Moby *m;
            int any_missing = 0;
            int missing = 0;
            int total = 0;

            /* Mobys find their row by save_id. The ground and the ties follow below, each with its own test. */
            for (m = moby_array_start; m->state != MOBY_LIST_END; m++) {
                if (m->occlusion != OCCLUSION_ALWAYS_VISIBLE) {
                    int save_id = (*(short *)&m->save_id);
                    int j;

                    total++;
                    for (j = 0; j < moby_rows; j++) {
                        if (row[j * 2 + 1] == save_id) {
                            break;
                        }
                    }
                    if (j == moby_rows) {
                        m->occlusion = OCCLUSION_ALWAYS_VISIBLE;
                        any_missing = 1;
                        missing++;
                    } else {
                        int number = row[j * 2];

                        m->occlusion = OCCLUSION_BIT(number);
                    }
                }
            }
            if (any_missing) {
                STUB_printf(occlusion_moby_mismatch_fmt, missing, total);
            }
        }
        if (tfrags_wrong) {
            int i;

            STUB_printf(occlusion_tfrag_mismatch_msg);
            for (i = 0; i < tfrag_count; i++) {
                TFRAGS[i].occlusion = OCCLUSION_ALWAYS_VISIBLE;
            }
        } else {
            int i;

            row = head + 4;
            for (i = 0; i < tfrag_rows; i++) {
                int number = row[0];

                tfrag_records[i].occlusion = OCCLUSION_BIT(number);
                row += 2;
            }
        }
        if (ties_wrong) {
            TieInstance *t;
            int missing = 0;
            int total = 0;

            row = &head[tfrag_rows * 2 + 4];
            for (t = level_tie_instances; t != tie_instances_end; t++) {
                int id = t->occlusion;
                int j;

                total++;
                for (j = 0; j < tie_rows; j++) {
                    if (row[j * 2 + 1] == id) {
                        break;
                    }
                }
                if (j == tie_rows) {
                    t->occlusion = OCCLUSION_ALWAYS_VISIBLE;
                    missing++;
                } else {
                    int number = row[j * 2];

                    t->occlusion = OCCLUSION_BIT(number);
                }
            }
            STUB_printf(occlusion_tie_mismatch_fmt, missing, total);
        } else {
            int i;

            row = &head[tfrag_rows * 2 + 4];
            for (i = 0; i < tie_rows; i++) {
                int number = row[0];

                level_tie_instances[i].occlusion = OCCLUSION_BIT(number);
                row += 2;
            }
        }
        ((DebugMenu *)gDebugFreeCamLvl)->occlusion_mode = 2;
    } else {
        Moby *m;
        TieInstance *t;
        int i;

        /* No data: everything can always be seen. */
        STUB_printf(no_occlusion_data_msg);
        for (m = moby_array_start; m != moby_array_last; m++) {
            m->occlusion = OCCLUSION_ALWAYS_VISIBLE;
        }
        for (t = level_tie_instances; t != tie_instances_end; t++) {
            t->occlusion = OCCLUSION_ALWAYS_VISIBLE;
        }
        for (i = 0; i < tfrag_count; i++) {
            TFRAGS[i].occlusion = OCCLUSION_ALWAYS_VISIBLE;
        }
        ((DebugMenu *)gDebugFreeCamLvl)->occlusion_mode = 0;
    }
    /* All of the level is in place: resets what the game counts, and starts the hero and the camera. */
    Level_ResetGameplayGlobals();
    initialize_hero();
    reset_hero_to_idle();
    setup_level_cameras();
    Camera_UpdateFrame();
    reset_pad_history();
    enable_font_color_codes();
    active_homing_missiles[0] = 0;
    thrown_mine_list[0] = 0;
    decoy_list[0] = 0;
    level_frame_count = 0;
    nanotech_main_ball = 0;
    /* The US version and PAL v1.00 leave the list of the Glove of Doom as it was. */
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
    {
        int i;

        for (i = GLOVE_OF_DOOM_RING - 1; i >= 0; i--) {
            glove_of_doom_ring[i] = 0;
        }
    }
    glove_of_doom_ring_index = 0;
#endif
    /* The ship gets the same light as the hero. */
    if (level_render_state.ship != 0) {
        *(long *)((int *)&level_render_state.ship->light) = *(long *)((int *)&g_hero.moby->light);
    }
    /* The two differ in one word, the sixth: 0x0FFFFFFF for these levels, 0x17FFFFFF for the others. */
    switch (g_current_level_index) {
        case LEVEL_ARIDIA:
        case LEVEL_RILGAR:
        case LEVEL_BLARG:
        case LEVEL_UMBRIS:
        case LEVEL_BATALIA:
        case LEVEL_ORXON:
            level_render_setup_packet = level_render_setup_packet_alt;
            break;
        default:
            level_render_setup_packet = level_render_setup_packet_default;
            break;
    }
    level_render_setup_packet_copy = level_render_setup_packet;
    CHECK_LEVEL_HEAP(mem, 0);
    return mem;
}

/* ---- The start of a level ---- */

typedef int TextureMap __attribute__((mode(TI))); /* LevelClassRow.textures */
/* KEPT: active_scene_trigger (a SceneTrigger, structs/dialog.h) as a packed struct; with the real type the function
   below comes out 4 bytes longer. */
typedef struct {
    s32 pad0[2];
    s32 moby, dialog; /* 0x08 */
    s32 wait_until; /* 0x10 */
} __attribute__((packed)) PackedSceneTrigger;
extern u8 saved_mission_state[];
#define MISSIONS_IN_LEVEL 16
extern s32 mission_death_counts[MISSIONS_IN_LEVEL];
extern s32 level_texture_data_base MACRO_ADDR;
extern char *effect_texture_data_base MACRO_ADDR;
extern s32 level_textured_sphere_count MACRO_ADDR;
extern u32 level_textured_spheres MACRO_ADDR;
extern u32 level_textured_sphere_textures MACRO_ADDR;
extern s32 level_sound_slot_count MACRO_ADDR;
extern VoiceDefinition *level_sound_slots MACRO_ADDR;
extern char *level_occl_oct MACRO_ADDR;
extern char mem_report_separator_msg[];
extern s32 height_map_width MACRO_ADDR;
extern s32 height_map_rows MACRO_ADDR;
extern s32 height_map_min_height MACRO_ADDR;
extern s32 height_map_max_height MACRO_ADDR;
extern s32 height_map_data MACRO_ADDR;
extern s32 moby_class_count MACRO_ADDR;
extern s32 saved_sound_bank_handle MACRO_ADDR;
extern s32 swap_class_row_count MACRO_ADDR;
extern s32 loaded_swap_moby_class_set MACRO_ADDR;
extern s32 swap_moby_class_block_field_8 MACRO_ADDR;
extern s32 shrub_texture_ref_count MACRO_ADDR;
extern s32 sky_data MACRO_ADDR;
extern s32 tfrag_texture_ref_count MACRO_ADDR;
extern s32 tie_texture_ref_count MACRO_ADDR;
extern u64 level_mirror_1_gs_regs[3];
extern u64 level_mirror_2_gs_regs[3];
extern u64 level_mirror_3_gs_regs[3];
extern MobyClass *moby_class_headers[];
extern s16 moby_class_ids[];
extern s32 swap_class_ids[];
extern char *swap_class_data[];
extern s32 swap_class_packed_sizes[];
extern TextureMap swap_class_texture_maps[];
extern u16 swap_class_sound_ids[][16];
extern s32 particle_texture_ranges[];
extern s32 shrub_packed_texture_refs[];
extern s32 tfrag_packed_texture_refs[];
extern s32 tie_packed_texture_refs[];
extern char level_overlay_end[];
extern char sound_slot_out_of_range_msg[];
extern char class_sound_count_mismatch_fmt[];
extern char mem_report_header_msg[];
extern char mem_report_low_mem_fmt[];
extern char mem_report_code_fmt[];
extern char mem_report_dead_space_fmt[];
extern char mem_report_vu_chain_fmt[];
extern char mem_report_hud_fmt[];
extern char mem_report_gadget_buffer_fmt[];
extern char mem_report_tfrag_geom_fmt[];
extern char mem_report_no_tfrag_geom_msg[];
extern char mem_report_occlusion_fmt[];
extern char mem_report_sky_fmt[];
extern char mem_report_collision_fmt[];
extern char mem_report_texture_data_fmt[];
extern char mem_report_particle_vram_fmt[];
extern char mem_report_effects_vram_fmt[];
extern char mem_report_moby_classes_fmt[];
extern char mem_report_tie_classes_fmt[];
extern char mem_report_shrub_classes_fmt[];
extern char mem_report_moby_seqs_fmt[];
extern char mem_report_tie_instances_fmt[];
extern char mem_report_shrub_instances_fmt[];
extern char mem_report_mobys_fmt[];
extern char mem_report_moby_pvars_fmt[];
extern char mem_report_paths_fmt[];
extern char mem_report_particles_fmt[];
extern char mem_report_particle_pool_end_fmt[];
extern char mem_report_total_used_fmt[];
extern s32 g_current_level_index MACRO_ADDR;
extern s32 sound_bank_handle MACRO_ADDR;
extern s32 g_gs_texture_allocation_base MACRO_ADDR;
extern u8 mission_state[] MACRO_ADDR;
extern s32 level_frame_count MACRO_ADDR;
extern PackedSceneTrigger active_scene_trigger;

extern void use_level_collision(char *);
extern void print_moby_class_sizes(int *, int);
extern char *load_level_gameplay(s32);

/* KEPT: the file that all of this comes from, through the state of the load; level_root is the same address. */
extern LevelArchiveLoad level_archive_load_state MACRO_ADDR;

/* The size and the filter of the two kinds of mirror pictures: TEX0 of 128x128 or 64x64 points with a palette. */
#define MIRROR_TEX0(image, palette, buffer_width, size_log2)                                         \
    (((u64)((g_gs_texture_allocation_base + (image)) >> 8) | GS_TEX0_BUFFER_WIDTH(buffer_width) |    \
      GS_TEX0_PIXELS(GS_PIXELS_8) | GS_TEX0_WIDTH_LOG2(size_log2) | GS_TEX0_HEIGHT_LOG2(size_log2) | \
      GS_TEX0_HAS_ALPHA | GS_TEX0_PALETTE_BLOCK((g_gs_texture_allocation_base + (palette)) >> 8) |   \
      GS_TEX0_PALETTE_PIXELS(GS_PIXELS_32) | GS_TEX0_LOAD_PALETTE))
/* One size (MXL is 0), so the distance only chooses the filter: between the pixels up close. */
#define MIRROR_TEX1 0x0000FFA0000000E0
#define MIRROR_MIPTBP1 0x0040000400004000 /* there are no smaller copies */

/* One of the lists that the index leads to. */
#define LIST(name) ((char *)index + index->name)

/* The address of the pixels of a texture of the core file, with log2 of its width in the top bits. */
#define TEXTURE_ADDRESS(row) (level_texture_data_base + (row).pixels + (log2dim((row).width) << TEXTURE_SIZE_SHIFT))

/* A row of a list of classes. KEPT: the loops count in bytes. */
#define CLASS(row) ((LevelClassRow *)(row))
#define SHRUB_CLASS(row) ((LevelShrubClassRow *)(row))
#define SWAP_CLASS(row) ((SwapClassRow *)(row))

/* No set of swapped classes is loaded. */
#define NO_CLASS_SET (-1)
#define SWAP_CLASS_SOUNDS 15 /* and an end mark */

/* The report of the memory: a text with a size in KB or MB. */
#define LOW_MEMORY_SIZE 0x100000 /* the kernel */
#define FLOAT_TO_DOUBLE(value) ((*(f64 (*)(f32))float_to_double)(value))
#define KILOBYTES(bytes) FLOAT_TO_DOUBLE(IntToFloat((s32)(bytes)) * (1.0f / 1024.0f))
#define MEGABYTES(bytes) FLOAT_TO_DOUBLE(IntToFloat(bytes) * (1.0f / 1048576.0f))
#define PRINT ((void (*)())STUB_printf)
#define MEMORY (*(LevelMemory *)&lvl_resource_buffers)

/* The other versions have the list of the swapped classes at another place. */
#if defined(VERSION_US)
extern s32 D_U_L00_001AFC80[];
#define SWAP_CLASS_PARAMS D_U_L00_001AFC80
#elif defined(VERSION_PAL_V1)
extern s32 D_E1_L00_001AFC80[];
#define SWAP_CLASS_PARAMS D_E1_L00_001AFC80
#elif defined(VERSION_JP)
extern s32 D_J_L00_001AFE00[];
#define SWAP_CLASS_PARAMS D_J_L00_001AFE00
#else
#define SWAP_CLASS_PARAMS swap_class_packed_sizes
#endif

/* Starts a level. With `full` all of it is made ready: the pictures of the HUD, the textures, the classes, sky,
   collision and sounds of the core file, and the ship. Without it the level only starts again after the hero died.
   Then it loads the gameplay file, and at the end prints for the developers how the memory is used. With `keep` the
   hero goes on from the last checkpoint; else all that the levels remember is cleared. Returns 0. */
s32 start_level_from_files(s32 full, s32 keep) {
    LevelMemory *memory = &MEMORY;
    LevelIndex *index = (LevelIndex *)memory->draw_lists[0]; /* free as long as the level loads */
    CommonArchive *file = level_archive_load_state.shared;
    char *base;
    s32 used;
    char *numbers;
    char *free;
    char *end;
    SoundListRow *list;
    LevelTextureRow *moby_textures;
    LevelTextureRow *tfrag_textures;
    LevelTextureRow *tie_textures;
    LevelTextureRow *shrub_textures;
    char *sounds;
    s32 i;
    s32 j;
    s32 n;
    s32 k;
    s32 tfrag, moby, tie, shrub; /* textures */
    s32 swap;
    char *p;
    s32 sequence;
    char *q;
    s32 mission;
    s32 slot;
    s32 sound;
    char *row;

    if (full)
        LoadHudBanks();
    base = (char *)memory->assets;
    if (full) {
        FastMemCopy(index, (char *)(file->index.offset + (s32)file), file->index.size);
        level_texture_data_base = 0;
        copy_memory_by_alignment(mission_state, saved_mission_state + g_current_level_index * MISSIONS_IN_LEVEL,
                                 MISSIONS_IN_LEVEL);
        upload_texture_images((char *)(file->textures.offset + (s32)file), index->image_count, LIST(images));
        saved_sound_bank_handle = sound_bank_handle;
        flush_cache(0);
        used = fast_decompress((char *)(file->data.offset + (s32)file), base);

        level_texture_data_base = (s32)(base + index->texture_data);
        level_mirror_1_gs_regs[0] = MIRROR_TEX0(index->mirror_image, index->mirror_palette, 2, 7);
        level_mirror_1_gs_regs[1] = MIRROR_TEX1;
        level_mirror_1_gs_regs[2] = MIRROR_MIPTBP1;
        level_mirror_2_gs_regs[0] = MIRROR_TEX0(index->mirror_2_image, index->mirror_2_palette, 1, 6);
        level_mirror_2_gs_regs[1] = MIRROR_TEX1;
        level_mirror_2_gs_regs[2] = MIRROR_MIPTBP1;
        level_mirror_3_gs_regs[0] = MIRROR_TEX0(index->mirror_3_image, index->mirror_3_palette, 2, 7);
        level_mirror_3_gs_regs[1] = MIRROR_TEX1;
        level_mirror_3_gs_regs[2] = MIRROR_MIPTBP1;

        tfrag_textures = (LevelTextureRow *)LIST(tfrag_textures);
        tfrag_texture_ref_count = index->tfrag_texture_count;
        for (tfrag = 0; tfrag < tfrag_texture_ref_count; tfrag++)
            tfrag_packed_texture_refs[tfrag] = TEXTURE_ADDRESS(tfrag_textures[tfrag]);
        moby_textures = (LevelTextureRow *)LIST(moby_textures);
        moby_texture_count = index->moby_texture_count;
        for (moby = 0; moby < moby_texture_count; moby++)
            moby_texture_addrs[moby] = TEXTURE_ADDRESS(moby_textures[moby]);
        FastMemCopy(moby_texture_table, moby_textures, moby_texture_count * sizeof(LevelTextureRow));
        tie_textures = (LevelTextureRow *)LIST(tie_textures);
        tie_texture_ref_count = index->tie_texture_count;
        for (tie = 0; tie < tie_texture_ref_count; tie++)
            tie_packed_texture_refs[tie] = TEXTURE_ADDRESS(tie_textures[tie]);
        shrub_textures = (LevelTextureRow *)LIST(shrub_textures);
        shrub_texture_ref_count = index->shrub_texture_count;
        for (shrub = 0; shrub < shrub_texture_ref_count; shrub++)
            shrub_packed_texture_refs[shrub] = TEXTURE_ADDRESS(shrub_textures[shrub]);

        initialize_tfrag_render_data(base + index->tfrags, LIST(tfrag_textures));
        if (index->occlusion)
            occlusion_grid = (s32)(base + index->occlusion);
        else
            occlusion_grid = 0;
        if (index->sky)
            relocate_sky_definition(base + index->sky);
        else
            sky_data = 0;
        use_level_collision(base + index->collision);
        for (i = 0, row = LIST(moby_classes); i < index->moby_class_count; i++, row += sizeof(LevelClassRow))
            register_moby_class(CLASS(row)->data ? base + CLASS(row)->data : 0, LIST(moby_textures),
                                CLASS(row)->textures, CLASS(row)->class_id);
        print_moby_class_sizes((int *)LIST(moby_classes), index->moby_classes);
        for (sequence = 0, p = LIST(hero_sequences); sequence < moby_class_headers[0]->seq_count; sequence++, p += 4) {
            if (*(s32 *)p) {
                moby_class_headers[0]->seqs[sequence] = (struct AnimSeq *)(base + *(s32 *)p);
                relocate_moby_sequence(moby_class_headers[0], sequence);
            }
        }
        loaded_swap_moby_class_set = NO_CLASS_SET;
        q = LIST(swap_classes);
        swap_moby_class_block_field_8 = 0;
        swap_class_row_count = index->swap_class_count;
        for (swap = 0; swap < index->swap_class_count; swap++, q += sizeof(SwapClassRow)) {
            swap_class_ids[swap] = SWAP_CLASS(q)->class_id;
            swap_class_data[swap] = base + SWAP_CLASS(q)->data;
            SWAP_CLASS_PARAMS[swap] = SWAP_CLASS(q)->params;
            {
                s32 textures = g_class_slot[SWAP_CLASS(q)->class_id] * sizeof(LevelClassRow) + 16;
                qcopy(&swap_class_texture_maps[swap], LIST(moby_classes) + textures);
            }
        }
        for (i = 0, row = LIST(tie_classes); i < index->tie_class_count; i++, row += sizeof(LevelClassRow))
            register_object_render_class(base + CLASS(row)->data, LIST(tie_textures), CLASS(row)->textures,
                                         CLASS(row)->class_id);
        Profile_Mark(LIST(tie_classes), index->tie_class_count);
        for (i = 0, row = LIST(shrub_classes); i < index->shrub_class_count; i++, row += sizeof(LevelShrubClassRow))
            register_shrub_render_class(base + SHRUB_CLASS(row)->data, LIST(shrub_textures), SHRUB_CLASS(row)->textures,
                                        SHRUB_CLASS(row)->flat_picture, SHRUB_CLASS(row)->class_id);
        effect_texture_data_base = base + index->effect_texture_data;
        unpack_effect_texture_rows(LIST(effect_textures), index->effect_texture_count);
        if (index->textured_spheres) {
            use_textured_spheres(base + index->textured_spheres);
        } else {
            level_textured_sphere_count = 0;
            level_textured_spheres = 0;
            level_textured_sphere_textures = 0;
        }
        if (index->height_map) {
            use_height_map(base + index->height_map);
        } else {
            height_map_width = 0;
            height_map_rows = 0;
            height_map_max_height = 0;
            height_map_min_height = 0;
            height_map_data = 0;
        }
        if (index->occlusion_octants)
            level_occl_oct = base + index->occlusion_octants;
        else
            level_occl_oct = 0;
        {
            char *pixels = base + index->particle_texture_data;
            char *rows = LIST(particle_textures);
            ParseParticleTexs(LIST(particle_definitions), pixels, rows, index->particle_texture_count);
        }

        /* The sounds of the level, behind the unpacked data. Each has the place of its number in the list; now it
           gets the number itself, and the bank. Then the same for the sounds of the classes. */
        sounds = LIST(sounds);
        list = (SoundListRow *)sounds;
        free = (char *)((u32)(base + used + 0x3F) & ~0x3F);
        n = list->count;
        level_sound_slots = (VoiceDefinition *)free;
        level_sound_slot_count = n;
        copy_memory_by_alignment(free, sounds + list->offset, n * sizeof(VoiceDefinition));
        list++;
        free += n * sizeof(VoiceDefinition);
        numbers = sounds + list->offset;
        for (sound = 0; sound < level_sound_slot_count; sound++) {
            if (level_sound_slots[sound].number >= list->count) {
                PRINT(sound_slot_out_of_range_msg);
                level_sound_slots[sound].number = -1;
            } else {
                level_sound_slots[sound].number = *(u16 *)(numbers + level_sound_slots[sound].number * 4);
            }
            level_sound_slots[sound].bank = sound_bank_handle;
        }
        end = free + 63;
        list++;
        for (slot = 0; slot < moby_class_count; slot++, list++) {
            MobyClass *cls = moby_class_headers[slot];
            if (cls == 0) {
                for (j = 0; j < swap_class_row_count; j++)
                    if (swap_class_ids[j] == moby_class_ids[slot])
                        break;
                if (j < swap_class_row_count) {
                    FastMemSet(swap_class_sound_ids[j], -1, 2 * (SWAP_CLASS_SOUNDS + 1));
                    numbers = sounds + list->offset;
                    for (k = 0; k < list->count && k < SWAP_CLASS_SOUNDS; k++, numbers += 4)
                        swap_class_sound_ids[j][k] = *(u16 *)numbers;
                }
            } else {
                if (list->count != cls->sound_count)
                    PRINT(class_sound_count_mismatch_fmt, moby_class_ids[slot]);
                numbers = sounds + list->offset;
                for (k = 0; k < moby_class_headers[slot]->sound_count; k++, numbers += 4) {
                    moby_class_headers[slot]->sounds[k].number = *(u16 *)numbers;
                    moby_class_headers[slot]->sounds[k].bank = sound_bank_handle;
                }
            }
        }
        MEMORY.assets_end = (s32)load_hero_ship((char *)((u32)end & ~0x3F), index);
    }
    MEMORY.end = (s32)load_level_gameplay(full);
    if (full) {
        /* The size of a part is how far it is from its start to that of the next one. */
        char *top;
        PRINT(mem_report_header_msg);
        PRINT(mem_report_low_mem_fmt, KILOBYTES(LOW_MEMORY_SIZE));
        top = level_overlay_end;
        PRINT(mem_report_code_fmt, KILOBYTES(top - LOW_MEMORY_SIZE));
        PRINT(mem_report_dead_space_fmt, KILOBYTES((char *)MEMORY.start - top));
        PRINT(mem_report_vu_chain_fmt, KILOBYTES(MEMORY.hud - MEMORY.start));
        PRINT(mem_report_hud_fmt, KILOBYTES(MEMORY.class_buffers - MEMORY.hud));
        PRINT(mem_report_gadget_buffer_fmt, KILOBYTES((s32)MEMORY.assets - MEMORY.class_buffers));
        if (occlusion_grid != 0)
            PRINT(mem_report_tfrag_geom_fmt, KILOBYTES((char *)occlusion_grid - (char *)MEMORY.assets));
        else if (sky_data != 0)
            PRINT(mem_report_tfrag_geom_fmt, KILOBYTES((char *)sky_data - (char *)MEMORY.assets));
        else
            PRINT(mem_report_no_tfrag_geom_msg);
        if (occlusion_grid != 0) {
            if (sky_data != 0)
                PRINT(mem_report_occlusion_fmt, KILOBYTES(sky_data - (s32)occlusion_grid));
            else
                PRINT(mem_report_occlusion_fmt, KILOBYTES((char *)coll_hit_result.mesh - (s32)occlusion_grid));
        }
        if (index->sky)
            PRINT(mem_report_sky_fmt, KILOBYTES((char *)coll_hit_result.mesh - (char *)sky_data));
        PRINT(mem_report_collision_fmt, KILOBYTES(level_texture_data_base - (s32)coll_hit_result.mesh));
        PRINT(mem_report_texture_data_fmt, KILOBYTES((particle_texture_ranges[1] >> 4) - level_texture_data_base));
        PRINT(mem_report_particle_vram_fmt,
              KILOBYTES((s32)effect_texture_data_base - (particle_texture_ranges[1] >> 4)));
        PRINT(mem_report_effects_vram_fmt, KILOBYTES((char *)moby_class_headers[0] - effect_texture_data_base));
        PRINT(mem_report_moby_classes_fmt, KILOBYTES((char *)level_tie_classes[0] - (char *)moby_class_headers[0]));
        if (index->shrub_class_count)
            PRINT(mem_report_tie_classes_fmt, KILOBYTES((char *)shrub_class_table[0] - (char *)level_tie_classes[0]));
        else
            PRINT(mem_report_tie_classes_fmt, KILOBYTES((char *)level_tie_instances - (char *)level_tie_classes[0]));
        if (index->shrub_class_count)
            PRINT(mem_report_shrub_classes_fmt,
                  KILOBYTES((char *)moby_class_headers[0]->seqs[0] - (char *)shrub_class_table[0]));
        PRINT(mem_report_moby_seqs_fmt,
              KILOBYTES((char *)level_tie_instances - (char *)moby_class_headers[0]->seqs[0]));
        PRINT(mem_report_tie_instances_fmt, KILOBYTES((char *)level_shrub_instances - (char *)level_tie_instances));
        PRINT(mem_report_shrub_instances_fmt, KILOBYTES((char *)moby_array_start - (char *)level_shrub_instances));
        PRINT(mem_report_mobys_fmt, KILOBYTES(level_moby_memory_end - (char *)moby_array_start));
        PRINT(mem_report_moby_pvars_fmt, KILOBYTES(level_path_data - level_moby_memory_end));
        PRINT(mem_report_paths_fmt, KILOBYTES(particle_pool - level_path_data));
        PRINT(mem_report_particles_fmt, PARTICLE_POOL_SIZE / 1024.0);
        PRINT(mem_report_separator_msg);
        PRINT(mem_report_particle_pool_end_fmt, MEGABYTES((s32)particle_pool + PARTICLE_POOL_SIZE));
        PRINT(mem_report_separator_msg);
        {
            char *lo = (char *)MEMORY.start - 0x2D0000; /* the program below counts with this many bytes (assumed) */
            PRINT(mem_report_total_used_fmt, MEGABYTES((char *)MEMORY.end - lo));
        }
        PRINT(mem_report_separator_msg);
    }
    if (keep) {
        restore_or_clear_level_state();
    } else {
        clear_level_moby_states();
        for (mission = MISSIONS_IN_LEVEL - 1; mission >= 0; mission--)
            mission_death_counts[mission] = 0;
    }
    active_scene_trigger.wait_until = 0;
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
    *(s32 *)&active_scene_trigger.moby = 0;
    *(s32 *)&active_scene_trigger.dialog = 0;
#endif
    ((void (*)(void))link_and_update_all_mobys)();
    level_frame_count++;
    return 0;
}

/* ---- Scenes from the disc ---- */

/* Where the parts of the scenes of a level are on the disc: one row for each scene, with the sector in which each part
   starts and, behind the last one, where it ends. */
struct SceneSectors {
    s32 parts_60hz[71]; /* 0x000 */
    s32 parts_50hz[77]; /* 0x11C the last six belong to the next scene: its speech by language (SceneSounds) */
};
struct SceneSectorTable {
    u8 pad0[11004];
    struct SceneSectors scenes[1]; /* 0x2AFC, in the table of the level */
};
/* KEPT: as another type here. */
extern struct SceneSectorTable disc_table_r3 __asm__("D_00137C80");
extern CutsceneState cutscene_state;
extern void start_audio_stream_read(int, int, int);
extern void update_audio_stream_until_idle(s32);

/* Starts to read a part of the cutscene that plays, still packed. A part behind the last one has no sectors.
   Returns 1.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/world/loaders/00240348.c, FUN_L00_002451b8. */
s32 start_cutscene_chunk_read(s32 part) {
    u8 *buf = (u8 *)cutscene_state.memory2;
    s32 start;
    s32 size;

    if (pal_mode != 0) {
        size = disc_table_r3.scenes[cutscene_state.scene].parts_50hz[part + 1] -
               disc_table_r3.scenes[cutscene_state.scene].parts_50hz[part];
        start = disc_table_r3.scenes[cutscene_state.scene].parts_50hz[part];
    } else {
        size = disc_table_r3.scenes[cutscene_state.scene].parts_60hz[part + 1] -
               disc_table_r3.scenes[cutscene_state.scene].parts_60hz[part];
        start = disc_table_r3.scenes[cutscene_state.scene].parts_60hz[part];
    }
    if (size > 0) {
        start_audio_stream_read((int)buf, start, size);
        update_audio_stream_until_idle(0);
    }
    return 1;
}

/* A file with a whole scene: a list of its parts, until one has no size, in the first sector; then the parts. */
#define SCENE_FILE_HEAD 2048
#define SCENE_PARTS 70

/* Reads a scene of a vendor while the picture goes black, and notes where its parts are. */
void load_vendor_scene(int scene) {
    FilePart *part;
    int i;
    if (pal_mode == 0) {
        start_audio_stream_read(cutscene_state.memory2, disc_table_r.vendor_scenes[scene].sector,
                                disc_table_r.vendor_scenes[scene].size);
    } else {
        start_audio_stream_read(cutscene_state.memory2, disc_table_r.vendor_scenes_50hz[scene].sector,
                                disc_table_r.vendor_scenes_50hz[scene].size);
    }
    update_audio_stream_until_idle(0);
    FadeToBlack(4);
    update_audio_stream_until_idle(1);
    part = (FilePart *)cutscene_state.memory2;
    i = 0;
    if (part->size != 0) {
        do {
            int offset = part->offset + SCENE_FILE_HEAD;
            cutscene_state.packed_chunks[i] = cutscene_state.memory2 + offset;
            i++;
            part++;
        } while (i < SCENE_PARTS && part->size != 0);
    }
}

/* The scenes of the ship, in the table of the game. */
#define SHIP_SCENES 10
typedef struct ShipSceneTable {
    u8 pad[4840];
    DiscFile scenes_60hz[SHIP_SCENES]; /* 0x12E8 */
    DiscFile scenes_50hz[SHIP_SCENES];
} ShipSceneTable;
extern ShipSceneTable disc_table;

/* As load_vendor_scene, for a scene in which the hero gets into the ship or out of it. With `fade` the picture goes
   black meanwhile, in so many frames.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/world_animation_002454c8.c, FUN_L00_00245610. */
void load_ship_scene(s32 scene, s32 fade) {
    s32 n;
    FilePart *part;
    if (pal_mode == 0) {
        start_audio_stream_read((int)cutscene_state.memory2, disc_table.scenes_60hz[scene].sector,
                                disc_table.scenes_60hz[scene].size);
    } else {
        start_audio_stream_read((int)cutscene_state.memory2, disc_table.scenes_50hz[scene].sector,
                                disc_table.scenes_50hz[scene].size);
    }
    if (fade != 0) {
        update_audio_stream_until_idle(0);
        FadeToBlack(fade);
    }
    update_audio_stream_until_idle(1);
    part = (FilePart *)cutscene_state.memory2;
    n = 0;
    if (part->size != 0) {
        do {
            cutscene_state.packed_chunks[n] = (s32)((u8 *)cutscene_state.memory2 + (part->offset + SCENE_FILE_HEAD));
            n++;
            part++;
        } while (n < SCENE_PARTS && part->size != 0);
    }
}
