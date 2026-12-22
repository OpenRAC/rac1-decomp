#ifndef PVARS_BOSS_ROCKET_H
#define PVARS_BOSS_ROCKET_H

/* What kind of rocket the robot of Drek fires: the last argument of create_rocket_moby, kept in the rocket's
   variables. */
enum BossRocketFlags {
    ROCKET_IS_BIG = 1, /* a big explosion */
    ROCKET_SHOWS_TARGET = 2, /* a mark flashes where it will come down */
    ROCKET_IS_HARMLESS = 4 /* the boss fires these at the platforms */
};

#endif /* PVARS_BOSS_ROCKET_H */
