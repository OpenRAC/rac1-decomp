/*
 * The answers of the sound driver to music.c, and reads from the disc that the music does not stop for.
 *
 * Then two things that have nothing to do with sound: the steps of a talk with somebody (show_dialog_step), and
 * opening the controller port.
 *
 * stream.cpp in the original source; text 0x217588-0x217F68. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "structs/pad.h"
#include "structs/music.h"
#include "structs/dialog.h"
#include "structs/disc.h"
#include "core/sound/989snd.h"
#include "game/moby/mobyutil.h"
#include "game/ui/hud.h"
#include "asm_functions/executable.h"
#include "game/system/stub.h"
#include "game/audio/music.h"
#include "game/ui/help.h"
#include "core/libc/sprintf.h"
#include "core/gs/put_draw_env.h"
#include "core/cdvd/read.h"
#include "core/mc/memory_card.h"
#include "core/libc/find_substring.h"

extern struct MusicStreamState cd_read_state;

/* Stops the read from the disc that goes on. music_Update waits until it is over. */
void request_audio_stream_break(void) {
    struct MusicStreamState *state = &cd_read_state;
    if (state->read_state != CD_READ_IDLE) {
        snd_StreamSafeCdBreak();
        state->break_requested = 1;
    }
}

extern struct MusicCdReadMode cd_read_request_mode_template;
/* KEPT: as an array of 4, as its address is not taken from the small data here. */
extern unsigned char cd_read_spindle_speed[4] MACRO_ADDR;
extern int cd_read_wait_frames MACRO_ADDR;
extern int cd_read_slowdown_applied MACRO_ADDR;

/* Reads SECTORS sectors of the disc, from SECTOR on, to TARGET. Only for while no stream plays: the sound driver does
   not know of it. */
int submit_audio_stream_io_request(int target, int sector, int sectors) {
    struct MusicCdReadMode mode = cd_read_request_mode_template;

    mode.spindlctrl = cd_read_spindle_speed[0];
    cd_read_wait_frames = 0;
    cd_read_slowdown_applied = 0;
    sce_cd_read(sector, sectors, target, &mode);
    return 1;
}

extern char cd_read_start_failure_message[];

/* Has the sound driver read SECTORS sectors of the disc to TARGET, so that the streams do not stop for it. Returns the
   number of bytes, or 0 when another read goes on. */
int start_audio_stream_read(int target, int sector, int sectors) {
    struct MusicStreamState *state = &cd_read_state;

    if (state->read_state != CD_READ_IDLE) {
        return 0;
    }
    if (sectors == 0) {
        return 0;
    }
    if (snd_StreamSafeCdRead(sector, sectors, target, &state->cd_mode) == 0) {
        STUB_printf(cd_read_start_failure_message);
        raise_kernel_trap();
        return 0;
    }
    state->read_dst = target;
    state->read_state = CD_READ_BUSY;
    state->read_sector = sector;
    state->read_sector_count = sectors;
    return sectors << SECTOR_LOG2;
}

/* Reads SECTORS sectors of the disc to TARGET and waits for them, while the music goes on. Returns the number of
   bytes. */
int Load(int target, int sector, int sectors) {
    struct MusicStreamState *state;
    int bytes = start_audio_stream_read(target, sector, sectors);
    if (bytes != 0) {
        while (state = &cd_read_state, state->read_state != CD_READ_IDLE) {
            sce_gs_sync_v(0);
            music_Update();
            snd_release_command_batches();
            snd_FlushSoundCommands();
            snd_hold_command_batches();
        }
    }
    return bytes;
}

/* Keeps the music going for a frame, or with WAIT until the read from the disc is done. Returns the state of the read:
   enum CdReadState. */
short update_audio_stream_until_idle(int wait) {
    if (wait != 0) {
        struct MusicStreamState *state;
        while (state = &cd_read_state, state->read_state != CD_READ_IDLE) {
            sce_gs_sync_v(0);
            music_Update();
            snd_release_command_batches();
            snd_FlushSoundCommands();
            snd_hold_command_batches();
        }
    } else {
        music_Update();
        snd_release_command_batches();
        snd_FlushSoundCommands();
        snd_hold_command_batches();
    }
    {
        struct MusicStreamState *state = &cd_read_state;
        return state->read_state;
    }
}

#define CD_READ_FINISHED 1 /* sceCdCallback: a read is over */

/* From the sound driver: a read from the disc is done. music_Update tries again if it failed. */
void finish_audio_stream_read(int what) {
    struct MusicStreamState *state;
    if (what == CD_READ_FINISHED) {
        state = &cd_read_state;
        state->read_state = CD_READ_IDLE;
        if (snd_StreamSafeCdGetError() != 0) {
            state->read_state = CD_READ_AGAIN;
        }
    }
}

/* The answers of the sound driver. The second argument is the channel; the first is the number of the stream, and 0 if
   there is none, unless the comment says something else. */

/* Is the stream loaded (BUFFERED)? */
void music_channel_ready_callback(int buffered, long arg) {
    struct MusicStreamChannel *channel = (struct MusicStreamChannel *)(int)arg;
    if (channel != 0 && buffered != 0 && channel->state == STREAM_BUFFERING) {
        channel->state = STREAM_READY;
    }
}

/* Speech starts to load. If that went wrong, it is tried again. */
void music_secondary_start_callback(int stream, long arg) {
    struct MusicStreamChannel *channel = (struct MusicStreamChannel *)(int)arg;
    if (channel == 0) {
        return;
    }
    channel->handle = stream;
    if (stream != 0) {
        if (channel->state == STREAM_STARTING) {
            channel->state = STREAM_BUFFERING;
        }
    } else {
        struct MusicStreamState *music = &cd_read_state;
        music_start_track_by_id(music->secondary.track, music->secondary.flags, music->secondary.volume);
    }
}

/* The start of a music track starts to load. If that went wrong, it is tried again. */
void music_primary_preseek_callback(int stream, long arg) {
    struct MusicStreamChannel *channel = (struct MusicStreamChannel *)(int)arg;
    if (channel == 0) {
        return;
    }
    channel->handle = stream;
    if (stream != 0) {
        if (channel->state == STREAM_STARTING) {
            channel->state = STREAM_BUFFERING;
        }
    } else {
        struct MusicStreamState *music = &cd_read_state;
        music_PreseekTrack(music->primary.track, music->primary.flags, music->primary.volume);
    }
}

extern short music_crossfade_state NOT_SDA; /* cd_read_state.crossfade_state */

/* The piece that leads to the next music track plays. */
void music_transition_start_callback(int stream, long arg) {
    struct MusicStreamChannel *channel = (struct MusicStreamChannel *)(int)arg;
    if (channel != 0) {
        channel->handle = stream;
        if (stream != 0) {
            short state = channel->state;
            if (state == STREAM_STARTING) {
                channel->state = STREAM_PLAYING;
                if (channel->crossfade_enabled != 0) {
                    music_crossfade_state = state; /* KEPT: CROSSFADE_BRIDGE_STARTS, which has the same number */
                }
            }
        } else {
            channel->state = STREAM_NONE;
        }
    }
}

/* The main part of a music track is behind its start, and has the same number. */
void music_primary_replace_callback(int stream, long arg) {
    struct MusicStreamChannel *channel = (struct MusicStreamChannel *)(int)arg;
    if (channel != 0) {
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
}

/* The start of a music track plays. */
void music_primary_start_callback(int stream, long arg) {
    struct MusicStreamChannel *channel = (struct MusicStreamChannel *)(int)arg;
    if (channel != 0) {
        channel->handle = stream;
        if (stream != 0) {
            if (channel->state == STREAM_STARTING) {
                channel->state = STREAM_IN_START;
            }
        } else {
            channel->state = STREAM_NONE;
        }
    }
}

extern char sound_handle_id_conflict_diagnostic[];

/* The answer to a question about the stream: the number again, or 0 when it is over. */
void set_sound_handle_id(int stream, long arg) {
    struct MusicStreamChannel *channel = (struct MusicStreamChannel *)(int)arg;
    if (channel != 0) {
        if (channel->handle != STREAM_PENDING) {
            STUB_printf(sound_handle_id_conflict_diagnostic);
        } else {
            channel->handle = stream;
            if (stream == 0) {
                channel->state = STREAM_ENDED;
            }
        }
    }
}

/* How long the stream still plays (TIME). A piece that leads to other music starts the fade, which takes a quarter of
   its time. */
void music_remaining_time_callback(int time, long arg) {
    struct MusicStreamChannel *channel = (struct MusicStreamChannel *)(int)arg;
    struct MusicStreamState *music;
    if (channel == 0) {
        return;
    }
    channel->remaining_time = time;
    if (channel->crossfade_enabled == 0) {
        return;
    }
    music = &cd_read_state;
    if (music->crossfade_state != CROSSFADE_BRIDGE_STARTS) {
        return;
    }
    if (time == 0) {
        return;
    }
    music->crossfade_state = CROSSFADE_FADE_OUT;
    music->crossfade_remaining_time = channel->remaining_time;
    music->crossfade_interval = channel->remaining_time / 4;
}

LINKER_REMNANT("asm/remnants/text", func_00217AD0);

/* Adapted from Lombyte's project (GPL-3.0): src/ui/menus/fun_00216c48.c. */

#define GOLDEN_WEAPON_GOLD_BOLTS 4

/* By language: what stands between the thousands of a number. */
typedef struct {
    char *text[6];
} ThousandsSeparators;

extern s32 menu_help_hud_item SDATA(menu_help_hud_item);
extern s32 world_update_time SDATA(world_update_time);
/* KEPT: its address is made in another way here. */
extern s32 world_update_time_far __asm__("D_0015F6F0") MACRO_ADDR;
extern SceneTrigger resident_active_scene_trigger;
extern ThousandsSeparators thousands_separators;
extern char help_text_integer_placeholder[];
extern char price_thousands_format[];
extern s32 g_game_language MACRO_ADDR;
extern VendorItemPrice vendor_item_prices[];
extern s32 gBolts MACRO_ADDR;

extern u8 item_available[];
extern u8 items_acquired[];
extern u8 gSpecialItems[];

/* Shows the text of the step where the talk with MOBY is, and goes to another step when the hero has (or does not
   have) what this one asks for. With STEP_DONE the step was played: its next one comes, and may play a scene.
   Adapted from Lombyte's project (GPL-3.0): src/ui/menus/fun_00216c48.c. */
void show_dialog_step(void *moby, DialogState *dialog, s32 step_done) {
    char line[256];
    ThousandsSeparators separators;
    char number[32];
    DialogStep *step;
    char *placeholder;
    s32 is_met;
    s32 next;
    u16 flags;
    s16 after;
    s16 need;
    s32 price;

    step = &dialog->steps[dialog->step];
    if (dialog->steps == 0) {
        return;
    }
    if (step_done != 0) {
        dialog->last_step = dialog->step;
        dialog->step_since = world_update_time;
        after = step->after;
        if (dialog->step != after) {
            flags = step->flags;
            dialog->step = step->after;
            step = &dialog->steps[after];
            dialog->starts_itself = *(u8 *)&step->flags & DIALOG_STARTS_ITSELF;
            if (flags & DIALOG_PLAYS_NEXT_SCENE) {
                resident_active_scene_trigger.moby = moby;
                resident_active_scene_trigger.dialog = dialog;
                if ((u16)step->scene & DIALOG_SCENE_IS_MOVIE) {
                    noop_callback_n((s16)((u16)step->scene ^ DIALOG_SCENE_IS_MOVIE));
                } else {
                    remove_hud_item(menu_help_hud_item);
                    menu_help_hud_item = -1;
                    noop_callback_o(step->scene);
                }
            }
        }
    }
    if (dialog->step == -1) {
        return;
    }
    resident_active_scene_trigger.text = step->text;
    need = step->need;
    if (need == DIALOG_NEEDS_GOLDEN_WEAPON) {
        /* The price goes into the text as a string, with the separator of the language. */
        separators = thousands_separators;
        libc_strcpy((char *)SCRATCHPAD, msg_string(step->text));
        placeholder = libc_strstr((char *)SCRATCHPAD, help_text_integer_placeholder);
        if (placeholder != 0) {
            placeholder[1] = 's';
        }
        price = vendor_item_prices[step->need_item].golden_price;
        sprintf(number, price_thousands_format, price / 1000, separators.text[g_game_language % 6], price % 1000);
        sprintf(line, (char *)SCRATCHPAD, number);
    } else {
        sprintf(line, msg_string(step->text));
    }
    if (resident_active_scene_trigger.text != 0) {
        copy_text_to_shared_buffer(line);
    } else if (menu_help_hud_item != -1) {
        remove_hud_item(menu_help_hud_item);
        menu_help_hud_item = -1;
    }
    if (step->need == DIALOG_NEEDS_NOTHING) {
        return;
    }
    is_met = 0;
    switch (step->need) {
        case DIALOG_NEEDS_PRICE:
            is_met = !(gBolts < vendor_item_prices[step->need_item].price);
            break;
        case DIALOG_NEEDS_ITEM:
            is_met = item_available[step->need_item] != 0;
            break;
        case DIALOG_NEEDS_ITEM_NOT_USED:
            is_met = 0;
            if (item_available[step->need_item] != 0) {
                is_met = items_acquired[step->need_item] == 0;
            }
            break;
        case DIALOG_NEEDS_SPECIAL_ITEM:
            is_met = gSpecialItems[step->need_item] != 0;
            break;
        case DIALOG_NEEDS_GOLD_BOLTS:
            is_met = !(count_unspent_gold_bolts() < step->need_item);
            break;
        case DIALOG_NEEDS_GOLDEN_WEAPON:
            is_met = gBolts >= vendor_item_prices[step->need_item].golden_price &&
                     count_unspent_gold_bolts() >= GOLDEN_WEAPON_GOLD_BOLTS;
            break;
        default:
            is_met = 0;
            break;
    }
    if (is_met) {
        next = step->if_met;
    } else {
        next = step->if_not;
    }
    if (next != dialog->step) {
        dialog->step = next;
        dialog->step_since = world_update_time_far;
        step = &dialog->steps[next];
        dialog->starts_itself = *(u8 *)&step->flags & DIALOG_STARTS_ITSELF;
        show_dialog_step(moby, dialog, 0);
    }
}

extern PadState g_controller_state;

/* Forgets the buttons and the stick of the last frames (PadState.hist_btn), so that they do not count in the next
   screen. */
void reset_pad_history(void) {
    PadState *pad = &g_controller_state;
    pad->hist_idx = 0;
    pad->hist_count = 0;
}

LINKER_REMNANT("asm/remnants/text", func_00217ED8);

extern int controller_socket_params NOT_SDA;

/* KEPT: called with one argument here, no result. */
extern void sce_pad2_init_v(int) __asm__("func_00124B88");

/* Where a controller is. */
typedef struct {
    s32 type; /* (assumed) */
    s32 port;
} PadSocketParam;

#define PAD_SOCKET_TYPE 2 /* (assumed) */

/* Opens the first controller port. Nothing is known yet of what is in it. The second port is only named, not opened. */
void init_pads(void) {
    PadSocketParam *param = (PadSocketParam *)&controller_socket_params;

    sce_dbc_init();
    sce_pad2_init_v(0);
    controller_socket_params = PAD_SOCKET_TYPE;
    param->port = 0;
    g_controller_state.socket = sce_pad2_create_socket(param, &g_controller_state);
    controller_socket_params = PAD_SOCKET_TYPE;
    param->port = 1;
    g_controller_state.profile_state = 0;
    g_controller_state.device_state = 0;
}
