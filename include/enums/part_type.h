#ifndef ENUMS_PART_TYPE_H
#define ENUMS_PART_TYPE_H

/* The types of particles: the number create_part takes, the index of part_type_textures and of the table of their update
   functions. Types with no name here are written as a number. */
enum PartType {
    PART_TYPE_THREE_PHASE = 2,
    PART_TYPE_WIND_DUST = 3,
    PART_TYPE_GROWING_SPARK = 4,
    PART_TYPE_FLASH = 5,
    PART_TYPE_CONFIGURED = 6, /* a shared record tells how it moves */
    PART_TYPE_SMOKE = 8,
    PART_TYPE_ROTATING_GRAY = 9,
    PART_TYPE_BLUE_SHIFT = 10,
    PART_TYPE_FIRE = 11,
    PART_TYPE_FLAME = 12, /* its textures are the 8 of fire and 8 green ones */
    PART_TYPE_TWINKLE = 13,
    PART_TYPE_ATTACHED = 14,
    PART_TYPE_FALLING_SPARK = 15,
    PART_TYPE_DEBRIS = 16,
    PART_TYPE_SINKING_DUST = 18,
    PART_TYPE_STREAK = 19,
    PART_TYPE_SPIRALING = 20,
    PART_TYPE_SPARK = 21,
    PART_TYPE_GROWING = 22,
    PART_TYPE_DRIFTING_GLOW = 23,
    PART_TYPE_HALO = 24,
    PART_TYPE_STICKING_SPARK = 25,
    PART_TYPE_GLOW_ON_MOBY = 26,
    PART_TYPE_FADING = 27,
    PART_TYPE_SMALL_CLOUD = 28,
    PART_TYPE_ANIMATED_GLOW_ON_MOBY = 29,
    PART_TYPE_STRING = 30,
    PART_TYPE_PULLED_STREAK = 31,
    PART_TYPE_MOBY_HEAT = 32,
    PART_TYPE_TIMED = 33,
    PART_TYPE_BUBBLE = 34,
    PART_TYPE_DROP = 35,
    PART_TYPE_PULSING = 36,
    PART_TYPE_PULSE_AT_PLACE = 37,
    PART_TYPE_SLOWING = 38,
    PART_TYPE_ANIMATED_ON_MOBY = 39,
    PART_TYPE_FIRE_BREATH = 40,
    PART_TYPE_OPTIONALLY_TIMED = 41,
    PART_TYPE_LIGHT_FIRE_BREATH = 42,
    PART_TYPE_RISING_CLOUD = 43,
};

#endif /* ENUMS_PART_TYPE_H */
