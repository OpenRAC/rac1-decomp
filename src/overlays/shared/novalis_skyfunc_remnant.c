/* One instruction of Novalis (level 1), a store of 8 bytes, that the linker of the game left behind when it took the
   rest of a function away. It follows the copy of src/game/render/skyfunc.c.
   Starts at 0x002A0D78 (was skyfunc_002A0D78.c). */
#include "common.h"
#include "include_asm.h"

LINKER_REMNANT("asm/overlays", func_L01_002A0D78);
