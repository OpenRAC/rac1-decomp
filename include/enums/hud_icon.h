#ifndef ENUMS_HUD_ICON_H
#define ENUMS_HUD_ICON_H

/* The elements of the HUD (first argument of show_hud_element, without the flags). An element shows one thing at a
   time; the names say what it mostly shows. */
enum HudSlot {
    HUD_SLOT_AMMO = 0, /* also the trick combo, and the health of a vehicle */
    HUD_SLOT_HEALTH = 1, /* also the health of a boss */
    HUD_SLOT_BOLTS = 2,
    HUD_SLOT_SELECTOR = 3, /* quick select, and the commands of the Gadgebots */
    HUD_SLOT_AIR = 4, /* air under water, and what is in the Suck Cannon */
    HUD_SLOT_COUNTER_A = 5, /* also the progress of a race */
    HUD_SLOT_METER = 6,
    HUD_SLOT_NOTICE = 7, /* something to use is near; also the race timer, and a second counter */
    HUD_SLOT_TEXT = 12
};

/* The icons of the HUD file (GetIconFrame, show_hud_element). Named after what the code draws with them; which picture
   a frame really is, is (assumed). */
enum HudIconId {
    HUD_ICON_COUNTER_A = 2000,
    HUD_ICON_COUNTER_B = 2001,
    HUD_ICON_MORPHORAY_METER = 30003, /* 0 tube, 1 bubble */
    HUD_ICON_HEALTH = 30005,
    HUD_ICON_HEALTH_BUBBLE = 30006, /* 0 to 29 wobble, 30 an empty one (also over a full one), 31 its light */
    HUD_ICON_NOTICE = 30010,
    HUD_ICON_AIR_METER = 30015, /* 0 tube, 1 the same lit up, 2 bubble; also the tube of the Suck Cannon */
    HUD_ICON_BOLTS = 30030,
    HUD_ICON_BOLT_SPIN = 30031, /* 30 frames */
    HUD_ICON_GAUGE = 30040, /* 0 frame, 1 bar, 2 vehicle weapon */
    HUD_ICON_CONTINUE = 30045, /* 0 button, 1 the part that turns around it */
    HUD_ICON_SEGMENT_METER = 30050,
    HUD_ICON_TEXT_FRAME = 30080, /* 0 middle, 1 end */
    HUD_ICON_SELECTOR_CORNER = 59700, /* 0 quick select, 1 Gadgebot commands */
    HUD_ICON_VENDOR_FONT = 59701,
    HUD_ICON_MAP = 59801, /* a frame for each level */
    HUD_ICON_MAP_PARTS = 59802,
    HUD_ICON_SELECTOR_GLOW = 59804,
    HUD_ICON_MENU_PARTS = 59806,
    HUD_ICON_WEAPON_FIRST = 60000 /* plus the item id */
};

#endif /* ENUMS_HUD_ICON_H */
