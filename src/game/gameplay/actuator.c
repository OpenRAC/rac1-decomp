/*
 * Vibration of the controller: eight waves (ActuatorWave) that are mixed to a strength for each of the two motors.
 * Nothing in the C calls the mixer, and system/pad.c never sends a strength to the pad, so this game does not vibrate
 * (assumed: nothing in assembly does it either).
 *
 * The second function has nothing to do with it: it gives all texture memory of the GS back.
 *
 * actuator.cpp in the original source; text 0x1E9080-0x1E94E8. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/data/game_gameplay_actuator.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"

LINKER_REMNANT("asm/remnants/text", func_001E9080);

extern ActuatorWave actuator_wave[8];

extern s32 truncate_float_to_s32(f32);

#define ACTUATOR_WAVES 8
#define ACTUATOR_MOTORS 2
#define ACTUATOR_MAX 255

/* Mixes the active waves into out[0] and out[1], a strength from 0 to 255 for each motor: the average of the waves
   that add, times the average of those that multiply / 255. Counts the waves on by one frame. Returns how many are
   active. The names of the locals are those of the same function in Going Commando, LevelActuatorCalcPower.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/start_001eaa08.c, FUN_L00_001eaa08. */
s32 actuator_CalcPower(s32 *out) {
    s32 counts[3][4]; /* [0] the sums of the waves that multiply, [1] how many they are, [2] how many add */
    s32 *output_count;
    s32 *multiply_count;
    s32 i;
    s32 active;

    active = 0;
    multiply_count = counts[1];
    output_count = counts[2];
    for (i = 0; i < ACTUATOR_MOTORS; i++) {
        out[i] = 0;
        counts[0][i] = 0;
        counts[1][i] = 0;
        counts[2][i] = 0;
    }
    for (i = 0; i < ACTUATOR_WAVES; i++) {
        ActuatorWave *channel;
        s32 phase;
        s32 value;
        u16 duration;

        if (actuator_wave[i].kind == ACTUATOR_WAVE_INACTIVE) {
            continue;
        }
        channel = &actuator_wave[i];
        active++;
        /* Going Commando skips this countdown for a permanent channel. */
        duration = actuator_wave[i].duration;
        actuator_wave[i].duration = duration - 1;
        if ((s16)duration <= 0) {
            channel->kind = ACTUATOR_WAVE_INACTIVE;
        }
        if (actuator_wave[i].delay != 0) {
            actuator_wave[i].delay = actuator_wave[i].delay - 1;
            continue;
        }
        value = 0;
        actuator_wave[i].frame++;
        phase = channel->frame % (channel->rise + channel->fall);
        switch (channel->kind) {
            case ACTUATOR_WAVE_INACTIVE:
                break;
            case ACTUATOR_WAVE_RECTANGULAR:
                if (phase < channel->rise) {
                    value = channel->amplitude + channel->bias;
                } else {
                    value = channel->bias;
                }
                break;
            case ACTUATOR_WAVE_TRIANGULAR:
                if (phase < channel->rise) {
                    value = (channel->amplitude * phase) / channel->rise;
                } else {
                    value = (channel->amplitude * (channel->fall + channel->rise - phase)) / channel->fall;
                }
                value = value + channel->bias;
                break;
            case ACTUATOR_WAVE_RISING_RAMP:
                if (phase < channel->rise) {
                    value = (channel->amplitude * phase) / channel->rise + channel->bias;
                }
                break;
            case ACTUATOR_WAVE_FALLING_RAMP:
                if (phase >= channel->rise) {
                    value =
                        (channel->amplitude * (channel->fall + channel->rise - phase)) / channel->fall + channel->bias;
                }
                break;
            case ACTUATOR_WAVE_COSINE: {
                f32 angle;
                f32 amplitude;
                if (phase < channel->fall) {
                    angle = IntToFloat(phase) * DEG(180) / IntToFloat(channel->fall);
                } else {
                    angle = DEG(180) - IntToFloat(phase - channel->fall) * DEG(180) / IntToFloat(channel->rise);
                }
                angle = FastCos(angle);
                amplitude = IntToFloat(channel->amplitude);
                value = truncate_float_to_s32((angle * amplitude + amplitude) * 0.5f) + channel->bias;
                if (value >= ACTUATOR_MAX + 1) {
                    value = ACTUATOR_MAX;
                }
                break;
            }
        }
        if (channel->multiply != 0) {
            counts[0][channel->output] = counts[0][channel->output] + value;
            {
                s32 *t = multiply_count + channel->output;
                *t = *t + 1;
            }
        } else {
            out[channel->output] = out[channel->output] + value;
            {
                s32 *t = output_count + channel->output;
                *t = *t + 1;
            }
        }
    }
    for (i = 0; i < ACTUATOR_MOTORS; i++) {
        if (output_count[i] != 0) {
            out[i] = out[i] / output_count[i];
        }
        if (multiply_count[i] != 0) {
            counts[0][i] = counts[0][i] / multiply_count[i];
            out[i] = (out[i] * counts[0][i]) / ACTUATOR_MAX;
        }
    }
    return active;
}

LINKER_REMNANT("asm/remnants/text", func_001E94A0);

extern int g_gs_texture_allocation_base MACRO_ADDR;
extern int texture_alloc_counter MACRO_ADDR;
extern int g_gs_texture_allocation_cursor SDATA(g_gs_texture_allocation_cursor);

/* Gives the memory of the GS for textures back: the next texture goes to the start of it again. */
void reset_gs_texture_allocation(void) {
    texture_alloc_counter = 0;
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_base;
}
__asm__(".section .text\n"
        "\tnop\n"
        "\tnop\n"
        "");

LINKER_REMNANT("asm/remnants/text", func_001E94C8);
