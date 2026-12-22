/* A person hands an item to Ratchet, as on Novalis: the same scene as after a purchase, without a vendor. The rest of
   it runs in vendor_menu.c: update_vendor_menu plays the scene (VENDOR_GIVES_ITEM), and
   restore_hero_after_vendor_exit_cutscene ends it. */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "core/sound/989snd.h"
#include "game/system/loaders.h"
#include "game/audio/music.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/level_gameplay_loading.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/render/vuchain.h"
#include "core/gs/put_draw_env.h"
#include "overlays/l01_novalis/hero_idle_and_items.h"
#include "structs/vendor.h"
#include "structs/item_def.h"
#include "structs/cutscene.h"
#include "structs/music.h"
#include "enums/hero_state.h"
#include "enums/game_mode.h"
extern struct MusicStreamState cd_read_state;
extern Hero g_hero;

extern VendorState vendor_screen_state_storage;
extern CutsceneState novalis_cutscene_state;
extern char novalis_hero_scale_manipulator[];
extern int novalis_resource_buffers[]; /* LevelMemory: 1 and 2 are the two draw lists */
extern int item_scenes[]; /* the scene of each item */
extern ItemDef novalis_item_defs[];
extern int novalis_skip_frame MACRO_ADDR;
extern int novalis_game_mode MACRO_ADDR;
extern float novalis_fade_level MACRO_ADDR;
extern int novalis_vu_chain_buffer_size MACRO_ADDR; /* the size of a draw list */
extern int novalis_white_fade_level SDATA(novalis_white_fade_level);
extern char vendor_item_scene_local_offset;

/* As in start_vendor_exit_cutscene: the scene gets this much of the memory of each draw list, and this sound. */
#define VENDOR_SCENE_MEMORY 0x40000
#define VENDOR_SCENE_TRACK 10036

/* Starts the scene in which giver hands item to Ratchet. It uses the state of the vendor. */
void start_giver_scene(Moby *giver, int item) {
    struct Hero *hero = &g_hero;
    VendorState *vendor = &vendor_screen_state_storage;
    CutsceneState *cutscene = &novalis_cutscene_state;
    Vec4 *scene_pos;
    CutsceneState *same_cutscene;
    struct Hero *same_hero;
    struct MusicStreamState *cd;
    struct MusicStreamState *same_cd;
    int offset;
    int scene;

    snd_PauseAllSoundsInGroup(29);
    music_Pause(0);
    snd_FlushSoundCommands();
    novalis_skip_frame = 1;
    FastMemSet(vendor, 0, sizeof(VendorState));
    vendor_screen_state_storage.step = VENDOR_GIVES_ITEM;
    novalis_game_mode = GAME_MODE_VENDOR;
    vendor->timer = 0;
    vendor->giver = giver;
    scene_pos = &vendor->scene_pos;
    reset_hud_and_suspend_weapon_updates();
    clear_active_help_record();
    l01_HeroEnterMoveState(HERO_STATE_CUTSCENE, 1);
    hero->item_use_locked = 1;
    hero->hide_hero = 1;
    hide_hero_and_items();
    /* The scene plays on the ground beside the giver. */
    transform_vector_by_basis(scene_pos, &vendor_item_scene_local_offset, &giver->rot_row0);
    FastVecAdd(scene_pos, scene_pos, &giver->pos);
    vendor->scene_pos.f[2] = probe_ground_height(scene_pos, 0, 0.5f);
    clear_vector(&vendor->scene_rot);
    vendor->scene_rot.f[2] = FastAddRots(giver->rot.z, -DEG(90));
    euler_rotation_basis(vendor->scene_axes, &vendor->scene_rot);
    FastMemSet(cutscene, 0, 448);
    FastMemSet(novalis_hero_scale_manipulator, 0, 64);
    select_level_vu_chain();
    offset = novalis_vu_chain_buffer_size - VENDOR_SCENE_MEMORY;
    cutscene->memory = novalis_resource_buffers[1] + offset;
    scene = item_scenes[item];
    cutscene->memory2 = novalis_resource_buffers[2] + offset;
    novalis_fade_level = 1.0f;
    novalis_vu_chain_buffer_size = offset;
    novalis_white_fade_level = 0;
    clear_hero_item_slot(0, 0);
    hero->pending_item[0] = item;
    select_world_object_resource_tables(novalis_item_defs[item].oclass, -1);
    load_vendor_scene(scene);
    cd = &cd_read_state;
    cd->queued_secondary_track = VENDOR_SCENE_TRACK;
    parse_space_scene_chunk(0);
    /* The game stands still until the sound is ready. */
    while (same_cd = &cd_read_state, same_cd->secondary.state != STREAM_READY) {
        sound_update();
        sce_gs_sync_v(0);
    }
    same_cutscene = &novalis_cutscene_state;
    same_hero = &g_hero;
    update_item_tint_from_hero(same_cutscene->mobys[1], same_hero->moby);
    continue_audio_stream_if_ready();
}
