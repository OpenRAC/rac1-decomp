/* The vendor: what happens in its menu. The vendor that stands in the level is vendor_update in bolts_and_wrench.c,
   the screens on it are drawn by vendor_screen_drawing.c and src/game/ui/vendor.c.

   A visit (vendor_menu.step): open_vendor_menu fills the row of things to buy and fades to black, then
   update_vendor_menu runs every frame. Cross on an item starts update_vendor_purchase, a small state machine of its
   own (buy_step). When the player leaves, close_vendor_menu puts the hero in front of the vendor, or
   start_vendor_exit_cutscene first plays the scene in which Ratchet gets his new item.

   The things on show (vendor_menu.models) are not mobys of the level: they live in the memory of the menu and only this
   file moves and animates them. */
#include "common.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/records.h"
#include "structs/vector.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "include_asm.h"
#include "core/sound/989snd.h"
#include "game/ui/hud.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/music.h"
#include "overlays/shared/hero_idle_and_animation.h"
#include "overlays/shared/hero_mapped_animations.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "data/shared_levels.h"
#include "overlays/shared/draw_lists.h"
#include "game/system/loaders.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/camera_modes_and_scripts.h"
#include "overlays/shared/hero_animation_slots.h"
#include "overlays/shared/level_gameplay_loading.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/moby_class.h"
#include "structs/pad.h"
#include "enums/hero_state.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/math/fastfunc.h"
#include "game/audio/sound.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/render/vuchain.h"
#include "game/system/stub.h"
#include "callees.h"
#include "overlays/shared/hero_vehicle_and_collision.h"
#include "game/ui/help.h"
#include "core/gs/put_draw_env.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "overlays/shared/frame_counts.h"
#include "game/system/update.h"
#include "game/render/lights.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/vendor.h"
#include "structs/item_def.h"
#include "structs/camera.h"
#include "structs/debug_menu.h"
#include "structs/cutscene.h"
#include "structs/music.h"
#include "structs/moby_anim.h"
#include "structs/draw.h"
#include "structs/level_memory.h"
#include "enums/game_mode.h"
extern Hero g_hero;
extern char cd_read_active[];
extern struct MusicStreamState cd_read_state;
extern char pad0_pressed[];
extern int queued_dialogue_id;
extern s32 weapon_ammo_counts[];

extern VendorState vendor_menu;
extern PadState g_controller_state;
extern ItemDef item_defs[] __attribute__((section(".data")));
extern unsigned char g_class_slot_12 NOT_SDA;
extern char *moby_class_headers[] NOT_SDA;

/* The button that buys. In Japan Circle works too. */
#ifdef VERSION_JP
#define PAD_YES (PAD_CIRCLE | PAD_CROSS)
#else
#define PAD_YES PAD_CROSS
#endif

/* US and PAL v1.00 also keep the buttons of the frame before, and do not take a button that was already pressed
   then. */
#if defined(VERSION_US)
extern s32 vendor_buttons_before SDATA(D_U_L00_00161E30);
extern s32 vendor_buttons_before_too __asm__("D_U_L00_00161E30") MACRO_ADDR; /* the same, read without gp */
#elif defined(VERSION_PAL_V1)
extern s32 vendor_buttons_before SDATA(D_E1_L00_00161E30);
extern s32 vendor_buttons_before_too __asm__("D_E1_L00_00161E30") MACRO_ADDR; /* the same, read without gp */
#endif

/* The numbers for Moby_PlaySound, with the vendor as the moby. */
enum VendorSound {
    VENDOR_SOUND_ANSWER = 0, /* Cross on an item, and a purchase that did not happen */
    VENDOR_SOUND_MOVE = 1, /* another item, or more or less ammo */
    VENDOR_SOUND_CANNOT_BUY = 2, /* the panel opens, but there are not enough bolts or the weapon is full */
    VENDOR_SOUND_OPEN = 3,
    VENDOR_SOUND_READY = 4, /* the menu is there */
    VENDOR_SOUND_EXIT = 5,
    VENDOR_SOUND_CLOSE = 6,
    VENDOR_SOUND_BOUGHT = 7
};

/* The animations of the vendor (Moby.seq). */
enum VendorAnimation {
    VENDOR_ANIM_READY = 1,
    VENDOR_ANIM_OPENS = 2,
    VENDOR_ANIM_OPEN = 3,
    VENDOR_ANIM_CLOSES = 4 /* played backward */
};

/* Moby.state of the vendor, see vendor_update. */
#define VENDOR_MACHINE_CLOSED 1
#define VENDOR_MACHINE_IN_USE 3

/* The row that is selected, and a model of the vendor that v points to. */
#define ROW(v) ((v)->rows[(v)->selected])
#define MODEL(v, model) ((v)->models[VENDOR_MODEL_##model])
#define SELECTED vendor_menu.rows[vendor_menu.selected]
#define BUY_PANEL vendor_menu.models[VENDOR_MODEL_BUY_PANEL]

/* The price of the selected row. The PDA takes more for ammo; the Persuader makes the items cheaper. */
#define SELECTED_AMMO_PRICE                                                   \
    (vendor_menu.is_portable ? item_price_table[SELECTED.item].ammo_price_alt \
                             : item_price_table[SELECTED.item].ammo_price)
#define SELECTED_ITEM_PRICE \
    (gHavePersuader[0] ? item_price_table[SELECTED.item].discount_price : item_price_table[SELECTED.item].price)
#define SELECTED_AMMO weapon_ammo_counts[SELECTED.item]
#define SELECTED_MAX_AMMO item_price_table[SELECTED.item].max_ammo

/* Shows how much ammo the player has for the weapon of the selected row. */
#define SHOW_AMMO_OF_SELECTED()                                                                     \
    vendor_menu.ammo_hud = show_hud_element(                                                        \
        HUD_SLOT_AMMO | HUD_KEEP_VISIBLE | HUD_SWAP_AT_ONCE, SELECTED.item + HUD_ICON_WEAPON_FIRST, \
        init_hud_counter_no_offset, Hud_UpdateCounter, draw_weapon_ammo_hud, &SELECTED_AMMO, SELECTED_MAX_AMMO)

/* A button that was pressed in this frame. */
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
#define PRESSED(buttons) ((g_controller_state.pressed_unmasked & (buttons)) && !(vendor_buttons_before & (buttons)))
#else
#define PRESSED(buttons) (g_controller_state.pressed_unmasked & (buttons))
#endif

/* The light on what the vendor shows: a dark grey everywhere, and light 14 of the level's lights for mobys, which
   open_vendor_menu sets. */
#define VENDOR_AMBIENT 0x202020
#define VENDOR_AMBIENT_OF_PANEL 0x101010
#define VENDOR_LIGHT 14

#define VENDOR_DOORS 4 /* parts in the four corners of its opening; they move when the row is short */
#define VENDOR_FIRST_DOOR_JOINT 20
#define VENDOR_ROW_FITS 7 /* more items than this do not fit; then the row turns round without an end */
#define VENDOR_DOOR_STEP 1665 /* how far the doors move for each item less */

#define SHOPKEEPER_SEQUENCES 16
#define WEAPON_ITEMS 37 /* item_available */
#define MAX_BOLTS_SHOWN 9999999
#define FULL_FOV_TAN_HALF 0.63f

/* Scenes in front of the vendor get this much of the memory of each draw list. */
#define VENDOR_SCENE_MEMORY 0x40000
#define VENDOR_SCENE_TRACK 10036 /* the sound of the scene */

/* Unpacks the animations of the shopkeeper and hooks them into the header of its class. */
void decompress_and_relocate_vendor_moby_assets(void) {
    int i;
    int *offsets;
    MobyClass *class_header;
    int packed;

    packed = vendor_menu.shopkeeper_file + VENDOR_PACKED_OFFSET;
    flush_cache(0);
    fast_decompress(packed, vendor_menu.shopkeeper_file);
    flush_cache(0);
    offsets = (int *)vendor_menu.shopkeeper_file;
    class_header = (MobyClass *)moby_class_headers[g_class_slot_12];
    for (i = 0; i < SHOPKEEPER_SEQUENCES; i++) {
        int offset = *offsets++;
        if (offset) {
            class_header->seqs[i] = (struct AnimSeq *)(vendor_menu.shopkeeper_file + offset);
            relocate_moby_sequence(class_header, i);
        }
    }
}
extern VendorItemPrice item_price_table[];
extern VendorItemInfo vendor_item_info[];
extern u8 vendor_stock[] MACRO_ADDR;
extern u8 item_available[];

/* Makes the list of what is for sale: what this vendor has in stock, then ammo for every other weapon the player owns.
   ammo_only: leaves the items themselves out.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00295100.c, FUN_L00_0029a400. */
void build_vendor_menu_rows(s32 ammo_only) {
    s32 count, i, j, value, item, weapon;

    count = 0;
    if (vendor_stock[0] != VENDOR_STOCK_EMPTY) {
        do
            count++;
        while (count < VENDOR_STOCK_SIZE && vendor_stock[count] != VENDOR_STOCK_EMPTY);
    }
    vendor_menu.row_count = 0;
    for (i = 0; i < count; i++) {
        value = vendor_stock[i];
        if (value == VENDOR_STOCK_EMPTY)
            continue;
        item = value & VENDOR_STOCK_ITEM;
        if (value & VENDOR_STOCK_AMMO) {
            s32 info;
            if (item_price_table[item].ammo_price == 0)
                continue;
            info = vendor_item_info[item].ammo_oclass;
            vendor_menu.rows[vendor_menu.row_count].item = item;
            vendor_menu.rows[vendor_menu.row_count].is_ammo = 1;
            vendor_menu.rows[vendor_menu.row_count].locked = 0;
            vendor_menu.rows[vendor_menu.row_count].ammo_oclass = info;
            vendor_menu.row_count++;
        } else {
            s32 info;
            if (ammo_only)
                continue;
            info = vendor_item_info[item].ammo_oclass;
            vendor_menu.rows[vendor_menu.row_count].item = item;
            vendor_menu.rows[vendor_menu.row_count].is_ammo = 0;
            vendor_menu.rows[vendor_menu.row_count].locked = 0;
            vendor_menu.rows[vendor_menu.row_count].ammo_oclass = info;
            vendor_menu.row_count++;
        }
    }
    for (weapon = 0; weapon < WEAPON_ITEMS; weapon++) {
        s32 info;
        if (!item_available[weapon])
            continue;
        if (!item_price_table[weapon].ammo_price)
            continue;
        for (j = 0; j < vendor_menu.row_count; j++) {
            if (vendor_menu.rows[j].item == weapon)
                break;
        }
        if (j < vendor_menu.row_count)
            continue;
        info = vendor_item_info[weapon].ammo_oclass;
        vendor_menu.rows[vendor_menu.row_count].item = weapon;
        vendor_menu.rows[vendor_menu.row_count].is_ammo = 1;
        vendor_menu.rows[vendor_menu.row_count].locked = 0;
        vendor_menu.rows[vendor_menu.row_count].ammo_oclass = info;
        vendor_menu.row_count++;
    }
}
extern LevelMemory lvl_resource_buffers;

extern Manip vendor_door_manipulators[VENDOR_DOORS];
extern CameraSystem gCameraLvl;
extern s32 l00_vendor_close_pending MACRO_ADDR;
extern s32 l00_vendor_opening_countdown_active MACRO_ADDR;
#if defined(VERSION_US)
extern f32 vendor_item_spin_angle __asm__("D_U_L00_00161E24") MACRO_ADDR;
#elif defined(VERSION_PAL_V1)
extern f32 vendor_item_spin_angle __asm__("D_E1_L00_00161E24") MACRO_ADDR;
#else
extern f32 vendor_item_spin_angle MACRO_ADDR;
#endif
extern s32 vendor_buy_quantity MACRO_ADDR;
extern s32 gBolts MACRO_ADDR;
extern s32 weapon_ammo_counts[];
extern Vec4 level_moby_lights_14_field_20;
extern s32 skip_frame MACRO_ADDR;
extern f32 gFadeLvl MACRO_ADDR;
extern s32 level_white_fade_level SDATA(level_white_fade_level);
extern char hero_globals_base[];

/* The shopkeeper: is it there, and is its file still coming from the disc? */
extern s32 shopkeeper_active MACRO_ADDR;
extern s32 shopkeeper_load_pending MACRO_ADDR;

extern void build_vendor_menu_rows(s32);

/* Vectors, read in the axes of the vendor. */
extern short vendor_camera_eye_local_offset;
extern f32 vendor_camera_eye_local_offset_z MACRO_ADDR;
extern Vec4 level_moby_lights_14_direction;
extern Vec4 vendor_light_local_direction SDATA(vendor_light_local_direction);
extern Vec4 vendor_light_color SDATA(vendor_light_color);
extern u8 vendor_extra[]; /* 64 bytes that are cleared; what they are is not known */
extern s32 g_game_language MACRO_ADDR;
extern f32 frame_scale MACRO_ADDR;
/* Opens the vendor. moby is the vendor the player stands at; with 0 the player used the PDA, and it makes a vendor in
   front of the camera that sells ammo only. */
void open_vendor_menu(Moby *moby) {
    s32 i;
    Vec4 *light;
    s32 count;
    s32 middle;
    s32 missing;
    Manip *door;

    FastMemSet(&vendor_menu, 0, sizeof(VendorState));
    FastMemSet(vendor_extra, 0, 64);
    if (moby == 0) {
        moby = CreateMoby(MOBY_CLASS_VENDOR);
        moby->draw_dist = 64;
        moby->pos.x = gCameraLvl.pos.f[0] + *(f32 *)&vendor_camera_eye_local_offset;
        /* KEPT: pos.y; written by its name, the next line loads its offset too early. */
        (&moby->pos.x)[1] = gCameraLvl.pos.f[1];
        moby->pos.z = gCameraLvl.pos.f[2] - vendor_camera_eye_local_offset_z;
        clear_vector(&moby->rot);
        moby->rot.z = DEG(180);
        moby_build_matrix(moby);
        moby->state = VENDOR_MACHINE_IN_USE;
        vendor_menu.is_portable = 1;
    }
    if ((vendor_menu.voice_language = g_game_language - 1) < 0) {
        vendor_menu.voice_language = 0;
    }
    vendor_menu.status_scroll = 0;
    vendor_menu.bought_item = vendor_menu.bolts_hud = vendor_menu.ammo_hud = -1;
    vendor_menu.selected = 0;
    l00_vendor_close_pending = 0;
    l00_vendor_opening_countdown_active = 0;
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
    vendor_buttons_before_too = 0;
#endif
    vendor_menu.buy_step = VENDOR_BUY_NONE;
    vendor_buy_quantity = 0;
    vendor_item_spin_angle = 0;
    snd_PauseAllSoundsInGroup(29);
    music_Pause(0);
    snd_FlushSoundCommands();
    build_vendor_menu_rows(vendor_menu.is_portable != 0);
    /* It starts in the middle of the row. */
    count = vendor_menu.row_count;
    middle = count / 2;
    if (count < 3)
        middle = 1;
    vendor_menu.selected = count / 2;
    vendor_menu.row_scroll = (middle - count / 2) * 40;
    reset_hud_and_suspend_weapon_updates();
    vendor_menu.bolts_hud = show_hud_element(HUD_SLOT_BOLTS | HUD_KEEP_VISIBLE, HUD_ICON_BOLTS, init_bolt_hud,
                                             update_bolt_hud, draw_bolt_hud, &gBolts, MAX_BOLTS_SHOWN);
    if (SELECTED.is_ammo == 1) {
        s32 item = SELECTED.item;

        vendor_menu.ammo_hud =
            show_hud_element(HUD_SLOT_AMMO | HUD_KEEP_VISIBLE | HUD_SWAP_AT_ONCE, item + HUD_ICON_WEAPON_FIRST,
                             init_hud_counter_no_offset, Hud_UpdateCounter, draw_weapon_ammo_hud,
                             &weapon_ammo_counts[item], item_price_table[item].max_ammo);
    }
    skip_frame = 1;
    vendor_menu.step = VENDOR_OPENING;
    vendor_menu.screen_copy = lvl_resource_buffers.draw_lists[1] + VENDOR_DRAW_LIST_SIZE;
    vendor_menu.memory = (char *)(lvl_resource_buffers.draw_lists[0] + VENDOR_DRAW_LIST_SIZE);
    vendor_menu.draw_ready = 0;
    vendor_menu.moby = moby;
    Moby_PlaySound(VENDOR_SOUND_OPEN, 0, moby);
    if (vendor_menu.is_portable == 0) {
        FadeToBlack(4);
    }
    clear_active_help_record();
    gFadeLvl = 1.0f;
    *(s32 *)((char *)&skip_frame - 20) = GAME_MODE_VENDOR; /* level_game_mode, 20 bytes before skip_frame */
    level_white_fade_level = 0;
    HeroEnterMoveState(HERO_STATE_CUTSCENE, 1);
    {
        Hero *hero = &g_hero;
        hero->item_use_locked = 1;
        hero->hide_hero = 1;
    }
    hide_hero_and_items();
    if (vendor_menu.is_portable != 0) {
        MobySetAnimation(moby, VENDOR_ANIM_OPEN, 0);
    } else {
        MobySetAnimation(moby, VENDOR_ANIM_OPENS, 0);
    }
    moby->anim_speed = frame_scale * 0.5f;
    if (vendor_menu.is_portable == 0) {
        transform_vector_by_basis(&vendor_menu.camera_pos, &vendor_camera_eye_local_offset,
                                  &vendor_menu.moby->rot_row0);
        FastVecAdd(&vendor_menu.camera_pos, &vendor_menu.camera_pos, &vendor_menu.moby->pos);
        vendor_menu.camera_rot.f[2] = FastAddRots(vendor_menu.moby->rot.z, DEG(180));
        pose_camera_start(&vendor_menu.camera_pos, &vendor_menu.camera_rot, 1, 0, 0);
        set_camera_position(&vendor_menu.camera_pos);
        set_camera_rotation(&vendor_menu.camera_rot);
    }
    /* One light, which comes from the side of the camera; the second light and its colour are switched off. */
    light = &level_moby_lights_14_direction;
    transform_vector_by_basis(light, &vendor_light_local_direction, &vendor_menu.moby->rot_row0);
    qcopy(light - 1, &vendor_light_color);
    light += 2;
    qzero(light);
    qzero(&level_moby_lights_14_field_20);
    for (i = 0; i < VENDOR_DOORS; i++) {
        door = &vendor_door_manipulators[i];
        if (door->attached == 0) {
            AttachManipulator(vendor_menu.moby, i + VENDOR_FIRST_DOOR_JOINT, door);
        }
    }
    if (vendor_menu.row_count <= VENDOR_ROW_FITS) {
        missing = VENDOR_ROW_FITS - vendor_menu.row_count;
        vendor_door_manipulators[0].translation.f[1] = missing * VENDOR_DOOR_STEP;
        vendor_door_manipulators[1].translation.f[1] = missing * -VENDOR_DOOR_STEP;
        vendor_door_manipulators[2].translation.f[1] = missing * VENDOR_DOOR_STEP;
        vendor_door_manipulators[3].translation.f[1] = missing * -VENDOR_DOOR_STEP;
    } else {
        vendor_door_manipulators[0].translation.f[1] = 0;
        vendor_door_manipulators[1].translation.f[1] = 0;
        vendor_door_manipulators[2].translation.f[1] = 0;
        vendor_door_manipulators[3].translation.f[1] = 0;
    }
    shopkeeper_active = 0;
    shopkeeper_load_pending = 0;
}

extern int skip_frame MACRO_ADDR;
extern int level_game_mode SDATA(level_game_mode);
extern unsigned char hero_hidden[] NOT_SDA; /* Hero.hide_hero */

extern char vendor_close_hero_local_offset_gp;

/* Closes the vendor: removes its HUD elements, puts the hero in front of it and gives the control back. after_scene:
   the hero just got the item in a scene, so the camera does not have to move back.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/unclassified_00295100.c, FUN_L00_0029ab70. */
void close_vendor_menu(int after_scene) {
    Vec4A world_position;
    Vec4A euler_rotation;
    VendorState *vendor = &vendor_menu;

    if (vendor->bolts_hud != -1)
        set_hud_element_flags(vendor->bolts_hud, 0);
    if (vendor->ammo_hud != -1)
        set_hud_element_flags(vendor->ammo_hud, 0);
    vendor->bolts_hud = -1;
    vendor->ammo_hud = -1;
    decrement_resource_counter();
    skip_frame = 1;
    level_game_mode = GAME_MODE_PLAY;
    HeroEnterMoveState(HERO_STATE_IDLE, 1);
    hero_hidden[0] = 0;
    show_hero_and_items();
    if (vendor->is_portable == 0) {
        transform_vector_by_basis(&world_position, &vendor_close_hero_local_offset_gp, &vendor->moby->rot_row0);
        FastVecAdd(&world_position, &world_position, &vendor->moby->pos);
        euler_rotation.x = 0.0f;
        euler_rotation.y = 0.0f;
        euler_rotation.z = FastAddRots(vendor->moby->rot.z, DEG(180));
        if (after_scene == 0) {
            place_hero(&world_position, &euler_rotation, HERO_STATE_IDLE, 0);
            pose_camera_end(2);
        } else {
            place_hero(&world_position, &euler_rotation, HERO_STATE_IDLE, 1);
        }
    }
    {
        VendorState *same_vendor = &vendor_menu;
        struct MusicStreamState *cd = &cd_read_state;

        same_vendor->moby->state = VENDOR_MACHINE_CLOSED;
        if ((unsigned short)(cd->secondary.state - STREAM_STOPPING) >= 2)
            cd->secondary.state = STREAM_STOP;
        if (same_vendor->is_portable)
            DeleteMoby(same_vendor->moby);
    }
    snd_ContinueAllSoundsInGroup(29);
    music_Unpause();
    snd_FlushSoundCommands();
}
extern s32 skip_frame MACRO_ADDR;
extern s32 lvl_vu_chain_buffer_size MACRO_ADDR;
typedef u32 u128 __attribute__((mode(TI), aligned(16)));

extern CutsceneState cutscene_state;

extern f32 gFadeLvl MACRO_ADDR;

extern s32 vendor_exit_cutscene_ids_by_item[]; /* -1: no scene */
extern s32 level_white_fade_level SDATA(level_white_fade_level);
extern s32 vendor_exit_cutscene_local_offset_gp SDATA(vendor_exit_cutscene_local_offset_gp);

/* Starts the scene in which Ratchet gets the item that he just bought. It is played in front of the vendor.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/entities/00295100.c, FUN_L00_0029ad08. */
void start_vendor_exit_cutscene(void) {
    VendorState *vendor;
    Moby *moby;
    s32 item, scene, offset;
    f32 *place;
    struct MusicStreamState *cd;
    s32 *unused; /* KEPT: nothing reads it, but the registers are different without it */
    s16 voice_state;

    pose_camera_end(2);
    if ((u16)(cd_read_state.secondary.state - STREAM_STOPPING) >= 2)
        cd_read_state.secondary.state = STREAM_STOP;
    vendor = &vendor_menu;
    skip_frame = 1;
    vendor->moby->state = VENDOR_MACHINE_CLOSED;
    vendor->step = VENDOR_GIVES_ITEM;
    vendor->timer = 0;
    /* On the ground, a little in front of the vendor. */
    place = vendor->scene_pos.f;
    transform_vector_by_basis(place, &vendor_exit_cutscene_local_offset_gp, &vendor->moby->rot_row0);
    moby = vendor->moby;
    FastVecAdd(place, place, &moby->pos);
    vendor->scene_pos.f[2] += 2.0f;
    vendor->scene_pos.f[2] = probe_ground_height(place, 0, 0.5f);
    clear_vector(&vendor->scene_rot);
    vendor->scene_rot.f[2] = FastAddRots(vendor->moby->rot.z, DEG(180));
    euler_rotation_basis(vendor->scene_axes, &vendor->scene_rot);
    FastMemSet(&cutscene_state, 0, 448);
    FastMemSet(hero_scale_manipulator, 0, 64);
    VU1_syncChain(CHAIN_END);
    select_level_vu_chain();
    unused = &vendor->bought_item;
    offset = lvl_vu_chain_buffer_size - VENDOR_SCENE_MEMORY;
    lvl_vu_chain_buffer_size = offset;
    item = vendor_menu.bought_item;
    cutscene_state.memory = lvl_resource_buffers.draw_lists[0] + offset;
    cutscene_state.memory2 = lvl_resource_buffers.draw_lists[1] + offset;
    scene = vendor_exit_cutscene_ids_by_item[item];
    gFadeLvl = 0;
    level_white_fade_level = 0;
    if (g_hero.items[0].item_id != 0 && item != g_hero.items[0].item_id)
        clear_hero_item_slot(0, 0);
    g_hero.pending_item[0] = vendor_menu.bought_item;
    if (g_hero.pending_item[0] == ITEM_DRONE_DEVICE)
        g_hero.pending_item[0] = 0;
    select_world_object_resource_tables(item_defs[vendor_menu.bought_item].oclass, -1);
    load_vendor_scene(scene);
    cd = &cd_read_state;
    cd->queued_secondary_track = VENDOR_SCENE_TRACK;
    parse_space_scene_chunk(0);
    /* The game stands still until the sound is ready. */
    voice_state = cd_read_state.secondary.state;
    while (voice_state != STREAM_READY) {
        sound_update();
        sce_gs_sync_v(0);
        voice_state = cd_read_state.secondary.state;
    }
    continue_audio_stream_if_ready();
}
extern short vendor_exit_hero_local_offset_gp;

/* Puts the hero in front of the one who gave the item, after the scene of start_giver_scene. */
void restore_hero_after_vendor_exit_cutscene(void) {
    Vec4f world_position;
    Vec4f euler_rotation;
    VendorState *vendor;
    struct MusicStreamState *cd;

    skip_frame = 1;
    level_game_mode = GAME_MODE_PLAY;
    HeroEnterMoveState(HERO_STATE_IDLE, 1);
    hero_hidden[0] = 0;
    show_hero_and_items();
    vendor = &vendor_menu;
    transform_vector_by_basis(&world_position, &vendor_exit_hero_local_offset_gp, &vendor->giver->rot_row0);
    FastVecAdd(&world_position, &world_position, &vendor->giver->pos);
    *(int *)&euler_rotation.x = 0;
    *(int *)&euler_rotation.y = 0;
    euler_rotation.z = FastAddRots(vendor->giver->rot.z, -DEG(90));
    place_hero(&world_position, &euler_rotation, HERO_STATE_IDLE, 1);
    decrement_resource_counter();
    cd = &cd_read_state;
    if (!((u16)cd->secondary.state >= STREAM_STOPPING && (u16)cd->secondary.state <= STREAM_ENDED))
        cd->secondary.state = STREAM_STOP;
    snd_ContinueAllSoundsInGroup(29);
    music_Unpause();
    snd_FlushSoundCommands();
}

extern int shopkeeper_active MACRO_ADDR;
extern int rendered_frame_count MACRO_ADDR;
extern int vendor_auxiliary_reaction_started MACRO_ADDR;
extern int vendor_auxiliary_reaction_reset_flag MACRO_ADDR;

#define BETWEEN_REACTIONS 360 /* ticks: at most one remark in 6 seconds, and only at one of four moves */

/* Lets the shopkeeper react to the player: to a move to another item (now and then, with a remark), to the start of the
   visit (a greeting), or to a purchase (it only waits longer for its next idle remark). */
void shopkeeper_react(int event) {
    VendorState *vendor;
    Moby *shopkeeper;
    int state;
    int state_after_buy;
    int remark;
    int greeting;

    if (shopkeeper_active == 0)
        return;
    vendor = &vendor_menu;
    shopkeeper = vendor->shopkeeper;
    switch (event) {
        case VENDOR_EVENT_OTHER_ITEM:
            state = shopkeeper->state;
            if (state == SHOPKEEPER_STANDS_AFTER_TALK || state == SHOPKEEPER_STANDS) {
                if (random_integer_below(4) == 0) {
                    if (vendor->last_reaction + scale_ticks(BETWEEN_REACTIONS) < rendered_frame_count) {
                        vendor->last_reaction = rendered_frame_count;
                        remark = random_integer_below(2);
                        vendor->remark = remark;
                        vendor_auxiliary_reaction_started = 1;
                        vendor_auxiliary_reaction_reset_flag = 0;
                        queued_dialogue_id = SHOPKEEPER_VOICE(remark, SHOPKEEPER_LINE_REACTS, vendor->voice_language);
                        shopkeeper->state = SHOPKEEPER_REACTS_WAIT;
                    }
                }
            }
            break;
        case VENDOR_EVENT_OPENED:
            greeting = random_integer_below(2);
            vendor->remark = greeting;
            vendor_auxiliary_reaction_started = event; /* 1 */
            vendor_auxiliary_reaction_reset_flag = 0;
            queued_dialogue_id = SHOPKEEPER_VOICE(greeting, SHOPKEEPER_LINE_GREETS, vendor->voice_language);
            if (shopkeeper->next_seq != event)
                MobyBlendAnimation(shopkeeper, 1, 0, 10);
            shopkeeper->state = SHOPKEEPER_GREETS_WAIT;
            break;
        case VENDOR_EVENT_BOUGHT_ITEM:
        case VENDOR_EVENT_BOUGHT_AMMO:
            state_after_buy = shopkeeper->state;
            if (state_after_buy == SHOPKEEPER_STANDS_AFTER_TALK || state_after_buy == SHOPKEEPER_STANDS) {
                VendorState *same_vendor = &vendor_menu;
                same_vendor->idle_timer = 0;
            }
            break;
    }
}
extern VendorItemPlace vendor_item_screen_placement[];
extern VendorAmmoPlace vendor_ammo_hologram_placement[];
extern Vec4 vendor_selected_item_local_offset_gp SDATA(vendor_selected_item_local_offset_gp);
extern int vendor_selection_changed __attribute__((section(".sdata")));
extern unsigned char gHavePersuader[] __attribute__((section(".data")));

/* Sets up the mobys of the item that is selected now: one for the screen, and the holograms
   of its ammo and of itself. */
void initialize_vendor_selected_item_mobys(void) {
    float offset[4];
    VendorItemPlace *place;
    VendorAmmoPlace *ammo_place;
    VendorState *vendor = &vendor_menu;
    VendorState *screen;
    VendorState *screen2;
    VendorState *hologram;
    int item;
    int oclass;

    item = ROW(vendor).item;
    oclass = item_defs[item].oclass;
    if (item == ITEM_DRONE_DEVICE) {
        oclass = MOBY_CLASS_DRONE;
    } else {
        select_world_object_resource_tables(oclass, -1);
    }
    screen = &vendor_menu;
    InitMobyInstance(&MODEL(screen, ITEM), oclass);
    MODEL(screen, ITEM).draw_dist = 64;
    MODEL(screen, ITEM).collision = 0;
    FastVecAdd(offset, &vendor_selected_item_local_offset_gp, &vendor_item_screen_placement[ROW(screen).item].offset);
    if (ROW(screen).is_ammo == 0) {
        offset[2] += vendor_item_screen_placement[ROW(screen).item].offset.f[3];
        if (gHavePersuader[0]) {
            offset[2] += vendor_item_screen_placement[ROW(screen).item].offset.f[3];
        }
    }
    screen2 = &vendor_menu;
    transform_vector_by_basis(&MODEL(screen2, ITEM).pos, offset, &screen2->moby->rot_row0);
    FastVecAdd(&MODEL(screen2, ITEM).pos, &MODEL(screen2, ITEM).pos, &screen2->moby->pos);
    place = vendor_item_screen_placement;
    MODEL(screen2, ITEM).rot.x = place[ROW(screen2).item].rot.f[0];
    MODEL(screen2, ITEM).rot.y = place[ROW(screen2).item].rot.f[1];
    MODEL(screen2, ITEM).rot.z = place[ROW(screen2).item].rot.f[2] + screen2->moby->rot.z;
    moby_build_matrix(&MODEL(screen2, ITEM));
    MobySetAnimation(&MODEL(screen2, ITEM), 0, 0);
    if (MODEL(screen2, ITEM).pclass->seq_count >= 2) {
        MobySetAnimation(&MODEL(screen2, ITEM), 1, 0);
    }
    *(int *)&MODEL(screen2, ITEM).anim_speed = 0;
    MODEL(screen2, ITEM).next_frame = 0;
    update_moby_animation_state(&MODEL(screen2, ITEM));
    set_moby_light(&MODEL(screen2, ITEM), VENDOR_AMBIENT, VENDOR_LIGHT, VENDOR_LIGHT, 0);
    ammo_place = vendor_ammo_hologram_placement;
    if (ammo_place[ROW(screen2).item].oclass) {
        InitMobyInstance(&MODEL(screen2, AMMO_HOLOGRAM), ammo_place[ROW(screen2).item].oclass);
        if (((u8 *)MODEL(screen2, AMMO_HOLOGRAM).pclass)[6] != 0) {
            MODEL(screen2, AMMO_HOLOGRAM).metal_dist = 24;
        }
        MODEL(screen2, AMMO_HOLOGRAM).draw_dist = 64;
        moby_build_matrix(&MODEL(screen2, AMMO_HOLOGRAM));
        set_moby_light(&MODEL(screen2, AMMO_HOLOGRAM), VENDOR_AMBIENT, VENDOR_LIGHT, VENDOR_LIGHT, 0);
    }
    hologram = &vendor_menu;
    InitMobyInstance(&MODEL(hologram, ITEM_HOLOGRAM), oclass);
    /* BUG: this looks at the ammo hologram again; the item hologram is meant. */
    if (((u8 *)MODEL(hologram, AMMO_HOLOGRAM).pclass)[6] != 0) {
        MODEL(hologram, AMMO_HOLOGRAM).metal_dist = 24;
    }
    MODEL(hologram, ITEM_HOLOGRAM).draw_dist = 64;
    MODEL(hologram, ITEM_HOLOGRAM).collision = 0;
    moby_build_matrix(&MODEL(hologram, ITEM_HOLOGRAM));
    MobySetAnimation(&MODEL(hologram, ITEM_HOLOGRAM), 0, 0);
    if (MODEL(hologram, ITEM_HOLOGRAM).pclass->seq_count >= 2) {
        MobySetAnimation(&MODEL(hologram, ITEM_HOLOGRAM), 1, 0);
    }
    *(int *)&MODEL(hologram, ITEM_HOLOGRAM).anim_speed = 0;
    MODEL(hologram, ITEM_HOLOGRAM).next_frame = 0;
    update_moby_animation_state(&MODEL(hologram, ITEM_HOLOGRAM));
    MODEL(hologram, ITEM_HOLOGRAM).flags |= MOBY_OWN_MATRIX;
    set_moby_light(&MODEL(hologram, ITEM_HOLOGRAM), VENDOR_AMBIENT, VENDOR_LIGHT, VENDOR_LIGHT, 0);
    vendor_selection_changed = 0;
}
extern int vendor_purchase_confirmed SDATA(vendor_purchase_confirmed);
extern int vendor_quantity_adjustable SDATA(vendor_quantity_adjustable);
#if defined(VERSION_US)
extern s32 vendor_quantity_decrease_hold_frames __asm__("D_U_L00_00161E28") MACRO_ADDR;
extern s32 vendor_quantity_increase_hold_frames __asm__("D_U_L00_00161E2C") MACRO_ADDR;
#elif defined(VERSION_PAL_V1)
extern s32 vendor_quantity_decrease_hold_frames __asm__("D_E1_L00_00161E28") MACRO_ADDR;
extern s32 vendor_quantity_increase_hold_frames __asm__("D_E1_L00_00161E2C") MACRO_ADDR;
#else
extern s32 vendor_quantity_decrease_hold_frames MACRO_ADDR;
extern s32 vendor_quantity_increase_hold_frames MACRO_ADDR;
#endif
extern char level_render_state_base[];

/* Left or Right held for so many frames counts again at every eighth frame, and then at every frame. */
#define HOLD_REPEATS 16
#define HOLD_REPEATS_FAST 48

/* The purchase panel: asks how many of the ammo (a button that is held goes faster after a while) or whether to buy
   the item, and then pays. */
void update_vendor_purchase(void) {
    float offset[4];
    int bought;
    int room;
    int price;
    int cost;
    if (vendor_menu.buy_step == VENDOR_BUY_NONE)
        return;
    if (vendor_menu.buy_step == VENDOR_BUY_START) {
        int one_price;
        vendor_buy_quantity = 1;
        vendor_purchase_confirmed = 0;
        InitMobyInstance(&BUY_PANEL, MOBY_CLASS_VENDOR_BUY_PANEL);
        BUY_PANEL.draw_dist = 64;
        *(u128 *)offset = 0;
        FastVecAdd(&BUY_PANEL.pos, offset, &vendor_menu.moby->pos);
        qcopy_nc(&BUY_PANEL.rot, &vendor_menu.moby->rot);
        MobySetAnimation(&BUY_PANEL, 0, 0);
        if (BUY_PANEL.pclass->seqs[0]->nframes < 2) {
            BUY_PANEL.anim_speed = 0;
            BUY_PANEL.next_frame = 0;
            update_moby_animation_state(&BUY_PANEL);
        }
        moby_build_matrix(&BUY_PANEL);
        set_moby_light(&BUY_PANEL, VENDOR_AMBIENT_OF_PANEL, VENDOR_LIGHT, VENDOR_LIGHT, 0);
        vendor_quantity_adjustable = 0;
        if (SELECTED.is_ammo == 1 && SELECTED_AMMO >= SELECTED_MAX_AMMO) {
            Moby_PlaySound(VENDOR_SOUND_CANNOT_BUY, 0, vendor_menu.moby);
        } else if (SELECTED.is_ammo == 1) {
            one_price = SELECTED_AMMO_PRICE;
            if (gBolts < one_price) {
                Moby_PlaySound(VENDOR_SOUND_CANNOT_BUY, 0, vendor_menu.moby);
            } else {
                vendor_quantity_adjustable = 1;
            }
        } else {
            one_price = SELECTED_ITEM_PRICE;
            if (gBolts < one_price) {
                Moby_PlaySound(VENDOR_SOUND_CANNOT_BUY, 0, vendor_menu.moby);
            }
        }
        vendor_menu.buy_step = VENDOR_BUY_ASK;
    } else if (vendor_menu.buy_step == VENDOR_BUY_ASK) {
        int can_pay;
        if (vendor_quantity_adjustable == 1) {
            if (g_controller_state.held_unmasked & PAD_LEFT)
                vendor_quantity_decrease_hold_frames++;
            else
                vendor_quantity_decrease_hold_frames = 0;
            if (g_controller_state.held_unmasked & PAD_RIGHT)
                vendor_quantity_increase_hold_frames++;
            else
                vendor_quantity_increase_hold_frames = 0;
            if ((g_controller_state.pressed_unmasked & PAD_LEFT) ||
                (vendor_quantity_decrease_hold_frames >= HOLD_REPEATS && !(vendor_quantity_decrease_hold_frames & 7)) ||
                vendor_quantity_decrease_hold_frames >= HOLD_REPEATS_FAST) {
                if (vendor_buy_quantity >= 2) {
                    vendor_buy_quantity--;
                    if (!(vendor_quantity_decrease_hold_frames & 3) ||
                        vendor_quantity_decrease_hold_frames < HOLD_REPEATS) {
                        Moby_PlaySound(VENDOR_SOUND_MOVE, 0, vendor_menu.moby);
                    }
                }
            }
            if ((g_controller_state.pressed_unmasked & PAD_RIGHT) ||
                (vendor_quantity_increase_hold_frames >= HOLD_REPEATS && !(vendor_quantity_increase_hold_frames & 7)) ||
                vendor_quantity_increase_hold_frames >= HOLD_REPEATS_FAST) {
                if (SELECTED_AMMO_PRICE > 0) {
                    can_pay = vendor_menu.is_portable ? gBolts / item_price_table[SELECTED.item].ammo_price_alt
                                                      : gBolts / item_price_table[SELECTED.item].ammo_price;
                    room = SELECTED_MAX_AMMO - SELECTED_AMMO;
                    if (room < can_pay)
                        can_pay = room;
                    if (vendor_buy_quantity < can_pay) {
                        vendor_buy_quantity++;
                        if (!(vendor_quantity_increase_hold_frames & 3) ||
                            vendor_quantity_increase_hold_frames < HOLD_REPEATS) {
                            Moby_PlaySound(VENDOR_SOUND_MOVE, 0, vendor_menu.moby);
                        }
                    }
                }
            }
        }
        if (PRESSED(PAD_TRIANGLE)) {
            Moby *models;
            vendor_menu.buy_step = VENDOR_BUY_ANSWERED;
            models = vendor_menu.models;
            vendor_purchase_confirmed = 0;
            MobyBlendAnimation(&models[VENDOR_MODEL_BUY_PANEL], 0,
                               models[VENDOR_MODEL_BUY_PANEL].pclass->seqs[0]->nframes - 1, 1);
            moby_build_matrix(&BUY_PANEL);
        } else if (PRESSED(PAD_YES)) {
            Moby *models;
            vendor_menu.buy_step = VENDOR_BUY_ANSWERED;
            models = vendor_menu.models;
            vendor_purchase_confirmed = 1;
            MobyBlendAnimation(&models[VENDOR_MODEL_BUY_PANEL], 0,
                               models[VENDOR_MODEL_BUY_PANEL].pclass->seqs[0]->nframes - 1, 8);
            moby_build_matrix(&BUY_PANEL);
        } else {
            MobyAnimAdvance(&BUY_PANEL);
            if (BUY_PANEL.next_seq == 0 && (BUY_PANEL.anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(&BUY_PANEL, 1, 0, 1);
            }
            moby_build_matrix(&BUY_PANEL);
        }
    } else if (vendor_menu.buy_step == VENDOR_BUY_ANSWERED) {
        MobyAnimAdvance(&BUY_PANEL);
        if (BUY_PANEL.next_seq == 0 && (BUY_PANEL.anim_flags & MOBY_ANIM_LOOPED)) {
            BUY_PANEL.anim_speed = -1.0f;
            vendor_menu.buy_step = VENDOR_BUY_FINISH;
        }
        moby_build_matrix(&BUY_PANEL);
    } else if (vendor_menu.buy_step == VENDOR_BUY_FINISH) {
        MobyAnimAdvance(&BUY_PANEL);
        if (BUY_PANEL.anim_flags & MOBY_ANIM_LOOPED) {
            if (vendor_purchase_confirmed == 1) {
                if (SELECTED.is_ammo == 1) {
                    cost = vendor_menu.is_portable
                               ? item_price_table[SELECTED.item].ammo_price_alt * vendor_buy_quantity
                               : item_price_table[SELECTED.item].ammo_price * vendor_buy_quantity;
                } else {
                    cost = SELECTED_ITEM_PRICE;
                }
                if (gBolts < cost && SELECTED_AMMO >= SELECTED_MAX_AMMO) {
                    Moby_PlaySound(VENDOR_SOUND_ANSWER, 0, vendor_menu.moby);
                } else if (SELECTED.is_ammo == 1) {
                    if (SELECTED_AMMO < SELECTED_MAX_AMMO) {
                        price = SELECTED_AMMO_PRICE * vendor_buy_quantity;
                        if (gBolts >= price) {
                            if (SELECTED_AMMO > SELECTED_MAX_AMMO) {
                                SELECTED_AMMO = SELECTED_MAX_AMMO;
                            }
                            /* What did not fit is not paid for. */
                            bought = vendor_buy_quantity;
                            bought -= add_ammo(SELECTED.item, bought);
                            price = SELECTED_AMMO_PRICE * bought;
                            ((int *)VIA_BASE(weapon_ammo_bought_totals))[SELECTED.item] += bought;
                            shopkeeper_react(VENDOR_EVENT_BOUGHT_AMMO);
                            gBolts = gBolts - price;
                            build_vendor_menu_rows(vendor_menu.is_portable != 0);
                            set_scrolling_status_message(msg_string(TEXT_THANK_YOU));
                            Moby_PlaySound(VENDOR_SOUND_BOUGHT, 0, vendor_menu.moby);
                        } else {
                            set_scrolling_status_message(msg_string(TEXT_CANT_AFFORD_THAT));
                            Moby_PlaySound(VENDOR_SOUND_ANSWER, 0, vendor_menu.moby);
                        }
                    } else {
                        Moby_PlaySound(VENDOR_SOUND_ANSWER, 0, vendor_menu.moby);
                    }
                } else {
                    price = SELECTED_ITEM_PRICE;
                    if (gBolts >= price) {
                        shopkeeper_react(VENDOR_EVENT_BOUGHT_ITEM);
                        grant_inventory_item(SELECTED.item, 1);
                        vendor_menu.bought_item = SELECTED.item;
                        if (SELECTED.item == ITEM_DRONE_DEVICE) {
                            ((Hero *)VIA_BASE(g_hero))->refill_drones = 1;
                        }
                        gBolts = gBolts - price;
                        build_vendor_menu_rows(vendor_menu.is_portable != 0);
                        if (vendor_menu.ammo_hud != -1)
                            set_hud_element_flags(vendor_menu.ammo_hud, 0);
                        vendor_menu.ammo_hud = -1;
                        if (SELECTED.is_ammo == 1) {
                            SHOW_AMMO_OF_SELECTED();
                        } else {
                            if (vendor_menu.row_count - 1 < vendor_menu.selected) {
                                vendor_menu.selected = vendor_menu.row_count - 1;
                            }
                            initialize_vendor_selected_item_mobys();
                        }
                        set_scrolling_status_message(msg_string(TEXT_THANK_YOU));
                        Moby_PlaySound(VENDOR_SOUND_BOUGHT, 0, vendor_menu.moby);
                    } else {
                        set_scrolling_status_message(msg_string(TEXT_CANT_AFFORD_THAT));
                        Moby_PlaySound(VENDOR_SOUND_ANSWER, 0, vendor_menu.moby);
                    }
                }
            } else {
                Moby_PlaySound(VENDOR_SOUND_ANSWER, 0, vendor_menu.moby);
            }
            vendor_menu.buy_step = VENDOR_BUY_NONE;
        }
        moby_build_matrix(&BUY_PANEL);
    }
}

extern DebugMenu gDebugFreeCamLvl;
extern VendorItemPlace vendor_item_hologram_placement[];
extern Vec4 vendor_saved_camera_basis[3];
extern u8 vendor_profile_mark_after_mobys[];
extern u8 vendor_profile_mark_after_hero[];
extern u8 vendor_profile_mark_after_parts[];

extern Vec4 shopkeeper_offset SDATA(shopkeeper_offset);
extern Vec4 vendor_item_display_local_offset SDATA(vendor_item_display_local_offset);
extern Vec4 vendor_price_bolt_local_offset SDATA(vendor_price_bolt_local_offset);
extern Vec4 vendor_buy_bolt_local_offset SDATA(vendor_buy_bolt_local_offset);
extern s32 vendor_close_delay_frames_remaining MACRO_ADDR;
extern s32 vendor_opening_countdown_frames MACRO_ADDR;
extern s32 pal_mode MACRO_ADDR;
extern f32 render_view_tan_half_fov NOT_SDA;

extern void start_vendor_exit_cutscene();
extern void close_vendor_menu();

extern void draw_vendor_inset_quads();

extern void decompress_and_relocate_vendor_moby_assets();
extern void shopkeeper_react();

extern void update_resident_dialogue_animation_state();

extern void update_vendor_purchase();

extern void initialize_vendor_selected_item_mobys();

extern void restore_hero_after_vendor_exit_cutscene();

/* The bolts that turn beside the prices: around two axes, in radians a tick. */
#define BOLT_PITCH_SPEED -0.05f
#define BOLT_YAW_SPEED 0.05f
#define BOLT_ROLL -0.36f

#define FADE_AND_WAIT 40 /* ticks from the start of the visit, or from its end, until the next step */
#define SCREENS_DARK_AFTER 36 /* ticks: from then on the insets of the vendor are not drawn */
#define DOOR_DELAY 8 /* frames after the vendor opened, and before it closes */

/* At this frame of a scene its next part is unpacked. */
#define SCENE_PART_FRAMES (pal_mode ? 80 : 96)
#define SCENE_FADE_OUT 12 /* the last frames of the scene */

/* Does this part of the game still run while the free camera of the debug menu is on? */
#define RUNS(part)                            \
    ((gDebugFreeCamLvl.run_flags & (part)) || \
     ((gDebugFreeCamLvl.run_flags & DEBUG_RUN_STEPS) && (*(s32 *)pad0_pressed & PAD_L3)))

/* One frame of the vendor: it opens, the player picks from the row of items, it closes, or the scene of a new item
   plays. The level goes on behind it in that scene, and while it opens and closes (but not while the vendor of the PDA
   opens). */
void update_vendor_menu(void) {
    Vec4 a;
    Vec4 b;
    f32 view[4][4];
    s32 step;
    s32 has_scene;
    s32 i;
    s32 j;
    s32 k;
    s32 frame;
    f32 pitch_speed;
    f32 roll;
    f32 yaw_speed;
    f32 yaw;
    Manip *door;
    CutsceneState *scene;
    CutsceneCameraKey *cam;
    f32 *rot;
    Moby *moby;
    Moby *actor;
    Vec4 *path;
    s32 part_end;
    u8 cut;

    switch (vendor_menu.step) {
        /* The level goes on. Opening: the picture gets lighter and the doors open. Closing: the menu ends, or the
           scene of the item that was bought starts. */
        case VENDOR_OPENING:
        case VENDOR_CLOSING:
            if (vendor_menu.is_portable == 0 || vendor_menu.step == VENDOR_CLOSING) {
                if (RUNS(DEBUG_RUN_MOBYS)) {
                    reset_frame_counters();
                }
                if (RUNS(DEBUG_RUN_MOBYS)) {
                    update_visible_resident_objects();
                    run_sound_updaters();
                }
                Profile_Mark(vendor_profile_mark_after_mobys, 3);
                if (RUNS(DEBUG_RUN_HERO)) {
                    coordinate_hero_frame_update();
                }
                Profile_Mark(vendor_profile_mark_after_hero, 7);
                if (RUNS(DEBUG_RUN_PARTS)) {
                    UpdateParts();
                }
                Profile_Mark(vendor_profile_mark_after_parts, 5);
            }
            step = vendor_menu.step;
            if (step == VENDOR_OPENING) {
                gFadeLvl -= 0.34f;
                if (gFadeLvl < 0.0f) {
                    gFadeLvl = 0.0f;
                }
                vendor_menu.timer++;
                if (vendor_menu.timer >= scale_ticks(FADE_AND_WAIT) || vendor_menu.is_portable != 0) {
                    gFadeLvl = 0.0f;
                    vendor_menu.draw_wanted = 1;
                    vendor_menu.step = VENDOR_OPEN;
                    vendor_menu.timer = 0;
                    MobyBlendAnimation(vendor_menu.moby, VENDOR_ANIM_OPEN, 0, 8);
                    vendor_menu.moby->anim_speed = 1.0f;
                    l00_vendor_opening_countdown_active = 1;
                    vendor_opening_countdown_frames = DOOR_DELAY;
                    Moby_PlaySound(VENDOR_SOUND_READY, 0, vendor_menu.moby);
                }
            } else if (step == VENDOR_CLOSING) {
                has_scene = 0;
                if (vendor_menu.is_portable == 0 && vendor_menu.bought_item >= 0) {
                    if (vendor_exit_cutscene_ids_by_item[vendor_menu.bought_item] >= 0) {
                        has_scene = 1;
                    }
                }
                vendor_menu.timer++;
                if (vendor_menu.timer >= scale_ticks(FADE_AND_WAIT) || vendor_menu.is_portable != 0) {
                    MobyBlendAnimation(vendor_menu.moby, VENDOR_ANIM_READY, 0, 8);
                    door = vendor_door_manipulators;
                    for (k = 0; k < VENDOR_DOORS; k++) {
                        if (door->attached == 1) {
                            DetachManipulator(vendor_menu.moby, door);
                        }
                        door++;
                    }
                    if (has_scene) {
                        start_vendor_exit_cutscene();
                    } else {
                        close_vendor_menu(0);
                        Moby_PlaySound(VENDOR_SOUND_CLOSE, 0, vendor_menu.moby);
                    }
                }
                update_hud_elements(1);
            }
            if (vendor_menu.timer <= scale_ticks(SCREENS_DARK_AFTER)) {
                add_late_draw_callback(draw_vendor_inset_quads, vendor_menu.moby);
            }
            if (vendor_menu.is_portable == 0) {
                set_camera_position(&vendor_menu.camera_pos);
                set_camera_rotation(&vendor_menu.camera_rot);
            }
            UpdateAllPointLights();
            if (RUNS(DEBUG_RUN_MOBYS)) {
                update_game_frame_and_idle_counters();
            }
            break;
        /* The level stands still. First what is on the screens, then the buttons, then opening and closing. */
        case VENDOR_OPEN:
            /* The file of the shopkeeper has come from the disc. */
            if (shopkeeper_active == 0 && *(s16 *)cd_read_active == 0 && shopkeeper_load_pending != 0) {
                decompress_and_relocate_vendor_moby_assets();
                vendor_menu.shopkeeper = (Moby *)vendor_menu.memory;
                InitMobyInstance(vendor_menu.shopkeeper, MOBY_CLASS_SHOPKEEPER);
                vendor_menu.shopkeeper->draw_dist = 64;
                vendor_menu.shopkeeper->rot.z = vendor_menu.moby->rot.z;
                moby_build_matrix(vendor_menu.shopkeeper);
                set_moby_light(vendor_menu.shopkeeper, VENDOR_AMBIENT, VENDOR_LIGHT, VENDOR_LIGHT, 0);
                shopkeeper_active = 1;
                shopkeeper_load_pending = 0;
                shopkeeper_react(VENDOR_EVENT_OPENED);
            }
            MobyAnimAdvance(vendor_menu.moby);
            moby_build_matrix(vendor_menu.moby);
            if (shopkeeper_active == 1) {
                transform_vector_by_basis(&vendor_menu.shopkeeper->pos, &shopkeeper_offset,
                                          &vendor_menu.moby->rot_row0);
                FastVecAdd(&vendor_menu.shopkeeper->pos, &vendor_menu.shopkeeper->pos, &vendor_menu.moby->pos);
                MobyAnimAdvance(vendor_menu.shopkeeper);
                moby_build_matrix(vendor_menu.shopkeeper);
                update_resident_dialogue_animation_state(vendor_menu.shopkeeper);
            }
            /* The bolts beside the two prices turn. */
            pitch_speed = BOLT_PITCH_SPEED;
            roll = BOLT_ROLL;
            transform_vector_by_basis(&MODEL(&vendor_menu, PRICE_BOLT).pos, &vendor_price_bolt_local_offset,
                                      &vendor_menu.moby->rot_row0);
            yaw_speed = BOLT_YAW_SPEED;
            FastVecAdd(&MODEL(&vendor_menu, PRICE_BOLT).pos, &MODEL(&vendor_menu, PRICE_BOLT).pos,
                       &vendor_menu.moby->pos);
            MODEL(&vendor_menu, PRICE_BOLT).rot.x =
                FastAddRots(MODEL(&vendor_menu, PRICE_BOLT).rot.x, scale_frames(pitch_speed));
            MODEL(&vendor_menu, PRICE_BOLT).rot.y = roll;
            MODEL(&vendor_menu, PRICE_BOLT).rot.z =
                FastAddRots(MODEL(&vendor_menu, PRICE_BOLT).rot.z, scale_frames(yaw_speed));
            moby_build_matrix(&MODEL(&vendor_menu, PRICE_BOLT));
            transform_vector_by_basis(&MODEL(&vendor_menu, BUY_BOLT).pos, &vendor_buy_bolt_local_offset,
                                      &vendor_menu.moby->rot_row0);
            FastVecAdd(&MODEL(&vendor_menu, BUY_BOLT).pos, &MODEL(&vendor_menu, BUY_BOLT).pos, &vendor_menu.moby->pos);
            MODEL(&vendor_menu, BUY_BOLT).rot.x =
                FastAddRots(MODEL(&vendor_menu, BUY_BOLT).rot.x, scale_frames(pitch_speed));
            MODEL(&vendor_menu, BUY_BOLT).rot.y = roll;
            MODEL(&vendor_menu, BUY_BOLT).rot.z =
                FastAddRots(MODEL(&vendor_menu, BUY_BOLT).rot.z, scale_frames(yaw_speed));
            moby_build_matrix(&MODEL(&vendor_menu, BUY_BOLT));
            vendor_item_spin_angle = FastAddRots(vendor_item_spin_angle, scale_frames(yaw_speed));
            /* The item on its screen. */
            MobyAnimAdvance(&MODEL(&vendor_menu, ITEM));
            if (!MODEL(&vendor_menu, ITEM).next_seq && (MODEL(&vendor_menu, ITEM).anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(&MODEL(&vendor_menu, ITEM), 1, 0, 8);
            }
            moby_build_matrix(&MODEL(&vendor_menu, ITEM));
            /* The two holograms turn, and go up and down a little. First the ammo, then the item itself. */
            b.q = 0;
            b.f[2] = FastSin(vendor_item_spin_angle) / 20.0f;
            a.q = b.q;
            FastVecAdd(&a, &vendor_item_display_local_offset, &a);
            FastVecAdd(&a, &a, &vendor_ammo_hologram_placement[SELECTED.item].offset);
            transform_vector_by_basis(&MODEL(&vendor_menu, AMMO_HOLOGRAM).pos, &a, &vendor_menu.moby->rot_row0);
            FastVecAdd(&MODEL(&vendor_menu, AMMO_HOLOGRAM).pos, &MODEL(&vendor_menu, AMMO_HOLOGRAM).pos,
                       &vendor_menu.moby->pos);
            MODEL(&vendor_menu, AMMO_HOLOGRAM).rot.x = vendor_ammo_hologram_placement[SELECTED.item].rot.f[0];
            MODEL(&vendor_menu, AMMO_HOLOGRAM).rot.y = vendor_ammo_hologram_placement[SELECTED.item].rot.f[1];
            MODEL(&vendor_menu, AMMO_HOLOGRAM).rot.z = vendor_item_spin_angle;
            moby_build_matrix(&MODEL(&vendor_menu, AMMO_HOLOGRAM));
            b.q = 0;
            b.f[2] = FastSin(vendor_item_spin_angle) / 20.0f;
            a.q = b.q;
            FastVecAdd(&a, &vendor_item_display_local_offset, &a);
            FastVecAdd(&a, &a, &vendor_item_hologram_placement[SELECTED.item].offset);
            transform_vector_by_basis(&MODEL(&vendor_menu, ITEM_HOLOGRAM).pos, &a, &vendor_menu.moby->rot_row0);
            FastVecAdd(&MODEL(&vendor_menu, ITEM_HOLOGRAM).pos, &MODEL(&vendor_menu, ITEM_HOLOGRAM).pos,
                       &vendor_menu.moby->pos);
            MODEL(&vendor_menu, ITEM_HOLOGRAM).rot.x = vendor_item_hologram_placement[SELECTED.item].rot.f[0];
            MODEL(&vendor_menu, ITEM_HOLOGRAM).rot.y = vendor_item_hologram_placement[SELECTED.item].rot.f[1];
            MODEL(&vendor_menu, ITEM_HOLOGRAM).rot.z = vendor_item_spin_angle;
            MobyAnimAdvance(&MODEL(&vendor_menu, ITEM_HOLOGRAM));
            if (!MODEL(&vendor_menu, ITEM_HOLOGRAM).next_seq &&
                (MODEL(&vendor_menu, ITEM_HOLOGRAM).anim_flags & MOBY_ANIM_LOOPED)) {
                MobyBlendAnimation(&MODEL(&vendor_menu, ITEM_HOLOGRAM), 1, 0, 8);
            }
            moby_build_matrix(&MODEL(&vendor_menu, ITEM_HOLOGRAM));
            b.f[0] = vendor_item_hologram_placement[SELECTED.item].center.f[0];
            b.f[1] = vendor_item_hologram_placement[SELECTED.item].center.f[1];
            b.f[2] = vendor_item_hologram_placement[SELECTED.item].center.f[2];
            euler_rotation_basis(&MODEL(&vendor_menu, ITEM_HOLOGRAM).rot_row0, &MODEL(&vendor_menu, ITEM_HOLOGRAM).rot);
            transform_vector_by_basis(&b, &b, &MODEL(&vendor_menu, ITEM_HOLOGRAM).rot_row0);
            FastVecAdd(&MODEL(&vendor_menu, ITEM_HOLOGRAM).pos, &MODEL(&vendor_menu, ITEM_HOLOGRAM).pos, &b);
            vendor_menu.timer++;
            /* Left and Right. A short row has two ends. A long one goes round, and it cannot be more than two items
               behind the player (row_scroll). */
            if (vendor_menu.buy_step == VENDOR_BUY_NONE && l00_vendor_close_pending == 0) {
                if (vendor_menu.row_count <= VENDOR_ROW_FITS) {
                    if (PRESSED(PAD_RIGHT)) {
                        if (vendor_menu.selected < vendor_menu.row_count - 1) {
                            vendor_selection_changed = 1;
                            shopkeeper_react(VENDOR_EVENT_OTHER_ITEM);
                            vendor_menu.selected++;
                            Moby_PlaySound(VENDOR_SOUND_MOVE, 0, vendor_menu.moby);
                            set_scrolling_status_message(msg_string(vendor_item_info[SELECTED.item].text_id));
                            if (vendor_menu.ammo_hud != -1) {
                                set_hud_element_flags(vendor_menu.ammo_hud, 0);
                            }
                            vendor_menu.ammo_hud = -1;
                            if (SELECTED.is_ammo == 1) {
                                SHOW_AMMO_OF_SELECTED();
                            }
                        }
                    }
                    if (PRESSED(PAD_LEFT)) {
                        if (vendor_menu.selected > 0) {
                            vendor_selection_changed = 1;
                            shopkeeper_react(VENDOR_EVENT_OTHER_ITEM);
                            vendor_menu.selected--;
                            Moby_PlaySound(VENDOR_SOUND_MOVE, 0, vendor_menu.moby);
                            set_scrolling_status_message(msg_string(vendor_item_info[SELECTED.item].text_id));
                            if (vendor_menu.ammo_hud != -1) {
                                set_hud_element_flags(vendor_menu.ammo_hud, 0);
                            }
                            vendor_menu.ammo_hud = -1;
                            if (SELECTED.is_ammo == 1) {
                                SHOW_AMMO_OF_SELECTED();
                            }
                        }
                    }
                } else {
                    if (PRESSED(PAD_RIGHT)) {
                        if (vendor_menu.row_scroll <= VENDOR_ITEM_WIDTH) {
                            vendor_selection_changed = 1;
                            vendor_menu.row_scroll += VENDOR_ITEM_WIDTH;
                            Moby_PlaySound(VENDOR_SOUND_MOVE, 0, vendor_menu.moby);
                            shopkeeper_react(VENDOR_EVENT_OTHER_ITEM);
                            if (vendor_menu.selected < vendor_menu.row_count - 1) {
                                vendor_menu.selected++;
                            } else {
                                vendor_menu.selected = 0;
                            }
                            set_scrolling_status_message(msg_string(vendor_item_info[SELECTED.item].text_id));
                            if (vendor_menu.ammo_hud != -1) {
                                set_hud_element_flags(vendor_menu.ammo_hud, 0);
                            }
                            vendor_menu.ammo_hud = -1;
                            if (SELECTED.is_ammo == 1) {
                                SHOW_AMMO_OF_SELECTED();
                            }
                        }
                    }
                    if (PRESSED(PAD_LEFT)) {
                        if (vendor_menu.row_scroll >= -VENDOR_ITEM_WIDTH) {
                            vendor_selection_changed = 1;
                            vendor_menu.row_scroll -= VENDOR_ITEM_WIDTH;
                            Moby_PlaySound(VENDOR_SOUND_MOVE, 0, vendor_menu.moby);
                            shopkeeper_react(VENDOR_EVENT_OTHER_ITEM);
                            if (vendor_menu.selected > 0) {
                                vendor_menu.selected--;
                            } else {
                                vendor_menu.selected = vendor_menu.row_count - 1;
                            }
                            set_scrolling_status_message(msg_string(vendor_item_info[SELECTED.item].text_id));
                            if (vendor_menu.ammo_hud != -1) {
                                set_hud_element_flags(vendor_menu.ammo_hud, 0);
                            }
                            vendor_menu.ammo_hud = -1;
                            if (SELECTED.is_ammo == 1) {
                                SHOW_AMMO_OF_SELECTED();
                            }
                        }
                    }
                }
                /* Cross starts to buy, Triangle closes the vendor. Then update_vendor_purchase goes on with what was
                   started. */
                if (PRESSED(PAD_YES) && SELECTED.locked == 0) {
                    vendor_menu.buy_step = VENDOR_BUY_START;
                    Moby_PlaySound(VENDOR_SOUND_ANSWER, 0, vendor_menu.moby);
                }
                if ((g_controller_state.pressed_unmasked & PAD_TRIANGLE) && shopkeeper_load_pending == 0) {
                    vendor_close_delay_frames_remaining = DOOR_DELAY;
                    l00_vendor_close_pending = 1;
                    Moby_PlaySound(VENDOR_SOUND_EXIT, 0, vendor_menu.moby);
                }
            }
            update_vendor_purchase();
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
            vendor_buttons_before = g_controller_state.pressed_unmasked;
#endif
            /* The doors need DOOR_DELAY frames, to open and to close. When they are shut, the camera and the memory
               of the level come back. */
            if (l00_vendor_opening_countdown_active == 1) {
                if (vendor_opening_countdown_frames == 0) {
                    l00_vendor_opening_countdown_active = 0;
                } else {
                    vendor_opening_countdown_frames--;
                }
            }
            if (l00_vendor_close_pending == 1) {
                if (--vendor_close_delay_frames_remaining == 0) {
                    skip_frame = 1;
                    select_level_vu_chain();
                    MobyBlendAnimation(vendor_menu.moby, VENDOR_ANIM_CLOSES, 9, 8);
                    vendor_menu.moby->anim_speed = frame_scale * -0.5f;
                    if (vendor_menu.is_portable != 0) {
                        qcopy(&gCameraLvl.rot, &vendor_menu.camera_rot);
                    }
                    {
                        Vec4 *matrix = gCameraLvl.matrix;
                        matrix[0].q = vendor_saved_camera_basis[0].q;
                        matrix[1].q = vendor_saved_camera_basis[1].q;
                        matrix[2].q = vendor_saved_camera_basis[2].q;
                    }
                    vendor_menu.step = VENDOR_CLOSING;
                    vendor_menu.draw_ready = 0;
                    vendor_menu.timer = 0;
                    /* The class of the item in the hand of the hero comes back; the vendor used its memory. */
                    if (g_hero.items[0].moby != 0) {
                        select_world_object_resource_tables(g_hero.items[0].moby->oclass, -1);
                        g_hero.items[0].moby->pclass = moby_class_headers[g_hero.items[0].moby->class_slot];
                        update_moby_animation_state(g_hero.items[0].moby);
                    }
                }
            } else if (vendor_selection_changed != 0) {
                initialize_vendor_selected_item_mobys();
            }
            update_hud_elements(1);
            break;
        /* The scene of a new item. The level goes on, and the picture is dark at the end. */
        case VENDOR_GIVES_ITEM:
            reset_frame_counters();
            update_visible_resident_objects();
            run_sound_updaters();
            coordinate_hero_frame_update();
            UpdateParts();
            cutscene_state.camera_frame++;
            cutscene_state.frame++;
            if (cutscene_state.length - SCENE_FADE_OUT < cutscene_state.frame) {
                gFadeLvl += 0.1f;
                if (gFadeLvl > 1.0f) {
                    gFadeLvl = 1.0f;
                }
            } else {
                gFadeLvl -= 0.125f;
                if (gFadeLvl < 0.0f) {
                    gFadeLvl = 0.0f;
                }
            }
            scene = &cutscene_state;
            if (scene->frame >= scene->length) {
                gFadeLvl = 0.0f;
                select_level_vu_chain();
                render_view_tan_half_fov = FULL_FOV_TAN_HALF;
                UpdateViewContext();
                /* The actors go, and each class loses the animation of the scene, its last one. */
                for (j = 0; j < cutscene_state.moby_count; j++) {
                    actor = cutscene_state.mobys[j];
                    if (actor != 0) {
                        actor->pclass->seq_count--;
                        actor->pclass->seqs[actor->pclass->seq_count] = 0;
                        DeleteMoby(actor);
                    }
                }
                if (vendor_menu.giver != 0) {
                    restore_hero_after_vendor_exit_cutscene();
                } else {
                    close_vendor_menu(1);
                }
                break;
            }
            part_end = SCENE_PART_FRAMES;
            if (scene->camera_frame >= part_end) {
                scene->chunk++;
                parse_space_scene_chunk(scene->chunk);
            }
            /* The camera of the scene, in the axes of the vendor. Its three axes are the turned axes -z, -x and y. */
            cam = &scene->camera_path[scene->camera_frame];
            rot = cam->rot;
            cut = cam->cut;
            render_view_tan_half_fov = rot[3];
            UpdateViewContext();
            qcopy(gCameraLvl.pos.f, cam);
            transform_vector_by_basis(gCameraLvl.pos.f, gCameraLvl.pos.f, vendor_menu.scene_axes);
            FastVecAdd(gCameraLvl.pos.f, gCameraLvl.pos.f, &vendor_menu.scene_pos);
            yaw = FastAddRots(rot[2], vendor_menu.scene_rot.f[2]);
            sceVu0UnitMatrix(view);
            sceVu0RotMatrixX(view, view, rot[0]);
            sceVu0RotMatrixY(view, view, rot[1]);
            sceVu0RotMatrixZ(view, view, yaw);
            gCameraLvl.matrix[0].f[0] = -view[2][0];
            gCameraLvl.matrix[1].f[0] = -view[0][0];
            gCameraLvl.matrix[2].f[0] = view[1][0];
            gCameraLvl.matrix[0].f[1] = -view[2][1];
            gCameraLvl.matrix[1].f[1] = -view[0][1];
            gCameraLvl.matrix[2].f[1] = view[1][1];
            gCameraLvl.matrix[0].f[2] = -view[2][2];
            gCameraLvl.matrix[1].f[2] = -view[0][2];
            gCameraLvl.matrix[2].f[2] = view[1][2];
            /* The animations have one frame for two frames of the game; between them the pose is mixed, but not at a
               cut of the camera. */
            for (i = 0; i < cutscene_state.moby_count; i++) {
                moby = cutscene_state.mobys[i];
                frame = cutscene_state.camera_frame >> 1;
                moby->next_frame = frame + 1;
                moby->frame = frame;
                update_moby_animation_state(moby);
                moby->anim_time = IntToFloat(cutscene_state.camera_frame & 1) * 0.5f;
                if (cut && (cutscene_state.camera_frame & 1)) {
                    moby->anim_time = 1.0f;
                }
                path = (Vec4 *)moby->pvars;
                FastVecScale(&a, &path[moby->frame], 1.0f - moby->anim_time);
                FastVecScale(&b, &path[moby->next_frame], moby->anim_time);
                FastVecAdd(&moby->pos, &a, &b);
                transform_vector_by_basis(&moby->pos, &moby->pos, vendor_menu.scene_axes);
                FastVecAdd(&moby->pos, &moby->pos, &vendor_menu.scene_pos);
                moby->rot.z = vendor_menu.scene_rot.f[2];
                moby->bounds_frame = 255;
                moby_build_matrix(moby);
                if (moby->shadow_range) {
                    update_moby_shadow_range(moby);
                }
                if (moby->oclass == MOBY_CLASS_RATCHET) {
                    HeroAttachManipulators(moby);
                }
            }
            UpdateAllPointLights();
            update_game_frame_and_idle_counters();
            break;
    }
    sound_update();
}
