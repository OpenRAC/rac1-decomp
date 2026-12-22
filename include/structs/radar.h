#ifndef STRUCTS_RADAR_H
#define STRUCTS_RADAR_H

/* An icon on the radar of a ship: Pokitaru, Gemlik and the fleet. */
typedef struct RadarIconPicture {
    short texture; /* 0x0 counted from RADAR_TEXTURE of the ship */
    short u; /* 0x2 its rectangle in the texture */
    short v;
    short width;
    short height;
    short unk_0A; /* 0xA 0 in all; nothing reads it */
    short x; /* 0xC its middle in the rectangle */
    short y;
} RadarIconPicture;

#endif /* STRUCTS_RADAR_H */
