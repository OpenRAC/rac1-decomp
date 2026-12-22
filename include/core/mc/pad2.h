#ifndef CORE_MC_PAD2_H
#define CORE_MC_PAD2_H

/* The records of Sony's libpad2, the library of the controllers. */

/* One copy of a controller's data, as the IOP writes it */
typedef struct Pad2Data {
    unsigned char state; /* 0x00 what scePad2GetState returns */
    char unk_01; /* 0x01 only set to 0 here; the IOP writes it too */
    unsigned char length; /* 0x02 of the buttons */
    char unk_03; /* 0x03 the same */
    int is_linked; /* 0x04 0: not linked: scePad2Read then returns -1 */
    char pad_08[20];
    unsigned char buttons[32]; /* 0x1C, and behind the last one the mask of those that it has */
    char pad_3C[64];
    int count; /* 0x7C goes up with each copy that the IOP writes */
} Pad2Data;

#define PAD2_SOCKETS 16
#define PAD2_BUTTONS 40

/* Where a button is in the data of a controller */
typedef struct Pad2Button {
    int is_there; /* 0x00 */
    int bits; /* 0x04 1, or 8 for how hard it is pressed */
    int byte; /* 0x08 */
    int bit; /* 0x0C */
} Pad2Button;

/* The link to one controller */
typedef struct Pad2Socket {
    int is_used; /* 0x00 */
    int is_linked; /* 0x04 */
    int device; /* 0x08 its number from sceDbcGetDepNumber */
    Pad2Data *data; /* 0x0C two copies, written in turn */
    Pad2Button buttons[PAD2_BUTTONS]; /* 0x10 */
    char pad_290[160];
} Pad2Socket;

#endif /* CORE_MC_PAD2_H */
