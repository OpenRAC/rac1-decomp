/* Data owned by src/game/system/update.c. Its values come from your own baserom (tools/data_in_c.py). */
#include "common.h"
#include "structs/manipulator.h"

short shopkeeper_greets_voice_frames[] DATA_SECTION(D_00161130) = {
#include "data_inc/D_00161130.inc"
};

short shopkeeper_bored_voice_frames[] DATA_SECTION(D_00161138) = {
#include "data_inc/D_00161138.inc"
};

short shopkeeper_reacts_voice_frames[] DATA_SECTION(D_00161140) = {
#include "data_inc/D_00161140.inc"
};

s32 resident_dialogue_started[4] DATA_SECTION(D_001611B0) = {0};

s32 vendor_state_dialogue_pick DATA_SECTION(D_001E66FC) = {0};

Manip resident_cheat_scale_manip DATA_SECTION(D_001E68E0) = {0};

u32 scrolling_status_message_format[] DATA_SECTION(D_001E8DA0) = {
#include "data_inc/D_001E8DA0.inc"
};
