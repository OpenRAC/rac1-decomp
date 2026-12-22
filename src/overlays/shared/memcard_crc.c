/* A copy of memcard_Checksum (src/game/system/memcard.c) in the level programs; their copies of
   memcard_TestChecksum and memcard_PrepData call it. Starts at 0x0024DFB0 (was memcard_0024DFB0.c). */
#include "common.h"
#include "include_asm.h"

#define GAME_DATA_MAX 0x1800

/* A CRC of 16 bits with the polynomial 0x1F45, or 0 for more than GAME_DATA_MAX bytes. It starts from the polynomial of
   CRC-32, of which only the low half counts. */
unsigned int MemCard_Crc16(unsigned char *data, int size) {
    unsigned char *end;
    unsigned int crc;
    if (size > GAME_DATA_MAX)
        return 0;
    end = data + size;
    crc = 0xEDB88320;
    while (data < end) {
        int bit = 7;
        crc ^= (unsigned int)*data++ << 8;
        do {
            if (crc & 0x8000)
                crc = (crc << 1) ^ 0x1F45;
            else
                crc <<= 1;
        } while (--bit >= 0);
    }
    return crc & 0xFFFF;
}

/* The rest of that function, from the test of the size on. */
INCLUDE_ASM("asm/overlays", func_L00_0024DFC4);
