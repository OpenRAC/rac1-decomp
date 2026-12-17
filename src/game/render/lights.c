#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "game/render/lights.h"
#include "asm_functions/executable.h"
#include "game/system/stub.h"
#include "structs/level_geometry.h"
#include "structs/point_light.h"

/*
 * lights.cpp in the original source; text 0x202260-0x202AA8.
 * Name and boundary from the NTSC split of this game, mapped to PAL by matching function
 * sizes -- see docs/history/decomp-progress.md. Compiled as C for now.
 */

#define POINT_LIGHTS 8
#define LIGHT_TARGETS 512 /* a light shines on no more than this */

/* Two lights from far away, for the objects of a level. */
typedef struct DirLightPair {
    f32 color1[4]; /* 0x00 */
    f32 direction1[4];
    f32 color2[4]; /* 0x20 */
    f32 direction2[4];
} DirLightPair;

#define DIR_LIGHT_CAMERA 13 /* this one turns with the camera */

/* What a point light shines on: the numbers of the ties, the pieces of the ground and the shrubs. */
typedef struct PointLightTargets {
    s16 first_tie; /* 0x00 in `targets` */
    s16 tie_count;
    s16 first_shrub;
    s16 shrub_count;
    s16 first_tfrag; /* 0x08 */
    s16 tfrag_count;
    s16 *targets; /* 0x0C */
    s32 state; /* 0x10 POINT_LIGHT_... */
    u8 pad14[12];
    Vec4A pos; /* 0x20 where it was when the list was made */
} PointLightTargets;

enum PointLightState { POINT_LIGHT_OFF = 0, POINT_LIGHT_NEW = 1, POINT_LIGHT_ON = 2 };

extern char dir_lights[];
extern float camera_lighting_reference_angle;
extern char point_lights[]; /* PointLight */
extern char point_light_data[]; /* PointLightTargets */

extern void CreatePointLight(int);

/* Turns the light that goes with the camera, and looks again what each point light shines on when it has moved more
   than 8 units. */
void UpdateAllPointLights(void) {
    DirLightPair *lights = (DirLightPair *)dir_lights;
    float angle;
    int i;

    lights[DIR_LIGHT_CAMERA].color1[3] = -0.3f;
    lights[DIR_LIGHT_CAMERA].color1[0] = 0.8f;
    lights[DIR_LIGHT_CAMERA].color1[1] = 0.8f;
    lights[DIR_LIGHT_CAMERA].color1[2] = 0.8f;
    angle = FastAddRots(camera_lighting_reference_angle, -0.8f);
    lights[DIR_LIGHT_CAMERA].direction1[0] = FastCos(angle) * 0.866f;
    lights[DIR_LIGHT_CAMERA].direction1[1] = FastSin(angle) * 0.866f;
    lights[DIR_LIGHT_CAMERA].direction1[2] = -0.5f;
    *(int *)&lights[DIR_LIGHT_CAMERA].direction1[3] = 0;
    for (i = 0; i < POINT_LIGHTS; i++) {
        PointLight *light = (PointLight *)(point_lights + i * sizeof(PointLight));
        PointLightTargets *targets = (PointLightTargets *)(point_light_data + i * sizeof(PointLightTargets));

        if (targets->state != POINT_LIGHT_OFF && fast_vec_dist(&light->pos, &targets->pos) > 8.0f) {
            qcopy(&targets->pos, &light->pos);
            if (targets->state == POINT_LIGHT_NEW) {
                CreatePointLight(i);
                targets->state = POINT_LIGHT_ON;
            } else if (targets->state == POINT_LIGHT_ON) {
                RefreshPointLight(i);
            }
        }
    }
}

extern TieInstance *ties MACRO_ADDR;
extern TieInstance *ties_end MACRO_ADDR;
extern TfragRecord *tfrag_render_records MACRO_ADDR;
extern int tfrag_render_record_count MACRO_ADDR;
extern ShrubInstance *shrubs MACRO_ADDR;
extern ShrubInstance *shrubs_end MACRO_ADDR;

#define NO_POINT_LIGHT 0xF

/* Puts a light in the first free place of an object, or takes the object off the list when all four are taken. */
#define ADD_POINT_LIGHT(object, light, lights, next)              \
    lights = object->point_lights;                                \
    if (lights == NO_POINT_LIGHTS) {                              \
        object->point_lights = light | 0xFFF0;                    \
    } else if ((lights & 0xFFF0) == 0xFFF0) {                     \
        object->point_lights = (lights & 0xFF0F) | (light << 4);  \
    } else if ((lights & 0xFF00) == 0xFF00) {                     \
        object->point_lights = (lights & 0xF0FF) | (light << 8);  \
    } else if ((lights & 0xF000) == 0xF000) {                     \
        object->point_lights = (lights & 0x0FFF) | (light << 12); \
    } else {                                                      \
        next--;                                                   \
    }

/* Looks what a point light shines on: lists the objects that its sphere touches, and gives each of them its number.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/rendering/create_point_light.c, create_point_light. */
void CreatePointLight(int light) {
    PointLightTargets *targets;
    PointLight *row;
    short *next;
    short *end;
    Vec4A sphere;
    TieInstance *tie;
    TfragRecord *tfrag;
    int tie_index;
    int tfrag_index;
    int shrub_index;
    unsigned int lights;

    targets = &((PointLightTargets *)point_light_data)[light];
    next = targets->targets;
    end = next + LIGHT_TARGETS;
    row = &((PointLight *)point_lights)[light];
    qcopy(&sphere, &row->pos);
    sphere.w += 8.0f;
    if (next < end) {
        targets->first_tie = 0;
        tie_index = 0;
        for (tie = ties; tie != ties_end; tie++, tie_index++) {
            if (spheres_intersect(&sphere, tie)) {
                *next++ = tie_index;
                ADD_POINT_LIGHT(tie, light, lights, next)
                if (next >= end) {
                    break;
                }
            }
        }
        targets->tie_count = next - targets->targets;
        if (next < end) {
            targets->first_tfrag = targets->tie_count;
            scale_vector(&sphere, &sphere, 1024.0f); /* the unit of the ground is 1/1024 */
            tfrag = tfrag_render_records;
            for (tfrag_index = 0; tfrag_index < tfrag_render_record_count; tfrag_index++, tfrag++) {
                if (spheres_intersect(&sphere, tfrag)) {
                    *next++ = tfrag_index;
                    ADD_POINT_LIGHT(tfrag, light, lights, next)
                    if (next >= end) {
                        break;
                    }
                }
            }
            targets->tfrag_count = (next - targets->targets) - targets->first_tfrag;
            if (next < end) {
                targets->first_shrub = next - targets->targets;
                shrub_index = 0;
                /* KEPT: the same variable as for the ties. */
                for (tie = (TieInstance *)shrubs; tie != (TieInstance *)shrubs_end; tie++, shrub_index++) {
                    if (spheres_intersect(&sphere, tie)) {
                        *next++ = shrub_index;
                        ADD_POINT_LIGHT(tie, light, lights, next)
                        if (next >= end) {
                            break;
                        }
                    }
                }
                targets->shrub_count = (next - targets->targets) - targets->first_shrub;
            }
        }
    }
}

/* Looks again what a point light shines on. */
void RefreshPointLight(int light) {
    DetachPointLight(light);
    CreatePointLight(light);
}

__asm__(".align 4"); /* the next function starts at a multiple of 16 */

extern u8 tie_point_light_missing_message[];
extern u8 tfrag_point_light_missing_message[];
extern u8 shrub_point_light_missing_message[];

/* Takes a point light off everything that it shines on. The lights behind it in an object move down one place. The
   lists are empty after it. */
void DetachPointLight(s32 light) {
    s16 *tie_at;
    s16 *shrub_at;
    s16 *tfrag_at;
    s32 shrub_end;
    s32 tie_end;
    s32 tfrag_end;
    s32 place2; /* how the light looks in each of the four places */
    s32 place1;
    s32 place3;
    s32 place0;
    s32 tfrag_first;
    s32 shrub_first;
    s32 tie_first;
    u32 shrub_lights;
    u32 tie_lights;
    u32 tfrag_lights;
    ShrubInstance *shrub;
    TfragRecord *tfrag;
    TieInstance *tie;
    PointLightTargets *targets;

    place0 = light & 0xFFFF;
    targets = (PointLightTargets *)((light * sizeof(PointLightTargets)) + point_light_data);
    place1 = (light << 4) & 0xFFFF;
    place2 = (light << 8) & 0xFFFF;
    tie_at = (s16 *)((s32)targets->targets + (targets->first_tie * 2));
    tie_end = (s32)(tie_at + targets->tie_count);
    place3 = (light << 12) & 0xFFFF;
    if (tie_at != (s16 *)tie_end) {
        do {
            tie = (TieInstance *)((u8 *)ties + (*tie_at << 5));
            tie_lights = tie->point_lights;
            tie_first = tie_lights & 0xF;
            if (tie_first == place0) {
                tie_lights = (tie_lights >> 4) | 0xF000;
            } else if ((tie_lights & 0xF0) == place1) {
                tie_lights = tie_first | ((tie_lights >> 4) & 0xFF0) | 0xF000;
            } else if ((tie_lights & 0xF00) == place2) {
                tie_lights = (tie_lights & 0xFF) | ((tie_lights >> 4) & 0xF00) | 0xF000;
            } else if ((tie_lights & 0xF000) == place3) {
                tie_lights |= 0xF000;
            } else {
                STUB_printf(tie_point_light_missing_message);
            }
            tie_at += 1;
            if (tie_lights == NO_POINT_LIGHTS) {
                tie->light_changed = 1;
            }
            tie->point_lights = tie_lights;
        } while (tie_at != (s16 *)tie_end);
    }
    tfrag_at = (s16 *)((s32)targets->targets + (targets->first_tfrag * 2));
    targets->first_tie = 0;
    tfrag_end = (s32)(tfrag_at + targets->tfrag_count);
    targets->tie_count = 0;
    if (tfrag_at != (s16 *)tfrag_end) {
        do {
            tfrag = (TfragRecord *)((u8 *)tfrag_render_records + (*tfrag_at << 6));
            tfrag_lights = tfrag->point_lights;
            tfrag_first = tfrag_lights & 0xF;
            if (tfrag_first == place0) {
                tfrag_lights = (tfrag_lights >> 4) | 0xF000;
            } else if ((tfrag_lights & 0xF0) == place1) {
                tfrag_lights = tfrag_first | ((tfrag_lights >> 4) & 0xFF0) | 0xF000;
            } else if ((tfrag_lights & 0xF00) == place2) {
                tfrag_lights = (tfrag_lights & 0xFF) | ((tfrag_lights >> 4) & 0xF00) | 0xF000;
            } else if ((tfrag_lights & 0xF000) == place3) {
                tfrag_lights |= 0xF000;
            } else {
                STUB_printf(tfrag_point_light_missing_message);
            }
            tfrag_at += 1;
            if (tfrag_lights == NO_POINT_LIGHTS) {
                tfrag->light_changed = 1;
            }
            tfrag->point_lights = tfrag_lights;
        } while (tfrag_at != (s16 *)tfrag_end);
    }
    shrub_at = (s16 *)((s32)targets->targets + (targets->first_shrub * 2));
    targets->first_tfrag = 0;
    shrub_end = (s32)(shrub_at + targets->shrub_count);
    targets->tfrag_count = 0;
    if (shrub_at != (s16 *)shrub_end) {
        do {
            shrub = (ShrubInstance *)((u8 *)shrubs + (*shrub_at << 5));
            shrub_lights = shrub->point_lights;
            shrub_first = shrub_lights & 0xF;
            if (shrub_first == place0) {
                shrub_lights = (shrub_lights >> 4) | 0xF000;
            } else if ((shrub_lights & 0xF0) == place1) {
                shrub_lights = shrub_first | ((shrub_lights >> 4) & 0xFF0) | 0xF000;
            } else if ((shrub_lights & 0xF00) == place2) {
                shrub_lights = (shrub_lights & 0xFF) | ((shrub_lights >> 4) & 0xF00) | 0xF000;
            } else if ((shrub_lights & 0xF000) == place3) {
                shrub_lights |= 0xF000;
            } else {
                STUB_printf(shrub_point_light_missing_message);
            }
            shrub_at += 1;
            if (shrub_lights == NO_POINT_LIGHTS) {
                shrub->light_changed = 1;
            }
            shrub->point_lights = shrub_lights;
        } while (shrub_at != (s16 *)shrub_end);
    }
    targets->first_shrub = 0;
    targets->shrub_count = 0;
}
