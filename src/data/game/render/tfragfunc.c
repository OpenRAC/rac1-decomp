/* Data owned by src/game/render/tfragfunc.c. Its values come from your own baserom (tools/data_in_c.py). */
#include "common.h"
#include "structs/data/game_render_tfragfunc.h"
#include "structs/gs.h"

u32 tfrag_textures_callback_label[] DATA_SECTION(D_00160F70) = {
#include "data_inc/D_00160F70.inc"
};

char tfrag_draw_callback_label[] DATA_SECTION(D_00160F80) =
#include "data_inc/D_00160F80.inc"
    ;

float fog_params[24] DATA_SECTION(D_0018D020) = {0};

u32 tfrag_range_coefficients[] DATA_SECTION(D_001DEB70) = {
#include "data_inc/D_001DEB70.inc"
};

TexturePlace tfrag_gif_texture_remaps[192] DATA_SECTION(D_001E0F00) = {0};

TexChunk tfrag_gif_patch_groups[128] DATA_SECTION(D_001E1200) = {0};

char tfrag_texture_overflow_message[] DATA_SECTION(D_001E8CE0) =
#include "data_inc/D_001E8CE0.inc"
    ;
