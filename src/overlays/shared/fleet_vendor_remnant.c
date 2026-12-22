/* Not a function: 12 bytes that the linker left when it took an unused function out (level 17, behind the code of the
   vendor). Only the end of that function is there, which gives its stack back. See docs/build/overlays.md. */
#include "common.h"
#include "include_asm.h"

LINKER_REMNANT("asm/overlays", func_L17_002E4BA0);
