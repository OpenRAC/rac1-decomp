/* Not a function: 20 bytes that the linker left when it took an unused function out (level 02, between two files of the
   HUD). Only the end of that function is there, which gives its stack back. See docs/build/overlays.md. */
#include "common.h"
#include "include_asm.h"

LINKER_REMNANT("asm/overlays", func_L02_0023A0E8);
