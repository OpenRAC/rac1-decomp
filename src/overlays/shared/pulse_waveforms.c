/* The level's own copy of the vibration of the controller (src/game/gameplay/actuator.c, docs/game/gameplay.md). Dead:
   nothing calls it, and nothing starts a wave. Starts at 0x001EAD88 (was start_001EAD88.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/data/game_gameplay_actuator.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"

extern ActuatorWave pulse_waveform_slots[8];

extern s32 truncate_float_to_s32(f32);

#define ACTUATOR_WAVES 8
#define ACTUATOR_MOTORS 2
#define ACTUATOR_MAX 255

/* As actuator_CalcPower of the executable: mixes the active waves into out[0] and out[1], a strength from 0 to 255 for
   each motor. Returns how many are active.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/start_001eaa08.c, FUN_L00_001eaa08. */
int level_actuator_calc_power(int *out) {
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

        if (pulse_waveform_slots[i].kind == ACTUATOR_WAVE_INACTIVE) {
            continue;
        }
        channel = &pulse_waveform_slots[i];
        active++;
        duration = pulse_waveform_slots[i].duration;
        pulse_waveform_slots[i].duration = duration - 1;
        if ((s16)duration <= 0) {
            channel->kind = ACTUATOR_WAVE_INACTIVE;
        }
        if (pulse_waveform_slots[i].delay != 0) {
            pulse_waveform_slots[i].delay = pulse_waveform_slots[i].delay - 1;
            continue;
        }
        value = 0;
        pulse_waveform_slots[i].frame++;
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

/* These are not functions: they are parts of the code above. */
INCLUDE_ASM("asm/overlays", func_L00_001EADE8);
INCLUDE_ASM("asm/overlays", func_L00_001EADEC);
INCLUDE_ASM("asm/overlays", func_L00_001EB0A0);
INCLUDE_ASM("asm/overlays", func_L00_001EB0A4);
INCLUDE_ASM("asm/overlays", func_L00_001EB194);
/* 001EB1A4 is alignment after the preceding remnant; the next one starts at 001EB1A8. */
LINKER_REMNANT("asm/overlays", func_L00_001EB1A8);
