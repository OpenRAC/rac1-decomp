/* The HUD of a level: what each element shows and how it fades and slides (counters, the meters of air, Suck Cannon and
   Morph-o-Ray, health, bolts, ammo, the line of text), the weapon ring and the ring of Gadgebot commands, and the
   start-up of a level with the stock of the vendor. The structs are in structs/hud.h. Starts at 0x00235960.

   In this file, in order:
     Pictures of the HUD in memory, and which mobys are in use: unpack_hud_banks
     Where an element is: empty_hud
     Counters: init_hud_counter_value_and_size
     Meters of air and Morph-o-Ray: init_hud_bubbles
     Short counter, and the line of text: init_hud_counter_short
     Suck Cannon gauge: update_suck_cannon_hud_gauge
     Weapon ring: init_quick_select
     Ring of Gadgebot commands: init_gadgebot_selector
     Health: init_health_hud
     Bolts: init_bolt_hud
     The "!" panel: update_notice_hud
     Health of a vehicle, and ammo: draw_vehicle_health_hud
     All elements, one frame: update_hud_animation_frame
     Drawing pictures of the HUD: hud_frame
     Start-up of a level, and the stock of the vendor: init_level_runtime_state */
#include "common.h"
#include "enums/item_id.h"
#include "enums/text_id.h"
#include "structs/records.h"
#include "structs/moby.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/usage_stats.h"
#include "structs/pad.h"
#include "structs/hero.h"
#include "game/render/draw.h"
#include "game/system/initonce.h"
#include "game/render/vuchain.h"
#include "asm_functions/shared_levels.h"
#include "data/executable.h"
#include "data/shared_levels.h"
#include "game/moby/mobyutil.h"
#include "overlays/shared/moby_ground_collision.h"
#include "enums/level.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/hero_steering_and_tilt.h"
#include "game/ui/hud.h"
#include "game/system/stash.h"
#include "game/audio/music.h"
#include "game/ui/help.h"
#include "core/libc/sprintf.h"
#include "overlays/shared/debug_menu_and_text.h"
#include "overlays/shared/particle_type_registry.h"
#include "overlays/shared/frame_counts.h"
#include "enums/hero_state.h"
#include "structs/hud.h"
#include "structs/moby_array.h"
#include "structs/item_def.h"
#include "structs/vendor.h"
#include "structs/gs_packet.h"
#include "enums/hud_icon.h"
extern void hud_frame(HudElement *, int, int, int, int, int);
extern Hero g_hero;
extern char item_available[];
extern int weapon_ammo_counts[];

/* The part of the level's menu system that this file uses. */
typedef struct {
    char pad[16];
    int unpack_buffer; /* 0x10 packed data is fetched to here */
    char pad2[240];
    int bank_memory; /* 0x104 */
} MenuBankMemory;
extern HudState hud_state_lvl NOT_SDA;
extern MenuBankMemory level_menu_system __attribute__((section(".data")));
extern int hud_bank_1_packed_size __attribute__((section(".data")));
extern int hud_bank_3_packed_size __attribute__((section(".data")));
extern int hud_bank_4_packed_size __attribute__((section(".data")));
extern int hud_bank_5_packed_size __attribute__((section(".data")));

/* ---- Pictures of the HUD in memory, and which mobys are in use ---- */

/* Unpacks HUD banks into the memory of the menus: banks 0 and 2 always, 3 in modes 0 and 2, and 4 in modes 1 and 2.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_hud_00234fd0.c, FUN_L00_00234fd0. */
void unpack_hud_banks(int mode) {
    HudState *hud = &hud_state_lvl;
    int memory = level_menu_system.bank_memory;
    int packed = level_menu_system.unpack_buffer;
    {
        int size;
        if ((size = hud->header->bank_size[0])) {
            stash_receive_data(packed, hud->header->bank_packed[0], 0, hud_bank_1_packed_size / 16, 0);
            fast_decompress(packed, memory);
            LinkHudBank(0, memory);
            memory += size;
        }
    }
    {
        int size;
        if ((size = hud->header->bank_size[2])) {
            stash_receive_data(packed, hud->header->bank_packed[2], 0, hud_bank_3_packed_size / 16, 0);
            fast_decompress(packed, memory);
            LinkHudBank(2, memory);
            memory += size;
        }
    }
    if (mode == 0 || mode == 2) {
        {
            int size;
            if ((size = hud->header->bank_size[3])) {
                stash_receive_data(packed, hud->header->bank_packed[3], 0, hud_bank_4_packed_size / 16, 0);
                fast_decompress(packed, memory);
                LinkHudBank(3, memory);
                memory += size;
            }
        }
    }
    if ((unsigned)(mode - 1) < 2) {
        HudState *hud = &hud_state_lvl;
        if (hud->header->bank_size[4]) {
            stash_receive_data(packed, hud->header->bank_packed[4], 0, hud_bank_5_packed_size / 16, 0);
            fast_decompress(packed, memory);
            LinkHudBank(4, memory);
        }
    }
}
/* A HUD bank leaves memory: its addresses become offsets again (LinkHudBank the other way). For bank 0 it also forgets
   where its images are in GS memory.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_hud_00234fd0.c, FUN_L00_00235310. */
void unlink_hud_bank(int bank) {
    int address = hud_state_lvl.header->bank_address[bank];
    int i, j, start, end;
    if (bank == 0) {
        for (j = 0; j < hud_state_lvl.header->image_ends[0]; j++) {
            hud_state_lvl.images[j].gs_block = 0;
        }
    }
    if (bank)
        start = hud_state_lvl.header->palette_ends[bank - 1];
    else
        start = 0;
    end = hud_state_lvl.header->palette_ends[bank];
    for (i = start; i < end; i++) {
        hud_state_lvl.palettes[i].data -= address;
        hud_state_lvl.palettes[i].data |= HUD_NOT_LOADED;
    }
    if (bank)
        start = hud_state_lvl.header->image_ends[bank - 1];
    else
        start = 0;
    end = hud_state_lvl.header->image_ends[bank];
    for (i = start; i < end; i++) {
        hud_state_lvl.images[i].data -= address;
        hud_state_lvl.images[i].data |= HUD_NOT_LOADED;
    }
    hud_state_lvl.header->bank_address[bank] = 0;
}
extern MobyArrayInUse moby_array_start MACRO_ADDR;
extern MobyArrayWaiting l00_inactive_moby_array_start MACRO_ADDR;
extern int l00_active_moby_context_selector SDATA(l00_active_moby_context_selector);

/* A level can have two arrays of mobys: the one in use, and another one that waits. This makes array `context` (0 or 1)
   the one in use, by swapping the four addresses of the two: the start, the end of the mobys of the level, the last
   one and the end of the memory.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/ui/hud/00234fd0.c, FUN_L00_00235668. */
void select_moby_context(int context) {
    int in_use = l00_active_moby_context_selector;

    if (context != in_use) {
        Moby *old, *start, *level_end, *last;
        void *memory_end, *old_memory_end;

        old = moby_array_start.start;
        start = l00_inactive_moby_array_start.start;
        l00_inactive_moby_array_start.start = old;
        old = moby_array_start.level_end;
        level_end = l00_inactive_moby_array_start.level_end;
        l00_inactive_moby_array_start.level_end = old;
        old = moby_array_start.last;
        last = l00_inactive_moby_array_start.last;
        old_memory_end = moby_array_start.memory_end;
        memory_end = l00_inactive_moby_array_start.memory_end;
        l00_active_moby_context_selector = in_use ^ 1;
        moby_array_start.start = start;
        moby_array_start.level_end = level_end;
        moby_array_start.last = last;
        l00_inactive_moby_array_start.last = old;
        moby_array_start.memory_end = memory_end;
        l00_inactive_moby_array_start.memory_end = old_memory_end;
    }
}

/* ---- Where an element is ---- */

extern HudElement hud_elements[];

/* Empties all HUD elements at once: init_hud (src/game/ui/hud.c) for a level. */
void empty_hud(void) {
    int i;

    for (i = 0; i < HUD_ELEMENT_COUNT; i++) {
        show_hud_element(i, HUD_NO_ICON, 0, 0, 0, 0, 1);
        hud_elements[i].timer = 0;
        hud_elements[i].slide = HUD_SLIDE_HIDDEN;
        start_hud_element(&hud_elements[i]);
    }
}

/* Moves x, y from the anchor of the element to its upper left corner. With HUD_ANCHOR_BOTTOM y is already its upper
   edge. Returns 0. */
int hud_corner_from_anchor(HudElement *rec, int *x, int *y) {
    int w = rec->w;
    int h = rec->h;
    int anchor = rec->anchor;

    if ((anchor ^ HUD_ANCHOR_TOP) & HUD_ANCHOR_TOP) { /* KEPT: not just !(anchor & HUD_ANCHOR_TOP) */
        if (!(anchor & HUD_ANCHOR_BOTTOM)) {
            *y -= h >> 1;
        }
    }
    if (!(rec->anchor & HUD_ANCHOR_LEFT)) {
        if (rec->anchor & HUD_ANCHOR_RIGHT) {
            *x -= w;
        } else {
            *x -= w >> 1;
        }
    }
    return 0;
}

extern int truncate_float_to_s32(float);
extern float hud_slide_timer_active_scales[];
extern float hud_slide_timer_inactive_scales[];

/* Moves x, y off the screen by how far the element has slid out, over the side it is anchored to. t is its slide, and d
   a delay in the same steps. The ways in and out have their own curves. */
void apply_hud_slide_offset(HudElement *e, int *x, int *y, int t, int d) {
    int dx = 0;
    int dy = 0;
    float s;

    if (e->timer != 0) {
        t -= d;
    } else {
        t += d;
    }
    if (t < 0) {
        t = 0;
    }
    if (t > HUD_SLIDE_SHOWN - 1) {
        t = HUD_SLIDE_SHOWN - 1;
    }
    if (e->timer != 0) {
        s = hud_slide_timer_active_scales[t];
    } else {
        s = hud_slide_timer_inactive_scales[t];
    }
    if (e->anchor & HUD_ANCHOR_TOP) {
        dy = -truncate_float_to_s32(s * (IntToFloat(e->h) + 52.0f) + 0.5f);
    } else if (e->anchor & HUD_ANCHOR_BOTTOM) {
        dy = truncate_float_to_s32(s * (IntToFloat(e->h) + 52.0f) + 0.5f);
    } else if (e->anchor & HUD_ANCHOR_LEFT) {
        dx = -truncate_float_to_s32(s * (IntToFloat(e->w) + 20.0f) + 0.5f);
    } else if (e->anchor & HUD_ANCHOR_RIGHT) {
        dx = truncate_float_to_s32(s * (IntToFloat(e->w) + 20.0f) + 0.5f);
    }
    *x += dx;
    *y += dy;
}

/* ---- Counters ---- */

/* The first number of a counter, at once, and its size: the icon with room for as many digits as max has, under it when
   the element is at the left or the right in the middle, else next to it. */
void init_hud_counter_value_and_size(HudElement *e) {
    int *value = e->value;
    int more_digits;
    int rest, anchor, h;
    if (value && !((int)value & 3)) {
        e->target = *value;
        if (e->max < e->target)
            e->target = e->max;
        e->shown = e->target;
    } else {
        e->target = 99999;
        e->shown = 99999;
    }
    rest = e->max;
    more_digits = 0;
    anchor = e->anchor;
    h = e->h;
    while (rest >= 10) {
        rest /= 10;
        more_digits++;
    }
    if (!(anchor & (HUD_ANCHOR_TOP | HUD_ANCHOR_BOTTOM)) && (anchor & (HUD_ANCHOR_LEFT | HUD_ANCHOR_RIGHT))) {
        e->h = h + (more_digits + 1) * 12;
        if (e->w < 14)
            e->w = 14;
    } else {
        if (h < 12)
            e->h = 12;
        e->w += (more_digits + 1) * 14;
    }
}
/* Not a function: the end of the one before it. */
INCLUDE_ASM("asm/overlays", func_L00_002366DC);

/* init function of a counter element: shows it for 180 ticks and 30 frames, with the number at once. */
void init_hud_counter(HudElement *e) {
    e->timer = scale_ticks(180) + 30;
    e->anim.x_offset = 0;
    e->anim.y_offset = 0;
    init_hud_counter_value_and_size(e);
}
/* init_hud_counter for a 32 x 32 element. */
void init_hud_counter_32x32(HudElement *e) {
    e->timer = scale_ticks(180) + 30;
    e->anim.x_offset = 0;
    e->anim.y_offset = 0;
    e->w = 32;
    e->h = 32;
    init_hud_counter_value_and_size(e);
}
/* Shows the element with this id for at least frames more. Returns 0, or 1 when there is none or it waits to change. */
int hud_keep_visible(int id, int frames) {
    int i;
    int r;
    HudElement *e;
    r = 1;
    for (i = 0; i < HUD_ELEMENT_COUNT; i++) {
        if (hud_elements[i].id == id)
            break;
    }
    if (i < HUD_ELEMENT_COUNT && hud_elements[i].pending == 0) {
        e = hud_elements + i;
        e->timer = (frames < e->timer) ? e->timer : frames;
        return 0;
    }
    return 1;
}

/* update function of a counter that runs: the number on the screen goes to the real one, faster the further it is, and
   a change keeps it visible for 180 ticks more. Its panel and then its text fade in and out. */
void Hud_UpdateCounter(HudElement *e) {
    unsigned char *fade = e->fade;
    int value;
    int max;
    int distance;
    int speed;
    int difference;
    unsigned char steps;

    if (e->value != 0) {
        value = *e->value;
        max = e->max;
        if (value < 0) {
            value = 0;
        }
        e->target = value;
        if (max < value) {
            e->target = max;
        }
    }
    if (e->shown != e->target) {
        e->timer = scale_ticks(180);
        if (e->slide >= HUD_SLIDE_SHOWN) {
            difference = e->shown - e->target;
            distance = difference;
            distance = distance < 0 ? -distance : distance;
            if (distance != 0) {
                speed = truncate_float_to_s32(square_root(IntToFloat(distance) / 25.0f) * 5.0f);
                speed = speed < distance * scale_ticks(2) / scale_ticks(10)
                            ? distance * scale_ticks(2) / scale_ticks(10)
                            : speed;
                if (speed >= 122) {
                    speed = 121;
                } else if (speed <= 0) {
                    speed = 1;
                }
                /* fade[3] collects steps: each two ticks' worth is one more or less on the screen. */
                fade[3] += speed;
                steps = fade[3];
                if (scale_ticks(2) < steps) {
                    speed = fade[3] / scale_ticks(2);
                    if (e->target < e->shown) {
                        e->shown = e->shown - speed;
                    } else {
                        e->shown = e->shown + speed;
                    }
                    fade[3] -= speed * scale_ticks(2);
                }
            }
        }
    }
    if (e->timer >= scale_ticks(5)) {
        if (fade[0] < scale_ticks(8)) {
            fade[0]++;
        } else if (fade[1] < scale_ticks(8)) {
            fade[1]++;
        }
    } else {
        if (fade[1] != 0 || fade[0] != 0) {
            e->slide = 1;
        }
        if (fade[1] != 0) {
            fade[1]--;
        } else if (fade[0] != 0) {
            fade[0]--;
        }
    }
    update_hud_animation_frame(&e->anim);
}
extern int update_hud_animation_frame(HudIconAnim *);

/* update function of a counter that does not run: like Hud_UpdateCounter, but the number on the screen changes at once,
   when the element has slid in all the way. */
void update_hud_counter_at_once(HudElement *e) {
    unsigned char *fade = e->fade;
    int value;
    int max;

    if (e->value != 0) {
        value = *e->value;
        max = e->max;
        if (value < 0) {
            value = 0;
        }
        e->target = value;
        if (max < value) {
            e->target = max;
        }
    }
    if (e->shown != e->target) {
        e->timer = scale_ticks(180);
        if (e->slide >= HUD_SLIDE_SHOWN) {
            e->shown = e->target;
        }
    }
    if (e->timer >= scale_ticks(5)) {
        if (fade[0] < scale_ticks(8)) {
            fade[0]++;
        } else if (fade[1] < scale_ticks(8)) {
            fade[1]++;
        }
    } else {
        if (fade[1] != 0 || fade[0] != 0) {
            e->slide = 1;
        }
        if (fade[1] != 0) {
            fade[1]--;
        } else if (fade[0] != 0) {
            fade[0]--;
        }
    }
    update_hud_animation_frame(&e->anim);
}

/* ---- Meters of air and Morph-o-Ray ---- */

/* A bubble in the meters of air and of the Morph-o-Ray: its place from the middle of the tube, and how it moves. */
typedef struct HudBubble {
    float x;
    float y;
    float speed_x;
    float speed_y;
} HudBubble;

#define HUD_BUBBLE_COUNT 100
/* Half the width and the height of the tube, in the units of the bubbles. */
#define HUD_TUBE_HALF_WIDTH 17.0f
#define HUD_TUBE_HALF_HEIGHT 116.0f
#define HUD_METER_FULL 10000 /* HudElement.max of these two meters */

extern HudBubble hud_bubbles[HUD_BUBBLE_COUNT];
extern float hud_bubble_radius_big SDATA(hud_bubble_radius_big);
extern float hud_bubble_radius_middle SDATA(hud_bubble_radius_middle);
extern float hud_bubble_radius_small SDATA(hud_bubble_radius_small);
extern int hud_bubble_rows SDATA(hud_bubble_rows);

/* init function of the air and Morph-o-Ray meters: strews 100 bubbles over the tube and gives each a speed. 10 are big,
   10 middle and the rest small; but from then on the meters take 10 to 29 as the middle ones. */
void init_hud_bubbles(HudElement *e) {
    int i;
    float radius, low, row_height, high;
    int rows;

    init_hud_counter(e);
    for (i = 0; i < HUD_BUBBLE_COUNT; i++) {
        radius = hud_bubble_radius_big;
        if (i >= 10) {
            radius = hud_bubble_radius_middle;
            if (i >= 20)
                radius = hud_bubble_radius_small;
        }
        rows = hud_bubble_rows;
        row_height = (2.0f * HUD_TUBE_HALF_HEIGHT - (radius + radius)) / (float)rows;
        low = (radius - HUD_TUBE_HALF_HEIGHT) + (float)(i % rows) * row_height;
        high = low + row_height;
        hud_bubbles[i].x = random_float_between(radius - HUD_TUBE_HALF_WIDTH, HUD_TUBE_HALF_WIDTH - radius);
        hud_bubbles[i].y = random_float_between(low, high);
        /* A sum of three random numbers: most bubbles are slow. */
        hud_bubbles[i].speed_x = random_float_between(-0.4f, 0.4f);
        hud_bubbles[i].speed_y = random_float_between(-0.6f, 0.6f);
        hud_bubbles[i].speed_x += random_float_between(-0.4f, 0.4f);
        hud_bubbles[i].speed_y += random_float_between(-0.6f, 0.6f);
        hud_bubbles[i].speed_x += random_float_between(-0.4f, 0.4f);
        hud_bubbles[i].speed_y += random_float_between(-0.6f, 0.6f);
    }
}
extern int rendered_frame_count MACRO_ADDR;

/* update function of the air meter: moves the bubbles, half of them each frame, and turns them round at the walls of
   the tube. The Morph-o-Ray meter has one of its own, update_hud_bubbles_at_once. */
void update_hud_bubbles(HudElement *e) {
    int i;
    int frame;
    int first;
    HudBubble *bubble;

    Hud_UpdateCounter(e);
    frame = rendered_frame_count;
    first = frame - (frame / 2) * 2;
    bubble = &hud_bubbles[first];
    for (i = first; i < HUD_BUBBLE_COUNT; i += 2) {
        float radius;
        float left, top, right, bottom;

        if (i < 10) {
            radius = hud_bubble_radius_big;
        } else if (i < 30) {
            radius = hud_bubble_radius_middle;
        } else {
            radius = hud_bubble_radius_small;
        }
        left = radius - HUD_TUBE_HALF_WIDTH;
        top = radius - HUD_TUBE_HALF_HEIGHT;
        right = -left;
        bottom = -top;
        bubble->x += bubble->speed_x;
        bubble->y += bubble->speed_y;
        if (bubble->x < left) {
            bubble->x = left;
            bubble->speed_x = -bubble->speed_x;
        }
        if (right < bubble->x) {
            bubble->x = right;
            bubble->speed_x = -bubble->speed_x;
        }
        if (bubble->y < top) {
            bubble->y = top;
            bubble->speed_y = -bubble->speed_y;
        }
        if (bottom < bubble->y) {
            bubble->y = bottom;
            bubble->speed_y = -bubble->speed_y;
        }
        bubble += 2;
    }
}
extern void draw_rotated_hud_sprite(int picture, int x, int y, int w, int h, int alpha);
extern int hud_meter_width SDATA(hud_meter_width);
extern int hud_meter_height SDATA(hud_meter_height);
extern float hud_meter_tube_scale_x SDATA(hud_meter_tube_scale_x);
extern float hud_meter_tube_scale_y SDATA(hud_meter_tube_scale_y);

/* draw function of the air meter: a blue box, the tube, and the bubbles up to the height of the air that is left.
   Under a third the tube blinks each second, with a sound. */
int draw_air_hud_meter(HudElement *e) {
    int x, y, air, i, was_lit, lit, second, bubble_picture, picture, size;
    float scale[4], place[4], big_step[4], middle_step[4], small_step[4], at[4];
    float on_time, sixteen, level, double_size;

    {
        int width = hud_meter_width;
        x = e->x;
        y = e->y;
        e->w = width;
        /* KEPT: a plain copy is stored in another order. */
        {
            int *src = &hud_meter_height;
            int *dst = &e->h;
            __builtin_memcpy(dst, src, 4);
        }
    }
    hud_corner_from_anchor(e, &x, &y);
    apply_hud_slide_offset(e, &x, &y, e->slide, 0);

    /* The inside of the tube, in sixteenths of a pixel. */
    {
        int margin_x = hud_meter_width * 208;
        int margin_y = hud_meter_height * 160;
        int inner_w = hud_meter_width * 608;
        int bottom = hud_meter_height * 3744;
        int left = (x + e->anim.x_offset) << 4;
        int top = (y + e->anim.y_offset) << 4;
        int right;
        left += margin_x / 64;
        top += margin_y / 256;
        right = left + inner_w / 64;
        bottom = top + bottom / 256;
        append_screen_rect_packet(left, top, right, bottom, 0x80684C2F, 1);
    }

    air = e->shown;
    if (air * 3 < HUD_METER_FULL + 1) {
        second = scale_ticks(1);
        on_time = scale_frames(0.75f);
        was_lit = (rendered_frame_count - 1) % (int)((float)second * 60.0f) < (int)(on_time * 60.0f);
    } else {
        was_lit = 0;
    }
    air = e->shown;
    if (air * 3 < HUD_METER_FULL + 1) {
        second = scale_ticks(1);
        on_time = scale_frames(0.75f);
        lit = rendered_frame_count % (int)((float)second * 60.0f) < (int)(on_time * 60.0f);
    } else {
        lit = 0;
    }
    if (!was_lit && lit == 1) {
        play_hero_sound(11, 0);
    }
    size = 0;
    picture = GetIconFrame(e->icon, lit);
    sixteen = 16.0f;
    double_size = 32.0f;
    draw_rotated_hud_sprite(picture, x + e->anim.x_offset, y + e->anim.y_offset, hud_meter_width, hud_meter_height,
                            128);

    /* From the units of the bubbles to sixteenths of a pixel. */
    {
        float middle_x, middle_y, unit_x, unit_y;
        unit_x = (hud_meter_width * hud_meter_tube_scale_x * 0.5f) / HUD_TUBE_HALF_WIDTH;
        unit_y = -(hud_meter_height * hud_meter_tube_scale_y * 0.5f) / HUD_TUBE_HALF_HEIGHT;
        scale[2] = 1.0f;
        scale[3] = 1.0f;
        middle_x = hud_meter_width * hud_meter_tube_scale_x * 0.5f + (x + e->anim.x_offset);
        middle_y = hud_meter_height * hud_meter_tube_scale_y * 0.5f + (y + e->anim.y_offset);
        place[0] = (middle_x + (1.0f - hud_meter_tube_scale_x) * 0.5f * hud_meter_width) * sixteen;
        place[1] = (middle_y + (1.0f - hud_meter_tube_scale_y) * 0.5f * hud_meter_height) * sixteen;
        place[2] = 0.0f;
        place[3] = 0.0f;
        scale[0] = unit_x * sixteen;
        scale[1] = unit_y * sixteen;
    }
    level = (float)(HUD_METER_FULL - e->shown) / (float)HUD_METER_FULL;
    level = HUD_TUBE_HALF_HEIGHT - (level + level) * HUD_TUBE_HALF_HEIGHT;
    bubble_picture = GetIconFrame(e->icon, 2);

    /* place is where the corner of a bubble goes, so it moves when the size of the bubbles changes. */
    clear_vector(big_step);
    clear_vector(middle_step);
    clear_vector(small_step);
    {
        float a = hud_bubble_radius_big;
        float middle = hud_bubble_radius_middle;
        float b = hud_bubble_radius_small;
        float big = a * sixteen;
        a = middle - a;
        b = b - middle;
        big_step[0] = big;
        big_step[1] = big;
        a = a * sixteen;
        middle_step[0] = a;
        middle_step[1] = a;
        b = b * sixteen;
        small_step[0] = b;
        small_step[1] = b;
    }

    for (i = 0; i < HUD_BUBBLE_COUNT; i++) {
        if (i == 0) {
            float radius;
            FastVecSub(place, place, big_step);
            radius = hud_bubble_radius_big;
            size = (int)(radius * double_size);
            level = level + radius;
        } else if (i == 10) {
            float radius, before, pixels;
            FastVecSub(place, place, middle_step);
            radius = hud_bubble_radius_middle;
            before = hud_bubble_radius_big;
            pixels = radius * double_size;
            radius = radius - before;
            size = (int)pixels;
            level = level + radius;
        } else if (i == 30) {
            float radius, before, pixels;
            FastVecSub(place, place, small_step);
            radius = hud_bubble_radius_small;
            before = hud_bubble_radius_middle;
            pixels = radius * double_size;
            radius = radius - before;
            size = (int)pixels;
            level = level + radius;
        }
        if (level < hud_bubbles[i].y)
            continue;
        vec_mul_components(at, &hud_bubbles[i], scale);
        FastVecAdd(at, at, place);
        draw_hud_sprite_subpixel(bubble_picture, (int)at[0], (int)at[1], size, size, 128);
    }
    return e->w;
}
/* draw function of the Morph-o-Ray meter, how far a target is on its way to a chicken: the tube and the bubbles, all of
   them big. */
int draw_morphoray_hud_meter(HudElement *e) {
    float scale[4], place[4], big_step[4], middle_step[4], small_step[4], at[4];
    int x, y;
    float level;
    int picture, size, i;

    {
        int width = hud_meter_width;
        x = e->x;
        y = e->y;
        e->w = width;
        /* KEPT: a plain copy is stored in another order. */
        {
            int *src = &hud_meter_height;
            int *dst = &e->h;
            __builtin_memcpy(dst, src, 4);
        }
    }
    hud_corner_from_anchor(e, &x, &y);
    apply_hud_slide_offset(e, &x, &y, e->slide, 0);
    picture = GetIconFrame(e->icon, 0);
    draw_rotated_hud_sprite(picture, x + e->anim.x_offset, y + e->anim.y_offset, hud_meter_width, hud_meter_height,
                            128);
    /* From the units of the bubbles to sixteenths of a pixel. */
    {
        float middle_x, middle_y, unit_x, unit_y;
        unit_x = (hud_meter_width * hud_meter_tube_scale_x * 0.5f) / HUD_TUBE_HALF_WIDTH;
        unit_y = -(hud_meter_height * hud_meter_tube_scale_y * 0.5f) / HUD_TUBE_HALF_HEIGHT;
        scale[2] = 1.0f;
        scale[3] = 1.0f;
        middle_x = hud_meter_width * hud_meter_tube_scale_x * 0.5f + (x + e->anim.x_offset);
        middle_y = hud_meter_height * hud_meter_tube_scale_y * 0.5f + (y + e->anim.y_offset);
        place[0] = (middle_x + (1.0f - hud_meter_tube_scale_x) * 0.5f * hud_meter_width) * 16.0f;
        place[1] = (middle_y + (1.0f - hud_meter_tube_scale_y) * 0.5f * hud_meter_height) * 16.0f;
        place[2] = 0.0f;
        place[3] = 0.0f;
        scale[0] = unit_x * 16.0f;
        scale[1] = unit_y * 16.0f;
    }
    level = (HUD_METER_FULL - e->shown) / (float)HUD_METER_FULL;
    level = HUD_TUBE_HALF_HEIGHT - (level + level) * HUD_TUBE_HALF_HEIGHT;
    picture = GetIconFrame(e->icon, 1);
    clear_vector(big_step);
    clear_vector(middle_step);
    clear_vector(small_step);
    big_step[1] = big_step[0] = hud_bubble_radius_big * 16.0f;
    middle_step[1] = middle_step[0] = (hud_bubble_radius_middle - hud_bubble_radius_big) * 16.0f;
    small_step[1] = small_step[0] = (hud_bubble_radius_small - hud_bubble_radius_middle) * 16.0f;
    size = 0;
    for (i = 0; i < HUD_BUBBLE_COUNT; i++) {
        if (i == 0) {
            FastVecSub(place, place, big_step);
            size = (int)(hud_bubble_radius_big * 32.0f);
            level += hud_bubble_radius_big;
        }
        if (level < hud_bubbles[i].y)
            continue;
        vec_mul_components(at, &hud_bubbles[i], scale);
        FastVecAdd(at, at, place);
        draw_hud_sprite_subpixel(picture, (int)at[0], (int)at[1], size, size, 128);
    }
    return e->w;
}

/* ---- Short counter, and the line of text ---- */

/* init_hud_counter_32x32 that stays for only 10 ticks and 30 frames. */
void init_hud_counter_short(HudElement *e) {
    e->timer = scale_ticks(10) + 30;
    e->anim.x_offset = 0;
    e->anim.y_offset = 0;
    e->w = 32;
    e->h = 32;
    init_hud_counter_value_and_size(e);
}
/* update function of an element that only has to show its number. A level has more of these small functions
   that only call another one. The project gives them all this symbol; the header has names for some. */
void call_through_wrapper(HudElement *e) {
    Hud_UpdateCounter(e);
}
extern int pal_mode MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern int race_record_panel_end_y MACRO_ADDR;
extern int hud_text_panel_y SDATA(hud_text_panel_y);
extern unsigned char hud_text_panel_string[];
extern Vec4A hero_pos;
extern int race_best_times[] MACRO_ADDR;
extern int race_best_records[] MACRO_ADDR;
extern const char hud_text_panel_time_format[];
extern const char hud_text_panel_score_format[];
/* draw function of the line of text at the bottom (the messages of the characters and the signs): one line, or two when
   there is a 1 in it, in a panel that is as wide as the longest. At the start of a hoverboard race it also shows the
   best time and the best score under it. */
int draw_text_hud(HudElement *e) {
    int w1, picture, left1, y, i, width, left, w2, left2, alpha, color, text_color, level, time, score, minute, second,
        hundredths, seconds, minutes;
    float open;
    Vec4A starts[2];
    Vec4A start;
    char text[64];
    int text_y;
    void *start_pos;
    unsigned char *fade = e->fade;

    if (pal_mode != 0) {
        y = hud_text_panel_y + 10;
    } else {
        y = hud_text_panel_y + 18;
    }
    open = IntToFloat(*fade);
    open /= scale_frames(8.0f);
    if (open < 0.0f)
        open = 0.0f;
    if (open > 1.0f)
        open = 1.0f;
    text_y = y + 8;
    i = 0;
    alpha = truncate_float_to_s32(open * 128.0f);
    color = (alpha << 24) | 0x40f040; /* light green */
    if (hud_text_panel_string[0] >= 2) {
        do {
            i++;
        } while (hud_text_panel_string[i] >= 2 && i < 128);
    }
    if (hud_text_panel_string[i] == 1) {
        hud_text_panel_string[i] = 0;
        w1 = measure_text_width_regular((const char *)hud_text_panel_string, -1);
        left1 = 224 - (w1 >> 1);
        w2 = measure_text_width_regular((const char *)&hud_text_panel_string[1] + i, -1);
        left2 = 224 - (w2 >> 1);
        if (left1 >= left2) {
            left = left2;
            width = w2;
        } else {
            left = left1;
            width = w1;
        }
        draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 0), left + 32, y, width, 54, alpha);
        text_color = color;
        draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 1), left, y, 32, 54, alpha);
        picture = GetIconFrame(HUD_ICON_TEXT_FRAME, 1);
        {
            int right = width + 32;
            draw_hud_sprite_flipped(picture, left + right, y, 32, 54, alpha);
        }
        FontPrintCenter(256, text_y, text_color, hud_text_panel_string, -1);
        FontPrintCenter(256, y + 27, text_color, &hud_text_panel_string[1] + i, -1);
    } else {
        int w, x;
        w = measure_text_width_regular((const char *)hud_text_panel_string, -1);
        x = 224 - (w >> 1);
        draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 1), x, y, 32, 32, alpha);
        draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 0), x + 32, y, w, 32, alpha);
        picture = GetIconFrame(HUD_ICON_TEXT_FRAME, 1);
        {
            int right = w + 32;
            draw_hud_sprite_flipped(picture, x + right, y, 32, 32, alpha);
        }
        FontPrintCenter(256, text_y, color, hud_text_panel_string, -1);
    }
    level = g_current_level_index;
    if (level == LEVEL_RILGAR || level == LEVEL_KALEBO3) {
        *(VecQuad *)&starts[0] = 0;
        *(VecQuad *)&starts[1] = 0;
        starts[0].x = 294.5f;
        starts[0].y = 225.4f;
        starts[0].z = 100.0f;
        starts[1].x = 115.7f;
        starts[1].y = 287.0f;
        starts[1].z = 119.5f;
        if (level == LEVEL_RILGAR) {
            qcopy(&start, &starts[0]);
        } else {
            qcopy(&start, &starts[1]);
        }
        start_pos = &start;
        if (fast_vec_dist(&hero_pos, start_pos) < 5.0f) {
            race_record_panel_end_y = y + 100;
            time = race_best_times[g_current_level_index == LEVEL_KALEBO3 ? 1 : 0];
            score = race_best_records[g_current_level_index == LEVEL_KALEBO3 ? 1 : 0];
            if (time != 0) {
                minute = pal_mode != 0 ? 50 * 60 : 60 * 60;
                second = minute / 60;
                minutes = time / minute;
                hundredths = time - minutes * minute;
                seconds = hundredths / second;
                hundredths = (hundredths - seconds * second) * 100 / second;
                sprintf(text, hud_text_panel_time_format, msg_string(TEXT_BEST_TIME), minutes, seconds, hundredths);
                draw_framed_text(256, y + 40, color, text);
                if (score != 0) {
                    sprintf(text, hud_text_panel_score_format, msg_string(TEXT_BEST_SCORE), score);
                    draw_framed_text(256, y + 72, color, text);
                }
            }
        }
    }
    return e->w;
}

/* ---- Suck Cannon gauge ---- */

extern unsigned char gGoldSuckCannon NOT_SDA;

/* update function of the Suck Cannon gauge: Hud_UpdateCounter with room for 5, or 10 for the gold one. It stays up
   while the hero holds the cannon. */
void update_suck_cannon_hud_gauge(HudElement *e) {
    struct Hero *hero;

    Hud_UpdateCounter(e);
    if (gGoldSuckCannon != 0) {
        e->max = 10;
    } else {
        e->max = 5;
    }
    hero = &g_hero;
    if (hero->items[0].item_id == ITEM_SUCK_CANNON && hero->vehicle_mode == HERO_AS_RATCHET) {
        e->timer = scale_ticks(120) + 30;
    } else if (e->timer > 30) {
        e->timer = 30;
    }
}
/* draw function of the Suck Cannon gauge: the tube with a blue-green bar in it, cut in pieces, one for each thing in
   the cannon. All in sixteenths of a pixel. */
int draw_suck_cannon_hud_gauge(HudElement *e) {
    int pos[2];
    int left, top, right, bottom, a, b, c, step, i;
    {
        int width = hud_meter_width;
        pos[0] = e->x;
        pos[1] = e->y;
        e->w = width;
        /* KEPT: a plain copy is stored in another order. */
        {
            int *src = &hud_meter_height;
            int *dst = &e->h;
            __builtin_memcpy(dst, src, 4);
        }
    }
    hud_corner_from_anchor(e, &pos[0], &pos[1]);
    apply_hud_slide_offset(e, &pos[0], &pos[1], e->slide, 0);
    a = hud_meter_width * 208;
    b = hud_meter_height * 160;
    c = hud_meter_width * 608;
    bottom = hud_meter_height * 3744;
    left = (pos[0] + e->anim.x_offset) << 4;
    top = (pos[1] + e->anim.y_offset) << 4;
    left += a / 64;
    top += b / 256;
    right = left + c / 64;
    bottom = top + bottom / 256;
    append_screen_rect_packet(left, top, right, bottom, 0x80000000, 1);
    /* The bar, from the bottom up. */
    {
        int inner_h = hud_meter_height * 3744;
        b = hud_meter_height;
        top = (pos[1] + e->anim.y_offset) << 4;
        top += (b * 3904) / 256;
        c = (e->shown * inner_h) / (e->max << 8);
        append_screen_rect_packet(left, top, right, top - c, 0x80829E00, 1);
    }
    /* A black line of two pixels between the pieces. */
    i = 1;
    if (i < e->shown)
        do {
            int height = hud_meter_height;
            top = (pos[1] + e->anim.y_offset) << 4;
            top += (height * 3904) / 256;
            step = hud_meter_height * 3744;
            step = i * step / (e->max << 8);
            i++;
            top -= step;
            top -= 16;
            append_screen_rect_packet(left, top, right, top + 32, 0x80000000, 1);
        } while (i < e->shown);
    a = GetIconFrame(e->icon, 0);
    draw_rotated_hud_sprite(a, pos[0] + e->anim.x_offset, pos[1] + e->anim.y_offset, hud_meter_width, hud_meter_height,
                            128);
    return e->w;
}

/* ---- Weapon ring ---- */

/* Both rings use these. */
extern int quick_select_slot_count MACRO_ADDR;
extern HudRingSlot **hud_selector_slot_tables MACRO_ADDR; /* one table for each page */
extern HudRingSlot quick_select_slots[8];
extern ItemDef item_defs[];
extern int quick_select_width SDATA(quick_select_width);
extern int quick_select_height SDATA(quick_select_height);
extern int quick_select_page SDATA(quick_select_page);
extern unsigned char help_stats_base[] NOT_SDA;

/* init function of the weapon ring: fills its eight slots from the items the player put there.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_text_002377b8.c, FUN_L00_00237ae8. */
void init_quick_select(HudElement *e) {
    int i, width, height;
    HudRingSlot *slot;
    int *item;
    ItemDef *defs;
    quick_select_slot_count = 8;
    /* The list of tables (one) comes 12 bytes after quick_select_page. */
    hud_selector_slot_tables = (HudRingSlot **)(&quick_select_page + 3);
    width = quick_select_width;
    height = quick_select_height;
    e->anim.x_offset = 0;
    e->anim.y_offset = 0;
    e->h = height;
    e->w = width;
    e->shown = -2;
    e->target = scale_ticks(30);
    *(int *)e->fade = 0; /* KEPT: all four at once */
    quick_select_page = 0;
    slot = quick_select_slots;
    defs = item_defs;
    item = (int *)VIA_BASE(quick_select_items);
    for (i = 7; i >= 0; i--) {
        slot->choice = *item;
        slot->icon = defs[*item].icon;
        item++;
        slot++;
    }
}

extern PadState g_controller_state;
extern int hud_selector_fade_steps SDATA(hud_selector_fade_steps);
extern int quick_select_last_slot_gp SDATA(quick_select_last_slot);
extern int quick_select_last_state MACRO_ADDR;
extern int quick_select_close_frame MACRO_ADDR;

extern MoveUsage usage_stats[];
extern VendorItemPrice item_price_table[];
extern u8 hud_item_selector_close_timer[];
extern float quick_select_snap_margin SDATA(quick_select_snap_margin);
extern float quick_select_slot_angle_offset SDATA(quick_select_slot_angle_offset);
extern int quick_select_first_left_slot;
extern int quick_select_first_right_slot;
extern int quick_select_first_up_slot;
extern int quick_select_first_down_slot;
extern int gameplay_event_frame_count MACRO_ADDR;

/* update function of the weapon ring. While Triangle is held, the left stick or the arrows choose a slot. Once it is
   let go the ring fades out, and the hero takes the item of the slot; the Drone Device refills its drones instead.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/ui/text/002377b8.c,
   FUN_L00_00237ba0. */
void update_quick_select(HudElement *e) {
    float x, y, push, stick_angle, angle, place, old_angle;
    int old, turn, slot, next, item;
    u8 *fade = e->fade;

    e->timer = scale_ticks(180);
    e->slide = HUD_SLIDE_SHOWN;
    if (FastDecTimer(hud_item_selector_close_timer))
        g_controller_state.mode = 2;
    x = g_controller_state.analog_unmasked[2];
    y = g_controller_state.analog_unmasked[3];
    push = square_root(x * x + y * y);
    if (push != 0.0f) {
        x /= push;
        y /= push;
    }
    stick_angle = fast_atan2(x, y);
    if ((e->target >> 24) == 0) {
        if ((g_controller_state.pressed_unmasked & PAD_DIRECTIONS) || push < 0.5f || --e->target == -1) {
            e->shown = -1;
            e->target = HUD_RING_READY;
        }
    }
    turn = 0;
    old = e->shown;
    if ((e->target >> 24) == 1 && (g_controller_state.held_unmasked & PAD_TRIANGLE)) {
        if (push > 0.9f) {
            angle = stick_angle + DEG(180) + DEG(180) + DEG(90) + DEG(180) / (float)quick_select_slot_count;
            place = angle * ((float)quick_select_slot_count / DEG(360));
            old_angle = (float)old * DEG(360) / IntToFloat(quick_select_slot_count) - DEG(180);
            /* Only when the stick is well out of the old slot. */
            if (old == -1 || FastDiffRots(old_angle, FastSubRots(stick_angle, DEG(90))) > DEG(33.75)) {
                slot = (int)place % quick_select_slot_count;
                /* The straight slots are harder to hit: near their edges the diagonal one next to it counts. */
                if (((slot ^ 1) & 1)) {
                    float part = place - (float)truncate_float_to_s32(place);
                    if (part > 1.0f - quick_select_snap_margin)
                        slot++;
                    else if (part < quick_select_snap_margin)
                        slot--;
                    slot = (slot + quick_select_slot_count) % quick_select_slot_count;
                }
                e->shown = slot;
                turn = -1;
                quick_select_slot_angle_offset = FastNormalizeAngle(angle - ((float)slot * DEG(45) + DEG(22.5)));
                if (quick_select_slot_angle_offset > 0.0f)
                    turn = 1;
            }
        } else if (g_controller_state.stick_moved == 0 && (g_controller_state.pressed_unmasked & PAD_DIRECTIONS)) {
            int to;
            to = old;
            if (g_controller_state.pressed_unmasked & PAD_UP) {
                int t;
                if (to == -1)
                    t = quick_select_first_up_slot;
                else
                    t = hud_selector_slot_tables[quick_select_page][to].up;
                to = t;
            }
            if (g_controller_state.pressed_unmasked & PAD_DOWN) {
                int t;
                if (to == -1)
                    t = quick_select_first_down_slot;
                else
                    t = hud_selector_slot_tables[quick_select_page][to].down;
                to = t;
            }
            if (g_controller_state.pressed_unmasked & PAD_LEFT) {
                int t;
                if (to == -1)
                    t = quick_select_first_left_slot;
                else
                    t = hud_selector_slot_tables[quick_select_page][to].left;
                to = t;
            }
            if (g_controller_state.pressed_unmasked & PAD_RIGHT) {
                int t;
                if (to == -1)
                    t = quick_select_first_right_slot;
                else
                    t = hud_selector_slot_tables[quick_select_page][to].right;
                to = t;
            }
            e->shown = to;
        }
        /* An empty slot: the one next to it, on the side that the stick leans to. */
        {
            HudRingSlot *slots = hud_selector_slot_tables[quick_select_page];
            int now = e->shown;
            if (slots[now].icon == 0 && turn != 0) {
                next = (now + turn) % quick_select_slot_count;
                if (slots[next].icon != 0)
                    e->shown = next;
            }
        }
    }
    if (e->shown != old)
        fade[1] = 0;
    else if (fade[1] < hud_selector_fade_steps)
        fade[1]++;
    if (!(g_controller_state.held_unmasked & PAD_TRIANGLE)) {
        int chosen = e->shown;
        if (chosen >= 0 && (item = hud_selector_slot_tables[quick_select_page][chosen].choice) != 0) {
            VendorItemPrice *price;
            int row = item;
            if (g_hero.items[0].item_id != item)
                COUNT_USE(usage_stats[USAGE_QUICK_SELECT])
            if (item == ITEM_DRONE_DEVICE)
                g_hero.refill_drones = 1;
            else
                g_hero.pending_item[0] = item;
            price = &item_price_table[row];
            if (price->ammo_price && price->max_ammo < weapon_ammo_counts[item])
                weapon_ammo_counts[item] = price->max_ammo;
        }
        if (fade[0])
            fade[0]--;
    } else if (fade[0] < hud_selector_fade_steps)
        fade[0]++;
    if (fade[0] == 0) {
        {
            int state = e->target;
            int slot = e->shown;
            quick_select_last_slot_gp = slot;
            quick_select_last_state = state;
        }
        remove_hud_item(e->id);
        e->slide = HUD_SLIDE_HIDDEN;
        quick_select_close_frame = rendered_frame_count;
    }
}
extern unsigned char screen_globals_base[];
extern int quick_select_pulse_period SDATA(quick_select_pulse_period);
extern float quick_select_ring_radius SDATA(quick_select_ring_radius);
extern float quick_select_ring_aspect SDATA(quick_select_ring_aspect);
extern float quick_select_unselected_alpha_scale SDATA(quick_select_unselected_alpha_scale);
extern int quick_select_center_x SDATA(quick_select_center_x);
extern int quick_select_center_y SDATA(quick_select_center_y);
extern int quick_select_title_color_from SDATA(quick_select_title_color_from);
extern int quick_select_title_color_to SDATA(quick_select_title_color_to);
extern int quick_select_shadow_color_from SDATA(quick_select_shadow_color_from);
extern int quick_select_shadow_color_to SDATA(quick_select_shadow_color_to);
extern int quick_select_no_ammo_color_from SDATA(quick_select_no_ammo_color_from);
extern int quick_select_no_ammo_color_to SDATA(quick_select_no_ammo_color_to);
extern int quick_select_ammo_color_from SDATA(quick_select_ammo_color_from);
extern int quick_select_ammo_color_to SDATA(quick_select_ammo_color_to);
extern int quick_select_title_y_with_ammo SDATA(quick_select_title_y_with_ammo);
extern int quick_select_title_y_two_lines SDATA(quick_select_title_y_two_lines);
extern int quick_select_title_y_one_line SDATA(quick_select_title_y_one_line);
extern int level_frame_count MACRO_ADDR;
extern char hud_ammo_format[];
extern char special_item_veldin2_red_lock_down[];

/* draw function of the weapon ring: four mirrored corners, the icon of each slot in a ring with a glow behind the
   chosen one, and in the middle its ammo and its name. A name with a "-" or a space in it goes on two lines. */
int draw_quick_select(HudElement *e) {
    VendorItemPrice *price;
    int x, y, half_w, half_h, alpha;
    int glow_alpha;
    int i, icon_x, icon_y, selected;
    int shadow, text_y, first_length, text_length, j;
    float open, text_open, angle;
    const char *text, *second;
    unsigned char *fade = e->fade;
    char ammo[80];

    open = IntToFloat(fade[0]) / IntToFloat(hud_selector_fade_steps);
    HUD_CLAMP_FADE(open)
    text_open = IntToFloat(fade[1]) / IntToFloat(hud_selector_fade_steps);
    HUD_CLAMP_FADE(text_open)
    /* The glow goes between three quarters and full. */
    {
        float phase, wave, full;
        phase = IntToFloat(level_frame_count % quick_select_pulse_period);
        phase /= IntToFloat(quick_select_pulse_period);
        phase *= 6.28318f;
        wave = FastSin(phase - 3.14159f);
        full = open * 128.0f;
        alpha = truncate_float_to_s32(full);
        wave *= 0.125f;
        wave += 0.875f;
        glow_alpha = truncate_float_to_s32(full * wave);
    }
    x = e->x;
    y = e->y;
    hud_corner_from_anchor(e, &x, &y);
    half_w = quick_select_width / 2;
    half_h = quick_select_height / 2;
    draw_hud_sprite(GetIconFrame(HUD_ICON_SELECTOR_CORNER, 0), x, y, half_w, half_h, alpha);
    draw_hud_sprite(GetIconFrame(HUD_ICON_SELECTOR_CORNER, 0), x + quick_select_width, y + quick_select_height, -half_w,
                    -half_h, alpha);
    draw_hud_sprite(GetIconFrame(HUD_ICON_SELECTOR_CORNER, 0), x + quick_select_width, y, -half_w, half_h, alpha);
    draw_hud_sprite(GetIconFrame(HUD_ICON_SELECTOR_CORNER, 0), x, y + quick_select_height, half_w, -half_h, alpha);
    for (i = 0; i < quick_select_slot_count; i++) {
        angle = FastAddRots(((float)i + (float)i) * DEG(180) / (float)quick_select_slot_count - DEG(180), DEG(90));
        icon_x =
            x + quick_select_center_x + (int)(quick_select_ring_radius * FastCos(angle) * quick_select_ring_aspect);
        icon_y = y + quick_select_center_y + (int)(quick_select_ring_radius * FastSin(angle));
        if (e->shown == i && hud_selector_slot_tables[quick_select_page][i].icon != 0)
            draw_hud_sprite(GetIconFrame(HUD_ICON_SELECTOR_GLOW, 0), icon_x - 19, icon_y - 19, 38, 38, glow_alpha);
        if (hud_selector_slot_tables[quick_select_page][i].icon != 0) {
            int icon_alpha;
            if (i != e->shown)
                icon_alpha = truncate_float_to_s32((float)alpha * quick_select_unselected_alpha_scale);
            else
                icon_alpha = alpha;
            hud_frame(e,
                      GetIconFrame(hud_selector_slot_tables[quick_select_page][i].icon,
                                   ((unsigned char *)VIA_BASE(
                                       gold_weapon_purchased))[hud_selector_slot_tables[quick_select_page][i].choice]
                                       ? 4
                                       : 0),
                      icon_x, icon_y, 1, icon_alpha);
        }
    }
    selected = e->shown;
    if (selected >= 0 && hud_selector_slot_tables[quick_select_page][selected].icon != 0) {
        shadow = FastTweenColor(quick_select_shadow_color_from, quick_select_shadow_color_to, open * text_open);
        {
            int item;
            item = ((int *)VIA_BASE(quick_select_items))[selected];
            price = &item_price_table[item];
            if (price->ammo_price != 0) {
                int color, count;
                count = ((int *)VIA_BASE(weapon_ammo_counts))[item];
                sprintf(ammo, hud_ammo_format, count, price->max_ammo);
                if (count != 0)
                    color = FastTweenColor(quick_select_ammo_color_from, quick_select_ammo_color_to, open * text_open);
                else
                    color = FastTweenColor(quick_select_no_ammo_color_from, quick_select_no_ammo_color_to,
                                           open * text_open);
                FontPrintCenter(x + quick_select_center_x + 1, y + quick_select_center_y + 13, shadow, ammo, -1);
                FontPrintCenter(x + quick_select_center_x, y + quick_select_center_y + 12, color, ammo, -1);
            }
        }
        first_length = 0;
        {
            int color;
            color = FastTweenColor(quick_select_title_color_from, quick_select_title_color_to, open * text_open);
            {
                int item, text_id;
                item = hud_selector_slot_tables[quick_select_page][selected].choice;
                if (((unsigned char *)VIA_BASE(gold_weapon_purchased))[item])
                    text_id = item_defs[item].gold_ring_text;
                else
                    text_id = item_defs[item].ring_text;
                text = msg_string(text_id);
            }
            if (text == 0)
                return e->w;
            if (libc_strlen((char *)text) == 0)
                return e->w;
            text_length = libc_strlen((char *)text);
            second = text;
            for (j = 0; j < text_length; j++) {
                second++;
                if (*(const unsigned char *)second == '-') {
                    second++;
                    first_length = j + 2;
                    break;
                }
            }
            if (first_length == 0) {
                second = text;
                for (j = 0; j < text_length; j++) {
                    second++;
                    if (*(const unsigned char *)second == ' ') {
                        second++;
                        first_length = j + 1;
                        break;
                    }
                }
            }
            text_y = y + quick_select_center_y;
            {
                int item;
                VendorItemPrice *price;
                item = ((int *)VIA_BASE(quick_select_items))[selected];
                price = &item_price_table[item];
                if (price->ammo_price != 0)
                    text_y += quick_select_title_y_with_ammo;
                else if (first_length != 0)
                    text_y += quick_select_title_y_two_lines;
                else
                    text_y += quick_select_title_y_one_line;
            }
            if (first_length != 0) {
                FontPrintCenter(x + quick_select_center_x + 1, text_y + 1, shadow, (void *)text, first_length);
                FontPrintCenter(x + quick_select_center_x, text_y, color, (void *)text, first_length);
                text_y += 16;
                FontPrintCenter(x + quick_select_center_x + 1, text_y + 1, shadow, (void *)second, -1);
                FontPrintCenter(x + quick_select_center_x, text_y, color, (void *)second, -1);
            } else {
                FontPrintCenter(x + quick_select_center_x + 1, text_y + 1, shadow, (void *)text, -1);
                FontPrintCenter(x + quick_select_center_x, text_y, color, (void *)text, -1);
            }
        }
    }
    return e->w;
}

/* ---- Ring of Gadgebot commands ---- */

/* Really HudRingSlot *[1]. KEPT: only as a short is its address taken through $gp. */
extern HudRingSlot *gadgebot_selector_slot_tables SDATA(gadgebot_selector_slot_tables);

/* init function of the ring of Gadgebot commands, with four slots. */
void init_gadgebot_selector(HudElement *e) {
    int width = quick_select_width;
    int height = quick_select_height;
    quick_select_slot_count = 4;
    hud_selector_slot_tables = &gadgebot_selector_slot_tables;
    e->anim.x_offset = 0;
    e->anim.y_offset = 0;
    e->w = width;
    e->h = height;
    e->shown = -2;
    e->target = scale_ticks(30);
    quick_select_page = 0;
}
extern int gadgebot_commands_enabled; /* HudState.gadgebot_commands_enabled */
extern int quick_select_slot_count_gp SDATA(quick_select_slot_count);
extern int quick_select_last_slot MACRO_ADDR;
extern int gadgebot_selector_first_left_slot;
extern int gadgebot_selector_first_right_slot;
extern int gadgebot_selector_first_up_slot;
extern int gadgebot_selector_first_down_slot;

/* update function of the ring of Gadgebot commands: like update_quick_select, but it chooses a command, and only while
   the Gadgebots listen.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/ui_text_002377b8.c,
   FUN_L00_00238b80. */
void update_gadgebot_selector(HudElement *e) {
    float x, y, push, stick_angle;
    int old, to, count, t;
    u8 *fade = e->fade;

    e->timer = scale_ticks(180);
    e->slide = HUD_SLIDE_SHOWN;
    g_controller_state.mode = 2;
    x = g_controller_state.analog_unmasked[2];
    y = g_controller_state.analog_unmasked[3];
    push = square_root(x * x + y * y);
    if (push != 0.0f) {
        x /= push;
        y /= push;
    }
    stick_angle = fast_atan2(x, y);
    if ((e->target >> 24) == 0 && gadgebot_commands_enabled != 0) {
        if ((g_controller_state.pressed_unmasked & PAD_DIRECTIONS) || push < 0.5f || --e->target == -1) {
            e->shown = -1;
            e->target = HUD_RING_READY;
        }
    }
    old = e->shown;
    if (((s8 *)&e->target)[3] == 1) { /* KEPT: target >> 24 is other code here */
        if (0.9f < push) {
            count = quick_select_slot_count_gp;
            e->shown = (int)((stick_angle + DEG(180) + DEG(180) + DEG(90) + DEG(180) / (float)count) *
                             ((float)count / DEG(360))) %
                       count;
        }
        if (g_controller_state.pressed_unmasked & PAD_DIRECTIONS) {
            to = e->shown;
            if (g_controller_state.pressed_unmasked & PAD_UP) {
                if (to == -1)
                    t = gadgebot_selector_first_up_slot;
                else
                    t = hud_selector_slot_tables[quick_select_page][to].up;
                to = t;
            }
            if (g_controller_state.pressed_unmasked & PAD_DOWN) {
                if (to == -1)
                    t = gadgebot_selector_first_down_slot;
                else
                    t = hud_selector_slot_tables[quick_select_page][to].down;
                to = t;
            }
            if (g_controller_state.pressed_unmasked & PAD_LEFT) {
                if (to == -1)
                    t = gadgebot_selector_first_left_slot;
                else
                    t = hud_selector_slot_tables[quick_select_page][to].left;
                to = t;
            }
            if (g_controller_state.pressed_unmasked & PAD_RIGHT) {
                if (to == -1)
                    t = gadgebot_selector_first_right_slot;
                else
                    t = hud_selector_slot_tables[quick_select_page][to].right;
                to = t;
            }
            e->shown = to;
        }
    }
    if (e->shown != old) {
        fade[1] = 0;
    } else if (fade[1] < hud_selector_fade_steps) {
        fade[1]++;
    }
    if (!(g_controller_state.held_unmasked & PAD_TRIANGLE)) {
        if (e->shown == -1)
            gadgebot_command_chosen[0] = 0;
        else
            gadgebot_command_chosen[0] = hud_selector_slot_tables[quick_select_page][e->shown].choice;
        if (fade[0] != 0)
            fade[0]--;
    } else if (fade[0] < hud_selector_fade_steps) {
        fade[0]++;
    }
    if (fade[0] == 0) {
        {
            int state = e->target;
            int slot = e->shown;
            quick_select_last_slot = slot;
            quick_select_last_state = state;
        }
        remove_hud_item(e->id);
        e->slide = HUD_SLIDE_HIDDEN;
        quick_select_close_frame = rendered_frame_count;
    }
}
typedef struct {
    int id[4]; /* for each slot */
} CommandTexts;

extern int gadgebot_selector_label_color_from SDATA(gadgebot_selector_label_color_from);
extern int gadgebot_selector_label_color_to SDATA(gadgebot_selector_label_color_to);
extern int gadgebot_selector_label_y_offset SDATA(gadgebot_selector_label_y_offset);
extern CommandTexts gadgebot_selector_label_texts;

/* draw function of the ring of Gadgebot commands: four mirrored corners, an icon for each command with a glow behind
   the chosen one, and the name of that command. The icons are grey while the Gadgebots do not listen. */
int draw_gadgebot_selector(HudElement *e) {
    CommandTexts texts;
    int x, y;
    int alpha, glow_alpha, half_w, half_h, i, icon_alpha, selected, text_y, color, shadow;
    char *text;
    float open, text_open;
    unsigned char *fade;

    fade = e->fade;
    {
        float steps = IntToFloat(e->fade[0]);
        open = steps / IntToFloat(hud_selector_fade_steps);
    }
    HUD_CLAMP_FADE(open) {
        float steps = IntToFloat(fade[1]);
        text_open = steps / IntToFloat(hud_selector_fade_steps);
    }
    HUD_CLAMP_FADE(text_open)
    /* The glow goes between three quarters and full. */
    {
        float phase = IntToFloat(level_frame_count % quick_select_pulse_period);
        float wave;
        float full;
        phase = phase / IntToFloat(quick_select_pulse_period);
        phase = phase * 6.2831802f;
        wave = FastSin(phase - 3.1415901f);
        full = open * 128.0f;
        alpha = truncate_float_to_s32(full);
        wave = wave * 0.125f;
        wave = wave + 0.875f;
        glow_alpha = truncate_float_to_s32(full * wave);
    }
    x = e->x;
    y = e->y;
    hud_corner_from_anchor(e, &x, &y);
    half_w = quick_select_width / 2;
    half_h = quick_select_height / 2;
    draw_hud_sprite(GetIconFrame(HUD_ICON_SELECTOR_CORNER, 1), x, y, half_w, half_h, alpha);
    draw_hud_sprite(GetIconFrame(HUD_ICON_SELECTOR_CORNER, 1), x + quick_select_width, y + quick_select_height, -half_w,
                    -half_h, alpha);
    draw_hud_sprite(GetIconFrame(HUD_ICON_SELECTOR_CORNER, 1), x + quick_select_width, y, -half_w, half_h, alpha);
    draw_hud_sprite(GetIconFrame(HUD_ICON_SELECTOR_CORNER, 1), x, y + quick_select_height, half_w, -half_h, alpha);
    for (i = 0; i < quick_select_slot_count; i++) {
        int icon_x, icon_y;
        float angle = FastAddRots((float)i * 2.0f * DEG(180) / (float)quick_select_slot_count - DEG(180), DEG(90));
        icon_x =
            x + quick_select_center_x + (int)(quick_select_ring_radius * FastCos(angle) * quick_select_ring_aspect);
        icon_y = y + quick_select_center_y + (int)(quick_select_ring_radius * FastSin(angle));
        if (e->shown == i && hud_selector_slot_tables[quick_select_page][i].icon != 0) {
            draw_hud_sprite(GetIconFrame(HUD_ICON_SELECTOR_GLOW, 0), icon_x - 19, icon_y - 19, 38, 38, glow_alpha);
        }
        if (hud_selector_slot_tables[quick_select_page][i].icon != 0) {
            if (i != e->shown) {
                icon_alpha = truncate_float_to_s32((float)alpha * quick_select_unselected_alpha_scale);
            } else {
                icon_alpha = alpha;
            }
            if (hud_state_lvl.gadgebot_commands_enabled != 0) {
                hud_frame(e,
                          GetIconFrame(hud_selector_slot_tables[quick_select_page][i].icon,
                                       hud_selector_slot_tables[quick_select_page][i].icon_frame),
                          icon_x, icon_y, 1, icon_alpha);
            } else {
                hud_frame(e,
                          GetIconFrame(hud_selector_slot_tables[quick_select_page][i].icon,
                                       hud_selector_slot_tables[quick_select_page][i].icon_frame + 4),
                          icon_x, icon_y, 1, alpha);
            }
        }
    }
    selected = e->shown;
    if (selected >= 0 && hud_selector_slot_tables[quick_select_page][selected].icon != 0) {
        texts = gadgebot_selector_label_texts;
        if (hud_selector_slot_tables[quick_select_page][selected].icon != 0) {
            text = msg_string(texts.id[selected]);
            if (text != 0 && libc_strlen(text) != 0) {
                float seen = text_open * open;
                color = FastTweenColor(gadgebot_selector_label_color_from, gadgebot_selector_label_color_to, seen);
                shadow = FastTweenColor(0, 0x80000000, seen);
                text_y = y + gadgebot_selector_label_y_offset + quick_select_center_y;
                FontPrintCenter(x + quick_select_center_x - 1, text_y - 1, shadow, text, -1);
                FontPrintCenter(x + quick_select_center_x, text_y, color, text, -1);
            }
        }
    }
    return e->w;
}

/* ---- Health ---- */

/* HudElement.data of the health element: the bubbles turn, and the light on them comes and goes. */
typedef struct {
    short frame; /* 0 to 59; the picture is half of it */
    short glow; /* 0 to 4095: 16 times the alpha of the light */
    short glow_speed; /* -60 to 60 */
    short glow_step; /* 1 or -1 */
} HealthHudWobble;

extern HealthHudWobble health_hud_wobble MACRO_ADDR;

/* init function of the health element: a 64 x 64 counter, 32 pixels to the right. */
void init_health_hud(HudElement *e) {
    e->timer = scale_ticks(180) + 30;
    e->w = 64;
    e->h = 64;
    e->anim.x_offset = 32;
    e->anim.y_offset = 0;
    init_hud_counter_value_and_size(e);
    e->data = &health_hud_wobble;
    health_hud_wobble.frame = 0;
    health_hud_wobble.glow = 0;
    health_hud_wobble.glow_speed = 0;
    health_hud_wobble.glow_step = 1;
}
extern int hud_panel_fade_steps SDATA(hud_panel_fade_steps);

/* update function of the health element: turns the bubbles, keeps the health within its maximum, and fades the panel
   and then the bubbles in or out. It stays up while the hero has only one point left. */
void update_health_hud(HudElement *e) {
    unsigned char *fade = e->fade;
    HealthHudWobble *wobble;
    int health;
    int max;

    if (e->value != 0) {
        health = *e->value;
        e->target = health > -1 ? health : 0;
        wobble = e->data;
        wobble->frame = (wobble->frame + 1) % 60;
        wobble->glow += wobble->glow_speed;
        wobble->glow_speed += wobble->glow_step;
        if (wobble->glow_speed > 60) {
            wobble->glow_speed = 60;
        } else if (wobble->glow_speed < -60) {
            wobble->glow_speed = -60;
        }
        if (wobble->glow >= 2048) {
            if (wobble->glow_speed > 0) {
                wobble->glow_step = -1;
            }
        }
        if (wobble->glow >= 4096) {
            wobble->glow = 4095;
        }
        if (wobble->glow < 2047) {
            if (wobble->glow_speed < 0) {
                wobble->glow_step = 1;
            }
        }
        if (wobble->glow < 0) {
            wobble->glow = 0;
        }
        if (e->target > e->max) {
            e->target = e->max;
        }
    }
    if (e->shown != e->target || e->shown == 1) {
        e->timer = scale_ticks(120);
        e->shown = e->target;
    }
    if (e->timer >= scale_ticks(5)) {
        if (hud_panel_fade_steps > fade[0]) {
            fade[0]++;
        } else if (fade[1] < hud_panel_fade_steps) {
            fade[1]++;
        }
    } else {
        e->slide = 1;
        if (fade[1] != 0) {
            fade[1]--;
        } else if (fade[0] != 0) {
            fade[0]--;
        } else {
            e->slide = HUD_SLIDE_HIDDEN;
        }
    }
    update_hud_animation_frame(&e->anim);
}

extern int hero_max_health MACRO_ADDR;
extern int health_hud_base_y_offset SDATA(health_hud_base_y_offset);
extern int health_hud_panel_max_alpha SDATA(health_hud_panel_max_alpha);
extern int health_hud_panel_y_offset SDATA(health_hud_panel_y_offset);
extern int health_hud_panel_cap_size SDATA(health_hud_panel_cap_size);
extern int health_hud_panel_row_y_step SDATA(health_hud_panel_row_y_step);
/* x and y of each bubble from the place of the element. KEPT: as a short the first one is reached through $gp. */
extern short health_hud_bubble_places_4;
extern short health_hud_bubble_places_8[];
extern short health_hud_bubble_places_5[];

/* draw function of the health element: the panel and one bubble for each point of health that there can be, 4, 5 or 8;
   the points that are gone are empty bubbles. The panel gets a second row under it for 5 and 8. */
int draw_health_hud(HudElement *e) {
    int y0, health, alpha;
    HealthHudWobble *wobble;
    short *places;
    int count, middle;
    int x, y, half_w, second_half_w, end;
    int x0, panel_alpha, i, frame;
    float steps, open, seen;
    unsigned char *fade;

    /* KEPT: the hero is read through a new pointer each time. */
    if (({
            Hero *hero = &g_hero;
            hero->vehicle_mode;
        }) == HERO_AS_GIANT_CLANK ||
        ({
            Hero *hero = &g_hero;
            hero->state.current;
        }) == HERO_STATE_RIDE) {
        return e->w;
    }
    x0 = e->x;
    if (pal_mode) {
        y0 = health_hud_base_y_offset + 10;
    } else {
        y0 = health_hud_base_y_offset + 18;
    }
    health = e->target;
    fade = e->fade;
    if (e->fade[0] == 0) {
        return e->w;
    }
    steps = IntToFloat(e->fade[0]);
    open = steps / IntToFloat(hud_panel_fade_steps);
    if (open > 1.0f) {
        open = 1.0f;
    } else if (open < 0.0f) {
        open = 0.0f;
    }
    steps = IntToFloat(fade[1]);
    seen = steps / IntToFloat(hud_panel_fade_steps);
    if (seen > 1.0f) {
        seen = 1.0f;
    } else if (seen < 0.0f) {
        seen = 0.0f;
    }
    alpha = truncate_float_to_s32(seen * 128.0f);
    panel_alpha = truncate_float_to_s32((float)health_hud_panel_max_alpha * open);
    wobble = e->data;
    frame = wobble->frame >> 1;
    if (health == 0) {
        frame = 30;
    }
    count = hero_max_health;
    if (({
            Hero *hero = &g_hero;
            hero->vehicle_mode;
        }) == HERO_AS_CLANK) {
        count = ({
            Hero *hero = &g_hero;
            hero->health.vehicle_mode_hp;
        });
    }
    if (count == 8) {
        steps = 48.0f;
        steps = open * steps;
        places = health_hud_bubble_places_8;
        half_w = truncate_float_to_s32(steps);
        second_half_w = truncate_float_to_s32(steps);
    } else if (count == 5) {
        places = health_hud_bubble_places_5;
        half_w = truncate_float_to_s32(open * 32.0f);
        second_half_w = truncate_float_to_s32(open * 16.0f);
    } else {
        second_half_w = 0;
        places = &health_hud_bubble_places_4;
        half_w = truncate_float_to_s32(open * 48.0f);
    }
    x = x0 - half_w;
    y = y0 + health_hud_panel_y_offset;
    end = GetIconFrame(HUD_ICON_TEXT_FRAME, 1);
    middle = GetIconFrame(HUD_ICON_TEXT_FRAME, 0);
    draw_hud_sprite_flipped(end, x0 + half_w, y, health_hud_panel_cap_size, health_hud_panel_cap_size, panel_alpha);
    draw_hud_sprite(middle, x, y, half_w << 1, health_hud_panel_cap_size, panel_alpha);
    {
        int size = health_hud_panel_cap_size;
        draw_hud_sprite(end, x - size, y, size, size, panel_alpha);
    }
    if (second_half_w) {
        int x2;
        y += health_hud_panel_row_y_step;
        draw_hud_sprite_flipped(end, x0 + second_half_w, y, health_hud_panel_cap_size, health_hud_panel_cap_size,
                                panel_alpha);
        x2 = x0 - second_half_w;
        draw_hud_sprite(middle, x2, y, second_half_w << 1, health_hud_panel_cap_size, panel_alpha);
        {
            int size = health_hud_panel_cap_size;
            draw_hud_sprite(end, x2 - size, y, size, size, panel_alpha);
        }
    }
    for (i = 0; i < count; i++) {
        hud_frame(e, GetIconFrame(HUD_ICON_HEALTH_BUBBLE, frame), x0 + places[i * 2], y0 + places[i * 2 + 1], 1, alpha);
        if (frame != 30) {
            int light, light_alpha, light_x, light_y;
            hud_frame(e, GetIconFrame(HUD_ICON_HEALTH_BUBBLE, 30), x0 + places[i * 2], y0 + places[i * 2 + 1], 1,
                      alpha);
            light = GetIconFrame(HUD_ICON_HEALTH_BUBBLE, 31);
            light_x = x0 + places[i * 2];
            light_y = y0 + places[i * 2 + 1];
            light_x += 14;
            light_y -= 17;
            light_alpha = truncate_float_to_s32((float)(wobble->glow >> 4) * seen);
            draw_hud_sprite(light, light_x, light_y, 34, 34, light_alpha);
            if (health == i + 1) {
                frame = 30;
            } else {
                frame = (frame + 6) % 30;
            }
        }
    }
    return e->w;
}

/* ---- Bolts ---- */

/* HudElement.data of the bolt counter. */
typedef struct {
    short frame; /* 0 to 59; the picture is half of it */
    short unused[3];
} BoltHudSpin;

extern BoltHudSpin bolt_hud_tick MACRO_ADDR;
extern void init_hud_counter_no_offset(HudElement *);

/* init function of the bolt counter: a counter whose icon starts at its first frame. */
void init_bolt_hud(HudElement *e) {
    init_hud_counter_no_offset(e);
    e->data = &bolt_hud_tick;
    bolt_hud_tick.frame = 0;
}
extern int bolt_panel_open_steps_gp SDATA(bolt_panel_open_steps_gp);
extern int bolt_text_fade_steps_gp SDATA(bolt_text_fade_steps_gp);
extern int gBolts MACRO_ADDR;

/* update function of the bolt counter: turns the bolt, and when the number of bolts changes keeps the counter up for
   90 ticks. Then it fades the panel and the text in or out. */
void update_bolt_hud(HudElement *e) {
    unsigned char *fade = e->fade;
    short *frame = e->data;
    int bolts;

    bolts = gBolts;
    *frame = (*frame + 1) % 60;
    if (e->shown != bolts) {
        e->shown = bolts;
        e->timer = scale_ticks(90);
    }
    if (e->timer >= scale_ticks(5)) {
        if (e->fade[0] < bolt_panel_open_steps_gp) {
            e->fade[0]++;
        } else if (fade[1] < bolt_text_fade_steps_gp) {
            fade[1]++;
        }
    } else {
        e->slide = 1;
        if (fade[1] != 0) {
            fade[1]--;
        } else if (e->fade[0] != 0) {
            e->fade[0]--;
        } else {
            e->slide = HUD_SLIDE_HIDDEN;
        }
    }
}
extern s32 g_game_language MACRO_ADDR;
extern s32 bolt_text_color_clear SDATA(bolt_text_color_clear);
extern s32 bolt_text_color_opaque SDATA(bolt_text_color_opaque);
extern s32 bolt_count_text_x SDATA(bolt_count_text_x);
extern s32 bolt_count_text_y SDATA(bolt_count_text_y);
extern s32 bolt_separator_x SDATA(bolt_separator_x);
extern s32 bolt_separator_y SDATA(bolt_separator_y);
extern s32 bolt_separator_alt_x SDATA(bolt_separator_alt_x);
extern s32 bolt_separator_alt_y SDATA(bolt_separator_alt_y);
extern s32 bolt_count_digit_width SDATA(bolt_count_digit_width);
extern char bolt_count_format[];
extern char bolt_separator_string[];
extern char bolt_separator_alt_string[];

/* draw function of the bolt counter: a panel as wide as the number, the turning bolt, the number, and a separator after
   each three digits: a dot in languages 3 and 5 (German and Italian), an apostrophe in the others.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/ui/text/002377b8.c,
   FUN_L00_00239df8. */
int draw_bolt_hud(HudElement *e) {
    char text[16];
    s16 *tick;
    u8 *fade;
    int apostrophe;
    int fade_offset;
    int panel_x, cap_x, icon_x;
    int y, x, digits, alpha, n, slide, color, shadow, separator_x, separator_y, i, dx, dy;
    f32 open, text_open;

    tick = e->data;
    fade_offset = 112; /* KEPT: e->fade[0] is other code */
    if (hero_current_state == HERO_STATE_RIDE || ((u8 *)e)[fade_offset] == 0)
        return e->w;

    fade = e->fade;
    y = pal_mode ? 10 : 18;
    x = e->x;

    open = IntToFloat(e->fade[0]) / IntToFloat(bolt_panel_open_steps_gp);
    HUD_CLAMP_FADE(open)
    text_open = IntToFloat(fade[1]) / IntToFloat(bolt_text_fade_steps_gp);
    HUD_CLAMP_FADE(text_open)

    digits = 1;
    panel_x = x - 28;
    cap_x = x - 12;
    icon_x = x - 32;
    alpha = truncate_float_to_s32((f32)truncate_float_to_s32(open * 128.0f) * 0.7f);
    for (n = gBolts; n >= 10; n /= 10)
        digits++;
    apostrophe = 0;

    /* The panel: right cap, stretched middle, left cap. */
    slide = truncate_float_to_s32((f32)(bolt_count_digit_width * digits) * open);
    draw_hud_sprite_flipped(GetIconFrame(HUD_ICON_TEXT_FRAME, 1), cap_x, y, 32, 32, alpha);
    panel_x -= slide;
    draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 0), panel_x, y, slide + 16, 32, alpha);
    draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 1), panel_x - 32, y, 32, 32, alpha);
    hud_frame(e, GetIconFrame(HUD_ICON_BOLT_SPIN, *tick >> 1), icon_x, y, 0, 128);

    color = FastTweenColor(bolt_text_color_clear, bolt_text_color_opaque, text_open);
    shadow = FastTweenColor(0, 0x80000000, text_open);
    sprintf(text, bolt_count_format, gBolts);
    font_print_right(x + bolt_count_text_x + 1, y + bolt_count_text_y + 1, (int)shadow, text, -1);
    font_print_right(x + bolt_count_text_x, y + bolt_count_text_y, (int)color, text, -1);

    if (g_game_language != 3)
        apostrophe = g_game_language != 5;
    sprintf(text, apostrophe ? bolt_separator_string : bolt_separator_alt_string);
    dy = apostrophe ? bolt_separator_y : bolt_separator_alt_y;
    dx = apostrophe ? bolt_separator_x : bolt_separator_alt_x;
    for (i = 3; i < digits; i += 3) {
        separator_x = x + dx;
        separator_y = y + dy;
        font_print_right(separator_x - bolt_count_digit_width * i + 2, separator_y + 2, (int)shadow, text, -1);
        font_print_right(separator_x - bolt_count_digit_width * i, separator_y, (int)color, text, -1);
    }
    return e->w;
}
LINKER_REMNANT("asm/overlays", func_L00_0023AB88);

/* ---- The "!" panel ---- */

/* update function of the "!" panel: fades the panel and then its text in while the Metal Detector is near something
   hidden (Hero.metal_detector_near), and out when not. */
void update_notice_hud(HudElement *e) {
    unsigned char *fade = e->fade;
    int steps;
    int ticks;

    if (g_hero.metal_detector_near != 0) {
        ticks = scale_ticks(10);
        steps = hud_panel_fade_steps;
        e->timer = ticks;
        if (e->fade[0] < steps) {
            e->fade[0]++;
        } else if (fade[1] < steps) {
            fade[1]++;
        }
    } else {
        e->timer = 0;
        e->slide = 1;
        if (fade[1] != 0) {
            fade[1]--;
        } else if (e->fade[0] != 0) {
            e->fade[0]--;
        } else {
            e->slide = HUD_SLIDE_HIDDEN;
        }
    }
}
extern int g_screen_extent[];
extern int bolt_exclamation_panel_alpha SDATA(bolt_exclamation_panel_alpha);
extern int bolt_exclamation_panel_width SDATA(bolt_exclamation_panel_width);
extern int bolt_exclamation_panel_right_x SDATA(bolt_exclamation_panel_right_x);
extern int bolt_exclamation_text_x SDATA(bolt_exclamation_text_x);
extern int bolt_exclamation_text_y SDATA(bolt_exclamation_text_y);
extern int bolt_exclamation_color_from SDATA(bolt_exclamation_color_from);
extern int bolt_exclamation_color_to SDATA(bolt_exclamation_color_to);
extern int bolt_exclamation_pulse_ticks SDATA(bolt_exclamation_pulse_ticks);
extern char bolt_exclamation_label_format[];

/* draw function of the "!" panel at the bottom: a panel that opens with its fade, the turning bolt, and the "!" that
   blinks. Not for giant Clank, nor in a turret or a ship. */
int draw_notice_hud(HudElement *e) {
    char text[16];
    unsigned char *fade;
    int x, y, panel_right, panel_left, slide, alpha, icon_alpha;
    int color, shadow, period, text_x, text_y;
    float open, text_open, pulse, text_seen;
    struct Hero *hero = &g_hero;

    {
        int y_pal = g_screen_extent[1] - 42;
        int y_ntsc = g_screen_extent[1] - 50;
        y = y_pal;
        if (pal_mode == 0)
            y = y_ntsc;
    }
    x = e->x;
    if (hero->vehicle_mode == HERO_AS_GIANT_CLANK)
        return e->w;
    if (hero->state.current == HERO_STATE_RIDE)
        return e->w;
    fade = e->fade;
    if (fade[0] == 0)
        return e->w;

    open = IntToFloat(fade[0]) / IntToFloat(hud_panel_fade_steps);
    HUD_CLAMP_FADE(open)
    text_open = IntToFloat(fade[1]) / IntToFloat(hud_panel_fade_steps);
    HUD_CLAMP_FADE(text_open)

    icon_alpha = truncate_float_to_s32(text_open * 128.0f);
    alpha = truncate_float_to_s32((float)bolt_exclamation_panel_alpha * open);
    panel_right = x + bolt_exclamation_panel_right_x;
    slide = truncate_float_to_s32((float)bolt_exclamation_panel_width * open);
    draw_hud_sprite_flipped(GetIconFrame(HUD_ICON_TEXT_FRAME, 1), panel_right + 16, y, 32, 32, alpha);
    panel_left = panel_right - slide;
    draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 0), panel_left, y, slide + 16, 32, alpha);
    draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 1), panel_left - 32, y, 32, 32, alpha);
    hud_frame(e, GetIconFrame(HUD_ICON_BOLT_SPIN, level_frame_count % 60 >> 1), x - 32, y, 0, icon_alpha);

    sprintf(text, bolt_exclamation_label_format);
    text_x = x + bolt_exclamation_text_x;
    text_y = y + bolt_exclamation_text_y;
    period = scale_ticks(bolt_exclamation_pulse_ticks);
    pulse = FastSin((float)(level_frame_count % period) / IntToFloat(period) * 6.28318f - 3.14159f) * 4.0f - 3.0f;
    if (pulse < 0.0f)
        pulse = 0.0f;
    text_seen = pulse * text_open;
    shadow = FastTweenColor(0, 0x80000000, text_seen);
    color = FastTweenColor(bolt_exclamation_color_from, bolt_exclamation_color_to, text_seen);
    print_text_with_texture_3(text_x + 1, text_y + 1, shadow, text, -1);
    print_text_with_texture_3(text_x, text_y, color, text, -1);
    return e->w;
}

/* ---- Health of a vehicle, and ammo ---- */

extern short g_hero_vehicle_triangle_cooldown NOT_SDA;

extern void draw_cropped_hud_sprite(int, int, int, int, int, int);

/* draw function of the health of a vehicle: a 256 x 64 frame with the bar in it cut off at shown / max, and an icon
   while the Triangle button of the vehicle is cooling down. Returns the width. */
int draw_vehicle_health_hud(HudElement *e) {
    int x;
    int y;
    int len;

    x = e->x;
    y = e->y;
    e->w = 256;
    e->h = 64;
    hud_corner_from_anchor(e, &x, &y);
    apply_hud_slide_offset(e, &x, &y, e->slide, 0);
    len = e->shown * 221 / e->max + 27;
    draw_cropped_hud_sprite(GetIconFrame(HUD_ICON_GAUGE, 1), x, y, len, 64, 128);
    draw_hud_sprite(GetIconFrame(HUD_ICON_GAUGE, 0), x, y, 256, 64, 128);
    draw_hud_sprite(GetIconFrame(HUD_ICON_GAUGE, 2), x, y, 32, 32, g_hero_vehicle_triangle_cooldown != 0 ? 128 : 0);
    return e->w;
}
/* init_hud_counter_32x32 that stays for 120 ticks and 30 frames, and leaves the offsets of the icon alone. */
void init_hud_counter_no_offset(HudElement *e) {
    e->timer = scale_ticks(120) + 30;
    e->w = 32;
    e->h = 32;
    init_hud_counter_value_and_size(e);
}
extern int weapon_hud_open_steps SDATA(weapon_hud_open_steps);
extern int weapon_hud_text_fade_steps SDATA(weapon_hud_text_fade_steps);
extern int ammo_hud_frame_width_below_100 SDATA(ammo_hud_frame_width_below_100);
extern int ammo_hud_frame_width_at_least_100 SDATA(ammo_hud_frame_width_at_least_100);
extern int ammo_hud_nonzero_text_color_blend_start SDATA(ammo_hud_nonzero_text_color_blend_start);
extern int ammo_hud_nonzero_text_color_blend_end SDATA(ammo_hud_nonzero_text_color_blend_end);
extern int ammo_hud_zero_text_color_blend_start SDATA(ammo_hud_zero_text_color_blend_start);
extern int ammo_hud_zero_text_color_blend_end SDATA(ammo_hud_zero_text_color_blend_end);
extern int ammo_hud_text_right_x_offset SDATA(ammo_hud_text_right_x_offset);
extern int ammo_hud_text_y_offset SDATA(ammo_hud_text_y_offset);

/* draw function of the ammo element: a panel that opens with its fade, the icon of the weapon, and "shown/max", in
   another colour when there is none left. */
int draw_weapon_ammo_hud(HudElement *e) {
    char text[16];
    unsigned char *fade = e->fade;
    int middle_x;
    int y = 18;
    int x, panel_alpha, alpha, w, color, picture, shadow, middle_w, ammo;
    float open, text_open;
    if (pal_mode)
        y = 10;
    x = e->x;
    if (e->fade[0] == 0)
        return e->w;
    text_open = IntToFloat(e->fade[0]);
    open = text_open / IntToFloat(weapon_hud_open_steps);
    if (open > 1.0f)
        open = 1.0f;
    else if (open < 0.0f)
        open = 0.0f;
    text_open = IntToFloat(fade[1]);
    text_open = text_open / IntToFloat(weapon_hud_text_fade_steps);
    if (text_open > 1.0f)
        text_open = 1.0f;
    else if (text_open < 0.0f)
        text_open = 0.0f;
    alpha = truncate_float_to_s32(open * 128.0f);
    panel_alpha = truncate_float_to_s32((float)alpha * 0.7f);
    if (e->max < 100)
        w = ammo_hud_frame_width_below_100;
    else
        w = ammo_hud_frame_width_at_least_100;
    middle_x = x + 4;
    middle_w = x + truncate_float_to_s32((float)w * open);
    draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 1), x - 28, y, 32, 32, panel_alpha);
    draw_hud_sprite(GetIconFrame(HUD_ICON_TEXT_FRAME, 0), middle_x, y, middle_w, 32, panel_alpha);
    draw_hud_sprite_flipped(GetIconFrame(HUD_ICON_TEXT_FRAME, 1), middle_x + middle_w, y, 32, 32, panel_alpha);
    picture = GetIconFrame(e->icon, 3);
    e->anim.frame = picture;
    hud_frame(e, picture, x, y, 0, alpha);
    ammo = e->shown;
    sprintf(text, hud_ammo_format, ammo, e->max);
    if (ammo != 0)
        color =
            FastTweenColor(ammo_hud_nonzero_text_color_blend_start, ammo_hud_nonzero_text_color_blend_end, text_open);
    else
        color = FastTweenColor(ammo_hud_zero_text_color_blend_start, ammo_hud_zero_text_color_blend_end, text_open);
    shadow = FastTweenColor(0, 0x80000000, text_open);
    font_print_right(x + ammo_hud_text_right_x_offset + w + 1, y + ammo_hud_text_y_offset + 1, (int)shadow, text, -1);
    font_print_right(x + ammo_hud_text_right_x_offset + w, y + ammo_hud_text_y_offset, (int)color, text, -1);
    return e->w;
}
LINKER_REMNANT("asm/overlays", func_L00_0023B430);

/* ---- All elements, one frame ---- */

extern HudIcon *hud_icons_lvl;

/* Finds which frame of its icon an element shows now, keeps it in anim and returns it. */
int update_hud_animation_frame(HudIconAnim *anim) {
    HudIcon *icon = hud_icons_lvl + anim->icon;
    int frame = 0;

    if (icon->id != HUD_NO_ICON) {
        switch (anim->mode) {
            case HUD_ICON_STILL:
                frame = icon->first_frame;
                break;
            case HUD_ICON_LOOP:
                frame = icon->first_frame + (level_frame_count - anim->start) / icon->frame_ticks % icon->count;
                break;
            case HUD_ICON_BACK_AND_FORTH:
                frame = (level_frame_count - anim->start) / icon->frame_ticks % (icon->count * 2 - 2);
                if (frame >= icon->count) {
                    int t = frame + 2;
                    frame = icon->count * 2 - t;
                }
                frame += icon->first_frame;
                break;
            case HUD_ICON_BACK_AND_FORTH_PAUSE: {
                int start = anim->start;
                if (start < level_frame_count) {
                    frame = (level_frame_count - start) / icon->frame_ticks;
                    if (frame < icon->count * 2 - 2) {
                        if (frame >= icon->count) {
                            int t = frame + 2;
                            frame = icon->count * 2 - t;
                        }
                        frame += icon->first_frame;
                    } else {
                        int a, b;
                        frame = icon->first_frame;
                        a = scale_ticks(10);
                        b = random_integer_below(scale_ticks(30));
                        /* BUG: level_frame_count is not added. Later in a level the start is then so long ago that
                           this part runs in each frame, and the icon stays at its first frame. */
                        anim->start = icon->count * 2 + a + b;
                    }
                } else {
                    frame = anim->frame;
                }
                break;
            }
        }
    }
    anim->frame = frame;
    return frame;
}
extern void update_weapon_hud_state(void);

/* Steps the timer and the slide of every HUD element, starts what waits once the old one has slid out,
   and with run_updates calls their update functions. Returns how many are visible.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_text_0023a7a8.c, FUN_L00_0023ac78. */
int update_hud_elements(int run_updates) {
    int visible = 0;
    HudElement *e;
    HudState *hud;
    update_weapon_hud_state();
    e = hud_elements;
    hud = &hud_state_lvl;
    do {
        if ((e->flags & HUD_KEEP_VISIBLE) || hud->keep_all_visible != 0) {
            if (e->timer < scale_ticks(10)) {
                e->timer = scale_ticks(10);
            }
        }
        if (e->timer > 0 && --e->timer > 0) {
            visible++;
            if (e->slide < HUD_SLIDE_MAX)
                e->slide++;
        } else {
            if (e->slide > HUD_SLIDE_HIDDEN)
                e->slide--;
        }
        if (e->pending && e->slide == HUD_SLIDE_HIDDEN) {
            start_hud_element(e);
        }
        if (run_updates && e->update) {
            e->update(e);
        }
        e++;
    } while ((int)e < (int)(hud_elements + HUD_ELEMENT_COUNT)); /* KEPT: compared as signed numbers */
    return visible;
}

extern int weapon_hud_suspended SDATA(weapon_hud_suspended);
/* The weapon the ammo element shows, and the id of the element; -1 when there is none. */
extern struct {
    int item;
    int element;
    /* KEPT: as another type here. */
} weapon_hud_item_v __asm__("D_L00_0015FA44") MACRO_ADDR;
extern void update_weapon_ammo_hud(HudElement *);

/* Puts the ammo of the weapon in hand, or the health of giant Clank, into its element, and takes it away when there is
   nothing to show.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/ui_text_002377b8.c, FUN_L00_0023adb8. */
void update_weapon_hud_state(void) {
    struct Hero *hero;
    int item;
    int vehicle_mode;

    if (weapon_hud_suspended == 0) {
        hero = &g_hero;
        item = hero->items[0].item_id;
        vehicle_mode = hero->vehicle_mode;
        if (item_price_table[item].ammo_price == 0) {
            item = 0;
        }
        if (vehicle_mode != HERO_AS_RATCHET) {
            item = 0;
        }
        if (item != 0) {
            weapon_hud_item_v.item = item;
            weapon_hud_item_v.element = show_hud_element(
                HUD_SLOT_AMMO | HUD_KEEP_VISIBLE, item + HUD_ICON_WEAPON_FIRST, (int)init_hud_counter_no_offset,
                (int)update_weapon_ammo_hud, (int)draw_weapon_ammo_hud, (int)((char *)&weapon_ammo_counts + item * 4),
                item_price_table[item].max_ammo);
        } else if (vehicle_mode == HERO_AS_GIANT_CLANK) {
            if (weapon_hud_item_v.element != -1) {
                set_hud_element_flags(weapon_hud_item_v.element, 0);
                weapon_hud_item_v.element = -1;
            }
            hero->vehicle_hud_element =
                show_hud_element(HUD_SLOT_AMMO | HUD_KEEP_VISIBLE, HUD_NO_ICON, (int)init_hud_counter,
                                 (int)Hud_UpdateCounter, (int)draw_vehicle_health_hud, (int)&hero->vehicle_hp, 200);
        } else {
            if (weapon_hud_item_v.element != -1) {
                set_hud_element_flags(weapon_hud_item_v.element, 0);
                weapon_hud_item_v.element = -1;
            }
        }
    }
}
extern int weapon_hud_item MACRO_ADDR;
extern int weapon_hud_handle MACRO_ADDR;
extern void empty_hud(void);

/* Empties the HUD, and leaves the ammo element out until weapon_hud_suspended is 0 again. */
void reset_hud_and_suspend_weapon_updates(void) {
    empty_hud();
    weapon_hud_suspended = 1;
    weapon_hud_handle = -1;
    weapon_hud_item = 0;
}

/* ---- Drawing pictures of the HUD ---- */

/* Draws picture id of an element at x, y. flags: 1 x, y is the middle, 2 half as big around the middle, 4 twice. */
void hud_frame(HudElement *e, int id, int x, int y, int flags, int alpha) {
    if (id >= 0) {
        HudState *hud = &hud_state_lvl;
        HudFrame *frames = hud->frames;
        HudTexture *images = hud->images;
        HudTexture *image;
        int w0, h0, w, h;
        image = &images[frames[id].image];
        x += e->anim.x_offset;
        y += e->anim.y_offset;
        w0 = 1 << image->width_log2;
        h0 = 1 << image->height_log2;
        w = w0;
        h = h0;
        if (flags & 1) {
            x -= w >> 1;
            y -= h >> 1;
        }
        if (flags & 2) {
            x += w >> 2;
            y += h >> 2;
            w >>= 1;
            h >>= 1;
        }
        if (flags & 4) {
            x -= w0 >> 1;
            y -= h0 >> 1;
            w <<= 1;
            h <<= 1;
        }
        draw_hud_sprite(id, x, y, w, h, alpha);
    }
}
extern int *dma_packet_cursor MACRO_ADDR;

/* draw_hud_sprite (src/game/ui/hud.c) that shows only the first w by h pixels of the picture. */
void draw_cropped_hud_sprite(int tex, int x, int y, int w, int h, int alpha) {
    HudState *hud;
    int *base;
    long *p;

    dma_packet_cursor[0] = DMA_CNT(5);
    dma_packet_cursor[1] = 0;
    dma_packet_cursor[2] = 0;
    dma_packet_cursor[3] = VIF_DIRECT(5);

    base = dma_packet_cursor;
    dma_packet_cursor = base + 4;
    p = (long *)dma_packet_cursor;
    p[0] = GIF_REGLIST_END(7);
    p[1] = GS_REGS_SPRITE;
    p[2] = (long)GetFrameTex(tex);
    hud = &hud_state_lvl;
    p[3] = GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    p[4] = GS_GREY_WITH_ALPHA(alpha);
    p[5] = 0;
    p[6] = GS_XYZ(SCREEN_X(x * 16), SCREEN_Y(y * 16), hud->z);
    p[7] = (h << 20) + w * 16;
    p[8] = GS_XYZ(SCREEN_X((x + w) * 16), SCREEN_Y((y + h) * 16), hud->z);
    p[9] = 0;
    dma_packet_cursor = (int *)((char *)dma_packet_cursor + 80);
}
/* Draws HUD picture id turned a quarter to the left. */
void draw_rotated_hud_sprite(int id, int x, int y, int draw_width, int draw_height, int alpha) {
    HudState *hud = &hud_state_lvl;
    HudTexture *image = &hud->images[hud->frames[id].image];
    int ww = 1 << image->width_log2;
    int hh = 1 << image->height_log2;
    int *base;
    u64 *packet_words;

    dma_packet_cursor[0] = DMA_CNT(7);
    dma_packet_cursor[1] = 0;
    dma_packet_cursor[2] = 0;
    dma_packet_cursor[3] = VIF_DIRECT(7);

    base = dma_packet_cursor;
    dma_packet_cursor = base + 4;
    packet_words = (u64 *)dma_packet_cursor;
    packet_words[0] = GIF_REGLIST_END(11);
    packet_words[1] = GS_REGS_QUAD;
    packet_words[2] = (long)GetFrameTex(id);
    packet_words[3] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    packet_words[4] = GS_GREY_WITH_ALPHA(alpha);
    packet_words[5] = ww * 16;
    packet_words[6] = GS_XYZ(SCREEN_X(x * 16), SCREEN_Y(y * 16), hud->z);
    packet_words[7] = (hh << 20) + ww * 16;
    packet_words[8] = GS_XYZ(SCREEN_X((x + draw_width) * 16), SCREEN_Y(y * 16), hud->z);
    packet_words[9] = 0;
    packet_words[10] = GS_XYZ(SCREEN_X(x * 16), SCREEN_Y((y + draw_height) * 16), hud->z);
    packet_words[11] = hh << 20;
    packet_words[12] = GS_XYZ(SCREEN_X((x + draw_width) * 16), SCREEN_Y((y + draw_height) * 16), hud->z);
    packet_words[13] = 0;
    dma_packet_cursor = (int *)((char *)dma_packet_cursor + 112);
}
/* update function of the ammo element: shows the number at once, and fades the panel and then the text in or out.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/overlays/shared/ui/hud/0023b120.c,
   FUN_L00_0023cdb8. */
void update_weapon_ammo_hud(HudElement *e) {
    u8 *fade = e->fade;
    s32 ammo = *e->value;
    e->shown = ammo;
    if (e->max < ammo)
        e->shown = e->max;
    else if (ammo < 0)
        e->shown = 0;
    if (e->timer >= scale_ticks(5)) {
        e->timer = scale_ticks(5);
        if (fade[0] < weapon_hud_open_steps)
            fade[0]++;
        else if (fade[1] < weapon_hud_text_fade_steps)
            fade[1]++;
    } else {
        e->slide = 1;
        if (fade[1] != 0)
            fade[1]--;
        else if (fade[0] != 0)
            fade[0]--;
        else
            e->slide = HUD_SLIDE_HIDDEN;
    }
}
LINKER_REMNANT("asm/overlays", func_L00_0023D838);

/* ---- Start-up of a level, and the stock of the vendor ---- */

extern int g_gs_texture_allocation_base MACRO_ADDR;
extern int g_gs_texture_allocation_start MACRO_ADDR;
extern int g_gs_texture_allocation_cursor MACRO_ADDR;
extern int game_clock_ticks MACRO_ADDR;

extern char g_class_slot[];
extern char moby_class_slot_records[];
extern char moby_class_slot_flags[];
extern char tie_class_slot_by_id[];
extern char tie_class_slot_records[];
extern char tie_class_slot_flags[];
extern char shrub_class_slot_by_id[];
extern char shrub_class_slot_records[];
extern char shrub_class_slot_flags[];

extern void init_vendor_stock(void);

/* The start-up of a level: runs the init functions in turn, gives the GS texture memory back, empties the tables of the
   moby, tie and shrub classes, unlocks the planet and moves the clock on by 180 ticks. */
void init_level_runtime_state(void) {
    register_audio_stream_callback();
    select_level_vu_chain();
    InitMemSlots();
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_base;
    g_gs_texture_allocation_start = g_gs_texture_allocation_base;
    FastMemSet(coll_hit_moby_record, 0x87654321, 16);
    FastMemSet(g_class_slot, -1, 2048);
    FastMemSet(moby_class_slot_records, -1, 3584);
    FastMemSet(moby_class_slot_flags, 0, 224);
    FastMemSet(tie_class_slot_by_id, -1, 3072);
    FastMemSet(tie_class_slot_records, -1, 2048);
    FastMemSet(tie_class_slot_flags, 0, 128);
    FastMemSet(shrub_class_slot_by_id, -1, 1024);
    FastMemSet(shrub_class_slot_records, -1, 1024);
    FastMemSet(shrub_class_slot_flags, 0, 64);
    InitViewContext();
    UpdateViewContext();
    VU1_initChain();
    register_part_types();
    DMAC_VIF1_Enable();
    init_vendor_stock();
    if (g_current_level_index != LEVEL_VELDIN1) {
        unlock_planet(g_current_level_index);
    }
    game_clock_ticks += 180;
}
extern unsigned char vendor_stock[] MACRO_ADDR;

extern void add_level_item_to_stock(int level);
extern unsigned char gHaveHeliPack[] NOT_SDA;
extern unsigned char items_acquired[] NOT_SDA;

#define ITEM_COUNT 37

/* What the vendor sells in this level. A new game starts with the Bomb Glove and ammo for it; what is in the list but
   belongs to no level goes out, and the item of this level comes in. In a level after the last one the hero has
   everything, and the vendor sells ammo for all the weapons. */
void init_vendor_stock(void) {
    int i, level, item, k;
    unsigned char stock;
    if (g_current_level_index >= LEVEL_COUNT) {
        for (k = 0; k < ITEM_COUNT; k++) {
            (item_available)[k] = 1;
            (items_acquired)[k] = 1;
        }
        vendor_stock[0] = VENDOR_STOCK_AMMO | ITEM_BOMB_GLOVE;
        vendor_stock[1] = VENDOR_STOCK_AMMO | ITEM_PYROCITOR;
        vendor_stock[2] = VENDOR_STOCK_AMMO | ITEM_BLASTER;
        vendor_stock[3] = VENDOR_STOCK_AMMO | ITEM_GLOVE_OF_DOOM;
        vendor_stock[4] = VENDOR_STOCK_AMMO | ITEM_MINE_GLOVE;
        vendor_stock[5] = VENDOR_STOCK_AMMO | ITEM_TAUNTER;
        vendor_stock[6] = VENDOR_STOCK_AMMO | ITEM_DEVASTATOR;
        vendor_stock[7] = VENDOR_STOCK_AMMO | ITEM_WALLOPER;
        vendor_stock[8] = VENDOR_STOCK_AMMO | ITEM_VISIBOMB;
        vendor_stock[9] = VENDOR_STOCK_AMMO | ITEM_DECOY_GLOVE;
        vendor_stock[10] = VENDOR_STOCK_AMMO | ITEM_DRONE_DEVICE;
        vendor_stock[11] = VENDOR_STOCK_AMMO | ITEM_TESLA_CLAW;
        ((int *)VIA_BASE(quick_select_items))[0] = ITEM_BLASTER;
        ((int *)VIA_BASE(quick_select_items))[1] = ITEM_SWINGSHOT;
        ((int *)VIA_BASE(quick_select_items))[2] = ITEM_VISIBOMB;
        ((int *)VIA_BASE(quick_select_items))[3] = ITEM_DEVASTATOR;
        ((int *)VIA_BASE(quick_select_items))[4] = ITEM_MINE_GLOVE;
        ((int *)VIA_BASE(quick_select_items))[5] = ITEM_BOMB_GLOVE;
        ((int *)VIA_BASE(quick_select_items))[6] = ITEM_PYROCITOR;
        ((int *)VIA_BASE(quick_select_items))[7] = ITEM_TESLA_CLAW;
    } else {
        if (gHaveHeliPack[ITEM_BOMB_GLOVE - ITEM_HELI_PACK] == 0) {
            grant_inventory_item(ITEM_BOMB_GLOVE, 1);
            vendor_stock[0] = VENDOR_STOCK_AMMO | ITEM_BOMB_GLOVE;
            *(int *)VIA_BASE(chosen_items) = ITEM_BOMB_GLOVE;
        }
        for (i = 0; i < VENDOR_STOCK_SIZE; i++) {
            stock = vendor_stock[i];
            if (stock == VENDOR_STOCK_EMPTY)
                continue;
            item = stock & VENDOR_STOCK_ITEM;
            if (item == ITEM_BOMB_GLOVE)
                continue;
            for (level = 0; level < LEVEL_COUNT; level++) {
                if (level_item_ids[level] == item)
                    break;
            }
            if (level == LEVEL_COUNT || item == 0) {
                vendor_stock[i] = VENDOR_STOCK_EMPTY;
            }
        }
        add_level_item_to_stock(g_current_level_index);
    }
}

/* Adds the item that belongs to a level to the list of the vendor, unless it or its ammo is there already. */
void add_level_item_to_stock(int level) {
    int item = level_item_ids[level];
    int i;

    if (item == 0) {
        return;
    }
    for (i = 0; (vendor_stock[i] & VENDOR_STOCK_ITEM) != item && vendor_stock[i] != VENDOR_STOCK_EMPTY; i++) {
    }
    if (vendor_stock[i] == VENDOR_STOCK_EMPTY) {
        vendor_stock[i] = item;
    }
}
