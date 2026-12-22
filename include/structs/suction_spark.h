#ifndef STRUCTS_SUCTION_SPARK_H
#define STRUCTS_SUCTION_SPARK_H

struct PartBase;

/* A spark that flies through the beam of the Suck Cannon, or through that of the Snagglebeast. */
typedef struct SuctionSpark {
    short point; /* 0x00 it is between this point of the beam and the one before */
    short corner; /* 0x02 of the ring */
    float way; /* 0x04 from the point */
    float turn; /* 0x08 from that corner to the one before, 0 to 1 */
    float turn_speed; /* 0x0C */
    float speed; /* 0x10 */
    struct PartBase *part; /* 0x14 0 none */
} SuctionSpark;

#endif /* STRUCTS_SUCTION_SPARK_H */
