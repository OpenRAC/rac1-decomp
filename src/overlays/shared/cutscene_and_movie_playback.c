/* Shared code following tieproc: one frame of the game in a level, the cutscenes, the movies and the slideshow with the
   credits. Starts at 0x00299108 (was tieproc_00299108.c). */
#include "common.h"
#include "structs/camera.h"
#include "structs/cutscene.h"
#include "structs/debug_menu.h"
#include "structs/freeze_screen.h"
#include "structs/memcard.h"
#include "structs/menu.h"
#include "structs/music.h"
#include "structs/slideshow.h"
#include "structs/usage_stats.h"
#include "structs/view.h"
#include "structs/voice.h"
#include "enums/game_mode.h"
#include "enums/level.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/disc.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "structs/vector.h"
#include "core/gs/load_image.h"
#include "core/gs/store_image.h"
#include "core/startup/permcb.h"
#include "game/gameplay/freeze.h"
#include "game/system/memcard.h"
#include "game/audio/music.h"
#include "game/audio/sound.h"
#include "game/audio/stream.h"
#include "overlays/shared/camera_switch_and_update.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "data/shared_levels.h"
#include "game/render/draw.h"
#include "game/math/fastfunc.h"
#include "game/ui/pause.h"
#include "enums/moby_class.h"
#include "structs/pad.h"
#include "enums/hero_state.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "overlays/shared/moby_path_and_manipulators.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/render/vuchain.h"
#include "game/ui/hud.h"
#include "game/system/stub.h"
#include "core/sound/989snd.h"
#include "overlays/shared/bolts_and_wrench.h"
#include "game/system/loaders.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "game/ui/help.h"
#include "core/gs/put_draw_env.h"
#include "overlays/shared/music_track_requests.h"
#include "core/cdvd/callbacks.h"
#include "core/gs/vif1_gif_reset.h"
#include "core/gs/def_load_image.h"
#include "overlays/shared/debug_menu_and_text.h"
#include "core/gs/dma_and_sync_v.h"
#include "game/movie/movie.h"
#include "overlays/shared/ship_mode_and_level_entry.h"
#include "overlays/shared/level_gameplay_loading.h"
#include "overlays/shared/glint_effects.h"
#include "game/render/lights.h"
#include "overlays/shared/mission_conditions.h"
#include "overlays/l00_veldin1/sky_shells.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "enums/cheat.h"
#include "enums/card_menu.h"
extern char gSpecialItems[];
extern char cd_read_active[];
extern struct MusicStreamState cd_read_state;
extern PadState g_controller_state;
extern Hero g_hero;
extern char memory_card_state[]; /* MemoryCardState */
extern u32 pad0_pressed;
extern char usage_stats[]; /* MoveUsage, by MoveUsageId */
extern char voice_pool[]; /* SoundVoices */

extern int level_reset_counter_524 MACRO_ADDR;
extern int radial_select_auto_close_flag[];
extern int level_reset_counter_52c MACRO_ADDR;
extern int level_reset_counter_530 MACRO_ADDR;
extern int level_reset_counter_528 MACRO_ADDR;
extern int ground_shadow_count MACRO_ADDR;
extern int level_reset_counter_3f0 MACRO_ADDR;
extern int level_reset_counter_3f4 MACRO_ADDR;

/* Clears what the mobys count up in each frame, before they run. */
void reset_frame_counters(void) {
    level_reset_counter_524 = 0;
    radial_select_auto_close_flag[0] = 0;
    level_reset_counter_52c = 0;
    level_reset_counter_530 = 0;
    level_reset_counter_528 = 0;
    ground_shadow_count = 0;
    level_reset_counter_3f0 = 0;
    level_reset_counter_3f4 = 0;
}
extern int controller_idle_frames_gp SDATA(controller_idle_frames_gp);
extern int level_frame_counter MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int current_moby_mission_complete MACRO_ADDR;
extern int active_play_frame_count MACRO_ADDR;

/* Counts the frames: all of them, those without any input, and those that count as played: not after 15 seconds
   without input (assumed; scale_ticks turns ticks into frames).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/unclassified_00295100.c, FUN_L00_00297e70. */
void update_game_frame_and_idle_counters(void) {
    if (g_controller_state.held != 0 || g_controller_state.analog[2] != 0.0f || g_controller_state.analog[3] != 0.0f ||
        g_controller_state.analog[0] != 0.0f || g_controller_state.analog[1] != 0.0f) {
        controller_idle_frames_gp = 0;
    } else {
        controller_idle_frames_gp++;
    }
    level_frame_counter++;
    gameplay_event_frame_count++;
    if (current_moby_mission_complete) {
        if (controller_idle_frames_gp < (int)((float)scale_ticks(15) * 60.0f)) {
            active_play_frame_count++;
        }
    }
}

extern DebugMenu gDebugFreeCamLvl;
extern char pad_globals_base[];

extern int cinematic_mode MACRO_ADDR;
extern int mode_freeze_flags MACRO_ADDR;
extern int cinematic_mode_frames MACRO_ADDR;
extern int level_menu_system_field_f0; /* level_menu_system.return_page */
extern int g_current_level_index MACRO_ADDR;
extern Camera *g_current_follow_cam;
extern int challenge_mode_count MACRO_ADDR;
extern int gBolts MACRO_ADDR;
extern int map_menu_state_field_24; /* map_menu_state.available */
extern int ship_level_exit_requested MACRO_ADDR;
extern char level_profile_mark_after_mobys[];
extern char level_profile_mark_after_hero[];
extern char level_profile_mark_after_parts[];
extern char level_profile_mark_after_camera[];
extern char level_profile_mark_after_sound[];

extern void Profile_Mark_a(void *, int) __asm__("func_001E9768");
extern void Profile_Mark_b(void) __asm__("func_001E9768");

/* Does this part of the game run in this frame? The debug menu can stop it, or let it go on step by step. */
#define RUNS(part) RUNS_IN(gDebugFreeCamLvl, part, g_controller_state.pressed)

/* Frames of the game mode in which no button opens a message or the menu. */
#define MODE_START_FRAMES 8

/* GAME_MODE_PLAY: one frame of the game. First come the things that stop it: a message of the memory card, the pause
   menu, the question that a flight or a race asks instead of the menu, the map, or a flight to another planet. Then
   all parts of the game run.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/unclassified_00295100.c, FUN_L00_00297f78. */
void handle_pause_input(void) {
    int mode, level, no_pad, on_rail_ship;
    unsigned char *special_items;

    if (gDebugFreeCamLvl.step_delay) {
        if (--gDebugFreeCamLvl.step_delay == 0)
            gDebugFreeCamLvl.run_flags = DEBUG_RUN_STEPS;
    }
    if ((gDebugFreeCamLvl.run_flags & DEBUG_RUN_STEPS) && (g_controller_state.pressed & PAD_L3)) {
        g_controller_state.pressed = ~gDebugFreeCamLvl.step_held & g_controller_state.held;
        g_controller_state.released = ~g_controller_state.held & gDebugFreeCamLvl.step_held;
        gDebugFreeCamLvl.step_held = g_controller_state.held & ~PAD_L3;
    }

    mode = cinematic_mode;
    if (mode == GAME_MODE_PLAY && (mode_freeze_flags & (CARD_FLAG_REMOVED | CARD_FLAG_AUTO_SAVE_FAILED)) &&
        cinematic_mode_frames >= MODE_START_FRAMES && g_hero.state.current != HERO_STATE_VISIBOMB) {
        mode_freeze_init(FREEZE_CARD, 0, 0);
        return;
    }

    no_pad = g_controller_state.device_state == 0;
    if (level_menu_system_field_f0 && mode == GAME_MODE_PLAY) {
        PauseAllSounds(MENU_OPEN);
        return;
    }
    level = g_current_level_index;
    if (level == LEVEL_QUARTU && cinematic_mode_frames >= MODE_START_FRAMES &&
        g_hero.vehicle_mode == HERO_AS_GIANT_CLANK && ((g_controller_state.pressed & PAD_START) || no_pad) &&
        g_hero.state.current != HERO_STATE_STAND_STILL) {
        if (g_current_follow_cam->id == 19)
            return;
        mode_freeze_init(FREEZE_LEAVE_GIANT_CLANK, 0, 0);
        return;
    }

    /* In a ship that flies by itself (assumed) there is no menu, only the question to stop. */
    on_rail_ship = 0;
    if (g_hero.state.control_mode == HERO_MODE_NO_CONTROL && g_hero.state.current == HERO_STATE_RIDE &&
        g_hero.ship_moby) {
        int oclass = ((Moby *)g_hero.ship_moby)->oclass;
        if (oclass == MOBY_CLASS_FIGHTER_JET_69 || oclass == MOBY_CLASS_FIGHTER_JET_1379 ||
            oclass == MOBY_CLASS_JET_FIGHTER)
            on_rail_ship = 1;
    }
    if (on_rail_ship && cinematic_mode_frames >= MODE_START_FRAMES &&
        ((g_controller_state.pressed & PAD_START) || no_pad) && g_hero.state.current != HERO_STATE_STAND_STILL &&
        g_current_follow_cam->id != 19) {
        mode_freeze_init(FREEZE_LEAVE_FLIGHT, 0, 0);
        return;
    }
    if (mode == GAME_MODE_PLAY && (level == LEVEL_BATALIA || level == LEVEL_HOVEN) &&
        ((g_controller_state.pressed & PAD_START) || no_pad) && g_hero.state.current == HERO_STATE_RIDE) {
        mode_freeze_init(FREEZE_LEAVE_FLIGHT, 0, 0);
        return;
    }
    if (((g_controller_state.pressed & PAD_START) || no_pad) && cinematic_mode_frames >= MODE_START_FRAMES &&
        g_hero.state.current != HERO_STATE_STAND_STILL && g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
        mode_freeze_init(FREEZE_RACE, 0, 0);
        return;
    }
    if (((g_controller_state.pressed & PAD_START) || no_pad) && cinematic_mode_frames >= MODE_START_FRAMES &&
        g_hero.state.current != HERO_STATE_STAND_STILL && g_hero.items[0].switch_lock != 2 &&
        g_hero.state.current != HERO_STATE_RIDE && g_hero.state.current != HERO_STATE_VISIBOMB &&
        !g_hero.fall_fade_pending && g_hero.health.hp && ((MemoryCardState *)memory_card_state)->state < 3 &&
        ((MemoryCardState *)memory_card_state)->err < 0 && mode == GAME_MODE_PLAY) {
        PauseAllSounds(MENU_OPEN);
        return;
    }
    if (!(gDebugFreeCamLvl.run_flags & DEBUG_RUN_STEPS) && cinematic_mode_frames >= MODE_START_FRAMES &&
        (g_controller_state.pressed & (PAD_SELECT | PAD_R3)) && g_hero.state.control_mode != HERO_MODE_HOVERBOARD &&
        g_hero.state.current != HERO_STATE_STAND_STILL && g_hero.state.current != HERO_STATE_RIDE &&
        g_hero.state.current != HERO_STATE_VISIBOMB && !g_hero.fall_fade_pending && g_hero.health.hp &&
        ((MemoryCardState *)memory_card_state)->state < 3 && ((MemoryCardState *)memory_card_state)->err < 0 &&
        mode == GAME_MODE_PLAY && !on_rail_ship && !gDebugFreeCamLvl.step_delay) {
        PauseAllSounds(MENU_OPEN_MAP);
        return;
    }
    /* Tells once what the icon of the automatic save is. */
    if (((MemoryCardState *)memory_card_state)->field_fc && !(special_items = (unsigned char *)gSpecialItems)[16] &&
        cinematic_mode_frames >= MODE_START_FRAMES && !challenge_mode_count && !g_hero.fall_fade_pending &&
        g_hero.health.hp && scale_ticks(30) < level_frame_counter && g_current_level_index) {
        mode_freeze_init(FREEZE_SAVE_ICON, 0, 0);
        special_items[16] = 1;
        return;
    }
    if (g_hero.state.current != HERO_STATE_VISIBOMB && g_hero.state.current != HERO_STATE_RIDE)
        update_timed_hud_visibility();
    /* L3 shows the health and the bolts. */
    if ((g_controller_state.pressed & PAD_L3) && g_hero.state.current != HERO_STATE_VISIBOMB &&
        g_hero.state.current != HERO_STATE_RIDE) {
        int element;
        element = show_health_hud();
        hud_keep_visible(element, scale_ticks(180));
        element = show_hud_element(HUD_SLOT_BOLTS, HUD_ICON_BOLTS, (int)initialize_bolt_counter_hud,
                                   (int)update_bolt_counter_hud_animation_and_visibility,
                                   (int)draw_bolt_counter_hud_panel, (int)&gBolts, 9999999);
        hud_keep_visible(element, scale_ticks(180));
    }
    if (map_menu_state_field_24) {
        MoveUsage *usage = (MoveUsage *)usage_stats;
        COUNT_USE(usage[9]);
    }
    if (ship_level_exit_requested) {
        ship_level_exit_requested = 0;
        if (g_hero.health.hp) {
            prepare_level_transition_with_help_cleanup();
            return;
        }
    }
    if (RUNS(DEBUG_RUN_MOBYS))
        reset_frame_counters();
    if (RUNS(DEBUG_RUN_MOBYS)) {
        count_expired_mobys();
        update_visible_resident_objects();
        enqueue_voice_request();
        update_ambience_target_cycle();
    }
    Profile_Mark_a(level_profile_mark_after_mobys, 3);
    if (RUNS(DEBUG_RUN_HERO))
        coordinate_hero_frame_update();
    Profile_Mark_a(level_profile_mark_after_hero, 7);
    if (RUNS(DEBUG_RUN_PARTS)) {
        UpdateParts();
        update_glints();
    }
    Profile_Mark_a(level_profile_mark_after_parts, 5);
    if (RUNS(DEBUG_RUN_CAMERA)) {
        Camera_UpdateFrame();
    } else if (gDebugFreeCamLvl.control) {
        update_debug_camera();
        if (gDebugFreeCamLvl.control == DEBUG_CONTROL_CAMERA_WITH_HERO)
            update_hero_from_debug_camera();
    }
    Profile_Mark_a(level_profile_mark_after_camera, 8);
    sound_update();
    Profile_Mark_a(level_profile_mark_after_sound, 6);
    UpdateAllPointLights();
    update_resident_packed_direction();
    update_hud_elements(1);
    Help_Update();
    if (RUNS(DEBUG_RUN_MOBYS))
        update_game_frame_and_idle_counters();
    if (gDebugFreeCamLvl.profiler_mode == 2)
        Profile_Mark_b();
    if (gDebugFreeCamLvl.profiler_mode == 3)
        Profile_Mark_b();
    if (gDebugFreeCamLvl.profiler_mode == 4)
        Profile_Mark_b();
    if (gDebugFreeCamLvl.profiler_mode == 5)
        Profile_Mark_b();
    if (gDebugFreeCamLvl.profiler_mode == 6)
        Profile_Mark_b();
}
extern int skip_frame MACRO_ADDR;
extern float gFadeLvl MACRO_ADDR;
extern Moby *level_mobys_end MACRO_ADDR; /* the mobys that come with the level start here */
extern int level_white_fade_level MACRO_ADDR;
extern int lvl_vu_chain_buffer_size MACRO_ADDR;
extern float big_head_cutscene_fov_scale MACRO_ADDR;
extern CutsceneState cutscene_state;
extern char extra_scale_manipulator[];

extern int lvl_resource_buffers[];
extern CameraSystem gCameraLvl;
extern Moby *active_scene_trigger_target; /* active_scene_trigger.moby */
extern Moby *level_menu_system_target; /* level_menu_system.scene_moby */

extern int update_audio_stream_until_idle(int);

/* Memory at the end of each buffer of the VU1 chain that a scene takes for its parts. */
#define SCENE_PART_MEMORY 0x3C000

/* Starts scene `scene` of this level: makes room for it in the buffers of the VU1 chain, hides the hero, the one who
   started it, the mines and the decoys, reads the first two parts, and waits until the speech is ready. A dead hero
   respawns instead. */
void start_scene(int scene) {
    struct Hero *hero;
    Moby *moby;
    struct MusicStreamState *music;
    struct MusicStreamState *stream;
    CutsceneState *cs;
    int i;
    int offset;
    float one;

    if (scene < 0)
        return;
    if (cinematic_mode == GAME_MODE_CUTSCENE)
        return;
    hero = &g_hero;
    if (hero->health.hp == 0) {
        hero_respawn();
        return;
    }
    music_Pause(0);
    update_audio_stream_until_idle(0);
    skip_frame = 1;
    FastMemSet(&cutscene_state, 0, 448);
    FastMemSet(extra_scale_manipulator, 0, 64);
    FastMemSet(hero_scale_manipulator, 0, 64);
    FastMemSet(cheat_scale_manipulator, 0, 64);
    FastMemSet(cheat_scale_manipulator_class_555, 0, 64);
    FastMemSet(cheat_scale_manipulator_giant_clank, 0, 64);
    cutscene_state.scene = scene;
    offset = lvl_vu_chain_buffer_size - SCENE_PART_MEMORY;
    one = 1.0f;
    big_head_cutscene_fov_scale = one;
    *(int *)((char *)&big_head_cutscene_fov_scale + 4) = 0; /* big_head_cutscene_camera_pullback */
    cutscene_state.frame = 0;
    cutscene_state.chunk = 0;
    lvl_vu_chain_buffer_size = offset;
    cutscene_state.memory = lvl_resource_buffers[1] + offset;
    cutscene_state.memory2 = lvl_resource_buffers[2] + offset;
    clear_active_help_record();
    gFadeLvl = one;
    cinematic_mode = GAME_MODE_CUTSCENE;
    {
        CameraSystem *camera = &gCameraLvl;
        cutscene_state.was_underwater = *(u8 *)&camera->underwater;
        camera->underwater = 0;
    }
    level_white_fade_level = 0;
    HeroEnterMoveState(HERO_STATE_CUTSCENE, 2);
    hero->hide_hero = 1;
    set_hero_item_moby_flag_bit0();
    if (active_scene_trigger_target != 0)
        active_scene_trigger_target->flags |= MOBY_HIDDEN;
    if (level_menu_system_target != 0)
        level_menu_system_target->flags |= MOBY_HIDDEN;
    start_cutscene_chunk_read(0);
    FadeToBlack(scale_ticks(6));
    update_audio_stream_until_idle(1);
    update_world_object_animation();
    for (moby = level_mobys_end; moby->state != MOBY_LIST_END; moby++) {
        if (moby->state & MOBY_GONE)
            continue;
        if (moby->oclass == MOBY_CLASS_MINE_74 || moby->oclass == MOBY_CLASS_DECOY) {
            moby->flags |= MOBY_HIDDEN_BY_SCENE;
        }
    }
    music = &cd_read_state;
    music->queued_secondary_track = cutscene_state.scene;
    while (stream = &cd_read_state, stream->secondary.state != STREAM_READY) {
        sound_update();
        sce_gs_sync_v(0);
    }
    cs = &cutscene_state;
    cs->sound_start = -3;
    ((int (*)(void))continue_audio_stream_if_ready)();
    ((int (*)(int))start_cutscene_chunk_read)(1);
    for (i = 0; cs->sound_start < i; i--) {
        sce_gs_sync_v(0);
    }
}

extern void reset_frame_counters(void);

/* Who started the scene: a moby that the hero talked to, and what comes after the scene. */
typedef struct SceneTrigger {
    u8 pad0[8];
    Moby *moby; /* 0x8 */
    void *entry; /* 0xC: for process_menu_entry */
} SceneTrigger;

extern CutsceneState cutscene_state_c __asm__("D_L00_0016C960");
extern float render_view_tan_half_fov;
extern int hero_control_mode_11_flag NOT_SDA; /* gCameraLvl.underwater */
extern char cutscene_hero_pos[]; /* cutscene_state.hero_pos */
extern SceneTrigger active_scene_trigger;
extern MenuSystem level_menu_system NOT_SDA;

/* Ends the scene and gives the game back: deletes its actors with their animations, shows what was hidden, puts the
   hero on the ground (at another place when the scene says so), and goes on with what the scene was started for. */
void finish_cutscene(void) {
    Moby *moby;
    struct MusicStreamState *music = &cd_read_state;
    float *pos;
    Hero *hero;
    float ground, floor;
    int i;

    if ((unsigned short)(music->secondary.state - 6) >= 2)
        music->secondary.state = 5;
    skip_frame = 1;
    select_level_vu_chain();
    FadeToBlack(12);
    reset_frame_counters();
    hero_control_mode_11_flag = cutscene_state_c.was_underwater;
    render_view_tan_half_fov = 0.63f;
    cinematic_mode = GAME_MODE_PLAY;
    gFadeLvl = 0;
    UpdateViewContext();
    for (i = 0; i < cutscene_state_c.moby_count; i++) {
        Moby *actor = cutscene_state_c.mobys[i];
        if (actor) {
            /* its animation is the last one of the class */
            actor->pclass->seq_count--;
            actor->pclass->seqs[actor->pclass->seq_count] = 0;
            DeleteMoby(actor);
        }
    }
    for (moby = level_mobys_end; moby->state != MOBY_LIST_END; moby++) {
        if (!(moby->state & MOBY_GONE) && (moby->oclass == MOBY_CLASS_MINE_74 || moby->oclass == MOBY_CLASS_DECOY))
            moby->flags &= 0xFFFF ^ MOBY_HIDDEN_BY_SCENE;
    }
    pos = &g_hero.motion.pos.f[0];
    HeroEnterMoveState(HERO_STATE_IDLE, 1);
    ground = probe_ground_height(pos, 0, 0.5f);
    if (2.0f < ground) {
        /* KEPT: back from the place to the start of the hero; with pos[2] the code is different. */
        pos -= 32;
        if (absolute_float(((Hero *)pos)->motion.pos.f[2] - ground) < 4.5f)
            ((Hero *)pos)->motion.pos.f[2] = ground;
    }
    hero = &g_hero;
    hero->hide_hero = 0;
    update_hero_item_moby_flags();
    if (cutscene_state_c.moves_hero) {
        floor = probe_ground_height(&cutscene_state_c.hero_pos, 0, 0.5f);
        if (2.0f < floor && absolute_float(cutscene_state_c.hero_pos.f[2] - floor) < 2.0f)
            cutscene_state_c.hero_pos.f[2] = floor;
        place_hero(cutscene_hero_pos, cutscene_hero_pos + 16, HERO_STATE_IDLE, 1);
    }
    if (active_scene_trigger.moby)
        active_scene_trigger.moby->flags &= ~MOBY_HIDDEN;
    if (level_menu_system.scene_moby) {
        ((Moby *)level_menu_system.scene_moby)->flags &= ~MOBY_HIDDEN;
        level_menu_system.scene_moby = 0;
    }
    if (active_scene_trigger.moby) {
        Moby *trigger = active_scene_trigger.moby;
        void *entry = active_scene_trigger.entry;
        active_scene_trigger.moby = 0;
        active_scene_trigger.entry = 0;
        process_menu_entry(trigger, entry, 1);
    }
    music_set_active_track_value(scale_ticks(30));
}

extern ViewParams render_view_params;
extern unsigned char gCheats[] MACRO_ADDR;
extern char g_debug_camera[]; /* gCameraLvl.pos */
extern float big_head_cutscene_camera_pullback SDATA(big_head_cutscene_camera_pullback);

/* Puts the camera where the scene wants it in this frame. Returns 1 when the next frame is another shot. The cheat for
   big heads of the others makes the picture wider in some scenes, so that the heads fit in. */
unsigned char apply_cutscene_camera_key(void) {
    CutsceneState *cs = &cutscene_state;
    int frame = cs->camera_frame;
    CutsceneCameraKey *key = cs->camera_path + frame;
    f32 *rot = key->rot;
    CameraSystem *camera;
    float tan_half_fov;
    ViewParams *view = &render_view_params;
    char *eye;
    unsigned char cut;
    float m[16];
    float back[4];

    cut = (s8)key->cut;
    tan_half_fov = rot[3];
    view->tan_half_fov = tan_half_fov;
    if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        view->tan_half_fov = tan_half_fov * big_head_cutscene_fov_scale;
    }
    UpdateViewContext();
    eye = g_debug_camera;
    qcopy(eye, key);
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixX(m, m, key->rot[0]);
    sceVu0RotMatrixY(m, m, rot[1]);
    sceVu0RotMatrixZ(m, m, rot[2]);
    camera = (CameraSystem *)(eye - 0x140);
    camera->matrix[0].f[0] = -m[8];
    camera->matrix[1].f[0] = -m[0];
    camera->matrix[2].f[0] = m[4];
    camera->matrix[0].f[1] = -m[9];
    camera->matrix[1].f[1] = -m[1];
    camera->matrix[2].f[1] = m[5];
    camera->matrix[0].f[2] = -m[10];
    camera->matrix[1].f[2] = -m[2];
    camera->matrix[2].f[2] = m[6];
    /* eye + 0x210, 0x220 and 0x230 are the rows of the matrix */
    if (gCheats[CHEAT_MIRRORED_LEVELS] != 0) {
        FastVecCross(eye + 0x220, eye + 0x230, eye + 0x210);
    }
    if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        float distance = big_head_cutscene_camera_pullback;
        if (distance != 0.0f) {
            qcopy(back, eye + 0x210);
            vec_scale_to_length(back, back, distance);
            FastVecSub(eye, eye, back);
        }
    }
    return cut;
}

extern s32 g_current_level_index MACRO_ADDR;
extern s32 pal_mode MACRO_ADDR;
void update_game_frame_and_idle_counters(void);
extern s32 challenge_mode_count MACRO_ADDR;
/* KEPT: the names that end in _r, with the symbol given apart: the compiler sorts the addresses by the spelling. */
extern DebugMenu g_debug_menu_r __asm__("D_L00_0016C158");
extern PadState g_controller_state_r __asm__("D_0013CA40");
extern u8 level_profile_mark_after_mobys_r[] __asm__("D_L00_001610B8");
extern u8 level_profile_mark_after_hero_r[] __asm__("D_L00_001610C8");
extern u8 level_profile_mark_after_parts_r[] __asm__("D_L00_001610D8");
extern u8 level_profile_mark_after_camera_r[] __asm__("D_L00_001610E8");
extern u8 level_profile_mark_after_sound_r[] __asm__("D_L00_001610F8");
extern void Profile_Mark_v(void *, s32) __asm__("func_001E9768");
extern int apply_cutscene_camera_key_s(void) __asm__("func_L00_0029A158"); /* KEPT: called as if it gave an int */
extern f32 gFadeLvl_r __asm__("D_L00_0015F4FC") MACRO_ADDR;
extern CutsceneState cutscene_state_r __asm__("D_L00_0016C960");
extern s32 challenge_mode SDATA(challenge_mode);
extern s32 decode_mode MACRO_ADDR;

extern s32 update_audio_stream_until_idle(s32);

#define SCENE_RUNS(part) RUNS_IN(g_debug_menu_r, part, pad0_pressed)

/* At 50 Hz a part of a scene has fewer frames. */
#define SCENE_CHUNK_FRAMES_50HZ 80

/* These skip any scene, also when Start does not: L1, L2, R1 and R2 held, and Start pressed (assumed: for tests). */
#define SCENE_PAD_KEYS (((PadDwords *)&g_controller_state_r)->held_pressed.l)
#define SKIP_SCENE_KEYS (PAD_L1 | PAD_L2 | PAD_R1 | PAD_R2 | ((s64)PAD_START << 32))

/* GAME_MODE_CUTSCENE: one frame of a scene. The level goes on round it; the scene moves the camera and its actors,
   which have a place for every second frame. Reads the next part of the scene in time, and ends it after the last
   frame, or with Start when the player may skip it: in challenge mode, on Veldin and after the first time through the
   game.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/gameplay/entities/00295100.c, FUN_L00_00298f90. */
void update_cutscene_playback(void) {
    CutsceneState *cs;
    Moby *actor;
    s32 done;
    s32 cut;
    s32 i;
    s32 frame;
    s32 chunk_frames;
    Vec4 *places;
    f32 fade;
    f32 from[4] __attribute__((aligned(16)));
    f32 to[4] __attribute__((aligned(16)));

    if (SCENE_RUNS(DEBUG_RUN_MOBYS)) {
        reset_frame_counters();
    }
    if (!(g_debug_menu_r.run_flags & DEBUG_RUN_STEPS) || (pad0_pressed & (PAD_CIRCLE | PAD_L3))) {
        apply_level_specific_cutscene_moby_effects();
    }
    if (SCENE_RUNS(DEBUG_RUN_MOBYS)) {
        update_visible_resident_objects();
        enqueue_voice_request();
    }
    Profile_Mark_v(level_profile_mark_after_mobys_r, 3);
    if (SCENE_RUNS(DEBUG_RUN_HERO)) {
        coordinate_hero_frame_update();
    }
    Profile_Mark_v(level_profile_mark_after_hero_r, 7);
    if (SCENE_RUNS(DEBUG_RUN_PARTS)) {
        UpdateParts();
    }
    Profile_Mark_v(level_profile_mark_after_parts_r, 5);
    cs = &cutscene_state_r;
    fade = gFadeLvl_r - 0.34f;
    cs->frame++;
    cs->camera_frame++;
    gFadeLvl_r = fade;
    if (gFadeLvl_r < 0.0f) {
        gFadeLvl_r = 0.0f;
    }
    if (cs->frame >= cs->sound_start) {
        continue_audio_stream_if_ready();
    }
    done = cs->frame >= cs->length;
    if (cs->frame >= scale_ticks(18) && gFadeLvl_r == 0.0f) {
        if ((challenge_mode || challenge_mode_count || decode_mode || g_current_level_index <= LEVEL_VELDIN1) &&
            (g_controller_state_r.pressed & PAD_START)) {
            done = 1;
        } else if ((SCENE_PAD_KEYS & SKIP_SCENE_KEYS) == SKIP_SCENE_KEYS) {
            done = 1;
        }
    }
    if (done) {
        finish_cutscene();
    } else {
        chunk_frames = pal_mode ? SCENE_CHUNK_FRAMES_50HZ : SCENE_CHUNK_FRAMES;
        if (cutscene_state_r.camera_frame >= chunk_frames) {
            update_audio_stream_until_idle(1);
            cutscene_state_r.chunk++;
            update_world_object_animation();
            start_cutscene_chunk_read(cutscene_state_r.chunk + 1);
        }
        cut = apply_cutscene_camera_key_s();
        for (i = 0; i < cutscene_state_r.moby_count; i++) {
            actor = cutscene_state_r.mobys[i];
            frame = cutscene_state_r.camera_frame >> 1;
            actor->frame = frame;
            actor->prev_frame = frame + 1;
            update_moby_animation_state(actor);
            actor->anim_time = IntToFloat(cutscene_state_r.camera_frame & 1) * 0.5f;
            if (cut && (cutscene_state_r.camera_frame & 1)) {
                actor->anim_time = 1.0f;
            }
            places = (Vec4 *)actor->pvars;
            FastVecScale(from, &places[actor->frame], 1.0f - actor->anim_time);
            FastVecScale(to, &places[actor->prev_frame], actor->anim_time);
            FastVecAdd(&actor->pos, from, to);
            actor->unk71 = 255;
            moby_build_matrix(actor);
            if (actor->shadow_range) {
                update_moby_shadow_range(actor);
            }
            if (actor->oclass == MOBY_CLASS_RATCHET) {
                HeroAttachManipulators(actor);
            }
            /* 10 and 1365 are Clank too (assumed) */
            if (actor->oclass == 10 || actor->oclass == MOBY_CLASS_GIANT_CLANK || actor->oclass == 1365) {
                update_moby_pulsing_glow_effects(actor);
            }
        }
    }
    Profile_Mark_v(level_profile_mark_after_camera_r, 8);
    sound_update();
    Profile_Mark_v(level_profile_mark_after_sound_r, 6);
    UpdateAllPointLights();
    update_resident_packed_direction();
    if (SCENE_RUNS(DEBUG_RUN_MOBYS)) {
        update_game_frame_and_idle_counters();
    }
}

extern int pal_mode MACRO_ADDR;
extern int g_game_language MACRO_ADDR;

extern DiscTable disc_table_g __asm__("D_00137C80");

extern void prepare_movie_playback(int, int, int);

/* Plays movie `movie` of the story, in the language of the game, unless the hero is dead or falls out of the level. */
void PlayMovieEntryIfIdle(int movie) {
    int size, sector;
    struct Hero *hero;
    if (movie < 0)
        return;
    if (pal_mode != 0) {
        sector = disc_table_g.story_movies_50hz[movie].sector;
        size = disc_table_g.story_movies_50hz[movie].size;
    } else {
        sector = disc_table_g.story_movies[movie].sector;
        size = disc_table_g.story_movies[movie].size;
    }
    hero = &g_hero;
    if (hero->health.hp == 0) {
        hero_respawn();
    } else if (hero->fall_fade_pending == 0) {
        prepare_movie_playback(sector, size, g_game_language);
    }
}

extern DiscTable disc_table_q __asm__("D_00137C80");

/* Plays movie `movie` of the few that are the same in every language.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_00295100.c, FUN_L00_002994f8. */
void queue_language_zero_movie(int movie) {
    int size, sector;
    if (movie < 0)
        return;
    if (pal_mode) {
        sector = disc_table_q.movies_one_language_50hz[movie].sector;
        size = disc_table_q.movies_one_language_50hz[movie].size;
    } else {
        sector = disc_table_q.movies_one_language[movie].sector;
        size = disc_table_q.movies_one_language[movie].size;
    }
    prepare_movie_playback(sector, size, 0);
}

extern DiscTable disc_table_q_29A8D0 __asm__("D_00137C80");

/* Plays movie `movie` of a flight to another planet, with the language of the game.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_00295100.c, FUN_L00_00299560. */
void queue_movie_with_game_language(int movie) {
    int size, sector;
    if (movie < 0)
        return;
    if (pal_mode) {
        sector = disc_table_q_29A8D0.movies_alt[movie].sector;
        size = disc_table_q_29A8D0.movies_alt[movie].size;
    } else {
        sector = disc_table_q_29A8D0.movies[movie].sector;
        size = disc_table_q_29A8D0.movies[movie].size;
    }
    prepare_movie_playback(sector, size, g_game_language);
}

/* A movie that will play, and the memory for it. */
typedef struct MovieRequest {
    int sector; /* 0x00 */
    int size;
    int language; /* 0x08 */
    int decoder_buffer;
    int decoder_memory; /* 0x10: the textures of the level are here; they wait in GS memory */
} MovieRequest;

extern MovieRequest queued_movie_request_m __asm__("D_L00_00161108") MACRO_ADDR;
extern int g_gs_texture_allocation_start[6] MACRO_ADDR;
extern int level_texture_data_base MACRO_ADDR;
extern int movie_work_buffer;
extern char mpeg_memory_alloc_error_format[];

#define GS_MEMORY_SIZE 0x400000

/* The memory for the textures goes to the GS in pieces: first of 128x128 points with 24 bits, then, to another place,
   of 64x64 points with 32 bits. How many there are depends on 50 or 60 Hz. */
#define BIG_PIECE_SIZE (128 * 128 * 3)
#define BIG_PIECE_GS_SIZE 0x10000
#define SMALL_PIECE_SIZE (64 * 64 * 4)
#define GS_FORMAT_32 0
#define GS_FORMAT_24 1
#define BIG_PIECES (pal_mode != 0 ? 14 : 13)
#define SMALL_PIECES (pal_mode != 0 ? 14 : 17)

/* Stops the sounds, and makes room for a movie: what is in the memory for the textures waits in GS memory until the
   movie is over. The main loop then plays it (GAME_MODE_MOVIE). */
void prepare_movie_playback(int sector, int size, int language) {
    int image[24];
    int big, small, gs_address, source, i, j;

    ((SoundVoices *)voice_pool)->reverb_commands |= REVERB_OFF;
    flush_cache(0);
    sound_StopAllSounds();
    music_Stop();
    queued_movie_request_m.sector = sector;
    queued_movie_request_m.size = size;
    queued_movie_request_m.language = language;
    skip_frame = 1;
    FadeToBlack(4);
    clear_active_help_record();
    cinematic_mode = GAME_MODE_MOVIE;
    queued_movie_request_m.decoder_buffer = movie_work_buffer;
    queued_movie_request_m.decoder_memory = level_texture_data_base;
    big = BIG_PIECES;
    small = SMALL_PIECES;
    source = queued_movie_request_m.decoder_memory;
    gs_address = g_gs_texture_allocation_start[4];
    i = 0;
    while (i < big) {
        sceGsSetDefLoadImage(image, gs_address >> 8, 2, GS_FORMAT_24, 0, 0, 128, 128);
        i++;
        gs_address += BIG_PIECE_GS_SIZE;
        flush_cache(0);
        sceGsExecLoadImage(image, (void *)source);
        source += BIG_PIECE_SIZE;
        wait_for_graphics_pipeline_idle(0, 0);
    }
    gs_address = g_gs_texture_allocation_start[0];
    j = 0;
    while (j < small) {
        sceGsSetDefLoadImage(image, gs_address >> 8, 1, GS_FORMAT_32, 0, 0, 64, 64);
        j++;
        gs_address += SMALL_PIECE_SIZE;
        flush_cache(0);
        sceGsExecLoadImage(image, (void *)source);
        source += SMALL_PIECE_SIZE;
        wait_for_graphics_pipeline_idle(0, 0);
    }
    if (gs_address > GS_MEMORY_SIZE) {
        STUB_printf(mpeg_memory_alloc_error_format, gs_address - GS_MEMORY_SIZE);
        raise_kernel_trap();
    }
}

/* The fields of queued_movie_request, each with a symbol of its own. */
extern int queued_movie_request MACRO_ADDR; /* sector */
extern int movie_request_source_mode MACRO_ADDR; /* size */
extern int movie_request_audio_context MACRO_ADDR; /* language */
extern int movie_request_decoder_buffer SDATA(movie_request_decoder_buffer);
extern int movie_request_decoder_state MACRO_ADDR; /* decoder_memory */

/* After a movie: brings the textures back from GS memory, and goes back to the game. */
void movie_exit_to_gameplay(void) {
    char image[112] __attribute__((aligned(16)));
    int gs_address, destination, big, small, i, j;
    SceneTrigger *trigger;

    skip_frame = 1;
    sce_gs_sync_v(0);
    ((void (*)(int, int))wait_for_graphics_pipeline_idle)(0, 0);
    sceGsSyncVCallback(vsync_callback);
    destination = movie_request_decoder_state;
    gs_address = g_gs_texture_allocation_start[4];
    big = BIG_PIECES;
    small = SMALL_PIECES;
    i = 0;
    while (i < big) {
        sceGsSetDefStoreImage(image, (gs_address << 8) >> 16, 2, GS_FORMAT_24, 0, 0, 128, 128);
        i++;
        gs_address += BIG_PIECE_GS_SIZE;
        flush_cache(0);
        sceGsExecStoreImage(image, destination);
        destination += BIG_PIECE_SIZE;
        ((void (*)(int, int))wait_for_graphics_pipeline_idle)(0, 0);
    }
    gs_address = g_gs_texture_allocation_start[0];
    j = 0;
    while (j < small) {
        sceGsSetDefStoreImage(image, (gs_address << 8) >> 16, 1, GS_FORMAT_32, 0, 0, 64, 64);
        j++;
        gs_address += SMALL_PIECE_SIZE;
        flush_cache(0);
        sceGsExecStoreImage(image, destination);
        destination += SMALL_PIECE_SIZE;
        ((void (*)(int, int))wait_for_graphics_pipeline_idle)(0, 0);
    }
    if (decode_mode == 2)
        decode_mode = 0;
    FadeToBlack(4);
    {
        struct MusicStreamState *music = &cd_read_state;
        music_StartTrack(music->primary.track, 1, 1024);
    }
    cinematic_mode = GAME_MODE_PLAY;
    trigger = &active_scene_trigger;
    if (trigger->moby != 0) {
        Moby *moby = trigger->moby;
        void *entry = trigger->entry;
        trigger->moby = 0;
        trigger->entry = 0;
        process_menu_entry(moby, entry, 1);
    }
    {
        SoundVoices *voices = (SoundVoices *)voice_pool;
        voices->reverb_commands |= REVERB_ON;
    }
}

extern void movie_exit_to_gameplay(void);

/* GAME_MODE_MOVIE: waits for the memory card, plays the movie to its end, and goes back to the game. */
void play_queued_movie(void) {
    flush_cache(0);
    sound_StopAllSounds();
    music_Stop();
    snd_StreamSafeCdSync(0);
    for (;;) {
        MemoryCardState *card = (MemoryCardState *)memory_card_state;
        if (card->state < 3 && card->err < 0) {
            break;
        }
        memcard_update_state();
    }
    play_mpeg_movie(queued_movie_request, movie_request_source_mode, (movie_request_decoder_buffer + 63) & ~63,
                    (movie_request_decoder_state + 63) & ~63, movie_request_audio_context);
    sce_cd_sync_s(0);
    movie_exit_to_gameplay();
}

extern int start_audio_stream_read(int, int, int);
extern Slideshow slideshow MACRO_ADDR;
extern DiscTable disc_table;

#define SLIDE_MEMORY 0xE0000 /* of one picture */

/* Starts the slideshow: reads the first two pictures, to the end of the buffers of the VU1 chain. */
void start_slideshow(void) {
    int offset;

    update_audio_stream_until_idle(0);
    FadeToBlack(8);
    skip_frame = 1;
    gFadeLvl = 1.0f;
    cinematic_mode = GAME_MODE_SLIDESHOW;
    FastMemSet(&slideshow, 0, 16);
    offset = lvl_vu_chain_buffer_size - SLIDE_MEMORY;
    slideshow.shown = lvl_resource_buffers[1] + offset;
    slideshow.next = lvl_resource_buffers[2] + offset;
    lvl_vu_chain_buffer_size = offset;
    if (pal_mode != 0) {
        start_audio_stream_read(slideshow.shown, disc_table.slides_50hz[slideshow.slide].sector,
                                disc_table.slides_50hz[slideshow.slide].size);
    } else {
        start_audio_stream_read(slideshow.shown, disc_table.slides[slideshow.slide].sector,
                                disc_table.slides[slideshow.slide].size);
    }
    update_audio_stream_until_idle(1);
    slideshow.slide++;
    if (pal_mode != 0) {
        start_audio_stream_read(slideshow.next, disc_table.slides_50hz[slideshow.slide].sector,
                                disc_table.slides_50hz[slideshow.slide].size);
    } else {
        start_audio_stream_read(slideshow.next, disc_table.slides[slideshow.slide].sector,
                                disc_table.slides[slideshow.slide].size);
    }
}

/* Ends the slideshow and goes back to the game. */
void end_slideshow(void) {
    VU1_syncChain(1);
    FadeToBlack(12);
    request_audio_stream_break();
    cinematic_mode = GAME_MODE_PLAY;
    skip_frame = 1;
    gFadeLvl = 0;
    select_level_vu_chain();
}
extern void end_slideshow(void);

extern int slideshow_slide_durations[]; /* the time at which each slide ends (assumed) */

#define SLIDE_COLUMNS 32 /* a slide changes in so many frames: each takes every 32nd word */
#define SLIDE_CHANGE_FRAMES 36

/* GAME_MODE_SLIDESHOW: one frame of the slideshow. Fades in, shows each picture for its time, and then copies the next
   one over it while that one after it is read. Some slides are only for the American version, others only for the rest
   of the world. Start ends it. */
void update_slideshow(void) {
    int american, column, i, file, changes;
    int *source, *destination;
    float fade;

    update_audio_stream_until_idle(0);
    fade = gFadeLvl - 0.05f;
    gFadeLvl = fade;
    if (fade < 0.0f) {
        gFadeLvl = 0.0f;
    }
    american = *(unsigned char *)(pad_globals_base + 0x2CF2) == 'A'; /* memcard_save_dir_name[2] */
    changes = SLIDESHOW_CHANGES;
    if (slideshow.state == SLIDESHOW_SHOWS) {
        if (slideshow.time >= slideshow_slide_durations[slideshow.slide] - SLIDE_CHANGE_FRAMES) {
            if (*(short *)cd_read_active != 0) {
                update_audio_stream_until_idle(1);
            }
            if (!american && slideshow.slide == 41) {
            quit:
                end_slideshow();
                return;
            }
            if (slideshow.slide >= 45)
                goto quit;
            slideshow.column = -1;
            slideshow.state = SLIDESHOW_CHANGES;
        }
    } else if (slideshow.state == changes) {
        VU1_syncChain(1);
        column = slideshow.column;
        if (column < SLIDE_COLUMNS) {
            source = (int *)slideshow.next;
            destination = (int *)slideshow.shown;
            source += column;
            destination += column;
            for (i = 0; i < SLIDE_MEMORY / 4; i += SLIDE_COLUMNS) {
                *destination = *source;
                destination += SLIDE_COLUMNS;
                source += SLIDE_COLUMNS;
            }
        } else if (column >= SLIDE_CHANGE_FRAMES) {
            if (!american) {
                if (slideshow.slide == 8) {
                    slideshow.slide = 17;
                    slideshow.time = 5520;
                }
            } else {
                if (slideshow.slide == 17) {
                    slideshow.slide = 27;
                    slideshow.time = 8760;
                }
                if (slideshow.slide == 39) {
                    slideshow.slide = 41;
                    slideshow.time = 12980;
                }
            }
            slideshow.state = SLIDESHOW_SHOWS;
            slideshow.column = -1;
            slideshow.slide = slideshow.slide + 1;
            file = slideshow.slide % 20;
            if (pal_mode != 0) {
                start_audio_stream_read(slideshow.next, disc_table.slides_50hz[file].sector,
                                        disc_table.slides_50hz[file].size);
            } else {
                start_audio_stream_read(slideshow.next, disc_table.slides[file].sector, disc_table.slides[file].size);
            }
        }
    }
    slideshow.column = slideshow.column + 1;
    slideshow.time = slideshow.time + 1;
    if (*(int *)(&pad0_pressed) & PAD_START) {
        end_slideshow();
    }
    sound_update();
}
