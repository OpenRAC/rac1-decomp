#ifndef OVERLAYS_SHARED_WEAPON_HUD_AND_COUNTERS_H
#define OVERLAYS_SHARED_WEAPON_HUD_AND_COUNTERS_H

/* Functions defined in src/overlays/shared/weapon_hud_and_counters.c. */

#include "common.h"
#include "structs/hud.h"

extern int DefaultVtbl_DeleteMoby(float, int, int);
extern void hud_frame(HudElement *, int, int, int, int, int);
extern void Hud_UpdateCounter(HudElement *);
extern void unlink_hud_bank(int);
extern void unpack_hud_banks(int);
extern int draw_bolt_hud(HudElement *);
extern void draw_cropped_hud_sprite(int, int, int, int, int, int);
extern int draw_health_hud(HudElement *);
extern int draw_notice_hud(HudElement *);
extern int draw_quick_select(HudElement *);
extern int draw_gadgebot_selector(HudElement *);
extern int draw_air_hud_meter(HudElement *);
extern int draw_text_hud(HudElement *);
extern int draw_morphoray_hud_meter(HudElement *);
extern int draw_weapon_ammo_hud(HudElement *);
extern void update_weapon_ammo_hud(HudElement *);
extern int draw_vehicle_health_hud(HudElement *);
extern int draw_suck_cannon_hud_gauge(HudElement *);
extern void init_hud_bubbles(HudElement *);
extern int hud_keep_visible(int, int);
extern int hud_corner_from_anchor(HudElement *, int *, int *);
extern void update_hud_bubbles(HudElement *);
extern void init_level_runtime_state(void);
extern void init_bolt_hud(HudElement *);
extern void init_quick_select(HudElement *);
extern void init_gadgebot_selector(HudElement *);
extern void init_health_hud(HudElement *);
extern void init_hud_counter_short(HudElement *);
extern void init_hud_counter_no_offset(HudElement *);
extern void init_hud_counter_value_and_size(HudElement *);
extern void reset_hud_and_suspend_weapon_updates(void);
extern void init_hud_counter(HudElement *);
extern void init_hud_counter_32x32(HudElement *);
extern void select_moby_context(int);
extern void update_bolt_hud(HudElement *);
extern void update_health_hud(HudElement *);
extern void update_suck_cannon_hud_gauge(HudElement *);
extern int update_hud_elements(int);
extern void update_quick_select(HudElement *);
extern void update_notice_hud(HudElement *);
extern void update_gadgebot_selector(HudElement *);

#endif /* OVERLAYS_SHARED_WEAPON_HUD_AND_COUNTERS_H */
