/* Shared code following stream: the answers of the sound driver about music, the talks with mobys, and the buttons that
   were pressed in the last half second. Starts at 0x002670E0 (was stream_002670E0.c). */
#include "common.h"
#include "structs/records.h"
#include "include_asm.h"
#include "structs/pad.h"
#include "structs/hero.h"
#include "game/audio/stream.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "data/shared_levels.h"
#include "game/ui/hud.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "enums/hero_state.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/music.h"
#include "structs/dialog.h"
#include "structs/map.h"
#include "enums/level.h"
#include "enums/game_mode.h"
extern char gSpecialItems[];
extern Hero g_hero;
extern int pad0_pressed;

extern short music_flagged_track_started NOT_SDA; /* a piece that leads to other music plays now */

/* The answers of the sound driver, as in src/game/audio/stream.c. */

/* The piece that leads to the next music track plays (music_transition_start_callback). */
void Stream_SetSlotValue(int stream, long arg) {
    struct MusicStreamChannel *channel = (struct MusicStreamChannel *)arg;

    if (channel == 0) {
        return;
    }
    channel->handle = stream;
    if (stream != 0) {
        if (channel->state == STREAM_STARTING) {
            channel->state = STREAM_PLAYING;
            if (channel->crossfade_enabled != 0) {
                music_flagged_track_started = 1;
            }
        }
    } else {
        channel->state = STREAM_NONE;
    }
}

/* Marks the channel as free. */
void stream_slot_clear_state(void *unused, struct MusicStreamChannel *channel) {
    /* FAKEMATCH: volatile on an ordinary variable forces a load or store order. */
    *(volatile s16 *)&channel->state = STREAM_NONE; /* KEPT: volatile, as retail does not use the delay slot */
}

/* The main part of a music track is behind its start (music_primary_replace_callback). */
void stream_slot_wake_waiting(int stream, long arg) {
    struct MusicStreamChannel *channel = (struct MusicStreamChannel *)arg;

    if (channel == 0) {
        return;
    }
    if (stream < 0) {
        channel->handle = stream;
    }
    if (stream != 0) {
        if (channel->state == STREAM_TO_BODY) {
            channel->state = STREAM_PLAYING;
            if (channel->crossfade_enabled != 0) {
                music_flagged_track_started = 1;
            }
        }
    } else {
        channel->state = STREAM_NONE;
    }
}

/* The start of a music track plays (music_primary_start_callback). */
void func_L00_00267188(int stream, long arg) {
    struct MusicStreamChannel *channel = (struct MusicStreamChannel *)arg;

    if (channel == 0) {
        return;
    }
    channel->handle = stream;
    if (stream != 0) {
        if (channel->state == STREAM_STARTING) {
            channel->state = STREAM_IN_START;
        }
    } else {
        channel->state = STREAM_NONE;
    }
}

extern int cinematic_mode MACRO_ADDR;
extern SceneTrigger active_scene_trigger;
extern VendorItemPrice item_price_table[];
extern int gBolts MACRO_ADDR;

extern int bolt_hud_item SDATA(bolt_hud_item);
extern s32 DialogRequest_Init(Moby *, DialogState *);
extern s32 level_frame_counter MACRO_ADDR;
extern MapPoint level_object_states[];
extern char race_gates_base[];

#define DIALOG_HERO_MAX_TURN 1.5700000524520874f /* DEG(90): the hero must look at the moby */

/* Each frame for a moby with something to say: shows its text while the hero is near and they look at each other, and
   starts the talk on the triangle button. Returns 1 when the talk started. */
int Npc_TryStartDialog(Moby *moby, DialogState *dialog) {
    extern float fast_vec_dist(void *, void *);
    extern s32 get_dialogue_entry(Moby *);
    struct Hero *hero = &g_hero;
    SceneTrigger *trigger;
    DialogStep *step;
    SceneTrigger *scene_trigger;
    int scene;
    float angle, distance;
    int point, hud_item;
    MapPoint *points;
    int *point_state;
    if (hero->state.current == HERO_STATE_VISIBOMB || hero->health.hp == 0)
        return 0;
    if (dialog->is_set_up == 0)
        DialogRequest_Init(moby, dialog);
    if (cinematic_mode != GAME_MODE_PLAY)
        return 0;
    if (dialog == 0)
        return 0;
    if (dialog->step == -1)
        return 0;
    if (dialog->starts_itself == 255)
        return 0;
    distance = fast_vec_dist(&moby->pos, &hero->motion.pos);
    angle = dialog->range;
    angle = angle + angle;
    if (angle < distance)
        return 0;
    if (dialog->starts_itself == 0) {
        angle = fast_atan2(hero->motion.pos.f[0] - moby->pos.x, hero->motion.pos.f[1] - moby->pos.y);
        angle = FastDiffRots(angle, moby->rot.z);
        if (dialog->range < angle)
            return 0;
        angle = fast_atan2(moby->pos.x - hero->motion.pos.f[0], moby->pos.y - hero->motion.pos.f[1]);
        angle = FastDiffRots(angle, hero->motion.rot.f[2]);
        if (DIALOG_HERO_MAX_TURN < angle)
            return 0;
    }
    process_menu_entry(moby, dialog, 0);
    trigger = &active_scene_trigger;
    if (level_frame_counter < trigger->wait_until)
        return 0;
    if (dialog->starts_itself != 0 || (pad0_pressed & PAD_TRIANGLE) != 0) {
        point = get_dialogue_entry(moby);
        points = (MapPoint *)VIA_BASE(level_object_states);
        point_state = &points->state;
        point_state += point * (sizeof(MapPoint) / sizeof(s32));
        if (*point_state == 0)
            *point_state = 1;
        trigger->moby = moby;
        trigger->dialog = dialog;
        step = &dialog->steps[dialog->step];
        if (step->flags & DIALOG_TAKES_NEED) {
            if (step->need == DIALOG_NEEDS_PRICE)
                gBolts = gBolts - item_price_table[step->need_item].price;
            else if (step->need == DIALOG_NEEDS_SPECIAL_ITEM) {
                gSpecialItems[step->need_item] = 0;
            }
        }
        if (step->scene == -1) {
            process_menu_entry(moby, dialog, 1);
            return 1;
        }
        scene_trigger = &active_scene_trigger;
        scene_trigger->moby = moby;
        scene_trigger->dialog = dialog;
        if ((u16)step->scene & DIALOG_SCENE_IS_MOVIE) {
            PlayMovieEntryIfIdle((s16)((u16)step->scene ^ DIALOG_SCENE_IS_MOVIE));
            return 1;
        }
        remove_hud_item(bolt_hud_item);
        scene = step->scene;
        bolt_hud_item = -1;
        start_scene(scene);
        return 1;
    }
    if (hud_keep_visible(bolt_hud_item, 10)) {
        bolt_hud_item = show_hud_element(HUD_SLOT_TEXT, 0, (void *)init_hud_counter_short,
                                         (void *)DefaultVtbl_DeleteMoby, (void *)draw_text_hud, 0, 0);
    }
    {
        /* Show the bolts of the player when the step costs some. */
        DialogStep *now = &dialog->steps[dialog->step];
        if (now->need == DIALOG_NEEDS_PRICE || now->need == DIALOG_NEEDS_GOLDEN_WEAPON) {
            hud_item = show_hud_element(HUD_SLOT_BOLTS, HUD_ICON_BOLTS, (void *)init_bolt_hud, (void *)update_bolt_hud,
                                        (void *)draw_bolt_hud, &gBolts, 9999999);
            hud_keep_visible(hud_item, scale_ticks(60));
        }
    }
    return 0;
}

extern s32 g_current_level_index MACRO_ADDR;

/* Finds the place of MOBY in dialogue_entry_ids, among those of the level. Returns -1 when it has nothing to say.
   KEPT: the callers pass one argument, the definition takes two. */
s32 get_dialogue_entry(s32 moby, s32 unused) {
    s32 level = g_current_level_index;
    s32 first;
    s32 end;
    s32 i;
    if ((u32)level >= LEVEL_COUNT) {
        return 0;
    }
    first = dialogue_entry_level_starts[level];
    end = dialogue_entry_level_starts[level + 1];
    for (i = first; i < end; i++) {
        if (dialogue_entry_ids[i] == moby) {
            return i;
        }
    }
    return -1;
}

INCLUDE_ASM("asm/overlays", func_L00_0026763C);
extern int get_dialogue_entry(int, int);

/* Stores the state of the mission place that belongs to a moby that talks. Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/audio_streaming_00266298.c, FUN_L00_00266858. */
void set_moby_dialogue_record_value(int moby, int state) {
    int point = get_dialogue_entry(moby, state);
    if (point != -1) {
        level_object_states[point].state = state;
    }
}

extern DialogStep *l00_moby_dialogue_entry_lists[];
extern s32 get_dialogue_entry_r(void *) __asm__("func_L00_00267618");

/* Sets up the talk with MOBY: at its first step, or behind it when the hero has been there already. Returns its place
   in the list of talks, or -1 when it has nothing to say.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/audio_streaming_00266298.c, FUN_L00_002668a0. */
s32 DialogRequest_Init(Moby *moby, DialogState *dialog) {
    s32 i;
    unsigned long flags;
    DialogStep *steps;

    i = get_dialogue_entry_r(moby);
    if (i == -1) {
        return -1;
    }
    if (l00_moby_dialogue_entry_lists[i] == 0) {
        return -1;
    }
    dialog->is_set_up = 1;
    dialog->step_since = level_frame_counter;
    dialog->last_step = -1;
    dialog->step = 0;
    steps = l00_moby_dialogue_entry_lists[i];
    dialog->steps = steps;
    if (level_object_states[i].state != 0 && steps->need == DIALOG_NEEDS_NOTHING) {
        dialog->step = steps->after;
    }
    /* KEPT: the place of the flags as a variable of its own */
    dialog->starts_itself = ((u8 *)dialog->steps)[dialog->step * 28 + (flags = 16)] & DIALOG_STARTS_ITSELF;
    return i;
}

extern PadState g_controller_state;

#define PAD_HISTORY_FRAMES 30

/* Looks whether one of BUTTONS was pressed in the last FRAMES frames. Returns which, and in *AGO how many frames
   ago. */
int pad_pressed_within(int buttons, int frames, int *ago) {
    int known = g_controller_state.hist_count;
    int i;
    if (known >= frames)
        known = frames;
    for (i = 1; i < known + 1; i++) {
        int k = (g_controller_state.hist_idx - i + PAD_HISTORY_FRAMES) % PAD_HISTORY_FRAMES;
        if (((u32 *)&g_controller_state.hist_btn)[k] & buttons) {
            if (ago)
                *ago = i - 1;
            return ((u32 *)&g_controller_state.hist_btn)[k] & buttons;
        }
    }
    return 0;
}

INCLUDE_ASM("asm/overlays", func_L00_00267C34);
extern int pad_pressed_within(int, int, int *);

/* Were both buttons pressed in the last FRAMES frames, less than APART frames from each other? */
int check_pad_press_separation(int button, int other_button, int frames, int apart) {
    int ago[2];
    int both = 0;
    if (pad_pressed_within(button, frames, &ago[0])) {
        if (pad_pressed_within(other_button, frames, &ago[1])) {
            both = subtract_integer_with_clamp(ago[0] - ago[1]) < apart;
        }
    }
    return both;
}

/* How far the stick was pushed FRAMES frames ago, or as far back as is known.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/input/pad/pad_pressed_within.c, FUN_L00_00266e80. */
f32 read_pad_float_history(s32 frames) {
    if (g_controller_state.hist_count < frames)
        frames = g_controller_state.hist_count;
    return g_controller_state
        .hist_mag[(g_controller_state.hist_idx - frames + PAD_HISTORY_FRAMES) % PAD_HISTORY_FRAMES];
}
INCLUDE_ASM("asm/overlays", func_L00_00267D08);
