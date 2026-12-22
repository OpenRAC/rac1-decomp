/* Drawing in the level code: a quad that stands in the world, a strip of triangles, and the spheres with a texture. And
   the glints, small lights that turn on something for a moment, as on the bolts that lie on the ground.
   Starts at 0x001FD1D8 (was drawquad_001FD1D8.c). */
#include "common.h"
#include "include_asm.h"
#include "asm_functions/executable.h"

/* draw_world_quad(quad, matrix, mode): draws a WorldQuad (structs/world_quad.h), cut at the edges of the picture. Its
   corners are places in the level, or, with a matrix, places in that. The third argument is never read: 0 and 1 do the
   same. */
ASM_FUNC("asm/overlays", func_L00_001FD1D8);
/* These two are not functions: they are parts of the code above. */
INCLUDE_ASM("asm/overlays", func_L00_001FD428);
INCLUDE_ASM("asm/overlays", func_L00_001FD6A8);

/* draw_env_overlay_mesh(count, points, colours, uvs, clip): draws a strip of triangles with a texture. For each point
   there are three floats for the place, a colour, and two floats for the place on the texture. The caller sets the
   texture and how it blends. */
ASM_FUNC("asm/overlays", func_L00_001FDE48);

/* prepare_textured_sphere_draws(): for each of level_textured_spheres: writes to its alpha how strong it is, 0 to 255:
   it fades out over 16 units beyond its range, and 0 means that the camera does not see it. Bit 31 is set when it may
   need to be cut. For those that are seen it queues the upload of the texture (64 at most) and writes tex0. */
ASM_FUNC("asm/overlays", func_L00_001FE688);

#define GLINTS 16
#define GLINT_FRAMES 24 /* it grows in the first half of them */

/* A glint. draw_glow_billboards in src/game/render/drawquad.c draws them; it calls this a BillboardRecord. */
typedef struct Glint {
    float pos[4]; /* 0x00 */
    short life; /* 0x10 frames left, 0: free */
    unsigned short alpha; /* 0x12 goes up to 60 and down again */
    short moby_index; /* 0x14 the moby that it is on */
    char pad16[2];
    float spin; /* 0x18 radians */
    float size; /* 0x1C 1 is 26 pixels from the middle to a corner at most, near the camera */
} Glint;

typedef unsigned int u128_pt __attribute__((mode(TI)));
/* KEPT: a second name, or update_glints reads the table in another way. */
extern char glints_r[] __asm__("D_L00_0016EB40");
float random_angle_radians_r() __asm__("func_00214158");

/* Starts a glint at a place, for the moby with a number. Returns its slot, or -1 when all are used.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/unclassified_001fd108.c, FUN_L00_001fe990. */
int allocate_glint_slot(u128_pt *pos, int moby_index, float size) {
    u128_pt place;
    u128_pt *place_ptr = &place;
    Glint *glint;
    int i;
    *place_ptr = *pos;
    glint = (Glint *)glints_r;
    for (i = 0; i < GLINTS; i++, glint++) {
        if (glint->life <= 0) {
            qcopy(glint, place_ptr);
            glint->size = size;
            glint->life = GLINT_FRAMES;
            glint->moby_index = moby_index;
            glint->spin = random_angle_radians_r();
            return i;
        }
    }
    return -1;
}

extern Glint glints[GLINTS];
extern float g_frame_time MACRO_ADDR;

/* One frame of the glints: they turn by 300 degrees in a second. */
void update_glints(void) {
    int i;
    Glint *glint = glints;
    for (i = GLINTS - 1; i >= 0; i--, glint++) {
        if (glint->life > 0) {
            glint->spin = FastSubRots(glint->spin, g_frame_time * DEG(300));
            if (glint->life > GLINT_FRAMES / 2) {
                glint->alpha = glint->alpha + 5;
            } else {
                glint->alpha = glint->alpha - 5;
            }
            glint->life = glint->life - 1;
            if (glint->life <= 0) {
                FastMemSet(glint, 0, 32);
            }
        }
    }
}

LINKER_REMNANT("asm/overlays", func_L00_001FEE20);
