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

extern short music_crossfade_state NOT_SDA; /* cd_read_state.crossfade_state */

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
                music_crossfade_state = CROSSFADE_BRIDGE_STARTS;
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
                music_crossfade_state = CROSSFADE_BRIDGE_STARTS;
            }
        }
    } else {
        channel->state = STREAM_NONE;
    }
}

/* The start of a music track plays (music_primary_start_callback). */
void music_primary_start_callback_level(int stream, long arg) {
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

extern int level_game_mode MACRO_ADDR;
extern SceneTrigger active_scene_trigger;
extern VendorItemPrice item_price_table[];
extern int gBolts MACRO_ADDR;

extern int dialog_text_hud_item SDATA(dialog_text_hud_item); /* the element with the text, not the bolts; -1 none */
extern s32 DialogRequest_Init(Moby *, DialogState *);
extern s32 level_frame_count MACRO_ADDR;
extern MapPoint global_map_points[];
extern char items_acquired_from_21[];

#define DIALOG_NEVER_STARTS 255 /* DialogState.starts_itself */
#define DIALOG_HERO_MAX_TURN 1.5700000524520874f /* DEG(90): the hero must look at the moby */
#define DIALOG_TEXT_FRAMES 10
#define BOLTS_MAX 9999999

/* A moby with something to say calls this in each frame. It shows the text of the step while
   the hero is near and they look at each other, and Triangle starts the talk: a scene, a movie, or only the next step.
   Some talks start without the button. Returns 1 when the talk started. */
int Npc_TryStartDialog(Moby *moby, DialogState *dialog) {
    extern float fast_vec_dist(void *, void *);
    extern s32 get_moby_map_point(Moby *);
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
    /* BUG: dialog is used here and only later tested for 0 */
    if (dialog->is_set_up == 0)
        DialogRequest_Init(moby, dialog);
    if (level_game_mode != GAME_MODE_PLAY)
        return 0;
    if (dialog == 0)
        return 0;
    if (dialog->step == -1)
        return 0;
    if (dialog->starts_itself == DIALOG_NEVER_STARTS)
        return 0;
    /* Near enough: twice the range. The same number is below the biggest angle, in radians, that the moby may look
       away. KEPT: angle holds it, for the registers. */
    distance = fast_vec_dist(&moby->pos, &hero->motion.pos);
    angle = dialog->range;
    angle = angle + angle;
    if (angle < distance)
        return 0;
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
    show_dialog_step(moby, dialog, 0); /* here the text shows even when they do not look at each other */
#endif
    /* the moby looks to the hero, and the hero to the moby */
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
#if !defined(VERSION_US) && !defined(VERSION_PAL_V1)
    show_dialog_step(moby, dialog, 0); /* the text, and another step when the hero has what this one asks for */
#endif
    trigger = &active_scene_trigger;
    if (level_frame_count < trigger->wait_until)
        return 0;
    if (dialog->starts_itself != 0 || (pad0_pressed & PAD_TRIANGLE) != 0) {
        /* the place of the talk is known from now on */
        point = get_moby_map_point(moby);
        points = (MapPoint *)VIA_BASE(global_map_points);
        point_state = &points->state;
        point_state += point * (sizeof(MapPoint) / sizeof(s32));
        if (*point_state == 0)
            *point_state = 1;
        /* after the scene the talk goes on from here */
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
            show_dialog_step(moby, dialog, 1);
            return 1;
        }
        scene_trigger = &active_scene_trigger;
        scene_trigger->moby = moby;
        scene_trigger->dialog = dialog;
        if ((u16)step->scene & DIALOG_SCENE_IS_MOVIE) {
            PlayMovieEntryIfIdle((s16)((u16)step->scene ^ DIALOG_SCENE_IS_MOVIE));
            return 1;
        }
        remove_hud_item(dialog_text_hud_item);
        scene = step->scene;
        dialog_text_hud_item = -1;
        start_scene(scene);
        return 1;
    }
    /* the element with the text; it goes when it is not kept for 10 frames */
    if (hud_keep_visible(dialog_text_hud_item, DIALOG_TEXT_FRAMES)) {
        dialog_text_hud_item = show_hud_element(HUD_SLOT_TEXT, 0, (void *)init_hud_counter_short,
                                                (void *)update_text_hud, (void *)draw_text_hud, 0, 0);
    }
    {
        /* Show the bolts of the player when the step costs some. */
        DialogStep *now = &dialog->steps[dialog->step];
        if (now->need == DIALOG_NEEDS_PRICE || now->need == DIALOG_NEEDS_GOLDEN_WEAPON) {
            hud_item = show_hud_element(HUD_SLOT_BOLTS, HUD_ICON_BOLTS, (void *)init_bolt_hud, (void *)update_bolt_hud,
                                        (void *)draw_bolt_hud, &gBolts, BOLTS_MAX);
            hud_keep_visible(hud_item, scale_ticks(60));
        }
    }
    return 0;
}

extern s32 g_current_level_index MACRO_ADDR;

/* Finds the place of a moby in level_point_mobys, among those of the level. That is its row of
   global_map_points and, if it talks, of l00_moby_dialogue_entry_lists. Returns -1 when it is not there, and 0 when
   the number of the level is out of range. KEPT: the callers pass one argument, the definition takes two. */
s32 get_moby_map_point(s32 moby, s32 unused) {
    s32 level = g_current_level_index;
    s32 first;
    s32 end;
    s32 i;
    if ((u32)level >= LEVEL_COUNT) {
        return 0;
    }
    first = level_point_starts[level];
    end = level_point_starts[level + 1];
    for (i = first; i < end; i++) {
        if (level_point_mobys[i] == moby) {
            return i;
        }
    }
    return -1;
}

/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L00_0026763C);
extern int get_moby_map_point(int, int);

/* Stores the state of the row of global_map_points that belongs to a moby, if it has one.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/audio_streaming_00266298.c, FUN_L00_00266858. */
void set_moby_map_point_state(int moby, int state) {
    int point = get_moby_map_point(moby, state);
    if (point != -1) {
        global_map_points[point].state = state;
    }
}

extern DialogStep *l00_moby_dialogue_entry_lists[];
extern s32 get_moby_map_point_r(void *) __asm__("func_L00_00267618");

/* Sets up the talk with a moby: at its first step, or behind it when the hero has been there already. Returns its place
   in the list of talks, or -1 when it has nothing to say.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/audio_streaming_00266298.c, FUN_L00_002668a0. */
s32 DialogRequest_Init(Moby *moby, DialogState *dialog) {
    s32 i;
    unsigned long flags;
    DialogStep *steps;

    i = get_moby_map_point_r(moby);
    if (i == -1) {
        return -1;
    }
    if (l00_moby_dialogue_entry_lists[i] == 0) {
        return -1;
    }
    dialog->is_set_up = 1;
    dialog->step_since = level_frame_count;
    dialog->last_step = -1;
    dialog->step = 0;
    steps = l00_moby_dialogue_entry_lists[i];
    dialog->steps = steps;
    if (global_map_points[i].state != 0 && steps->need == DIALOG_NEEDS_NOTHING) {
        dialog->step = steps->after;
    }
    /* dialog->steps[dialog->step].flags. KEPT: how far the flags are in the step as a variable of its own. */
    dialog->starts_itself =
        ((u8 *)dialog->steps)[dialog->step * (s32)sizeof(DialogStep) + (flags = 16)] & DIALOG_STARTS_ITSELF;
    return i;
}

extern PadState g_controller_state;

/* Looks whether one of the buttons was pressed in the last `frames` frames. Returns which, and in *ago how many frames
   ago. */
int pad_pressed_within(int buttons, int frames, int *ago) {
    int known = g_controller_state.hist_count;
    int i;
    if (known >= frames)
        known = frames;
    for (i = 1; i < known + 1; i++) {
        int k = (g_controller_state.hist_idx - i + PAD_HISTORY) % PAD_HISTORY;
        if (((u32 *)&g_controller_state.hist_btn)[k] & buttons) {
            if (ago)
                *ago = i - 1;
            return ((u32 *)&g_controller_state.hist_btn)[k] & buttons;
        }
    }
    return 0;
}

/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L00_00267C34);
extern int pad_pressed_within(int, int, int *);

/* Were both buttons pressed in the last `frames` frames, less than `apart` frames from each other? */
int check_pad_press_separation(int button, int other_button, int frames, int apart) {
    int ago[2];
    int both = 0;
    if (pad_pressed_within(button, frames, &ago[0])) {
        if (pad_pressed_within(other_button, frames, &ago[1])) {
            both = absolute_int(ago[0] - ago[1]) < apart;
        }
    }
    return both;
}

/* How far the stick was pushed: 1 is this frame, 2 the one before, or as far back as is known.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/input/pad/pad_pressed_within.c, FUN_L00_00266e80. */
f32 read_pad_float_history(s32 frames) {
    if (g_controller_state.hist_count < frames)
        frames = g_controller_state.hist_count;
    return g_controller_state.hist_mag[(g_controller_state.hist_idx - frames + PAD_HISTORY) % PAD_HISTORY];
}
/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L00_00267D08);
