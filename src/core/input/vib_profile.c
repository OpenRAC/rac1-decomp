#include "common.h"
#include "callees.h"
#include "structs/misc.h"

/*
 * core_text object 0x125218-0x1252A0. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's libvib, libvib.o (sceVibGetProfile; sceVibSetActParam was
 * dead-stripped). Built with Sony's 2.9-ee (Makefile.sn, EE29_CORE),
 * like the prebuilt libvib.a.
 *
 * Used by system/pad.c, to ask which vibration motors a controller has.
 */

typedef struct {
    unsigned long a : 14;
    unsigned long b : 2;
    unsigned long c : 8;
    unsigned long d : 8;
} Mode125218;

/* KEPT: other argument types. */
extern int sceDbcReceiveData_v(int, Mode125218, int *, int) __asm__("func_00124A70");

/* sceVibGetProfile: which vibration motors the controller of SOCKET has; PROFILE gets the answer from libdbc. The
   fields of the mode word are 64-bit and the struct is passed by value. */
int sce_vib_get_profile(int socket, int profile) {
    Mode125218 m;
    int out;
    int r;

    m.a = 2;
    m.b = 2;
    m.c = 3;
    m.d = 1;
    r = sceDbcReceiveData_v(socket, m, &out, profile);
    if (r >= 0) {
        return out;
    }
    return r;
}

LINKER_REMNANT("asm/remnants/core_text", func_00125298);
