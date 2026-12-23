#ifndef GAME_RENDER_DRAW_H
#define GAME_RENDER_DRAW_H

/* Functions defined in src/game/render/draw.c. */

#include "common.h"

extern int AddDrawCallback(void *, void *);
/* KEPT: AddDrawCallback as the void function that it is. With the int above, the code of some callers changes. */
extern void AddDrawCallback_void(void *, void *) __asm__("func_001F49B0");
extern void DoGifPaging(void);
extern void draw_whole_frame(void);
extern void DrawTexturedQuad(int, int, int, int, int, int, int, int, long, long);
extern void DrawUIFrame(int, int, int, int, int);
extern void FadeToBlack(int);
extern int FontPrintCenter(int, int, long, void *, int);
extern int FontPrintCenterLarge(int, int, unsigned long, void *, int);
extern int FontPrintCenterSmall(int, int, long, void *, int);
extern void FontPrintNormal(int, int, long, void *, int);
extern void FontPrintSmall(int, int, long, void *, int);
extern void FontSetWindow(void *, int, int, int, int, int, int, int, int);
extern void InitViewContext(void);
extern void ResetDrawGlobals(void);
extern void ResetGsRegisters(void);
extern void ResetGsRegistersPr(void);
extern void SetPalMode(void);
extern void SetupGifPaging(int);
extern void UpdateFog(void);
extern void UpdateViewContext(void);
extern void append_rotated_sprite_quad(float, float, float, float, float, int, int, int, int, int, int, int, float,
                                       float);
extern void append_subpixel_textured_screen_quad(float, float, float, float, int, int, int, int, unsigned long, long);
extern void begin_draw_frame(void);
extern void configure_graphics_projection(int, int, float, float, float, float, float);
extern void configure_graphics_render_target_and_projection(int, int, int, float);
extern void disable_font_color_codes(void);
extern void run_draw_callbacks(void);
extern void draw_outlined_rect(int, int, int, int, int);
extern void emit_rgba_draw_packet(int, int, int, int);
extern void enable_font_color_codes(void);
extern void add_draw_callback_after_particles(void *, void *);
extern void font_print_right(int, int, unsigned long, void *, int);
extern void font_print_right_large(int, int, unsigned long, void *, int);
extern void font_print_right_small(int, int, long, void *, int);
extern void font_print_window_regular(void *, long, void *, int);
extern void font_print_window_small(void *, long, void *, int);
extern void queue_strip_vu_state(void);
extern void initialize_alpha_lookup_table(void);
extern int measure_text_width(void *, int, void *);
extern int measure_text_width_regular(void *, int);
extern int measure_text_width_small(void *, int);
extern void profile_draw_end(void *, int);
extern void profile_draw_begin(void *, int);
extern void draw_frame_without_hud(void);
extern void print_debug_text(int, int, int, void *);
extern int print_debug_text_centered(int, int, int, void *);
extern void project_to_screen(float *, void *);
extern void queue_framebuffer_upload(int);
extern void reset_draw_config(void);
extern void reset_graphics(void);
extern void update_camera_view_matrices(void);

#endif /* GAME_RENDER_DRAW_H */
