/* The HUD of the hoverboard races on Rilgar and Kalebo III:
   - the tricks: how often the hero turned round and how many poses they held in this jump, and after it the name of
     the combo with its points; also the gauge of the boost and "wrong way"
   - the panel at the bottom: lap and place, on Kalebo III with the rockets
   - the score and the time
   How the HUD elements work is in weapon_hud_and_counters.c and docs/game/ui.md. */
#include "common.h"
#include "enums/text_id.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "asm_functions/executable.h"
#include "game/ui/hud.h"
#include "enums/level.h"
#include "game/render/draw.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/weapon_hud_and_counters.h"
#include "game/ui/help.h"
#include "core/libc/sprintf.h"
#include "game/moby/mobyutil.h"
#include "structs/hud.h"
#include "enums/special_item.h"
#include "enums/hud_icon.h"
extern u8 gSpecialItems[];
extern Hero g_hero;


/* ---- The tricks ---- */

/* HudElement.fade of this element: 0 how far the text is faded in (and in the last two states the ticks that are
   left), 1 the ticks that the text still flashes (only counted down in the air), 2 one of these: */
enum TrickHudState {
    TRICK_HUD_WAITS = 0, /* until the hero turned round once in a jump */
    TRICK_HUD_COUNTS = 1, /* in the jump */
    TRICK_HUD_FAILED = 2, /* the hero fell: shows what it was, without points */
    TRICK_HUD_LANDED = 3 /* shows the combo and its points */
};
#define FADE_STEPS 10

#define TRICKS 4 /* there are four poses (Hero.tricks_landed) */
#define RECENT_COMBOS 4
#define COMBOS_PER_ROW 5 /* of trick_combo_score_table: a row for 1 turn, one for 2 or 3, and one for 4 or more */

/* The last four combos, the newest in trick_combo_recent and the oldest here; -1 is none. */
extern s32 trick_combo_recent3 MACRO_ADDR;

/* Starts the element, and forgets the last combos.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/text/00262ae8.c, FUN_L05_00262ae8. */
void initialize_trick_combo_hud(HudElement *e) {
    s32 i;
    s32 *combo;
    e->timer = scale_ticks(180) + 30;
    e->anim.x_offset = 0;
    e->anim.y_offset = 0;
    i = RECENT_COMBOS - 1;
    combo = &trick_combo_recent3;
    for (; i >= 0; i--) {
        *combo-- = -1;
    }
    init_hud_counter_value_and_size(e);
}

extern int truncate_float_to_s32_r(float) __asm__("func_001FA898");

extern Hero g_hero_again __asm__("D_0013F450"); /* KEPT: g_hero, by a second name for the same code */
extern int trick_combo_spins MACRO_ADDR;
extern int trick_combo_trick_flag3 MACRO_ADDR;
extern int trick_combo_trick_count MACRO_ADDR;
extern int trick_combo_trick_flags MACRO_ADDR;
extern int trick_combo_score MACRO_ADDR;
extern int trick_combo_recent2 MACRO_ADDR;
extern int trick_combo_recent1 MACRO_ADDR;
extern int trick_combo_recent MACRO_ADDR;
extern short trick_combo_flash_ticks;

#define AIR_BEFORE_TRICKS 6 /* frames in the air before a jump counts */
#define LANDED_SHOWN 120 /* ticks */
#define FAILED_SHOWN 60
#define POINTS_AT 110 /* the points come when so many ticks are left of LANDED_SHOWN, after they were drawn */
#define BOOST_PER_POINT 5
#define BOOST_MAX_TICKS_60TH 17 /* the most boost is 17 seconds: 60 times so many ticks */

/* The update of the tricks. The gauge moves to the boost that the hero has; the text goes through TrickHudState. The
   turns and poses are copied from the hero while they are in the air, so that the text can stay after the landing. */
void update_trick_combo_hud(HudElement *element) {
    float shown;
    unsigned char *fade;
    int turns;

    shown = (float)element->shown;
    ApproachValue(&shown, (float)*element->value, 6.0f);
    fade = element->fade;
    element->shown = truncate_float_to_s32_r(shown);
    switch (fade[2]) {
        case TRICK_HUD_WAITS: {
            struct Hero *hero = &g_hero;
            if (hero->air_frames.s < AIR_BEFORE_TRICKS) {
                return;
            }
            turns = hero->trick_most_turns;
            if (!((float)turns >= 1.0f)) {
                return;
            }
            trick_combo_spins = turns;
            trick_combo_trick_count = 0;
            {
                int k;
                for (k = TRICKS - 1; k >= 0; k--) {
                    (&trick_combo_trick_flags)[k] = 0;
                }
            }
            fade[2] = TRICK_HUD_COUNTS;
            fade[1] = *(unsigned char *)&trick_combo_flash_ticks;
            fade[0] = 0;
            break;
        }
        case TRICK_HUD_COUNTS: {
            /* KEPT: a pointer for each part; with one for all of them the code is different. */
            struct Hero *in_air;
            struct Hero *hero;
            char *turned;
            if (element->fade[0] < FADE_STEPS) {
                element->fade[0] += 1;
            }
            if (fade[1] != 0) {
                fade[1]--;
            }
            in_air = &g_hero;
            trick_combo_trick_count = in_air->trick_count;
            {
                int k;
                for (k = 0; k < TRICKS; k++) {
                    (&trick_combo_trick_flags)[k] = ((int *)in_air->tricks_landed)[k];
                }
            }
            hero = &g_hero;
            if (trick_combo_spins < hero->trick_most_turns) {
                trick_combo_spins = hero->trick_most_turns;
                fade[1] = *(unsigned char *)&trick_combo_flash_ticks;
            }
            if (hero->grounded_frames == 0) {
                if (!(hero->state.current >= HERO_STATE_HOVERBOARD_CRASH &&
                      hero->state.current <= HERO_STATE_HOVERBOARD_WALL_HIT)) {
                    return;
                }
            }
            /* The jump is over. */
            trick_combo_score = 0;
            hero->trick_most_turns = 0;
            hero->trick_count = 0;
            {
                int k;
                for (k = TRICKS - 1; k >= 0; k--) {
                    ((int *)hero->tricks_landed)[k] = 0;
                }
            }
            turned = (char *)&g_hero_again;
            {
                int k;
                for (k = 2; k >= 0; k--) {
                    ((int *)(turned + 1792))[k] = 0; /* Hero.trick_turns */
                }
            }
            {
                struct Hero *landed = &g_hero;
                if (landed->state.current == HERO_STATE_HOVERBOARD) {
                    if (trick_combo_trick_count >= 3) {
                        trick_combo_recent3 = trick_combo_recent2;
                        trick_combo_recent2 = trick_combo_recent1;
                        trick_combo_recent1 = trick_combo_recent;
                        trick_combo_recent = -1;
                    }
                    fade[2] = TRICK_HUD_LANDED;
                    fade[1] = *(unsigned char *)&trick_combo_flash_ticks;
                    fade[0] = scale_ticks(LANDED_SHOWN);
                } else {
                    fade[2] = TRICK_HUD_FAILED;
                    fade[1] = *(unsigned char *)&trick_combo_flash_ticks;
                    fade[0] = scale_ticks(FAILED_SHOWN);
                }
            }
            break;
        }
        case TRICK_HUD_FAILED:
        case TRICK_HUD_LANDED:
            if (fade[0] == 0) {
                trick_combo_score = 0;
                trick_combo_spins = 0;
                trick_combo_trick_count = 0;
                {
                    int k;
                    for (k = TRICKS - 1; k >= 0; k--) {
                        (&trick_combo_trick_flags)[k] = 0;
                    }
                }
                fade[2] = TRICK_HUD_WAITS;
                fade[0] = 0;
            } else if (fade[2] == TRICK_HUD_LANDED && fade[0] == scale_ticks(POINTS_AT)) {
                int points = trick_combo_score; /* draw_trick_combo_hud works it out */
                Hero *hero = &g_hero;
                hero->race_score += points;
                hero->boost_frames += points * BOOST_PER_POINT;
                if ((int)((float)scale_ticks(BOOST_MAX_TICKS_60TH) * 60.0f) < hero->boost_frames) {
                    hero->boost_frames = (int)((float)scale_ticks(BOOST_MAX_TICKS_60TH) * 60.0f);
                }
            }
            /* BUG: when the state goes back to TRICK_HUD_WAITS this makes it 255 instead of 0. No harm: the next jump
               sets it to 0, and nothing is drawn until then. */
            fade[0]--;
            break;
    }
}

/* FontPrintCenterLarge. KEPT: with a colour of 64 bits. */
extern int FontPrintCenterLarge_x(int, int, u64, int, int) __asm__("func_001F6FD8");

extern char rilgar_fmt_number[];
#if defined(VERSION_US)
extern char rilgar_fmt_poses[] __asm__("D_U_L05_0015F8D0");
#else
extern char rilgar_fmt_count_and_word[];
#endif
#if defined(VERSION_US) /* other places, the tools do not find them */
#undef trick_combo_count_text_x
#undef trick_combo_count_text_y
#undef trick_combo_result_x
#undef trick_combo_result_y
#undef rilgar_fmt_string
#undef rilgar_fmt_single_trick_line
#define trick_combo_count_text_x D_U_L05_0015F8BC
#define trick_combo_count_text_y D_U_L05_0015F8C0
#define trick_combo_result_x D_U_L05_0015F8C4
#define trick_combo_result_y D_U_L05_0015F8C8
#define rilgar_fmt_string D_U_L05_0015F8E0
#define rilgar_fmt_single_trick_line D_U_L05_0015F8E8
#endif
extern char rilgar_fmt_string[];
extern char rilgar_fmt_single_trick_line[];
extern char rilgar_fmt_double_trick_line[];
extern int trick_combo_score_table[];
extern int trick_combo_trick_flag2 MACRO_ADDR;
extern int trick_combo_trick_flag1 MACRO_ADDR;
extern int rilgar_frame_count MACRO_ADDR;
extern int trick_combo_text_color SDATA(trick_combo_text_color);
extern int trick_combo_flash_color_from SDATA(trick_combo_flash_color_from);
extern int trick_combo_flash_color_to SDATA(trick_combo_flash_color_to);
extern int trick_combo_spin_text_x SDATA(trick_combo_spin_text_x);
extern int trick_combo_spin_text_y SDATA(trick_combo_spin_text_y);
extern int trick_combo_count_text_x SDATA(trick_combo_count_text_x);
extern int trick_combo_count_text_y SDATA(trick_combo_count_text_y);
extern int trick_combo_result_x SDATA(trick_combo_result_x);
extern int trick_combo_result_y SDATA(trick_combo_result_y);
extern int trick_combo_banner_x SDATA(trick_combo_banner_x);
extern int trick_combo_banner_y SDATA(trick_combo_banner_y);
extern int trick_combo_banner_color_from SDATA(trick_combo_banner_color_from);
extern int trick_combo_banner_color_to SDATA(trick_combo_banner_color_to);

/* The gauge of the boost: a picture of 256 x 64 points, in which the bar goes from point 27 to 248. */
#define GAUGE_WIDTH 256
#define GAUGE_HEIGHT 64
#define GAUGE_BAR_START 27
#define GAUGE_BAR_WIDTH 221
#define GAUGE_FRAME 0 /* pictures of HUD_ICON_GAUGE */
#define GAUGE_BAR 1
#define GAUGE_ROCKET 2

#define OFF_COURSE_WARNING 120 /* ticks off the track until "wrong way" shows; then it blinks once in 60 ticks */
#define BLINK_TICKS 60
#define TRICK_LINE 24 /* the points are so much higher than the name */
#define POINTS_PER_TURN_1_POSE 10
#define POINTS_PER_TURN_2_POSES 20

/* Draws the tricks, the gauge and "wrong way", while the hero is on the board. In the air: the degrees that they
   turned and the number of poses, brighter after each new turn for a moment. After the landing: the points, and under
   them the name of the combo. With one or two poses that is just what the hero did ("pose + 2 Flips"); with three or
   four it is one of 15 combos, whose points are divided by how often it is among the last four, itself included. */
int draw_trick_combo_hud(HudElement *element) {
    unsigned char *fade = element->fade;
    char text[128];
    int poses[TRICKS];
    int x, y;
    float flash, alpha, wave, flash_part;
    struct Hero *hero;
    int flash_ticks, group, times, turns_row, combo, shadow, colour, bar, frame, i, bar_end, blink, off_course;

    alpha = (float)fade[0] / (float)FADE_STEPS;
    if (alpha > 1.0f) {
        alpha = 1.0f;
    }
    hero = &g_hero;
    if (hero->state.control_mode != HERO_MODE_HOVERBOARD) {
        return element->w;
    }
    if (fade[2] != TRICK_HUD_WAITS) {
        sprintf(text, rilgar_fmt_number, trick_combo_spins * 360);
        flash = IntToFloat(fade[1]);
        flash_ticks = scale_ticks(*(int *)&trick_combo_flash_ticks);
        flash_part = flash / (float)flash_ticks;
        if (fade[2] == TRICK_HUD_COUNTS || fade[2] == TRICK_HUD_LANDED) {
            colour = FastTweenColor(trick_combo_flash_color_from, trick_combo_flash_color_to, flash_part);
        } else {
            colour = trick_combo_text_color;
        }
        shadow = truncate_float_to_s32_r(alpha * 128.0f) << 24;
        colour += shadow;
        if (fade[2] == TRICK_HUD_COUNTS || fade[2] == TRICK_HUD_FAILED) {
            FontPrintCenterLarge_x(trick_combo_spin_text_x + 1, trick_combo_spin_text_y + 1, shadow, (int)text, -1);
            FontPrintCenterLarge_x(trick_combo_spin_text_x, trick_combo_spin_text_y, colour, (int)text, -1);
#if defined(VERSION_US) /* "x%d Poses" for one too */
            sprintf(text, rilgar_fmt_poses, trick_combo_trick_count);
#else
            sprintf(text, rilgar_fmt_count_and_word, trick_combo_trick_count,
                    msg_string(trick_combo_trick_count == 1 ? TEXT_POSE : TEXT_POSES));
#endif
            FontPrintCenterLarge_x(trick_combo_count_text_x + 1, trick_combo_count_text_y + 1, shadow, (int)text, -1);
            FontPrintCenterLarge_x(trick_combo_count_text_x, trick_combo_count_text_y, colour, (int)text, -1);
        } else if (fade[2] == TRICK_HUD_LANDED) {
            /* With three poses: 0 when the last pose is missing, up to 3 when the first one is. 4: all four. */
            group = -1;
            if (trick_combo_trick_count == 3) {
                group = 0;
                if (trick_combo_trick_flag3 != 0) {
                    group = 2;
                    if (trick_combo_trick_flag2 == 0) {
                        group = 1;
                    } else if (trick_combo_trick_flag1 != 0) {
                        group = 3;
                    }
                }
            } else if (trick_combo_trick_count == 4) {
                group = 4;
            }
            if (group >= 0) {
                if (trick_combo_spins >= 4) {
                    turns_row = 2;
                } else {
                    turns_row = trick_combo_spins >= 2;
                }
                combo = group + turns_row * COMBOS_PER_ROW;
                trick_combo_recent = combo;
                trick_combo_score = trick_combo_score_table[combo];
                times = 1;
                for (i = 1; i < RECENT_COMBOS; i++) {
                    if ((&trick_combo_recent)[i] == trick_combo_recent) {
                        times++;
                    }
                }
                trick_combo_score = trick_combo_score / times;
                sprintf(text, rilgar_fmt_number, trick_combo_score);
                draw_framed_text(trick_combo_result_x, trick_combo_result_y - TRICK_LINE, colour, (int)text);
                sprintf(text, rilgar_fmt_string, msg_string(combo + TEXT_TRICK_COMBO_FIRST));
                draw_framed_text(trick_combo_result_x, trick_combo_result_y, colour, (int)text);
            } else if (trick_combo_trick_count > 0) {
                int count = 0;
                int pose;
                for (pose = 0; pose < TRICKS && count < trick_combo_trick_count; pose++) {
                    if ((&trick_combo_trick_flags)[pose] != 0) {
                        poses[count] = pose;
                        count++;
                    }
                }
                if (trick_combo_trick_count == 1) {
                    trick_combo_score = trick_combo_spins * POINTS_PER_TURN_1_POSE;
                    sprintf(text, rilgar_fmt_number, trick_combo_score);
                    draw_framed_text(trick_combo_result_x, trick_combo_result_y - TRICK_LINE, colour, (int)text);
#if defined(VERSION_US) /* "%s + %d Flips" */
                    sprintf(text, rilgar_fmt_single_trick_line, msg_string(poses[0] + TEXT_TRICK_FIRST),
                            trick_combo_spins);
#else
                    /* BUG: this counts turns, not degrees, so one turn gives "1 Flips". */
                    sprintf(text, rilgar_fmt_single_trick_line, msg_string(poses[0] + TEXT_TRICK_FIRST),
                            trick_combo_spins, msg_string(trick_combo_spins == 360 ? TEXT_FLIP : TEXT_FLIPS));
#endif
                    draw_framed_text(trick_combo_result_x, trick_combo_result_y, colour, (int)text);
                } else {
                    trick_combo_score = trick_combo_spins * POINTS_PER_TURN_2_POSES;
                    sprintf(text, rilgar_fmt_number, trick_combo_score);
                    draw_framed_text(trick_combo_result_x, trick_combo_result_y - TRICK_LINE, colour, (int)text);
                    sprintf(text, rilgar_fmt_double_trick_line, msg_string(poses[0] + TEXT_TRICK_FIRST),
                            msg_string(poses[1] + TEXT_TRICK_FIRST), trick_combo_spins);
                    draw_framed_text(trick_combo_result_x, trick_combo_result_y, colour, (int)text);
                }
            }
        }
    }

    x = element->x;
    y = element->y;
    element->w = GAUGE_WIDTH;
    element->h = GAUGE_HEIGHT;
    hud_corner_from_anchor(element, &x, &y);
    bar_end = (element->shown * GAUGE_BAR_WIDTH) / element->max + GAUGE_BAR_START;
    bar = GetIconFrame(HUD_ICON_GAUGE, GAUGE_BAR);
    draw_cropped_hud_sprite(bar, x, y, bar_end, GAUGE_HEIGHT, 128);
    frame = GetIconFrame(HUD_ICON_GAUGE, GAUGE_FRAME);
    draw_hud_sprite(frame, x, y, GAUGE_WIDTH, GAUGE_HEIGHT, 128);
    hero = &g_hero;
    off_course = (unsigned char)*(char *)&hero->off_course_frames;
    if (scale_ticks(OFF_COURSE_WARNING) < off_course) {
        blink = scale_ticks(BLINK_TICKS);
        wave = IntToFloat(rilgar_frame_count % blink) / (float)blink;
        wave = FastSin(wave * 6.28318f - 3.14159f);
        blink = FastTweenColor(trick_combo_banner_color_from, trick_combo_banner_color_to, wave * 0.5f + 0.5f);
        sprintf(text, msg_string(TEXT_WRONG_WAY));
        draw_framed_text(trick_combo_banner_x + 1, trick_combo_banner_y + 1, 0x80000000, (int)text);
        draw_framed_text(trick_combo_banner_x, trick_combo_banner_y, blink, (int)text);
    }
    return element->w;
}

extern int trick_hud_item MACRO_ADDR; /* the id of the HUD element, -1 none */
extern int rilgar_hud_hold_active MACRO_ADDR;
extern int rilgar_hud_release_count SDATA(rilgar_hud_release_count);
/* Lets go of the element that stays up for the trick combo, and counts that. */
void hud_release_held_element(void) {
    if (trick_hud_item != -1) {
        set_hud_element_flags(trick_hud_item, 0);
        trick_hud_item = -1;
    }
    rilgar_hud_hold_active = 0;
    rilgar_hud_release_count = rilgar_hud_release_count + 1;
}


/* ---- Lap, place and rockets ---- */

/* Starts the panel with the lap and the place. */
void init_race_panel_hud(HudElement *e) {
    e->timer = scale_ticks(180) + 30;
    e->w = 128;
    e->anim.x_offset = 0;
    e->h = 128;
    e->anim.y_offset = 0;
}

/* The update of the panel: it is there while the hero is on the board, and it does not slide in or out. */
void update_race_panel_hud(HudElement *e) {
    if (g_hero.state.control_mode == HERO_MODE_HOVERBOARD) {
        e->timer = scale_ticks(30);
        e->slide = 5;
    } else {
        e->slide = HUD_SLIDE_HIDDEN;
    }
}
extern int pal_mode MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern int g_screen_extent[];

extern short rilgar_progress_frame_x;
extern short rilgar_progress_frame_bottom;
extern short rilgar_progress_frame_width;
extern short rilgar_progress_frame_height;
extern short rilgar_progress_frame_alpha;
extern short rilgar_progress_label_color;
extern short rilgar_progress_value_color;
extern short rilgar_progress_label_x;
extern short rilgar_progress_text_bottom;
extern short rilgar_progress_rank_right_x;
extern short race_place_with_rockets_x;
extern short race_place_with_rockets_y;
extern short rilgar_counter_frame_width;
#if defined(VERSION_US)
#undef rilgar_fmt_rank_label
#define rilgar_fmt_rank_label D_U_L05_0015FA08
#endif
extern char rilgar_fmt_label[];
extern char rilgar_fmt_progress_number[];
extern char rilgar_fmt_rank_label[];
#if defined(VERSION_US)
extern char rilgar_fmt_place_first[] __asm__("D_U_L05_0015F9E8");
extern char rilgar_fmt_place_second[] __asm__("D_U_L05_0015F9F0");
extern char rilgar_fmt_place_third[] __asm__("D_U_L05_0015F9F8");
extern char rilgar_fmt_place_other[] __asm__("D_U_L05_0015FA00");
#endif

extern void print_text_with_texture_3(int, int, long, char *, int);

/* The edge of the screen that a television may hide. The PAL picture is higher, so it hides less. */
#define MARGIN_PAL 10
#define MARGIN_NTSC 18

#define RACE_PLACES 5
#define ROCKETS_COLOUR 0x80E08060L
#define NO_ROCKETS_COLOUR 0x80202080L /* red */
#define SHADOW_COLOUR 0x80000000L

/* So far above the edge of the screen. KEPT: written so for the same code. */
static inline int above_bottom(int screen_height, int pal, short *from_bottom) {
    int distance;
    if (pal) {
        distance = *(int *)&(*from_bottom) + MARGIN_PAL;
        return screen_height - distance;
    }
    distance = *(int *)&(*from_bottom) + MARGIN_NTSC;
    return screen_height - distance;
}

/* Draws the panel: at the left the lap, at the right the place, and on Kalebo III the number of rockets at the top of
   the screen. Every text is drawn twice, first its shadow. */
int draw_hud_progress_and_rank(HudElement *e) {
    char text[80] __attribute__((aligned(16))); /* the number of rockets is at 64 */
    int frame_y, y, x, rockets_x, rockets_y, width;
    int pal;
    Hero *hero;

    if (e->slide <= 0)
        return 0;
    pal = pal_mode;
    frame_y = above_bottom(g_screen_extent[1], pal, &rilgar_progress_frame_bottom);
    y = above_bottom(g_screen_extent[1], pal, &rilgar_progress_text_bottom);
    draw_stretchable_ui_frame(*(int *)&(rilgar_progress_frame_x), frame_y, *(int *)&(rilgar_progress_frame_width),
                              *(int *)&(rilgar_progress_frame_height), *(int *)&(rilgar_progress_frame_alpha));
    x = *(int *)&(rilgar_progress_label_x);
    sprintf(text, rilgar_fmt_label, msg_string(TEXT_LAP));
    print_text_with_texture_3(x - 1, y + 1, SHADOW_COLOUR, text, -1);
    print_text_with_texture_3(x, y, *(int *)&(rilgar_progress_label_color), text, -1);
    width = measure_text_width_regular(text, -1);
    x = x + width;
    {
        int lap = g_hero.race_lap + 1;
        if (!(lap < RACE_LAPS + 1))
            lap = RACE_LAPS;
        sprintf(text, rilgar_fmt_progress_number, lap);
    }
    print_text_with_texture_3(x - 1, y + 2, SHADOW_COLOUR, text, -1);
    print_text_with_texture_3(x, y, *(int *)&(rilgar_progress_value_color), text, -1);
    /* The place, from the right to the left: "1st", and before it the word. */
#if defined(VERSION_US)
    x = *(int *)&(rilgar_progress_rank_right_x);
    if (g_hero.race_position == 1) {
        sprintf(text, rilgar_fmt_place_first, 1);
    } else if (g_hero.race_position == 2) {
        sprintf(text, rilgar_fmt_place_second, 2);
    } else if (g_hero.race_position == 3) {
        sprintf(text, rilgar_fmt_place_third, 3);
    } else {
        sprintf(text, rilgar_fmt_place_other, g_hero.race_position);
    }
#else
    {
        int place = g_hero.race_position;
        x = *(int *)&(rilgar_progress_rank_right_x);
        place = place - 1;
        if (!(place < RACE_PLACES))
            place = RACE_PLACES - 1;
        sprintf(text, rilgar_fmt_string, msg_string(place + TEXT_PLACE_FIRST));
    }
#endif
    width = measure_text_width_regular(text, -1);
    x = x - width;
    print_text_with_texture_3(x + 1, y + 1, SHADOW_COLOUR, text, -1);
    print_text_with_texture_3(x, y, *(int *)&(rilgar_progress_value_color), text, -1);
    sprintf(text, rilgar_fmt_rank_label, msg_string(TEXT_PLACE));
    width = measure_text_width_regular(text, -1);
    x = x - width;
    print_text_with_texture_3(x + 1, y + 1, SHADOW_COLOUR, text, -1);
    print_text_with_texture_3(x, y, *(int *)&(rilgar_progress_label_color), text, -1);
    if (g_current_level_index != LEVEL_KALEBO3)
        return e->w;
    sprintf(text + 64, rilgar_fmt_number, g_hero.race_ammo);
    rockets_y = pal_mode ? MARGIN_PAL : MARGIN_NTSC;
    rockets_x = e->x;
    /* Another place when the score is shown too (draw_hud_timer). */
    if (*(unsigned char *)gSpecialItems == 0) {
        rockets_y = pal_mode ? MARGIN_PAL : MARGIN_NTSC;
    } else {
        rockets_x = *(int *)&(race_place_with_rockets_x);
        rockets_y = *(int *)&(race_place_with_rockets_y);
    }
    draw_stretchable_ui_frame(rockets_x - 24, rockets_y, *(int *)&(rilgar_counter_frame_width), 32, 96);
    width = GetIconFrame(HUD_ICON_GAUGE, GAUGE_ROCKET);
    draw_hud_sprite(width, rockets_x, rockets_y, 32, 32, 128);
    print_text_with_texture_3(rockets_x + 41, rockets_y + 8, SHADOW_COLOUR, text + 64, -1);
    hero = &g_hero;
    if (hero->race_ammo != 0)
        print_text_with_texture_3(rockets_x + 40, rockets_y + 7, ROCKETS_COLOUR, text + 64, -1);
    else
        print_text_with_texture_3(rockets_x + 40, rockets_y + 7, NO_ROCKETS_COLOUR, text + 64, -1);
    return e->w;
}

/* ---- Score and time ---- */

/* The tools do not find the places of these in the US version. */
#if defined(VERSION_US)
#undef rilgar_race_timer_frame_x
#undef rilgar_race_timer_frame_bottom
#undef rilgar_race_timer_frame_width
#undef rilgar_race_timer_frame_height
#undef rilgar_race_timer_frame_alpha
#undef rilgar_race_timer_label_color
#undef rilgar_race_timer_value_color
#undef rilgar_race_timer_center_x
#undef rilgar_race_timer_score_bottom
#define rilgar_race_timer_frame_x D_U_L05_0015FA14
#define rilgar_race_timer_frame_bottom D_U_L05_0015FA18
#define rilgar_race_timer_frame_width D_U_L05_0015FA1C
#define rilgar_race_timer_frame_height D_U_L05_0015FA20
#define rilgar_race_timer_frame_alpha D_U_L05_0015FA24
#define rilgar_race_timer_label_color D_U_L05_0015FA28
#define rilgar_race_timer_value_color D_U_L05_0015FA2C
#define rilgar_race_timer_center_x D_U_L05_0015FA30
#define rilgar_race_timer_score_bottom D_U_L05_0015FA34
#endif
extern int rilgar_race_timer_frame_x SDATA(rilgar_race_timer_frame_x);
extern int rilgar_race_timer_frame_bottom SDATA(rilgar_race_timer_frame_bottom);
extern int rilgar_race_timer_frame_width SDATA(rilgar_race_timer_frame_width);
extern int rilgar_race_timer_frame_height SDATA(rilgar_race_timer_frame_height);
extern int rilgar_race_timer_frame_alpha SDATA(rilgar_race_timer_frame_alpha);
extern int rilgar_race_timer_label_color SDATA(rilgar_race_timer_label_color);
extern int rilgar_race_timer_value_color SDATA(rilgar_race_timer_value_color);
extern int rilgar_race_timer_center_x SDATA(rilgar_race_timer_center_x);
extern int rilgar_race_timer_score_bottom SDATA(rilgar_race_timer_score_bottom);
extern int rilgar_race_timer_time_bottom SDATA(rilgar_race_timer_time_bottom);
extern char rilgar_fmt_race_score_width[];
extern char rilgar_fmt_race_score_value[];
extern char rilgar_fmt_race_time_width[];
extern char rilgar_fmt_race_time_label[];
extern char rilgar_fmt_race_time_value[];


/* Draws the score, once the hero has the Zoomerator, the prize of the first race, and the time as
   minutes, seconds and hundredths. Both are in the middle: rilgar_fmt_race_score_width and _time_width give the text
   whose width counts. For the time it has zeros in place of the numbers, so that these do not make it jump; the one
   for the score is "%s: %d", so the line moves when the width of the number changes.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/ui/hud/002661a0.c, FUN_L05_00266710. */
int draw_hud_timer(HudElement *e) {
    char text[64];
    int frame_y, score_y, time_y;
    int frames, per_min, per_sec;
    int minutes, seconds, hundredths;
    int x;

    if (e->slide <= 0) {
        return 0;
    }
    frame_y = -(pal_mode ? rilgar_race_timer_frame_bottom + MARGIN_PAL : rilgar_race_timer_frame_bottom + MARGIN_NTSC) +
              g_screen_extent[1];
    score_y = -(pal_mode ? rilgar_race_timer_score_bottom + MARGIN_PAL : rilgar_race_timer_score_bottom + MARGIN_NTSC) +
              g_screen_extent[1];
    time_y = -(pal_mode ? rilgar_race_timer_time_bottom + MARGIN_PAL : rilgar_race_timer_time_bottom + MARGIN_NTSC) +
             g_screen_extent[1];
    per_min = pal_mode ? 3000 : 3600;
    per_sec = per_min / 60;
    frames = g_hero.race_time_frames;
    minutes = frames / per_min;
    frames -= minutes * per_min;
    seconds = frames / per_sec;
    frames -= seconds * per_sec;
    hundredths = frames * 100 / per_sec;

    if (gSpecialItems[SPECIAL_ITEM_ZOOMERATOR]) {
        draw_stretchable_ui_frame(rilgar_race_timer_frame_x, frame_y, rilgar_race_timer_frame_width,
                                  rilgar_race_timer_frame_height, rilgar_race_timer_frame_alpha);
        x = rilgar_race_timer_center_x;
        sprintf(text, rilgar_fmt_race_score_width, msg_string(TEXT_SCORE), g_hero.race_score);
        x -= measure_text_width_regular(text, -1) >> 1;
        sprintf(text, rilgar_fmt_label, msg_string(TEXT_SCORE));
        print_text_with_texture_3(x + 1, score_y + 1, 0x80000000, text, -1);
        print_text_with_texture_3(x, score_y, rilgar_race_timer_label_color, text, -1);
        x += measure_text_width_regular(text, -1);
        sprintf(text, rilgar_fmt_race_score_value, g_hero.race_score);
        print_text_with_texture_3(x + 1, score_y + 1, 0x80000000, text, -1);
        print_text_with_texture_3(x, score_y, rilgar_race_timer_value_color, text, -1);
    }
    x = rilgar_race_timer_center_x;
    sprintf(text, rilgar_fmt_race_time_width, msg_string(TEXT_TIME));
    x -= measure_text_width_regular(text, -1) >> 1;
    sprintf(text, rilgar_fmt_race_time_label, msg_string(TEXT_TIME));
    print_text_with_texture_3(x + 1, time_y + 1, 0x80000000, text, -1);
    print_text_with_texture_3(x, time_y, rilgar_race_timer_label_color, text, -1);
    x += measure_text_width_regular(text, -1);
    sprintf(text, rilgar_fmt_race_time_value, minutes, seconds, hundredths);
    print_text_with_texture_3(x + 1, time_y + 1, 0x80000000, text, -1);
    print_text_with_texture_3(x, time_y, rilgar_race_timer_value_color, text, -1);
    return e->w;
}
