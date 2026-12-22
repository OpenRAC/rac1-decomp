/* Random places in a circle. Starts at 0x002785C0 (was mobyutil_002785C0.c). */
#include "common.h"
#include "include_asm.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyutil.h"
#include "core/libc/printf_rand.h"

/* A random part of SCALE: 1 - r * r of it, with r from 0 to 1, so that values near SCALE come most often. */
float scale_by_one_minus_random_squared(float scale) {
    int random = (rand() >> 16) & 0xFFF;
    float t = (float)random;
    t = t * (1.0f / 4096.0f);
    t = t * t;
    t = 1.0f - t;
    return t * scale;
}

extern float scale_by_one_minus_random_squared(float);

/* A random offset with x and y, no longer than RADIUS: more often near the edge than in the middle. */
void generate_random_scaled_vector2(float *out, float radius) {
    float angle = random_angle_radians();
    float distance = scale_by_one_minus_random_squared(radius);
    clear_u64_value(out);
    out[0] = FastCos(angle) * distance;
    out[1] = FastSin(angle) * distance;
}
