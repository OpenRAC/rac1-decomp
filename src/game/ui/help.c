#include "common.h"
#include "structs/data/game_ui_help.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "data/executable.h"
#include "game/render/draw.h"
#include "game/ui/hud.h"
#include "game/moby/mobyutil.h"
#include "structs/pad.h"
#include "game/render/vuchain.h"
#include "game/audio/music.h"
#include "game/audio/sound.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "structs/map.h"
#include "structs/help.h"
#include "structs/music.h"
#include "structs/usage_stats.h"
#include "structs/gs_packet.h"

/*
 * help.cpp in the original source; text 0x1FDF10-0x1FF668.
 * Name and boundary from the NTSC split of this game, mapped to PAL by matching function
 * sizes -- see docs/history/decomp-progress.md. Compiled as C for now.
 */

extern int level_resource_buffers[];
extern int current_vu_chain MACRO_ADDR;

/* Gives the address of size bytes at the end of each of the two VU1 packet buffers. Returns -1, and 0 for both, when
   size is over 128 KB. */
int calculate_ring_buffer_bounds(unsigned int size, int *out1, int *out2) {
    if (size > 0x20000) {
        *out1 = 0;
        *out2 = 0;
        return -1;
    }
    *out1 = level_resource_buffers[1] + current_vu_chain - size;
    *out2 = level_resource_buffers[2] + current_vu_chain - size;
    return 0;
}

/* The NTSC decomp's pending C for the same instructions (a draft it has not matched
   yet), carried to PAL's names by OpenRAC's tools/port.py. Never compared with retail's bytes here. */
typedef struct {
    s32 label_text;
    s32 pad4[2];
} LevelMapMarkerText;
extern LevelMapMarkerText level_map_label_texts[19] __asm__("D_001DE0C4");
extern LevelMapMarker level_map_markers[20];
extern MapState level_map_selection;
extern u8 level_available[20];
extern u8 level_visit_state[20];
extern s32 pal_mode MACRO_ADDR;
extern s32 game_frame_counter MACRO_ADDR;
extern s32 map_label_text_y_offset SDATA(map_label_text_y_offset);

extern void *msg_string(s32);

/* Map state of a level: 3 when visited, 2 when available, else 0. */
static inline int map_availability(int level_index) {
    if (level_visit_state[level_index] != 0) {
        return 3;
    }
    if (level_available[level_index] != 0) {
        return 2;
    }
    return 0;
}

/* Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/assembly/textbin/fun_001fd748.c, draw_level_selection_map. */
void draw_level_selection_map(int left, int right, int top, int bottom) {
    float label_direction[4];
    int level_index;
    int availability;
    int screen_width_subpixels;
    int screen_height_subpixels;
    int marker_x;
    int marker_y;
    int label_x;
    int label_y;
    int line_start_x;
    int line_start_y;
    int direction_length;
    int line_fraction;
    int text_width;
    int line_end_x;
    int text_x;
    u8 *label_text;
    int texture_index;

    SetupGifPaging(0);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(4));
    append_screen_rect_packet(0, 0, 512, 448, 0x80000000, 0);
    texture_index = GetIconFrame(HUD_ICON_MAP_PARTS, 14);
    screen_width_subpixels = (right - left) * 16;
    screen_height_subpixels = (bottom - top) * 16;
    draw_hud_sprite_uv(texture_index, 0, 0, screen_width_subpixels, screen_height_subpixels, 0, 0, 128);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_REPEAT);
    draw_hud_sprite_uv(GetIconFrame(HUD_ICON_MAP_PARTS, 15), 0, 0, screen_width_subpixels, screen_height_subpixels,
                       game_frame_counter & 0xFFF, 0, 128);
    VU1_addGSregister(GS_REG_CLAMP, GS_CLAMP_EDGE);
    for (level_index = 1; level_index < 20; level_index++) {
        if (level_map_markers[level_index].x == 0) {
            continue;
        }
        availability = map_availability(level_index);
        if (availability == 0) {
            continue;
        }
        marker_x = level_map_markers[level_index].x;
        marker_y = level_map_markers[level_index].y;
        if (pal_mode != 0) {
            marker_y = marker_y * 448 / 416;
        }
        if (availability == 3 ||
            (availability == 2 && game_frame_counter % (scale_game_frame_count(22) + scale_game_frame_count(8)) <
                                      scale_game_frame_count(22))) {
            draw_hud_sprite(GetIconFrame(HUD_ICON_MAP_PARTS, 12), marker_x - 5, marker_y - 5, 10, 10, 128);
        }
        if (level_index == level_map_selection.level) {
            label_x = marker_x + level_map_markers[level_index].label_offset_x;
            label_y = marker_y + level_map_markers[level_index].label_offset_y;
            label_direction[1] = level_map_markers[level_index].label_offset_y;
            label_direction[0] = level_map_markers[level_index].label_offset_x;
            direction_length = vector_length_xy(label_direction) * 1000.0f;
            line_fraction = direction_length - 8000;
            line_start_x = label_x + (marker_x - label_x) * line_fraction / direction_length;
            line_start_y = label_y + (marker_y - label_y) * line_fraction / direction_length;
            label_text = msg_string(level_map_label_texts[level_index].label_text);
            text_width = measure_text_width_regular(label_text, -1);
            if (level_map_markers[level_index].label_offset_x <= -1) {
                line_end_x = label_x - text_width;
            } else {
                line_end_x = label_x + text_width;
            }
            draw_hud_rect(line_start_x + 1, line_start_y + 1, label_x + 1, label_y + 1, 0x80000000, 0);
            draw_hud_rect(label_x + 1, label_y + 1, line_end_x + 1, label_y + 1, 0x80000000, 0);
            text_x = (line_end_x < label_x) ? line_end_x : label_x;
            FontPrintLarge(text_x + 1, label_y - (map_label_text_y_offset) + 1, 0x80000000, label_text, -1);
            draw_hud_rect(line_start_x, line_start_y, label_x, label_y, 0x80F0F0F0, 0);
            draw_hud_rect(label_x, label_y, line_end_x, label_y, 0x80F0F0F0, 0);
            FontPrintLarge(text_x, label_y - (map_label_text_y_offset), 0x80F0F0F0, label_text, -1);
            draw_hud_sprite(GetIconFrame(HUD_ICON_MAP_PARTS, 13), marker_x - 10, marker_y - 10, 20, 20, 128);
        }
    }
    DoGifPaging();
}

/* KEPT: the cast is needed as g_help_state is declared as bytes for other files. */
#define HS (*(HelpState *)g_help_state)

/* Closes the help window from the state it is in, or forgets the message that waits. */
void dismiss_help(void) {
    switch (HS.state) {
        case HELP_CLOSED:
            HS.pending = -1;
            break;
        case HELP_OPENING:
        case HELP_PROMPT:
            HS.state = HELP_CLOSING;
            HS.timer = 0;
            break;
        case HELP_GROWING:
            HS.state = HELP_CLOSING;
            HS.timer = 0;
            break;
        case HELP_FADE_IN:
            HS.state = HELP_FADE_OUT;
            HS.timer = 4 - HS.timer;
            break;
        case HELP_READING:
            HS.state = HELP_FADE_OUT;
            HS.timer = 0;
            break;
        case HELP_FADE_OUT:
        case HELP_CLOSING:
            break;
    }
}

LINKER_REMNANT("asm/remnants/text", func_001FE4C0);

extern HelpText *help_msgs MACRO_ADDR;

/* Help_FindIndex: the index of the first help_msgs entry with this id,
   or -1. `r = -1` and a `break` give retail's peeled first compare and
   rotated loop; the count goes through the struct so its +0x2C stays a
   displacement. */
int Help_FindIndex(int id) {
    int r = -1;
    int i;

    for (i = 0; i < HS.count; i++) {
        if (help_msgs[i].id == id) {
            r = i;
            break;
        }
    }
    return r;
}

extern char s_paradox_this_message_does_not[];

/* Returns the text with this id in the chosen language, or an error text that says so. */
void *msg_string(int id) {
    int i = Help_FindIndex(id);
    if (i >= 0) {
        return help_msgs[i].text;
    }
    return s_paradox_this_message_does_not;
}

LINKER_REMNANT("asm/remnants/text", func_001FE580);

extern int gHelpDeskText MACRO_ADDR;
extern int gHelpDeskVoice MACRO_ADDR;
#define HELP_TEXT_ON (*(unsigned char *)&gHelpDeskText)
#define HELP_VOICE_ON (*(unsigned char *)&gHelpDeskVoice)

extern int frame_size;

/* Opens the help window for the message HS.msg: plays a sound, measures the text and puts the window at the bottom of
   the screen. */
void link_localized_display_text(void) {
    short win[12];
    int idx;
    char *text;
    int screenY;
    int y0;
    short w, h;
    int hHalf5;

    HS.state = HELP_OPENING;
    HS.timer = 0;
    if (HELP_TEXT_ON || HELP_VOICE_ON) {
        allocate_voice_for_bank_entry(0, 1, 0);
    }

    idx = HS.msg;
    text = help_msgs[idx].text;
    FontSetWindow((void *)win, 240, 480, 44, 468, 256, 360, 16, 7);
    font_print_window_small((void *)win, 0x80FFA888L, text, -1);

    screenY = frame_size;
    w = win[6];
    h = win[7];
    hHalf5 = (h >> 1) + 5;
    y0 = screenY - 60;

    HS.full_half_width = (w >> 1) + 10;
    HS.full_half_height = hHalf5;
    HS.x = 256;
    HS.half_width = 8;
    HS.half_height = 8;
    HS.y = y0;
    if (screenY - 12 < y0 + hHalf5) {
        HS.y = screenY - 12 - hHalf5;
    }
}

/* Retail carries 4 bytes of inter-function padding after this endlabel. */
__asm__(".section .text\n\tnop\n");

extern int pad_held;
extern int pad0_pressed;
extern int g_game_mode MACRO_ADDR;
extern int gameplay_event_frame_count MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;

extern MoveUsage help_records[];
extern struct MusicStreamState cd_read_state;

#define PLAY_TIME (scale_game_frame_count(gameplay_event_frame_count) / 600)

#define RECORD_COUNT()                            \
    if (help_records[HS.record].count < 0xFFFF) { \
        help_records[HS.record].count++;          \
    }

#define RECORD_TIME()                                    \
    if (PLAY_TIME > help_records[HS.record].last_time) { \
        help_records[HS.record].last_time = PLAY_TIME;   \
    }

#define RECORD_LEVEL() \
    help_records[HS.record].level_mask = help_records[HS.record].level_mask | (1 << g_current_level_index) | 0x80000000

/* Steps the help window: opens it for a message that waits, shows it for as long as its voice or 420 frames last, and
   closes it, or at once when Triangle is pressed. How often and how late each message was shown is kept in
   help_records.
   Adapted from Lombyte's project (GPL-3.0) for PAL: ui/help/update_help_state.c, update_help_state. */
void Help_Update(void) {
    if (HS.started == 0) {
        if (HS.delay == 0 && (pad_held & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT))) {
            HS.delay = 1;
        }
        if (HS.delay != 0) {
            if (++HS.delay >= scale_game_frame_count(120)) {
                HS.started = 1;
            }
        }
    }

    if (g_game_mode != 0 || HS.started == 0) {
        HS.pending = -1;
        HS.state = HELP_CLOSED;
        HS.timer = 0;
        return;
    }

    HS.timer++;
    switch (HS.state) {
        case HELP_WAITING:
            if (HS.jet_hint != 0) {
                break;
            }
            if (HS.msg >= 0) {
                if (HS.shown_again == 0) {
                    if (fast_dec_timer(&HS.jet_hint_timer) != 0) {
                        link_localized_display_text();
                        HS.shown_again++;
                    }
                    break;
                }
                RECORD_COUNT();
            }
            RECORD_TIME();
            RECORD_LEVEL();
            HS.msg = -1;
            HS.state = HELP_CLOSED;
            HS.shown_again = 0;
            break;

        case HELP_CLOSED:
            if (HS.pending >= 0) {
                HS.msg = Help_FindIndex(HS.pending);
                HS.pending = -1;
                if (HS.msg >= 0) {
                    link_localized_display_text();
                }
            }
            break;

        case HELP_OPENING: {
            int id;

            force_help_message(5, 0);
            id = help_msgs[HS.msg].voice;
            if (id >= 0 && cd_read_state.secondary.handle == 0 && cd_read_state.queued_secondary_track == -1) {
                cd_read_state.queued_secondary_track = id + HELP_VOICE_FIRST_TRACK;
            }
            if (pad0_pressed & PAD_TRIANGLE) {
                RECORD_COUNT();
                RECORD_TIME();
                RECORD_LEVEL();
                HS.timer = 8 - HS.timer;
                HS.state = HELP_CLOSING;
            } else if (HS.timer >= 6) {
                HS.timer = 0;
                HS.state = HELP_PROMPT;
            }
            break;
        }

        case HELP_PROMPT: {
            int id;

            force_help_message(5, 0);
            if (pad0_pressed & PAD_TRIANGLE) {
                RECORD_COUNT();
                RECORD_TIME();
                HS.state = HELP_CLOSING;
                HS.timer = 0;
                RECORD_LEVEL();
            } else if (HS.timer >= scale_game_frame_count(24)) {
                if (cd_read_state.secondary.state == 3 || (id = help_msgs[HS.msg].voice) == -1 ||
                    id != cd_read_state.secondary.track - HELP_VOICE_FIRST_TRACK) {
                    HS.state = HELP_GROWING;
                    HS.timer = 0;
                }
            }
            break;
        }

        case HELP_GROWING:
            force_help_message(5, 0);
            if (pad0_pressed & PAD_TRIANGLE) {
                RECORD_COUNT();
                RECORD_TIME();
                HS.state = HELP_CLOSING;
                HS.timer = 0;
                RECORD_LEVEL();
            } else if (HS.timer >= 8) {
                HS.timer = 0;
                HS.state = HELP_FADE_IN;
            }
            break;

        case HELP_FADE_IN: {
            int id;

            force_help_message(5, 0);
            if (pad0_pressed & PAD_TRIANGLE) {
                RECORD_COUNT();
                RECORD_TIME();
                HS.state = HELP_FADE_OUT;
                RECORD_LEVEL();
                HS.timer = 4 - HS.timer;
            } else if (HS.timer >= 4) {
                id = help_msgs[HS.msg].voice;
                if (id != -1 && id == cd_read_state.secondary.track - HELP_VOICE_FIRST_TRACK &&
                    cd_read_state.secondary.state == 3) {
                    continue_audio_stream_if_ready();
                }
                HS.state = HELP_READING;
                HS.timer = 0;
            }
            break;
        }

        case HELP_READING: {
            int id;

            force_help_message(5, 0);
            if ((HS.timer >= scale_game_frame_count(420) &&
                 ((id = help_msgs[HS.msg].voice) == -1 ||
                  id != cd_read_state.secondary.track - HELP_VOICE_FIRST_TRACK ||
                  (cd_read_state.secondary.handle == 0 && cd_read_state.queued_secondary_track == -1))) ||
                (pad0_pressed & PAD_TRIANGLE)) {
                RECORD_COUNT();
                RECORD_TIME();
                HS.state = HELP_FADE_OUT;
                HS.timer = 0;
                RECORD_LEVEL();
            }
            break;
        }

        case HELP_FADE_OUT:
            if (HELP_TEXT_ON == 0 || HS.timer >= 4 || (pad0_pressed & PAD_TRIANGLE)) {
                HS.state = HELP_CLOSING;
                HS.timer = 0;
            }
            break;

        case HELP_CLOSING: {
            int id;

            force_help_message(5, 0);
            id = help_msgs[HS.msg].voice;
            if (id != -1 && id == cd_read_state.secondary.track - HELP_VOICE_FIRST_TRACK &&
                (unsigned short)cd_read_state.secondary.state - 6U >= 2) {
                cd_read_state.secondary.state = 5;
            }
            if (HS.timer >= 8) {
                if (HS.jet_hint != 0) {
                    HS.state = HELP_WAITING;
                } else {
                    HS.state = HELP_CLOSED;
                    HS.msg = -1;
                }
                HS.timer = 0;
            }
            break;
        }
    }
}

extern long GetEffectTex_v(int) __asm__("func_001F4868");

/* Draws the small window with the Triangle button in it. */
void Help_DrawPrompt(void) {
    int alpha;

    HS.half_width = 32;
    HS.half_height = 32;
    DrawUIFrame(HS.y - 32, HS.y + 32, HS.x - 32, HS.x + 32, 96);
    if (HS.state == HELP_OPENING || HS.state == HELP_CLOSING) {
        alpha = HS.timer * 21;
    } else {
        alpha = 126;
    }
    if (alpha > 128) {
        alpha = 128;
    }
    DrawTexturedQuad(HS.x - 32, HS.y - 32, 64, 64, 0, 0, 64, 64, (alpha << 24) | 0x808080, GetEffectTex_v(4));
}

__asm__(".section .text\n\tnop\n");

/* Draws the help window in the state it is in. Nothing when both the help text and the help voice are off. */
void draw_help(void) {
    if (HS.state == HELP_CLOSED) {
        return;
    }
    if (HS.started == 0) {
        return;
    }
    if (HELP_TEXT_ON == 0 && HELP_VOICE_ON == 0) {
        return;
    }
    switch (HS.state) {
        case HELP_OPENING:
            if (HELP_TEXT_ON) {
                int s = HS.timer * 4 + 8;

                HS.half_width = s;
                HS.half_height = s;
                DrawUIFrame(HS.y - s, HS.y + s, HS.x - s, HS.x + s, 96);
            }
            break;
        case HELP_PROMPT:
            if (HELP_TEXT_ON) {
                Help_DrawPrompt();
            }
            break;
        case HELP_GROWING:
            if (HELP_TEXT_ON) {
                int a = (HS.full_half_width - 32) * HS.timer / 8 + 32;
                int b = (HS.full_half_height - 32) * HS.timer / 8 + 32;
                int alpha;

                HS.half_width = a;
                HS.half_height = b;
                DrawUIFrame(HS.y - b, HS.y + b, HS.x - a, HS.x + a, 96);
                alpha = (8 - HS.timer) * 16;
                if (alpha < 0) {
                    alpha = 0;
                }
                DrawTexturedQuad(HS.x - 32, HS.y - 32, 64, 64, 0, 0, 64, 64, (alpha << 24) | 0x808080,
                                 GetEffectTex_v(4));
            }
            break;
        case HELP_FADE_IN:
        case HELP_READING:
        case HELP_FADE_OUT:
            if (HELP_TEXT_ON) {
                short win[12];
                int col = 0x80FFA888;
                char *text;

                HS.half_width = HS.full_half_width;
                HS.half_height = HS.full_half_height;
                DrawUIFrame(HS.y - HS.full_half_height, HS.y + HS.full_half_height, HS.x - HS.full_half_width,
                            HS.x + HS.full_half_width, 96);
                if (HS.state == HELP_FADE_IN) {
                    col = 0xFFA888 | (HS.timer << 29);
                } else if (HS.state == HELP_FADE_OUT) {
                    col = ((4 - HS.timer) << 29) | 0xFFA888;
                }
                text = help_msgs[HS.msg].text;
                FontSetWindow((void *)win, 240, 480, 44, 468, 256, HS.y, 16, 3);
                font_print_window_small((void *)win, col, text, -1);
            }
            break;
        case HELP_CLOSING:
            if (HELP_TEXT_ON) {
                int b = HS.half_width - (HS.half_width - 8) * HS.timer / 8;
                int a = HS.half_height - (HS.half_height - 8) * HS.timer / 8;

                DrawUIFrame(HS.y - a, HS.y + a, HS.x - b, HS.x + b, (8 - HS.timer) * 12);
            }
            break;
    }
}

extern short message_id_code_table[];

/* Looks up key in message_id_code_table, a list of 150 pairs: which 0 looks at the first number of a pair, 1 at the
   second. out gets the other one of the pair. Returns the row, or -1. */
int find_help_entry(short key, int which, short *out) {
    char *base = (char *)message_id_code_table;
    short *p = (short *)(base + which * 2);
    int idx = 0;
    int off = 2;

    do {
        int t = idx * 4;
        if (*p == key) {
            if (which != 0) {
                off = t;
            }
            if (out != 0) {
                *out = *(short *)(off + (int)base);
            }
            return idx;
        }
        idx++;
        off += 4;
        p = (short *)((char *)p + 4);
    } while (idx < 150);
    return -1;
}

__asm__(".section .text\n\tnop\n");

extern int find_help_entry(short, int, short *);

extern int active_message_record_count MACRO_ADDR;

/* Puts a help message at the end of the list of the last messages, and takes it out of its old place. */
void push_help_history(short id) {
    int val = find_help_entry(id, 0, 0);
    int i;

    if (val == -1) {
        return;
    }
    for (i = 0; active_message_records[i] != val && i < active_message_record_count; i++) {
    }
    if (i < active_message_record_count) {
        for (; i < active_message_record_count - 1; i++) {
            active_message_records[i] = active_message_records[i + 1];
        }
        active_message_records[i] = 0;
        active_message_record_count--;
    }
    active_message_records[active_message_record_count] = val;
    active_message_record_count++;
}

LINKER_REMNANT("asm/remnants/text", func_001FF660);
