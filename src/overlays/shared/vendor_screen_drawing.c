/* The drawing of the vendor while its menu is open: draw_vendor_screen is one frame of it. Before that come its
   parts: the panel that asks if the player wants to buy, the glass over the screens, and the cone of light under the
   hologram. What is on the six screens themselves is in src/game/ui/vendor.c. */
#include "common.h"
#include "enums/text_id.h"
#include "structs/records.h"
#include "include_asm.h"
#include "game/render/framebuf.h"
#include "game/system/update.h"
#include "structs/level_records.h"
#include "asm_functions/executable.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyfunc.h"
#include "game/render/draw.h"
#include "game/render/vuchain.h"
#include "game/ui/hud.h"
#include "game/ui/help.h"
#include "core/libc/sprintf.h"
#include "core/gs/put_draw_env.h"
#include "overlays/shared/draw_buffers_and_walker_gait.h"
#include "overlays/shared/debug_menu_and_text.h"
#include "game/ui/vendor.h"
#include "overlays/shared/vendor_menu.h"
#include "callees.h"
#include "structs/gs_packet.h"
#include "structs/vendor.h"
#include "structs/font_window.h"
#include "structs/camera.h"
#include "structs/disc.h"
#include "structs/moby.h"
#include "structs/world_quad.h"
#include "structs/draw.h"

extern void *libc_memset(void *, int, int);

extern VendorState vendor_menu;
extern VendorItemPrice item_price_table[] NOT_SDA;
extern int weapon_ammo_counts[] NOT_SDA;
extern unsigned char gHavePersuader NOT_SDA;
extern int gBolts MACRO_ADDR;
extern char vendor_purchase_decimal_format[];
extern int vendor_buy_quantity MACRO_ADDR;
extern char vendor_quantity_left_label[];
extern char vendor_quantity_right_label[];

#define SELECTED vendor_menu.rows[vendor_menu.selected] /* the row that the player chose */

#define TEXT_COLOUR 0x80F0F0F0L /* white */

/* Where the text of the panel is, in points from its corner. The number of rounds starts more to the left when it has
   more digits. */
#define HOW_MANY_Y 6
#define COUNT_Y 50
#define COUNT_X_1_DIGIT 37
#define COUNT_X_2_DIGITS 30
#define COUNT_X_3_DIGITS 23
#define LEFT_ARROW_X 12
#define RIGHT_ARROW_X 64
#define TOTAL_Y 76

/* The answer that buys. The US and PAL v1.00 name the button in the text itself. */
#if defined(VERSION_US) || defined(VERSION_PAL_V1)
#define TEXT_ANSWER_BUY TEXT_YES_CROSS
#else
#define TEXT_ANSWER_BUY TEXT_BUY
#endif

/* Draws the text of the purchase panel: how many of the ammo and for how much, or the question to buy the item, or why
   the player cannot buy it. */
void draw_vendor_purchase_text(void *panel, int width, int height) {
    FontWindow window;
    char text[256];
    int cost;
    int message_id;
    int text_x;
    unsigned short ammo_cost;
    char *fmt;
    int total;

    draw_framebuffer_rect(0, 0, 512, 128, 512, 128, 0);
    {
        int size = sizeof(window);
        libc_memset(&window, 0, size);
    }
    window.x = width / 2;
    window.y = height / 2;
    window.text_width = width - 8;
    window.text_height = height - 8;
    window.line_height = 16;
    window.flags = FONT_WINDOW_CENTER_X | FONT_WINDOW_CENTER_Y;
    window.bottom = (short)height;
    window.right = (short)width;

    if (SELECTED.is_ammo == 1 && weapon_ammo_counts[SELECTED.item] >= item_price_table[SELECTED.item].max_ammo) {
        message_id = TEXT_MAXED_OUT;
        goto message;
    }
    if (SELECTED.is_ammo != 1)
        goto purchase;
    if (vendor_menu.is_portable)
        ammo_cost = item_price_table[SELECTED.item].ammo_price_alt;
    else
        ammo_cost = item_price_table[SELECTED.item].ammo_price;
    if (gBolts < ammo_cost)
        goto no_money;
    DrawMobyList(&vendor_menu.models[VENDOR_MODEL_BUY_BOLT], 1);
    window.y = HOW_MANY_Y;
    window.flags = FONT_WINDOW_CENTER_X;
    font_print_window_small(&window, TEXT_COLOUR, msg_string(TEXT_HOW_MANY), -1);
    sprintf(text, vendor_purchase_decimal_format, vendor_buy_quantity);
    if (vendor_buy_quantity >= 100)
        text_x = COUNT_X_3_DIGITS;
    else {
        if (vendor_buy_quantity < 10)
            goto quantity_small;
        text_x = COUNT_X_2_DIGITS;
    }
    FontPrintSmall(text_x, COUNT_Y, TEXT_COLOUR, text, -1);
    goto quantity_done;
quantity_small:
    FontPrintSmall(COUNT_X_1_DIGIT, COUNT_Y, TEXT_COLOUR, text, -1);
quantity_done:
    FontPrintSmall(LEFT_ARROW_X, COUNT_Y, TEXT_COLOUR, vendor_quantity_left_label, -1);
    FontPrintSmall(RIGHT_ARROW_X, COUNT_Y, TEXT_COLOUR, vendor_quantity_right_label, -1);
    fmt = vendor_purchase_decimal_format;
    if (vendor_menu.is_portable)
        total = vendor_buy_quantity * item_price_table[SELECTED.item].ammo_price_alt;
    else
        total = vendor_buy_quantity * item_price_table[SELECTED.item].ammo_price;
    sprintf(text, fmt, total);
    font_print_right_small(RIGHT_ARROW_X, TOTAL_Y, TEXT_COLOUR, text, -1);
    return;
no_money:
    message_id = TEXT_CANT_AFFORD_IT;
message:
    font_print_window_small(&window, TEXT_COLOUR, msg_string(message_id), -1);
    return;
purchase:
    cost = gHavePersuader ? item_price_table[SELECTED.item].discount_price : item_price_table[SELECTED.item].price;
    if (gBolts >= cost) {
        FontPrintSmall(6, 6, TEXT_COLOUR, msg_string(TEXT_PURCHASE), -1);
        FontPrintSmall(2, 32, TEXT_COLOUR, msg_string(TEXT_ANSWER_BUY), -1);
        FontPrintSmall(2, 62, TEXT_COLOUR, msg_string(TEXT_NO_TRIANGLE), -1);
    } else {
        font_print_window_small(&window, TEXT_COLOUR, msg_string(TEXT_CANT_AFFORD_IT), -1);
    }
}

#define VENDOR_GLASS_TEXTURE 25 /* GetEffectTex */
#define VENDOR_CONE_TEXTURE 24
#define TEX1_NOT_SMOOTH 1 /* GS_REG_TEX1: the nearest point of the texture, also when it is drawn bigger */

/* For each screen how much smaller its glass is. 0 and 1: how far its first corner is moved in, to the right and
   down; 2 and 3: half of how much narrower and lower it is. */
extern float vendor_glass_insets[][4];

/* Draws a sheet of glass over each of the screens of the vendor but the first. Each screen has four joints of its own;
   three of them are its corners. */
void draw_vendor_inset_quads(char *vendor) {
    float side[4];
    float down[4];
    float corner[4];
    float joint_pos[3][4];
    int joints[3];
    float opposite[4]; /* and the way from the edge of the screen to the glass */
    WorldQuad quad;
    float bounds[4]; /* worked out, but not used */
    float length;
    int i;
    float one = 1.0f;
    float texture_end = 63.0f / 64.0f;
    for (i = 1; i < VENDOR_SCREENS; i++) {
        joints[0] = i * 4;
        joints[1] = i * 4 + 1;
        joints[2] = i * 4 + 2;
        get_moby_joint_places(vendor, 3, joints, (char *)joint_pos);
        qcopy(corner, joint_pos[0]);
        FastVecSub(side, joint_pos[1], joint_pos[0]);
        FastVecSub(down, joint_pos[2], joint_pos[0]);
        length = FastVecLength(side);
        vec_scale_to_length(opposite, side, vendor_glass_insets[i][0]);
        FastVecAdd(corner, corner, opposite);
        vec_scale_to_length(side, side, length - vendor_glass_insets[i][2] * 2.0f);
        length = FastVecLength(down);
        vec_scale_to_length(opposite, down, vendor_glass_insets[i][1]);
        FastVecAdd(corner, corner, opposite);
        vec_scale_to_length(down, down, length - vendor_glass_insets[i][3] * 2.0f);
        FastVecAdd(opposite, corner, side);
        FastVecAdd(opposite, opposite, down);
        project_graphics_bounds_float(*(Vec4 *)corner, *(Vec4 *)opposite, &bounds[0], &bounds[1], &bounds[2],
                                      &bounds[3]);
        qcopy(quad.corner[0], corner);
        FastVecAdd(quad.corner[1], corner, side);
        FastVecAdd(quad.corner[2], corner, down);
        FastVecAdd(quad.corner[3], quad.corner[2], side);
        quad.clamp = GS_CLAMP_EDGE;
        quad.tex1 = TEX1_NOT_SMOOTH;
        quad.alpha = GS_BLEND_MIX | GS_BLEND_FIXED(128);
        quad.color[0] = 0x80808080;
        quad.color[1] = 0x80808080;
        quad.color[2] = 0x80808080;
        quad.color[3] = 0x80808080;
        quad.tex0 = GetEffectTex(VENDOR_GLASS_TEXTURE);
        quad.corner[0][3] = one;
        quad.corner[1][3] = one;
        quad.corner[2][3] = one;
        quad.corner[3][3] = one;
        quad.uv[0][0] = 0;
        quad.uv[0][1] = 0;
        quad.uv[1][0] = texture_end;
        quad.uv[1][1] = 0;
        quad.uv[2][0] = 0;
        quad.uv[2][1] = texture_end;
        quad.uv[3][0] = texture_end;
        quad.uv[3][1] = texture_end;
        VU1_addGSregister(GS_REG_TEST, 0x32003); /* always drawn, whatever is in front of it */
        draw_world_quad(&quad, 0, 1);
    }
}

/* Three joints: a corner of the panel, the one beside it and the one below it. */
typedef struct {
    int corner, side, down;
} PanelJoints;
extern PanelJoints vendor_purchase_panel_joint_ids __attribute__((section(".data")));

extern void draw_vendor_purchase_text(void *, int, int);

/* The edges of the panel, in its own size: the text stays inside them. */
#define PANEL_EDGE_X 0.03f
#define PANEL_EDGE_Y 0.04f

extern long capture_texture_tex0 MACRO_ADDR;

/* Draws the panel that folds out when the player buys something. The text goes to a buffer first, and from there onto
   the panel, which three of its joints place.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_0029f990.c, FUN_L00_0029fcd0. */
void draw_vendor_purchase_panel(void *panel) {
    VecQuad side[1];
    VecQuad down[1];
    VecQuad corner[1];
    VecQuad joint_pos[3];
    PanelJoints joints;
    VecQuad edge[1];
    WorldQuad quad; /* only the corners are used */
    Vec4 first, last;
    int width, height, x, y;
    float length;
    joints = vendor_purchase_panel_joint_ids;
    get_moby_joint_places(panel, 3, &joints, joint_pos);
    qcopy(corner, joint_pos);
    FastVecSub(side, &joint_pos[1], joint_pos);
    FastVecSub(down, &joint_pos[2], joint_pos);
    length = FastVecLength(side);
    vec_scale_to_length(edge, side, PANEL_EDGE_X);
    FastVecAdd(corner, corner, edge);
    vec_scale_to_length(side, side, length - 2 * PANEL_EDGE_X);
    length = FastVecLength(down);
    vec_scale_to_length(edge, down, PANEL_EDGE_Y);
    FastVecAdd(corner, corner, edge);
    vec_scale_to_length(down, down, length - PANEL_EDGE_Y);
    qcopy(quad.corner[0], corner);
    FastVecAdd(quad.corner[1], corner, side);
    FastVecAdd(quad.corner[2], corner, down);
    FastVecAdd(quad.corner[3], quad.corner[2], side);
    first = *(Vec4 *)quad.corner[0];
    last = *(Vec4 *)quad.corner[3];
    project_graphics_bounds(first, last, &width, &height, &x, &y);
    configure_capture_target(9, 7, 1.0f);
    draw_centered_capture_background(512, 512);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED | GS_BLEND_FIXED(128));
    draw_vendor_purchase_text(panel, width, height);
    render_vendor_capture_texture_overlays_pass(VENDOR_SCREEN_PANEL, (float)width, (float)height);
    begin_draw_frame();
    draw_centered_capture_background(512, 512);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX_FIXED | GS_BLEND_FIXED(128));
    DrawMobyList((int)panel, 1);
    DrawTexturedQuad(x, y, width, height, 0, 0, width, height, 0x80808080L, capture_texture_tex0);
}

extern int vendor_hologram_cone_quads[][4]; /* the four corners of each side */
extern float vendor_hologram_vertex_offsets[][4];
extern float vendor_hologram_vertex_uvs[][2];
extern int vendor_hologram_cone_colors[];
extern float vendor_hologram_cone_uv_scroll SDATA(vendor_hologram_cone_uv_scroll);

/* Draws the four sides of the cone of light under the hologram. Its pattern moves along it all the time. */
void draw_vendor_hologram_cone(void) {
    WorldQuad quad;
    float offset[4][4];
    int i;
    vendor_hologram_cone_uv_scroll = vendor_hologram_cone_uv_scroll + 0.01f;
    if (vendor_hologram_cone_uv_scroll > 1.0f)
        vendor_hologram_cone_uv_scroll = vendor_hologram_cone_uv_scroll - 1.0f;
    quad.tex1 = TEX1_NOT_SMOOTH;
    quad.alpha = GS_BLEND_MIX | GS_BLEND_FIXED(64);
    quad.clamp = GS_CLAMP_REPEAT;
    quad.tex0 = GetEffectTex(VENDOR_CONE_TEXTURE);
    for (i = 0; i < 4; i++) {
        transform_vector_by_basis(offset[0], vendor_hologram_vertex_offsets[vendor_hologram_cone_quads[i][0]],
                                  &vendor_menu.moby->rot_row0);
        transform_vector_by_basis(offset[1], vendor_hologram_vertex_offsets[vendor_hologram_cone_quads[i][1]],
                                  &vendor_menu.moby->rot_row0);
        transform_vector_by_basis(offset[2], vendor_hologram_vertex_offsets[vendor_hologram_cone_quads[i][2]],
                                  &vendor_menu.moby->rot_row0);
        transform_vector_by_basis(offset[3], vendor_hologram_vertex_offsets[vendor_hologram_cone_quads[i][3]],
                                  &vendor_menu.moby->rot_row0);
        quad.corner[0][0] = vendor_menu.moby->pos.x + offset[0][0];
        quad.corner[0][1] = vendor_menu.moby->pos.y + offset[0][1];
        quad.corner[0][2] = vendor_menu.moby->pos.z + offset[0][2];
        quad.corner[1][0] = vendor_menu.moby->pos.x + offset[1][0];
        quad.corner[1][1] = vendor_menu.moby->pos.y + offset[1][1];
        quad.corner[1][2] = vendor_menu.moby->pos.z + offset[1][2];
        quad.corner[2][0] = vendor_menu.moby->pos.x + offset[2][0];
        quad.corner[2][1] = vendor_menu.moby->pos.y + offset[2][1];
        quad.corner[2][2] = vendor_menu.moby->pos.z + offset[2][2];
        quad.corner[3][0] = vendor_menu.moby->pos.x + offset[3][0];
        quad.corner[3][1] = vendor_menu.moby->pos.y + offset[3][1];
        quad.corner[3][2] = vendor_menu.moby->pos.z + offset[3][2];
        quad.color[0] = vendor_hologram_cone_colors[vendor_hologram_cone_quads[i][0]];
        quad.color[1] = vendor_hologram_cone_colors[vendor_hologram_cone_quads[i][1]];
        quad.color[2] = vendor_hologram_cone_colors[vendor_hologram_cone_quads[i][2]];
        quad.color[3] = vendor_hologram_cone_colors[vendor_hologram_cone_quads[i][3]];
        quad.uv[0][0] = vendor_hologram_vertex_uvs[vendor_hologram_cone_quads[i][0]][0];
        quad.uv[0][1] =
            vendor_hologram_vertex_uvs[vendor_hologram_cone_quads[i][0]][1] + vendor_hologram_cone_uv_scroll;
        quad.uv[1][0] = vendor_hologram_vertex_uvs[vendor_hologram_cone_quads[i][1]][0];
        quad.uv[1][1] =
            vendor_hologram_vertex_uvs[vendor_hologram_cone_quads[i][1]][1] + vendor_hologram_cone_uv_scroll;
        quad.uv[2][0] = vendor_hologram_vertex_uvs[vendor_hologram_cone_quads[i][2]][0];
        quad.uv[2][1] =
            vendor_hologram_vertex_uvs[vendor_hologram_cone_quads[i][2]][1] + vendor_hologram_cone_uv_scroll;
        quad.uv[3][0] = vendor_hologram_vertex_uvs[vendor_hologram_cone_quads[i][3]][0];
        quad.uv[3][1] =
            vendor_hologram_vertex_uvs[vendor_hologram_cone_quads[i][3]][1] + vendor_hologram_cone_uv_scroll;
        draw_world_quad(&quad, 0, 1);
    }
}

extern s32 skip_frame MACRO_ADDR;
extern s32 level_draw_enable_mask MACRO_ADDR;
extern s32 rendered_frame_count MACRO_ADDR;
extern s32 lvl_vu_chain_buffer_size MACRO_ADDR;
extern s32 shopkeeper_load_pending MACRO_ADDR;
extern s32 vendor_selection_changed MACRO_ADDR;
extern s16 cd_read_active[];
extern u32 frame_size[];
extern u32 draw_buffer_address MACRO_ADDR;
extern DiscTable disc_table;
extern VecQuad level_camera_rot[];
extern VecQuad vendor_saved_camera_basis[];
extern VecQuad camera_lateral_axis[];
extern VecQuad player_camera_up_axis[];
extern VecQuad level_camera_matrix[];
extern CameraSystem gCameraLvl;
extern VendorAmmoPlace vendor_ammo_hologram_placement[];

extern s32 start_audio_stream_read(void *, s32, s32);


/* The light of the things that the vendor shows: see vendor_menu.c. */
#define VENDOR_AMBIENT 0x202020
#define VENDOR_LIGHT 14

/* The size of the vendor while the player buys; that of its class is 0.14318, a hundredth more. */
#define VENDOR_SCALE 0.141908f

/* In the memory of the menu: the shopkeeper and the mobys (there is room for 20), then the text that scrolls by, then
   the file of the shopkeeper. */
#define VENDOR_MOBY_ROOM 20
#define VENDOR_STATUS_SIZE 1024

/* level_draw_enable_mask: what draw_whole_frame shows (enum DrawMask), the copy of draw_enable_mask in the level. */
#define SHOW_ALL (DRAW_GAME_SCENE | DRAW_HUD | DRAW_EMPTY_HOOK)
#define SHOW_NO_HUD DRAW_GAME_SCENE

/* Draws the vendor instead of the level. While the vendor opens or closes, and in the scene of a new item, it still
   draws the level (draw_whole_frame). The first time it keeps a copy of the screen, which is the
   background from then on, and sets up the mobys and starts to load the animations of the shopkeeper.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay/entities/0029f990.c, FUN_L00_002a02b0. */
void draw_vendor_screen(void) {
    VendorAmmoPlace *place;

    if (skip_frame != 0) {
        return;
    }
    clear_large_picture();
    switch (vendor_menu.draw_ready) {
        case 0:
            if (vendor_menu.draw_wanted != 0) {
                vendor_menu.moby->flags |= MOBY_HIDDEN;
            }
            level_draw_enable_mask = SHOW_ALL;
            if (vendor_menu.draw_wanted != 0 || vendor_menu.step == VENDOR_GIVES_ITEM) {
                level_draw_enable_mask = SHOW_NO_HUD;
            }
            draw_whole_frame();
            if (vendor_menu.draw_wanted == 0) {
                return;
            }
            vendor_menu.draw_ready = 1;
            vendor_menu.draw_wanted = 0;
            VU1_syncChain(CHAIN_END);
            sce_gs_sync_v(0);
            rendered_frame_count = rendered_frame_count + 1;
            VU1_sendChain();
            VU1_swapChain();
            lvl_vu_chain_buffer_size = VENDOR_DRAW_LIST_SIZE;
            capture_draw_buffer(vendor_menu.screen_copy);
            vendor_menu.moby->flags &= ~MOBY_HIDDEN;
            vendor_menu.moby->scale = VENDOR_SCALE;
            /* The axes of the camera are kept until the vendor closes. The vendor of the PDA stands in front of a
               camera that looks straight ahead. */
            if (vendor_menu.is_portable != 0) {
                qcopy(&vendor_menu.camera_rot, &level_camera_rot[0]);
                {
                    VecQuad *matrix = &level_camera_rot[32]; /* CameraSystem.matrix */
                    vendor_saved_camera_basis[0] = matrix[0];
                    vendor_saved_camera_basis[1] = matrix[1];
                    vendor_saved_camera_basis[2] = matrix[2];
                    qzero(matrix);
                }
                qzero(camera_lateral_axis);
                qzero(player_camera_up_axis);
                gCameraLvl.matrix[0].f[0] = 1.0f;
                gCameraLvl.matrix[1].f[1] = 1.0f;
                gCameraLvl.matrix[2].f[2] = 1.0f;
                gCameraLvl.matrix[2].f[3] = 1.0f;
                update_camera_view_matrices();
            } else {
                vendor_saved_camera_basis[0] = level_camera_matrix[0];
                vendor_saved_camera_basis[1] = level_camera_matrix[1];
                vendor_saved_camera_basis[2] = level_camera_matrix[2];
                FastVecCross(&level_camera_matrix[1], &level_camera_matrix[0], &level_camera_matrix[2]);
            }
            vendor_menu.models = (Moby *)(vendor_menu.memory + sizeof(Moby));
            InitMobyInstance(vendor_menu.models, BOLT_CLASS_ONE);
            vendor_menu.models[VENDOR_MODEL_PRICE_BOLT].draw_dist = 64;
            moby_build_matrix(vendor_menu.models);
            set_moby_light(vendor_menu.models, VENDOR_AMBIENT, VENDOR_LIGHT, VENDOR_LIGHT, 0);
            InitMobyInstance(&vendor_menu.models[VENDOR_MODEL_BUY_BOLT], BOLT_CLASS_ONE);
            vendor_menu.models[VENDOR_MODEL_BUY_BOLT].draw_dist = 64;
            moby_build_matrix(&vendor_menu.models[VENDOR_MODEL_BUY_BOLT]);
            set_moby_light(&vendor_menu.models[VENDOR_MODEL_BUY_BOLT], VENDOR_AMBIENT, VENDOR_LIGHT, VENDOR_LIGHT, 0);
            initialize_vendor_selected_item_mobys();
            vendor_menu.status = vendor_menu.memory + VENDOR_MOBY_ROOM * sizeof(Moby);
            FastMemZero16(vendor_menu.status, VENDOR_STATUS_SIZE);
            vendor_menu.shopkeeper_file = (s32)(vendor_menu.status + VENDOR_STATUS_SIZE);
            if (cd_read_active[0] == 0) {
                if (start_audio_stream_read(vendor_menu.shopkeeper_file + VENDOR_PACKED_OFFSET,
                                            disc_table.shopkeeper.sector, disc_table.shopkeeper.size) != 0) {
                    shopkeeper_load_pending = 1;
                } else {
                    shopkeeper_load_pending = 0;
                }
            } else {
                shopkeeper_load_pending = 0;
            }
            break;
        case 1:
            break;
        default:
            return;
    }
    append_restore_screen_picture(vendor_menu.screen_copy, draw_buffer_address, frame_size[0] << 11);
    SetupGifPaging(0);
    update_camera_view_matrices();
    ResetGsRegisters();
    DrawMobysSetup();
    InitMobyClassDists();
    StashMobyClassDists();
    if (vendor_selection_changed == 0 && vendor_menu.is_portable == 0) {
        if (SELECTED.is_ammo == 1) {
            place = &vendor_ammo_hologram_placement[SELECTED.item];
            if (place->oclass) {
                DrawMobyList(&vendor_menu.models[VENDOR_MODEL_AMMO_HOLOGRAM], 1);
            }
        } else {
            DrawMobyList(&vendor_menu.models[VENDOR_MODEL_ITEM_HOLOGRAM], 1);
        }
    }
    DrawMobyList(vendor_menu.moby, 1);
    if (vendor_menu.is_portable == 0) {
        draw_vendor_hologram_cone();
    }
    draw_vendor_screens(vendor_menu.moby);
    if (vendor_menu.buy_step != VENDOR_BUY_NONE) {
        draw_vendor_purchase_panel(&vendor_menu.models[VENDOR_MODEL_BUY_PANEL]);
    }
    draw_vendor_inset_quads(vendor_menu.moby);
    VU1_addGSregister(GS_REG_ALPHA, GS_BLEND_MIX | GS_BLEND_FIXED(128));
    update_hud();
    DoGifPaging();
    RestoreMobyClassDists();
    DrawMobysCleanUp();
    VU1_syncChain(CHAIN_MOBYS);
    PatchMobyGifs();
}
