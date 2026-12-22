/* The health bar of a boss: a picture beside a bar that is cut into segments. */
#include "common.h"
#include "include_asm.h"
#include "game/ui/hud.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "structs/hud.h"
#include "enums/hud_icon.h"
#include "enums/level.h"

LINKER_REMNANT("asm/overlays", func_L06_0024A080);

extern int truncate_float_to_s32(float);

extern int frame_size;
extern int pal_mode MACRO_ADDR;
extern int g_current_level_index MACRO_ADDR;
extern int l06_hud_segment_meter_center_x SDATA(l06_hud_segment_meter_center_x);
extern float l06_hud_segment_meter_last_segment_fill_scale SDATA(l06_hud_segment_meter_last_segment_fill_scale);
extern float l06_hud_segment_meter_first_segment_fill_scale SDATA(l06_hud_segment_meter_first_segment_fill_scale);

/* The pictures of HUD_ICON_SEGMENT_METER: the bar is made of tiles of 32 x 32 points, the face of the boss (assumed)
   has 48 x 48. */
enum MeterPicture {
    METER_FACE = 0,
    METER_TILE = 1, /* with the line to the next segment (assumed) */
    METER_LAST_TILE = 2,
    METER_BEHIND_TILE = 3,
    METER_BEHIND_FACE = 4
};
#define METER_TILE_SIZE 32
#define METER_FACE_SIZE 48

#define RED 0x800000FF
#define YELLOW 0x8000FFFF
#define GREEN 0x8000FF00

/* Draws the bar in the middle of the screen, at the bottom (on Gemlik at the top), with 3, 6 or 7 segments. The
   filling goes from green over yellow to red. Its first and its last segment are not as long as they look, because
   the ends of the bar are round (assumed), so the filling is corrected there. */
int draw_hud_segment_meter(HudElement *element) {
    int y;
    int ntsc_y;
    int level;
    int segments = 3;
    int x, start_x, front_alpha, back_alpha, color, remaining, tile_count, k;
    int center_x = l06_hud_segment_meter_center_x;
    float alpha, scaled_alpha, fill, step, limit;

    ntsc_y = frame_size - 50;
    y = frame_size - 42;
    if (!pal_mode)
        y = ntsc_y;
    level = g_current_level_index;
    if (level == LEVEL_UMBRIS || level == LEVEL_GEMLIK)
        segments = 6;
    if (level == LEVEL_VELDIN2)
        segments = 7;
    if (element->fade[0] == 0)
        return element->w;
    {
        if (level == LEVEL_GEMLIK) {
            y = 18;
            if (pal_mode != 0)
                y = 10;
        }
        alpha = IntToFloat(element->fade[0]) * 0.125f;
        if (alpha > 1.0f)
            alpha = 1.0f;
        else if (alpha < 0.0f)
            alpha = 0.0f;
        remaining = segments - 1;
        scaled_alpha = alpha * 128.0f;
        back_alpha = truncate_float_to_s32(scaled_alpha);
        front_alpha = truncate_float_to_s32(scaled_alpha);
        start_x = center_x - segments * (METER_TILE_SIZE / 2);
        x = start_x;
        for (k = 0; k < segments; k++) {
            draw_hud_sprite_flipped(GetIconFrame(HUD_ICON_SEGMENT_METER, METER_BEHIND_TILE), x, y + 6, METER_TILE_SIZE,
                                    18, back_alpha);
            x += METER_TILE_SIZE;
        }
        x = 0; /* now the length of the filling */
        color = RED;
        if (element->shown != 0) {
            fill = (float)element->shown / IntToFloat(element->max);
            step = 1.0f / IntToFloat(segments);
            limit = remaining * step;
            if (limit < fill) {
                fill -= limit;
                fill *= l06_hud_segment_meter_last_segment_fill_scale;
                fill += limit;
            } else if (fill < step) {
                fill -= step;
                fill *= l06_hud_segment_meter_first_segment_fill_scale;
                fill += step;
            }
            x = truncate_float_to_s32((float)(segments << 5) * fill);
            if (0.5f < fill) {
                color = FastTweenColor(YELLOW, GREEN, (fill + fill) - 1.0f);
            } else {
                color = FastTweenColor(RED, YELLOW, fill + fill);
            }
        }
        append_screen_rect_packet(start_x, y + 8, start_x + x, y + 26, color, 0);
        x = start_x;
        segments = x - 40; /* KEPT: from here on the x of the face, in the same variable */
        if (remaining > 0) {
            tile_count = remaining;
            do {
                draw_hud_sprite(GetIconFrame(HUD_ICON_SEGMENT_METER, METER_TILE), x, y, METER_TILE_SIZE,
                                METER_TILE_SIZE, front_alpha);
                x += METER_TILE_SIZE;
                tile_count--;
            } while (tile_count != 0);
        }
        draw_hud_sprite(GetIconFrame(HUD_ICON_SEGMENT_METER, METER_LAST_TILE), x, y, METER_TILE_SIZE, METER_TILE_SIZE,
                        front_alpha);
        draw_hud_sprite(GetIconFrame(HUD_ICON_SEGMENT_METER, METER_BEHIND_FACE), segments, y - 8, METER_FACE_SIZE,
                        METER_FACE_SIZE, back_alpha);
        draw_hud_sprite(GetIconFrame(HUD_ICON_SEGMENT_METER, METER_FACE), segments, y - 8, METER_FACE_SIZE,
                        METER_FACE_SIZE, back_alpha);
    }
    return element->w;
}
