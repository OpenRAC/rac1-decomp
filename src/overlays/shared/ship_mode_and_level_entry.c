/* The hero's ship as a way out of a level and into it: taking a ship of the level into use, the scenes in which the
   hero gets in and out, the start of a flight to another level, and the flames of the engines. While g_game_mode is
   GAME_MODE_SPACE, update_resident_gameplay_state (src/game/system/space.c) runs what is started here. Starts at
   0x0028FB78 (was space_0028FB78.c). */
#include "common.h"
#include "structs/hero.h"
#include "structs/moby.h"
#include "structs/space_flight.h"
#include "structs/cutscene.h"
#include "structs/level_memory.h"
#include "structs/music.h"
#include "structs/world_quad.h"
#include "structs/gs_packet.h"
#include "callees.h"
#include "include_asm.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/ship_mode_and_level_entry.h"
#include "asm_functions/executable.h"
#include "data/executable.h"
#include "data/shared_levels.h"
#include "game/system/loaders.h"
#include "game/audio/music.h"
#include "enums/level.h"
#include "enums/game_mode.h"
#include "enums/item_id.h"
#include "enums/moby_class.h"
#include "game/moby/mobyutil.h"
#include "game/math/fastfunc.h"
#include "game/render/vuchain.h"
#include "overlays/shared/sound_playback.h"
#include "game/system/memcard.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "core/gs/put_draw_env.h"
#include "overlays/shared/level_gameplay_loading.h"
#include "asm_functions/shared_levels.h"
#include "enums/hero_state.h"

/* KEPT: names of their own for the same things, here and further down: how they are declared decides how the
   program makes their addresses. */
extern SpaceFlight level_render_state_a __asm__("D_0013E130") NOT_SDA;
extern int ship_level_entry_active SDATA(ship_level_entry_active);
extern int g_current_level_index_m __asm__("D_0015EE84") MACRO_ADDR;

/* The models of the ship are three classes in a row, from this one on. */
#define SHIP_CLASS(model) (MOBY_CLASS_HERO_SHIP_GREEN + (model))

/* The first variables of the ship's own data, from the level file. */
typedef struct ShipPath {
    s32 path;
    s32 camera_from;
    s32 camera_to;
} ShipPath;

/* Makes SHIP the ship with which the hero leaves this level, in the place of the one before. */
void set_hero_ship(Moby *ship) {
    SpaceFlight *flight;
    ShipPath *vars;
    ship_level_entry_active = 1;
    hide_hero_ship();
    if (g_current_level_index_m == LEVEL_GEMLIK) {
        /* Where the hero stands after a landing at the end of Gemlik; only with keeps_hero_place 0. */
        SpaceFlight *gemlik = &level_render_state_a;
        gemlik->hero_pos.f[0] = 464.66f;
        gemlik->hero_pos.f[1] = 580.68f;
        gemlik->hero_pos.f[2] = 316.72f;
        gemlik->hero_rot.f[2] = 2.77f;
    }
    flight = &level_render_state_a;
    flight->ship_model = *(unsigned short *)&ship->oclass - SHIP_CLASS(0);
    flight->ship = ship;
    ship->update = (void *)update_hero_ship;
    ship->flags &= ~(MOBY_HIDDEN | MOBY_NO_UPDATE);
    ship->collision = ship->pclass->collision;
    MobySetAnimation(ship, 1, 0);
    vars = (ShipPath *)ship->pvars;
    flight->path = vars->path;
    flight->camera_from = vars->camera_from;
    flight->camera_to = vars->camera_to;
}

extern SpaceFlight level_render_state;

/* Takes the ship away: it is hidden, stands still and is not solid. show_hero_ship gives it back. */
void hide_hero_ship(void) {
    Moby *ship = level_render_state.ship;
    if (ship != 0) {
        ship->flags |= MOBY_HIDDEN | MOBY_NO_UPDATE;
        level_render_state.ship->collision = 0;
    }
}

extern CutsceneState cutscene_state_s __asm__("D_L00_0016C960");
extern int skip_frame_m __asm__("D_L00_0015F6BC") MACRO_ADDR;
extern LevelMemory lvl_resource_buffers_s __asm__("D_L00_00173F00");
extern int lvl_vu_chain_buffer_size MACRO_ADDR;
extern int level_game_mode MACRO_ADDR;
extern float gFadeLvl MACRO_ADDR;
extern int level_white_fade_level MACRO_ADDR;
extern unsigned char hero_hidden[] NOT_SDA;
extern Moby *level_mobys_end MACRO_ADDR;
extern unsigned char gHaveHeliPack[] NOT_SDA; /* item_available from ITEM_HELI_PACK on */
extern struct MusicStreamState cd_read_state;

/* The end of each of the two packets of a frame, which are too large for a scene, holds the parts of the scene. */
#define SCENE_MEMORY 0x60000

/* The scenes with the ship, by their place on the disc (load_ship_scene). A 0 to 2 is added for the
   ship. Two levels have scenes of their own with one of the ships: Orxon while the hero has no O2 Mask, so that
   Clank goes alone, and Oltanis. */
#define SCENE_BOARDS 1
#define SCENE_BOARDS_ORXON 0
#define SCENE_BOARDS_OLTANIS 8
#define SCENE_LANDS 5
#define SCENE_LANDS_ORXON 4
#define SCENE_LANDS_OLTANIS 9

/* The sound of each scene, a stream. The UNUSED ones are for a landing with keeps_hero_place 0; but that is 1 from the
   start of the first level on, and nothing sets it back (assumed). */
#define SPACE_FIRST_TRACK 40000
#define SOUND_LANDS 0
#define SOUND_LANDS_UNUSED 3
#define SOUND_BOARDS 6
#define SOUND_LANDS_ORXON 9
#define SOUND_LANDS_UNUSED_ORXON 10
#define SOUND_BOARDS_ORXON 11
#define SOUND_LANDS_OLTANIS 12
#define SOUND_LANDS_UNUSED_OLTANIS 13
#define SOUND_BOARDS_OLTANIS 14

#define HAS_O2_MASK gHaveHeliPack[ITEM_O2_MASK - ITEM_HELI_PACK]

/* Starts a scene with the ship: STAGE is SPACE_FLIGHT_BOARDS or SPACE_FLIGHT_LANDS. Loads the scene and its sound, puts
   the hero, the ship of the level, mines and decoys away, and waits until the sound can start.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/gameplay_space_0028e8a0.c, FUN_L00_0028e9c8. */
void start_ship_scene(int stage) {
    Moby *moby;
    struct MusicStreamState *music;
    int sound, model, scene, landing_scene, chain_size;
    level_render_state_a.timer = -1;
    skip_frame_m = 1;
    level_render_state_a.stage = stage;
    level_render_state_a.mask = 0;
    FastMemSet(&cutscene_state_s, 0, 448);
    FastMemSet(hero_scale_manipulator, 0, 64);
    FastMemSet(cheat_scale_manipulator, 0, 64);
    select_level_vu_chain();
    chain_size = lvl_vu_chain_buffer_size - SCENE_MEMORY;
    cutscene_state_s.memory = lvl_resource_buffers_s.draw_lists[0] + chain_size;
    cutscene_state_s.memory2 = lvl_resource_buffers_s.draw_lists[1] + chain_size;
    gFadeLvl = 1.0f;
    level_game_mode = GAME_MODE_SPACE;
    lvl_vu_chain_buffer_size = chain_size;
    level_white_fade_level = 0;
    HeroEnterMoveState(HERO_STATE_CUTSCENE, 2);
    hero_hidden[0] = 1;
    hide_hero_and_items();
    level_render_state_a.ship->flags |= MOBY_HIDDEN;
    for (moby = level_mobys_end; moby->state != MOBY_LIST_END; moby++) {
        if (!(moby->state & MOBY_GONE) && (moby->oclass == MOBY_CLASS_MINE_74 || moby->oclass == MOBY_CLASS_DECOY))
            moby->flags |= MOBY_HIDDEN_BY_SCENE;
    }
    if (stage == SPACE_FLIGHT_BOARDS) {
        model = level_render_state_a.ship_model;
        scene = model + SCENE_BOARDS;
        sound = model + SOUND_BOARDS;
        if (g_current_level_index_m == LEVEL_ORXON && model == SHIP_MODEL_RED && HAS_O2_MASK == 0) {
            scene = SCENE_BOARDS_ORXON;
            sound = SOUND_BOARDS_ORXON;
        } else if (g_current_level_index_m == LEVEL_OLTANIS && level_render_state_a.ship_model == SHIP_MODEL_PURPLE) {
            scene = SCENE_BOARDS_OLTANIS;
            sound = SOUND_BOARDS_OLTANIS;
        }
        load_ship_scene(scene, scale_ticks(6));
    } else {
        int keeps_place, fade;
        model = level_render_state_a.ship_model;
        keeps_place = level_render_state_a.keeps_hero_place;
        sound = model + SOUND_LANDS_UNUSED;
        if (keeps_place)
            sound = model + SOUND_LANDS;
        landing_scene = model + SCENE_LANDS;
        if (g_current_level_index_m == LEVEL_ORXON && model == SHIP_MODEL_RED && HAS_O2_MASK == 0) {
            sound = SOUND_LANDS_UNUSED_ORXON;
            if (keeps_place)
                sound = SOUND_LANDS_ORXON;
            landing_scene = SCENE_LANDS_ORXON;
        } else if (g_current_level_index_m == LEVEL_OLTANIS && level_render_state_a.ship_model == SHIP_MODEL_PURPLE) {
            sound = SOUND_LANDS_UNUSED_OLTANIS;
            if (level_render_state_a.keeps_hero_place)
                sound = SOUND_LANDS_OLTANIS;
            landing_scene = SCENE_LANDS_OLTANIS;
        }
        fade = 0;
        if (!level_render_state_a.keeps_hero_place)
            fade = scale_ticks(6);
        load_ship_scene(landing_scene, fade);
    }
    music = &cd_read_state;
    music->queued_secondary_track = sound + SPACE_FIRST_TRACK;
    parse_space_scene_chunk(0);
    while (STREAM_READY != music->secondary.state) {
        sound_update();
        sce_gs_sync_v(0);
    }
    continue_audio_stream_if_ready();
}

extern Hero g_hero NOT_SDA;
extern int skip_frame SDATA(skip_frame);
extern unsigned char screen_globals_base[] NOT_SDA;

extern void start_ship_scene(int);

/* The hero gets into the ship: stops the music, the speech and the help text, and starts the scene. A hero without
   health gets one back. */
void prepare_level_transition_with_help_cleanup(void) {
    struct Hero *hero = &g_hero;

    if (hero->health.hp <= 0)
        hero->health.hp = 1;
    skip_frame = 1;
    music_Pause(0);
    {
        struct MusicStreamState *music = &cd_read_state;
        unsigned short state = *(unsigned short *)&music->secondary.state;
        if ((unsigned short)(state - STREAM_STOPPING) >= 2) /* nor STREAM_ENDED */
            music->secondary.state = STREAM_STOP;
    }
    sound_update();
    clear_active_help_record();
    start_ship_scene(SPACE_FLIGHT_BOARDS);
    *(short *)(screen_globals_base + 2) = 0;
}

extern int level_draw_frame_load[] MACRO_ADDR; /* [1] is skip_frame */
extern int lvl_vu_chain_buffer_size_base[] MACRO_ADDR; /* [1] is lvl_vu_chain_buffer_size */
extern char lvl_resource_buffers[];
extern char cutscene_state[];
extern int pal_mode MACRO_ADDR;
extern int memcard_last_save_slot MACRO_ADDR;
/* For each ship: the frame of the scene where the way back starts. BUG: scale_ticks makes it 1.2 times as many at
   50 Hz, where the scene has fewer (assumed). */
extern short ship_exit_scene_frames;

/* The player chose level LEVEL on the map in the ship. The same level: the ship lands again, from the place in the
   scene where the hero is about to get out. Another one: saves the game and lets the ship fly away.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay_space_0028e8a0.c, FUN_L00_0028ed58. */
void prepare_target_level_transition(int level) {
    SpaceFlight *flight = &level_render_state;
    CutsceneState *scene;
    int chain_size;
    LevelMemory *memory;
    level_draw_frame_load[1] = 1;
    level_game_mode = GAME_MODE_SPACE;
    gFadeLvl = 1.0f;
    level_white_fade_level = 0;
    flight->stage = SPACE_FLIGHT_BOARDS;
    flight->timer = -1;
    select_level_vu_chain();
    chain_size = lvl_vu_chain_buffer_size_base[1] - SCENE_MEMORY;
    memory = (LevelMemory *)lvl_resource_buffers;
    scene = (CutsceneState *)cutscene_state;
    scene->memory = memory->draw_lists[0] + chain_size;
    scene->memory2 = memory->draw_lists[1] + chain_size;
    *(int *)&lvl_vu_chain_buffer_size = chain_size;
    if (g_current_level_index_m == level) {
        int chunk_frames = SCENE_CHUNK_FRAMES;
        int frame;
        int chunk;
        start_ship_scene(SPACE_FLIGHT_LANDS);
        if (pal_mode)
            chunk_frames = 80;
        frame = scale_ticks(((int *)&ship_exit_scene_frames)[flight->ship_model]);
        scene->frame = frame;
        chunk = frame / chunk_frames;
        scene->chunk = chunk;
        parse_space_scene_chunk(chunk);
        scene->camera_frame = scene->frame % chunk_frames;
    } else {
        memcard_Save(0, level);
        memcard_last_save_slot = level; /* the name is wrong: it holds a level */
        flight->stage = SPACE_FLIGHT_LEAVES;
        flight->timer = -1;
    }
}

extern SpaceFlight level_render_state_r __asm__("D_0013E130");
extern int g_current_level_index MACRO_ADDR;
extern u8 level_available_base NOT_SDA; /* level_available[LEVEL_KERWAN] */
extern u8 level_14_entry_transition_gate[]; /* gSpecialItems[SPECIAL_ITEM_OLTANIS_SAW_ARRIVAL] */

void start_ship_scene(s32);

/* A level begins: the ship lands with the hero, or the game just starts where the hero cannot come with the ship:
   on the first Veldin, on Novalis after the crash, that is until Kerwan is known, and on Oltanis before the scene
   of the arrival was shown.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_space_0028e8a0.c, FUN_L00_0028eed0. */
void prepare_level_entry_transition(void) {
    int level, chain_size;
    level_render_state_r.keeps_hero_place = 1;
    if (level_render_state_r.from_title != 0)
        level_render_state_r.from_title = 0;
    level = g_current_level_index;
    if (level == LEVEL_NOVALIS && level_available_base == 0) {
        level_game_mode = GAME_MODE_PLAY;
        return;
    }
    if (level != LEVEL_VELDIN1) {
        if (level == LEVEL_OLTANIS) {
            if (level_14_entry_transition_gate[0] == 0)
                goto no_landing;
        }
        if (level < LEVEL_COUNT + 1) /* always */
            goto landing;
    }
no_landing:
    level_game_mode = GAME_MODE_PLAY;
    return;
landing:
    level_render_state_r.timer = -1;
    level_game_mode = GAME_MODE_SPACE;
    gFadeLvl = 1.0f;
    level_render_state_r.stage = SPACE_FLIGHT_BOARDS;
    select_level_vu_chain();
    chain_size = lvl_vu_chain_buffer_size - SCENE_MEMORY;
    cutscene_state_s.memory = lvl_resource_buffers_s.draw_lists[0] + chain_size;
    cutscene_state_s.memory2 = lvl_resource_buffers_s.draw_lists[1] + chain_size;
    lvl_vu_chain_buffer_size = chain_size;
    start_ship_scene(SPACE_FLIGHT_LANDS);
}

extern QuadCorner variant_effect_quad_offsets[]; /* for each ship: where its flames are; w is their size */
extern QuadCorner variant_effect_quad_offsets_1[];
extern QuadCorner variant_effect_quad_offsets_2[];
extern float variant_effect_quad_uvs[];
extern QuadCorner variant_effect_quad_corners[];
extern int ship_flame_counts SDATA(ship_flame_counts); /* how many flames each ship has */
void FastVecScale_v(float, void *, void *) __asm__("func_001F9C30");

#define TEXTURE_FLAME 5 /* GetEffectTex */
#define FLAME_COLOR 0x2058B0 /* blue, green, red */
#define FLAME_COLOR_PURPLE 0x308000 /* of the purple ship */
#define FULL_BRIGHTNESS 40.0f

/* Draws the flames of a ship, some quads for each engine; a copy of DrawResidentEffectQuads in the level programs.
   Moby.command is how bright they are, and Moby.save_id how much that changes from frame to frame. The levels hand
   it to AddDrawCallback (assumed: no C code here names it).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_space_0028e8a0.c, FUN_L00_0028efc8. */
void draw_ship_flames(Moby *moby) {
    CornerQuad quad;
    QuadCorner pos;
    QuadCorner *flames;
    int flame, point, corner;
    flames = variant_effect_quad_offsets;
    if (level_render_state_r.ship_model == SHIP_MODEL_RED)
        flames = variant_effect_quad_offsets_1;
    else if (level_render_state_r.ship_model == SHIP_MODEL_PURPLE)
        flames = variant_effect_quad_offsets_2;
    quad.tex0 = GetEffectTex(TEXTURE_FLAME);
    quad.tex1 = GS_TEX1_SMOOTH;
    quad.alpha = GS_BLEND_FIXED(128) | GS_BLEND_ADD;
    quad.clamp = 0;
    for (point = 0; point < 4; point++) {
        quad.uv[point][0] = ((float (*)[2])variant_effect_quad_uvs)[point][0];
        quad.uv[point][1] = ((float (*)[2])variant_effect_quad_uvs)[point][1];
    }
    FastVecScale_v(1.0f / 1024.0f, &pos, moby);
    for (flame = 0; flame < ((&ship_flame_counts))[level_render_state_r.ship_model]; flame++) {
        int brightness = moby->command;
        u32 color;
        float size;
        if (*(short *)&moby->save_id)
            brightness += random_integer_below(*(short *)&moby->save_id);
        size = IntToFloat(brightness) * (flames[flame].f[3] / FULL_BRIGHTNESS);
        color = (brightness << 24) | FLAME_COLOR;
        if (moby->oclass == MOBY_CLASS_HERO_SHIP_PURPLE)
            color = (brightness << 24) | FLAME_COLOR_PURPLE;
        for (corner = 0; corner < 4; corner++) {
            quad.color[corner] = color;
            FastVecScale_v(size, &quad.corner[corner], &variant_effect_quad_corners[corner]);
            FastVecAdd(&quad.corner[corner], &quad.corner[corner], &flames[flame]);
            transform_vector_by_basis(&quad.corner[corner], &quad.corner[corner], &level_render_state_r.ship->rot_row0);
            FastVecAdd(&quad.corner[corner], &quad.corner[corner], &pos);
        }
        draw_world_quad(&quad, 0, 0);
    }
}
