/*
 * The HUD of the executable: the 13 elements and what they show, the pictures and the memory they need, and the
 * functions that draw flat things on the screen. The menu, the map and the vendor use these last ones too.
 *
 * An element (HudElement, structs/hud.h) has a function each to start, update and draw it. show_hud_element puts
 * something in it; the old content slides out first. What the elements of a level show is in
 * src/overlays/shared/weapon_hud_and_counters.c. See docs/game/ui.md.
 *
 * hud.cpp in the original source; text 0x1FF668-0x201D58. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "structs/hud.h"
#include "structs/gs.h"
#include "structs/gs_packet.h"
#include "asm_functions/executable.h"
#include "core/gs/load_image.h"
#include "enums/game_mode.h"
#include "enums/hud_icon.h"

extern HudIcon *hud_icon_table;

/* Returns the row of the icon in hud_icon_table, or the last row when it is not there. */
int Hud_GetIconIndex(int icon_id) {
    HudIcon *icons = hud_icon_table;
    int i = 0;

    while (icons[i].id != HUD_NO_ICON && icons[i].id != icon_id) {
        i++;
    }
    return i;
}

extern HudState hud_state NOT_SDA;
extern char *Hud_HeapAlloc_d(int, int, char *, int) __asm__("func_001FFAB8");
extern char hud_file_str[];
extern unsigned char *hud_bank_main MACRO_ADDR;
extern unsigned char *hud_bank_cursor MACRO_ADDR;
extern unsigned char *hud_bank_end MACRO_ADDR;
extern unsigned char *hud_bank_aux MACRO_ADDR;
extern HudElement hud_chan_slots[] NOT_SDA;

#define HUD_BANK_MAIN_SIZE 0x2800
#define HUD_BANK_AUX_SIZE 0x1400

/* Empties all elements. The first time it also gets the memory for the HUD banks. */
void init_hud(void) {
    HudState *hud = &hud_state;
    int i;
    unsigned char *buf;

    hud->next_id = 0;
    hud->keep_all_visible = 0;
    for (i = 0; i < HUD_ELEMENT_COUNT; i++) {
        hud_chan_slots[i].id = -1;
        hud_chan_slots[i].next_icon = 0x10000; /* no icon has this id, so show_hud_element sees a change */
        show_hud_element(i, HUD_NO_ICON, 0, 0, 0, 0, 1);
        hud_chan_slots[i].timer = 0;
        hud_chan_slots[i].slide = HUD_SLIDE_HIDDEN;
        hud_chan_slots[i].flags = 0;
        hud_chan_slots[i].next_flags = 0;
    }
    if (hud_bank_main == 0) {
        hud_bank_main = (unsigned char *)Hud_HeapAlloc_d(HUD_BANK_MAIN_SIZE, 0, hud_file_str, 277);
        hud_bank_aux = (unsigned char *)Hud_HeapAlloc_d(HUD_BANK_AUX_SIZE, 0, hud_file_str, 278);
    }
    buf = hud_bank_main;
    hud_bank_end = buf + HUD_BANK_MAIN_SIZE;
    hud_bank_cursor = buf;
    FastMemZero16(buf, HUD_BANK_MAIN_SIZE);
    hud_bank_main[32] = 255;
}

/* Padding: the next function starts at a multiple of 8. */
__asm__(".section .text\n\tnop\n");


/* Bank number bank is now loaded at addr: turns the offsets of its images and palettes into addresses. */
void LinkHudBank(int bank, int addr) {
    int *banks;
    int *slot;
    int start;
    int end;
    int i;

    banks = hud_state.header->bank_address;
    slot = &banks[bank];
    if (*slot != 0) {
        return;
    }

    addr = (addr + 15) & ~15U;
    *slot = addr;

    if (bank != 0) {
        start = hud_state.header->palette_ends[bank - 1];
    } else {
        start = 0;
    }
    end = hud_state.header->palette_ends[bank];

    for (i = start; i < end; i++) {
        hud_state.palettes[i].data &= ~HUD_NOT_LOADED;
        hud_state.palettes[i].data += addr;
    }

    if (bank != 0) {
        start = hud_state.header->image_ends[bank - 1];
    } else {
        start = 0;
    }
    end = hud_state.header->image_ends[bank];

    for (i = start; i < end; i++) {
        hud_state.images[i].data &= ~HUD_NOT_LOADED;
        hud_state.images[i].data += addr;
    }
}

LINKER_REMNANT("asm/remnants/text", func_001FF950);

extern s32 depth_buffer_address MACRO_ADDR;
extern void LinkHudBank(s32 bank, s32 base);
extern void Hud_sendTexture_r(u32 data, s32 dbp, s32 psm, s32 wlog, s32 hlog, s32 immediate) __asm__("func_00201348");

/* Uploads the images of one HUD bank to GS memory, from the depth buffer address up, and records where each one is.
   Bank 0 is linked first when that has not been done yet.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/ui/hud/hud_send_resident_bank.c, hud_send_resident_bank. */
void Hud_SendResidentBank(s32 bank, s32 base, s32 immediate) {
    HudFileHeader *header;
    s32 address;
    s32 bank_offset;
    s32 first;
    s32 end;
    s32 i;
    s32 block;
    s32 width_log2;
    s32 height_log2;
    s32 size;

    if (hud_state.header->bank_address[bank] == 0) {
        LinkHudBank(0, base);
        address = depth_buffer_address;
    } else {
        address = depth_buffer_address;
    }
    header = hud_state.header;
    bank_offset = bank << 2;
    first = bank == 0 ? 0 : header->image_ends[bank - 1];
    i = first;
    /* KEPT: image_ends[bank], with the offset of the row worked out before. */
    end = *(s32 *)((u8 *)hud_state.header + bank_offset + (int)((HudFileHeader *)0)->image_ends);
    for (; i < end; i++) {
        block = address >> 8;
        width_log2 = hud_state.images[i].width_log2;
        height_log2 = hud_state.images[i].height_log2;
        size = 1 << (width_log2 + height_log2);
        Hud_sendTexture_r(hud_state.images[i].data, block, GS_PIXELS_8H, width_log2, height_log2, immediate);
        address += size * 4;
        hud_state.images[i].gs_block = block;
    }
}

extern int hud_heap_base NOT_SDA;

#define HUD_HEAP_SIZE 0x64000

/* Gives all memory of the HUD heap back. */
void Hud_HeapReset(void) {
    HudState *hud = &hud_state;
    int base = hud_heap_base;
    hud->heap_end = base + HUD_HEAP_SIZE;
    hud->heap_next = base;
}

/* Takes size bytes from the HUD heap, or returns 0 when it is full. Single pieces are never given back. */
int Hud_HeapAlloc(int size) {
    HudState *hud = &hud_state;
    int block;

    if (hud->heap_next == 0) {
        Hud_HeapReset();
    }
    if (hud->heap_end - hud->heap_next < size) {
        return 0;
    }
    block = hud->heap_next;
    size = (size + 15) & ~15U;
    hud->heap_next = block + size;
    return block;
}

__asm__(".section .text\n"
        "\tnop\n"
        "\tnop\n"
        "\tnop\n"
        "");

extern int g_game_mode MACRO_ADDR;
extern void start_hud_element(HudElement *e);

/* Shows something in a HUD element. element is its number (0 to 12) plus flags (HUD_KEEP_VISIBLE, HUD_SWAP_AT_ONCE).
   Returns the id it has now; the same id as before when it already shows just that. */
int show_hud_element(int element, int icon, int init, int update, int draw, int value, int max) {
    int slot = element & HUD_SLOT_BITS;
    HudElement *e = (HudElement *)((char *)hud_chan_slots + slot * sizeof(HudElement));
    int flags = element & HUD_FLAG_BITS;
    int swap;
    int id;

    if (g_game_mode == GAME_MODE_VENDOR && slot != HUD_SLOT_BOLTS && slot != HUD_SLOT_AMMO) {
        return 0;
    }
    if ((int)e->next_value == value && e->next_max == max && e->next_icon == icon && e->next_flags == flags &&
        (int)e->next_init == init && (int)e->next_update == update && (int)e->next_draw == draw) {
        return e->id;
    }
    id = hud_state.next_id;
    e->next_value = (s32 *)value;
    swap = flags & e->flags;
    e->id = id;
    swap = swap & HUD_SWAP_AT_ONCE;
    id = id + 1;
    e->next_max = max;
    hud_state.next_id = id;
    e->next_icon = icon;
    e->next_init = (HudElementFunc)init;
    e->next_update = (HudElementFunc)update;
    e->next_draw = (HudElementFunc)draw;
    e->pending = 1;
    e->next_flags = flags;
    e->timer = 0;
    *(s32 *)e->fade = 0; /* KEPT: all four at once */
    if (swap != 0) {
        start_hud_element(e);
    }
    return e->id;
}

extern void set_hud_element_icon(HudElement *, int);


/* Starts what waits in this element: the next_ values become the real ones, and init runs. */
void start_hud_element(HudElement *e) {
    set_hud_element_icon(e, e->next_icon);
    e->flags = e->next_flags;
    e->update = e->next_update;
    e->draw = e->next_draw;
    e->value = e->next_value;
    e->max = e->next_max;
    e->init = e->next_init;
    if (e->init != 0) {
        e->init(e);
    }
    e->pending = 0;
}


/* Lets the element with this id slide out. Returns 0 when there is none. */
int remove_hud_item(int id) {
    int i;
    for (i = 0; i < HUD_ELEMENT_COUNT; i++) {
        if (hud_chan_slots[i].id == id) {
            break;
        }
    }
    if (i < HUD_ELEMENT_COUNT) {
        show_hud_element(i, HUD_NO_ICON, 0, 0, 0, 0, 0);
        return 1;
    }
    return 0;
}

extern int Hud_GetIconIndex(int);

/* Gives the element an icon. */
void set_hud_element_icon(HudElement *e, int icon_id) {
    HudState *hud;
    int row;
    u16 id;

    row = Hud_GetIconIndex(icon_id);
    hud = &hud_state;
    id = hud->icons[row].id;
    e->anim.icon = row;
    e->icon = id;
    e->anim.mode = hud->icons[row].mode;
    e->anim.frame = hud->icons[row].first_frame;
}

LINKER_REMNANT("asm/remnants/text", func_001FFD98);

/* Changes the flags of the element with this id. Callers use 0 to let one that was kept visible go. */
void set_hud_element_flags(int id, int flags) {
    int i;
    for (i = 0; i < HUD_ELEMENT_COUNT; i++) {
        if (hud_chan_slots[i].id == id) {
            break;
        }
    }
    if (i < HUD_ELEMENT_COUNT) {
        hud_chan_slots[i].next_flags = flags;
        if (hud_chan_slots[i].pending == 0) {
            hud_chan_slots[i].flags = flags;
        }
    }
}

LINKER_REMNANT("asm/remnants/text", func_001FFE18);

typedef struct {
    char b[19];
} MessageLabel;

#define MESSAGE_SIZE 80
extern MessageLabel message_text_buffer NOT_SDA;
extern MessageLabel message_too_long_label NOT_SDA;


/* Copies a message into the shared buffer. */
void copy_text_to_shared_buffer(void *text) {
    if ((unsigned int)libc_strlen(text) < MESSAGE_SIZE) {
        /* BUG: the label is "(Message too long)", but the test is true for text that fits; and the copy below writes
           over it either way. */
        message_text_buffer = message_too_long_label;
    }
    libc_strcpy(&message_text_buffer, text);
}

LINKER_REMNANT("asm/remnants/text", func_001FFF08);

extern int ResourceCounter SDATA(ResourceCounter);

/* Counts the resource counter down by one until it reaches 0. */
void decrement_resource_counter(void) {
    int v = ResourceCounter;
    if (v != 0) {
        ResourceCounter = v - 1;
    }
}

extern int letterbox_enabled MACRO_ADDR;
extern int hud_msg_count MACRO_ADDR;
extern int hud_msg_alpha MACRO_ADDR;
extern int hud_msg_y MACRO_ADDR;
extern char hud_msg_text1[];
extern unsigned char hud_msg_text2[];

extern void draw_framed_text(int, int, int, int);

#define HUD_DEPTH 0xFFFFF0
#define HUD_MESSAGE_FADE_FRAMES 8
#define HUD_MESSAGE_TWO_TEXTS 1000 /* added to hud_msg_count: the second text shows too */

/* Draws all elements, then the message over them, which fades in and out. */
void update_hud(void) {
    HudState *hud = &hud_state;
    int i;
    HudElement *e;
    int color;

    if (hud->skip_update != 0 || letterbox_enabled != 0) {
        hud->skip_update = 0;
        return;
    }
    hud->z = HUD_DEPTH;
    e = hud_chan_slots;
    for (i = 0; i < HUD_ELEMENT_COUNT; i++) {
        if (e->draw != 0) {
            e->draw(e);
        }
        e++;
    }
    if ((hud_msg_count != 0 || hud_msg_alpha != 0) && g_game_mode == GAME_MODE_PLAY) {
        if (hud_msg_count != 0) {
            hud_msg_alpha += 128 / scale_game_frame_count(HUD_MESSAGE_FADE_FRAMES);
            if (hud_msg_alpha > 128) {
                hud_msg_alpha = 128;
            }
        } else {
            hud_msg_alpha -= 128 / scale_game_frame_count(HUD_MESSAGE_FADE_FRAMES);
            if (hud_msg_alpha < 0) {
                hud_msg_alpha = 0;
            }
        }
        color = (hud_msg_alpha << 24) + 0xF0F0F0;
        draw_framed_text(256, hud_msg_y, color, (int)hud_msg_text1);
        if (hud_msg_text2[0] != 0 && hud_msg_count > HUD_MESSAGE_TWO_TEXTS) {
            draw_framed_text(256, hud_msg_y, color, (int)hud_msg_text2);
        }
        if (hud_msg_count != 0) {
            hud_msg_count--;
        }
        if (hud_msg_count == HUD_MESSAGE_TWO_TEXTS) {
            hud_msg_count = 0;
        }
    } else {
        hud_msg_y = 100;
    }
}

LINKER_REMNANT("asm/remnants/text", func_00200190);

/* Returns the picture number of frame number sub of an icon, or 0 when there is none or its bank is not loaded. */
int GetIconFrame(int icon_id, int sub) {
    int row;
    HudState *hud;
    HudIcon *icon;
    int frame;
    HudFrame *picture;

    row = Hud_GetIconIndex(icon_id);
    hud = &hud_state;
    /* KEPT: both sums as numbers; pointer sums swap the operands of the addition. */
    icon = (HudIcon *)(row * sizeof(HudIcon) + (int)hud->icons);
    if (icon->id == HUD_NO_ICON) {
        return 0;
    }
    if (sub >= icon->count) {
        return 0;
    }
    frame = icon->first_frame + sub;
    picture = (HudFrame *)(frame * sizeof(HudFrame) + (int)hud->frames);
    if (hud->palettes[picture->palette].data & HUD_NOT_LOADED) {
        return 0;
    }
    if ((hud->images[picture->image].data & HUD_NOT_LOADED) == 0) {
        return frame;
    }
    return 0;
}

__asm__(".section .text\n\tnop\n");

extern s32 g_gs_texture_allocation_cursor MACRO_ADDR;
extern s32 g_gs_texture_allocation_base MACRO_ADDR;
extern s32 pending_texture_upload_count MACRO_ADDR;
extern struct TextureUpload pending_texture_uploads[];

/* What a queued upload has for a part that is there already: the last 4 KB of GS memory. The picture is then the
   palette once more, 32x32 at that place. */
#define UNUSED_BLOCK ((TEXTURE_MEMORY - 0x1000) >> 8)

u64 func_00200248_r(s32 frame_id) __asm__("func_00200248");
/* get_frame_tex: returns the value of the TEX0 register for a HUD picture. The first time it gives the picture and its
   palette a place in GS memory and queues their upload.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/gameplay/animation/get_frame_texture.c, get_frame_texture. */
u64 func_00200248_r(s32 frame_id) {
    HudFrame *frame;
    HudTexture *palette;
    HudTexture *image;
    TextureUpload *packet;
    TextureUpload *initial_packet;
    TextureUpload *palette_packet;
    u32 packet_offset;
    u32 queued_transfer;
    s32 image_upload_count;
    s32 allocation_cursor;
    u8 width_log2;
    u8 height_log2;
    s32 palette_data;
    s32 pixels;
    s32 buffer_width;
    u64 tex0_word;
    u64 palette_word;

    /* KEPT: the sum as numbers; a pointer sum swaps the operands of the addition. */
    frame = (HudFrame *)(frame_id * sizeof(HudFrame) + (s32)hud_state.frames);
    palette = &hud_state.palettes[frame->palette];
    image = &hud_state.images[frame->image];
    queued_transfer = 0;

    if (palette->gs_block == 0 || image->gs_block == 0) {
        /* Retail fills this first packet even when the queue is already full. */
        packet_offset = pending_texture_upload_count * 16;
        palette_data = palette->data;
        initial_packet = pending_texture_uploads + pending_texture_upload_count;
        initial_packet->clut_data = palette_data;
        initial_packet->unk_04 = 0;
        initial_packet->cbp = UNUSED_BLOCK;
        *(s32 *)((u8 *)pending_texture_uploads + packet_offset + 8) = /* KEPT: image_data */ palette->data;
        initial_packet->tw = 5;
        initial_packet->th = 5;
        initial_packet->tbp = UNUSED_BLOCK;
    }

    if (palette->gs_block == 0) {
        palette->gs_block = g_gs_texture_allocation_cursor >> 8;
        g_gs_texture_allocation_cursor += GS_PALETTE_SIZE;
        if (pending_texture_upload_count < MAX_TEXTURE_UPLOADS) {
            queued_transfer = 1;
            palette_packet = pending_texture_uploads + pending_texture_upload_count;
            palette_packet->clut_data = palette->data;
            palette_packet->unk_04 = 0;
            palette_packet->cbp = palette->gs_block;
        }
    }

    if (image->gs_block == 0) {
        height_log2 = image->height_log2;
        width_log2 = image->width_log2;
        allocation_cursor = g_gs_texture_allocation_cursor;
        image->gs_block = allocation_cursor >> 8;
        if (height_log2 < width_log2) {
            height_log2 += width_log2 - height_log2;
        }
        g_gs_texture_allocation_cursor = allocation_cursor + (1 << (height_log2 * 2));
        image_upload_count = pending_texture_upload_count;
        if (image_upload_count < MAX_TEXTURE_UPLOADS) {
            queued_transfer = 1;
            packet = pending_texture_uploads + image_upload_count;
            *(s32 *)((u8 *)pending_texture_uploads + image_upload_count * 16 + 8) = /* KEPT: image_data */ image->data;
            packet->tw = image->width_log2;
            packet->th = image->height_log2;
            packet->tbp = image->gs_block;
        }
    }

    if (queued_transfer != 0) {
        pending_texture_upload_count += 1;
    }

    buffer_width = image->width_log2 - 6;
    if (buffer_width < 0) {
        buffer_width = 0;
    }
    pixels = GS_PIXELS_8;
    if (image->gs_block < (g_gs_texture_allocation_base >> 8)) {
        pixels = GS_PIXELS_8H;
    }
    buffer_width = 1 << buffer_width;
    tex0_word = image->gs_block | GS_TEX0_BUFFER_WIDTH(buffer_width);
    tex0_word |= GS_TEX0_PIXELS(pixels);
    tex0_word |= GS_TEX0_WIDTH_LOG2(image->width_log2);
    tex0_word |= GS_TEX0_HEIGHT_LOG2(image->height_log2);
    palette_word = GS_TEX0_PALETTE_BLOCK(palette->gs_block);
    palette_word |= GS_TEX0_HAS_ALPHA;
    tex0_word |= palette_word;
    tex0_word |= GS_TEX0_LOAD_PALETTE;
    return tex0_word;
}

extern int *g_render_packet_cursor MACRO_ADDR;
extern int g_screen_extent[];

/* Draws picture tex of the HUD (GetIconFrame) at x, y with the size w, h in pixels. */
void draw_hud_sprite(int tex, int x, int y, int w, int h, int alpha) {
    HudState *hud = &hud_state;
    HudTexture *image = &hud->images[hud->frames[tex].image];
    int th;
    int tw;
    int *base;
    long *p;

    tw = 1 << image->width_log2;
    th = 1 << image->height_log2;
    g_render_packet_cursor[0] = DMA_CNT(5);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(5);

    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    p = (long *)g_render_packet_cursor;
    p[0] = GIF_REGLIST_END(7);
    p[1] = GS_REGS_SPRITE;
    p[2] = GetFrameTex(tex);
    p[3] = GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    p[4] = GS_GREY_WITH_ALPHA(alpha);
    p[5] = 0;
    p[6] = GS_XYZ(SCREEN_X(x * 16), SCREEN_Y(y * 16), hud->z);
    p[7] = (th << 20) + tw * 16;
    p[8] = GS_XYZ(SCREEN_X((x + w) * 16), SCREEN_Y((y + h) * 16), hud->z);
    p[9] = 0;
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 0x50);
}

/* draw_hud_sprite turned upside down and mirrored: the right end of a frame from its left end. */
void draw_hud_sprite_flipped(int tex, int x, int y, int w, int h, int alpha) {
    HudState *hud = &hud_state;
    HudTexture *image = &hud->images[hud->frames[tex].image];
    int th;
    int tw;
    int *base;
    long *p;

    tw = 1 << image->width_log2;
    th = 1 << image->height_log2;
    g_render_packet_cursor[0] = DMA_CNT(7);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(7);

    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    p = (long *)g_render_packet_cursor;
    p[0] = GIF_REGLIST_END(11);
    p[1] = GS_REGS_QUAD;
    p[2] = GetFrameTex(tex);
    p[3] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    p[4] = GS_GREY_WITH_ALPHA(alpha);
    p[5] = tw * 16;
    p[6] = GS_XYZ(SCREEN_X(x * 16), SCREEN_Y((y + h) * 16), hud->z);
    p[7] = (th << 20) + tw * 16;
    p[8] = GS_XYZ(SCREEN_X(x * 16), SCREEN_Y(y * 16), hud->z);
    p[9] = 0;
    p[10] = GS_XYZ(SCREEN_X((x + w) * 16), SCREEN_Y((y + h) * 16), hud->z);
    p[11] = th << 20;
    p[12] = GS_XYZ(SCREEN_X((x + w) * 16), SCREEN_Y(y * 16), hud->z);
    p[13] = 0;
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 0x70);
}

LINKER_REMNANT("asm/remnants/text", func_002008B0);

/* draw_hud_sprite with the place and size in 16ths of a pixel. */
void draw_hud_sprite_subpixel(int tex, int x, int y, int w, int h, int alpha) {
    HudState *hud = &hud_state;
    HudTexture *image = &hud->images[hud->frames[tex].image];
    int th;
    int tw;
    int *base;
    long *p;

    tw = 1 << image->width_log2;
    th = 1 << image->height_log2;
    g_render_packet_cursor[0] = DMA_CNT(5);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(5);

    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    p = (long *)g_render_packet_cursor;
    p[0] = GIF_REGLIST_END(7);
    p[1] = GS_REGS_SPRITE;
    p[2] = GetFrameTex(tex);
    p[3] = GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    p[4] = GS_GREY_WITH_ALPHA(alpha);
    p[5] = 0;
    p[6] = GS_XYZ(SCREEN_X(x), SCREEN_Y(y), hud->z);
    p[7] = (th << 20) + tw * 16;
    p[8] = GS_XYZ(SCREEN_X(x + w), SCREEN_Y(y + h), hud->z);
    p[9] = 0;
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 0x50);
}

/* draw_hud_sprite_subpixel that starts at u, v in the picture, also in 16ths. */
void draw_hud_sprite_uv(int tex, int x, int y, int w, int h, int u, int v, int alpha) {
    HudState *hud = &hud_state;
    HudTexture *image;
    int th;
    int tw;
    int *base;
    long *p;

    image = &hud->images[hud->frames[tex].image];
    tw = 1 << (image->width_log2 + 4);
    th = 1 << (image->height_log2 + 4);
    g_render_packet_cursor[0] = DMA_CNT(5);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(5);

    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    p = (long *)g_render_packet_cursor;
    p[0] = GIF_REGLIST_END(7);
    p[1] = GS_REGS_SPRITE;
    p[2] = GetFrameTex(tex);
    p[3] = GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    p[4] = GS_GREY_WITH_ALPHA(alpha);
    p[5] = GS_UV(u, v);
    p[6] = GS_XYZ(SCREEN_X(x), SCREEN_Y(y), hud->z);
    p[7] = GS_UV(u + tw, v + th);
    p[8] = GS_XYZ(SCREEN_X(x + w), SCREEN_Y(y + h), hud->z);
    p[9] = 0;
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 0x50);
}


/* Draws a part of any texture (tex0 is the value of its TEX0 register) as a sprite. Places and the size on the screen
   are in 16ths of a pixel, the size in the texture is its log2. */
void append_power_of_two_textured_screen_sprite(long tex0, s32 x, s32 y, s32 width_log2, s32 height_log2, s32 w, s32 h,
                                                s32 u, s32 v, s32 alpha) {
    int *base;
    long *p;
    HudState *hud = &hud_state;

    g_render_packet_cursor[0] = DMA_CNT(5);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(5);
    base = g_render_packet_cursor;
    p = (long *)(base + 4);
    g_render_packet_cursor = (int *)p;
    p[0] = GIF_REGLIST_END(7);
    p[1] = GS_REGS_SPRITE;
    p[2] = tex0;
    p[4] = GS_GREY_WITH_ALPHA(alpha);
    p[3] = GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    p[5] = GS_UV(u, v);
    p[6] = GS_XYZ(SCREEN_X(x), SCREEN_Y(y), hud->z);
    p[7] = GS_UV(u + (1 << (width_log2 + 4)), v + (1 << (height_log2 + 4)));
    p[8] = GS_XYZ(SCREEN_X(x + w), SCREEN_Y(y + h), hud->z);
    p[9] = 0;
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 80);
}


/* Draws a texture (tex0 is the value of its TEX0 register) turned by rot around x, y. w and h go from the middle to
   the sides. */
void draw_rotated_sprite(int tex_width, int tex_height, long tex0, float x, float y, float w, float h, float rot) {
    float a[4];
    float b[4];
    float pos[4];
    float c0[4];
    float c1[4];
    float c2[4];
    float c3[4];
    int *base;
    long *p;
    HudState *hud;

    pos[0] = x;
    pos[1] = y;
    a[0] = h * FastSin(rot);
    a[1] = h * FastCos(rot);
    b[0] = -w * FastCos(rot);
    b[1] = w * FastSin(rot);
    FastVecAdd(c0, pos, a);
    FastVecSub(c0, c0, b);
    FastVecAdd(c1, pos, a);
    FastVecAdd(c1, c1, b);
    FastVecSub(c2, pos, a);
    FastVecSub(c2, c2, b);
    FastVecSub(c3, pos, a);
    FastVecAdd(c3, c3, b);

    g_render_packet_cursor[0] = DMA_CNT(7);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(7);
    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    p = (long *)g_render_packet_cursor;
    hud = &hud_state;
    p[0] = GIF_REGLIST_END(11);
    p[1] = GS_REGS_QUAD;
    p[2] = tex0;
    p[3] = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    p[4] = GS_GREY_WITH_ALPHA(128);
    p[5] = tex_width * 16;
    p[6] = GS_XYZ(SCREEN_X((int)c0[0]), SCREEN_Y((int)c0[1]), hud->z);
    p[7] = tex_height * 0x100000 + tex_width * 16;
    p[8] = GS_XYZ(SCREEN_X((int)c1[0]), SCREEN_Y((int)c1[1]), hud->z);
    p[9] = 0;
    p[10] = GS_XYZ(SCREEN_X((int)c2[0]), SCREEN_Y((int)c2[1]), hud->z);
    p[11] = tex_height * 0x100000;
    p[12] = GS_XYZ(SCREEN_X((int)c3[0]), SCREEN_Y((int)c3[1]), hud->z);
    p[13] = 0;
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 0x70);
}

/* Draws the part u0, v0 to u1, v1 of a HUD picture between two corners, all in 16ths of a pixel.
   Adapted from Lombyte's project (GPL-3.0). */
void draw_hud_sprite_rect(int tex, int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1, int alpha) {
    int *base;
    long *p;
    HudState *hud;

    g_render_packet_cursor[0] = DMA_CNT(5);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(5);
    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    p = (long *)g_render_packet_cursor;
    p[0] = GIF_REGLIST_END(7);
    p[1] = GS_REGS_SPRITE;
    p[2] = GetFrameTex(tex);
    p[3] = GS_PRIM_SPRITE | GS_PRIM_TEXTURE | GS_PRIM_BLEND | GS_PRIM_UV;
    p[4] = GS_GREY_WITH_ALPHA(alpha);
    p[5] = GS_UV(u0, v0);
    hud = &hud_state;
    p[6] = GS_XYZ(SCREEN_X(x0), SCREEN_Y(y0), hud->z);
    p[7] = GS_UV(u1, v1);
    p[8] = GS_XYZ(SCREEN_X(x1), SCREEN_Y(y1), hud->z);
    p[9] = 0;
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 0x50);
}

extern void sceGsSetDefLoadImage_v(void *, int, int, int, int, int, int, int) __asm__("func_00122630");

/* Uploads pixels of 8 bits to block dbp of GS memory, in the form psm: now, or with the next draw packets when
   immediate is 0. */
void Hud_sendTexture(char *data, int dbp, int psm, int width_log2, int height_log2, int immediate) {
    char buf[96];
    int quadwords;
    int dbw;
    int psm_word;
    short dbp_arg, dbw_arg, width, height;
    void *packet;
    int *base;

    quadwords = 1 << (width_log2 + height_log2 - 4);
    dbw = (1 << width_log2) >> 6; /* buffer width in units of 64 pixels */
    if (dbw <= 0) {
        dbw = 1;
    }

    psm_word = psm;
    if (immediate == 0) {
        g_render_packet_cursor[0] = DMA_CNT(6);
        g_render_packet_cursor[1] = 0;
        g_render_packet_cursor[2] = 0;
        g_render_packet_cursor[3] = VIF_DIRECT(6);
        base = g_render_packet_cursor;
        packet = base + 4;
        g_render_packet_cursor = base + 28;
    } else {
        packet = buf;
    }

    dbp_arg = dbp;
    dbw_arg = dbw;
    psm_word = (short)psm_word;
    width = 1 << width_log2;
    height = 1 << height_log2;

    sceGsSetDefLoadImage_v(packet, dbp_arg, dbw_arg, psm_word, 0, 0, width, height);

    if (immediate == 0) {
        int *cur = g_render_packet_cursor;
        cur[0] = DMA_REF(quadwords);
        g_render_packet_cursor[1] = (int)data;
        g_render_packet_cursor[2] = 0;
        g_render_packet_cursor[3] = VIF_DIRECT(quadwords);
        g_render_packet_cursor = g_render_packet_cursor + 4;
    } else {
        flush_cache(0);
        sceGsExecLoadImage(packet, data);
    }
}


/* Corner of a flat shape: in 16ths of a pixel, or in pixels. */
#define FLAT_CORNER(x, y, z) GS_XYZ(SCREEN_X(x), SCREEN_Y(y), z)
#define FLAT_CORNER_PIXELS(x, y, z) GS_XYZ((x) * 16 + g_screen_extent[4] - 16, (y) * 16 + g_screen_extent[5] - 16, z)

/* Draws a line from x0, y0 to x1, y1. They are in pixels, or with subpixel in 16ths of one. */
void draw_hud_line(int x0, int y0, int x1, int y1, long color, int subpixel) {
    int *base;
    long *p;

    g_render_packet_cursor[0] = DMA_CNT(3);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(3);

    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    p = (long *)base;
    p[2] = GIF_REGLIST(4);
    p[3] = GS_REGS_FLAT;
    p[4] = GS_PRIM_LINE | GS_PRIM_BLEND;
    p[5] = color;
    if (subpixel != 0) {
        p[6] = FLAT_CORNER(x0, y0, HUD_DEPTH);
        p[7] = FLAT_CORNER(x1, y1, HUD_DEPTH);
    } else {
        p[6] = FLAT_CORNER_PIXELS(x0, y0, HUD_DEPTH);
        p[7] = FLAT_CORNER_PIXELS(x1, y1, HUD_DEPTH);
    }
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 48);
}


/* draw_hud_line for a filled rectangle. */
void append_screen_rect_packet(int x0, int y0, int x1, int y1, long color, int subpixel) {
    int *base;
    long *p;

    g_render_packet_cursor[0] = DMA_CNT(3);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(3);

    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    p = (long *)base;
    p[2] = GIF_REGLIST(4);
    p[3] = GS_REGS_FLAT;
    p[4] = GS_PRIM_SPRITE | GS_PRIM_BLEND;
    p[5] = color;
    if (subpixel != 0) {
        p[6] = FLAT_CORNER(x0, y0, HUD_DEPTH);
        p[7] = FLAT_CORNER(x1, y1, HUD_DEPTH);
    } else {
        p[6] = FLAT_CORNER_PIXELS(x0, y0, HUD_DEPTH);
        p[7] = FLAT_CORNER_PIXELS(x1, y1, HUD_DEPTH);
    }
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 48);
}


/* append_screen_rect_packet at a depth of its own. */
void draw_hud_rect_depth(int x0, int y0, int x1, int y1, long color, int z, int subpixel) {
    int *base;
    long *p;

    g_render_packet_cursor[0] = DMA_CNT(3);
    g_render_packet_cursor[1] = 0;
    g_render_packet_cursor[2] = 0;
    g_render_packet_cursor[3] = VIF_DIRECT(3);

    base = g_render_packet_cursor;
    g_render_packet_cursor = base + 4;
    p = (long *)base;
    p[2] = GIF_REGLIST(4);
    p[3] = GS_REGS_FLAT;
    p[4] = GS_PRIM_SPRITE | GS_PRIM_BLEND;
    p[5] = color;
    if (subpixel != 0) {
        p[6] = FLAT_CORNER(x0, y0, z);
        p[7] = FLAT_CORNER(x1, y1, z);
    } else {
        p[6] = FLAT_CORNER_PIXELS(x0, y0, z);
        p[7] = FLAT_CORNER_PIXELS(x1, y1, z);
    }
    g_render_packet_cursor = (int *)((char *)g_render_packet_cursor + 48);
}

LINKER_REMNANT("asm/remnants/text", func_00201948);

extern int GetIconFrame(int, int);
extern void draw_hud_sprite(int, int, int, int, int, int);
extern void draw_hud_sprite_flipped(int, int, int, int, int, int);

/* Draws the bar behind a line of text, all in pixels. The two ends are 32 pixels wide, the right one is the left one
   turned round, and the middle is stretched. */
void draw_stretchable_ui_frame(int x, int y, int width, int height, int alpha) {
    int middle = GetIconFrame(HUD_ICON_TEXT_FRAME, 0);
    int end = GetIconFrame(HUD_ICON_TEXT_FRAME, 1);

    draw_hud_sprite(end, x, y, 32, height, alpha);
    draw_hud_sprite(middle, x + 32, y, width - 64, height, alpha);
    x = x + width;
    draw_hud_sprite_flipped(end, x - 32, y, 32, height, alpha);
}

extern s32 FontPrintCenterLarge_r(s32, s32, u64, s32, s32) __asm__("func_001F6FD8");
extern void draw_stretchable_ui_frame(s32, s32, s32, s32, s32);
void draw_framed_text(s32 x, s32 y, s32 color, s32 text);

/* Draws a line of large text with its middle at x, with a shadow, on a bar that fits it. The bar fades with the
   text but never gets more than an alpha of 80.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/textbin/ui/frames/draw_framed_text.c, draw_framed_text. */
void draw_framed_text(s32 x, s32 y, s32 color, s32 text) {
    s32 alpha = (s32)color >> 24;
    s32 text_left;
    s32 left;

    if (alpha > 80) {
        alpha = 80;
    }
    text_left = FontPrintCenterLarge_r(x + 1, y + 1, (s64)color & (s64)(s32)0xFF000000, text, -1);
    left = text_left - 32;
    draw_stretchable_ui_frame(left, y - 8, (x - left) * 2, 32, alpha);
    FontPrintCenterLarge_r(x, y, color, text, -1);
}

LINKER_REMNANT("asm/remnants/text", func_00201AE0);

extern union PacketCursor g_render_packet_cursor_r __asm__("D_00161000") MACRO_ADDR;
extern s32 pal_mode MACRO_ADDR;
extern s32 draw_buffer_address MACRO_ADDR;
void draw_boot_image(u32 image_address);

#define FRAME_ROWS_50HZ 448
#define FRAME_ROWS_60HZ 416
#define UPLOAD_ROWS 128 /* at a time */

/* Copies a picture of 512 pixels a row and 32 bits a pixel over the whole draw buffer, UPLOAD_ROWS at a time.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/textbin/draw_boot_image.c,
   draw_boot_image. */
void draw_boot_image(u32 image_address) {
    struct DmaTag *tag;
    struct DmaTag *next;
    u64 *register_words;
    s32 remaining_rows;
    s32 destination_block;
    s64 upload_rows;
    s32 rows_after_upload;
    s64 image_quadword_count;

    remaining_rows = pal_mode ? FRAME_ROWS_50HZ : FRAME_ROWS_60HZ;
    destination_block = draw_buffer_address >> 8;
    do {
        rows_after_upload = remaining_rows - UPLOAD_ROWS;
        upload_rows = UPLOAD_ROWS;
        if (rows_after_upload < 0) {
            upload_rows = remaining_rows;
        }
        g_render_packet_cursor_r.tag->tag = DMA_CNT(6);
        g_render_packet_cursor_r.tag->addr = 0;
        g_render_packet_cursor_r.tag->vif0 = 0;
        g_render_packet_cursor_r.tag->vif1 = VIF_DIRECT(6);
        tag = g_render_packet_cursor_r.tag;
        next = tag + 7;
        g_render_packet_cursor_r.tag = tag + 1;
        register_words = (u64 *)(tag + 1);
        register_words[0] = GIF_AD_FOUR;
        register_words[1] = GIF_REGS_AD_ALL;
        register_words[2] = GS_COPY_TO(destination_block, 512 / 64);
        register_words[3] = GS_REG_BITBLTBUF;
        register_words[4] = 0;
        register_words[5] = GS_REG_TRXPOS;
        register_words[6] = GS_COPY_SIZE(512, upload_rows);
        register_words[7] = GS_REG_TRXREG;
        register_words[8] = 0;
        register_words[9] = GS_REG_TRXDIR;
        image_quadword_count = upload_rows << 7;
        register_words[10] = ((u64)image_quadword_count) | (GIF_IMAGE | GIF_LAST);
        register_words[11] = 0;
        g_render_packet_cursor_r.tag = next;
        g_render_packet_cursor_r.tag->tag = DMA_REF(image_quadword_count);
        g_render_packet_cursor_r.tag->addr = image_address;
        {
            s64 upload_bytes = upload_rows << 11;
            image_address += upload_bytes;
        }
        g_render_packet_cursor_r.tag->vif0 = 0;
        g_render_packet_cursor_r.tag->vif1 = VIF_DIRECT((s32)image_quadword_count);
        g_render_packet_cursor_r.tag++;
        {
            s64 uploaded_blocks = upload_rows << 3;
            destination_block += uploaded_blocks;
        }
        remaining_rows = rows_after_upload;
    } while (remaining_rows > 0);
    /* Finish the upload chain with a TEXFLUSH register write. */
    {
        struct DmaTag *final_tag;
        struct DmaTag *final_next;
        u64 *final_words;
        g_render_packet_cursor_r.tag->tag = DMA_CNT(2);
        g_render_packet_cursor_r.tag->addr = 0;
        g_render_packet_cursor_r.tag->vif0 = 0;
        g_render_packet_cursor_r.tag->vif1 = VIF_DIRECT(2);
        final_tag = g_render_packet_cursor_r.tag;
        final_next = final_tag + 3;
        final_words = (u64 *)(final_tag + 1);
        g_render_packet_cursor_r.tag = final_tag + 1;
        final_words[0] = GIF_AD(1) | GIF_LAST;
        final_words[1] = GIF_REGS_AD;
        final_words[2] = 0;
        final_words[3] = GS_REG_TEXFLUSH;
        g_render_packet_cursor_r.tag = final_next;
    }
}
